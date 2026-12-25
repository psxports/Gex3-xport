#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 InsertListNodeAfter(uint32 anchor, uint32 node)
{
    FUNCTION_MARKER(0x80045b74, "SLUS_008.06");
    G3ObjectLinks *links = object_pool.Links(node);
    if (links != 0)
        links->category_bound = true;
    G3CategoryLinks *inserted = object_pool.CategoryLinks(node);
    G3CategoryLinks *before = object_pool.CategoryLinks(anchor);
    if (inserted != 0)
        inserted->previous = anchor;
    else
        w_u32(node, anchor);
    uint32 next = before != 0 ? before->next : r_u32(anchor + 4);
    if (inserted != 0)
        inserted->next = next;
    else
        w_u32(node + 4, next);
    next = before != 0 ? before->next : r_u32(anchor + 4);
    if (next != 0)
    {
        G3CategoryLinks *after = object_pool.CategoryLinks(next);
        if (after != 0)
            after->previous = node;
        else
            w_u32(next, node);
    }
    if (before != 0)
        before->next = node;
    else
        w_u32(anchor + 4, node);
    return next;
}

uint32 UnlinkListNode(uint32 node)
{
    FUNCTION_MARKER(0x80045ba0, "SLUS_008.06");
    G3CategoryLinks *removed = object_pool.CategoryLinks(node);
    uint32 previous = removed != 0 ? removed->previous : r_u32(node);
    uint32 result;
    bool linked = false;
    if (previous != 0)
    {
        result = removed != 0 ? removed->next : r_u32(node + 4);
        if (result != 0)
        {
            G3CategoryLinks *before = object_pool.CategoryLinks(previous);
            if (before != 0)
                before->next = result;
            else
                w_u32(previous + 4, result);
            uint32 next = removed != 0 ? removed->next : r_u32(node + 4);
            result = removed != 0 ? removed->previous : r_u32(node);
            G3CategoryLinks *after = object_pool.CategoryLinks(next);
            if (after != 0)
                after->previous = result;
            else
                w_u32(next, result);
            linked = true;
        }
    }
    else
    {
        result = removed != 0 ? removed->next : r_u32(node + 4);
        if (result != 0)
        {
            G3CategoryLinks *after = object_pool.CategoryLinks(result);
            if (after != 0)
                after->previous = 0;
            else
                w_u32(result, 0);
            linked = true;
        }
    }
    if (!linked)
    {
        result = removed != 0 ? removed->previous : r_u32(node);
        if (result != 0)
        {
            G3CategoryLinks *before = object_pool.CategoryLinks(result);
            if (before != 0)
                before->next = 0;
            else
                w_u32(result + 4, 0);
        }
    }
    if (removed != 0)
    {
        removed->next = 0;
        removed->previous = 0;
    }
    else
    {
        w_u32(node + 4, 0);
        w_u32(node, 0);
    }
    return result;
}

static uint32 PopEffectListHead(uint32 anchor)
{
    FUNCTION_MARKER(0x80045c0c, "SLUS_008.06");
    uint32 node = r_u32(anchor + 4);
    if (node != 0)
        UnlinkListNode(node);
    return node;
}

uint32 ResetEffectPool(uint32 storage)
{
    FUNCTION_MARKER(0x800414b0, "SLUS_008.06");
    w_u32(storage + 0x2c04, 0);
    w_u32(storage + 0x2c00, 0);
    w_u32(storage + 0x2c0c, 0);
    w_u32(storage + 0x2c08, 0);
    w_u32(storage + 0x11c14, 0);
    w_u32(storage + 0x11c10, 0);
    w_u32(storage + 0x11c1c, 0);
    w_u32(storage + 0x11c18, 0);
    uint32 end = storage + 0x2c00;
    uint32 cursor = storage;
    if (cursor < end)
    {
        do
        {
            InsertListNodeAfter(storage + 0x2c08, cursor);
            cursor += 0x2c;
        } while (cursor < end);
    }
    cursor = storage + 0x2c10;
    end = storage + 0x11c10;
    if (cursor < end)
    {
        do
        {
            InsertListNodeAfter(storage + 0x11c18, cursor);
            cursor += 0x78;
        } while (cursor < end);
    }
    return 0;
}

