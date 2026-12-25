#include "animation_channel.h"
#include "voice_stream.h"
#include "game_functions.h"
#include "psx.h"

static const sint8 animation_step_changes[16] = {
    -1, -2, -1, -1, 1, 2, 4, 7, -1, -2, -1, -1, 1, 2, 4, 7
};

static const uint16 animation_step_scales[64] = {
    7, 8, 9, 10, 11, 12, 13, 14,
    16, 18, 20, 22, 24, 26, 29, 32,
    35, 38, 41, 45, 49, 53, 57, 62,
    67, 72, 79, 85, 91, 97, 104, 111,
    118, 126, 107, 115, 124, 133, 142, 152,
    162, 173, 184, 196, 208, 221, 234, 248,
    262, 277, 293, 309, 326, 343, 361, 380,
    400, 421, 443, 466, 491, 518, 547, 579
};

// the first delta step is a byte, clamped only after the scale lookup
static const uint16 initial_step_overflow_scales[134] = {
    0x0e9c, 0x8003, 0x0000, 0x0000, 0x0ec8, 0x8003, 0x0000, 0x0000, 0x0f00, 0x8003,
    0x0000, 0x0000, 0x0f58, 0x8003, 0xd9f4, 0x8009, 0xffff, 0xffff, 0xffff, 0xffff,
    0xd9e8, 0x8009, 0x004b, 0x0000, 0x0708, 0x0000, 0xd9dc, 0x8009, 0x0054, 0x0000,
    0x0708, 0x0000, 0xd9d0, 0x8009, 0x0055, 0x0000, 0x0708, 0x0000, 0xd9c4, 0x8009,
    0x0056, 0x0000, 0x0708, 0x0000, 0xd9b8, 0x8009, 0x0057, 0x0000, 0x0708, 0x0000,
    0xd9ac, 0x8009, 0x0062, 0x0000, 0x0708, 0x0000, 0xd9a0, 0x8009, 0x0063, 0x0000,
    0x0708, 0x0000, 0xd994, 0x8009, 0x0064, 0x0000, 0x0708, 0x0000, 0xd988, 0x8009,
    0x0065, 0x0000, 0x0708, 0x0000, 0xd97c, 0x8009, 0x0066, 0x0000, 0x0708, 0x0000,
    0xd970, 0x8009, 0x0083, 0x0000, 0x0708, 0x0000, 0xd964, 0x8009, 0x0090, 0x0000,
    0x0708, 0x0000, 0xd958, 0x8009, 0x0099, 0x0000, 0x0708, 0x0000, 0xd94c, 0x8009,
    0x009a, 0x0000, 0x0708, 0x0000, 0xd940, 0x8009, 0x00a5, 0x0000, 0x0708, 0x0000,
    0xd934, 0x8009, 0x00a6, 0x0000, 0x0708, 0x0000, 0xd928, 0x8009, 0x00b6, 0x0000,
    0x0708, 0x0000, 0xd91c, 0x8009, 0x00be, 0x0000, 0x0708, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000
};

static uint32 DeltaScale(uint32 step)
{
    if (step < 64)
        return animation_step_scales[step];
    if (step < 198)
        return initial_step_overflow_scales[step - 64];
    // steps 198 through 255 alias the live voice selection flags
    return voice_stream.rows[step - 198];
}

uint32 AnimationBitReader::Initialize(uint32 data, uint32 bit_offset)
{
    FUNCTION_MARKER(0x80030a2c, "SLUS_008.06");
    uint32 word_offset = (uint32)((sint32)bit_offset >> 5);
    cursor = data + (word_offset << 2);
    uint32 bits = 32 - (bit_offset & 31);
    uint32 value = r_u32(cursor);
    remaining = bits;
    word = value >> (bit_offset & 31);
    return bits;
}

uint32 AnimationBitReader::Read()
{
    FUNCTION_MARKER(0x80030a64, "SLUS_008.06");
    uint32 old_cursor = cursor;
    if (old_cursor == 0)
        return 0;
    uint32 old_word = word;
    uint32 bits = remaining;
    uint32 result = old_word & 7;
    bits -= 3;
    word = old_word >> 3;
    remaining = bits;
    if ((sint32)bits > 0)
        return result;
    old_cursor = cursor;
    cursor = old_cursor + 4;
    uint32 next = r_u32(old_cursor + 4);
    bits = remaining;
    word = next;
    if ((sint32)bits < 0)
    {
        result |= (next << ((bits + 3) & 31)) & 7;
        word = next >> ((uint32(0) - bits) & 31);
    }
    bits = remaining;
    remaining = bits + 32;
    return result;
}

