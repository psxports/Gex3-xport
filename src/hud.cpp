#include <stdlib.h>
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_selection.h"

struct G3ResultStringSource
{
    const uint8 *native_text;
    uint32 original_address;
};

static sint32 G3ResultStringArgument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    if (kind != PSX_FORMAT_STRING_REFERENCE)
        return 0;
    const G3ResultStringSource *source = (const G3ResultStringSource *)context;
    static char empty[] = "";
    if (source->native_text != 0)
        argument->reference = xport_host_ref((void *)source->native_text);
    else
        argument->reference = source->original_address != 0 ? xport_guest_ref(source->original_address) : xport_host_ref(empty);
    argument->value = source->original_address;
    return 1;
}

void HudState::Clear()
{
    const HudCounter empty = {};
    for (uint32 index = 0; index < 12; ++index)
    {
        counters[index] = empty;
    }
}

uint32 HudState::Reset()
{
    FUNCTION_MARKER(0x80046ad0, "SLUS_008.06");
    for (uint32 index = 0; index < 12; ++index)
    {
        counters[index].phase = HudCounter::hidden;
        counters[index].displayed = 0;
    }
    return 0;
}

uint32 HudState::Hide(uint32 index)
{
    FUNCTION_MARKER(0x80046B00, "SLUS_008.06");
    counters[index].phase = HudCounter::hidden;
    return 4;
}

uint32 HudState::Disable(uint32 index)
{
    FUNCTION_MARKER(0x80046b1c, "SLUS_008.06");
    counters[index].phase = HudCounter::disabled;
    return 5;
}

uint32 HudState::HideAll()
{
    FUNCTION_MARKER(0x80046B38, "SLUS_008.06");
    for (uint32 index = 0; index < 12; ++index)
    {
        Hide(index);
    }
    return 0;
}

static uint32 CountLevelRewards(HudCounter &state, uint32 level)
{
    FUNCTION_MARKER(0x80047df4, "SLUS_008.06");
    if (level >= 28)
        level = 0;
    uint32 game = game_progress.game_root_address;
    uint32 bits = game_progress.ReadLevelMark(game, level);
    uint32 count = 0;
    while (bits != 0)
    {
        bits &= bits - 1;
        ++count;
    }
    game = game_progress.game_root_address;
    uint32 flags = game_progress.level_completion_flags;
    if ((flags & (uint32(1) << level)) != 0)
        ++count;
    // the level panel reuses counter animation fields for reward totals
    state.animation_step = (uint16)count;
    uint32 total = G3LevelCategory(level);
    state.horizontal_offset = (uint16)(total + 1);
    bits = (uint32)(sint32)(sint16)game_progress.ReadLevelItemMask(game, 0, level);
    count = 0;
    while (bits != 0)
    {
        bits &= bits - 1;
        ++count;
    }
    game = game_progress.game_root_address;
    state.angle = (uint16)count;
    uint32 result = game + level * 2;
    bits = (uint32)(sint32)(sint16)game_progress.ReadLevelItemMask(game, 1, level);
    count = 0;
    while (bits != 0)
    {
        result = bits - 1;
        bits &= result;
        ++count;
    }
    state.displayed = (uint16)count;
    return result;
}

uint32 HudState::Show(uint32 kind, uint32 value)
{
    FUNCTION_MARKER(0x80047ee4, "SLUS_008.06");
    HudCounter &state = counters[kind];
    sint32 phase = (sint16)state.phase;
    if (phase == HudCounter::disabled)
        return 5;
    if (phase == HudCounter::leaving || phase == HudCounter::hidden)
    {
        state.horizontal_offset = 144;
        uint32 elapsed = phase == HudCounter::leaving ? 72 - state.vertical_offset : 72;
        state.vertical_offset = (uint16)elapsed;
        state.phase = HudCounter::entering;
        state.animation_step = 0;
        if (kind == 6)
            state.vertical_offset = (uint16)(value << 2);
    }
    else if (phase == HudCounter::visible)
        state.hold_frames = 90;
    uint32 result = 11;
    if (kind == 11)
        result = CountLevelRewards(state, value);
    state.target = (uint16)value;
    if (kind == 0)
    {
        result = value - 1;
        state.target = (uint16)result;
    }
    return result;
}

uint32 HudState::ShowLevel(uint32 level)
{
    FUNCTION_MARKER(0x80047fc8, "SLUS_008.06");
    for (uint32 index = 0; index < 12; ++index)
    {
        HudCounter &state = counters[index];
        sint32 phase = (sint16)state.phase;
        if (level == 0xffffffff ? phase < 0 : phase > 0)
            state.phase = (uint16)(0 - (uint32)phase);
    }
    if (level == 0xffffffff)
    {
        counters[11].phase = HudCounter::disabled;
        return 5;
    }
    counters[11].phase = HudCounter::hidden;
    return Show(11, level);
}

uint32 HudState::CycleLevel(uint32 forward)
{
    FUNCTION_MARKER(0x8004806c, "SLUS_008.06");
    uint32 step = forward != 0 ? 1 : 0xffffffff;
    uint32 previous = (uint32)(sint16)counters[11].target;
    uint32 selected = previous + step;
    // the preceding zero is read when stepping back from level zero
    static const sint32 required_items[29] = {0, 1, 3, 5, 7, 9, 11, 13, 16, 19, 22, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 13, 22, 0};
    for (;;)
    {
        if ((sint32)selected < 11 || selected - 23 < 4)
        {
            sint32 available = (sint32)game_progress.item_count_c;
            sint32 required = selected + 1 < 29 ? required_items[selected + 1] : r_s32(0x8009e864 + selected * 4);
            if (available >= required)
                break;
        }
        else if (selected >= 28)
            break;
        selected += step;
    }
    if (selected >= 28)
        return 0;
    counters[11].target = (uint16)selected;
    ShowLevel(selected);
    return selected != previous ? 1 : 0;
}

