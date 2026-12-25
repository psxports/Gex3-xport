#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"






uint32 G3Function8006F11C(uint32 request, const uint8 *normal, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006f11c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    if (r_u32(request) == 0)
        return 0;
    uint32 object = r_u32(request + 8);
    if (object == 0)
        return 0;
    uint32 target = r_u32(object + 0xec);
    if (target == 0)
        return 4;
    uint32 type = r_u16(request);
    w_u16(frame + 0x16, 4);
    w_u16(frame + 0x14, type);
    uint32 value = r_u32(request + 4);
    uint32 player = player_lifecycle.object_address;
    w_u32(frame + 0x18, value);
    uint32 resource = r_u32(player + 0x1c);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models);
    uint32 segment = r_u32(model + 0x18);
    uint32 collision = r_u32(segment + 0x2c);
    if (collision != 0)
    {
        value = r_u32(collision + 0xc);
        w_u32(frame + 0x1c, value);
    }
    object = r_u32(request + 8);
    w_u32(frame + 0x24, player);
    w_u32(frame + 0x20, object);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        value = ReadLe16(normal + axis * 2);
        w_u16(frame + 0x38 + axis * 2, 0u - value);
    }
    uint32 position = r_u32(request + 0x14);
    value = r_u16(position);
    w_u16(frame + 0x30, value);
    w_u16(frame + 0x28, value);
    position = r_u32(request + 0x14);
    value = r_u16(position + 2);
    w_u16(frame + 0x32, value);
    w_u16(frame + 0x2a, value);
    position = r_u32(request + 0x14);
    uint32 game = game_progress.game_root_address;
    value = r_u16(position + 4);
    w_u16(frame + 0x34, value);
    w_u16(frame + 0x2c, value);
    object = r_u32(request + 8);
    w_u32(object + 0xb0, frame + 0x10);
    object = r_u32(request + 8);
    return G3DispatchStateEvent(target, object, game, 3, 0, frame);
}

uint32 G3Function8006EFE0(uint32 object, uint32 game, uint32 data, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006efe0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 flags = r_u16(data + 0xce);
    w_u16(data + 0xce, flags & 0xfdff);
    uint32 mode = r_u32(object + 0x154);
    uint32 result = flags & 1;
    if ((mode & 0x80001) == 0 || result == 0)
        return result;
    uint32 angle = (uint32)r_s16(data + 0xc8);
    uint32 cosine = G3Function8005B470(angle - 0x400);
    uint32 offset = cosine << 6;
    uint32 coordinate = r_u16(object + 0x58);
    w_u16(frame + 0x40, coordinate + (uint32)((sint32)offset >> 12));
    angle = (uint32)r_s16(data + 0xc8);
    uint32 sine = G3Function8005B590(angle - 0x400);
    offset = sine << 6;
    coordinate = r_u16(object + 0x5a);
    w_u16(frame + 0x42, coordinate + (uint32)((sint32)offset >> 12));
    coordinate = r_u16(object + 0x5c);
    w_u16(frame + 0x44, coordinate);
    uint32 source = frame + 0x40;
    uint32 high_address = source + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
    uint32 low_lane = source & 3;
    uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
    uint32 packed = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    uint32 height = (uint32)r_s16(frame + 0x44);
    uint32 destination = frame + 0x48;
    high_address = destination + 3;
    high_lane = high_address & 3;
    w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(frame + 0x4c, height);
    w_u32(frame + 0x34, 0x1f);
    w_u32(frame + 0x24, frame + 0x40);
    w_u32(frame + 0x28, frame + 0x48);
    uint32 bottom = r_u16(frame + 0x44);
    uint32 top = r_u16(frame + 0x4c);
    w_u32(frame + 0x38, object);
    w_u16(frame + 0x44, bottom - 0x80);
    w_u16(frame + 0x4c, top + 0x80);
    flags = r_u32(object + 0x10);
    game = game_progress.game_root_address;
    w_u32(object + 0x10, flags | 0x40);
    collision_state.QueryObjectBuckets(frame + 0x10, game, frame);
    flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags & 0xffffffbf);
    result = r_u32(frame + 0x10);
    if (result != 0)
    {
        flags = r_u16(data + 0xce);
        result = flags | 0x210;
        w_u16(data + 0xce, result);
    }
    return result;
}


uint32 G3Function8006DD7C(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006dd7c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 result = 1;
    uint32 contact = r_u32(object + 0xb0);
    uint32 state = r_u32(object + 0x24);
    sint32 type = r_s16(contact + 4);
    uint32 primitive = r_u32(contact + 8);
    bool plain = false;
    if (type == 1)
        plain = r_u8(primitive + 4) == 0;
    if ((sint32)(sint16)game_progress.game_mode == 1 || (sint32)(sint16)game_progress.play_mode == 6 || (r_u32(object + 0x154) & 0x32000000u) != 0)
        result = 0;
    if (r_s32(object + 0x154) < 0 && plain)
        result = 0;
    if (type == 1 && (!plain || r_u32(object + 0x154) == 0x40000000u))
    {
        uint32 matrix = r_u32(object + 0x30);
        if (r_s16(matrix + 0x32) == type)
            result = 0;
    }
    if (r_u32(object + 0x150) == 1 && plain)
    {
        sint32 shape = r_s16(contact + 6);
        uint32 face = r_u32(contact + 0xc);
        uint32 delta = contact + 0x28;
        bool move = shape == 1 && (r_u32(face) & 0x2000) != 0;
        if (!move && shape == 5)
            move = (r_u16(face) & 0x2000) != 0;
        if (!move)
        {
            result = 0;
            if (shape == 2)
                move = (r_u16(face + 6) & 0xf) != 8;
        }
        if (move)
        {
            uint32 position = r_u16(object + 0x58);
            uint32 offset = r_u16(delta);
            w_u16(object + 0x58, position + offset);
            position = r_u16(object + 0x5a);
            offset = r_u16(delta + 2);
            w_u16(object + 0x5a, position + offset);
            position = r_u16(object + 0x5c);
            offset = r_u16(delta + 4);
            w_u16(object + 0x5c, position + offset);
            G3Function8005F3A8(object, (const uint8 *)psx_addr(delta, 6));
            result = 0;
        }
    }
    if (r_s32(object + 0x154) >= 0 || !plain)
        return result;
    uint32 linked = r_u32(state + 0x1fc);
    if (linked == 0)
        return result;
    uint32 other = r_u32(contact + 0x14);
    if (other == linked)
        return result;
    if (other != 0 && other == r_u32(state + 0x17c))
        return result;
    w_u32(linked + 0xb0, contact);
    linked = r_u32(state + 0x1fc);
    uint32 target = r_u32(linked + 0xec);
    if (target != 0)
        G3DispatchStateEvent(target, linked, game, 0x12, contact, frame);
    return result;
}