uint32 AnimationChannelDecoder::DecodeSamples(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030e9c, "SLUS_008.06");
    destination.read = &AnimationChannelReader::ReadSamples;
    uint32 descriptor = this->descriptor;
    uint32 count = (uint32)(sint32)r_s16(descriptor + 2);
    uint32 cursor = this->cursor;
    uint32 bytes = count << 1;
    this->cursor = cursor + bytes;
    return bytes;
}

uint32 AnimationChannelDecoder::DecodeConstant(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030ec8, "SLUS_008.06");
    uint32 cursor = this->cursor;
    uint32 value = r_u16(cursor);
    destination.accumulator = (uint16)value;
    this->cursor = cursor + 2;
    value = destination.accumulator;
    destination.read = &AnimationChannelReader::ReadConstant;
    value = (uint32)((sint32)(value << 19) >> 19);
    destination.accumulator = (uint16)value;
    return 0x80030c10;
}

uint32 AnimationChannelDecoder::DecodeDelta(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f00, "SLUS_008.06");
    uint32 cursor = this->cursor;
    uint32 value = r_u8(cursor);
    destination.step_or_phase = (uint16)value;
    cursor = this->cursor;
    value = r_u16(cursor + 2);
    destination.read = &AnimationChannelReader::ReadDelta;
    destination.accumulator = (uint16)value;
    uint32 descriptor = this->descriptor;
    uint32 count = (uint32)(sint32)r_s16(descriptor + 2);
    cursor = this->cursor;
    uint32 bytes = ((uint32)((sint32)(count + 2) >> 2) << 1) + 4;
    this->cursor = cursor + bytes;
    return bytes;
}

uint32 AnimationChannelDecoder::DecodeSegments(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f58, "SLUS_008.06");
    uint32 cursor = this->cursor;
    uint32 header = r_u16(cursor);
    uint32 value = r_u16(cursor + 2);
    destination.step_or_phase = 0;
    destination.read = &AnimationChannelReader::ReadSegments;
    destination.accumulator = (uint16)value;
    cursor = this->cursor;
    uint32 result = cursor + ((header & 0xfff) << 1);
    this->cursor = result;
    return result;
}

uint32 AnimationChannelDecoder::Decode(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f94, "SLUS_008.06");
    uint32 cursor = this->cursor;
    uint32 header = r_u16(cursor);
    uint32 selector = (header >> 12) & 14;
    if (selector == 14)
        selector = 0;
    switch (selector)
    {
    case 0: return DecodeSamples(destination);
    case 2: return DecodeConstant(destination);
    case 4: return DecodeDelta(destination);
    case 6: return DecodeSegments(destination);
    default:
        // selectors 8, 10 and 12 point into the adjacent ambient voice table
        static const uint32 unresolved_targets[3] = {0xffffffff, 0x8009d9e8, 1800};
        uint32 target = unresolved_targets[(selector - 8) >> 1];
        return G3DispatchModelDecoder(target, *this, destination);
    }
}

uint32 AnimationChannelReader::ReadSamples()
{
    FUNCTION_MARKER(0x80030bdc, "SLUS_008.06");
    uint32 sample = (uint32)(sint32)(sint16)end_frame;
    uint32 descriptor = this->descriptor;
    uint32 cursor = this->cursor;
    uint32 count = (uint32)(sint32)r_s16(descriptor + 2);
    uint32 value = r_u16(cursor + (sample << 1));
    this->cursor = cursor + (count << 1);
    return (uint32)(sint32)(sint16)(value & 0xffff);
}

uint32 AnimationChannelReader::ReadConstant()
{
    FUNCTION_MARKER(0x80030c10, "SLUS_008.06");
    uint32 cursor = this->cursor;
    AnimationChannel &state = block->values[index];
    this->cursor = cursor + 2;
    return (uint32)(sint32)(sint16)state.accumulator;
}

