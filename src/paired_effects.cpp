#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 InitializeEffectMaterial(uint32 effect, uint32 face, uint32 resource)
{
    FUNCTION_MARKER(0x80041664, "SLUS_008.06");
    uint32 result;
    if ((r_u8(face + 7) & 2) != 0)
    {
        w_u32(effect + 0x0c, r_u32(effect + 0x0c) | 1);
        uint32 texture = r_u32(face + 8);
        w_u32(effect + 8, texture);
        uint32 table = r_u32(resource + 0x1c);
        if (table != 0)
        {
            sint32 count = r_s32(table);
            uint32 record = table + 4;
            for (sint32 i = 0; i < count; ++i)
            {
                if (r_u32(record) == texture)
                {
                    uint32 flags = r_u32(effect + 0x0c);
                    uint32 source = r_u32(effect + 8);
                    w_u32(effect + 0x0c, flags | 4);
                    uint32 words[4];
                    for (uint32 j = 0; j < 4; ++j)
                    {
                        words[j] = r_u32(source + j * 4);
                    }
                    for (uint32 j = 0; j < 4; ++j)
                    {
                        w_u32(effect + 0x60 + j * 4, words[j]);
                    }
                    w_u32(effect + 0x70, record);
                    w_u16(effect + 0x74, 0);
                    break;
                }
                record += 0x0c;
            }
        }
        uint32 source = r_u32(effect + 8);
        result = (r_u32(source + 0x0c) & 0x03ffffff) | 0x24000000;
    }
    else
    {
        w_u32(effect + 0x0c, r_u32(effect + 0x0c) & 0xfffffffa);
        result = (r_u32(face + 8) & 0x03ffffff) | 0x20000000;
    }
    w_u32(effect + 0x18, result);
    return result;
}

uint32 SpawnEffectPairWithTransform(const uint8 *position, uint32 resource, uint32 pool, uint32 lifetime_bits, uint32 transform_storage)
{
    FUNCTION_MARKER(0x80044688, "SLUS_008.06");
    if (resource == 0)
        return 0;
    uint32 face = r_u32(resource + 0x14);
    sint32 lifetime = (sint32)(lifetime_bits << 16) >> 16;
    uint32 effect = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        effect = AllocateEffect(pool);
        if (effect == 0)
            break;
        uint32 first_index = r_u16(face);
        uint32 vertices = r_u32(resource + 8);
        uint32 second_index = r_u16(face + 2);
        uint32 third_index = r_u16(face + 4);
        uint32 high_address;
        uint32 high_lane;
        uint32 low_lane;
        uint32 packed = ReadLe32(position);
        uint32 z = (uint32)(sint32)(sint16)ReadLe16(position + 4);
        uint32 destination = effect + 0x1c;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15 << low_lane) & 15);
        w_u16(effect + 0x20, z);
        uint32 vertex = vertices + (first_index << 3);
        w_u16(effect + 0x24, r_u16(vertex));
        w_u16(effect + 0x26, r_u16(vertex + 2));
        w_u16(effect + 0x28, r_u16(vertex + 4));
        vertex = vertices + (second_index << 3);
        w_u16(effect + 0x2c, r_u16(vertex));
        w_u16(effect + 0x2e, r_u16(vertex + 2));
        w_u16(effect + 0x30, r_u16(vertex + 4));
        vertex = vertices + (third_index << 3);
        w_u16(effect + 0x34, r_u16(vertex));
        w_u16(effect + 0x36, r_u16(vertex + 2));
        uint32 last = r_u16(vertex + 4);
        uint32 current_lifetime = (uint16)lifetime_bits;
        w_u16(effect + 0x22, current_lifetime);
        w_u16(effect + 0x38, last);
        InitializeEffectMaterial(effect, face, resource);
        uint32 flags = r_u32(effect + 0x0c);
        if ((flags & 4) != 0)
        {
            if (lifetime == 0)
                w_u16(effect + 0x22, 0xffff);
        }
        else if (r_s16(effect + 0x22) == -1)
            w_u16(effect + 0x22, 0x1e);
        face += 0x0c;
        flags = r_u32(effect + 0x0c);
        w_u32(effect + 0x10, 0x80041de0);
        w_u32(effect + 0x14, transform_storage);
        w_u32(effect + 0x0c, flags | 2);
        InsertListNodeAfter(pool + 0x11c10, effect);
    }
    uint32 game = game_progress.game_root_address;
    uint32 transform = r_u32(game + 0x4c);
    BuildBillboardMatrix((uint8 *)psx_addr(transform_storage + 0x0c, 32), (const uint8 *)psx_addr(transform, 6), position, 0);
    return effect;
}