uint32 AllocateEffectTransform(uint32 pool)
{
    FUNCTION_MARKER(0x800415cc, "SLUS_008.06");
    uint32 node = PopEffectListHead(pool + 0x2c08);
    if (node != 0)
    {
        w_u32(node + 8, 1);
        InsertListNodeAfter(pool + 0x2c00, node);
    }
    return node;
}

uint32 AllocateEffect(uint32 pool)
{
    FUNCTION_MARKER(0x8004161c, "SLUS_008.06");
    uint32 node = PopEffectListHead(pool + 0x11c18);
    if (node != 0)
        G3FillMemory80086094(node, 0, 0x78);
    return node;
}

uint32 ReleaseEffect(uint32 node, uint32 pool)
{
    FUNCTION_MARKER(0x80041578, "SLUS_008.06");
    uint32 flags = r_u32(node + 0xc);
    w_u32(node + 0xc, flags | 0x10);
    UnlinkListNode(node);
    return InsertListNodeAfter(pool + 0x11c18, node);
}

void UpdateEffectPool(uint32 owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800429b4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 node = r_u32(owner + 0x2c04);
    while (node != 0)
    {
        uint32 flags = r_u32(node + 8);
        w_u32(node + 8, (flags & 4) != 0 ? flags | 1 : flags & 0xfffffffe);
        flags = r_u32(node + 8);
        w_u32(node + 8, flags & 0xfffffffd);
        node = r_u32(node + 4);
    }
    uint32 effect = r_u32(owner + 0x11c14);
    while (effect != 0)
    {
        uint32 associated = r_u32(effect + 0x14);
        uint32 flags = r_u32(associated + 8);
        uint32 next = r_u32(effect + 4);
        w_u32(associated + 8, flags | 1);
        uint32 target = r_u32(effect + 0x10);
        if (target != 0)
            G3DispatchPoolCallback(target, effect, owner, frame);
        effect = next;
    }
    node = r_u32(owner + 0x2c04);
    while (node != 0)
    {
        uint32 flags = r_u32(node + 8);
        uint32 next = r_u32(node + 4);
        if ((flags & 1) == 0)
        {
            UnlinkListNode(node);
            InsertListNodeAfter(owner + 0x2c08, node);
        }
        node = next;
    }
}

uint32 AdvanceEffectTexture(uint32 effect, uint32 pool)
{
    FUNCTION_MARKER(0x80041880, "SLUS_008.06");
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode == 6)
        return 6;
    uint32 animation = r_u32(effect + 0x70);
    if (animation == 0)
        return 6;
    uint32 tick = (uint32)r_s16(effect + 0x74);
    uint32 duration = r_u32(animation + 8);
    uint32 quotient = duration == 0 ? uint32(0xffffffff) : tick / duration;
    uint32 count = r_u32(animation + 4);
    uint32 index = count == 0 ? quotient : quotient % count;
    uint32 texture = r_u32(effect + 8);
    uint32 total = duration * count;
    if (index == 0 && tick >= total && r_s16(effect + 0x22) == -1)
        return ReleaseEffect(effect, pool);
    uint32 source = texture + 0x10 + (index << 4);
    for (uint32 i = 0; i < 4; ++i)
    {
        w_u32(effect + 0x60 + i * 4, r_u32(source + i * 4));
    }
    uint32 result = r_u16(effect + 0x74) + 1;
    w_u16(effect + 0x74, result);
    return result;
}

uint32 UpdateParticleLifetime(uint32 effect, uint32 pool)
{
    FUNCTION_MARKER(0x8004197c, "SLUS_008.06");
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 unsigned_lifetime = r_u16(effect + 0x22);
    if (lifetime > 0)
    {
        w_u16(effect + 0x22, unsigned_lifetime - 1);
        lifetime = r_s16(effect + 0x22);
    }
    if (lifetime == 0)
        return ReleaseEffect(effect, pool);
    if ((r_u32(effect + 0x0c) & 2) == 0)
        AdvanceEffectMotion(effect);
    uint32 result = r_u32(effect + 0x0c) & 4;
    if (result != 0)
        result = AdvanceEffectTexture(effect, pool);
    return result;
}