uint32 AnimationChannelReader::ReadDelta()
{
    FUNCTION_MARKER(0x80030c2c, "SLUS_008.06");
    AnimationChannel &state = block->values[index];
    uint32 position = (uint32)(sint32)(sint16)start_frame;
    uint32 cursor = this->cursor;
    sint32 limit = (sint16)end_frame;
    uint32 data = cursor + 4;
    uint32 accumulator = state.accumulator;
    uint32 step = state.step_or_phase;
    while ((sint32)position < limit)
    {
        uint32 word_offset = (uint32)((sint32)position >> 2) << 1;
        uint32 word = r_u16(data + word_offset);
        uint32 packed = word >> ((position & 3) << 2);
        uint32 nibble = packed & 15;
        uint32 change = (uint8)animation_step_changes[nibble];
        uint32 scale = DeltaScale(step);
        step += (uint32)(sint32)(sint8)(change & 0xff);
        if ((sint32)(step << 16) < 0)
            step = 0;
        if ((sint32)(sint16)(step & 0xffff) >= 64)
            step = 63;
        bool subtract = (packed & 8) != 0;
        if (subtract)
            nibble = packed & 7;
        uint32 magnitude = scale >> 3;
        if ((nibble & 4) != 0)
            magnitude = scale + (scale >> 3);
        if ((nibble & 2) != 0)
            magnitude += scale >> 1;
        if ((nibble & 1) != 0)
            magnitude += (scale >> 2) + (scale & 1);
        accumulator = subtract ? accumulator - magnitude : accumulator + magnitude;
        ++position;
    }
    state.step_or_phase = (uint16)step;
    state.accumulator = (uint16)accumulator;
    uint32 descriptor = this->descriptor;
    uint32 count = (uint32)(sint32)r_s16(descriptor + 2);
    cursor = this->cursor;
    uint32 bytes = ((uint32)((sint32)(count + 2) >> 2) << 1) + 4;
    this->cursor = cursor + bytes;
    return (uint32)(sint32)(sint16)(accumulator & 0xffff);
}