typedef char IconTriangleSizeCheck[sizeof(POLY_FT3) == 32 ? 1 : -1];

static uint32 DrawTexturedIcon(uint32 x, uint32 y, const HudSprite &icon, uint32 resource, uint32 *second_glyph, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x8002151C, "SLUS_008.06");
    if (second_glyph != 0)
        *second_glyph = icon.original_address;
    if (third_glyph != 0)
        *third_glyph = resource;
    uint32 pool = game_progress.frame_buffers.active_packets;
    uint32 order = game_progress.frame_buffers.active_order_table;
    uint32 packet = r_u32(pool + 4);
    do
    {
        if (resource == 0)
            break;
        uint32 end = r_u32(pool + 8);
        if (packet >= end - 192)
            break;
        uint32 models = r_u32(resource + 0x0c);
        uint32 model = r_u32(models);
        uint32 time = icon.time;
        uint32 sequence = r_u32(model + 0x1c);
        AnimateModelTextures(sequence, time, second_glyph, third_glyph);
        models = r_u32(resource + 0x0c);
        model = r_u32(models);
        uint32 raw_count = r_u16(model + 4);
        sint32 half_count = (sint32)(sint16)raw_count / 2;
        uint32 index = icon.face;
        if ((sint32)index >= half_count)
            break;
        uint32 records = r_u32(model + 0x14);
        uint32 texture = r_u32(records + index * 24 + 8);
        if (second_glyph != 0)
            *second_glyph = texture;
        POLY_FT3 *triangles = (POLY_FT3 *)psx_addr(packet, 2 * sizeof(POLY_FT3));
        POLY_FT3 &upper = triangles[0];
        POLY_FT3 &lower = triangles[1];
        for (uint32 word = 0; word < 3; ++word)
        {
            upper.p[word].uv_attr = r_u32(texture + (word << 2));
        }
        uint32 bounds[4];
        for (uint32 pass = 0; pass < 4; ++pass)
        {
            uint32 offset = pass & 1;
            uint32 first = r_u8(texture + offset);
            uint32 second = r_u8(texture + offset + 4);
            uint32 third = r_u8(texture + offset + 8);
            uint32 selected;
            if (pass < 2)
                selected = first < second ? (first < third ? 0 : 8) : (second < third ? 4 : 8);
            else
                selected = second < first ? (third < first ? 0 : 8) : (third < second ? 4 : 8);
            bounds[pass] = r_u8(texture + offset + selected);
        }
        if (third_glyph != 0)
            *third_glyph = bounds[3];
        uint32 scale_y = icon.scale_y;
        uint32 product_y = (bounds[3] - bounds[1]) * scale_y;
        uint32 scale_x = icon.scale_x;
        uint32 product_x = (bounds[2] - bounds[0]) * scale_x;
        uint32 scaled_y = (uint32)((sint32)product_y >> 13) * 320;
        uint32 extent_x = (uint32)((sint32)product_x >> 13);
        if ((sint32)scaled_y < 0)
            scaled_y += 511;
        uint32 extent_y = (uint32)((sint32)scaled_y >> 9);
        sint32 mirror = (sint16)icon.mirror;
        if (mirror == 0 || mirror == 1)
        {
            upper.p[0].uv.u = (uint8)(mirror == 0 ? bounds[0] : bounds[2]);
            upper.p[0].uv.v = (uint8)(bounds[1]);
            upper.p[1].uv.u = (uint8)(mirror == 0 ? bounds[2] : bounds[0]);
            upper.p[1].uv.v = (uint8)(bounds[1]);
            upper.p[2].uv.u = (uint8)(mirror == 0 ? bounds[2] : bounds[0]);
            upper.p[2].uv.v = (uint8)(bounds[3]);
        }
        ((uint8 *)&upper.tag)[3] = 7;
        upper.rgbc.code = 0x25;
        if ((sint16)icon.translucent != 0)
            upper.rgbc.code = 0x27;
        upper.p[0].xy.x = (sint16)(x - extent_x);
        upper.p[1].xy.x = (sint16)(x + extent_x);
        upper.p[2].xy.x = (sint16)(x + extent_x);
        upper.p[0].xy.y = (sint16)(y - extent_y);
        upper.p[1].xy.y = (sint16)(y - extent_y);
        upper.p[2].xy.y = (sint16)(y + extent_y);
        uint32 depth = (sint16)game_text_state.ordering_depth;
        uint32 head = r_u32(order + (depth << 2));
        upper.tag = (head & 0x00ffffff) | 0x07000000;
        depth = (sint16)game_text_state.ordering_depth;
        w_u32(order + (depth << 2), packet & 0x00ffffff);
        pool = game_progress.frame_buffers.active_packets;
        uint32 primitives = r_u32(pool);
        w_u32(pool, primitives + 1);
        packet += sizeof(POLY_FT3);
        for (uint32 word = 0; word < 3; ++word)
        {
            lower.p[word].uv_attr = r_u32(texture + (word << 2));
        }
        mirror = (sint16)icon.mirror;
        if (mirror == 0 || mirror == 1)
        {
            lower.p[0].uv.u = (uint8)(mirror == 0 ? bounds[0] : bounds[2]);
            lower.p[0].uv.v = (uint8)(bounds[1]);
            lower.p[1].uv.u = (uint8)(mirror == 0 ? bounds[2] : bounds[0]);
            lower.p[1].uv.v = (uint8)(bounds[3]);
            lower.p[2].uv.u = (uint8)(mirror == 0 ? bounds[0] : bounds[2]);
            lower.p[2].uv.v = (uint8)(bounds[3]);
        }
        ((uint8 *)&lower.tag)[3] = 7;
        lower.rgbc.code = 0x25;
        if ((sint16)icon.translucent != 0)
            lower.rgbc.code = 0x27;
        lower.p[0].xy.y = (sint16)(y - extent_y);
        lower.p[1].xy.x = (sint16)(x + extent_x);
        lower.p[0].xy.x = (sint16)(x - extent_x);
        lower.p[1].xy.y = (sint16)(y + extent_y);
        lower.p[2].xy.x = (sint16)(x - extent_x);
        lower.p[2].xy.y = (sint16)(y + extent_y);
        depth = (sint16)game_text_state.ordering_depth;
        head = r_u32(order + (depth << 2));
        lower.tag = (head & 0x00ffffff) | 0x07000000;
        depth = (sint16)game_text_state.ordering_depth;
        w_u32(order + (depth << 2), packet & 0x00ffffff);
        pool = game_progress.frame_buffers.active_packets;
        primitives = r_u32(pool);
        w_u32(pool, primitives + 1);
        pool = game_progress.frame_buffers.active_packets;
        packet += sizeof(POLY_FT3);
        w_u32(pool + 4, packet);
    } while (false);
    uint32 count = game_text_state.command_count;
    uint32 result = count << 3;
    if (count < 511)
    {
        game_text_state.commands[count].command = 32;
        result = game_text_state.command_count + 1;
        game_text_state.command_count = result;
    }
    return result;
}