uint32 SpawnEffectPair(const uint8 *position, uint32 resource, uint32 pool, uint32 lifetime_bits)
{
    FUNCTION_MARKER(0x800444e4, "SLUS_008.06");
    uint32 transform_storage = AllocateEffectTransform(pool);
    if (transform_storage == 0)
        return 0;
    return SpawnEffectPairWithTransform(position, resource, pool, (uint32)((sint32)(lifetime_bits << 16) >> 16), transform_storage);
}

uint32 SetEffectPairVelocity(uint32 effect, uint32 x, uint32 y, uint32 z, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800449f0, "SLUS_008.06");
    if (effect == 0)
        return incoming_v0;
    uint32 flags = r_u32(effect + 0x0c);
    w_u16(effect + 0x4c, x);
    w_u16(effect + 0x4e, y);
    w_u16(effect + 0x50, z);
    uint32 result = flags & 0xfffffffd;
    w_u32(effect + 0x0c, result);
    uint32 linked = r_u32(effect + 4);
    if (linked != 0)
    {
        flags = r_u32(linked + 0x0c);
        w_u16(linked + 0x4c, x);
        w_u16(linked + 0x4e, y);
        w_u16(linked + 0x50, z);
        result = flags & 0xfffffffd;
        w_u32(linked + 0x0c, result);
    }
    return result;
}

uint32 SetEffectPairAcceleration(uint32 effect, uint32 x, uint32 y, uint32 z, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80044a40, "SLUS_008.06");
    if (effect == 0)
        return incoming_v0;
    uint32 flags = r_u32(effect + 0x0c);
    w_u16(effect + 0x52, x);
    w_u16(effect + 0x54, y);
    w_u16(effect + 0x56, z);
    uint32 result = flags & 0xfffffffd;
    w_u32(effect + 0x0c, result);
    uint32 linked = r_u32(effect + 4);
    if (linked != 0)
    {
        flags = r_u32(linked + 0x0c);
        w_u16(linked + 0x52, x);
        w_u16(linked + 0x54, y);
        w_u16(linked + 0x56, z);
        result = flags & 0xfffffffd;
        w_u32(linked + 0x0c, result);
    }
    return result;
}

void SetEffectPairMotion(uint32 effect, const uint16 velocity[3], const uint16 acceleration[3])
{
    FUNCTION_MARKER(0x80044a90, "SLUS_008.06");
    if (effect == 0)
        return;
    for (uint32 node = 0; node < 2; ++node)
    {
        uint32 flags = r_u32(effect + 0xc);
        w_u32(effect + 0xc, flags & 0xfffffffd);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            w_u16(effect + 0x4c + axis * 2, velocity[axis]);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            w_u16(effect + 0x52 + axis * 2, acceleration[axis]);
        }
        if (node == 0)
        {
            effect = r_u32(effect + 4);
            if (effect == 0)
                return;
        }
    }
}

void ScaleEffectPair(uint32 effect, sint16 scale_x, sint16 scale_z, uint32 *return_value)
{
    FUNCTION_MARKER(0x80044878, "SLUS_008.06");
    if (effect == 0)
        return;
    for (uint32 node = 0; node < 2; ++node)
    {
        sint32 coordinate = r_s16(effect + 0x24);
        for (uint32 axis = 0; axis < 6; ++axis)
        {
            sint32 scale = (axis & 1) != 0 ? scale_z : scale_x;
            sint32 product = coordinate * scale;
            sint32 next = axis + 1 < 6 ? r_s16(effect + 0x28 + axis * 4) : 0;
            uint32 result = (uint32)(product >> 12);
            w_u16(effect + 0x24 + axis * 4, result);
            if (axis == 5 && return_value != 0)
                *return_value = result;
            coordinate = next;
        }
        if (node == 0)
        {
            effect = r_u32(effect + 4);
            if (effect == 0)
                return;
        }
    }
}

