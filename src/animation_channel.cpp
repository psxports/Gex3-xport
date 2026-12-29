#include <stdlib.h>
#include <string.h>

#include "animation_channel.h"
#include "object_pool.h"
#include "voice_stream.h"
#include "game_functions.h"
#include "psx.h"

static const sint8 anim_step_changes[16] = {-1, -2, -1, -1, 1, 2, 4, 7, -1, -2, -1, -1, 1, 2, 4, 7};

static const uint16 anim_step_scales[64] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 18, 20, 22, 24, 26, 29, 32, 35, 38, 41, 45, 49, 53, 57, 62, 67, 72, 79, 85, 91, 97, 104, 111, 118, 126, 107, 115, 124, 133, 142, 152, 162, 173, 184, 196, 208, 221, 234, 248, 262, 277, 293, 309, 326, 343, 361, 380, 400, 421, 443, 466, 491, 518, 547, 579};

// the first delta step is a byte, clamped only after the scale lookup
static const uint16 initial_step_overflow_scales[134] = {0x0e9c, 0x8003, 0x0000, 0x0000, 0x0ec8, 0x8003, 0x0000, 0x0000, 0x0f00, 0x8003, 0x0000, 0x0000, 0x0f58, 0x8003, 0xd9f4, 0x8009, 0xffff, 0xffff, 0xffff, 0xffff, 0xd9e8, 0x8009, 0x004b, 0x0000, 0x0708, 0x0000, 0xd9dc, 0x8009, 0x0054, 0x0000, 0x0708, 0x0000, 0xd9d0, 0x8009, 0x0055, 0x0000, 0x0708, 0x0000, 0xd9c4, 0x8009, 0x0056, 0x0000, 0x0708, 0x0000, 0xd9b8, 0x8009, 0x0057, 0x0000, 0x0708, 0x0000, 0xd9ac, 0x8009, 0x0062, 0x0000, 0x0708, 0x0000, 0xd9a0, 0x8009, 0x0063, 0x0000, 0x0708, 0x0000, 0xd994, 0x8009, 0x0064, 0x0000, 0x0708,
                                                         0x0000, 0xd988, 0x8009, 0x0065, 0x0000, 0x0708, 0x0000, 0xd97c, 0x8009, 0x0066, 0x0000, 0x0708, 0x0000, 0xd970, 0x8009, 0x0083, 0x0000, 0x0708, 0x0000, 0xd964, 0x8009, 0x0090, 0x0000, 0x0708, 0x0000, 0xd958, 0x8009, 0x0099, 0x0000, 0x0708, 0x0000, 0xd94c, 0x8009, 0x009a, 0x0000, 0x0708, 0x0000, 0xd940, 0x8009, 0x00a5, 0x0000, 0x0708, 0x0000, 0xd934, 0x8009, 0x00a6, 0x0000, 0x0708, 0x0000, 0xd928, 0x8009, 0x00b6, 0x0000, 0x0708, 0x0000, 0xd91c, 0x8009, 0x00be, 0x0000, 0x0708, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000};

static uint32 DeltaScale(uint32 step)
{
    if (step < 64)
        return anim_step_scales[step];
    if (step < 198)
        return initial_step_overflow_scales[step - 64];
    // steps 198 through 255 alias the live voice selection flags
    return voice_stream.rows[step - 198];
}

static const LoadedArchiveFile &AnimationFile(uint32 address)
{
    const LoadedArchiveFile &file = level_res.AssetFile(address);
    if (!file.data || address - file.address >= file.bytes)
        abort();
    return file;
}

void AnimationSamples::Begin(uint32 samples)
{
    const LoadedArchiveFile &file = AnimationFile(samples);
    uint32 offset = samples - file.address;
    if (offset & 1)
        abort();
    words = (const uint16 *)file.data;
    length = file.bytes / 2;
    position = offset / 2;
    address = file.address;
}

uint16 AnimationSamples::Read(uint32 offset) const
{
    uint32 index = position + offset;
    if (index >= length)
        abort();
    return words[index];
}

uint32 AnimationBitReader::Initialize(const uint32 *data, uint32 words, uint32 bit_offset)
{
    FUNCTION_MARKER(0x80030a2c, "SLUS_008.06");
    uint32 word_offset = (uint32)((sint32)bit_offset >> 5);
    if (word_offset >= words)
        abort();
    cursor = data + word_offset;
    end = data + words;
    uint32 bits = 32 - (bit_offset & 31);
    uint32 value = *cursor;
    remaining = bits;
    word = value >> (bit_offset & 31);
    return bits;
}

