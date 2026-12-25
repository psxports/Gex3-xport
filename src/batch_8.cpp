#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 G3Function8003C548(uint32 contact, uint32 first_type, uint32 second_type)
{
    FUNCTION_MARKER(0x8003c548, "SLUS_008.06");
    w_u8(first_type, 0xff);
    w_u8(second_type, 0xff);
    sint32 kind = r_s16(contact + 4);
    if (kind == 5)
    {
        uint32 data = r_u32(contact + 8);
        w_u8(first_type, r_u8(data + 3));
    }
    else if (kind == 1)
    {
        uint32 data = r_u32(contact + 8);
        w_u8(first_type, r_u8(data + 5));
    }
    else if (kind == 2)
    {
        uint32 data = r_u32(contact + 8);
        w_u8(first_type, r_u8(data + 0xb));
    }
    kind = r_s16(contact + 6);
    uint32 result = 2;
    if (kind == 5)
    {
        uint32 data = r_u32(contact + 0xc);
        result = r_u8(data + 3);
        w_u8(second_type, result);
    }
    else if (kind == 1)
    {
        uint32 data = r_u32(contact + 0xc);
        result = r_u8(data + 5);
        w_u8(second_type, result);
    }
    else if (kind == 2)
    {
        uint32 data = r_u32(contact + 0xc);
        result = r_u8(data + 0xb);
        w_u8(second_type, result);
    }
    return result;
}

uint32 G3Function8003C6E0(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c6e0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 contact = r_u32(object + 0xb0);
    uint32 linked = r_u32(contact + 0x14);
    G3Function8003C548(contact, frame + 0x28, frame + 0x29);
    uint32 first_type = r_u8(frame + 0x28);
    w_u32(frame + 0x10, 1);
    w_u16(frame + 0x20, 0);
    w_u16(frame + 0x22, 0);
    w_u32(frame + 0x24, contact);
    bool notify_linked = false;
    if (first_type - 6 < 4)
    {
        uint32 second_type = r_u8(frame + 0x29);
        if (second_type == 9 || second_type - 3 < 3)
            notify_linked = true;
        else
            notify_linked = r_s16(contact + 6) == 4;
    }
    if (notify_linked)
    {
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 flags = r_u32(descriptor + 0x30);
        uint32 type = 0;
        if (flags & 1)
            type = 3;
        else if (flags & 2)
            type = 4;
        else if (flags & 0x08000000)
            type = 7;
        else
        {
            uint32 secondary_flags = r_u32(descriptor + 0x3c);
            if (secondary_flags & 8)
                type = 9;
            else if (secondary_flags & 4)
                type = 8;
        }
        if (type != 0)
            w_u16(frame + 0x20, type);
        uint32 target = r_u32(linked + 0xec);
        if (target == 0)
            return target;
        return G3DispatchStateEvent(target, linked, game, 8, frame + 0x10, frame);
    }
    uint32 flags = r_u16(object + 0x116);
    if ((flags & 0x200) == 0)
        return 9;
    first_type = r_u8(frame + 0x28);
    uint32 result = first_type - 3;
    if (first_type != 9)
    {
        result = result < 3;
        if (result == 0)
            return result;
    }
    sint32 kind = r_s16(contact + 6);
    if (kind == 3)
        return 3;
    uint32 target = r_u32(object + 0xec);
    if (target == 0)
        return target;
    return G3DispatchStateEvent(target, object, game, 8, frame + 0x10, frame);
}

uint32 G3Function8003B8A8(uint32 object, uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b8a8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 contact = r_u32(payload + 0x14);
    uint32 linked = r_u32(contact + 0x10);
    uint32 controlled = r_u32(game + 0x50);
    bool player_contact = linked == controlled;
    if (player_contact)
    {
        uint32 current = r_u32(linked + 0x138);
        uint32 previous = r_u32(object + 0x128);
        if (previous == current)
            return previous;
        w_u32(object + 0x128, current);
    }
    uint32 flags = r_u16(object + 0x116);
    if ((flags & 8) == 0 && (!player_contact || (flags & 0x40) == 0))
        G3Function8003CBC0(object, object + 0x114, payload, frame);
    sint32 mode = r_s8(object + 0x114);
    if (mode <= 0)
    {
        uint32 selector = (uint32)r_s8(object + 0x115);
        return G3Function80038798(object, selector, 0, frame);
    }
    sint32 side = r_s16(payload + 0x10);
    uint32 mask;
    if (side == 0)
        mask = 0x10000;
    else if (side == 1)
        mask = 0x20000;
    else
        return 0xffffffff;
    return G3Function800193F8(mask, object, frame);
}

