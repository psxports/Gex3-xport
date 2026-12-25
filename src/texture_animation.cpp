#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static const uint32 g3_animation_costume_names[4] = {
    0x76786567,
    0x5f746c6f,
    0x66786567,
    0x5f5f796c,
};

static uint32 g3_character_animation_phase;

void G3InitializeCharacterAnimation()
{
    g3_character_animation_phase = 0;
}

static uint32 SelectTextureFrame(uint32 time, uint32 duration, uint32 frames)
{
    uint32 quotient = duration == 0 ? 0xffffffff : time / duration;
    return frames == 0 ? quotient : quotient % frames;
}

uint32 AnimateModelTextures(uint32 sequence, uint32 time, uint32 *second_glyph, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x80034fa4, "SLUS_008.06");
    if (sequence == 0 || time == 0xffffffff)
        return 0xffffffff;
    uint32 count = r_u32(sequence);
    if (third_glyph != 0)
        *third_glyph = 0;
    if ((sint32)count <= 0)
        return count;
    uint32 entry = sequence + 4;
    uint32 index = 0;
    do
    {
        uint32 duration = r_u32(entry + 8);
        uint32 frames = r_u32(entry + 4);
        uint32 selected = SelectTextureFrame(time, duration, frames);
        uint32 destination = r_u32(entry);
        uint32 source = destination + (selected << 4) + 0x10;
        for (uint32 word = 0; word < 4; ++word)
        {
            uint32 value = r_u32(source + word * 4);
            w_u32(destination + word * 4, value);
        }
        entry += 12;
        ++index;
        count = r_u32(sequence);
        if (second_glyph != 0)
            *second_glyph = entry + 4;
        if (third_glyph != 0)
            *third_glyph = index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

typedef char TextureMoveSizeCheck[sizeof(DR_MOVE) == 24 ? 1 : -1];

static uint32 QueueTextureMoves(uint32 sequence, uint32 time, uint32 packets, uint32 order_table)
{
    FUNCTION_MARKER(0x80035044, "SLUS_008.06");
    uint32 packet = r_u32(packets + 4);
    uint32 count = r_u32(sequence);
    uint32 order_index = game_progress.ordering_bucket_count;
    uint32 end = r_u32(packets + 8);
    uint32 order = order_table + (order_index << 2) - 4;
    uint32 result = count * 96;
    if (packet < end - result && sequence != 0 && (sint32)count > 0)
    {
        uint32 entry = sequence;
        uint32 index = 0;
        do
        {
            uint32 row = r_u32(entry + 4);
            uint32 duration = r_u32(row + 0x1c);
            uint32 frames = r_u32(row + 0x18);
            uint32 selected = SelectTextureFrame(time, duration, frames);
            uint32 frame = row + (selected << 3) + 0x20;
            for (uint32 part = 0; part < 2; ++part)
            {
                uint32 cached;
                uint32 value;
                if (part == 0)
                {
                    cached = r_u32(row + 0x10);
                    value = r_u32(frame);
                }
                else
                {
                    value = r_u32(frame + 4);
                    cached = r_u32(row + 0x14);
                }
                if (value != cached)
                {
                    DR_MOVE *move = (DR_MOVE *)psx_addr(packet, sizeof(DR_MOVE));
                    move->code[0] = 0x01000000;
                    move->code[1] = 0x80000000;
                    move->code[2] = r_u32(frame + part * 4);
                    move->code[3] = r_u32(row + part * 8);
                    move->code[4] = r_u32(row + part * 8 + 4);
                    move->tag = (r_u32(order) & 0xffffff) | 0x05000000;
                    w_u32(order, packet & 0xffffff);
                    value = r_u32(frame + part * 4);
                    w_u32(row + 0x10 + part * 4, value);
                    value = r_u32(packets);
                    packet += sizeof(DR_MOVE);
                    w_u32(packets, value + 1);
                }
            }
            count = r_u32(sequence);
            ++index;
            result = (sint32)index < (sint32)count ? 1 : 0;
            entry += 4;
        } while (result != 0);
    }
    w_u32(packets + 4, packet);
    return result;
}

void GameProgress::AnimateFrameTextures(uint32 game)
{
    FUNCTION_MARKER(0x80026018, "SLUS_008.06");
    uint32 time = render_frames;
    uint32 scene = r_u32(game + 0x48);
    uint32 packets = frame_buffers.active_packets;
    uint32 order_table = frame_buffers.active_order_table;
    uint32 level = r_u32(scene);
    texture_animation_stage = 1;
    uint32 sequence = r_u32(level + 0x48);
    QueueTextureMoves(sequence, time, packets, order_table);
    sequence = r_u32(scene + 0x84);
    time = render_frames;
    packets = frame_buffers.active_packets;
    QueueTextureMoves(sequence, time, packets, order_table);
    texture_animation_stage = 1;
}

static uint32 SelectEyeTexture(uint32 object, uint32 selection)
{
    FUNCTION_MARKER(0x80043D98, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 data = r_u32(object + 0x24);
    uint32 model = r_u32(models);
    uint32 result = r_u32(data + 0x1a8);
    uint32 owner = named_resources.Get(G3ResourceGexeyes);
    bool matches = model == result;
    if (!matches)
    {
        result = r_u32(data + 0x1a4);
        matches = model == result;
    }
    if (matches)
    {
        result = level_resources.Model(model).texture_animation;
        if (result != 0)
        {
            uint32 kind = r_u32(result);
            result = (sint32)selection < 2 ? 1 : 0;
            if (kind != 3 && result == 0)
                selection = 0;
        }
    }
    if (owner != 0)
    {
        models = level_resources.Resource(owner)->models;
        model = r_u32(models);
        uint32 sequence = level_resources.Model(model).texture_animation;
        AnimateModelTextures(sequence, selection, 0, 0);
        models = level_resources.Resource(owner)->models;
        model = r_u32(models + 4);
        sequence = level_resources.Model(model).texture_animation;
        result = AnimateModelTextures(sequence, selection, 0, 0);
    }
    w_u16(object + 0x9e, selection);
    return result;
}

uint32 UpdateCharacterTextures(uint32 object, uint32 game, uint32 data)
{
    FUNCTION_MARKER(0x8006C498, "SLUS_008.06");
    uint32 first = r_u32(game + 0x68c0);
    uint32 expected = g3_animation_costume_names[0];
    bool special = false;
    if (first == expected)
    {
        uint32 second = r_u32(game + 0x68c4);
        expected = g3_animation_costume_names[1];
        special = second == expected;
    }
    if (!special)
    {
        expected = g3_animation_costume_names[2];
        if (first == expected)
        {
            uint32 second = r_u32(game + 0x68c4);
            expected = g3_animation_costume_names[3];
            special = second == expected;
        }
    }
    if (special)
    {
        uint32 result = r_u16(object + 0x9e) + 1;
        w_u16(object + 0x9e, result);
        return result;
    }
    uint32 animation = r_u16(object + 0x6e);
    uint32 table = r_u32(data + 0x3c);
    uint32 events = r_u32(table + (animation << 2));
    if (events != 0)
    {
        uint32 key = r_s16(object + 0x5e);
        uint32 event = r_u8(events + key);
        if (event != 95)
        {
            uint32 selection = event == 67 ? 1 : event == 72 ? 2 : 0;
            return SelectEyeTexture(object, selection);
        }
    }
    uint32 phase = g3_character_animation_phase;
    if (phase != 0)
    {
        uint32 next = phase - 1;
        g3_character_animation_phase = next;
        if (next == 2)
            return SelectEyeTexture(object, 1);
        if (next == 1)
            return SelectEyeTexture(object, 2);
        if (next == 0)
            return SelectEyeTexture(object, 0);
        return 1;
    }
    uint32 random = game_random.Next();
    if ((random & 31) == 0)
    {
        SelectEyeTexture(object, 1);
        g3_character_animation_phase = 3;
        return 3;
    }
    return SelectEyeTexture(object, 0);
}