uint32 SpawnPathEffectPair(uint32 binding, uint32 resource, uint32 storage, uint32 pool)
{
    FUNCTION_MARKER(0x80044564, "SLUS_008.06");
    if (storage == 0)
    {
        storage = AllocateEffectTransform(pool);
        if (storage == 0)
            return 0;
    }
    uint32 channel = r_u32(binding);
    uint32 position = r_u32(channel);
    uint32 effect = SpawnEffectPairWithTransform((const uint8 *)psx_addr(position + 2, 6), resource, pool, 0xfffffffe, storage);
    if (effect == 0)
        return 0;
    uint32 flags = r_u32(effect + 0xc);
    uint32 child = r_u32(effect + 4);
    w_u32(effect + 0x4c, binding);
    w_u16(effect + 0x22, 0xfffe);
    w_u32(effect + 0xc, flags | 0x200);
    if (child != 0)
    {
        flags = r_u32(child + 0xc);
        w_u32(child + 0x4c, binding);
        w_u16(child + 0x22, 0xfffe);
        w_u32(child + 0xc, flags | 0x200);
    }
    for (uint32 state = 0; state < 2; ++state)
    {
        channel = r_u32(binding + state * 8);
        if (channel != 0)
        {
            uint32 offset = 0x50 + state * 4;
            PathCursor cursor;
            cursor.Clear();
            ResetVectorCursor(channel, cursor.bytes);
            uint32 initial_state = ReadLe32(cursor.bytes);
            w_u32(effect + offset, initial_state);
            if (child != 0)
                w_u32(child + offset, initial_state);
        }
    }
    return effect;
}

uint32 UpdateShrinkingEffect(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80043f7c, "SLUS_008.06");
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 current = r_u16(effect + 0x22);
    if (lifetime > 0)
    {
        w_u16(effect + 0x22, current - 1);
        lifetime = r_s16(effect + 0x22);
    }
    if (lifetime == 0)
        return ReleaseEffect(effect, pool);
    uint32 flags = r_u32(effect + 0xc);
    uint32 first_step = r_u16(effect + 0x44);
    uint32 second_size = r_u16(effect + 0x36);
    uint32 second_step = r_u16(effect + 0x48);
    w_u32(effect + 0xc, flags | 0x2000);
    uint32 first_size = r_u16(effect + 0x26);
    w_u16(effect + 0x36, second_size - second_step);
    w_u16(effect + 0x26, first_size - first_step);
    AdvanceEffectMotion(effect);
    if ((r_u32(effect + 0xc) & 4) != 0)
        AdvanceEffectTexture(effect, pool);
    uint32 storage = r_u32(effect + 0x14);
    uint32 storage_flags = r_u32(storage + 8);
    uint32 result = storage_flags | 2;
    if ((storage_flags & 2) != 0)
        return result;
    w_u32(storage + 8, result);
    uint32 game = game_progress.game_root_address;
    storage = r_u32(effect + 0x14);
    uint32 transform = r_u32(game + 0x4c);
    return BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
}

static uint32 StartEffectShrink(uint32 effect, sint16 width, sint16 height, uint32 divisor, uint32 lifetime)
{
    FUNCTION_MARKER(0x80044068, "SLUS_008.06");
    uint32 flags = r_u32(effect + 0xc);
    w_u32(effect + 0xc, flags | 0x2000);
    w_u16(effect + 0x26, (uint16)width);
    uint32 second = (uint16)height;
    sint32 denominator = (sint16)divisor;
    w_u16(effect + 0x36, second);
    sint32 first = width;
    uint32 first_step = denominator == 0 ? (first < 0 ? 1 : uint32(0xffffffff)) : (uint32)(first / denominator);
    w_u16(effect + 0x44, first_step);
    sint32 second_value = height;
    uint32 second_step = denominator == 0 ? (second_value < 0 ? 1 : uint32(0xffffffff)) : (uint32)(second_value / denominator);
    w_u16(effect + 0x22, lifetime);
    w_u32(effect + 0x10, 0x80043f7c);
    w_u16(effect + 0x48, second_step);
    return 0x80043f7c;
}