uint32 AnimationChannelReader::ReadSegments()
{
    FUNCTION_MARKER(0x80030d8c, "SLUS_008.06");
    uint32 position = (uint32)(sint32)(sint16)start_frame;
    uint32 cursor = this->cursor;
    AnimationChannel &state = block->values[index];
    uint32 header = r_u16(cursor);
    uint32 saved = state.step_or_phase;
    uint32 bytes = (header & 0xfff) << 1;
    uint32 segment = (uint32)((sint32)(saved << 16) >> 21);
    uint32 entry = r_u16(cursor + (segment << 1) + 4);
    uint32 phase = saved & 31;
    uint32 delta = (uint32)((sint32)(entry << 16) >> 21);
    sint32 limit = (sint16)end_frame;
    uint32 duration = entry & 31;
    if ((sint32)position < limit)
    {
        ++phase;
        bool again;
        do
        {
            if ((phase & 0xffff) == duration)
            {
                ++segment;
                uint32 accumulator = state.accumulator;
                state.accumulator = (uint16)(accumulator + delta);
                cursor = this->cursor;
                uint32 offset = (uint32)((sint32)(segment << 16) >> 15);
                entry = r_u16(cursor + offset + 4);
                phase = 0;
                duration = entry & 31;
                delta = (uint32)((sint32)(entry << 16) >> 21);
            }
            limit = (sint16)end_frame;
            ++position;
            again = (sint32)position < limit;
            ++phase;
        } while (again);
        --phase;
    }
    state.step_or_phase = (uint16)(phase | (segment << 5));
    cursor = this->cursor;
    this->cursor = cursor + bytes;
    uint32 fraction = phase & 0xffff;
    if (fraction == 0)
        return (uint32)(sint32)(sint16)state.accumulator;
    uint32 product = fraction * delta;
    uint32 adjustment = duration != 0 ? (uint32)((sint32)product / (sint32)duration) : ((sint32)product < 0 ? uint32(1) : uint32(0xffffffff));
    uint32 accumulator = state.accumulator;
    uint32 result = accumulator + adjustment;
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

uint32 AnimationChannelReader::Read()
{
    FUNCTION_MARKER(0x80030B54, "SLUS_008.06");
    if (!block || !block->values[index].read)
        return G3DispatchFailure("channel value", 0);
    uint32 value = (this->*block->values[index].read)();
    if (++index == 8)
    {
        block = block->next;
        index = 0;
    }
    return (uint32)((sint32)(value << 16) >> 16);
}

struct AnimationBlockPool
{
    uint16 free_indices[128];
    uint32 used;
    uint32 capacity;
    uint32 index_base;

    uint32 Reset();
    uint32 Initialize(uint32 count, uint32 block_bytes);
    uint32 Acquire();
    uint32 Release(uint32 index);
};

static AnimationBlockPool channel_pool;
static AnimationBlockPool mask_pool;
static AnimationChannels channel_blocks[128];
static AnimationMasks mask_blocks[96];

static ObjectAnimation &AnimationForObject(uint32 object)
{
    G3ObjectSlot *slot = object_pool.Slot(object);
    if (slot != 0)
        return slot->animation;
    if (object == player_lifecycle.object_address)
        return player_lifecycle.animation;
    G3DispatchFailure("animation owner", object);
    return player_lifecycle.animation;
}

void ResetObjectAnimation(uint32 object)
{
    const ObjectAnimation empty = {0, 0, 0};
    AnimationForObject(object) = empty;
}

uint32 AnimationBlockPool::Reset()
{
    FUNCTION_MARKER(0x800763a4, "SLUS_008.06");
    used = 0;
    for (uint32 index = 0; index < capacity; ++index)
    {
        free_indices[index] = (uint16)index;
    }
    return 0;
}

uint32 AnimationBlockPool::Initialize(uint32 count, uint32 block_bytes)
{
    FUNCTION_MARKER(0x8007633c, "SLUS_008.06");
    // preserve level allocation order and the original release result
    game_progress.mempack.Allocate(count * block_bytes);
    index_base = game_progress.mempack.Allocate(count * 2);
    capacity = count;
    return Reset();
}

uint32 InitializeAnimationPools(void)
{
    FUNCTION_MARKER(0x80030414, "SLUS_008.06");
    const ObjectAnimation empty = {0, 0, 0};
    player_lifecycle.animation = empty;
    for (uint32 index = 0; index < G3ObjectPool::capacity; ++index)
    {
        object_pool.slots[index].animation = empty;
    }
    channel_pool.Initialize(128, 68);
    return mask_pool.Initialize(96, 20);
}

uint32 AnimationBlockPool::Acquire()
{
    FUNCTION_MARKER(0x800763e0, "SLUS_008.06");
    if (used >= capacity)
        return G3DispatchFailure("animation block allocation", used);
    return free_indices[used++];
}

uint32 AnimationBlockPool::Release(uint32 index)
{
    FUNCTION_MARKER(0x80076418, "SLUS_008.06");
    if (!used || index >= capacity)
        return G3DispatchFailure("animation block release", index);
    free_indices[--used] = (uint16)index;
    return index_base + used * 2;
}

static uint32 ReleaseAnimationChannels(AnimationChannels *head, uint32 result)
{
    FUNCTION_MARKER(0x800309e8, "SLUS_008.06");
    while (head)
    {
        result = channel_pool.Release((uint32)(head - channel_blocks));
        head = head->next;
    }
    return result;
}

static uint32 ReleaseAnimationMasks(AnimationMasks *head, uint32 result)
{
    FUNCTION_MARKER(0x800309a4, "SLUS_008.06");
    while (head)
    {
        result = mask_pool.Release((uint32)(head - mask_blocks));
        head = head->next;
    }
    return result;
}

uint32 ReleaseObjectAnimation(uint32 object, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800305b0, "SLUS_008.06");
    ObjectAnimation &animation = AnimationForObject(object);
    uint32 result = ReleaseAnimationChannels(animation.channels, incoming_v0);
    result = ReleaseAnimationMasks(animation.masks, result);
    animation.channels = 0;
    animation.masks = 0;
    return result;
}

static uint32 MaximumAnimationChannels(uint32 records, sint32 count)
{
    FUNCTION_MARKER(0x80030aec, "SLUS_008.06");
    sint32 maximum = 0;
    for (sint32 index = 0; index < count; ++index)
    {
        uint32 record = r_u32(records + index * 4);
        if (record != 0)
        {
            sint32 candidate = r_s16(record);
            if (candidate > maximum)
                maximum = candidate;
        }
    }
    return (uint32)maximum;
}

static void AllocateAnimationMasks(ObjectAnimation &animation, sint32 segments)
{
    FUNCTION_MARKER(0x80030900, "SLUS_008.06");
    AnimationMasks **link = &animation.masks;
    while (segments > 0)
    {
        *link = &mask_blocks[mask_pool.Acquire()];
        link = &(*link)->next;
        segments -= 8;
    }
    *link = 0;
}