uint32 HudSprite::DrawResource(uint32 resource, uint32 *second_glyph, uint32 *third_glyph) const
{
    FUNCTION_MARKER(0x800214EC, "SLUS_008.06");
    return DrawTexturedIcon(x, y, *this, resource, second_glyph, third_glyph);
}

uint32 HudSprite::Draw(uint32 *second_glyph, uint32 *third_glyph) const
{
    FUNCTION_MARKER(0x80021A3C, "SLUS_008.06");
    return DrawResource(named_resources.Get(resource_index), second_glyph, third_glyph);
}

static uint32 DrawHudModel(uint32 x, uint32 y, uint32 model, uint32 scale, uint32 angle, uint32 restore, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80046b70, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x128;
    uint32 packets = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint16 angles[4] = {1110, 0, 0, 0};
    uint8 *rotation = (uint8 *)angles;
    uint32 matrices = game_progress.frame_buffers.matrix_cursor;
    uint32 vertices = game_progress.frame_buffers.vertices;
    uint32 count = (uint32)r_s16(model + 4);
    uint32 packet_limit = r_u32(packets + 8);
    uint32 source = r_u32(model + 8);
    uint32 cursor = r_u32(packets + 4);
    uint32 result = count * 48;
    if (cursor + result >= packet_limit)
        return result;
    count = (uint32)r_s16(model + 6);
    uint32 matrix_limit = game_progress.frame_buffers.matrix_limit;
    result = matrices + (count << 5) + 0x20;
    angle &= 0xfff;
    if (matrix_limit < result)
        return result;
    x -= 0x100;
    y -= 0x78;
    WriteLe16(rotation + 4, angle);
    MATRIX preview_matrix;
    WriteLe16((uint8 *)&preview_matrix + 18, r_u16(frame + 0x42));
    BuildRotationMatrix(rotation, (uint8 *)&preview_matrix);
    uint32 half_scale = (uint32)((sint32)(scale + (scale >> 31)) >> 1);
    uint32 scales[3];
    scales[2] = half_scale;
    scales[1] = scale;
    scales[0] = scale;
    G3Function8005ADF0((uint8 *)&preview_matrix, (const uint8 *)scales);
    WriteLe32((uint8 *)&preview_matrix + 20, (uint32)((sint32)(sint16)x / 2));
    WriteLe32((uint8 *)&preview_matrix + 24, (uint32)((sint32)(sint16)y / 2));
    WriteLe32((uint8 *)&preview_matrix + 28, 200);
    MATRIX orientation;
    WriteLe32((uint8 *)&orientation + 16, 0x1000);
    WriteLe32((uint8 *)&orientation + 8, 0x1000);
    WriteLe32((uint8 *)&orientation, 0x1000);
    WriteLe32((uint8 *)&orientation + 12, 0);
    WriteLe32((uint8 *)&orientation + 4, 0);
    RotateMatrixRowsZ(angle, (uint8 *)&orientation);
    MATRIX light_basis;
    WriteLe16((uint8 *)&light_basis + 2, 0xeef4);
    WriteLe16((uint8 *)&light_basis, 0x93c);
    WriteLe16((uint8 *)&light_basis + 4, 0x93c);
    for (uint32 element = 0; element < 6; ++element)
    {
        WriteLe16((uint8 *)&light_basis + 6 + element * 2, 0);
    }
    MATRIX colors;
    for (uint32 element = 0; element < 9; ++element)
    {
        WriteLe16((uint8 *)&colors + element * 2, element % 3 == 1 ? 0x800 : 0xfff);
    }
    WriteLe16((uint8 *)&light_basis + 18, r_u16(frame + 0xa2));
    MATRIX light_result;
    MulMatrix0(&light_basis, &orientation, &light_result);
    SetLightMatrix(&light_result);
    WriteLe16((uint8 *)&colors + 18, r_u16(frame + 0xc2));
    SetColorMatrix(&colors);
    uint32 base = matrices;
    if (r_u16(model) < 0x72)
        vertices = 0x1f80006c;
    if (r_s16(model + 6) > 0)
    {
        sint32 index = 0;
        uint32 offset = 0;
        uint32 translation = base + 0x1c;
        do
        {
            uint32 table = r_u32(model + 0x18);
            uint32 bone = table + offset;
            uint32 flags = r_u32(bone);
            if ((flags & 2) == 0)
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 row[4];
                    for (uint32 word = 0; word < 4; ++word)
                    {
                        row[word] = ReadLe32((const uint8 *)&preview_matrix + group * 16 + word * 4);
                    }
                    for (uint32 word = 0; word < 4; ++word)
                    {
                        w_u32(matrices + group * 16 + word * 4, row[word]);
                    }
                }
            }
            else
            {
                WriteLe16(rotation + 4, 0);
                G3Function8005BD00(rotation, matrices);
                G3Function8005ADF0((uint8 *)psx_addr(matrices, 18), (const uint8 *)scales);
            }
            uint32 bone_xy = r_u32(bone + 0xc);
            uint32 bone_z_pad = r_u32(bone + 0x10);
            VECTOR rotated = RotatePackedVector((const uint8 *)&preview_matrix, bone_xy, bone_z_pad);
            w_u32(matrices + 0x14, rotated.vx);
            w_u32(matrices + 0x18, rotated.vy);
            w_u32(matrices + 0x1c, rotated.vz);
            uint32 coordinate = r_u32(translation - 8);
            uint32 adjustment = ReadLe32((const uint8 *)&preview_matrix + 20);
            matrices += 0x20;
            w_u32(translation - 8, coordinate + adjustment);
            coordinate = r_u32(translation - 4);
            adjustment = ReadLe32((const uint8 *)&preview_matrix + 24);
            offset += 0x18;
            w_u32(translation - 4, coordinate + adjustment);
            coordinate = r_u32(translation);
            adjustment = ReadLe32((const uint8 *)&preview_matrix + 28);
            ++index;
            w_u32(translation, coordinate + adjustment);
            count = (uint32)r_s16(model + 6);
            translation += 0x20;
        } while (index < (sint32)count);
    }
    MATRIX identity;
    WriteLe32((uint8 *)&identity + 16, 0x1000);
    WriteLe32((uint8 *)&identity + 8, 0x1000);
    WriteLe32((uint8 *)&identity, 0x1000);
    WriteLe32((uint8 *)&identity + 12, 0);
    WriteLe32((uint8 *)&identity + 4, 0);
    WriteLe32((uint8 *)&identity + 28, 0);
    WriteLe32((uint8 *)&identity + 24, 0);
    WriteLe32((uint8 *)&identity + 20, 0);
    game_progress.renderer_lighting_enabled = restore != 0 ? 1 : 0;
    G3Function800194C4(source, vertices, model, (const uint8 *)&identity, base, frame);
    uint32 enabled = 0;
    if (restore != 0)
    {
        game = game_progress.game_root_address;
        uint32 camera = r_u32(game + 0x48);
        uint32 other_game = game_progress.game_root_address;
        uint32 matrix = r_u32(camera + 0xf4);
        uint32 row[4];
        for (uint32 word = 0; word < 4; ++word)
        {
            row[word] = r_u32(matrix + 0x3c + word * 4);
        }
        for (uint32 word = 0; word < 4; ++word)
        {
            w_u32(matrix + word * 4, row[word]);
        }
        uint32 last = r_u32(matrix + 0x4c);
        w_u32(matrix + 0x10, last);
        camera = r_u32(other_game + 0x48);
        matrix = r_u32(camera + 0xf4);
        sint32 numerator = r_s16(matrix + 0x12) * 4096;
        uint32 quotient = scale == 0 ? (numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)numerator / (sint32)scale);
        enabled = 1;
        w_u16(matrix + 0x12, quotient);
    }
    G3Function80033A54(enabled);
    game = game_progress.game_root_address;
    G3PolygonRenderer target = game_progress.polygon_renderer;
    result = target.Render(model, vertices, packets, order_table, frame);
    w_u32(packets + 4, result);
    return result;
}