static uint32 WhackEffectModel()
{
    FUNCTION_MARKER(0x80073604, "SLUS_008.06");
    uint32 parameters = named_resources.Get(G3ResourceWhack);
    if (parameters == 0)
        return 0;
    uint32 descriptors = r_u32(parameters + 0xc);
    return r_u32(descriptors);
}

uint32 SpawnWhackBurst(uint32 pool, uint32 x, uint32 y, uint32 z, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800440d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 resource = WhackEffectModel();
    uint32 storage = AllocateEffectTransform(pool);
    if (resource == 0 || storage == 0)
        return storage;
    const SVECTOR position = {(sint16)x, (sint16)y, (sint16)z, 0};
    const uint16 acceleration[3] = {0, 0, 0};
    uint32 angle = (uint8)game_progress.render_frames << 4;
    for (uint32 index = 0; index < 8; ++index)
    {
        uint32 sine = G3Function8005B470(angle);
        uint32 cosine = G3Function8005B590(angle);
        uint16 horizontal = (uint16)((sint32)(12 * sine) >> 12);
        uint16 vertical = (uint16)((sint32)(12 * cosine) >> 12);
        for (uint32 plane = 0; plane < 2; ++plane)
        {
            uint16 velocity[3] = {0, 0, vertical};
            velocity[plane] = horizontal;
            uint32 effect = SpawnEffectPairWithTransform((const uint8 *)&position, resource, pool, 0xffffffff, storage);
            if (effect == 0)
                return 0;
            SetEffectPairMotion(effect, velocity, acceleration);
            StartEffectShrink(effect, 0x1000, 0x1000, 15, 10);
            effect = r_u32(effect + 4);
            if (effect != 0)
                StartEffectShrink(effect, 0x1000, 0x1000, 15, 10);
        }
        angle += 0x200;
    }
    return 0;
}

uint32 SpawnJointWhackBurst(uint32 object, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044320, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 matrix = r_u32(object + 0x30) + 0x4c0;
    uint32 z = r_u32(matrix + 0x1c);
    uint32 x = r_u32(matrix + 0x14);
    uint32 y = r_u32(matrix + 0x18);
    return SpawnWhackBurst(pool, x, y, z, frame);
}

static uint32 SpawnBallisticEffect(uint32 object, uint32 resource, uint32 count, uint32 x, uint32 y, uint32 z, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800378d0, "SLUS_008.06");
    if (resource == 0)
        return incoming_v0;
    uint32 pool = game_progress.effect_pool_address;
    SVECTOR position;
    position.vx = r_s16(object + 0x58);
    position.vy = r_s16(object + 0x5a);
    position.vz = r_s16(object + 0x5c);
    position.pad = 0;
    uint32 effect = SpawnEffectPair((const uint8 *)&position, resource, pool, (uint32)((sint32)(count << 16) >> 16));
    if (effect == 0)
        return effect;
    uint32 result = SetEffectPairVelocity(effect, x, y, z, effect);
    return SetEffectPairAcceleration(effect, 0, 0, 0xfffffffe, result);
}

uint32 SpawnRandomBallisticEffect(uint32 object, uint32 resource, uint32 count, uint32 radius, uint32 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037964, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 random = game_random.Next();
    uint32 divisor = radius << 1;
    uint32 remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)divisor);
    uint32 x = radius - remainder;
    random = game_random.Next();
    remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)divisor);
    uint32 y = radius - remainder;
    random = game_random.Next();
    remainder = height == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)height);
    uint32 sum = height + remainder;
    uint32 incoming_v0 = sum >> 31;
    uint32 z = (uint32)((sint32)(sum + incoming_v0) >> 1);
    return SpawnBallisticEffect(object, resource, count, x, y, z, incoming_v0, frame);
}