uint32 UpdateTransformedEffect(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80041de0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 unsigned_lifetime = r_u16(effect + 0x22);
    if (lifetime > 0)
    {
        w_u16(effect + 0x22, unsigned_lifetime - 1);
        lifetime = r_s16(effect + 0x22);
    }
    if (lifetime == 0)
        return ReleaseEffect(effect, pool);
    uint32 flags = r_u32(effect + 0x0c);
    if ((flags & 0x20) != 0)
    {
        uint32 object = r_u32(effect + 0x4c);
        uint32 index = r_u32(effect + 0x50);
        uint32 matrices = r_u32(object + 0x30);
        uint32 matrix = matrices + (index << 5);
        w_u16(effect + 0x1c, r_u16(matrix + 0x14));
        w_u16(effect + 0x1e, r_u16(matrix + 0x18));
        w_u16(effect + 0x20, r_u16(matrix + 0x1c));
    }
    else if ((flags & 0x200) != 0)
    {
        bool exhausted = true;
        uint32 links = r_u32(effect + 0x4c);
        uint32 path = r_u32(links);
        if (path != 0)
        {
            uint8 sample[8];
            const uint8 *point = SamplePathForward(path, (path != 0 && effect + 0x50 != 0) ? (uint8 *)psx_addr(effect + 0x50, 4) : 0, sample, frame);
            if (point != 0)
            {
                if ((r_u32(effect + 0x0c) & 0x400) != 0)
                {
                    links = r_u32(effect + 0x4c);
                    path = r_u32(links);
                    uint32 x = ReadLe16(point);
                    uint32 base = r_u32(path);
                    uint32 origin = r_u16(effect + 0x44);
                    uint32 reference = r_u16(base + 2);
                    w_u16(effect + 0x1c, origin + x - reference);
                    uint32 y = ReadLe16(point + 2);
                    reference = r_u16(base + 4);
                    origin = r_u16(effect + 0x46);
                    w_u16(effect + 0x1e, origin + y - reference);
                    uint32 z = ReadLe16(point + 4);
                    reference = r_u16(base + 6);
                    origin = r_u16(effect + 0x48);
                    w_u16(effect + 0x20, origin + z - reference);
                }
                else
                {
                    uint32 packed = ReadLe32(point);
                    uint32 z = ReadLe16(point + 4);
                    w_u32(effect + 0x1c, packed);
                    w_u16(effect + 0x20, z);
                }
                exhausted = false;
            }
        }
        links = r_u32(effect + 0x4c);
        path = r_u32(links + 8);
        if (path != 0)
        {
            uint8 sample[8];
            const uint8 *point = SamplePathForward(path, (path != 0 && effect + 0x54 != 0) ? (uint8 *)psx_addr(effect + 0x54, 4) : 0, sample, frame);
            if (point != 0)
            {
                w_u32(effect + 0x0c, r_u32(effect + 0x0c) | 0x2000);
                w_u16(effect + 0x26, ReadLe16(point));
                w_u16(effect + 0x36, ReadLe16(point + 2));
                exhausted = false;
            }
        }
        if (exhausted)
            return ReleaseEffect(effect, pool);
    }
    else if ((flags & 2) == 0)
    {
        AdvanceEffectMotion(effect);
        if ((r_u32(effect + 0x0c) & 0x100) != 0)
        {
            sint32 z = r_s16(effect + 0x20);
            sint32 floor = r_s16(effect + 0x44);
            uint32 floor_value = r_u16(effect + 0x44);
            if (floor >= z)
            {
                uint32 current_flags = r_u32(effect + 0x0c);
                w_u16(effect + 0x20, floor_value);
                w_u32(effect + 0x0c, current_flags | 2);
            }
        }
    }
    if ((r_u32(effect + 0x0c) & 4) != 0)
        AdvanceEffectTexture(effect, pool);
    uint32 owner = r_u32(effect + 0x14);
    uint32 owner_flags = r_u32(owner + 8);
    uint32 result = owner_flags | 2;
    if ((owner_flags & 2) != 0)
        return result;
    w_u32(owner + 8, result);
    flags = r_u32(effect + 0x0c);
    if ((flags & 0x60) == 0x60)
    {
        uint32 object = r_u32(effect + 0x4c);
        uint32 previous_x = r_u16(object + 0x70);
        uint32 current_x = r_u16(object + 0x58);
        if (((previous_x - current_x) << 16) != 0)
        {
            uint32 game = game_progress.game_root_address;
            uint32 camera = r_u32(game + 0x4c);
            uint32 camera_x = r_u16(camera);
            uint32 x = current_x - camera_x;
            camera = r_u32(game + 0x4c);
            uint32 current_y = r_u16(object + 0x5a);
            uint32 camera_y = r_u16(camera + 2);
            uint32 y = current_y - camera_y;
            camera = r_u32(game + 0x4c);
            previous_x = r_u16(object + 0x70);
            camera_x = r_u16(camera);
            sint32 old_x = (sint16)(previous_x - camera_x);
            camera = r_u32(game + 0x4c);
            uint32 previous_y = r_u16(object + 0x72);
            camera_y = r_u16(camera + 2);
            sint32 old_y = (sint16)(previous_y - camera_y);
            uint32 first_angle = G3Atan2((uint32)((sint32)(y << 16) >> 16), (uint32)((sint32)(x << 16) >> 16));
            uint32 second_angle = G3Atan2((uint32)old_y, (uint32)old_x);
            current_x = r_u16(object + 0x58);
            previous_x = r_u16(object + 0x70);
            x = current_x - previous_x;
            sint32 signed_x = (sint32)(x << 16) >> 16;
            uint32 square_x = (uint32)signed_x * (uint32)signed_x;
            current_y = r_u16(object + 0x5a);
            previous_y = r_u16(object + 0x72);
            y = current_y - previous_y;
            sint32 signed_y = (sint32)(y << 16) >> 16;
            uint32 square_y = (uint32)signed_y * (uint32)signed_y;
            uint32 difference = (uint32)((sint32)(second_angle << 16) >> 16) - (uint32)((sint32)(first_angle << 16) >> 16);
            uint32 length = G3SquareRoot12((square_x + square_y) << 12);
            uint32 product = length * difference;
            owner = r_u32(effect + 0x14);
            game = game_progress.game_root_address;
            camera = r_u32(game + 0x4c);
            uint32 rotation = (uint32)((sint32)product >> 12);
            rotation = 0 - rotation;
            rotation = (uint32)((sint32)(rotation << 15) >> 16);
            return BuildBillboardMatrix((uint8 *)psx_addr(owner + 0x0c, 32), (const uint8 *)psx_addr(camera, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), rotation);
        }
    }
    else if ((flags & 0x80) != 0)
    {
        uint32 x = (uint32)r_s8(effect + 0x49) << 2;
        uint32 y = (uint32)r_s8(effect + 0x4a) << 2;
        uint32 z = (uint32)r_s8(effect + 0x4b) << 2;
        owner = r_u32(effect + 0x14);
        RotateMatrixRowsX(x, (uint8 *)psx_addr(owner + 0x0c, 18));
        owner = r_u32(effect + 0x14);
        RotateMatrixRowsY(y, (uint8 *)psx_addr(owner + 0x0c, 18));
        owner = r_u32(effect + 0x14);
        return RotateMatrixRowsZ(z, (uint8 *)psx_addr(owner + 0x0c, 12));
    }
    uint32 game = game_progress.game_root_address;
    owner = r_u32(effect + 0x14);
    uint32 camera = r_u32(game + 0x4c);
    return BuildBillboardMatrix((uint8 *)psx_addr(owner + 0x0c, 32), (const uint8 *)psx_addr(camera, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
}

uint32 UpdateLineLifetime(uint32 effect, uint32 pool)
{
    FUNCTION_MARKER(0x800459d8, "SLUS_008.06");
    static const uint32 paused = 0;
    if (paused != 0)
        return paused;
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 current = r_u16(effect + 0x22);
    if (lifetime > 0)
        w_u16(effect + 0x22, current - 1);
    sint32 result = r_s16(effect + 0x22);
    if (result == 0)
        return ReleaseEffect(effect, pool);
    return (uint32)result;
}

uint32 SpawnLineEffect(uint32 position, uint32 velocity, uint32 lifetime, uint32 red, uint32 creation_gate, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80045a28, "SLUS_008.06");
    if (creation_gate != 0)
        return creation_gate;
    uint32 pool = game_progress.effect_pool_address;
    uint32 storage = AllocateEffectTransform(pool);
    if (storage == 0)
        return 0x1000;
    w_u32(storage + 0x0c, 0x1000);
    pool = game_progress.effect_pool_address;
    w_u32(storage + 0x1c, 0x1000);
    w_u32(storage + 0x14, 0x1000);
    w_u32(storage + 0x18, 0);
    w_u32(storage + 0x10, 0);
    uint32 effect = AllocateEffect(pool);
    if (effect == 0)
        return 0x10000;
    uint32 anchor = game_progress.effect_pool_address + 0x11c10;
    uint32 flags = r_u32(effect + 0x0c);
    w_u32(effect + 0x0c, flags | 0x20000);
    for (uint32 group = 0; group < 3; ++group)
    {
        uint32 input = group == 0 ? velocity : position;
        uint32 output = effect + 0x24 + (group << 3);
        uint32 words[2];
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 source = input + (word << 2);
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
            uint32 upper = high << ((3 - high_lane) * 8);
            uint32 preserve = low_lane == 0 ? 0 : uint32(0xffffffff) << ((4 - low_lane) * 8);
            words[word] = (upper & preserve) | (low >> (low_lane * 8));
        }
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 destination = output + (word << 2);
            uint32 high_address = destination + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15 << low_lane) & 15);
        }
    }
    w_u32(effect + 0x14, storage);
    w_u16(effect + 0x22, lifetime);
    uint32 color = (blue << 16) + (green << 8) + red;
    w_u32(effect + 0x18, color);
    w_u32(effect + 0x10, 0x800459d8);
    return InsertListNodeAfter(anchor, effect);
}