uint32 G3Function80073B9C(uint32 game, uint32 magnitude, uint32 face, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073b9c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 player = player_lifecycle.object_address;
    uint32 flags = r_u32(player + 0x154);
    uint32 state = r_u32(player + 0x24);
    if (flags == 0x02000000u)
        return player;
    G3Function8006F468(game, frame);
    w_u16(state + 0xd0, 0);
    w_u16(state + 0xd2, 0);
    w_u16(state + 0xd4, 0);
    w_u16(state + 0xd8, 0);
    w_u16(state + 0xda, 0);
    w_u16(state + 0xdc, 0);
    if (face != 0)
    {
        uint32 level = r_u32(game + 0x48);
        uint32 terrain = r_u32(level);
        uint32 index = (uint32)r_s16(face + 8);
        uint32 normals = r_u32(terrain + 0x40);
        collision_state.DecodeNormal(index, normals, (uint8 *)psx_addr(frame + 0x10, 6));
    }
    else
    {
        w_u16(frame + 0x10, 0);
        w_u16(frame + 0x12, 0);
        w_u16(frame + 0x14, 0x1000);
    }
    uint32 product = (uint32)r_s16(frame + 0x10) * magnitude;
    player = player_lifecycle.object_address;
    w_u32(player + 0x104, (uint32)((sint32)product >> 12));
    product = (uint32)r_s16(frame + 0x12) * magnitude;
    w_u32(player + 0x108, (uint32)((sint32)product >> 12));
    product = (uint32)r_s16(frame + 0x14) * magnitude;
    uint32 position = r_u16(player + 0x5c);
    w_u32(player + 0x154, 0x00200000u);
    w_u32(player + 0x10c, (uint32)((sint32)product >> 12));
    uint32 displacement = r_u16(player + 0x10c);
    w_u16(player + 0x6e, 0x2e);
    w_u16(player + 0x5c, position + displacement);
    uint32 index = r_u16(state + 0x20);
    uint32 table = r_u32(state + 0x34);
    index -= 1;
    w_u16(state + 0xe0, index);
    uint32 offset = (uint32)((sint32)(index << 16) >> 15);
    uint32 result = r_u16(table + offset) - 1u;
    w_u16(state + 0xe2, result);
    return result;
}

uint32 G3Function8007408C(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007408c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return G3Function80073E44(object, game, 1, 1, frame);
}

uint32 G3Function80073CE8(uint32 game, uint32 magnitude, uint32 face, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073ce8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 player = player_lifecycle.object_address;
    uint32 result = G3Function8007408C(player, game, frame);
    if (result != 0)
        result = G3Function80073B9C(game, magnitude, face, frame);
    return result;
}