uint32 SpawnBallisticRing(uint32 object, uint32 resource, uint32 count, uint32 radius, uint32 height, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037a20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 half = (uint32)((sint32)(radius + (radius >> 31)) >> 1);
    uint32 diagonal = (uint32)((sint32)(radius * 3547) >> 12);
    uint32 offsets[12][2] = {
        {0, radius}, {0, 0 - radius}, {radius, 0}, {0 - radius, 0},
        {half, diagonal}, {half, 0 - diagonal}, {0 - half, diagonal}, {0 - half, 0 - diagonal},
        {diagonal, half}, {diagonal, 0 - half}, {0 - diagonal, half}, {0 - diagonal, 0 - half}
    };
    uint32 result = incoming_v0;
    for (uint32 i = 0; i < 12; ++i)
    {
        result = SpawnBallisticEffect(object, resource, count, offsets[i][0], offsets[i][1], height, result, frame);
    }
    return result;
}

uint32 SpawnAlternatingBurst(uint32 object, uint32 count, uint32 size, uint32 spread, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080de4, "SLUS_008.06");
    uint32 first_model = named_resources.Get(G3ResourceWhack);
    if (first_model == 0)
        return 0x800a0000;
    uint32 first_pointer = r_u32(first_model + 0x0c);
    uint32 second_model = named_resources.Get(G3ResourceFxgreen);
    uint32 first_resource = r_u32(first_pointer);
    if (second_model == 0)
        return first_pointer;
    uint32 second_pointer = r_u32(second_model + 0x0c);
    uint32 pool = game_progress.effect_pool_address;
    uint32 second_resource = r_u32(second_pointer);
    uint32 owner = AllocateEffectTransform(pool);
    if (first_resource == 0 || second_resource == 0 || owner == 0)
        return owner;
    if (spread == 0)
        spread = 1;
    uint32 remaining = count - 1;
    const uint16 acceleration[3] = {0, 0, 0};
    if (remaining == 0xffffffff)
        return 0xffffffff;
    uint32 negative_spread = 0 - spread;
    uint32 center = (uint32)((sint32)(negative_spread + (negative_spread >> 31)) >> 1);
    uint32 alternate = 0;
    do
    {
        SVECTOR position;
        position.vx = r_s16(object + 0x58);
        position.vy = r_s16(object + 0x5a);
        position.vz = r_s16(object + 0x5c);
        uint16 velocity[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 remainder = spread == 0xffffffff ? 0 : random % (sint32)spread;
            velocity[axis] = (uint16)(center + (uint32)remainder);
        }
        sint32 random = (sint32)game_random.Next();
        uint32 lifetime = (uint32)(random % 8 + 0x14);
        lifetime = (uint32)((sint32)(lifetime << 16) >> 16);
        uint32 resource = alternate == 0 ? first_resource : second_resource;
        pool = game_progress.effect_pool_address;
        uint32 effect = SpawnEffectPairWithTransform((const uint8 *)&position, resource, pool, lifetime, owner);
        if (effect != 0)
        {
            SetEffectPairMotion(effect, velocity, acceleration);
            ScaleEffectPair(effect, (sint16)size, (sint16)size, 0);
        }
        --remaining;
        alternate ^= 1;
    } while (remaining != 0xffffffff);
    return 0xffffffff;
}