void SpawnRadialEffects(uint32 object, uint32 resource, uint32 center_resource, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044360, "SLUS_008.06");
    if (resource == 0 || center_resource == 0)
        return;
    SpawnEffectPair((const uint8 *)psx_addr(object + 0x58, 6), center_resource, pool, 3);
    const uint32 radius = 48;
    const uint32 height = 32;
    const uint32 speed = 16;
    const uint16 vertical_speed = 1;
    const uint16 vertical_acceleration = 0;
    uint32 angle = 0;
    for (uint32 index = 0; index < 6; ++index)
    {
        uint32 cosine = G3Function8005B590(angle);
        uint32 sine = G3Function8005B470(angle);
        uint32 x_product = radius * sine;
        uint32 y_product = radius * cosine;
        uint32 velocity_x_product = speed * sine;
        uint32 coordinate = r_u16(object + 0x58);
        SVECTOR position;
        position.vx = (sint16)(coordinate + (uint32)((sint32)x_product >> 12));
        uint32 velocity_y_product = speed * cosine;
        coordinate = r_u16(object + 0x5a);
        position.vy = (sint16)(coordinate + (uint32)((sint32)y_product >> 12));
        coordinate = r_u16(object + 0x5c);
        position.vz = (sint16)(coordinate + height);
        uint32 velocity_x = (uint32)((sint32)velocity_x_product >> 12);
        uint32 velocity_y = (uint32)((sint32)velocity_y_product >> 12);
        uint32 effect = SpawnEffectPair((const uint8 *)&position, resource, pool, 0xffffffff);
        if (effect != 0)
        {
            uint32 flags = r_u32(effect + 0xc);
            uint32 child = r_u32(effect + 4);
            w_u16(effect + 0x4c, velocity_x);
            w_u16(effect + 0x4e, velocity_y);
            w_u32(effect + 0xc, flags & 0xfffffffd);
            w_u16(effect + 0x50, vertical_speed);
            w_u16(effect + 0x56, vertical_acceleration);
            if (child != 0)
            {
                flags = r_u32(child + 0xc);
                w_u16(child + 0x4c, velocity_x);
                w_u16(child + 0x4e, velocity_y);
                w_u16(child + 0x50, vertical_speed);
                w_u16(child + 0x56, vertical_acceleration);
                w_u32(child + 0xc, flags & 0xfffffffd);
            }
        }
        angle += 0x2aa;
    }
}