uint32 G3Function8003CBC0(uint32 object, uint32 state, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003cbc0, "SLUS_008.06");
    uint32 contact = r_u32(payload + 0x14);
    sint32 kind = r_s16(contact + 6);
    uint32 data = r_u32(contact + 8);
    uint32 value;
    if (kind == 5)
        value = (uint32)r_s16(data);
    else
        value = r_u32(data);
    uint32 blocked = value & 0x8000;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 flags = r_u32(descriptor);
    if ((flags & 0x20000000) != 0)
    {
        uint32 payload_flags = r_u16(payload + 0x12);
        if ((payload_flags & 1) == 0)
            blocked = 1;
    }
    descriptor = r_u32(object + 0x1c);
    flags = r_u32(descriptor);
    if (flags & 0x02000000)
    {
        sint32 side = r_s16(payload + 0x10);
        if (side != 2)
            blocked = 1;
    }
    else if (flags & 0x01000000)
    {
        sint32 side = r_s16(payload + 0x10);
        if (side != 0)
            blocked = 1;
    }
    else if (flags & 0x04000000)
    {
        sint32 side = r_s16(payload + 0x10);
        if (side != 1 && side != 3)
            blocked = 1;
    }
    if (blocked != 0)
        return 0;
    if (state != 0)
    {
        uint32 previous = r_u8(state);
        uint32 decrement = r_u8(payload);
        uint32 remaining = previous - decrement;
        w_u8(state, remaining);
        if ((sint32)(remaining << 24) <= 0)
            w_u8(state, 0);
    }
    return 1;
}

uint32 G3Function80038798(uint32 object, uint32 selector, uint32 random_range, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038798, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = r_u32(object + 0x18);
    uint32 descriptor = r_u32(object + 0x1c);
    w_u32(object + 0x18, flags | 0x200);
    G3Function800376A4(object, frame);
    uint32 intro = r_u32(object + 0x20);
    if (intro != 0)
    {
        uint32 intro_flags = level_resources.Placement(intro).flags;
        level_resources.Placement(intro).flags = intro_flags | 0x10;
    }
    if (random_range != 0)
    {
        sint32 random = (sint32)game_random.Next();
        sint32 divisor = (sint32)(random_range + 1);
        sint32 remainder;
        if (divisor == 0)
            remainder = random;
        else if ((uint32)random == 0x80000000 && divisor == -1)
            remainder = 0;
        else
            remainder = random % divisor;
        selector += (uint32)remainder;
    }
    uint32 resource_flags = r_u32(descriptor + 0x30);
    if ((resource_flags & 8) == 0)
        return G3Function80038318(object, selector, frame);
    collectibles.Scatter(object, resource_flags & 8, frame);
    return G3Function800376D8(object, frame);
}

uint32 G3Function8003742C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003742c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 result = r_u32(descriptor + 0x30) & 0x1000;
    if (result == 0)
        return result;
    uint32 flags = r_u32(object + 0x14);
    w_u32(object + 0x14, flags | 0x100000);
    G3Function8003D390(object, frame);
    flags = r_u32(object + 0x14);
    if ((flags & 0x2000) == 0)
        return 0xffffdfff;
    uint32 handle = r_u32(object + 0x44);
    w_u32(object + 0x14, flags & 0xffffdfff);
    result = G3Function8003F18C(handle);
    w_u32(object + 0x44, 0);
    return result;
}

uint32 G3Function800374A4(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800374a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 result = r_u32(object + 0x14) & 0x04000000;
    if (result == 0)
    {
        G3Function800193F8(0x40000, object, frame);
        result = r_u32(object + 0x14) | 0x04000000;
        w_u32(object + 0x14, result);
    }
    return result;
}