static uint32 DrawCounterDigits(HudCounter &state, HudSprite &icon, uint32 single_position, uint32 double_position)
{
    FUNCTION_MARKER(0x80047190, "SLUS_008.06");
    icon.resource_index = 5;
    icon.face = 0;
    sint32 current = (sint16)state.displayed;
    icon.x = current < 10 ? single_position : double_position;
    sint32 target = (sint16)state.target;
    if (current != target)
    {
        sint32 phase = (sint16)state.phase;
        if (phase == HudCounter::visible && (sint16)state.animation_step == 0)
        {
            state.animation_step = 1;
            icon.scale_y = 0x800;
        }
        else
        {
            sint32 step = (sint16)state.animation_step;
            if (step == 1)
            {
                state.animation_step = 2;
                icon.scale_y = 0xfffff800;
            }
            else if (step == 2)
            {
                state.animation_step = 0;
                icon.scale_y = 0x1000;
                state.displayed = current < target ? (uint16)(state.displayed + 1) : state.target;
            }
        }
        if ((sint16)state.phase == HudCounter::visible)
            state.hold_frames = 90;
    }
    current = (sint16)state.displayed;
    icon.mirror = 0;
    icon.translucent = 0;
    icon.time = (uint32)current;
    icon.Draw(0, 0);
    current = (sint16)state.displayed;
    if (current >= 10)
    {
        target = (sint16)state.target;
        sint32 tens = current / 10;
        sint32 target_tens = target / 10;
        if ((sint16)tens == (sint16)target_tens || (sint16)(current - tens * 10) != 9)
            icon.scale_y = 0x1000;
        icon.x = single_position;
        current = (sint16)state.displayed;
        icon.time = (uint32)(sint32)(sint16)(current / 10);
        icon.Draw(0, 0);
    }
    icon.scale_y = 0x1000;
    return 0x1000;
}