void G3Function8006E1B0(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006e1b0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 contact = r_u32(object + 0xb0);
    uint32 state = r_u32(object + 0x24);
    uint32 matrix = r_u32(object + 0x30);
    sint32 type = r_s16(contact + 4);
    sint32 shape = r_s16(contact + 6);
    uint32 primitive = r_u32(contact + 8);
    w_u32(frame + 0x10, primitive);
    uint32 face = r_u32(contact + 0xc);
    uint32 other = r_u32(contact + 0x14);
    if (shape == 0)
        return;
    if (other != 0)
    {
        bool notify = type == 4;
        if (!notify)
        {
            uint32 descriptor = r_u32(other + 0x1c);
            notify = r_s32(descriptor + 0x30) < 0;
        }
        if (notify)
        {
            uint32 flags = r_u32(other + 0x10) | 0x80000000u;
            w_u32(other + 0x10, flags);
            if ((flags & 0x04000000u) == 0)
            {
                uint32 target = r_u32(other + 0xec);
                if (target != 0)
                    G3DispatchStateEvent(target, other, game, 2010, object, frame);
            }
        }
    }
    if (type == 4 && shape == 3)
    {
        uint32 current_face = r_u32(contact + 0xc);
        uint32 flags = r_u16(current_face + 6);
        uint32 level = r_u32(game + 0x48);
        uint32 materials = r_u32(level + 0xf0);
        uint32 sequence = r_u32(materials + ((flags & 0x1e0) >> 1) + 0xc);
        if (sequence != 0)
            script_suspension.RunObjectScript(object, sequence + 4, frame);
    }
    if (G3Function8006DD7C(object, game, frame) == 0)
        return;
    if (shape == 1)
    {
        bool move = type == 4;
        if (!move)
        {
            primitive = r_u32(frame + 0x10);
            if (r_u8(primitive + 4) != 9)
                move = (r_u32(face) & 0x6000) == 0x2000;
        }
        if (move)
        {
            uint32 position = r_u16(object + 0x58);
            uint32 delta = r_u16(contact + 0x28);
            w_u16(object + 0x58, position + delta);
            position = r_u16(object + 0x5a);
            delta = r_u16(contact + 0x2a);
            w_u16(object + 0x5a, position + delta);
            position = r_u16(object + 0x5c);
            delta = r_u16(contact + 0x2c);
            w_u16(object + 0x5c, position + delta);
            G3Function8005F3A8(object, (const uint8 *)psx_addr(contact + 0x28, 6));
            if (type == shape)
            {
                uint32 touched = r_u32(contact + 0x14);
                uint32 platform = r_u32(state + 0x1e8);
                uint32 flags = r_u32(state + 0xb8);
                w_u32(state + 0xb8, flags | (touched == platform ? 0x10 : 4));
            }
        }
        if (type == 4)
        {
            w_u16(state + 0xce, r_u16(state + 0xce) | 1);
            return;
        }
        G3Function8006E6F4(object, contact, frame);
        return;
    }
    uint32 work = player_lifecycle.contact_workspace_address;
    G3Function800388C8(contact, (uint8 *)psx_addr(work + 0x14, 6), game, frame);
    if (type != 4)
    {
        if (type != 1)
            return;
        primitive = r_u32(frame + 0x10);
        if (r_u8(primitive + 4) != 0)
        {
            if (shape == 3)
                return;
            bool process = shape == type && (r_u32(face) & 0x2000) != 0;
            if (!process && shape == 5)
                process = (r_u16(face) & 0x2000) != 0;
            if (!process && shape == 2)
                process = (r_u16(face + 6) & 0xf) != 8;
            if (process)
                G3Function8006E6F4(object, contact, frame);
            return;
        }
    }
    bool move = (uint32)(shape - 2) < 2;
    if (move)
    {
        work = player_lifecycle.contact_workspace_address;
        w_u32(work + 0xc, face);
    }
    else if (shape == 5)
        move = (r_u16(face) & 0x2000) != 0;
    if (move)
    {
        if (type == 4)
        {
            bool mark = true;
            if (shape != 5 && (r_u16(face + 6) & 0xf) == 2)
            {
                w_u16(state + 0xce, r_u16(state + 0xce) | 0x41);
                mark = (r_u16(face + 6) & 0xf) != 2;
            }
            if (mark)
                w_u16(state + 0xce, r_u16(state + 0xce) | 1);
        }
        else if (type == 1)
        {
            uint32 mode = r_u32(object + 0x154);
            if ((mode & 0x4046a) != 0)
            {
                work = player_lifecycle.contact_workspace_address;
                uint32 axis = (uint32)r_s16(matrix + 2);
                uint32 normal = (uint32)r_s16(work + 0x14);
                uint32 dot = axis * normal;
                axis = (uint32)r_s16(matrix + 8);
                normal = (uint32)r_s16(work + 0x16);
                dot += axis * normal;
                axis = (uint32)r_s16(matrix + 0xe);
                normal = (uint32)r_s16(work + 0x18);
                dot += axis * normal;
                if ((sint32)dot > 0x00f00000 && ((shape == 5 && (mode & 0x402) != 0) || (uint32)(shape - 2) < 2))
                    w_u16(state + 0xce, r_u16(state + 0xce) | 2);
            }
            w_u16(state + 0xce, r_u16(state + 0xce) | 4);
            if (shape == 2 || shape == 5)
            {
                uint32 touched = r_u32(contact + 0x14);
                uint32 platform = r_u32(state + 0x1e8);
                uint32 flags = r_u32(state + 0xb8);
                w_u32(state + 0xb8, flags | (touched == platform ? 0x10 : 4));
            }
            else if (shape == 3)
                w_u32(state + 0xb8, r_u32(state + 0xb8) | 4);
        }
        uint32 position = r_u16(object + 0x58);
        uint32 delta = r_u16(contact + 0x28);
        w_u16(object + 0x58, position + delta);
        position = r_u16(object + 0x5a);
        delta = r_u16(contact + 0x2a);
        w_u16(object + 0x5a, position + delta);
        position = r_u16(object + 0x5c);
        delta = r_u16(contact + 0x2c);
        w_u16(object + 0x5c, position + delta);
        G3Function8005F3A8(object, (const uint8 *)psx_addr(contact + 0x28, 6));
    }
    if (r_u32(object + 0x150) != 0 || shape == 5)
        return;
    uint32 flags = r_u16(face + 6);
    if ((flags & 1) != 0)
        return;
    uint32 current_game = game_progress.game_root_address;
    uint32 level = r_u32(current_game + 0x48);
    uint32 materials = r_u32(level + 0xf0);
    if ((r_u32(materials + ((flags & 0x1e0) >> 1)) & 1) != 0)
    {
        uint32 magnitude = (uint32)r_s16(state + 0x10);
        G3Function80073CE8(game, magnitude, face, frame);
    }
}

uint32 G3Function8006F468(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006f468, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 player = player_lifecycle.object_address;
    uint32 result = r_u32(player + 0x150);
    uint32 state = r_u32(player + 0x24);
    if (result == 1)
    {
        uint32 flags = r_u32(player + 0x128);
        if ((flags & 0x20000) == 0 && r_u32(player + 0x154) != 0x02000000u)
            G3Function800726FC(player, game, state, frame);
        result = r_u32(player + 0x150);
    }
    if (result == 0)
    {
        uint32 flags = r_u32(player + 0x154);
        result = 0x20000;
        if ((flags & 0x76400000u) == 0)
        {
            w_u32(player + 0x154, result);
            result = 0x13;
            w_u16(player + 0x6e, result);
            w_u16(player + 0x5e, 0);
            w_u16(state + 0xc4, 0);
        }
    }
    return result;
}