uint32 G3Function8003763C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003763c, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 result = r_u32(descriptor + 0x10);
    if (result == 0)
        return result;
    result = r_u16(object + 0x5e) - 1;
    w_u16(object + 0x5e, result);
    result <<= 16;
    if ((sint32)result < 0)
    {
        descriptor = r_u32(object + 0x1c);
        uint32 index = r_u16(object + 0x6e);
        uint32 table = r_u32(descriptor + 0x10);
        uint32 entry = r_u32(table + (index << 2));
        result = r_u16(entry + 2) - 1;
        w_u16(object + 0x5e, result);
    }
    return result;
}

uint32 G3Function800376A4(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800376a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function8003742C(object, frame);
    G3Function800374A4(object, frame);
    return G3Function8003763C(object, frame);
}

uint32 G3Function800376D8(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800376d8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 intro = r_u32(object + 0x20);
    if (intro != 0)
    {
        uint32 flags = level_resources.Placement(intro).flags;
        if ((flags & 4) != 0)
            SpawnCounterEffect(object, frame);
    }
    return G3Function8002A9AC(object, frame);
}

uint32 G3Function8003D270(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003d270, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 contact = r_u32(object + 0xb0);
    uint32 result = (uint32)r_s16(contact + 6);
    uint32 state = r_u32(object + 0x12c);
    if (result != 4)
        return result;
    uint32 linked = r_u32(contact + 0x14);
    result = r_u32(game + 0x50);
    if (linked != result)
        return result;
    uint32 matrix = r_u32(object + 0x30);
    if (matrix == 0)
        return result;
    MATRIX inverse;
    WriteLe16((uint8 *)&inverse + 18, 0);
    G3Function800313E0((uint8 *)&inverse, (const uint8 *)psx_addr(matrix, 32), frame);
    SetRotMatrix(&inverse);
    SetTransMatrix(&inverse);
    VECTOR transformed;
    RotTrans((SVECTOR *)psx_addr(contact + 0x18, 8), &transformed, 0);
    uint32 transformed_x = xport_gte_read_data(25);
    uint32 transformed_y = xport_gte_read_data(26);
    (void)xport_gte_read_data(27);
    (void)xport_gte_read_control(31);
    result = transformed_y;
    w_u32(state + 0x1c, (0 - result) << 6);
    result = transformed_x;
    uint32 mode = r_u32(state + 0x3c);
    w_u32(state + 0x20, result << 6);
    w_u32(state + 0x10, mode != 0 ? 0xfffff000 : 0xffffc000);
    linked = r_u32(contact + 0x14);
    w_u32(state + 0x38, linked);
    return G3Function8003C864(object, game, frame);
}

uint8 *G3Function800313E0(uint8 *output, const uint8 *matrix, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800313e0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    sint32 mode = (sint16)ReadLe16(matrix + 0x12);
    MATRIX normalized;
    const uint8 *source;
    if (mode == 1)
    {
        G3Function800314D0((uint8 *)&normalized, matrix, frame);
        source = (const uint8 *)&normalized;
    }
    else
        source = matrix;
    TransposeMatrix((MATRIX *)source, (MATRIX *)output);
    VECTOR inverse_translation;
    uint32 value = ReadLe32(matrix + 0x14);
    inverse_translation.vx = (sint32)(0u - value);
    value = ReadLe32(matrix + 0x18);
    inverse_translation.vy = (sint32)(0u - value);
    value = ReadLe32(matrix + 0x1c);
    inverse_translation.vz = (sint32)(0u - value);
    VECTOR translation;
    ApplyMatrixLV((MATRIX *)output, &inverse_translation, &translation);
    WriteLe32(output + 0x14, (uint32)translation.vx);
    WriteLe32(output + 0x18, (uint32)translation.vy);
    WriteLe32(output + 0x1c, (uint32)translation.vz);
    return output + 0x14;
}

uint32 G3Function80031474(const uint8 *matrix, uint32 column, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80031474, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    const uint8 *address = matrix + (column << 1);
    sint32 component = (sint16)ReadLe16(address);
    uint32 squared = (uint32)(component * component);
    component = (sint16)ReadLe16(address + 6);
    squared += (uint32)(component * component);
    component = (sint16)ReadLe16(address + 0xc);
    squared += (uint32)(component * component);
    uint32 root = G3SquareRoot12(squared);
    return (uint32)((sint32)root >> 6);
}