static uint32 DrawRewardFraction(uint32 x, uint32 y, sint32 value, sint32 total)
{
    FUNCTION_MARKER(0x80046fd0, "SLUS_008.06");
    HudSprite icon = {};
    DrawFontCharacter(0x2f, x, y);
    icon.resource_index = 5;
    icon.scale_x = icon.scale_y = 0x1000;
    icon.y = y;
    if (value >= 10)
    {
        icon.x = x - 36;
        icon.time = (uint32)(value / 10);
        icon.Draw(0, 0);
    }
    icon.x = x - 16;
    icon.time = (uint32)(value % 10);
    icon.Draw(0, 0);
    icon.x = x + 24;
    icon.y = y + 10;
    if (total >= 10)
    {
        icon.time = (uint32)(total / 10);
        icon.Draw(0, 0);
        icon.x += 20;
    }
    icon.time = (uint32)(total % 10);
    return icon.Draw(0, 0);
}

uint32 HudState::Draw(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80047394, "SLUS_008.06");
    uint32 frame = guest_stack - 0xa0;
    HudSprite icon = {};
    icon.original_address = frame + 0x18;
    for (uint32 index = 0; index < 12; ++index)
    {
        HudCounter &state = counters[index];
        icon.scale_x = 0x1000;
        icon.scale_y = 0x1000;
        sint32 phase = (sint16)state.phase;
        if (phase <= 0 || phase == HudCounter::hidden || phase == HudCounter::disabled)
            continue;
        if (phase == HudCounter::entering || phase == HudCounter::leaving)
        {
            if (index - 1 < 4)
            {
                uint32 remaining = state.horizontal_offset - 8;
                state.horizontal_offset = (uint16)remaining;
                if ((sint16)remaining <= 0)
                {
                    uint32 next = state.phase;
                    state.horizontal_offset = 0;
                    state.hold_frames = 90;
                    state.phase = (uint16)(next + 1);
                }
            }
            else
            {
                uint32 remaining = state.vertical_offset - 4;
                state.vertical_offset = (uint16)remaining;
                if ((sint16)remaining <= 0)
                {
                    uint32 next = state.phase;
                    state.vertical_offset = 0;
                    state.phase = (uint16)(next + 1);
                    state.hold_frames = (uint16)(index == 6 ? 20 : 90);
                }
            }
        }
        else if (phase == HudCounter::visible)
        {
            uint32 remaining = state.hold_frames - 1;
            state.hold_frames = (uint16)remaining;
            if ((remaining & 0xffff) == 0)
            {
                uint32 next = state.phase;
                state.vertical_offset = 72;
                state.horizontal_offset = 144;
                state.phase = (uint16)(next + 1);
            }
        }
        phase = (sint16)state.phase;
        if (phase == HudCounter::hidden)
            continue;
        if (index - 1 < 4)
        {
            if (phase == HudCounter::entering)
                icon.x = (uint32)(sint16)state.horizontal_offset + 432;
            else if (phase == HudCounter::leaving)
                icon.x = 576 - (uint32)(sint16)state.horizontal_offset;
            else if (phase == HudCounter::visible)
                icon.x = 432;
        }
        else
        {
            if (phase == HudCounter::entering)
                icon.y = 36 - (uint32)(sint16)state.vertical_offset;
            else if (phase == HudCounter::leaving)
                icon.y = (uint32)(sint16)state.vertical_offset - 36;
            else if (phase == HudCounter::visible)
                icon.y = 36;
        }
        switch (index)
        {
        case 0:
        {
            DrawCounterDigits(state, icon, 83, 105);
            uint32 advanced = state.angle + 96;
            sint32 angle = (sint16)advanced;
            angle %= 4096;
            state.angle = (uint16)angle;
            uint32 resource = named_resources.Get(G3ResourceGexhead);
            if (resource != 0)
            {
                uint32 y = (uint16)icon.y;
                uint32 table = r_u32(resource + 0xc);
                uint32 model = r_u32(table);
                DrawHudModel(0xfffffffc, (uint32)(sint32)(sint16)(y - 18), model, 0x288, (uint32)angle, 0, frame);
            }
            state.displayed = state.target;
            break;
        }
        case 1:
        {
            uint32 x = icon.x;
            icon.y = 36;
            DrawCounterDigits(state, icon, x + 28, x + 50);
            x = icon.x;
            icon.scale_x = 3456;
            icon.scale_y = 3456;
            icon.resource_index = 15;
            uint32 y = icon.y;
            icon.face = 0;
            icon.mirror = 1;
            icon.translucent = 0;
            icon.x = x - 38;
            icon.y = y + 2;
            icon.time = game_progress.render_frames;
            icon.Draw(0, 0);
            icon.face = 1;
            icon.mirror = 0;
            icon.Draw(0, 0);
            break;
        }
        case 2:
        case 3:
        case 4:
        {
            uint32 advanced = state.angle + (index == 2 ? uint32(0xffffffac) : index == 3 ? 128 : 96);
            sint32 angle = (sint16)advanced;
            angle %= 4096;
            state.angle = (uint16)angle;
            uint32 resource = named_resources.Get(index == 2 ? G3ResourceCoinbon : index == 3 ? G3ResourceRemred : G3ResourceCoinpaw);
            icon.y = index == 2 ? 108 : index == 3 ? 144 : 72;
            if (resource != 0)
            {
                uint32 x = (uint16)icon.x;
                uint32 y = index == 2 ? (uint32)(sint16)icon.y : (uint16)icon.y;
                uint32 table = r_u32(resource + 0xc);
                uint32 current_angle = (uint32)(sint16)state.angle;
                x = (uint32)(sint32)(sint16)(x + (index == 2 ? 30 : index == 3 ? 29 : 28));
                y += index == 3 ? 28 : index == 4 ? uint32(0xfffffff8) : 0;
                uint32 model = r_u32(table);
                DrawHudModel(x, (uint32)(sint32)(sint16)y, model, index == 3 ? 450 : 480, current_angle, index != 3, frame);
            }
            uint32 x = icon.x;
            DrawCounterDigits(state, icon, x + 28, x + 50);
            break;
        }
        case 5:
        {
            if ((sint32)(sint16)game_progress.play_mode == 6)
                break;
            icon.resource_index = 15;
            icon.face = 0;
            uint32 value = game_progress.render_frames;
            icon.x = 310;
            icon.y = 210;
            icon.mirror = 1;
            icon.translucent = 0;
            icon.time = value;
            state.vertical_offset = 1000;
            icon.Draw(0, 0);
            icon.face = 1;
            icon.mirror = 0;
            icon.Draw(0, 0);
            break;
        }
        case 7:
        {
            sint32 value = (sint16)state.target;
            sint32 total = (sint32)(sint16)game_progress.health_maximum;
            if (value >= 9)
                value = 8;
            if (value < 0)
                value = 0;
            uint32 x = 170;
            icon.mirror = 0;
            icon.resource_index = 5;
            icon.face = 1;
            for (sint32 item = 1; item < 5; ++item, x += 56)
            {
                icon.x = x;
                if (total >= item + 4)
                {
                    icon.time = 1;
                    icon.translucent = (uint16)(value < item + 4);
                    icon.Draw(0, 0);
                }
                icon.time = 0;
                icon.translucent = (uint16)(value < item);
                icon.Draw(0, 0);
            }
            break;
        }
        case 8:
            icon.resource_index = 29;
            icon.x = 256;
            icon.y = 120;
            icon.face = 0;
            icon.time = 0;
            icon.scale_x = 6144;
            icon.scale_y = 6144;
            icon.mirror = 0;
            icon.translucent = 0;
            icon.Draw(0, 0);
            break;
        case 10:
        {
            state.hold_frames = 2;
            icon.resource_index = 40;
            icon.x = 168;
            icon.y = 220;
            icon.face = 0;
            icon.scale_x = 6144;
            icon.scale_y = 6144;
            icon.mirror = 0;
            icon.time = 0;
            icon.translucent = 0;
            icon.Draw(0, 0);
            icon.x += 16;
            for (sint32 item = 0; item < 5; ++item)
            {
                sint32 count = (sint16)state.target;
                if (item < count)
                    icon.time = 2;
                else
                {
                    sint32 timer = (sint16)state.animation_step;
                    if (timer == 0 || count != item)
                        icon.time = 11;
                    else
                    {
                        sint32 phase = (timer + 1) >> 1;
                        uint32 sprite = phase < 9 ? (uint32)(12 - phase) : (phase & 1) != 0 ? 2 : 3;
                        icon.time = sprite;
                        state.animation_step = (uint16)(state.animation_step - 1);
                    }
                }
                icon.Draw(0, 0);
                icon.x += 32;
            }
            icon.time = 1;
            icon.Draw(0, 0);
            sint32 count = (sint16)state.target;
            if (count < 5 && (sint16)state.displayed != count)
                state.animation_step = 30;
            state.displayed = state.target;
            break;
        }
        case 11:
        {
            sint32 mode = (sint32)(sint16)game_progress.play_mode;
            uint32 level = (uint32)(sint16)state.target;
            if (mode != 6)
            {
                ShowLevel(0xffffffff);
                break;
            }
            state.hold_frames = 2;
            G3Function80021A74(640);
            uint32 descriptor = 0x80099708 + level * 28;
            for (uint32 line = 0; line < 2; ++line)
            {
                uint32 token = level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(level, line) : (uint32)r_s16(descriptor + 6 + line * 2);
                if (token != 0)
                {
                    G3ResultStringSource source;
                    source.native_text = G3NativeText(token);
                    source.original_address = source.native_text != 0 ? G3OriginalTextAddress(token) : G3Function80065D38(token);
                    uint32 text = source.original_address;
                    static char format[] = "#2%s";
                    static char defaults[] = "";
                    size_t source_length = source.native_text != 0 ? strlen((const char *)source.native_text) : G3StringLength8008929C(text);
                    size_t capacity = source_length + 3;
                    if (capacity < source_length)
                        abort();
                    char *formatted = (char *)malloc(capacity);
                    if (formatted == 0)
                        abort();
                    uint32 formatted_length = psx_format_arguments(xport_host_ref(formatted), xport_host_ref(format), xport_host_ref(defaults), G3ResultStringArgument, &source);
                    uint32 copied_destination = frame + 0x3a;
                    uint32 third_glyph = copied_destination;
                    if (copied_destination < text)
                        third_glyph += formatted_length - 2;
                    G3Function800234A0((const uint8 *)formatted, line == 0 ? 0xffffffc4 : 0xffffffec, 0xffffffff, third_glyph, frame, 0);
                    free(formatted);
                }
            }
            uint32 text_address;
            const uint8 *text = G3Function80038F18(level, 0, &text_address);
            G3Function80023448(text, text_address, 62, 0, 0, frame, 0);
            for (uint32 row = 0; row < 3; ++row)
            {
                uint16 &rotation = counters[row == 0 ? 3 : row == 1 ? 4 : 2].angle;
                uint32 advanced = rotation + (row == 0 ? 128 : row == 1 ? uint32(0xffffffa0) : 84);
                sint32 angle = (sint16)advanced;
                angle %= 4096;
                icon.x = 170;
                uint32 y = row == 0 ? 98 : icon.y + 34;
                rotation = (uint16)angle;
                uint32 resource = named_resources.Get(row == 0 ? G3ResourceRemred : row == 1 ? G3ResourceCoinpaw : G3ResourceCoinbon);
                icon.y = y;
                if (resource != 0)
                {
                    uint32 x = (uint16)icon.x;
                    y = (uint16)icon.y;
                    uint32 table = r_u32(resource + 0xc);
                    uint32 model = r_u32(table);
                    x = (uint32)(sint32)(sint16)(x + (row == 0 ? 29 : row == 1 ? 28 : 30));
                    y = (uint32)(sint32)(sint16)(y + (row == 0 ? 8 : row == 1 ? 2 : 14));
                    DrawHudModel(x, y, model, row == 0 ? 450 : 480, (uint32)angle, row != 0, frame);
                }
                y = icon.y;
                if (row == 0)
                {
                    sint32 value = (sint16)state.animation_step;
                    uint32 x = icon.x;
                    sint32 total = (sint16)state.horizontal_offset;
                    DrawRewardFraction(x + 112, y, value, total);
                }
                else
                {
                    uint32 x = icon.x;
                    sint32 value = row == 1 ? (sint16)state.angle : (sint16)state.displayed;
                    DrawRewardFraction(x + 112, y, value, row == 1 ? 10 : 3);
                }
            }
            break;
        }
        default:
            break;
        }
    }
    return 0;
}