static void AllocateAnimationChannels(ObjectAnimation &animation)
{
    FUNCTION_MARKER(0x80030954, "SLUS_008.06");
    AnimationChannels **link = &animation.channels;
    sint32 remaining = animation.channel_capacity;
    while (remaining > 0)
    {
        *link = &channel_blocks[channel_pool.Acquire()];
        link = &(*link)->next;
        remaining -= 8;
    }
    *link = 0;
}

struct AnimationWriter
{
    AnimationMasks *masks;
    AnimationChannels *channels;
    uint32 mask_index;
    uint32 channel_index;

    explicit AnimationWriter(ObjectAnimation &animation)
        : masks(animation.masks), channels(animation.channels), mask_index(0), channel_index(0)
    {
    }

    void DecodeSegment(AnimationChannelDecoder &decoder, uint16 bits)
    {
        if (!masks)
        {
            G3DispatchFailure("animation masks", mask_index);
            return;
        }
        masks->values[mask_index] = bits;
        while (bits != 0)
        {
            if (bits & 1)
            {
                if (!channels)
                {
                    G3DispatchFailure("animation channels", channel_index);
                    return;
                }
                decoder.Decode(channels->values[channel_index]);
                if (++channel_index == 8)
                {
                    channels = channels->next;
                    channel_index = 0;
                }
            }
            bits >>= 1;
        }
        if (++mask_index == 8)
        {
            masks = masks->next;
            mask_index = 0;
        }
    }
};

static uint32 InitializeAnimationChannels(ObjectAnimation &animation, uint32 model, uint32 descriptor)
{
    FUNCTION_MARKER(0x80030710, "SLUS_008.06");
    AnimationBitReader x_reader;
    AnimationBitReader y_reader;
    AnimationBitReader z_reader;
    uint32 bit_offset = 8;
    AnimationWriter writer(animation);
    uint32 count = (uint32)(sint32)level_resources.Model(model).segment_count;
    uint32 data = r_u32(descriptor + 4);
    uint32 stride = (count * uint32(3) + 7) & 0xfffffff8;
    uint32 flags = r_u8(data);
    if ((flags & 1) != 0)
    {
        x_reader.Initialize(data, 8);
        bit_offset = stride + 8;
    }
    else
        x_reader.cursor = 0;
    if ((flags & 2) != 0)
    {
        data = r_u32(descriptor + 4);
        uint32 start = bit_offset;
        bit_offset += stride;
        y_reader.Initialize(data, start);
    }
    else
        y_reader.cursor = 0;
    if ((flags & 4) != 0)
    {
        data = r_u32(descriptor + 4);
        z_reader.Initialize(data, bit_offset);
    }
    else
        z_reader.cursor = 0;
    AnimationChannelDecoder decoder;
    decoder.descriptor = descriptor;
    uint32 result = r_u32(descriptor + 8);
    decoder.cursor = result;
    sint32 length = level_resources.Model(model).segment_count;
    if (length <= 0)
        return result;
    for (sint32 index = 0; index < length; ++index)
    {
        uint32 bits = x_reader.Read();
        uint32 value = z_reader.Read();
        bits |= value << 3;
        value = y_reader.Read();
        bits |= value << 6;
        writer.DecodeSegment(decoder, (uint16)bits);
    }
    return 0;
}

uint32 AllocateObjectAnimation(uint32 object)
{
    FUNCTION_MARKER(0x80030454, "SLUS_008.06");
    ObjectAnimation &animation = AnimationForObject(object);
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 records = level_resources.Resource(descriptor)->animations;
    uint32 chain = level_resources.Resource(descriptor)->models;
    sint32 count = level_resources.Resource(descriptor)->animation_count;
    uint32 model = r_u32(chain);
    uint32 maximum = MaximumAnimationChannels(records, count);
    animation.channel_capacity = (sint16)maximum;
    if ((channel_pool.capacity - channel_pool.used) * 8 < maximum)
        return 0;
    sint32 segments = level_resources.Model(model).segment_count;
    if ((sint32)((mask_pool.capacity - mask_pool.used) * 8) < segments)
        return 0;
    AllocateAnimationMasks(animation, segments);
    AllocateAnimationChannels(animation);
    InitializeAnimationChannels(animation, model, r_u32(records));
    return 1;
}