uint32 G3Function8005ACE4(uint32 output, uint32 first, uint32 second, uint32 magnitude, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005ace4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    sint32 length = (sint16)(magnitude & 0xffff);
    length /= 5;
    uint16 difference[3];
    uint16 scaled[3];
    uint32 right = r_u16(second);
    uint32 left = r_u16(first);
    difference[0] = (uint16)(right - left);
    right = r_u16(second + 2);
    left = r_u16(first + 2);
    difference[2] = 0;
    difference[1] = (uint16)(right - left);
    G3VectorScaleToLength((uint8 *)scaled, (uint32)(sint32)(sint16)length, (const uint8 *)difference);
    w_u32(output + 4, (uint32)(sint16)scaled[0]);
    w_u32(output + 8, (uint32)(sint16)scaled[1]);
    uint32 x = r_u32(output + 4);
    uint32 z = (uint32)(sint16)scaled[2];
    w_u32(output + 4, x << 16);
    uint32 y = r_u32(output + 8);
    w_u32(output + 0xc, z);
    w_u32(output + 0xc, z << 16);
    uint32 result = y << 16;
    w_u32(output + 8, result);
    return result;
}

uint32 G3Function8006E6F4(uint32 object, uint32 contact, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006e6f4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 player = player_lifecycle.object_address;
    uint32 primitive = r_u32(contact + 8);
    uint32 other = r_u32(contact + 0x14);
    uint32 kind = r_u8(primitive + 4);
    uint32 state = r_u32(player + 0x24);
    if (kind != 9)
        return 9;
    if (other != 0)
    {
        G3Function8003C548(contact, frame + 0x30, frame + 0x31);
        uint32 first_kind = r_u8(frame + 0x30);
        if (first_kind - 6u < 4)
        {
            uint32 second_kind = r_u8(frame + 0x31);
            if (second_kind == kind || second_kind - 3u < 3)
            {
                G3Function8005ACE4(frame + 0x18, object + 0x58, other + 0x58, 250, frame);
                w_u32(frame + 0x18, 1);
                w_u16(frame + 0x28, 0);
                w_u16(frame + 0x2a, 0);
                w_u32(frame + 0x2c, contact);
                if ((r_u32(object + 0x134) & 2) != 0)
                    w_u16(frame + 0x2a, 1);
                if ((r_u32(object + 0x128) & 8) == 0)
                {
                    uint32 linked = r_u32(state + 0x1fc);
                    if (linked == 0 || r_u32(contact + 0x14) != linked)
                    {
                        uint32 descriptor = r_u32(other + 0x1c);
                        if ((r_u32(descriptor + 0x30) & 0x1000) != 0)
                        {
                            uint32 current_other = r_u32(contact + 0x14);
                            uint32 flags = r_u32(current_other + 0x14);
                            descriptor = r_u32(current_other + 0x1c);
                            w_u32(current_other + 0x14, flags | 0x200);
                            if (r_u32(descriptor + 0x10) != 0)
                                w_u32(object + 0x128, r_u32(object + 0x128) | 0x10000);
                        }
                        else
                            G3Function8003F128(0x810, 0);
                        w_u32(frame + 0x10, 6);
                        w_u32(frame + 0x14, 0);
                        controller_vibration.StartEffect(0, 1, 0xffffffffu, 0x266, frame);
                    }
                }
                uint32 mode = r_u32(object + 0x154);
                switch (mode)
                {
                case 0x10:
                case 0x2000:
                    w_u16(frame + 0x28, 0);
                    break;
                case 0x20:
                case 0x80:
                    w_u16(frame + 0x28, 1);
                    break;
                case 0x200:
                    w_u16(frame + 0x28, 1);
                    w_u32(other + 0x14, r_u32(other + 0x14) | 2);
                    break;
                case 0x40000:
                    w_u16(frame + 0x28, 2);
                    w_u32(other + 0x14, r_u32(other + 0x14) | 0x01000000u);
                    break;
                }
                sint32 response = r_s16(frame + 0x28);
                if (response == 1)
                    w_u32(other + 0x14, r_u32(other + 0x14) | 2);
                else if (response == 0)
                    w_u32(other + 0x14, r_u32(other + 0x14) | 1);
                else if (response == 2)
                    w_u32(other + 0x14, r_u32(other + 0x14) | 0x01000000u);
                uint32 target = r_u32(other + 0xec);
                if (target != 0)
                {
                    uint32 game = game_progress.game_root_address;
                    G3DispatchStateEvent(target, other, game, 8, frame + 0x18, frame);
                }
            }
        }
    }
    uint32 result = r_u32(object + 0x128) & 8;
    if (result != 0)
        return result;
    uint32 linked = r_u32(state + 0x1fc);
    if (linked != 0)
    {
        result = r_u32(contact + 0x14);
        if (result == linked)
            return result;
    }
    sint32 shape = r_s16(contact + 6);
    if (shape == 1 || shape == 5)
    {
        uint32 face = r_u32(contact + 0xc);
        if ((r_u16(face) & 0x2000) != 0)
        {
            uint32 pool = game_progress.effect_pool_address;
            SpawnJointWhackBurst(object, pool, frame);
        }
    }
    result = r_u32(object + 0x128) | 8;
    w_u32(object + 0x128, result);
    return result;
}

void G3Function8004D8A0(uint32, uint32 mode)
{
    FUNCTION_MARKER(0x8004d8a0, "SLUS_008.06");
    game_progress.camera_gate = (uint16)(mode);
}