uint32 G3Function80063594(uint32 object)
{
    FUNCTION_MARKER(0x80063594, "SLUS_008.06");
    uint32 result = 0x1c003c8;
    if (object != 0)
    {
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 flags = r_u32(descriptor);
        if ((flags & 0x40000000) != 0)
            result = 0x1c003c0;
        flags = r_u32(object + 0x14);
        if ((flags & 0x20) != 0)
            result = 0xfffffff7;
        uint32 player = player_lifecycle.object_address;
        if (object != player)
            result |= 0x2820;
    }
    return result;
}

uint32 G3Function800622C0(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800622c0, "SLUS_008.06");
    uint32 result = G3Function80063594(object);
    return (result & 0xff3fff3f) | 0x2020;
}

uint32 G3Function800622EC(uint32 terrain, uint8 *start, const uint8 *end, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800622ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 flags = G3Function800622C0(object, frame);
    return G3Function8006238C(terrain, start, end, 1, object, flags, frame);
}

uint32 G3Function80062358(uint32 terrain, uint8 *start, const uint8 *end, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80062358, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    return G3Function8006238C(terrain, start, end, 1, object, 0x1c029e8, frame);
}

uint32 G3Function8006238C(uint32 world, uint8 *end, const uint8 *start, uint32 direction, uint32 object, uint32 face_mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006238c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    w_u32(frame + 0x28, 0);
    w_u32(0x1f8000a0, 0x1f8000a0);
    uint32 root = r_u32(world);
    uint32 cursor = 0x1f8000a4;
    w_u32(cursor, root);
    if (root == cursor)
        return r_u32(frame + 0x28);
    w_u32(frame + 0x2c, 0x1f800060);
    w_u32(frame + 0x30, 0x1f800074);
    do
    {
        uint32 node = r_u32(cursor);
        uint32 node_flags = r_u8(node + 0xc);
        cursor -= 4;
        if ((node_flags & 2) != 0)
        {
            uint32 index = 0;
            uint32 face = r_u32(node + 0x10);
            uint32 count = r_u8(node + 0xd);
            w_u8(node + 0xc, node_flags | 0x40);
            while (index < count)
            {
                bool first_small = false;
                {
                    uint32 face_flags = r_u16(face + 6);
                    uint32 mask = face_mask;
                    if (((uint32(1) << (face_flags & 0x1f)) & mask) != 0)
                        goto NextFace;
                    uint32 normal_index = (uint32)r_s16(face + 8);
                    uint32 normal = r_u32(frame + 0x2c);
                    uint32 normals = r_u32(world + 0x40);
                    collision_state.DecodeNormal(normal_index, normals, (uint8 *)psx_addr(normal, 6));
                    uint32 vertex_index = r_u16(face);
                    uint32 vertices = r_u32(world + 0x30);
                    uint32 vertex = vertices + (vertex_index << 3);
                    for (uint32 point = 0; point < 2; ++point)
                    {
                        const uint8 *source = point == 0 ? end : start;
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            uint32 offset = axis << 1;
                            uint32 value = ((uint32)source[offset] | ((uint32)source[offset + 1] << 8));
                            uint32 base = r_u16(vertex + offset);
                            w_u16(0x1f800040 + point * 6 + offset, value - base);
                        }
                    }
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        uint32 value = r_u16(vertex + (axis << 1));
                        w_u16(0x1f80004c + (axis << 1), value);
                    }
                    SetRotMatrix((MATRIX *)psx_addr(0x1f800040, 20));
                    normal = r_u32(frame + 0x2c);
                    xport_gte_write_data(0, r_u32(normal));
                    xport_gte_write_data(1, r_u32(normal + 4));
                    xport_gte_execute(0x486012);
                    w_u32(0x1f800068, xport_gte_read_data(25));
                    w_u32(0x1f80006c, xport_gte_read_data(26));
                    w_u32(0x1f800070, xport_gte_read_data(27));
                    uint32 current_direction = direction;
                    if (current_direction != 0)
                    {
                        sint32 first_distance = r_s32(0x1f800068);
                        if (first_distance > 0)
                        {
                            first_small = first_distance < 6;
                            goto ForwardTolerance;
                        }
                        if (r_s32(0x1f80006c) < 0)
                            goto RecheckForward;
                    }
                    else
                    {
                        if (r_s32(0x1f800068) < 0)
                            goto RecheckDirection;
                        if (r_s32(0x1f80006c) > 0)
                            goto RecheckDirection;
                    }
                    uint32 point_output = r_u32(frame + 0x30);
                    uint32 plane_constant = r_u32(0x1f800070);
                    normal = r_u32(frame + 0x2c);
                    w_u32(frame + 0x10, plane_constant);
                    if (G3Function8005F518((uint8 *)psx_addr(point_output, 6), start, end, (const uint8 *)psx_addr(normal, 8), plane_constant, frame) == 0)
                        goto RecheckDirection;
                    uint32 second_index = r_u16(face + 2);
                    uint32 third_index = r_u16(face + 4);
                    point_output = r_u32(frame + 0x30);
                    normal = r_u32(frame + 0x2c);
                    vertices = r_u32(world + 0x30);
                    w_u32(frame + 0x10, normal);
                    if (collision_state.PointInsideTriangle((const uint8 *)psx_addr(vertex, 6),(const uint8 *)psx_addr(vertices + (second_index << 3), 6),(const uint8 *)psx_addr(vertices + (third_index << 3), 6), (const uint8 *)psx_addr(point_output, 6), (const uint8 *)psx_addr(normal, 6), frame) == 0)
                        goto NextFace;
                    face_flags = r_u16(face + 6);
                    if ((face_flags & 0xe) == 6 && object != 0)
                    {
                        uint32 game = game_progress.game_root_address;
                        uint32 level = r_u32(game + 0x48);
                        uint32 materials = r_u32(level + 0xf0);
                        uint32 material = r_u32(materials + ((face_flags & 0x1e0) >> 1));
                        uint32 flags = r_u32(object + 0x10);
                        flags = (material & 0x10) != 0 ? flags | 0x40000000 : flags & 0xbfffffff;
                        w_u32(object + 0x10, flags);
                        uint32 player = player_lifecycle.object_address;
                        bool is_player = object == player;
                        bool save_contact = !is_player;
                        if (is_player)
                        {
                            uint32 x = r_u16(0x1f800074);
                            sint32 start_x = (sint16)((uint32)start[0] | ((uint32)start[0 + 1] << 8));
                            uint32 y = r_u16(0x1f800076);
                            uint32 dx = (uint32)(sint32)(sint16)x - (uint32)start_x;
                            w_u32(frame + 0x18, dx);
                            sint32 start_y = (sint16)((uint32)start[2] | ((uint32)start[2 + 1] << 8));
                            uint32 z = r_u16(0x1f800078);
                            uint32 dy = (uint32)(sint32)(sint16)y - (uint32)start_y;
                            w_u32(frame + 0x1c, dy);
                            sint32 start_z = (sint16)((uint32)start[4] | ((uint32)start[4 + 1] << 8));
                            uint32 dz = (uint32)(sint32)(sint16)z - (uint32)start_z;
                            w_u32(frame + 0x20, dz);
                            uint32 mode = r_u32(object + 0x150);
                            uint32 squared = dx * dx + dy * dy + dz * dz;
                            save_contact = mode == 2 || (sint32)squared <= 0xffff;
                        }
                        if (save_contact)
                        {
                            w_u32(object + 0xf8, face);
                            uint32 contact_words[2];
                            for (uint32 word = 0; word < 2; ++word)
                            {
                                uint32 source = 0x1f800074 + (word << 2);
                                uint32 high_address = source + 3;
                                uint32 high_lane = high_address & 3;
                                uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
                                uint32 low_lane = source & 3;
                                uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
                                contact_words[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
                            }
                            for (uint32 word = 0; word < 2; ++word)
                            {
                                uint32 destination = object + 0xfc + (word << 2);
                                uint32 high_address = destination + 3;
                                uint32 high_lane = high_address & 3;
                                w_masked_u32(high_address & 0xfffffffc, contact_words[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
                                uint32 low_lane = destination & 3;
                                w_masked_u32(destination & 0xfffffffc, contact_words[word] << (low_lane * 8), (15 << low_lane) & 15);
                            }
                        }
                        if (is_player)
                        {
                            face_flags = r_u16(face + 6);
                            if ((face_flags & 1) == 0)
                            {
                                game = game_progress.game_root_address;
                                level = r_u32(game + 0x48);
                                materials = r_u32(level + 0xf0);
                                material = r_u32(materials + ((face_flags & 0x1e0) >> 1));
                                if ((material & 1) != 0)
                                {
                                    uint32 value = r_u32(0x1f800074);
                                    for (uint32 byte = 0; byte < 4; ++byte)
                                        end[0 + byte] = (uint8)(value >> (byte * 8));
                                    value = r_u32(0x1f800078);
                                    w_u32(frame + 0x28, face);
                                    for (uint32 byte = 0; byte < 4; ++byte)
                                        end[4 + byte] = (uint8)(value >> (byte * 8));
                                }
                            }
                        }
                        goto NextFace;
                    }
                    face_flags = r_u16(face + 6);
                    if ((face_flags & 1) != 0 && (face_flags & 0xe) == 0xa && object != 0)
                    {
                        sint32 event_index = r_s16(face + 0xa);
                        if (event_index >= 0)
                        {
                            sint32 height = r_s16(object + 0x5c);
                            uint32 hit_z = r_u16(0x1f800078);
                            if (height - 8 < (sint16)hit_z)
                            {
                                uint32 sequences = r_u32(world + 0x3c);
                                uint32 sequence = r_u32(sequences + ((uint32)event_index << 2));
                                script_suspension.RunObjectScript(object, sequence + 4, frame);
                            }
                            goto NextFace;
                        }
                    }
                    {
                        uint32 value = r_u32(0x1f800074);
                        w_u32(frame + 0x28, face);
                        for (uint32 byte = 0; byte < 4; ++byte)
                            end[0 + byte] = (uint8)(value >> (byte * 8));
                        uint32 saved_face = r_u32(frame + 0x28);
                        value = r_u32(0x1f800078);
                        for (uint32 byte = 0; byte < 4; ++byte)
                            end[4 + byte] = (uint8)(value >> (byte * 8));
                        face = saved_face;
                    }
                    goto SkipGroup;
                }
RecheckDirection:
                if (direction == 0)
                    goto ReverseTolerance;
RecheckForward:
                first_small = r_s32(0x1f800068) < 6;
ForwardTolerance:
                if (!first_small)
                    goto SkipGroup;
                if (r_s32(0x1f80006c) < -5)
                    goto SkipGroup;
                if (direction != 0)
                    goto NextFace;
ReverseTolerance:
                if (r_s32(0x1f800068) < -5)
                    goto SkipGroup;
                if (r_s32(0x1f80006c) < 6)
                    goto NextFace;
SkipGroup:
                face += 0xc;
                while (index < count)
                {
                    if ((r_s16(face + 6) & 0x8000) == 0)
                        break;
                    ++index;
                    face += 0xc;
                }
                face -= 0xc;
NextFace:
                ++index;
                face += 0xc;
            }
        }
        else
        {
            uint32 children[2];
            children[0] = r_u32(node + 0x10);
            sint32 first_end_x = (sint16)((uint32)end[0] | ((uint32)end[0 + 1] << 8));
            sint32 first_high_x = r_s16(children[0] + 6);
            children[1] = r_u32(node + 0x14);
            for (uint32 child = 0; child < 2; ++child)
            {
                uint32 bounds = children[child];
                bool intersects = true;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 offset = axis << 1;
                    sint32 endpoint = child == 0 && axis == 0 ? first_end_x : (sint16)((uint32)end[offset] | ((uint32)end[offset + 1] << 8));
                    sint32 high = child == 0 && axis == 0 ? first_high_x : r_s16(bounds + 6 + offset);
                    if (high < endpoint)
                    {
                        sint32 other = (sint16)((uint32)start[offset] | ((uint32)start[offset + 1] << 8));
                        if (high < other)
                        {
                            intersects = false;
                            break;
                        }
                    }
                    sint32 low = r_s16(bounds + offset);
                    if (endpoint < low)
                    {
                        sint32 other = (sint16)((uint32)start[offset] | ((uint32)start[offset + 1] << 8));
                        if (other < low)
                        {
                            intersects = false;
                            break;
                        }
                    }
                }
                if (intersects)
                {
                    cursor += 4;
                    w_u32(cursor, bounds);
                }
            }
        }
    } while (r_u32(cursor) != cursor);
    return r_u32(frame + 0x28);
}