static void SelectObjectAnimation(uint32 object, uint32 model, uint32 animation)
{
    FUNCTION_MARKER(0x80030520, "SLUS_008.06");
    sint32 channels = r_s16(animation);
    sint32 needed = channels + 7;
    if (needed < 0)
        needed = channels + 14;
    ObjectAnimation &binding = AnimationForObject(object);
    sint32 capacity = binding.channel_capacity;
    sint32 available = capacity + 7;
    if (available < 0)
        available = capacity + 14;
    if ((available >> 3) < (needed >> 3))
    {
        uint32 previous = r_u16(object + 0x86);
        uint32 descriptor = r_u32(object + 0x1c);
        w_u16(object + 0x6e, previous);
        uint32 table = r_u32(descriptor + 0x10);
        animation = r_u32(table + (previous << 2));
    }
    w_u16(object + 0x86, r_u16(object + 0x6e));
    InitializeAnimationChannels(binding, model, animation);
    w_u16(object + 0x76, 0);
}

static void RewindAnimationChannels(uint32 object, uint32 model, uint32 animation)
{
    FUNCTION_MARKER(0x800305E8, "SLUS_008.06");
    ObjectAnimation &binding = AnimationForObject(object);
    AnimationWriter writer(binding);
    AnimationChannelDecoder decoder;
    decoder.descriptor = animation;
    decoder.cursor = r_u32(animation + 8);
    sint32 count = level_resources.Model(model).segment_count;
    for (sint32 index = 0; index < count; ++index)
    {
        if (!writer.masks)
        {
            G3DispatchFailure("animation rewind", object);
            return;
        }
        writer.DecodeSegment(decoder, writer.masks->values[writer.mask_index]);
    }
    w_u16(object + 0x76, 0);
}

static void BuildSegmentRotation(uint32 rotation, uint32 matrix)
{
    FUNCTION_MARKER(0x8005BC88, "SLUS_008.06");
    uint32 x = (uint32)r_s16(rotation);
    uint32 y = (uint32)r_s16(rotation + 2);
    uint32 z = (uint32)r_s16(rotation + 4);
    G3Function8005B8D4(x, matrix);
    if (y != 0)
        RotateMatrixRowsY(y, (uint8 *)psx_addr(matrix, 18));
    if (z != 0)
        RotateMatrixRowsZ(z, (uint8 *)psx_addr(matrix, 12));
}

class SegmentRotationCursor
{
    const SegmentRotation *current;
    uint32 stream;

public:
    explicit SegmentRotationCursor(uint32 reference)
        : current(0), stream(reference)
    {
        if (reference == PlayerLookRotations::object_reference)
        {
            current = game_progress.look_rotations.commands;
            stream = 0;
        }
    }

    bool Active() const
    {
        return current != 0 || stream != 0;
    }

    void Apply(uint32 selector, uint32 output)
    {
        if (!Active())
            return;
        sint32 type = current ? (sint16)current->selector : r_s16(stream + 6);
        if ((uint32)type != selector)
            return;
        uint32 x = (uint32)(current ? (sint16)current->x : r_s16(stream));
        if (x != 0)
            RotateMatrixRowsX(x, (uint8 *)psx_addr(output, 18));
        uint32 y = (uint32)(current ? (sint16)current->y : r_s16(stream + 2));
        if (y != 0)
            RotateMatrixRowsY(y, (uint8 *)psx_addr(output, 18));
        uint32 z = (uint32)(current ? (sint16)current->z : r_s16(stream + 4));
        if (z != 0)
            RotateMatrixRowsZ(z, (uint8 *)psx_addr(output, 12));
        if (current)
        {
            ++current;
            if (current == game_progress.look_rotations.commands + PlayerLookRotations::count || current->selector == 0xffff)
                current = 0;
        }
        else
        {
            stream += 8;
            if (r_s16(stream + 6) == -1)
                stream = 0;
        }
    }
};