uint32 G3Function80073E44(uint32 object, uint32 game, uint32 mode, uint32 force, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073e44, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x80;
    uint32 flags = r_u32(player + 0x134);
    uint32 state = r_u32(player + 0x24);
    uint32 enabled = 1;
    do
    {
        if ((flags & 0x20) != 0)
            break;
        if (r_u32(state + 0x1fc) != 0)
        {
            w_u32(frame + 0x2c, frame + 0x30);
            w_u16(frame + 0x34, 0);
            w_u16(frame + 0x36, 0);
            uint32 linked = r_u32(state + 0x1fc);
            uint32 target = r_u32(linked + 0xec);
            if (target != 0)
                G3DispatchStateEvent(target, linked, game, 8, frame + 0x18, frame);
            break;
        }
        if (r_u32(player + 0x150) == 6)
        {
            if (r_u32(state + 0x174) != 0)
                enabled = 0;
            else
            {
                uint32 camera = r_u32(game + 0x4c);
                G3Function8004D8A0(camera, 0);
                camera = r_u32(game + 0x4c);
                G3Function80051FE4(camera, frame);
            }
        }
        player = player_lifecycle.object_address;
        uint32 activity = r_u32(player + 0x150);
        if (activity != 0 && activity != 2 && activity != 3 && activity != 1 && activity != 6)
            break;
        if (force == 0)
        {
            player = player_lifecycle.object_address;
            if ((r_u32(player + 0x154) & 0x52642030u) != 0)
                break;
        }
        if (r_s16(state + 0x1d6) != 0)
            break;
        player = player_lifecycle.object_address;
        if ((r_u32(player + 0x154) & 0x44000000u) != 0)
            break;
        if (r_s16(state + 0x120) != 0)
            break;
        if (r_u32(state + 0x1b8) != 0)
            break;
        w_u32(frame + 0x10, enabled);
        G3Function80073854(object, player, state, mode, frame);
        G3Function80073D44(game, frame);
        w_u16(state + 0x120, 60);
        voice_stream.RequestRandom(8, 5, frame);
        w_u32(frame + 0x10, 0x12);
        w_u32(frame + 0x14, 0);
        controller_vibration.StartEffect(0, 1, 0xffffffffu, 0x1000, frame);
    } while (false);
    return (uint32)(sint32)(sint16)game_progress.health_current;
}