uint32 G3Function8005F008(const uint16 *triangle, sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8005f008, "SLUS_008.06");
    x = (sint16)x;
    y = (sint16)y;
    const uint16 *previous = triangle + 4;
    const uint16 *current = triangle;
    bool inside = false;
    bool crossing_seen = false;
    bool previous_above = (sint16)previous[1] >= y;
    for (uint32 remaining = 3; remaining != 0; --remaining)
    {
        sint32 current_y = (sint16)current[1];
        bool current_above = current_y >= y;
        if (previous_above != current_above)
        {
            sint32 previous_x = (sint16)previous[0];
            sint32 current_x = (sint16)current[0];
            bool previous_right = previous_x >= x;
            if (previous_right == (current_x >= x))
            {
                if (x == previous_x && x == current_x)
                    return 1;
                if (previous_right)
                    inside = !inside;
            }
            else
            {
                sint32 previous_y = (sint16)previous[1];
                uint32 dy = (uint32)(previous_y - current_y);
                uint32 first_product = (uint32)(current_x - x) * dy;
                uint32 second_product = (uint32)(current_y - y) * (uint32)(previous_x - current_x);
                uint32 determinant = first_product - second_product;
                if (determinant == 0)
                    return 1;
                if ((sint32)(determinant ^ dy) >= 0)
                    inside = !inside;
            }
            if (crossing_seen)
                return inside;
            crossing_seen = true;
        }
        else if (previous_above)
        {
            sint32 previous_y = (sint16)previous[1];
            if (y == previous_y)
            {
                if (y == current_y)
                {
                    sint32 previous_x = (sint16)previous[0];
                    sint32 current_x = (sint16)current[0];
                    if ((previous_x < x) != (current_x < x))
                        return 1;
                    if (x == previous_x || x == current_x)
                        return 1;
                }
                else
                {
                    sint32 previous_x = (sint16)previous[0];
                    if (x == previous_x)
                        return 1;
                }
            }
        }
        previous_above = current_above;
        previous = current;
        current += 2;
    }
    return inside;
}