uint32 UpdateCounterEffect(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039158, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 unsigned_lifetime = r_u16(effect + 0x22);
    if (lifetime > 0)
    {
        w_u16(effect + 0x22, unsigned_lifetime - 1);
        lifetime = r_s16(effect + 0x22);
    }
    if (lifetime == 0)
    {
        uint32 effect_pool = game_progress.effect_pool_address;
        uint32 x = (uint32)r_s16(effect + 0x1c);
        uint32 z = (uint32)r_s16(effect + 0x20);
        uint32 y = (uint32)r_s16(effect + 0x1e);
        SpawnWhackBurst(effect_pool, x, y, z + 0x40, frame);
        return ReleaseEffect(effect, pool);
    }
    uint32 velocity_x = r_u16(effect + 0x4c);
    uint32 acceleration_x = r_u16(effect + 0x52);
    uint32 velocity_y = r_u16(effect + 0x4e);
    uint32 acceleration_y = r_u16(effect + 0x54);
    w_u16(effect + 0x4c, velocity_x + acceleration_x);
    uint32 velocity_z = r_u16(effect + 0x50);
    uint32 acceleration_z = r_u16(effect + 0x56);
    w_u16(effect + 0x4e, velocity_y + acceleration_y);
    uint32 x = r_u16(effect + 0x1c);
    velocity_x = r_u16(effect + 0x4c);
    uint32 next_velocity_z = velocity_z + acceleration_z;
    w_u16(effect + 0x1c, x + velocity_x);
    uint32 y = r_u16(effect + 0x1e);
    velocity_y = r_u16(effect + 0x4e);
    w_u16(effect + 0x50, next_velocity_z);
    uint32 z = r_u16(effect + 0x20);
    velocity_z = r_u16(effect + 0x50);
    uint32 next_z = z + velocity_z;
    w_u16(effect + 0x20, next_z);
    w_u16(effect + 0x1e, y + velocity_y);
    sint32 floor = r_s16(effect + 0x44);
    uint32 result = ((sint32)(next_z << 16) >> 16) < floor ? 1 : 0;
    uint32 floor_value = r_u16(effect + 0x44);
    if (result != 0)
    {
        uint32 bounce = r_u16(effect + 0x46);
        w_u16(effect + 0x20, floor_value);
        ++bounce;
        w_u16(effect + 0x46, bounce);
        sint32 signed_bounce = (sint32)(bounce << 16) >> 16;
        result = signed_bounce == 1 ? 46 : 32;
        if (signed_bounce == 1 || signed_bounce == 2)
            w_u16(effect + 0x50, result);
    }
    return result;
}