uint32 AnimationBitReader::Read()
{
    FUNCTION_MARKER(0x80030a64, "SLUS_008.06");
    if (!cursor)
        return 0;
    uint32 old_word = word;
    uint32 bits = remaining;
    uint32 result = old_word & 7;
    bits -= 3;
    word = old_word >> 3;
    remaining = bits;
    if ((sint32)bits > 0)
        return result;
    if (++cursor == end)
        abort();
    uint32 next = *cursor;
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
    uint32 count = (uint32)(sint32)clip->frame_count;
    uint32 bytes = count << 1;
    samples.position += bytes >> 1;
    return bytes;
}

uint32 AnimationChannelDecoder::DecodeConstant(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030ec8, "SLUS_008.06");
    uint32 value = samples.Read(0);
    destination.accumulator = (uint16)value;
    ++samples.position;
    value = destination.accumulator;
    destination.read = &AnimationChannelReader::ReadConstant;
    value = (uint32)((sint32)(value << 19) >> 19);
    destination.accumulator = (uint16)value;
    return 0x80030c10;
}

uint32 AnimationChannelDecoder::DecodeDelta(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f00, "SLUS_008.06");
    uint32 value = (uint8)samples.Read(0);
    destination.step_or_phase = (uint16)value;
    value = samples.Read(1);
    destination.read = &AnimationChannelReader::ReadDelta;
    destination.accumulator = (uint16)value;
    uint32 count = (uint32)(sint32)clip->frame_count;
    uint32 bytes = ((uint32)((sint32)(count + 2) >> 2) << 1) + 4;
    samples.position += bytes >> 1;
    return bytes;
}

uint32 AnimationChannelDecoder::DecodeSegments(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f58, "SLUS_008.06");
    uint32 header = samples.Read(0);
    uint32 value = samples.Read(1);
    destination.step_or_phase = 0;
    destination.read = &AnimationChannelReader::ReadSegments;
    destination.accumulator = (uint16)value;
    samples.position += header & 0xfff;
    return samples.address + (samples.position << 1);
}

uint32 AnimationChannelDecoder::Decode(AnimationChannel &destination)
{
    FUNCTION_MARKER(0x80030f94, "SLUS_008.06");
    uint32 header = samples.Read(0);
    uint32 selector = (header >> 12) & 14;
    if (selector == 14)
        selector = 0;
    switch (selector)
    {
        case 0:
            return DecodeSamples(destination);
        case 2:
            return DecodeConstant(destination);
        case 4:
            return DecodeDelta(destination);
        case 6:
            return DecodeSegments(destination);
        default:
            // selectors 8, 10 and 12 point into the adjacent ambient voice table
            static const uint32 unresolved_targets[3] = {0xffffffff, 0x8009d9e8, 1800};
            uint32 target = unresolved_targets[(selector - 8) >> 1];
            return DispatchFailure("model decoder", target);
    }
}

uint32 AnimationChannelReader::Read()
{
    FUNCTION_MARKER(0x80030B54, "SLUS_008.06");
    if (!block || !block->values[index].read)
        return DispatchFailure("channel value", 0);
    uint32 value = (this->*block->values[index].read)();
    if (++index == 8)
    {
        block = block->next;
        index = 0;
    }
    return (uint32)((sint32)(value << 16) >> 16);
}

uint32 AnimationChannelReader::ReadSamples()
{
    FUNCTION_MARKER(0x80030bdc, "SLUS_008.06");
    uint32 sample = (uint32)(sint32)(sint16)end_frame;
    uint32 count = (uint32)(sint32)clip->frame_count;
    uint32 value = samples.Read(sample);
    samples.position += count;
    return (uint32)(sint32)(sint16)(value & 0xffff);
}

uint32 AnimationChannelReader::ReadConstant()
{
    FUNCTION_MARKER(0x80030c10, "SLUS_008.06");
    AnimationChannel &state = block->values[index];
    ++samples.position;
    return (uint32)(sint32)(sint16)state.accumulator;
}