uint32 G3Function8006EB20(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006eb20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    uint32 material = 0;
    uint32 player = player_lifecycle.object_address;
    uint32 state = r_u32(player + 0x24);
    if ((sint32)(sint16)game_progress.game_mode == 1)
        return 1;
    uint32 result = r_u32(player + 0x154) & 0x32000000u;
    if (result != 0)
        return result;
    if ((r_u32(player + 0x18) & 1) == 0)
    {
        uint32 flags = r_u32(player + 0x10);
        uint32 face = r_u32(player + 0xf8);
        flags &= 0xbfffffffu;
        w_u32(player + 0x10, flags);
        bool update = false;
        if (face != 0)
        {
            uint32 attributes = r_u16(face + 6);
            uint32 level = r_u32(game + 0x48);
            uint32 materials = r_u32(level + 0xf0);
            material = materials + ((attributes & 0x1e0) >> 1);
            if ((r_u32(material) & 0x10) != 0)
                w_u32(player + 0x10, flags | 0x40000000u);
            update = (r_u32(material) & 0x80) == 0;
        }
        else
        {
            face = r_u32(state + 0x214);
            if (face != 0)
            {
                uint32 attributes = r_u16(face + 6);
                uint32 level = r_u32(game + 0x48);
                uint32 materials = r_u32(level + 0xf0);
                material = materials + ((attributes & 0x1e0) >> 1);
                update = (r_u32(material) & 0x90) == 0;
            }
        }
        if (update)
            G3Function800734C8(player, frame);
    }
    uint32 activity = r_u32(player + 0x150);
    if (activity - 2u < 2)
        return 1;
    if ((r_u32(player + 0x128) & 0x1000) != 0)
        return 1;
    if (activity == 1)
    {
        uint32 flags = r_u32(player + 0x10);
        uint32 input = (flags & 0x100) != 0 ? 0x800a0d28 : game + 0x70;
        G3Function800727A4(player, game, 0x80099e7c, frame);
        G3Function8007246C(player, game, state, input, frame);
    }
    else
    {
        if ((r_u32(player + 0x154) & 0x7000) != 0)
        {
            sint32 height = r_s16(player + 0x5c);
            sint32 floor_height = r_s16(player + 0xe0);
            if (height + 0x20 < floor_height && height + 0x100 >= floor_height)
            {
                w_u16(frame + 0x70, r_u16(player + 0x58));
                w_u16(frame + 0x72, r_u16(player + 0x5a));
                w_u16(frame + 0x74, r_u16(player + 0x5c));
                uint32 source = frame + 0x70;
                uint32 high_address = source + 3;
                uint32 high_lane = high_address & 3;
                uint32 high = r_masked_u32(high_address & 0xfffffffcu, (1u << (high_lane + 1)) - 1);
                uint32 low_lane = source & 3;
                uint32 low = r_masked_u32(source & 0xfffffffcu, (15u << low_lane) & 15);
                uint32 packed = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
                uint32 z = (uint32)r_s16(frame + 0x74);
                uint32 destination = frame + 0x78;
                high_address = destination + 3;
                high_lane = high_address & 3;
                w_masked_u32(high_address & 0xfffffffcu, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                low_lane = destination & 3;
                w_masked_u32(destination & 0xfffffffcu, packed << (low_lane * 8), (15u << low_lane) & 15);
                w_u16(frame + 0x7c, z);
                w_u32(frame + 0x64, 0x1f);
                w_u32(frame + 0x54, frame + 0x70);
                w_u32(frame + 0x58, frame + 0x78);
                uint32 bottom = r_u16(frame + 0x74);
                uint32 top = r_u16(frame + 0x7c);
                w_u32(frame + 0x68, player);
                w_u16(frame + 0x74, bottom - 0x100);
                w_u16(frame + 0x7c, top + 0x80);
                uint32 flags = r_u32(player + 0x10);
                uint32 current_game = game_progress.game_root_address;
                w_u32(player + 0x10, flags | 0x40);
                collision_state.QueryObjectBuckets(frame + 0x40, current_game, frame);
                w_u32(player + 0x10, r_u32(player + 0x10) & 0xffffffbfu);
                w_u16(player + 0xe0, r_u16(frame + 0x74));
            }
        }
        if (r_s32(player + 0x10c) <= 0)
        {
            sint32 height = r_s16(player + 0x5c);
            sint32 floor_height = r_s16(player + 0xe0);
            if (height - 0x40 < floor_height && floor_height < height + 0x80)
            {
                uint32 request = state + 0x13c;
                w_u16(frame + 0x14, 4);
                uint32 value = r_u16(request);
                w_u32(frame + 0x18, 0);
                w_u16(frame + 0x16, value);
                value = r_u32(request + 4);
                w_u32(frame + 0x20, player);
                w_u32(frame + 0x1c, value);
                w_u32(frame + 0x24, r_u32(request + 8));
                value = r_u16(player + 0xdc);
                w_u16(frame + 0x30, value);
                w_u16(frame + 0x28, value);
                value = r_u16(player + 0xde);
                w_u16(frame + 0x32, value);
                w_u16(frame + 0x2a, value);
                value = r_u16(player + 0xe0);
                w_u16(frame + 0x38, 0);
                w_u16(frame + 0x3a, 0);
                w_u16(frame + 0x32, value);
                w_u16(frame + 0x2a, value);
                uint32 target_height = r_u16(player + 0xe0);
                uint32 current_height = r_u16(player + 0x5c);
                w_u16(frame + 0x3c, target_height - current_height);
                w_u32(player + 0xb0, frame + 0x10);
                G3Function8006E1B0(player, game, frame);
                w_u32(request + 0x14, player + 0xdc);
                G3Function8006F11C(request, (const uint8 *)psx_addr(frame + 0x38, 6), frame);
            }
        }
        bool supported = false;
        if (r_u32(player + 0xf8) != 0)
        {
            if ((r_u32(player + 0x18) & 1) == 0)
            {
                uint32 sequence = r_u32(material + 0xc);
                if (sequence != 0)
                    script_suspension.RunObjectScript(player, sequence + 4, frame);
            }
            if (r_u32(player + 0xf8) != 0)
            {
                bool adjust = false;
                uint32 previous = 0;
                if ((r_u32(player + 0x18) & 1) == 0)
                {
                    sint32 previous_signed = r_s16(state + 0x258);
                    previous = r_u16(state + 0x258);
                    if (previous_signed != 5 && r_s32(player + 0x10c) <= 0)
                        adjust = (r_u32(material) & 0x40) != 0;
                }
                if (adjust)
                {
                    uint32 height = r_u16(player + 0x100);
                    uint32 difference = (uint32)(sint32)(sint16)(height - previous);
                    G3Function8006EA4C(player, game, state, difference, frame);
                    supported = true;
                }
                else
                    supported = r_u32(player + 0xf8) != 0;
            }
        }
        if (!supported && (r_u16(state + 0xce) & 1) != 0)
            w_u16(state + 0x258, 5);
    }
    uint32 saved_face = r_u32(player + 0xf8);
    uint32 saved_words[2];
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 source = player + 0xfc + word * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffcu, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffcu, (15u << low_lane) & 15);
        saved_words[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 destination = frame + 0x40 + word * 4;
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffcu, saved_words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        uint32 low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffcu, saved_words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    G3Function8006EFE0(player, game, state, 0, frame);
    w_u32(player + 0xf8, saved_face);
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 source = frame + 0x40 + word * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffcu, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffcu, (15u << low_lane) & 15);
        saved_words[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 destination = player + 0xfc + word * 4;
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffcu, saved_words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        uint32 low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffcu, saved_words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    uint32 flags = r_u16(state + 0xce);
    result = flags & 0xff7f;
    if ((flags & 1) != 0)
    {
        uint32 work = player_lifecycle.contact_workspace_address;
        w_u16(state + 0xce, flags | 0x80);
        result = r_u32(work + 0xc);
        w_u32(player + 0xa8, result);
    }
    else
    {
        w_u16(state + 0xce, result);
        w_u32(player + 0xa8, 0);
    }
    return result;
}

uint32 G3Function8006EA4C(uint32 object, uint32, uint32 state, uint32 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006ea4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if ((r_u16(state + 0xce) & 1) != 0)
    {
        uint32 position = (uint32)r_s16(object + 0x5c);
        uint32 velocity = r_u32(object + 0x10c);
        if ((sint32)(position + velocity) >= (sint32)(sint16)height)
            return 0;
    }
    uint32 position = r_u16(object + 0x5c);
    uint32 difference = height - position;
    uint8 displacement[6] = {0};
    WriteLe16(displacement + 4, difference);
    uint32 velocity = r_u32(object + 0x10c);
    sint32 delta = (sint32)(sint16)difference;
    if (delta < (sint32)velocity)
    {
        uint32 result = 0u - (uint32)delta;
        if (delta >= 0)
            w_u32(object + 0x10c, result);
        return result;
    }
    uint32 work = player_lifecycle.contact_workspace_address;
    w_u16(work + 0x14, 0);
    w_u16(work + 0x16, 0);
    w_u16(work + 0x18, 0x1000);
    w_u16(state + 0xce, r_u16(state + 0xce) | 0x11);
    position = r_u16(object + 0x5c);
    difference = ReadLe16(displacement + 4);
    w_u16(object + 0x5c, position + difference);
    return G3Function8005F3A8(object, displacement);
}

uint32 G3Function800734C8(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800734c8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 result = r_u32(object + 0x18) & 1;
    if (result != 0)
        return result;
    uint32 parameters = 0;
    uint32 face = r_u32(object + 0xf8);
    if (face != 0)
    {
        uint32 game = game_progress.game_root_address;
        uint32 flags = r_u16(face + 6);
        uint32 level = r_u32(game + 0x48);
        uint32 materials = r_u32(level + 0xf0);
        uint32 material = materials + ((flags & 0x1e0) >> 1);
        if ((r_u32(material) & 0x10) != 0)
            parameters = r_u32(material + 8);
    }
    if (parameters == 0)
        parameters = named_resources.Get(G3ResourceWaterfx);
    if (parameters != 0)
        return UpdateWaterContact(object, parameters, frame);
    return 0x800a0000u;
}

uint32 G3Function800727A4(uint32 object, uint32 game, uint32 animations, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800727a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 state = r_u32(object + 0x24);
    uint32 source = 0x800a0294;
    uint32 high_address = source + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffcu, (1u << (high_lane + 1)) - 1);
    uint32 low_lane = source & 3;
    uint32 low = r_masked_u32(source & 0xfffffffcu, (15u << low_lane) & 15);
    uint32 packed = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    uint32 third = (uint32)r_s16(source + 4);
    uint32 destination = frame + 0x10;
    high_address = destination + 3;
    high_lane = high_address & 3;
    w_masked_u32(high_address & 0xfffffffcu, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffcu, packed << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(frame + 0x14, third);
    for (uint32 attempt = 0; attempt < 2; ++attempt)
    {
        w_u16(state + 0xce, r_u16(state + 0xce) & 0xff80);
        G3Function80070B54(game, animations, frame);
        uint32 selector = frame + 0x10;
        do
        {
            uint32 index = (uint32)r_s16(selector);
            uint32 face = r_u32(0x80099e7c + index * 0x34 + 0xc);
            bool valid = false;
            if (face != 0)
            {
                uint32 attributes = r_u16(face + 6);
                bool inspect = true;
                if ((attributes & 1) == 0)
                {
                    uint32 current_game = game_progress.game_root_address;
                    uint32 level = r_u32(current_game + 0x48);
                    uint32 materials = r_u32(level + 0xf0);
                    inspect = (r_u32(materials + ((attributes & 0x1e0) >> 1)) & 1) == 0;
                    if (inspect)
                        index = (uint32)r_s16(selector);
                }
                if (inspect)
                {
                    face = r_u32(0x80099e7c + index * 0x34 + 0xc);
                    uint32 shape = r_u16(face + 6) & 0xf;
                    valid = shape == 4 || shape != 2;
                }
            }
            if (!valid)
                w_u16(state + 0xce, r_u16(state + 0xce) | 0x420);
            selector += 2;
        } while ((sint32)selector < (sint32)(frame + 0x16));
        if ((r_u16(state + 0xce) & 0x20) == 0)
            break;
        uint32 x = r_u16(object + 0x70);
        uint32 y = r_u16(object + 0x72);
        uint32 z = r_u16(object + 0x74);
        w_u16(object + 0x58, x);
        w_u16(object + 0x5a, y);
        w_u16(object + 0x5c, z);
        uint32 rotation = r_u16(state + 0x1c0);
        uint32 work = player_lifecycle.contact_workspace_address;
        w_u16(object + 0x60, rotation);
        w_u16(object + 0x62, r_u16(state + 0x1c2));
        w_u16(object + 0x64, r_u16(state + 0x1c4));
        w_u32(work + 0xc, r_u32(state + 0x1dc));
        if (r_u32(state + 0x1dc) != 0)
        {
            w_u16(work + 0x14, r_u16(state + 0x1e0));
            w_u16(work + 0x16, r_u16(state + 0x1e2));
            w_u16(work + 0x18, r_u16(state + 0x1e4));
        }
        uint32 end = r_u16(state + 0x20);
        uint32 key = r_u16(state + 0xe4);
        w_u16(state + 0xe0, end - 1);
        w_u16(state + 0xe2, key - 1);
        if (r_u16(object + 0x6e) == 0xc)
        {
            w_u16(object + 0x5e, 0);
            w_u16(object + 0x6e, 0xe);
        }
    }
    uint32 work = player_lifecycle.contact_workspace_address;
    uint32 result = r_u32(work + 0xc);
    w_u32(state + 0x1dc, result);
    if (result != 0)
    {
        w_u16(state + 0x1e0, r_u16(work + 0x14));
        w_u16(state + 0x1e2, r_u16(work + 0x16));
        result = r_u16(work + 0x18);
        w_u16(state + 0x1e4, result);
    }
    return result;
}

uint32 G3Function8007246C(uint32 object, uint32 game, uint32 state, uint32 input, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007246c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 flags = r_u32(object + 0x128);
    uint32 result = flags & 0x10000000u;
    if (result != 0)
        return result;
    if ((r_u32(input + 4) & 0x80) == 0 && (flags & 0x100) == 0)
    {
        uint32 work = player_lifecycle.contact_workspace_address;
        result = r_u32(work + 0xc);
        if (result != 0)
            return result;
    }
    uint32 work = player_lifecycle.contact_workspace_address;
    uint32 face = r_u32(work + 0xc);
    uint32 found = G3Function8007225C(frame + 0x10);
    flags = r_u32(object + 0x128);
    if ((flags & 0x100) != 0)
        w_u32(object + 0x128, flags & 0xfffffeffu);
    w_u32(state + 0x1dc, 0);
    G3Function800726FC(object, game, state, frame);
    if (found == 0)
    {
        w_u32(object + 0x154, 8);
        return 8;
    }
    bool boost = false;
    if (face != 0)
    {
        uint32 attributes = r_u16(face + 6);
        uint32 level = r_u32(game + 0x48);
        uint32 materials = r_u32(level + 0xf0);
        boost = (r_u32(materials + ((attributes & 0x1e0) >> 1)) & 0x20) != 0;
    }
    if (boost)
        w_u32(object + 0x10c, 100);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = r_u16(frame + 0x10 + axis * 2);
        sint32 signed_value = (sint32)(sint16)value;
        uint32 delta = boost ? (uint32)(signed_value >> 3) : (uint32)((signed_value >> 4) + (signed_value >> 6));
        w_u16(frame + 0x18 + axis * 2, delta);
    }
    if (boost)
    {
        uint32 end = r_u16(state + 0x20);
        uint32 key = r_u16(state + 0xe4);
        w_u16(state + 0xe0, end - 1);
        w_u16(state + 0xe2, key - 1);
    }
    uint32 position = r_u16(object + 0x58);
    uint32 delta = r_u16(frame + 0x18);
    w_u16(object + 0x58, position + delta);
    position = r_u16(object + 0x5a);
    delta = r_u16(frame + 0x1a);
    uint32 y = position + delta;
    uint32 z = r_u16(object + 0x5c);
    w_u16(object + 0x5a, y);
    delta = r_u16(frame + 0x1c);
    z += delta;
    w_u16(object + 0x5c, z);
    if ((sint16)r_u16(frame + 0x14) < -0xfc2)
        w_u16(object + 0x5c, z - 0x40);
    G3Function8006F468(game, frame);
    uint32 x_velocity = (uint32)((sint32)(sint16)r_u16(frame + 0x18) >> 4);
    w_u16(state + 0xd0, x_velocity);
    uint32 y_delta = r_u16(frame + 0x1a);
    uint32 x_acceleration = 0u - (uint32)((sint32)(sint16)x_velocity >> 3);
    uint32 y_velocity = (uint32)((sint32)(sint16)y_delta >> 4);
    w_u16(state + 0xd2, y_velocity);
    uint32 z_delta = r_u16(frame + 0x1c);
    w_u16(state + 0xd8, x_acceleration);
    y_velocity = r_u16(state + 0xd2);
    w_u16(state + 0xdc, 0);
    uint32 z_velocity = (uint32)((sint32)(sint16)z_delta >> 4);
    result = 0u - (uint32)((sint32)(sint16)y_velocity >> 3);
    w_u16(state + 0xd4, z_velocity);
    w_u16(state + 0xda, result);
    return result;
}