uint32 SpawnCounterEffect(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800392a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"count___");
    resource = r_u32(resource + 0x0c);
    uint32 x = r_u16(object + 0x58);
    resource = r_u32(resource);
    SVECTOR position;
    position.vx = (sint16)x;
    position.vy = r_s16(object + 0x5a);
    position.vz = (sint16)(r_u16(object + 0x5c) + 0x100);
    uint32 game = game_progress.game_root_address;
    uint32 result = 0;
    bool recognized = false;
    for (uint32 kind = 0; kind < 3; ++kind)
    {
        if (kind != 0)
            game = game_progress.game_root_address;
        result = r_u32(game + 0x48);
        uint32 candidate = r_u32(result + 0xd8 + kind * 4);
        if (candidate == 0)
            continue;
        result = r_u32(object + 0x1c);
        uint32 name = r_u32(result + 0x24);
        result = r_u32(candidate);
        uint32 name_word = r_u32(name);
        if (name_word != result)
            continue;
        name_word = r_u32(name + 4);
        result = r_u32(candidate + 4);
        if (name_word == result)
        {
            recognized = true;
            break;
        }
    }
    if (!recognized)
        return result;
    uint32 pool = game_progress.effect_pool_address;
    uint32 effect = SpawnEffectPair((const uint8 *)&position, resource, pool, 120);
    uint32 linked = 0;
    if (effect != 0)
    {
        linked = r_u32(effect + 4);
        uint32 height = (uint16)position.vz;
        w_u32(effect + 0x10, 0x80039158);
        w_u16(effect + 0x44, height);
        w_u16(effect + 0x4c, 0);
        w_u16(effect + 0x4e, 0);
        w_u16(effect + 0x50, 70);
        w_u16(effect + 0x52, 0);
        w_u16(effect + 0x54, 0);
        uint32 flags = r_u32(effect + 0x0c);
        uint32 acceleration = 0xfff8;
        w_u32(effect + 0x0c, (flags & 0xfffffffb) | 0x800);
        w_u16(effect + 0x56, acceleration);
        if (linked != 0)
        {
            height = (uint16)position.vz;
            w_u32(linked + 0x10, 0x80039158);
            w_u16(linked + 0x44, height);
            w_u16(linked + 0x4c, 0);
            w_u16(linked + 0x4e, 0);
            w_u16(linked + 0x50, 70);
            w_u16(linked + 0x52, 0);
            flags = r_u32(linked + 0x0c);
            acceleration = 0;
            w_u16(linked + 0x54, acceleration);
            acceleration = 0xfff8;
            w_u32(linked + 0x0c, (flags & 0xfffffffb) | 0x800);
            w_u16(linked + 0x56, acceleration);
        }
    }
    game = game_progress.game_root_address;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 level = r_u32(game + 0x48);
    uint32 name = r_u32(descriptor + 0x24);
    uint32 candidate = level_resources.Header(level).category_names[0];
    uint32 name_word = r_u32(name);
    result = r_u32(candidate);
    bool matched = false;
    uint32 category = 0;
    if (name_word == result)
    {
        name_word = r_u32(name + 4);
        result = r_u32(candidate + 4);
        matched = name_word == result;
    }
    if (!matched)
    {
        game = game_progress.game_root_address;
        result = r_u32(game + 0x48);
        candidate = level_resources.Header(result).category_names[1];
        if (candidate != 0)
        {
            descriptor = r_u32(object + 0x1c);
            name = r_u32(descriptor + 0x24);
            result = r_u32(candidate);
            name_word = r_u32(name);
            if (name_word == result)
            {
                name_word = r_u32(name + 4);
                result = r_u32(candidate + 4);
                matched = name_word == result;
            }
            if (!matched)
                result = r_u32(game + 0x48);
        }
        category = 1;
        if (!matched)
        {
            candidate = level_resources.Header(result).category_names[2];
            if (candidate != 0)
            {
                descriptor = r_u32(object + 0x1c);
                name = r_u32(descriptor + 0x24);
                result = r_u32(candidate);
                name_word = r_u32(name);
                if (name_word == result)
                {
                    name_word = r_u32(name + 4);
                    result = r_u32(candidate + 4);
                    matched = name_word == result;
                }
            }
            category = 2;
        }
    }
    if (matched)
    {
        uint32 count = game_progress.level_category_counts[category] + 1;
        game_progress.level_category_counts[category] = count;
        if (effect != 0)
            w_u16(effect + 0x74, (uint16)game_progress.level_category_counts[category]);
        if (linked != 0)
        {
            uint32 current_game = game_progress.game_root_address;
            w_u16(linked + 0x74, (uint16)game_progress.level_category_counts[category]);
        }
        game = game_progress.game_root_address;
        level = r_u32(game + 0x48);
        count = game_progress.level_category_counts[category];
        result = r_u32(level + 0xcc + category * 4);
        if (count == result)
        {
            uint32 sequence = r_u32(level + 0xb4 + category * 4);
            uint32 player = r_u32(game + 0x50);
            result = script_suspension.RunObjectScript(player, sequence + 4, frame);
        }
    }
    if (effect != 0)
    {
        game = game_progress.game_root_address;
        uint32 count = (uint32)r_s16(effect + 0x74);
        w_u32(frame + 0x10, 1500);
        uint32 pitch = (count * 25) << 17;
        pitch = (uint32)((sint32)pitch >> 16);
        uint32 player = r_u32(game + 0x50);
        G3Function8003E518(player, 0x802, pitch, 100, frame);
        pool = game_progress.effect_pool_address;
        result = AdvanceEffectTexture(effect, pool);
    }
    if (linked != 0)
    {
        pool = game_progress.effect_pool_address;
        result = AdvanceEffectTexture(linked, pool);
    }
    return result;
}

uint32 FindBurstModel(uint32 variant)
{
    FUNCTION_MARKER(0x80037cb8, "SLUS_008.06");
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)(variant != 0 ? "fxpurple" : "fxgreen_"));
    if (resource == 0)
        return 0;
    uint32 models = r_u32(resource + 0x0c);
    return r_u32(models);
}