uint32 G3Function8005F518(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *normal, uint32 plane, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005f518, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 offset = axis << 1;
        uint32 first = ((uint32)start[offset] | ((uint32)start[offset + 1] << 8));
        w_u16(0x1f800000 + offset, first);
        uint32 last = ((uint32)end[offset] | ((uint32)end[offset + 1] << 8));
        w_u16(0x1f800006 + offset, last - first);
    }
    SetRotMatrix((MATRIX *)psx_addr(0x1f800000, 20));
    xport_gte_write_data(0, ((uint32)normal[0] | ((uint32)normal[1] << 8) | ((uint32)normal[2] << 16) | ((uint32)normal[3] << 24)));
    xport_gte_write_data(1, ((uint32)normal[4] | ((uint32)normal[5] << 8) | ((uint32)normal[6] << 16) | ((uint32)normal[7] << 24)));
    xport_gte_execute(0x486012);
    w_u32(0x1f80000c, xport_gte_read_data(25));
    w_u32(0x1f800010, xport_gte_read_data(26));
    w_u32(0x1f800014, xport_gte_read_data(27));
    sint32 denominator = r_s32(0x1f800010);
    if (denominator == 0)
        return 0;
    uint32 first_distance = r_u32(0x1f80000c);
    uint32 numerator_word = plane - first_distance;
    sint32 numerator = (sint32)numerator_word;
    if (denominator > 0)
    {
        if (numerator < 0 || denominator < numerator)
            return 0;
    }
    else if (numerator > 0 || numerator < denominator)
        return 0;
    sint32 shifted = (sint32)(numerator_word << 16);
    sint32 quotient;
    if (shifted == (sint32)0x80000000 && denominator == -1)
        quotient = shifted;
    else
        quotient = shifted / denominator;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 offset = axis << 1;
        uint32 delta_word = r_u16(0x1f800006 + offset);
        sint32 delta = (sint16)delta_word;
        uint32 product = (uint32)delta * (uint32)quotient;
        uint32 first = ((uint32)start[offset] | ((uint32)start[offset + 1] << 8));
        sint32 displacement = (sint32)product >> 16;
        uint32 result = first + (uint32)displacement;
        output[offset] = (uint8)result;
        output[offset + 1] = (uint8)(result >> 8);
    }
    return 1;
}
