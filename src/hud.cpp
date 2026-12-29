#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_selection.h"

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

typedef char IconTriangleSizeCheck[sizeof(POLY_FT3) == 32 ? 1 : -1];

uint32 HudSprite::DrawResource(uint32 resource, uint32 *fmt_arg1, uint32 *fmt_arg2) const
{
    FUNCTION_MARKER(0x800214EC, "SLUS_008.06");
    return DrawTexturedIcon(x, y, resource, fmt_arg1, fmt_arg2);
}

uint32 HudSprite::DrawTexturedIcon(uint32 center_x, uint32 center_y, uint32 resource, uint32 *fmt_arg1, uint32 *fmt_arg2) const
{
    FUNCTION_MARKER(0x8002151C, "SLUS_008.06");
    if (fmt_arg1 != 0)
        *fmt_arg1 = this->original_address;
    if (fmt_arg2 != 0)
        *fmt_arg2 = resource;
    uint32 pool = game_progress.frame_buffers.active_packets;
    uint32 order = game_progress.frame_buffers.active_order_table;
    uint32 packet = game_progress.frame_buffers.Page(pool).next;
    do
    {
        if (resource == 0)
            break;
        uint32 end = game_progress.frame_buffers.Page(pool).end;
        if (packet >= end - 192)
            break;
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        uint32 anim_time = this->time;
        uint32 sequence = level_res.Model(model).tex_anim;
        TextureTrack::AnimateModelTextures(sequence, anim_time, fmt_arg1, fmt_arg2);
        model = level_res.Resource(resource)->ModelEntry(0);
        const LevelModel &geometry = level_res.Model(model);
        sint32 half_count = geometry.face_count / 2;
        uint32 index = this->face;
        if ((sint32)index >= half_count)
            break;
        const ModelFace *faces = level_res.Faces(geometry.faces, geometry.face_count);
        uint32 texture = faces[index * 2].material;
        const ModelTextureFrame &material = level_res.ModelTexture(texture);
        if (fmt_arg1 != 0)
            *fmt_arg1 = texture;
        POLY_FT3 *triangles = game_progress.frame_buffers.Packets<POLY_FT3>(packet, 2);
        POLY_FT3 &upper = triangles[0];
        POLY_FT3 &lower = triangles[1];
        for (uint32 word = 0; word < 3; ++word)
        {
            upper.p[word].uv_attr = material.uv[word];
        }
        uint32 bounds[4];
        for (uint32 pass = 0; pass < 4; ++pass)
        {
            uint32 shift = (pass & 1) * 8;
            uint32 uv_coord0 = (uint8)(material.uv[0] >> shift);
            uint32 uv_coord1 = (uint8)(material.uv[1] >> shift);
            uint32 uv_coord2 = (uint8)(material.uv[2] >> shift);
            if (pass < 2)
                bounds[pass] = uv_coord0 < uv_coord1 ? (uv_coord0 < uv_coord2 ? uv_coord0 : uv_coord2) : (uv_coord1 < uv_coord2 ? uv_coord1 : uv_coord2);
            else
                bounds[pass] = uv_coord1 < uv_coord0 ? (uv_coord2 < uv_coord0 ? uv_coord0 : uv_coord2) : (uv_coord2 < uv_coord1 ? uv_coord1 : uv_coord2);
        }
        if (fmt_arg2 != 0)
            *fmt_arg2 = bounds[3];
        uint32 vertical_scale = this->scale_y;
        uint32 product_y = (bounds[3] - bounds[1]) * vertical_scale;
        uint32 horizontal_scale = this->scale_x;
        uint32 product_x = (bounds[2] - bounds[0]) * horizontal_scale;
        uint32 scaled_y = (uint32)((sint32)product_y >> 13) * 320;
        uint32 extent_x = (uint32)((sint32)product_x >> 13);
        if ((sint32)scaled_y < 0)
            scaled_y += 511;
        uint32 extent_y = (uint32)((sint32)scaled_y >> 9);
        sint32 mirror_mode = (sint16)this->mirror;
        if (mirror_mode == 0 || mirror_mode == 1)
        {
            upper.p[0].uv.u = (uint8)(mirror_mode == 0 ? bounds[0] : bounds[2]);
            upper.p[0].uv.v = (uint8)(bounds[1]);
            upper.p[1].uv.u = (uint8)(mirror_mode == 0 ? bounds[2] : bounds[0]);
            upper.p[1].uv.v = (uint8)(bounds[1]);
            upper.p[2].uv.u = (uint8)(mirror_mode == 0 ? bounds[2] : bounds[0]);
            upper.p[2].uv.v = (uint8)(bounds[3]);
        }
        setlen(&upper, 7);
        upper.rgbc.code = 0x25;
        if ((sint16)this->translucent != 0)
            upper.rgbc.code = 0x27;
        upper.p[0].xy.x = (sint16)(center_x - extent_x);
        upper.p[1].xy.x = (sint16)(center_x + extent_x);
        upper.p[2].xy.x = (sint16)(center_x + extent_x);
        upper.p[0].xy.y = (sint16)(center_y - extent_y);
        upper.p[1].xy.y = (sint16)(center_y - extent_y);
        upper.p[2].xy.y = (sint16)(center_y + extent_y);
        uint32 depth = (sint16)game_text_state.ordering_depth;
        uint32 head = game_progress.frame_buffers.Bucket(order + (depth << 2));
        upper.tag = (head & 0x00ffffff) | 0x07000000;
        depth = (sint16)game_text_state.ordering_depth;
        game_progress.frame_buffers.Bucket(order + (depth << 2)) = game_progress.frame_buffers.PacketLink(packet);
        pool = game_progress.frame_buffers.active_packets;
        uint32 prims = game_progress.frame_buffers.Page(pool).count;
        game_progress.frame_buffers.Page(pool).count = prims + 1;
        packet += sizeof(POLY_FT3);
        for (uint32 word = 0; word < 3; ++word)
        {
            lower.p[word].uv_attr = material.uv[word];
        }
        mirror_mode = (sint16)this->mirror;
        if (mirror_mode == 0 || mirror_mode == 1)
        {
            lower.p[0].uv.u = (uint8)(mirror_mode == 0 ? bounds[0] : bounds[2]);
            lower.p[0].uv.v = (uint8)(bounds[1]);
            lower.p[1].uv.u = (uint8)(mirror_mode == 0 ? bounds[2] : bounds[0]);
            lower.p[1].uv.v = (uint8)(bounds[3]);
            lower.p[2].uv.u = (uint8)(mirror_mode == 0 ? bounds[0] : bounds[2]);
            lower.p[2].uv.v = (uint8)(bounds[3]);
        }
        setlen(&lower, 7);
        lower.rgbc.code = 0x25;
        if ((sint16)this->translucent != 0)
            lower.rgbc.code = 0x27;
        lower.p[0].xy.y = (sint16)(center_y - extent_y);
        lower.p[1].xy.x = (sint16)(center_x + extent_x);
        lower.p[0].xy.x = (sint16)(center_x - extent_x);
        lower.p[1].xy.y = (sint16)(center_y + extent_y);
        lower.p[2].xy.x = (sint16)(center_x - extent_x);
        lower.p[2].xy.y = (sint16)(center_y + extent_y);
        depth = (sint16)game_text_state.ordering_depth;
        head = game_progress.frame_buffers.Bucket(order + (depth << 2));
        lower.tag = (head & 0x00ffffff) | 0x07000000;
        depth = (sint16)game_text_state.ordering_depth;
        game_progress.frame_buffers.Bucket(order + (depth << 2)) = game_progress.frame_buffers.PacketLink(packet);
        pool = game_progress.frame_buffers.active_packets;
        prims = game_progress.frame_buffers.Page(pool).count;
        game_progress.frame_buffers.Page(pool).count = prims + 1;
        pool = game_progress.frame_buffers.active_packets;
        packet += sizeof(POLY_FT3);
        game_progress.frame_buffers.Page(pool).next = packet;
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

uint32 HudSprite::Draw(uint32 *fmt_arg1, uint32 *fmt_arg2) const
{
    FUNCTION_MARKER(0x80021A3C, "SLUS_008.06");
    return DrawResource(named_res.Get(res_slot), fmt_arg1, fmt_arg2);
}

uint32 HudCounter::DrawCounterDigits(HudSprite &icon, uint32 single_pos, uint32 double_pos)
{
    FUNCTION_MARKER(0x80047190, "SLUS_008.06");
    icon.res_slot = ResourceHud;
    icon.face = 0;
    sint32 current = (sint16)this->displayed;
    icon.x = current < 10 ? single_pos : double_pos;
    sint32 target_val = (sint16)this->target;
    if (current != target_val)
    {
        sint32 cur_phase = (sint16)this->phase;
        if (cur_phase == HudCounter::visible && (sint16)this->anim_step == 0)
        {
            this->anim_step = 1;
            icon.scale_y = 0x800;
        }
        else
        {
            sint32 step = (sint16)this->anim_step;
            if (step == 1)
            {
                this->anim_step = 2;
                icon.scale_y = 0xfffff800;
            }
            else if (step == 2)
            {
                this->anim_step = 0;
                icon.scale_y = 0x1000;
                this->displayed = current < target_val ? (uint16)(this->displayed + 1) : this->target;
            }
        }
        if ((sint16)this->phase == HudCounter::visible)
            this->hold_frames = 90;
    }
    current = (sint16)this->displayed;
    icon.mirror = 0;
    icon.translucent = 0;
    icon.time = (uint32)current;
    icon.Draw(0, 0);
    current = (sint16)this->displayed;
    if (current >= 10)
    {
        target_val = (sint16)this->target;
        sint32 tens = current / 10;
        sint32 target_tens = target_val / 10;
        if ((sint16)tens == (sint16)target_tens || (sint16)(current - tens * 10) != 9)
            icon.scale_y = 0x1000;
        icon.x = single_pos;
        current = (sint16)this->displayed;
        icon.time = (uint32)(sint32)(sint16)(current / 10);
        icon.Draw(0, 0);
    }
    icon.scale_y = 0x1000;
    return 0x1000;
}

uint32 HudCounter::CountLevelRewards(uint32 level)
{
    FUNCTION_MARKER(0x80047df4, "SLUS_008.06");
    if (level >= 28)
        level = 0;
    uint32 bits = game_progress.ReadLevelMark(level);
    uint32 count = 0;
    while (bits != 0)
    {
        bits &= bits - 1;
        ++count;
    }
    uint32 flags = game_progress.level_completion_flags;
    if ((flags & (uint32(1) << level)) != 0)
        ++count;
    // the level panel reuses counter animation fields for reward totals
    this->anim_step = (uint16)count;
    uint32 total = LevelDescriptor::Category(level);
    this->horizontal_offset = (uint16)(total + 1);
    bits = (uint32)(sint32)(sint16)game_progress.LevelItemMask(0, level);
    count = 0;
    while (bits != 0)
    {
        bits &= bits - 1;
        ++count;
    }
    this->angle = (uint16)count;
    uint32 result = LevelBindings::root + level * 2;
    bits = (uint32)(sint32)(sint16)game_progress.LevelItemMask(1, level);
    count = 0;
    while (bits != 0)
    {
        result = bits - 1;
        bits &= result;
        ++count;
    }
    this->displayed = (uint16)count;
    return result;
}

uint32 HudState::DrawRewardFraction(uint32 x, uint32 y, sint32 value, sint32 total)
{
    FUNCTION_MARKER(0x80046fd0, "SLUS_008.06");
    HudSprite icon = {};
    game_text_state.DrawFontCharacter(0x2f, x, y);
    icon.res_slot = ResourceHud;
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
                state.DrawCounterDigits(icon, 83, 105);
                uint32 advanced = state.angle + 96;
                sint32 angle = (sint16)advanced;
                angle %= 4096;
                state.angle = (uint16)angle;
                uint32 resource = named_res.Get(ResourceGexhead);
                if (resource != 0)
                {
                    uint32 y = (uint16)icon.y;
                    uint32 model = level_res.Resource(resource)->ModelEntry(0);
                    game_progress.DrawHudModel(0xfffffffc, (uint32)(sint32)(sint16)(y - 18), model, 0x288, (uint32)angle, 0, frame);
                }
                state.displayed = state.target;
                break;
            }
            case 1:
            {
                uint32 x = icon.x;
                icon.y = 36;
                state.DrawCounterDigits(icon, x + 28, x + 50);
                x = icon.x;
                icon.scale_x = 3456;
                icon.scale_y = 3456;
                icon.res_slot = ResourceCoinfly;
                uint32 y = icon.y;
                icon.face = 0;
                icon.mirror = 1;
                icon.translucent = 0;
                icon.x = x - 38;
                icon.y = y + 2;
                icon.time = game_progress.pacing.render_frames;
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
                uint32 resource = named_res.Get(index == 2 ? ResourceCoinbon : index == 3 ? ResourceRemred : ResourceCoinpaw);
                icon.y = index == 2 ? 108 : index == 3 ? 144 : 72;
                if (resource != 0)
                {
                    uint32 x = (uint16)icon.x;
                    uint32 y = index == 2 ? (uint32)(sint16)icon.y : (uint16)icon.y;
                    uint32 cur_angle = (uint32)(sint16)state.angle;
                    x = (uint32)(sint32)(sint16)(x + (index == 2 ? 30 : index == 3 ? 29 : 28));
                    y += index == 3 ? 28 : index == 4 ? uint32(0xfffffff8) : 0;
                    uint32 model = level_res.Resource(resource)->ModelEntry(0);
                    game_progress.DrawHudModel(x, (uint32)(sint32)(sint16)y, model, index == 3 ? 450 : 480, cur_angle, index != 3, frame);
                }
                uint32 x = icon.x;
                state.DrawCounterDigits(icon, x + 28, x + 50);
                break;
            }
            case 5:
            {
                if ((sint32)(sint16)game_progress.play_mode == 6)
                    break;
                icon.res_slot = ResourceCoinfly;
                icon.face = 0;
                uint32 value = game_progress.pacing.render_frames;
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
                icon.res_slot = ResourceHud;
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
                icon.res_slot = ResourceSpitpowrSlot29;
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
                icon.res_slot = ResourceBossbar;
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
                        sint32 timer = (sint16)state.anim_step;
                        if (timer == 0 || count != item)
                            icon.time = 11;
                        else
                        {
                            sint32 phase = (timer + 1) >> 1;
                            uint32 spr = phase < 9 ? (uint32)(12 - phase) : (phase & 1) != 0 ? 2 : 3;
                            icon.time = spr;
                            state.anim_step = (uint16)(state.anim_step - 1);
                        }
                    }
                    icon.Draw(0, 0);
                    icon.x += 32;
                }
                icon.time = 1;
                icon.Draw(0, 0);
                sint32 count = (sint16)state.target;
                if (count < 5 && (sint16)state.displayed != count)
                    state.anim_step = 30;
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
                game_text_state.QueueLargeDepth(640);
                const LevelDescriptor *desc = LevelDescriptor::Find(level);
                if (!desc)
                    break;
                for (uint32 line = 0; line < 2; ++line)
                {
                    uint32 token = desc->objective_tokens[line];
                    if (token == 0)
                        continue;
                    const uint8 *title = GameTextCatalog::Lookup(token);
                    size_t length = strlen((const char *)title);
                    // two formatting bytes, up to twelve title bytes and the terminator
                    uint8 formatted[2 + 12 + 1] = {'#', '2'};
                    if (length > sizeof(formatted) - 3)
                        abort();
                    memcpy(formatted + 2, title, length + 1);
                    uint32 fmt_arg2 = frame + 0x3a;
                    if (fmt_arg2 < GameTextCatalog::OriginalAddress(token))
                        fmt_arg2 += (uint32)length;
                    game_text_state.QueueCenteredLargeText(formatted, line == 0 ? 0xffffffc4 : 0xffffffec, 0xffffffff, fmt_arg2, 0);
                }
                uint32 text_address;
                const uint8 *text = LevelDescriptor::Title(level, &text_address);
                game_text_state.QueueCenteredText(text, text_address, 62, 0, 0, 0);
                for (uint32 row = 0; row < 3; ++row)
                {
                    uint16 &rotation = counters[row == 0 ? 3 : row == 1 ? 4 : 2].angle;
                    uint32 advanced = rotation + (row == 0 ? 128 : row == 1 ? uint32(0xffffffa0) : 84);
                    sint32 angle = (sint16)advanced;
                    angle %= 4096;
                    icon.x = 170;
                    uint32 y = row == 0 ? 98 : icon.y + 34;
                    rotation = (uint16)angle;
                    uint32 resource = named_res.Get(row == 0 ? ResourceRemred : row == 1 ? ResourceCoinpaw : ResourceCoinbon);
                    icon.y = y;
                    if (resource != 0)
                    {
                        uint32 x = (uint16)icon.x;
                        y = (uint16)icon.y;
                        uint32 model = level_res.Resource(resource)->ModelEntry(0);
                        x = (uint32)(sint32)(sint16)(x + (row == 0 ? 29 : row == 1 ? 28 : 30));
                        y = (uint32)(sint32)(sint16)(y + (row == 0 ? 8 : row == 1 ? 2 : 14));
                        game_progress.DrawHudModel(x, y, model, row == 0 ? 450 : 480, (uint32)angle, row != 0, frame);
                    }
                    y = icon.y;
                    if (row == 0)
                    {
                        sint32 value = (sint16)state.anim_step;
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
        state.anim_step = 0;
        if (kind == 6)
            state.vertical_offset = (uint16)(value << 2);
    }
    else if (phase == HudCounter::visible)
        state.hold_frames = 90;
    uint32 result = 11;
    if (kind == 11)
        result = state.CountLevelRewards(value);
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
    uint32 sel = previous + step;
    static const sint32 required_items[] = {1, 3, 5, 7, 9, 11, 13, 16, 19, 22, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 13, 22, 0};
    while (sel < sizeof(required_items) / sizeof(required_items[0]))
    {
        if (sel < 11 || sel - 23 < 4)
        {
            if ((sint32)game_progress.remote_count >= required_items[sel])
                break;
        }
        sel += step;
    }
    if (sel >= sizeof(required_items) / sizeof(required_items[0]))
        return 0;
    counters[11].target = (uint16)sel;
    ShowLevel(sel);
    return sel != previous ? 1 : 0;
}

void HudSprite::DrawObjective(const uint8 *text, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack, uint32 *fmt_arg1, uint32 *fmt_arg2)
{
    FUNCTION_MARKER(0x8002cd84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 level = game_progress.cur_level;
    uint32 text_arg1 = incoming_fmt_arg1;
    uint32 text_arg2 = incoming_fmt_arg2;
    if (level - 11 < 12)
    {
        uint32 complete = game_progress.ObjectiveCompletionMask(frame, text_arg1, text_arg2);
        if (complete != 0)
        {
            level = game_progress.cur_level;
            uint32 category = LevelDescriptor::Category(level);
            TextFormatOperands operands;
            game_text_state.QueueCenteredText(GameTextCatalog::Lookup(0x47), GameTextCatalog::OriginalAddress(0x47), category == 3 ? 0x54 : 0xb4, text_arg1, text_arg2, &operands);
            text_arg1 = operands.fmt_arg1;
            text_arg2 = operands.fmt_arg2;
        }
    }
    else
    {
        this->x = 100;
        this->mirror = 0;
        this->translucent = 0;
        this->Draw(&text_arg1, &text_arg2);
    }
    level = game_progress.cur_level;
    uint32 text_y;
    if (level - 16 < 4)
        text_y = (uint32)(sint16)this->y;
    else
        text_y = (uint32)(sint32)(sint16)((uint16)this->y - 12);
    game_text_state.SetNormalPosition(0x82, text_y);
    game_text_state.preserve_indent = (uint16)1;
    game_text_state.alternate_height = (uint16)1;
    TextFormatOperands operands;
    game_text_state.QueueNormalText(text, TextArguments(text_y, text_arg1, text_arg2), &operands);
    if (fmt_arg1 != 0)
        *fmt_arg1 = operands.fmt_arg1;
    if (fmt_arg2 != 0)
        *fmt_arg2 = operands.fmt_arg2;
    game_text_state.preserve_indent = (uint16)0;
    game_text_state.alternate_height = (uint16)0;
}

uint32 HudSprite::DrawObjectiveWithMarker(const uint8 *text, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack, uint32 *fmt_arg1, uint32 *fmt_arg2)
{
    FUNCTION_MARKER(0x8002CEBC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    DrawObjective(text, incoming_fmt_arg1, incoming_fmt_arg2, frame, 0, 0);
    uint32 position = this->y;
    this->face = 6;
    this->x = 45;
    this->mirror = 0;
    this->translucent = 0;
    this->y = position + 5;
    this->Draw(fmt_arg1, fmt_arg2);
    position = this->y - 5;
    this->y = position;
    return position;
}

uint32 GameProgress::DrawLevelObjectives(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002d0d4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 level = (uint32)(sint32)(sint16)this->cur_level;
    const LevelDescriptor *desc = LevelDescriptor::Find(level);
    if (!desc)
        return 0;
    uint32 category = LevelDescriptor::Category(level);
    const sint16 *tokens = desc->objective_tokens;
    const uint8 *first_text = GameTextCatalog::Lookup(tokens[0]);
    const uint8 *second_text = GameTextCatalog::Lookup(tokens[1]);
    uint32 length = (uint32)strlen((const char *)first_text);
    uint32 first_x = (uint32)(sint32)(sint16)(0x168 - length * 21);
    game_text_state.SetLargePosition(first_x, 0xffffffe2);
    game_text_state.QueueLargeDepth(0x21c);
    game_text_state.QueueFormattedText(first_text, LargeText, TextArguments(0x21c, 0, 0), 0);
    uint32 product = ((first_x - 0x100) * 5) << 6;
    uint32 high = (uint32)(((sint64)(sint32)product * (sint32)0xf2b9d649) >> 32);
    first_x = (uint32)((sint32)(high + product) >> 9) - (uint32)((sint32)product >> 31) + 0x100;
    length = (uint32)strlen((const char *)second_text);
    uint32 second_x = (uint32)(sint32)(sint16)(0x168 - length * 21);
    game_text_state.SetLargePosition(second_x, 0);
    game_text_state.QueueLargeDepth(0x21c);
    TextFormatOperands operands;
    game_text_state.QueueFormattedText(second_text, LargeText, TextArguments(0x21c, 0, 0), &operands);
    product = ((second_x - 0x100) * 5) << 6;
    high = (uint32)(((sint64)(sint32)product * (sint32)0xf2b9d649) >> 32);
    second_x = (uint32)((sint32)(high + product) >> 9) - (uint32)((sint32)product >> 31) + 0x100;
    uint32 left = first_x;
    if ((sint32)(second_x << 16) < (sint32)(first_x << 16))
        left = second_x;
    const uint8 *level_heading = LevelDescriptor::Title(level);
    operands.fmt_arg0 = 0;
    operands.fmt_arg1 = high;
    uint32 width = GameTextState::MeasureTextWidth(level_heading, &operands);
    uint32 heading_x = 0x12c - (uint32)((sint32)width >> 1);
    if ((sint32)(sint16)heading_x < 0x92)
        heading_x = 0x92;
    uint32 signed_heading_x = (uint32)(sint32)(sint16)heading_x;
    game_text_state.SetNormalPosition(signed_heading_x, 0x44);
    game_text_state.QueueNormalText(level_heading, TextArguments(0x44, operands.fmt_arg1, operands.fmt_arg2), 0);
    if ((sint32)signed_heading_x < (sint32)(sint16)left)
        left = heading_x;
    game_text_state.ordering_depth = (uint16)10;
    HudSprite icon = {};
    icon.original_address = frame + 0x10;
    icon.res_slot = ResourceMapicon;
    icon.face = 12;
    uint32 x = (uint32)(sint32)(sint16)left - 0x50;
    icon.y = 50;
    icon.x = x;
    icon.scale_y = 0x1000;
    icon.scale_x = 0x1000;
    icon.mirror = 0;
    icon.translucent = 0;
    icon.time = (uint32)(sint32)(sint16)desc->icon_number - 1;
    uint32 text_arg1, text_arg2;
    icon.Draw(&text_arg1, &text_arg2);
    game_text_state.ordering_depth = (uint16)0;
    level_selection.Initialize();
    uint32 narrowed_category = (uint32)(sint32)(sint16)category;
    if (narrowed_category == 0)
    {
        uint32 active_level = this->cur_level;
        uint32 flags = this->level_completion_flags;
        icon.face = (flags & (1u << (active_level & 31))) != 0 ? 0 : 2;
        icon.y = 0x78;
        icon.DrawObjectiveWithMarker(GameTextCatalog::Lookup(tokens[2]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
    }
    else if (narrowed_category == 1)
    {
        uint32 bits = this->ReadLevelMark(level);
        icon.y = 0x78;
        icon.face = 2 - ((bits & 1) << 1);
        icon.DrawObjectiveWithMarker(GameTextCatalog::Lookup(tokens[2]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
    }
    else if (narrowed_category == 2)
    {
        uint32 bits = this->ReadLevelMark(level);
        icon.y = 0x72;
        icon.face = 2 - ((bits & 1) << 1);
        icon.DrawObjectiveWithMarker(GameTextCatalog::Lookup(tokens[2]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
        bits = this->ReadLevelMark(level);
        icon.y = 0xa6;
        icon.face = 2 - (bits & 2);
        icon.DrawObjective(GameTextCatalog::Lookup(tokens[3]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
    }
    else if (narrowed_category == 3)
    {
        uint32 bits = this->ReadLevelMark(level);
        icon.y = 100;
        icon.face = 2 - ((bits & 1) << 1);
        icon.DrawObjectiveWithMarker(GameTextCatalog::Lookup(tokens[2]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
        bits = this->ReadLevelMark(level);
        icon.y = 0x8c;
        icon.face = 2 - (bits & 2);
        icon.DrawObjective(GameTextCatalog::Lookup(tokens[3]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
        bits = this->ReadLevelMark(level);
        icon.y = 0xb4;
        icon.face = 2 - ((bits >> 1) & 2);
        icon.DrawObjective(GameTextCatalog::Lookup(tokens[4]), text_arg1, text_arg2, frame, &text_arg1, &text_arg2);
    }
    uint32 token = tokens[3] == 0 && tokens[4] == 0 ? 0xb2 : 0x45;
    return game_text_state.QueueCenteredText(GameTextCatalog::Lookup(token), GameTextCatalog::OriginalAddress(token), 0xd0, text_arg1, text_arg2, 0);
}

uint32 GameProgress::ObjectiveCompletionMask(uint32 guest_stack, uint32 &fmt_arg1, uint32 &fmt_arg2)
{
    FUNCTION_MARKER(0x80039040, "SLUS_008.06");
    uint32 level = this->cur_level;
    if (level - 20 < 3)
        return this->level_completion_flags & ((uint32)1 << level);

    const uint8 *name;
    if (level - 16 < 4)
        name = VaultFlag(level);
    else if (level - 11 < 5)
        name = (const uint8 *)BonusLevelCode::ForLevel(level, this->checkpoint_variant).flag;
    else
        return 0;

    // the text formatter receives the original numeric operands
    fmt_arg1 = guest_stack - 0x10;
    uint32 matched_idx;
    uint32 mask;
    this->ReadNamedFlag(name, &mask, &matched_idx);
    fmt_arg2 = 0x80096dd4 + matched_idx * 0x10;
    return mask;
}

uint32 GameProgress::DrawHudModel(uint32 x, uint32 y, uint32 model, uint32 scale, uint32 angle, uint32 restore, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80046b70, "SLUS_008.06");
    uint32 frame = guest_stack - 0x128;
    uint32 packets = this->frame_buffers.active_packets;
    uint32 order_table = this->frame_buffers.active_order_table;
    uint16 angles[4] = {1110, 0, 0, 0};
    SegmentMatrixSlot matrices = this->frame_buffers.matrix_cursor;
    const LevelModel &geometry = level_res.Model(model);
    uint32 count = (uint32)geometry.face_count;
    uint32 packet_limit = this->frame_buffers.Page(packets).end;
    uint32 cursor = this->frame_buffers.Page(packets).next;
    uint32 result = count * 48;
    if (cursor + result >= packet_limit)
        return result;
    SegmentMatrixSlot required_end = matrices.Advance(geometry.seg_count + 1);
    angle &= 0xfff;
    if (required_end.Beyond(this->frame_buffers.matrix_limit))
        return required_end.Token();
    x -= 0x100;
    y -= 0x78;
    angles[2] = (uint16)angle;
    MATRIX preview_matrix;
    BuildRotationMatrix(angles[0], angles[1], angles[2], preview_matrix);
    uint32 half_scale = (uint32)((sint32)(scale + (scale >> 31)) >> 1);
    uint32 scales[3];
    scales[2] = half_scale;
    scales[1] = scale;
    scales[0] = scale;
    ScaleRotationColumns(preview_matrix, scales);
    preview_matrix.t[0] = (sint16)x / 2;
    preview_matrix.t[1] = (sint16)y / 2;
    preview_matrix.t[2] = 200;
    MATRIX orientation;
    ResetUnscaledRotation(orientation);
    RotateMatrixRowsZ(angle, orientation);
    MATRIX light_basis = {
        {{0x93c, -0x110c, 0x93c}, {0, 0, 0}, {0, 0, 0}},
        {0,                       0,         0        }
    };
    MATRIX colors;
    for (uint32 row = 0; row < 3; ++row)
    {
        colors.m[row][0] = 0xfff;
        colors.m[row][1] = 0x800;
        colors.m[row][2] = 0xfff;
    }
    SetMatrixScaleFlag(light_basis, 0);
    MATRIX light_result;
    MulMatrix0(&light_basis, &orientation, &light_result);
    SetLightMatrix(&light_result);
    SetMatrixScaleFlag(colors, 0);
    SetColorMatrix(&colors);
    MATRIX *transforms = 0;
    if (geometry.seg_count > 0)
    {
        sint32 index = 0;
        uint32 offset = 0;
        transforms = this->frame_buffers.MatrixSpan(matrices, (uint32)geometry.seg_count);
        do
        {
            uint32 table = geometry.segs;
            const ModelSegment &bone = level_res.Segment(table + offset);
            MATRIX &transform = transforms[index];
            uint32 flags = bone.flags;
            if ((flags & 2) == 0)
            {
                memcpy(&transform, &preview_matrix, sizeof(transform));
            }
            else
            {
                angles[2] = 0;
                BuildRotationMatrix(angles[0], angles[1], angles[2], transform);
                ScaleRotationColumns(transform, scales);
            }
            uint32 bone_xy = bone.PackedXY();
            uint32 bone_z_pad = bone.PackedZParent();
            VECTOR rotated = RotatePackedVector(preview_matrix.m, bone_xy, bone_z_pad);
            transform.t[0] = rotated.vx;
            transform.t[1] = rotated.vy;
            transform.t[2] = rotated.vz;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                transform.t[axis] = (sint32)((uint32)transform.t[axis] + (uint32)preview_matrix.t[axis]);
            }
            offset += 0x18;
            ++index;
            count = (uint32)geometry.seg_count;
        } while (index < (sint32)count);
    }
    MATRIX identity;
    ResetUnscaledRotation(identity);
    identity.t[2] = 0;
    identity.t[1] = 0;
    identity.t[0] = 0;
    this->renderer_lighting_enabled = restore != 0 ? 1 : 0;
    ProjectedVertex *projected = geometry.vertex_count < 0x72 ? geometry_workspace.model.projected : this->frame_buffers.projection.Vertices(geometry.vertex_count);
    geometry.ProjectVertexTriples(projected, identity, transforms);
    uint32 enabled = 0;
    if (restore != 0)
    {
        const LevelHeader &header = this->level_bindings.Level();
        header.SelectHudEnvironment();
        EnvironmentMap &active = header.Environment(0);
        sint32 numerator = active.scale * 4096;
        uint32 quotient = scale == 0 ? (numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)numerator / (sint32)scale);
        enabled = 1;
        active.scale = (sint16)quotient;
    }
    game_progress.environment_mapping.Configure(enabled);
    PolygonHandler target = this->polygon_renderer;
    result = (geometry.*RequireGeometryHandler(target, "polygon renderer"))(projected, packets, order_table, frame);
    this->frame_buffers.Page(packets).next = result;
    return result;
}

uint32 HudState::ShowPawCoins()
{
    FUNCTION_MARKER(0x8006c610, "SLUS_008.06");
    uint32 value = game_progress.paw_coins;
    return this->Show(4, value);
}

uint32 HudState::ShowHealth()
{
    FUNCTION_MARKER(0x8007446c, "SLUS_008.06");
    uint32 value = (uint32)(sint32)(sint16)game_progress.health_cur;
    return this->Show(7, value);
}