static void DrawObjective(HudSprite &icon, const uint8 *text, uint32 text_address, uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack, uint32 *second_glyph, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x8002cd84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 level = game_progress.current_level;
    uint32 second = incoming_second_glyph;
    uint32 third = incoming_third_glyph;
    if (level - 11 < 12)
    {
        level = game_progress.current_level;
        uint32 complete = G3Function80039040(frame, &second, &third);
        if (complete != 0)
        {
            level = game_progress.current_level;
            uint32 category = G3Function80039010(level);
            G3TextMeasureOperands operands;
            G3Function80023448(G3NativeText(0x47), G3OriginalTextAddress(0x47), category == 3 ? 0x54 : 0xb4, second, third, frame, &operands);
            second = operands.second_glyph;
            third = operands.third_glyph;
        }
    }
    else
    {
        icon.x = 100;
        icon.mirror = 0;
        icon.translucent = 0;
        icon.Draw(&second, &third);
    }
    level = game_progress.current_level;
    uint32 y;
    if (level - 16 < 4)
        y = (uint32)(sint16)icon.y;
    else
        y = (uint32)(sint32)(sint16)((uint16)icon.y - 12);
    G3Function80022E30(0x82, y);
    game_text_state.preserve_indent = (uint16)1;
    game_text_state.alternate_height = (uint16)1;
    G3TextMeasureOperands operands;
    G3TextPrintNarrowNative(text, 0, text_address, y, second, third, frame, &operands);
    if (second_glyph != 0)
        *second_glyph = operands.second_glyph;
    if (third_glyph != 0)
        *third_glyph = operands.third_glyph;
    game_text_state.preserve_indent = (uint16)0;
    game_text_state.alternate_height = (uint16)0;
}