uint32 AnimationChannelReader::ReadDelta()
{
    FUNCTION_MARKER(0x80030c2c, "SLUS_008.06");
    AnimationChannel &state = block->values[index];
    uint32 position = (uint32)(sint32)(sint16)start_frame;
    sint32 limit = (sint16)end_frame;
    uint32 accumulator = state.accumulator;
    uint32 step = state.step_or_phase;
    while ((sint32)position < limit)
    {
        uint32 word_offset = (uint32)((sint32)position >> 2);
        uint32 word = samples.Read(2 + word_offset);
        uint32 packed = word >> ((position & 3) << 2);
        uint32 nibble = packed & 15;
        uint32 change = (uint8)anim_step_changes[nibble];
        uint32 scale = DeltaScale(step);
        step += (uint32)(sint32)(sint8)(change & 0xff);
        if ((sint32)(step << 16) < 0)
            step = 0;
        if ((sint32)(sint16)(step & 0xffff) >= 64)
            step = 63;
        bool subtract = (packed & 8) != 0;
        if (subtract)
            nibble = packed & 7;
        uint32 mag = scale >> 3;
        if ((nibble & 4) != 0)
            mag = scale + (scale >> 3);
        if ((nibble & 2) != 0)
            mag += scale >> 1;
        if ((nibble & 1) != 0)
            mag += (scale >> 2) + (scale & 1);
        accumulator = subtract ? accumulator - mag : accumulator + mag;
        ++position;
    }
    state.step_or_phase = (uint16)step;
    state.accumulator = (uint16)accumulator;
    uint32 count = (uint32)(sint32)clip->frame_count;
    uint32 bytes = ((uint32)((sint32)(count + 2) >> 2) << 1) + 4;
    samples.position += bytes >> 1;
    return (uint32)(sint32)(sint16)(accumulator & 0xffff);
}