uint32 G3Function8007225C(uint32 output)
{
    FUNCTION_MARKER(0x8007225c, "SLUS_008.06");
    uint32 found = 0;
    w_u16(output, 0);
    w_u16(output + 2, 0);
    w_u16(output + 4, 0);
    for (uint32 row = 0; row < 10; ++row)
    {
        uint32 record = 0x80099e7c + row * 0x34;
        if (r_u32(record + 0xc) != 0)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 sum = r_u16(output + axis * 2);
                uint32 value = r_u16(record + 0x14 + axis * 2);
                w_u16(output + axis * 2, sum + value);
            }
            found = 1;
        }
    }
    if (found == 0)
        return 0;
    sint32 x = r_s16(output);
    sint32 y = r_s16(output + 2);
    sint32 z = r_s16(output + 4);
    sint32 first = (sint16)(x < 0 ? -x : x);
    sint32 second = (sint16)(y < 0 ? -y : y);
    sint32 third = (sint16)(z < 0 ? -z : z);
    if (first > second)
    {
        sint32 temporary = first;
        first = second;
        second = temporary;
    }
    if (second > third)
    {
        sint32 temporary = second;
        second = third;
        third = temporary;
    }
    if (first > second)
    {
        sint32 temporary = first;
        first = second;
        second = temporary;
    }
    sint32 divisor = (third * 30 + second * 12 + first * 9) / 8;
    if (divisor != 0)
    {
        uint32 x_bits = (uint32)r_s16(output) << 14;
        uint32 x_result = (uint32)((sint32)x_bits / divisor);
        uint32 y_bits = (uint32)r_s16(output + 2) << 14;
        uint32 y_result = (uint32)((sint32)y_bits / divisor);
        uint32 z_bits = (uint32)r_s16(output + 4) << 14;
        uint32 z_result = (uint32)((sint32)z_bits / divisor);
        w_u16(output, x_result);
        w_u16(output + 2, y_result);
        w_u16(output + 4, z_result);
    }
    return found;
}

uint32 G3Function80039DBC(sint32 value, sint32 factor)
{
    FUNCTION_MARKER(0x80039dbc, "SLUS_008.06");
    uint32 product = (uint32)value * (uint32)factor;
    sint32 change = (sint32)product >> 12;
    if (change == 0 && factor != 0)
        return 0;
    if (value >= 0 ? value < change : change < value)
        return 0;
    return (uint32)value - (uint32)change;
}