void BuildAnimatedSegmentMatrices(uint32 object, uint32 descriptor, uint32 matrices, uint32 model)
{
    FUNCTION_MARKER(0x800328A0, "SLUS_008.06");
    const uint32 scratch_matrices = 0x1f8000f0;
    uint32 scaled = 0;
    uint32 animation_index = r_u16(object + 0x6e);
    sint32 animation_count = r_s16(descriptor + 0xa);
    SegmentRotationCursor rotations(r_u32(object + 0xa4));
    uint32 count_bits = r_u16(descriptor + 0xa);
    if ((sint32)animation_index >= animation_count)
        w_u16(object + 0x6e, count_bits - 1);
    animation_index = r_u16(object + 0x6e);
    uint32 animations = r_u32(descriptor + 0x10);
    uint32 animation = r_u32(animations + (animation_index << 2));
    sint32 requested_frame = r_s16(object + 0x5e);
    sint32 frame_count = r_s16(animation + 2);
    uint32 frame_bits = r_u16(animation + 2);
    if (requested_frame >= frame_count)
        w_u16(object + 0x5e, frame_bits - 1);
    uint32 selected = r_u16(object + 0x6e);
    uint32 previous = r_u16(object + 0x86);
    if (selected != previous)
        SelectObjectAnimation(object, model, animation);
    requested_frame = r_s16(object + 0x5e);
    sint32 previous_frame = r_s16(object + 0x76);
    if (requested_frame < previous_frame)
        RewindAnimationChannels(object, model, animation);
    AnimationChannelReader reader;
    reader.descriptor = animation;
    reader.cursor = r_u32(animation + 8);
    reader.start_frame = r_u16(object + 0x76);
    uint32 current_frame = r_u16(object + 0x5e);
    ObjectAnimation &binding = AnimationForObject(object);
    reader.end_frame = (uint16)current_frame;
    reader.index = 0;
    reader.block = binding.channels;
    AnimationMasks *masks = binding.masks;
    uint32 mask_index = 0;
    uint32 working = matrices;
    current_frame = r_u16(object + 0x5e);
    uint32 previous_matrices = r_u32(object + 0x30);
    w_u16(object + 0x76, current_frame);
    w_u32(object + 0x34, previous_matrices);
    uint32 count = (uint16)level_resources.Model(model).segment_count;
    if (count < 0x17)
        working = scratch_matrices;
    sint32 rotation_z = r_s16(object + 0x64);
    w_u32(object + 0x30, working + 0x20);
    if (rotation_z != 0 || r_u32(object + 0x60) != 0)
        G3Function8005BD00((const uint8 *)psx_addr(object + 0x60, 6), working);
    else
    {
        w_u32(working + 0x10, 0x1000);
        w_u32(working + 8, 0x1000);
        w_u32(working, 0x1000);
        w_u32(working + 0xc, 0);
        w_u32(working + 4, 0);
    }
    if (r_s16(object + 0x6c) != 0x1000 || r_u32(object + 0x68) != 0x10001000)
    {
        w_u32(0x1f800028, (uint32)r_s16(object + 0x68));
        w_u32(0x1f80002c, (uint32)r_s16(object + 0x6a));
        uint32 scale_z = (uint32)r_s16(object + 0x6c);
        scaled = 1;
        w_u32(0x1f800030, scale_z);
        G3Function8005ADF0((uint8 *)psx_addr(working, 18), (const uint8 *)psx_addr(0x1f800028, 12));
    }
    w_u32(working + 0x14, (uint32)r_s16(object + 0x58));
    w_u32(working + 0x18, (uint32)r_s16(object + 0x5a));
    w_u32(working + 0x1c, (uint32)r_s16(object + 0x5c));
    uint32 output = working + 0x20;
    sint32 segment_count = level_resources.Model(model).segment_count;
    uint32 records = level_resources.Model(model).segments;
    uint32 segment_index = 0;
    if (segment_count > 0)
    {
        uint32 segment = records;
        uint32 translation_end = working + 0x3c;
        do
        {
            uint32 translation = segment + 0xc;
            if (!masks)
            {
                G3DispatchFailure("animation segment", object);
                return;
            }
            uint32 flags = masks->values[mask_index];
            uint32 parent_index = (uint32)r_s16(translation + 6);
            uint32 parent = working + (parent_index << 5) + 0x20;
            if ((flags & 0x1c7) != 0 || rotations.Active())
            {
                if ((flags & 7) != 0)
                {
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        uint32 angle = (flags & (1u << axis)) != 0 ? reader.Read() : 0;
                        w_u16(0x1f800010 + axis * 2, angle);
                    }
                    BuildSegmentRotation(0x1f800010, output);
                }
                else
                {
                    w_u32(translation_end - 0xc, 0x1000);
                    w_u32(translation_end - 0x14, 0x1000);
                    w_u32(output, 0x1000);
                    w_u32(translation_end - 0x10, 0);
                    w_u32(translation_end - 0x18, 0);
                }
                rotations.Apply(segment_index, output);
                if ((flags & 0x1c0) != 0)
                {
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        if ((flags & (0x40u << axis)) != 0)
                        {
                            uint32 value = reader.Read();
                            value = (uint32)((sint32)(value << 16) >> 14);
                            w_u32(0x1f800028 + axis * 4, value);
                            if (value != 0x1000)
                                scaled = 1;
                        }
                        else
                            w_u32(0x1f800028 + axis * 4, 0x1000);
                    }
                    if (scaled != 0)
                        G3Function8005ADF0((uint8 *)psx_addr(output, 18), (const uint8 *)psx_addr(0x1f800028, 12));
                }
                MulMatrix2((MATRIX *)psx_addr(parent, 20), (MATRIX *)psx_addr(output, 20));
                rotations.Apply(segment_index + 0x1000, output);
                if ((r_u32(segment) & 3) != 0)
                {
                    G3Function80031A14(segment, output, output, object, scaled);
                }
                w_u16(translation_end - 0xa, scaled);
            }
            else
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 offset = group * 0x10;
                    uint32 first = r_u32(parent + offset);
                    uint32 second = r_u32(parent + offset + 4);
                    uint32 third = r_u32(parent + offset + 8);
                    uint32 fourth = r_u32(parent + offset + 0xc);
                    w_u32(output + offset, first);
                    w_u32(output + offset + 4, second);
                    w_u32(output + offset + 8, third);
                    w_u32(output + offset + 0xc, fourth);
                }
            }
            if ((flags & 0x38) != 0)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value;
                    if ((flags & (8u << axis)) != 0)
                        value = reader.Read();
                    else
                        value = r_u16(translation + axis * 2);
                    w_u16(0x1f800090 + axis * 2, value);
                }
            }
            uint32 control0 = r_u32(parent);
            uint32 control1 = r_u32(parent + 4);
            xport_gte_write_control(0, control0);
            xport_gte_write_control(1, control1);
            uint32 control2 = r_u32(parent + 8);
            uint32 control3 = r_u32(parent + 0xc);
            uint32 control4 = r_u32(parent + 0x10);
            xport_gte_write_control(2, control2);
            xport_gte_write_control(3, control3);
            xport_gte_write_control(4, control4);
            if ((flags & 0x38) != 0)
                translation = 0x1f800090;
            xport_gte_write_data(0, r_u32(translation));
            xport_gte_write_data(1, r_u32(translation + 4));
            xport_gte_execute(0x486012);
            w_u32(output + 0x14, xport_gte_read_data(25));
            w_u32(output + 0x18, xport_gte_read_data(26));
            w_u32(output + 0x1c, xport_gte_read_data(27));
            output += 0x20;
            uint32 x = r_u32(translation_end - 8);
            uint32 parent_x = r_u32(parent + 0x14);
            w_u32(translation_end - 8, x + parent_x);
            uint32 y = r_u32(translation_end - 4);
            uint32 parent_y = r_u32(parent + 0x18);
            segment += 0x18;
            w_u32(translation_end - 4, y + parent_y);
            uint32 z = r_u32(translation_end);
            uint32 parent_z = r_u32(parent + 0x1c);
            w_u32(translation_end, z + parent_z);
            translation_end += 0x20;
            if (++mask_index == 8)
            {
                masks = masks->next;
                mask_index = 0;
            }
            segment_count = level_resources.Model(model).segment_count;
            ++segment_index;
        } while ((sint32)segment_index < segment_count);
    }
    if ((uint16)level_resources.Model(model).segment_count < 0x17)
    {
        uint32 destination = matrices;
        w_u32(object + 0x30, destination + 0x20);
        segment_count = level_resources.Model(model).segment_count;
        segment_index = 0;
        if (segment_count >= 0)
        {
            uint32 source = scratch_matrices;
            do
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 offset = group * 0x10;
                    uint32 first = r_u32(source + offset);
                    uint32 second = r_u32(source + offset + 4);
                    uint32 third = r_u32(source + offset + 8);
                    uint32 fourth = r_u32(source + offset + 0xc);
                    w_u32(destination + offset, first);
                    w_u32(destination + offset + 4, second);
                    w_u32(destination + offset + 8, third);
                    w_u32(destination + offset + 0xc, fourth);
                }
                destination += 0x20;
                segment_count = level_resources.Model(model).segment_count;
                ++segment_index;
                source += 0x20;
            } while (segment_count >= (sint32)segment_index);
        }
    }
}