static uint32 DrawObjectiveWithMarker(HudSprite &icon, const uint8 *text, uint32 text_address, uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack, uint32 *second_glyph, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x8002CEBC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    DrawObjective(icon, text, text_address, incoming_second_glyph, incoming_third_glyph, frame, 0, 0);
    uint32 position = icon.y;
    icon.face = 6;
    icon.x = 45;
    icon.mirror = 0;
    icon.translucent = 0;
    icon.y = position + 5;
    icon.Draw(second_glyph, third_glyph);
    position = icon.y - 5;
    icon.y = position;
    return position;
}

static const uint8 *G3ResolveObjectiveText(uint32 token, uint32 *address)
{
    const uint8 *text = G3NativeText(token);
    if (text != 0)
    {
        *address = G3OriginalTextAddress(token);
        return text;
    }
    *address = G3Function80065D38(token);
    if (*address == 0)
        return (const uint8 *)"";
    return (const uint8 *)psx_addr(*address, G3StringLength8008929C(*address) + 1);
}

uint32 DrawLevelObjectives(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002d0d4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 game = game_progress.game_root_address;
    uint32 level = (uint32)(sint32)(sint16)game_progress.current_level;
    uint32 category = G3Function80039010(level);
    uint32 entry = 0x80099708 + level * 28;
    uint32 current_level = game_progress.current_level;
    uint32 token = (level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(level, 0) : (uint32)r_s16(entry + 6));
    uint32 names_level = current_level;
    uint32 names = 0x80099716 + names_level * 28;
    uint32 first_address, second_address;
    const uint8 *first_text = G3ResolveObjectiveText(token, &first_address);
    token = (level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(level, 1) : (uint32)r_s16(entry + 8));
    const uint8 *second_text = G3ResolveObjectiveText(token, &second_address);
    uint32 length = (uint32)strlen((const char *)first_text);
    uint32 first_x = (uint32)(sint32)(sint16)(0x168 - length * 21);
    G3Function80022E90(first_x, 0xffffffe2);
    G3Function80021A74(0x21c);
    G3TextPrintWideNative(first_text, first_address, 0x21c, 0, 0, frame, 0);
    uint32 product = ((first_x - 0x100) * 5) << 6;
    uint32 high = (uint32)(((sint64)(sint32)product * (sint32)0xf2b9d649) >> 32);
    first_x = (uint32)((sint32)(high + product) >> 9) - (uint32)((sint32)product >> 31) + 0x100;
    length = (uint32)strlen((const char *)second_text);
    uint32 second_x = (uint32)(sint32)(sint16)(0x168 - length * 21);
    G3Function80022E90(second_x, 0);
    G3Function80021A74(0x21c);
    G3TextMeasureOperands operands;
    G3TextPrintWideNative(second_text, second_address, 0x21c, 0, 0, frame, &operands);
    product = ((second_x - 0x100) * 5) << 6;
    high = (uint32)(((sint64)(sint32)product * (sint32)0xf2b9d649) >> 32);
    second_x = (uint32)((sint32)(high + product) >> 9) - (uint32)((sint32)product >> 31) + 0x100;
    uint32 left = first_x;
    if ((sint32)(second_x << 16) < (sint32)(first_x << 16))
        left = second_x;
    uint32 heading_address;
    const uint8 *level_heading = G3Function80038F18(level, 0, &heading_address);
    operands.first_glyph = 0;
    operands.second_glyph = high;
    uint32 width = MeasureTextWidth(level_heading, &operands);
    uint32 heading_x = 0x12c - (uint32)((sint32)width >> 1);
    if ((sint32)(sint16)heading_x < 0x92)
        heading_x = 0x92;
    uint32 signed_heading_x = (uint32)(sint32)(sint16)heading_x;
    G3Function80022E30(signed_heading_x, 0x44);
    G3TextPrintNarrowNative(level_heading, 0, heading_address, 0x44, operands.second_glyph, operands.third_glyph, frame, 0);
    if ((sint32)signed_heading_x < (sint32)(sint16)left)
        left = heading_x;
    game_text_state.ordering_depth = (uint16)10;
    HudSprite icon = {};
    icon.original_address = frame + 0x10;
    icon.resource_index = 26;
    icon.face = 12;
    current_level = game_progress.current_level;
    uint32 x = (uint32)(sint32)(sint16)left - 0x50;
    token = current_level < 28 ? (uint32)(sint32)(sint16)G3LevelIconNumber(current_level) : (uint32)r_s16(0x80099708 + current_level * 28 + 0x0c);
    icon.y = 50;
    icon.x = x;
    icon.scale_y = 0x1000;
    icon.scale_x = 0x1000;
    icon.mirror = 0;
    icon.translucent = 0;
    icon.time = token - 1;
    uint32 second, third;
    icon.Draw(&second, &third);
    game_text_state.ordering_depth = (uint16)0;
    level_selection.Initialize();
    const uint8 *heading;
    uint32 narrowed_category = (uint32)(sint32)(sint16)category;
    if (narrowed_category == 0)
    {
        current_level = game_progress.current_level;
        uint32 flags = game_progress.level_completion_flags;
        icon.face = (flags & (1u << (current_level & 31))) != 0 ? 0 : 2;
        icon.y = 0x78;
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 2) : (uint32)r_s16(names));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjectiveWithMarker(icon, heading, heading_address, second, third, frame, &second, &third);
    }
    else if (narrowed_category == 1)
    {
        uint32 bits = game_progress.ReadLevelMark(game, level);
        icon.y = 0x78;
        icon.face = 2 - ((bits & 1) << 1);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 2) : (uint32)r_s16(names));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjectiveWithMarker(icon, heading, heading_address, second, third, frame, &second, &third);
    }
    else if (narrowed_category == 2)
    {
        uint32 bits = game_progress.ReadLevelMark(game, level);
        icon.y = 0x72;
        icon.face = 2 - ((bits & 1) << 1);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 2) : (uint32)r_s16(names));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjectiveWithMarker(icon, heading, heading_address, second, third, frame, &second, &third);
        bits = game_progress.ReadLevelMark(game, level);
        icon.y = 0xa6;
        icon.face = 2 - (bits & 2);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 3) : (uint32)r_s16(names + 2));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjective(icon, heading, heading_address, second, third, frame, &second, &third);
    }
    else if (narrowed_category == 3)
    {
        uint32 bits = game_progress.ReadLevelMark(game, level);
        icon.y = 100;
        icon.face = 2 - ((bits & 1) << 1);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 2) : (uint32)r_s16(names));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjectiveWithMarker(icon, heading, heading_address, second, third, frame, &second, &third);
        bits = game_progress.ReadLevelMark(game, level);
        icon.y = 0x8c;
        icon.face = 2 - (bits & 2);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 3) : (uint32)r_s16(names + 2));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjective(icon, heading, heading_address, second, third, frame, &second, &third);
        bits = game_progress.ReadLevelMark(game, level);
        icon.y = 0xb4;
        icon.face = 2 - ((bits >> 1) & 2);
        token = (names_level < 28 ? (uint32)(sint32)G3LevelObjectiveToken(names_level, 4) : (uint32)r_s16(names + 4));
        heading = G3ResolveObjectiveText(token, &heading_address);
        DrawObjective(icon, heading, heading_address, second, third, frame, &second, &third);
    }
    token = 0x45;
    if ((names_level < 28 ? G3LevelObjectiveToken(names_level, 3) : r_s16(names + 2)) == 0)
    {
        if ((names_level < 28 ? G3LevelObjectiveToken(names_level, 4) : r_s16(names + 4)) == 0)
            token = 0xb2;
    }
    heading = G3ResolveObjectiveText(token, &heading_address);
    return G3Function80023448(heading, heading_address, 0xd0, second, third, frame, 0);
}