uint32 AnimationChannelReader::ReadSegments()
{
    FUNCTION_MARKER(0x80030d8c, "SLUS_008.06");
    uint32 position = (uint32)(sint32)(sint16)start_frame;
    AnimationChannel &state = block->values[index];
    uint32 header = samples.Read(0);
    uint32 saved = state.step_or_phase;
    uint32 bytes = (header & 0xfff) << 1;
    uint32 seg = (uint32)((sint32)(saved << 16) >> 21);
    uint32 phase = saved & 31;
    sint32 limit = (sint16)end_frame;
    // a completed segment can end exactly at the file boundary
    if ((sint32)position >= limit && phase == 0)
    {
        samples.position += bytes >> 1;
        return (uint32)(sint32)(sint16)state.accumulator;
    }
    uint32 entry = samples.Read(2 + seg);
    uint32 delta = (uint32)((sint32)(entry << 16) >> 21);
    uint32 duration = entry & 31;
    if ((sint32)position < limit)
    {
        ++phase;
        bool again;
        do
        {
            if ((phase & 0xffff) == duration)
            {
                ++seg;
                uint32 accumulator = state.accumulator;
                state.accumulator = (uint16)(accumulator + delta);
                phase = 0;
                if ((sint32)position + 1 < limit)
                {
                    uint32 offset = (uint32)(sint32)(sint16)seg;
                    entry = samples.Read(2 + offset);
                    duration = entry & 31;
                    delta = (uint32)((sint32)(entry << 16) >> 21);
                }
            }
            limit = (sint16)end_frame;
            ++position;
            again = (sint32)position < limit;
            ++phase;
        } while (again);
        --phase;
    }
    state.step_or_phase = (uint16)(phase | (seg << 5));
    samples.position += bytes >> 1;
    uint32 fraction = phase & 0xffff;
    if (fraction == 0)
        return (uint32)(sint32)(sint16)state.accumulator;
    uint32 product = fraction * delta;
    uint32 adjustment = duration != 0 ? (uint32)((sint32)product / (sint32)duration) : ((sint32)product < 0 ? uint32(1) : uint32(0xffffffff));
    uint32 accumulator = state.accumulator;
    uint32 result = accumulator + adjustment;
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

AnimationPools anim_pools;

ObjectAnimation &ObjectSlot::AnimationBinding()
{
    if (this != &object_pool.timed_slot)
        return animation;
    DispatchFailure("animation owner", links.token.identity);
    return player_lifecycle.default_slot.animation;
}

void ObjectAnimation::Reset()
{
    const ObjectAnimation empty = {0, 0, 0};
    *this = empty;
}

uint32 AnimationBlockPool::Initialize(uint32 count, uint32 block_bytes)
{
    FUNCTION_MARKER(0x8007633c, "SLUS_008.06");
    // preserve level allocation order and the original release result
    game_progress.mempack.Allocate(count * block_bytes);
    idx_base = game_progress.mempack.Allocate(count * 2);
    capacity = count;
    return Reset();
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

uint32 AnimationPools::Initialize()
{
    FUNCTION_MARKER(0x80030414, "SLUS_008.06");
    player_lifecycle.default_slot.animation.Reset();
    for (uint32 index = 0; index < ObjectPool::capacity; ++index)
    {
        object_pool.slots[index].animation.Reset();
    }
    channel_pool.Initialize(128, 68);
    return mask_pool.Initialize(96, 20);
}

uint32 AnimationBlockPool::Acquire()
{
    FUNCTION_MARKER(0x800763e0, "SLUS_008.06");
    if (used >= capacity)
        return DispatchFailure("animation block allocation", used);
    return free_indices[used++];
}

uint32 AnimationBlockPool::Release(uint32 index)
{
    FUNCTION_MARKER(0x80076418, "SLUS_008.06");
    if (!used || index >= capacity)
        return DispatchFailure("animation block release", index);
    free_indices[--used] = (uint16)index;
    return idx_base + used * 2;
}

uint32 AnimationPools::ReleaseMasks(AnimationMasks *head, uint32 result)
{
    FUNCTION_MARKER(0x800309a4, "SLUS_008.06");
    while (head)
    {
        result = mask_pool.Release((uint32)(head - mask_blocks));
        head = head->next;
    }
    return result;
}

uint32 AnimationPools::ReleaseChannels(AnimationChannels *head, uint32 result)
{
    FUNCTION_MARKER(0x800309e8, "SLUS_008.06");
    while (head)
    {
        result = channel_pool.Release((uint32)(head - channel_blocks));
        head = head->next;
    }
    return result;
}

uint32 ObjectAnimation::Release(uint32 result)
{
    FUNCTION_MARKER(0x800305b0, "SLUS_008.06");
    result = anim_pools.ReleaseChannels(channels, result);
    result = anim_pools.ReleaseMasks(masks, result);
    channels = 0;
    masks = 0;
    return result;
}

uint32 LevelResource::MaximumAnimationChannels() const
{
    FUNCTION_MARKER(0x80030aec, "SLUS_008.06");
    sint32 maximum = 0;
    for (sint32 index = 0; index < anim_count; ++index)
    {
        const AnimationClip *rec = FindAnimation(index);
        if (rec != 0)
        {
            sint32 candidate = rec->channel_count;
            if (candidate > maximum)
                maximum = candidate;
        }
    }
    return (uint32)maximum;
}

struct AnimationWriter
{
    AnimationMasks *masks;
    AnimationChannels *channels;
    uint32 mask_idx;
    uint32 channel_idx;

    explicit AnimationWriter(ObjectAnimation &animation) : masks(animation.masks), channels(animation.channels), mask_idx(0), channel_idx(0)
    {
    }

    void DecodeSegment(AnimationChannelDecoder &decoder, uint16 bits)
    {
        if (!masks)
        {
            DispatchFailure("animation masks", mask_idx);
            return;
        }
        masks->values[mask_idx] = bits;
        while (bits != 0)
        {
            if (bits & 1)
            {
                if (!channels)
                {
                    DispatchFailure("animation channels", channel_idx);
                    return;
                }
                decoder.Decode(channels->values[channel_idx]);
                if (++channel_idx == 8)
                {
                    channels = channels->next;
                    channel_idx = 0;
                }
            }
            bits >>= 1;
        }
        if (++mask_idx == 8)
        {
            masks = masks->next;
            mask_idx = 0;
        }
    }
};

uint32 ObjectAnimation::InitializeChannels(const LevelModel &model, const AnimationClip &clip)
{
    FUNCTION_MARKER(0x80030710, "SLUS_008.06");
    AnimationBitReader x_reader;
    AnimationBitReader y_reader;
    AnimationBitReader z_reader;
    uint32 bit_offset = 8;
    AnimationWriter writer(*this);
    uint32 count = (uint32)(sint32)model.seg_count;
    const LoadedArchiveFile &file = AnimationFile(clip.masks);
    uint32 offset = clip.masks - file.address;
    if ((offset & 3) || file.bytes - offset < 4)
        abort();
    const uint32 *data = (const uint32 *)(file.data + offset);
    uint32 words = (file.bytes - offset) / 4;
    uint32 stride = (count * uint32(3) + 7) & 0xfffffff8;
    uint32 flags = (uint8)data[0];
    if ((flags & 1) != 0)
    {
        x_reader.Initialize(data, words, 8);
        bit_offset = stride + 8;
    }
    else
        x_reader.cursor = 0;
    if ((flags & 2) != 0)
    {
        uint32 start = bit_offset;
        bit_offset += stride;
        y_reader.Initialize(data, words, start);
    }
    else
        y_reader.cursor = 0;
    if ((flags & 4) != 0)
    {
        z_reader.Initialize(data, words, bit_offset);
    }
    else
        z_reader.cursor = 0;
    AnimationChannelDecoder decoder;
    decoder.clip = &clip;
    uint32 result = clip.samples;
    decoder.samples.Begin(result);
    sint32 length = model.seg_count;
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

void ObjectAnimation::AllocateMasks(sint32 segs)
{
    FUNCTION_MARKER(0x80030900, "SLUS_008.06");
    AnimationMasks **link = &masks;
    while (segs > 0)
    {
        *link = &anim_pools.mask_blocks[anim_pools.mask_pool.Acquire()];
        link = &(*link)->next;
        segs -= 8;
    }
    *link = 0;
}

void ObjectAnimation::AllocateChannels()
{
    FUNCTION_MARKER(0x80030954, "SLUS_008.06");
    AnimationChannels **link = &channels;
    sint32 remaining = channel_capacity;
    while (remaining > 0)
    {
        *link = &anim_pools.channel_blocks[anim_pools.channel_pool.Acquire()];
        link = &(*link)->next;
        remaining -= 8;
    }
    *link = 0;
}

uint32 ObjectSlot::AllocateAnimation()
{
    FUNCTION_MARKER(0x80030454, "SLUS_008.06");
    uint32 desc = state.render.resource;
    const LevelResource &resource = *level_res.Resource(desc);
    uint32 model = resource.ModelEntry(0);
    uint32 maximum = resource.MaximumAnimationChannels();
    animation.channel_capacity = (sint16)maximum;
    if ((anim_pools.channel_pool.capacity - anim_pools.channel_pool.used) * 8 < maximum)
        return 0;
    const LevelModel &geometry = level_res.Model(model);
    sint32 segs = geometry.seg_count;
    if ((sint32)((anim_pools.mask_pool.capacity - anim_pools.mask_pool.used) * 8) < segs)
        return 0;
    animation.AllocateMasks(segs);
    animation.AllocateChannels();
    animation.InitializeChannels(geometry, resource.AnimationAt(0));
    return 1;
}

void ObjectSlot::SelectAnimation(uint32 model, const AnimationClip &clip)
{
    FUNCTION_MARKER(0x80030520, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    const AnimationClip *sel = &clip;
    sint32 channels = clip.channel_count;
    sint32 needed = channels + 7;
    if (needed < 0)
        needed = channels + 14;
    ObjectAnimation &binding = AnimationBinding();
    sint32 capacity = binding.channel_capacity;
    sint32 available = capacity + 7;
    if (available < 0)
        available = capacity + 14;
    if ((available >> 3) < (needed >> 3))
    {
        uint32 previous = actor.prev_pose.animation;
        uint32 desc = actor.resource;
        actor.pose.animation = (uint16)(previous);
        sel = &level_res.Resource(desc)->AnimationAt(previous);
    }
    actor.prev_pose.animation = (uint16)(actor.pose.animation);
    binding.InitializeChannels(level_res.Model(model), *sel);
    actor.prev_pose.frame = (sint16)(0);
}

void ObjectSlot::RewindAnimation(uint32 model, const AnimationClip &clip)
{
    FUNCTION_MARKER(0x800305E8, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    ObjectAnimation &binding = AnimationBinding();
    AnimationWriter writer(binding);
    AnimationChannelDecoder decoder;
    decoder.clip = &clip;
    decoder.samples.Begin(clip.samples);
    sint32 count = level_res.Model(model).seg_count;
    for (sint32 index = 0; index < count; ++index)
    {
        if (!writer.masks)
        {
            DispatchFailure("animation rewind", links.token.identity);
            return;
        }
        writer.DecodeSegment(decoder, writer.masks->values[writer.mask_idx]);
    }
    actor.prev_pose.frame = (sint16)(0);
}

void CopySegmentMatrix(MATRIX &destination, const MATRIX &source)
{
    // copy the scale flag too, including when a segment reuses its own slot
    memmove(&destination, &source, sizeof(destination));
}

static void BuildSegmentRotation(const sint16 *rotation, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005BC88, "SLUS_008.06");
    uint32 x = rotation[0];
    uint32 y = rotation[1];
    uint32 z = rotation[2];
    BuildSegmentRotationX(x, matrix);
    if (y != 0)
        RotateMatrixRowsY(y, matrix);
    if (z != 0)
        RotateMatrixRowsZ(z, matrix);
}

class SegmentRotationCursor
{
    const SegmentRotation *current;
    const SegmentRotation *end;

public:
    explicit SegmentRotationCursor(const SegmentRotationSource &source) : current(0), end(0)
    {
        if (source.count)
        {
            current = source.commands;
            end = current + source.count;
        }
    }

    bool Active() const
    {
        return current != 0;
    }

    void Apply(uint32 selector, MATRIX &output)
    {
        if (!current || (uint32)(sint16)current->selector != selector)
            return;
        if (current->x != 0)
            RotateMatrixRowsX((uint32)current->x, output);
        if (current->y != 0)
            RotateMatrixRowsY((uint32)current->y, output);
        if (current->z != 0)
            RotateMatrixRowsZ((uint32)current->z, output);
        ++current;
        if (current == end || current->selector == 0xffff)
            current = 0;
    }
};

void ObjectSlot::BuildAnimatedSegments(uint32 desc, SegmentMatrixSlot dst, uint32 model)
{
    FUNCTION_MARKER(0x800328A0, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 scaled = 0;
    uint32 scale[3];
    uint32 anim_idx = actor.pose.animation;
    const LevelResource &asset = *level_res.Resource(desc);
    sint32 anim_count = asset.anim_count;
    SegmentRotationCursor rots(actor.rot_commands);
    uint32 count_bits = (uint16)asset.anim_count;
    if ((sint32)anim_idx >= anim_count)
        actor.pose.animation = (uint16)(count_bits - 1);
    anim_idx = actor.pose.animation;
    const AnimationClip &clip = asset.AnimationAt(anim_idx);
    sint32 requested_frame = actor.pose.frame;
    sint32 frame_count = clip.frame_count;
    uint32 frame_bits = (uint16)clip.frame_count;
    if (requested_frame >= frame_count)
        actor.pose.frame = (sint16)(frame_bits - 1);
    uint32 sel = actor.pose.animation;
    uint32 previous = actor.prev_pose.animation;
    if (sel != previous)
        SelectAnimation(model, clip);
    requested_frame = actor.pose.frame;
    sint32 prev_frame = actor.prev_pose.frame;
    if (requested_frame < prev_frame)
        RewindAnimation(model, clip);
    AnimationChannelReader reader;
    reader.clip = &clip;
    reader.samples.Begin(clip.samples);
    reader.start_frame = (uint16)actor.prev_pose.frame;
    uint32 cur_frame = (uint16)actor.pose.frame;
    ObjectAnimation &binding = AnimationBinding();
    reader.end_frame = (uint16)cur_frame;
    reader.index = 0;
    reader.block = binding.channels;
    AnimationMasks *masks = binding.masks;
    uint32 mask_idx = 0;
    cur_frame = (uint16)actor.pose.frame;
    SegmentMatrixSlot prior = actor.matrices;
    actor.prev_pose.frame = (sint16)(cur_frame);
    actor.prev_matrices = prior;
    const LevelModel &geometry = level_res.Model(model);
    uint32 count = (uint16)geometry.seg_count;
    bool use_scratch = count < 0x17;
    uint32 slots = geometry.seg_count > 0 ? count + 1 : 1;
    MATRIX *transforms = use_scratch ? geometry_workspace.segs.transforms : game_progress.frame_buffers.MatrixSpan(dst, slots);
    MATRIX &root = transforms[0];
    sint32 rot_z = actor.pose.angles.euler.z;
    actor.matrices = dst.Advance(1);
    if (rot_z != 0 || actor.pose.angles.euler.x != 0 || actor.pose.angles.euler.y != 0)
        BuildRotationMatrix(actor.pose.angles.euler.x, actor.pose.angles.euler.y, actor.pose.angles.euler.z, root);
    else
    {
        ResetUnscaledRotation(root);
    }
    if (actor.pose.scale.xyz.z != 0x1000 || actor.pose.scale.xyz.x != 0x1000 || actor.pose.scale.xyz.y != 0x1000)
    {
        scale[0] = (uint32)actor.pose.scale.xyz.x;
        scale[1] = (uint32)actor.pose.scale.xyz.y;
        uint32 scale_z = (uint32)actor.pose.scale.xyz.z;
        scaled = 1;
        scale[2] = scale_z;
        ScaleRotationColumns(root, scale);
    }
    root.t[0] = actor.pose.pos.xyz.x;
    root.t[1] = actor.pose.pos.xyz.y;
    root.t[2] = actor.pose.pos.xyz.z;
    sint32 seg_count = geometry.seg_count;
    uint32 records = geometry.segs;
    uint32 seg_idx = 0;
    if (seg_count > 0)
    {
        uint32 seg = records;
        do
        {
            if (!masks)
            {
                DispatchFailure("animation segment", links.token.identity);
                return;
            }
            uint32 mask = masks->values[mask_idx];
            const ModelSegment &bone = level_res.Segment(seg);
            MATRIX &output = transforms[seg_idx + 1];
            MATRIX &parent_matrix = transforms[bone.parent + 1];
            if ((mask & 0x1c7) != 0 || rots.Active())
            {
                if ((mask & 7) != 0)
                {
                    sint16 angles[3];
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        uint32 angle = (mask & (1u << axis)) != 0 ? reader.Read() : 0;
                        angles[axis] = (sint16)angle;
                    }
                    BuildSegmentRotation(angles, output);
                }
                else
                {
                    ResetUnscaledRotation(output);
                }
                rots.Apply(seg_idx, output);
                if ((mask & 0x1c0) != 0)
                {
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        if ((mask & (0x40u << axis)) != 0)
                        {
                            uint32 value = reader.Read();
                            value = (uint32)((sint32)(value << 16) >> 14);
                            scale[axis] = value;
                            if (value != 0x1000)
                                scaled = 1;
                        }
                        else
                            scale[axis] = 0x1000;
                    }
                    if (scaled != 0)
                        ScaleRotationColumns(output, scale);
                }
                MulMatrix2(&parent_matrix, &output);
                rots.Apply(seg_idx + 0x1000, output);
                if ((bone.flags & 3) != 0)
                {
                    actor.pose.OrientSegment(bone, output, output, scaled ? scale : 0);
                }
                SetMatrixScaleFlag(output, (uint16)scaled);
            }
            else
            {
                CopySegmentMatrix(output, parent_matrix);
            }
            if ((mask & 0x38) != 0)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value;
                    if ((mask & (8u << axis)) != 0)
                        value = reader.Read();
                    else
                        value = (uint16)bone.translation.component[axis];
                    geometry_workspace.segs.translation.component[axis] = (sint16)value;
                }
            }
            SetRotMatrix(&parent_matrix);
            bool animated_translation = (mask & 0x38) != 0;
            xport_gte_write_data(0, animated_translation ? geometry_workspace.segs.translation.packed[0] : bone.PackedXY());
            xport_gte_write_data(1, animated_translation ? geometry_workspace.segs.translation.packed[1] : bone.PackedZParent());
            xport_gte_execute(0x486012);
            output.t[0] = (sint32)xport_gte_read_data(25);
            output.t[1] = (sint32)xport_gte_read_data(26);
            output.t[2] = (sint32)xport_gte_read_data(27);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                output.t[axis] = (sint32)((uint32)output.t[axis] + (uint32)parent_matrix.t[axis]);
            }
            seg += 0x18;
            if (++mask_idx == 8)
            {
                masks = masks->next;
                mask_idx = 0;
            }
            seg_count = geometry.seg_count;
            ++seg_idx;
        } while ((sint32)seg_idx < seg_count);
    }
    if (use_scratch)
    {
        seg_count = geometry.seg_count;
        seg_idx = 0;
        if (seg_count >= 0)
        {
            MATRIX *saved = game_progress.frame_buffers.MatrixSpan(dst, (uint32)(seg_count + 1));
            do
            {
                CopySegmentMatrix(saved[seg_idx], transforms[seg_idx]);
                seg_count = geometry.seg_count;
                ++seg_idx;
            } while (seg_count >= (sint32)seg_idx);
        }
    }
}
