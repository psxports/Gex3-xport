#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 G3ChickenNearXY(uint32 object, uint32 point, uint32 radius)
{
    FUNCTION_MARKER(0x00000558, "G3L_30");
    uint32 target_x = (uint32)r_s16(point);
    sint32 x = r_s16(object + 0x58);
    if ((sint32)(target_x - radius) >= x || x >= (sint32)(target_x + radius))
        return 0;
    uint32 target_y = (uint32)r_s16(point + 2);
    sint32 y = r_s16(object + 0x5a);
    return (sint32)(target_y - radius) < y && y < (sint32)(target_y + radius) ? 1 : 0;
}

void G3ChickenWander(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000005a4, "G3L_30");
    uint32 frame = guest_stack - 0x40;
    uint32 state = object + 0x104;
    sint32 max_x = r_s16(state + 0x22);
    sint32 min_x = r_s16(state + 0x20);
    sint32 min_y = r_s16(state + 0x24);
    sint32 width = (sint16)((max_x - min_x) / 2);
    sint32 max_y = r_s16(state + 0x26);
    sint32 height = (sint16)((max_y - min_y) / 2);
    if (width == 0 || height == 0)
        return;
    if (r_u32(state + 0x34) != 0)
    {
        w_u32(state + 0x34, 0);
        sint32 random_x = (sint32)game_random.Next();
        uint32 lower_x = r_u16(state + 0x20);
        w_u16(state + 0x2c, lower_x + (uint32)(width / 2) + (uint32)((sint64)random_x % width));
        sint32 random_y = (sint32)game_random.Next();
        uint32 lower_y = r_u16(state + 0x24);
        w_u16(state + 0x2e, lower_y + (uint32)(height / 2) + (uint32)((sint64)random_y % height));
        uint32 z = r_u16(object + 0x5c);
        w_u16(state + 0x30, z);
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        sint32 speed = r_s32(state + 8);
        w_u16(frame + 0x18 + axis * 2, (uint32)(speed / 4));
    }
    w_u32(frame + 0x10, 0x100);
    G3Function8003639C(object, 0x80, frame + 0x18, (const uint8 *)psx_addr(object + 0x130, 6), 0x100, frame);
    uint32 arrived = G3ChickenNearXY(object, object + 0x130, 0x100);
    w_u32(state + 0x34, arrived);
}

uint32 G3ChickenIdle(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000730, "G3L_30");
    uint32 frame = guest_stack - 0x20;
    uint32 state = object + 0x104;
    G3Function80029F0C(object, 0xffffffff, frame);
    if (r_s16(state + 2) != 0)
        return 0;
    if (r_u32(state + 0x10) != 0)
        return 1;
    G3ChickenWander(object, frame);
    return 0;
}

uint32 G3ChickenHitState(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007f8, "G3L_30");
    uint32 frame = guest_stack - 0x20;
    uint32 state = object + 0x104;
    G3Function80029F0C(object, 0xffffffff, frame);
    sint32 ascent = r_s16(state + 0x18);
    uint32 ascent_half = r_u16(state + 0x18);
    uint32 z;
    uint32 velocity;
    if (ascent > 0)
    {
        w_u16(state + 0x18, ascent_half - 1);
        z = r_u16(object + 0x5c);
        velocity = r_u16(state + 0x1c);
    }
    else
    {
        sint32 descent = r_s16(state + 0x1a);
        uint32 descent_half = r_u16(state + 0x1a);
        if (descent <= 0)
            return 1;
        w_u16(state + 0x1a, descent_half - 1);
        z = r_u16(object + 0x5c);
        velocity = r_u16(state + 0x1e);
    }
    uint32 yaw = r_u16(object + 0x64);
    w_u16(object + 0x5c, z + velocity);
    w_u16(object + 0x64, yaw + 0x180);
    return 2;
}

void G3ChickenFlee(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003b0, "G3L_30");
    uint32 frame = guest_stack - 0x80;
    uint32 intro = r_u32(object + 0x20);
    {
        uint32 source = intro + 0x10;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << lane) & 15);
        uint32 keep = lane == 0 ? 0 : 0xffffffff << ((4 - lane) * 8);
        uint32 value = ((high << ((3 - high_lane) * 8)) & keep) | (low >> (lane * 8));
        uint32 last = (uint32)r_s16(source + 4);
        uint32 destination = frame + 0x18;
        high_address = destination + 3;
        high_lane = high_address & 3;
        lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, value >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, value << (lane * 8), (15u << lane) & 15);
        w_u16(destination + 4, last);
    }
    uint32 state = object + 0x104;
    if (G3ChickenCanMove(object, 0, 0) != 0)
    {
        uint32 player = player_lifecycle.object_address;
        uint32 x = r_u16(object + 0x58);
        uint32 player_x = r_u16(player + 0x58);
        uint8 direction[6];
        uint8 scaled[6];
        WriteLe16(direction, x - player_x);
        uint32 y = r_u16(object + 0x5a);
        uint32 player_y = r_u16(player + 0x5a);
        WriteLe16(direction + 4, 0);
        WriteLe16(direction + 2, y - player_y);
        G3VectorScaleToLength(scaled, 0x1e0, direction);
        uint32 signed_x = (uint32)(sint16)ReadLe16(scaled);
        uint32 signed_y = (uint32)(sint16)ReadLe16(scaled + 2);
        uint32 raw_x = ReadLe16(scaled);
        uint32 raw_y = ReadLe16(scaled + 2);
        if (G3ChickenCanMove(object, signed_x, signed_y) == 0)
        {
            uint32 negative_y = 0 - raw_y;
            if (G3ChickenCanMove(object, (uint32)(sint32)(sint16)negative_y, signed_x) != 0)
            {
                WriteLe16(scaled, negative_y);
                WriteLe16(scaled + 2, raw_x);
            }
            else
            {
                uint32 negative_x = 0 - raw_x;
                if (G3ChickenCanMove(object, signed_y, (uint32)(sint32)(sint16)negative_x) != 0)
                {
                    WriteLe16(scaled, raw_y);
                    WriteLe16(scaled + 2, negative_x);
                }
                else
                {
                    WriteLe16(scaled, negative_x);
                    WriteLe16(scaled + 2, negative_y);
                }
            }
        }
        x = r_u16(object + 0x58);
        uint32 step_x = ReadLe16(scaled);
        w_u16(frame + 0x18, x + step_x);
        y = r_u16(object + 0x5a);
        uint32 step_y = ReadLe16(scaled + 2);
        w_u16(frame + 0x1a, y + step_y);
        uint32 z = r_u16(object + 0x5c);
        w_u16(frame + 0x1c, z);
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 speed = r_u16(state + 8);
        w_u16(frame + 0x58 + axis * 2, speed);
    }
    w_u32(frame + 0x10, 0x100);
    G3Function8003639C(object, 0x80, frame + 0x58, (const uint8 *)psx_addr(frame + 0x18, 6), 0x100, frame);
}

uint32 G3ChickenFleeState(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000790, "G3L_30");
    uint32 frame = guest_stack - 0x20;
    uint32 state = object + 0x104;
    G3Function80029F0C(object, 0xffffffff, frame);
    if (r_u32(state + 0x10) == 0)
        return 0;
    G3ChickenFlee(object, frame);
    return 1;
}

void G3ChickenUpdate(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000088c, "G3L_30");
    uint32 frame = guest_stack - 0x28;
    uint32 player = r_u32(game + 0x50);
    uint32 object_x = (uint32)r_s16(object + 0x58);
    uint32 player_x = (uint32)r_s16(player + 0x58);
    uint32 delta_x = player_x - object_x;
    uint32 player_y = (uint32)r_s16(player + 0x5a);
    uint32 object_y = (uint32)r_s16(object + 0x5a);
    uint32 delta_y = player_y - object_y;
    uint32 object_z = (uint32)r_s16(object + 0x5c);
    uint32 player_z = (uint32)r_s16(player + 0x5c);
    uint32 delta_z = player_z - object_z;
    uint32 state = object + 0x104;
    uint32 mode = r_u32(object + 0x150);
    sint32 attached = r_s16(state + 2);
    uint32 distance = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;
    if (attached != 0)
    {
        sint32 index = r_s16(state);
        sint32 other_index = (index + 1) % 2;
        uint32 other = G3AttachedObject80036FE4(object, other_index);
        bool detach = other == 0;
        if (!detach)
        {
            uint32 flags = r_u32(other + 0x14);
            detach = (flags & 1) != 0 || (flags & 2) != 0;
        }
        if (detach)
            w_u16(state + 2, 0);
    }
    uint32 radius = r_u32(state + 0xc);
    w_u32(state + 0x10, (sint32)distance < (sint32)radius ? 1 : 0);
    uint32 next;
    if (mode == 1)
        next = G3ChickenFleeState(object, frame);
    else if (mode == 2)
        next = G3ChickenHitState(object, frame);
    else
        next = G3ChickenIdle(object, frame);
    uint32 current_mode = r_u32(object + 0x150);
    if (next != current_mode)
        G3ChickenSetState(object, next);
    G3ChickenClamp(object);
}

void G3ChickenSpawnFeathers(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a0c, "G3L_30");
    uint32 frame = guest_stack - 0x48;
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"feather_");
    SVECTOR effect_position;
    {
        uint32 source = object + 0x58;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << lane) & 15);
        uint32 keep = lane == 0 ? 0 : 0xffffffff << ((4 - lane) * 8);
        uint32 value = ((high << ((3 - high_lane) * 8)) & keep) | (low >> (lane * 8));
        uint32 last = (uint32)r_s16(source + 4);
        effect_position.vx = (sint16)value;
        effect_position.vy = (sint16)(value >> 16);
        effect_position.vz = (sint16)last;
        effect_position.pad = 0;
    }
    SVECTOR effect_size = { 0x800, 0x800, 0x800, 0 };
    if (resource == 0)
        return;
    effect_position.vz = (sint16)((uint16)effect_position.vz + 0xb4);
    for (uint32 count = 0; count != 8; ++count)
    {
        sint32 random_x = (sint32)game_random.Next();
        uint32 x = (uint32)(random_x % 48) - 24;
        sint32 random_y = (sint32)game_random.Next();
        uint32 y = (uint32)(random_y % 48) - 24;
        sint32 random_z = (sint32)game_random.Next();
        uint32 speed_z = (uint32)(random_z % 20) + 10;
        sint32 random_lifetime = (sint32)game_random.Next();
        uint32 lifetime = (uint32)(sint32)(sint16)(random_lifetime % 8 + 8);
        uint32 data = r_u32(resource + 0xc);
        uint32 pool = game_progress.effect_pool_address;
        uint32 effect_data = r_u32(data);
        uint32 effect = SpawnEffectPair((const uint8 *)&effect_position, effect_data, pool, lifetime);
        if (effect != 0)
        {
            SetEffectPairVelocity(effect, (uint32)(sint32)(sint16)x, (uint32)(sint32)(sint16)y, (uint32)(sint32)(sint16)speed_z, effect);
            ScaleEffectPair(effect, effect_size.vx, effect_size.vz, 0);
            RandomizeEffectRotation(effect, frame);
        }
    }
}

void G3ChickenHit(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000be8, "G3L_30");
    uint32 frame = guest_stack - 0x48;
    uint32 state = object + 0x104;
    sint32 attached = r_s16(state + 2);
    uint32 custom = r_u32(object + 0x28);
    if (attached != 0)
        return;
    if (r_u32(object + 0x150) != 2)
        G3ChickenSetState(object, 2);
    sint32 ascent = r_s16(state + 0x18);
    uint32 ascent_half = r_u16(state + 0x18);
    if (ascent != 0)
        return;
    uint32 descent = r_u16(state + 0x1a);
    w_u16(state + 0x18, ascent_half + 5);
    w_u16(state + 0x1a, descent + 10);
    sint32 remaining = r_s16(state + 0x28);
    uint32 remaining_half = r_u16(state + 0x28);
    if (remaining > 0)
    {
        w_u16(state + 0x28, remaining_half - 1);
        if (custom != 0)
        {
            uint32 count = r_u16(custom + 0xc);
            w_u16(custom + 0xc, count - 1);
        }
        sint32 particles = r_s16(state + 0x2a);
        if (particles > 0)
        {
            uint32 count = 0;
            do
            {
                sint32 random_x = (sint32)game_random.Next();
                uint32 x = (uint32)(random_x % 8) + 4;
                sint32 random_y = (sint32)game_random.Next();
                uint32 y = (uint32)(random_y % 8) + 4;
                if ((game_random.Next() & 1) == 0)
                    x = 0 - x;
                if ((game_random.Next() & 1) == 0)
                    y = 0 - y;
                w_u32(frame + 0x10, 0);
                w_u32(frame + 0x14, 0);
                w_u32(frame + 0x18, 0xfffffffb);
                w_u32(frame + 0x1c, 100);
                w_u32(frame + 0x20, 100);
                w_u32(frame + 0x24, 100);
                collectibles.Spawn(object, x, y, 0x40, frame);
                particles = r_s16(state + 0x2a);
                ++count;
            } while ((sint32)count < particles);
        }
    }
    G3ChickenSpawnFeathers(object, frame);
}

uint32 G3ChunkEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_67");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3ChunkInitialize(object, frame);
        return 1;
    case 2:
        G3ChunkUpdate(object, frame);
        return 1;
    default:
        return 0;
    }
}

void G3ChunkInitialize(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000005c, "G3L_67");
    uint32 frame = guest_stack - 0x50;
    uint8 velocity[8] = {0};
    uint32 state = object + 0x104;
    sint32 random = (sint32)game_random.Next();
    w_u16(object + 0x60, (uint32)(random % 4095));
    random = (sint32)game_random.Next();
    w_u16(object + 0x62, (uint32)(random % 4095));
    random = (sint32)game_random.Next();
    w_u16(object + 0x64, (uint32)(random % 4095));
    uint32 lifetime = (game_random.Next() & 15) + 5;
    w_u16(state + 0x20, lifetime);
    w_u16(state + 0x3a, 10);
    w_u16(state + 0x2a, 0x403);
    w_u16(state + 0x24, 100);
    w_u16(state + 0x38, 0);
    w_u16(state + 0x34, 0);
    w_u16(state + 0x26, 9);
    uint32 commands = r_u32(object + 0x24);
    if (commands != 0)
        G3ChunkConfigure(object, commands);
    WriteLe16(velocity + 2, r_u16(state + 0x24));
    random = (sint32)game_random.Next();
    uint32 spread_bits = r_u16(state + 0x2a);
    sint32 spread = (sint16)spread_bits;
    uint32 remainder;
    if (spread == 0)
        remainder = (uint32)random;
    else if (random == (-2147483647 - 1) && spread == -1)
        remainder = 0;
    else
        remainder = (uint32)(random % spread);
    uint16 random_tilt = (uint16)(remainder - (uint32)(spread / 2));
    random = (sint32)game_random.Next();
    uint16 random_yaw = (uint16)(random % 4095);
    if ((r_u32(state + 0x2c) & 1) != 0)
    {
        G3VectorRotateYZ(velocity, (uint32)(sint16)random_tilt);
        G3VectorRotateXZ(velocity, (uint32)(sint16)random_yaw);
        uint32 player = player_lifecycle.object_address;
        uint8 direction[6];
        G3VectorDirection(direction, (const uint8 *)psx_addr(object + 0x58, 6), (const uint8 *)psx_addr(player + 0x58, 6));
        G3VectorRotateYZ(velocity, (uint32)(sint16)ReadLe16(direction));
        G3VectorRotateXY(velocity, (uint32)(sint16)ReadLe16(direction + 4));
    }
    else
    {
        uint32 angle = (uint32)(sint32)(sint16)(random_tilt + 0x400);
        G3VectorRotateYZ(velocity, angle);
        G3VectorRotateXY(velocity, (uint32)(sint16)random_yaw);
    }
    uint32 x = ReadLe16(velocity);
    uint32 y = ReadLe16(velocity + 2);
    uint32 z = ReadLe16(velocity + 4);
    uint8 movement[16];
    WriteLe16(movement + 8, 0);
    WriteLe16(movement + 10, 0);
    WriteLe16(movement, x);
    WriteLe16(movement + 2, y);
    WriteLe16(movement + 4, z);
    sint32 acceleration = r_s16(state + 0x26);
    if (acceleration < 0)
        acceleration = -acceleration;
    WriteLe16(movement + 12, 0 - (uint32)acceleration);
    for (uint32 group = 0; group != 2; ++group)
    {
        WriteLe16(movement + group * 8 + 6, r_u16(frame + 0x16 + group * 8));
        uint32 destination = state + 8 + group * 8;
        uint32 values[2];
        for (uint32 index = 0; index != 2; ++index)
            values[index] = ReadLe32(movement + group * 8 + index * 4);
        for (uint32 index = 0; index != 2; ++index)
        {
            uint32 output = destination + index * 4;
            uint32 high_address = output + 3;
            uint32 high_lane = high_address & 3;
            uint32 lane = output & 3;
            w_masked_u32(high_address & 0xfffffffc, values[index] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
            w_masked_u32(output & 0xfffffffc, values[index] << (lane * 8), (15u << lane) & 15);
        }
    }
    if ((r_u32(state + 0x2c) & 4) != 0)
    {
        sint32 scale_x = r_s16(object + 0x68);
        if (scale_x < 0)
            scale_x += 7;
        sint32 scale_y = r_s16(object + 0x6a);
        w_u16(object + 0x68, (uint32)(scale_x >> 3));
        if (scale_y < 0)
            scale_y += 7;
        sint32 scale_z = r_s16(object + 0x6c);
        w_u16(object + 0x6a, (uint32)(scale_y >> 3));
        if (scale_z < 0)
            scale_z += 7;
        w_u16(object + 0x6c, (uint32)(scale_z >> 3));
        w_u16(state + 0x22, 0x80);
    }
}

void G3ChunkUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000034c, "G3L_67");
    uint32 frame = guest_stack - 0x18;
    uint32 state = object + 0x104;
    sint32 lifetime = r_s16(state + 0x20);
    uint32 next_lifetime = r_u16(state + 0x20) - 1;
    if (lifetime <= 0)
    {
        G3Function80038798(object, 0, 0, frame);
        return;
    }
    uint32 flags = r_u32(state + 0x2c);
    w_u16(state + 0x20, next_lifetime);
    if ((flags & 4) != 0)
    {
        sint32 scale = r_s16(object + 0x68);
        sint32 increment = r_s16(state + 0x22);
        uint32 increment_bits = r_u16(state + 0x22);
        bool overflow = scale + increment > 32767;
        uint32 scale_bits = r_u16(object + 0x68);
        if (!overflow)
        {
            w_u16(object + 0x68, scale_bits + increment_bits);
            scale_bits = r_u16(object + 0x6a);
            increment_bits = r_u16(state + 0x22);
            w_u16(object + 0x6a, scale_bits + increment_bits);
            scale_bits = r_u16(object + 0x6c);
            increment_bits = r_u16(state + 0x22);
            w_u16(object + 0x6c, scale_bits + increment_bits);
        }
    }
    uint32 x = r_u16(object + 0x58);
    uint32 dx = r_u16(state + 8);
    w_u16(object + 0x58, x + dx);
    uint32 y = r_u16(object + 0x5a);
    uint32 dy = r_u16(state + 0xa);
    w_u16(object + 0x5a, y + dy);
    uint32 z = r_u16(object + 0x5c);
    uint32 dz = r_u16(state + 0xc);
    w_u16(object + 0x5c, z + dz);
    dx = r_u16(state + 8);
    uint32 ax = r_u16(state + 0x10);
    uint32 ay = r_u16(state + 0x12);
    uint32 az = r_u16(state + 0x14);
    w_u16(state + 8, dx + ax);
    dy = r_u16(state + 0xa);
    dz = r_u16(state + 0xc);
    w_u16(state + 0xa, dy + ay);
    w_u16(state + 0xc, dz + az);
    x = r_u16(object + 0x60);
    dx = r_u16(state + 0x18);
    w_u16(object + 0x60, x + dx);
    y = r_u16(object + 0x62);
    dy = r_u16(state + 0x1a);
    w_u16(object + 0x62, y + dy);
    z = r_u16(object + 0x64);
    dz = r_u16(state + 0x1c);
    w_u16(object + 0x64, z + dz);
    if ((r_u32(state + 0x2c) & 2) != 0)
    {
        sint32 height = r_s16(object + 0x5c);
        sint32 floor = r_s16(state + 0x28);
        uint32 floor_bits = r_u16(state + 0x28);
        if (height < floor)
        {
            w_u16(object + 0x5c, floor_bits);
            w_u16(state + 0x20, 0);
        }
    }
    uint32 resource = r_u32(state + 0x30);
    if (resource == 0)
        return;
    if (r_s16(state + 0x36) == 0)
    {
        uint32 pool = game_progress.effect_pool_address;
        uint32 owner = r_u32(resource + 0xc);
        uint32 effect_lifetime = (uint32)r_s16(state + 0x3a);
        uint32 model = r_u32(owner);
        uint32 effect = SpawnEffectPair((const uint8 *)psx_addr(object + 0x58, 6), model, pool, effect_lifetime);
        if (effect != 0)
        {
            uint32 velocity = (uint32)r_s16(state + 0x38);
            if (velocity != 0)
                SetEffectPairAcceleration(effect, 0, 0, velocity, effect);
        }
    }
    sint32 interval = r_s16(state + 0x34);
    if (interval != 0)
    {
        sint32 counter = r_s16(state + 0x36);
        w_u16(state + 0x36, (uint32)((counter + 1) % interval));
    }
}

void G3ChunkNoOperation(void)
{
    FUNCTION_MARKER(0x0000055c, "G3L_67");
    // Original body contains only JR RA and its NOP delay slot
}

void G3ChunkConfigure(uint32 object, uint32 commands)
{
    FUNCTION_MARKER(0x00000564, "G3L_67");
    uint32 state = object + 0x104;
    if (commands == 0)
        return;
    uint32 cursor = commands;
    uint32 actual = r_u32(cursor);
    uint32 expected = 0x5f646e65;
    for (;;)
    {
        if (actual == expected)
        {
            actual = r_u32(cursor + 4);
            expected = 0x5f5f5f5f;
            if (actual == expected)
                return;
        }
        static const uint32 names[14][2] = {{0x5f6c6176, 0x6c616373}, {0x6f6c6576, 0x79746963}, {0x6c636361, 0x5f5f5f5f}, {0x65707974, 0x656d616e}, {0x5f6c6176, 0x6566696c}, {0x5f6c6176, 0x726f6c66}, {0x5f646d63, 0x6c616373}, {0x5f646d63, 0x70616873}, {0x5f6c6176, 0x64727073}, {0x5f6c6176, 0x76726766}, {0x5f6c6176, 0x6e777462}, {0x5f6c6176, 0x66696c66}, {0x5f6c6176, 0x746f7279}, {0x5f6c6176, 0x746f727a}};
        uint32 words = 2;
        bool recognized = false;
        uint32 data = cursor + 8;
        for (uint32 kind = 0; kind != 14; ++kind)
        {
            expected = names[kind][0];
            actual = r_u32(cursor);
            if (actual != expected)
                continue;
            actual = r_u32(cursor + 4);
            expected = names[kind][1];
            if (actual != expected)
                continue;
            recognized = true;
            switch (kind)
            {
            case 0:
            {
                sint32 scale = r_s16(data);
                if (scale < 13)
                    scale = 13;
                else if (scale >= 800)
                    scale = 800;
                uint32 value = (uint32)((scale * 4096) / 100);
                ++words;
                w_u16(object + 0x6c, value);
                w_u16(object + 0x6a, value);
                w_u16(object + 0x68, value);
                break;
            }
            case 1:
                ++words;
                w_u16(state + 0x24, r_u16(data));
                break;
            case 2:
                ++words;
                w_u16(state + 0x26, r_u16(data));
                break;
            case 3:
            {
                uint32 resource = G3FindLevelResourceByName(data);
                w_u32(state + 0x30, resource);
                words += 2;
                break;
            }
            case 4:
                ++words;
                w_u16(state + 0x20, r_u16(data));
                break;
            case 5:
            {
                ++words;
                uint32 flags = r_u32(state + 0x2c);
                uint32 floor = r_u16(data);
                flags |= 2;
                w_u16(state + 0x28, floor);
                w_u32(state + 0x2c, flags);
                break;
            }
            case 6:
                w_u32(state + 0x2c, r_u32(state + 0x2c) | 4);
                break;
            case 7:
                w_u32(state + 0x2c, r_u32(state + 0x2c) | 1);
                break;
            case 8:
            {
                sint32 spread = r_s32(data);
                if (spread <= 0)
                    spread = 1;
                if (spread >= 361)
                    spread = 360;
                ++words;
                w_u16(state + 0x2a, (uint32)((spread * 4096) / 360));
                break;
            }
            case 9:
            {
                uint32 velocity = r_u32(data);
                ++words;
                if ((sint32)velocity < 0)
                    velocity = 0 - velocity;
                w_u16(state + 0x38, 0 - velocity);
                break;
            }
            case 10:
                ++words;
                w_u16(state + 0x34, r_u16(data));
                break;
            case 11:
                ++words;
                w_u16(state + 0x3a, r_u16(data));
                break;
            case 12:
                ++words;
                w_u16(state + 0x1a, r_u16(data));
                break;
            case 13:
                ++words;
                w_u16(state + 0x1c, r_u16(data));
                break;
            }
            break;
        }
        if (recognized)
        {
            cursor += (uint32)((sint32)(words << 16) >> 14);
        }
        else
        {
            uint32 skipped = G3SkipPropertyCommand(cursor);
            if (skipped == 0)
                return;
        }
        expected = 0x5f646e65;
        actual = r_u32(cursor);
    }
}

uint32 G3ChunkyEvent(uint32 object, uint32, uint32 message, uint32, uint32 module_base, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3ChunkyInitialize(object, module_base, frame);
        return 1;
    case 2:
        G3ChunkyUpdate(object, frame);
        return 1;
    case 3:
        G3ChunkyCollide(object, frame);
        return 1;
    default:
        return 0;
    }
}

void G3ChunkyInitialize(uint32 object, uint32 module_base, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000088, "G3L_45");
    uint32 frame = guest_stack - 0x38;
    uint32 state = object + 0x128;
    uint32 parent_model = 0;
    uint32 parent_index = 0;
    uint32 lighting_index = 0;
    uint32 resource = r_u32(object + 0x1c);
    uint32 index = (uint32)r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(resource)->models;
    uint32 own_model = r_u32(models + index * 4);
    uint32 parent = r_u32(object + 0x2c);
    uint32 flags = r_u32(object + 0x10);
    uint32 parent_resource = r_u32(parent + 0x1c);
    bool same = resource == parent_resource;
    w_u32(object + 0x10, flags | 0x800);
    if (same)
    {
        parent = r_u32(object + 0x2c);
        parent_index = r_u32(parent + 0x138);
        parent_resource = r_u32(parent + 0x130);
        parent_model = r_u32(parent + 0x134);
        lighting_index = r_u32(parent + 0x140);
    }
    else
    {
        parent = r_u32(object + 0x2c);
        parent_resource = r_u32(parent + 0x1c);
        if (parent_resource != 0)
        {
            parent_index = (uint32)r_s16(parent + 0xa2);
            lighting_index = (uint32)r_s16(parent + 0x8e);
            models = level_resources.Resource(parent_resource)->models;
            parent_model = r_u32(models + parent_index * 4);
        }
    }
    if (parent_model == 0 || r_s16(parent_model + 4) == 0)
        return;
    flags = r_u32(object + 0x18);
    w_u32(object + 0xf0, module_base + 0x86c);
    w_u32(object + 0x18, flags | 0x400);
    uint32 random = game_random.Next();
    resource = r_u32(object + 0x1c);
    sint32 count = r_s16(resource + 8);
    uint32 remainder = count == 0 ? random : (uint32)((sint64)(sint32)random % count);
    w_u16(object + 0xa2, remainder);
    w_u32(state, 0x80);
    w_u32(state + 4, same ? 0 : 1);
    w_u32(state + 0x10, parent_index);
    w_u32(state + 8, parent_resource);
    w_u32(state + 0xc, parent_model);
    random = game_random.Next();
    count = r_s16(parent_model + 4);
    remainder = count == 0 ? random : (uint32)((sint64)(sint32)random % count);
    w_u32(state + 0x18, lighting_index);
    w_u32(state + 0x14, remainder);
    sint32 scale;
    if (same)
    {
        parent = r_u32(object + 0x2c);
        uint32 half = r_u16(parent + 0x68);
        scale = (sint16)half / 2;
    }
    else
    {
        parent = r_u32(object + 0x2c);
        uint32 model_radius = (uint32)level_resources.Model(parent_model).radius;
        uint32 parent_scale = (uint32)r_s16(parent + 0x68);
        sint32 product = (sint32)(parent_scale * model_radius);
        sint32 quarter = (product / 4096) / 4;
        uint32 numerator = (uint32)quarter << 12;
        parent_resource = r_u32(parent + 0x1c);
        sint32 divisor = level_resources.Model(own_model).radius;
        uint32 resource_flags = r_u32(parent_resource + 0x3c);
        uint32 quotient = divisor == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / divisor);
        scale = (sint32)quotient;
        if ((resource_flags & 0x2000) != 0)
        {
            if ((resource_flags & 0x1000) != 0)
                scale = (sint32)((sint64)scale / 2);
            else
                scale = (sint32)(quotient * 3) / 4;
        }
        else if ((resource_flags & 0x1000) != 0)
            scale /= 4;
        if (scale < 0x100)
            scale = 0x100;
    }
    if (scale > 20000)
        scale = 20000;
    w_u16(object + 0x68, (uint32)scale);
    w_u16(object + 0x6a, (uint32)scale);
    w_u16(object + 0x6c, (uint32)scale);
    w_u32(object + 0x110, 0x80);
    random = game_random.Next();
    w_u32(object + 0x114, (uint32)((sint64)(sint32)random % 256));
    w_u32(object + 0x118, (uint32)-10);
    if (same)
        G3ChunkyScatterSame(object, frame);
    else
        G3ChunkyScatter(object, frame);
}

void G3ChunkyScatter(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000344, "G3L_45");
    uint32 frame = guest_stack - 0x30;
    uint32 state = object + 0x128;
    sint32 random = (sint32)game_random.Next();
    uint32 speed = (uint32)(random % 32 + 12);
    random = (sint32)game_random.Next();
    uint32 heading = (uint32)(random % 4096);
    uint32 angle = (uint32)(sint32)(sint16)heading;
    uint32 cosine = G3Function8005B470(angle);
    w_u16(frame + 0x10, cosine);
    uint32 sine = G3Function8005B590(angle);
    w_u16(frame + 0x12, sine);
    random = (sint32)game_random.Next();
    w_u16(frame + 0x14, (uint32)(random % 4096));
    w_u16(object + 0x60, heading);
    uint32 yaw = r_u16(frame + 0x14);
    w_u16(object + 0x64, yaw);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 model = r_u32(state + 0xc);
        uint32 direction = (uint32)r_s16(frame + 0x10 + axis * 2);
        uint32 radius = (uint32)level_resources.Model(model).radius;
        uint32 product = direction * radius;
        uint32 position = r_u16(object + 0x58 + axis * 2);
        w_u16(object + 0x58 + axis * 2, position + (uint32)((sint32)product >> (axis == 2 ? 15 : 14)));
    }
    uint32 direction = (uint32)r_s16(frame + 0x10);
    uint32 product = direction * (uint32)(sint32)(sint16)speed;
    w_u32(object + 0x104, (uint32)((sint32)product >> 12));
    direction = (uint32)r_s16(frame + 0x12);
    product = direction * (uint32)(sint32)(sint16)speed;
    w_u32(object + 0x108, (uint32)((sint32)product >> 12));
    random = (sint32)game_random.Next();
    w_u32(object + 0x10c, (uint32)(random % 64 + 64));
}

void G3ChunkyScatterSame(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004f4, "G3L_45");
    uint32 frame = guest_stack - 0x30;
    uint32 resource = r_u32(object + 0x1c);
    uint32 index = (uint32)r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(resource)->models;
    uint32 model = r_u32(models + index * 4);
    sint32 random = (sint32)game_random.Next();
    uint32 speed = (uint32)(random % 12 + 4);
    random = (sint32)game_random.Next();
    uint32 heading = (uint32)(random % 4096);
    uint32 angle = (uint32)(sint32)(sint16)heading;
    uint32 cosine = G3Function8005B470(angle);
    w_u16(frame + 0x10, cosine);
    uint32 sine = G3Function8005B590(angle);
    w_u16(frame + 0x12, sine);
    w_u16(object + 0x60, heading);
    uint32 old_pitch = r_u16(frame + 0x14);
    w_u16(object + 0x62, old_pitch);
    for (uint32 axis = 0; axis != 2; ++axis)
    {
        uint32 direction = (uint32)r_s16(frame + 0x10 + axis * 2);
        uint32 radius = (uint32)level_resources.Model(model).radius;
        uint32 product = direction * radius;
        uint32 position = r_u16(object + 0x58 + axis * 2);
        w_u16(object + 0x58 + axis * 2, position + (uint32)((sint32)product >> 14));
    }
    random = (sint32)game_random.Next();
    uint32 position = r_u16(object + 0x5c);
    w_u16(object + 0x5c, position + 16 + (uint32)(random % 64));
    uint32 direction = (uint32)r_s16(frame + 0x10);
    uint32 product = direction * (uint32)(sint32)(sint16)speed;
    w_u32(object + 0x104, (uint32)((sint32)product >> 12));
    direction = (uint32)r_s16(frame + 0x12);
    product = direction * (uint32)(sint32)(sint16)speed;
    w_u32(object + 0x108, (uint32)((sint32)product >> 12));
    random = (sint32)game_random.Next();
    w_u32(object + 0x10c, (uint32)(random % 32 + 52));
}

void G3ChunkyUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000006a4, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    uint32 lifetime = r_u32(object + 0x128) - 1;
    w_u32(object + 0x128, lifetime);
    if ((sint32)lifetime <= 0)
    {
        G3Function80038798(object, 0, 0, frame);
        return;
    }
    uint32 angle_x = (uint32)r_s16(object + 0x60);
    uint32 speed_x = r_u32(object + 0x110);
    uint32 vx = r_u16(object + 0x104);
    uint32 vy = r_u16(object + 0x108);
    uint32 turn_x = angle_x + speed_x;
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    w_u16(object + 0x58, x + vx);
    uint32 z = r_u16(object + 0x5c);
    uint32 vz = r_u16(object + 0x10c);
    w_u16(object + 0x5a, y + vy);
    uint32 velocity_z = r_u32(object + 0x10c);
    uint32 gravity = r_u32(object + 0x118);
    w_u16(object + 0x5c, z + vz);
    w_u32(object + 0x10c, velocity_z + gravity);
    uint32 angle_y = (uint32)r_s16(object + 0x62);
    uint32 speed_y = r_u32(object + 0x114);
    w_u16(object + 0x60, (uint32)((sint32)turn_x % 4096));
    w_u16(object + 0x62, (uint32)((sint32)(angle_y + speed_y) % 4096));
}

void G3ChunkyDestroy(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000778, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = r_u32(object + 0x18);
    w_u32(object + 0x18, flags & ~0x400u);
    G3Function80038798(object, 0, 0, frame);
}

void G3ChunkySplit(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007ac, "G3L_45");
    uint32 frame = guest_stack - 0x20;
    sint32 random = (sint32)game_random.Next();
    for (sint32 remaining = random % 2; remaining != -1; --remaining)
    {
        uint32 resource = r_u32(object + 0x1c);
        G3SpawnResourceObject(object, resource, frame);
    }
}

void G3ChunkyCollide(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000818, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    if (r_u32(object + 0x12c) != 0 && r_s16(object + 0x68) > 0x800)
        G3ChunkySplit(object, frame);
    G3ChunkyDestroy(object, frame);
}

uint32 G3ChunkyRender(const uint8 *camera, const uint8 *object, uint8 *packets, uint32 incoming_order_table)
{
    FUNCTION_MARKER(0x0000086c, "G3L_45");
    const uint8 *state = object + 0x128;
    uint32 resource_address = ReadLe32(object + 0x1c);
    uint32 index = (uint32)(sint16)ReadLe16(object + 0xa2);
    uint32 bone = ReadLe32(object + 0x30);
    const uint8 *resource = (const uint8 *)psx_addr(resource_address, 16);
    uint32 models = ReadLe32(resource + 0xc);
    const uint8 *model_entry = (const uint8 *)psx_addr(models + index * 4, 4);
    uint32 model_address = ReadLe32(model_entry);
    if (bone == 0)
        return 0;
    const uint8 *model = (const uint8 *)psx_addr(model_address, 28);
    uint32 faces = (uint32)(sint16)ReadLe16(model + 4);
    uint32 end = ReadLe32(packets + 8);
    uint32 output = ReadLe32(packets + 4);
    if (output + faces * 48 >= end)
        return 0;
    sint32 segments = (sint16)ReadLe16(model + 6);
    if (segments <= 0)
        return 0;
    uint32 segment_offset = 0;
    uint32 segment_index = 0;
    do
    {
        uint32 segment_table = ReadLe32(model + 0x18);
        const uint8 *segment = (const uint8 *)psx_addr(segment_table + segment_offset, 8);
        if ((sint16)ReadLe16(segment + 6) != -1)
        {
            const uint8 *bone_matrix = (const uint8 *)psx_addr(bone, 32);
            uint32 game = game_progress.game_root_address;
            uint32 level_address = r_u32(game + 0x48);
            const uint8 *level = (const uint8 *)psx_addr(level_address, 8);
            const uint8 *current_state = state;
            uint32 lights_address = ReadLe32(level + 4);
            const uint8 *lights = (const uint8 *)psx_addr(lights_address, 12);
            uint32 light_index = ReadLe32(current_state + 0x18);
            uint32 light_address = ReadLe32(lights + 8) + (light_index << 6);
            const uint8 *light = (const uint8 *)psx_addr(light_address, 0x34);
            MATRIX light_matrix;
            MulMatrix0((MATRIX *)light, (MATRIX *)bone_matrix, &light_matrix);
            sint32 divisor = (sint16)ReadLe16(object + 0x68);
            uint32 scale = divisor == 0 ? 0xffffffff : (uint32)(0x1000000 / divisor);
            uint32 scales[3];
            scales[2] = scale;
            scales[1] = scale;
            scales[0] = scale;
            G3Function8005ADF0((uint8 *)&light_matrix, (const uint8 *)scales);
            SetLightMatrix(&light_matrix);
            SetColorMatrix((MATRIX *)(light + 0x20));
            const uint8 *view = camera;
            uint32 first = ReadLe32(view);
            uint32 second = ReadLe32(view + 4);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32(view + 8);
            second = ReadLe32(view + 0xc);
            uint32 third = ReadLe32(view + 0x10);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            MATRIX view_matrix;
            for (uint32 column = 0; column != 3; ++column)
            {
                first = ReadLe16(bone_matrix + column * 2);
                second = ReadLe16(bone_matrix + column * 2 + 6);
                third = ReadLe16(bone_matrix + column * 2 + 0xc);
                xport_gte_write_data(9, first);
                xport_gte_write_data(10, second);
                xport_gte_write_data(11, third);
                xport_gte_execute(0x49e012);
                first = xport_gte_read_data(9);
                second = xport_gte_read_data(10);
                third = xport_gte_read_data(11);
                WriteLe16((uint8 *)&view_matrix + 0 + column * 2, first);
                WriteLe16((uint8 *)&view_matrix + 6 + column * 2, second);
                WriteLe16((uint8 *)&view_matrix + 12 + column * 2, third);
            }
            first = ReadLe32(view + 0x14);
            second = ReadLe32(view + 0x18);
            xport_gte_write_control(5, first);
            third = ReadLe32(view + 0x1c);
            xport_gte_write_control(6, second);
            xport_gte_write_control(7, third);
            second = ReadLe16(bone_matrix + 0x18);
            first = ReadLe16(bone_matrix + 0x14);
            xport_gte_write_data(0, first | (second << 16));
            xport_gte_write_data(1, ReadLe32(bone_matrix + 0x1c));
            xport_gte_execute(0x480012);
            WriteLe32((uint8 *)&view_matrix + 20, xport_gte_read_data(25));
            WriteLe32((uint8 *)&view_matrix + 24, xport_gte_read_data(26));
            WriteLe32((uint8 *)&view_matrix + 28, xport_gte_read_data(27));
            WriteLe16((uint8 *)&view_matrix + 18, 0);
            first = ReadLe32((const uint8 *)&view_matrix);
            second = ReadLe32((const uint8 *)&view_matrix + 4);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32((const uint8 *)&view_matrix + 8);
            second = ReadLe32((const uint8 *)&view_matrix + 12);
            third = ReadLe32((const uint8 *)&view_matrix + 16);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            first = ReadLe32((const uint8 *)&view_matrix + 20);
            second = ReadLe32((const uint8 *)&view_matrix + 24);
            xport_gte_write_control(5, first);
            third = ReadLe32((const uint8 *)&view_matrix + 28);
            xport_gte_write_control(6, second);
            xport_gte_write_control(7, third);
            segment_table = ReadLe32(model + 0x18);
            uint32 ordering_table = incoming_order_table;
            output = G3ChunkyRenderFaces(object, (const uint8 *)psx_addr(segment_table + segment_offset, 8), packets, model, ordering_table);
            WriteLe32(packets + 4, output);
        }
        segment_offset += 0x18;
        segments = (sint16)ReadLe16(model + 6);
        ++segment_index;
        bone += 0x20;
    } while ((sint32)segment_index < segments);
    return 0;
}

uint32 G3ChunkyRenderFaces(const uint8 *object, const uint8 *segment, uint8 *packets, const uint8 *model, uint32 incoming_order_table)
{
    FUNCTION_MARKER(0x00000b90, "G3L_45");
    const uint8 *state = object + 0x128;
    uint32 output = ReadLe32(packets + 4);
    uint32 first_index = (uint32)(sint16)ReadLe16(segment + 4);
    uint32 material_index = ReadLe32(state + 0x14);
    uint32 faces = ReadLe32(model + 0x14);
    uint32 ordering_table = incoming_order_table;
    uint32 vertices_address = ReadLe32(model + 8);
    uint32 last_index = (uint32)(sint16)ReadLe16(segment + 6);
    uint32 face_address = faces + first_index * 12;
    uint32 last_address = faces + last_index * 12;
    if (last_address < face_address)
        return output;
    const uint8 *face = (const uint8 *)psx_addr(face_address, last_address - face_address + 12);
    const uint8 *last = face + (last_address - face_address);
    const uint8 *vertices = (const uint8 *)psx_addr(vertices_address, (uint32)ReadLe16(model) << 3);
    const uint8 *normal_address = face + 6;
    uint32 material_offset = material_index * 12;
    do
    {
        uint32 limit = ReadLe32(packets + 8) - 0x30;
        if (limit < output)
            return output;
        uint32 first = ReadLe16(face);
        uint32 second = ReadLe16(normal_address - 4);
        uint32 third = ReadLe16(normal_address - 2);
        const uint8 *first_vertex = vertices + (first << 3);
        const uint8 *second_vertex = vertices + (second << 3);
        const uint8 *third_vertex = vertices + (third << 3);
        xport_gte_write_data(0, ReadLe32(first_vertex));
        xport_gte_write_data(1, ReadLe32(first_vertex + 4));
        xport_gte_write_data(2, ReadLe32(second_vertex));
        xport_gte_write_data(3, ReadLe32(second_vertex + 4));
        xport_gte_write_data(4, ReadLe32(third_vertex));
        xport_gte_write_data(5, ReadLe32(third_vertex + 4));
        xport_gte_execute(0x280030);
        uint32 material_model_address = ReadLe32(state + 0xc);
        const uint8 *material_model = (const uint8 *)psx_addr(material_model_address, 24);
        uint32 materials = ReadLe32(material_model + 0x14);
        ++material_index;
        uint32 material_address = materials + material_offset;
        sint32 material_count = (sint16)ReadLe16(material_model + 4);
        const uint8 *material = (const uint8 *)psx_addr(material_address, 12);
        uint32 texture = ReadLe32(material + 8);
        material_offset += 12;
        if ((sint32)material_index >= material_count)
        {
            material_offset = 0;
            material_index = 0;
        }
        uint32 flags = xport_gte_read_flag();
        if ((flags & 0x60000) == 0)
        {
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            uint32 game = game_progress.game_root_address;
            uint32 winding = game_progress.reverse_winding;
            sint32 area = (sint32)area_word;
            if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
            {
                sint32 depth_first = (sint32)xport_gte_read_data(17);
                sint32 depth_second = (sint32)xport_gte_read_data(18);
                sint32 depth_third = (sint32)xport_gte_read_data(19);
                uint32 factor = xport_gte_read_data(8);
                game = game_progress.game_root_address;
                uint32 shift = game_progress.depth_bucket_shift;
                sint32 maximum = depth_second < depth_first ? depth_first : depth_second;
                if (depth_third > maximum)
                    maximum = depth_third;
                sint32 bucket = maximum >> (shift & 31);
                game = game_progress.game_root_address;
                sint32 buckets = (sint32)game_progress.ordering_bucket_count;
                if (bucket < buckets && bucket >= 0)
                {
                    bool textured = (material[7] & 2) != 0;
                    const uint8 *texture_view = textured ? (const uint8 *)psx_addr(texture, 16) : 0;
                    uint8 *polygon = (uint8 *)psx_addr(output, textured ? 0x20 : 0x14);
                    WriteLe32(polygon + 8, xport_gte_read_data(12));
                    WriteLe32(polygon + (textured ? 0x10 : 0xc), xport_gte_read_data(13));
                    WriteLe32(polygon + (textured ? 0x18 : 0x10), xport_gte_read_data(14));
                    uint32 normal_index = normal_address[0];
                    uint32 normal = 0x80098838 + (normal_index << 3);
                    xport_gte_write_data(0, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index]) : r_u32(normal));
                    xport_gte_write_data(1, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index] + 4) : r_u32(normal + 4));
                    xport_gte_write_data(6, (textured ? ReadLe32(texture_view + 0xc) : ReadLe32(material + 8)));
                    xport_gte_write_data(8, factor);
                    xport_gte_execute(0xe80413);
                    WriteLe32(polygon + 4, xport_gte_read_data(22));
                    uint32 ordering_entry = ordering_table + ((uint32)bucket << 2);
                    uint8 *ordering_view = (uint8 *)psx_addr(ordering_entry, 4);
                    if (textured)
                    {
                        uint32 uv = ReadLe32(texture_view);
                        WriteLe32(polygon + 0xc, uv);
                        uv = ReadLe32(texture_view + 4);
                        WriteLe32(polygon + 0x14, uv);
                        uv = ReadLe32(texture_view + 8);
                        polygon[3] = (uint8)(7);
                        polygon[7] = (uint8)(0x24);
                        WriteLe32(polygon + 0x1c, uv);
                        uint32 link = ReadLe32(ordering_view);
                        WriteLe32(polygon, (link & 0xffffff) | 0x07000000);
                        WriteLe32(ordering_view, output & 0xffffff);
                        uint32 count = ReadLe32(packets);
                        output += 0x20;
                        WriteLe32(packets, count + 1);
                    }
                    else
                    {
                        polygon[3] = (uint8)(4);
                        polygon[7] = (uint8)(0x20);
                        uint32 link = ReadLe32(ordering_view);
                        WriteLe32(polygon, (link & 0xffffff) | 0x04000000);
                        WriteLe32(ordering_view, output & 0xffffff);
                        uint32 count = ReadLe32(packets);
                        output += 0x14;
                        WriteLe32(packets, count + 1);
                    }
                }
            }
        }
        normal_address += 12;
        face += 12;
    } while (face <= last);
    return output;
}

uint32 G3CoinEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_72");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
    case 1:
        G3CoinInitialize(object, game, frame);
        return 1;
    case 2:
        G3CoinUpdate(object, game, frame);
        return 1;
    case 3:
        G3CoinCollide(object, game, frame);
        G3CoinCollect(object, game, frame);
        return 1;
    case 8:
        G3CoinCollect(object, game, frame);
        return 1;
    case 2020:
        if (G3CoinCollect(object, game, frame) != 0)
            G3Function800193F8(0x01000000, object, frame);
        return 1;
    default:
        return 0;
    }
}

void G3CoinInitialize(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000000e8, "G3L_72");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x80);
    flags = r_u32(object + 0x128);
    uint32 state = object + 0x128;
    w_u32(object + 0x128, flags & 0xfffffffe);
    w_u16(state + 0x14, 0x8300);
    uint32 first_resource = named_resources.Get(G3ResourceCoinpaw);
    uint32 resource = r_u32(object + 0x1c);
    uint32 kind;
    if (first_resource == resource)
        kind = 0;
    else if (named_resources.Get(G3ResourceCoinbon) == resource)
        kind = 1;
    else
        kind = 3;
    w_u32(state + 0xc, kind);
    if (r_u32(object + 0x2c) != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x00100000);
    }
    flags = r_u32(object + 0x10);
    uint32 intro = r_u32(object + 0x20);
    w_u32(object + 0x40, 0);
    w_u32(object + 0x10, flags | 0x40);
    if (intro == 0 || game_progress.current_level >= 28)
        return;
    bool collected = false;
    if (r_u32(state + 0xc) == 0)
    {
        uint32 bit = G3PlacementResourceOrdinal(intro);
        uint32 level = game_progress.current_level;
        sint32 mask = (sint16)game_progress.ReadLevelItemMask(game, 0, level);
        collected = (((uint32)(mask >> (bit & 31))) & 1) != 0;
    }
    if (!collected && r_u32(state + 0xc) == 1)
    {
        intro = r_u32(object + 0x20);
        uint32 bit = G3PlacementResourceOrdinal(intro);
        uint32 level = game_progress.current_level;
        sint32 mask = (sint16)game_progress.ReadLevelItemMask(game, 1, level);
        collected = (((uint32)(mask >> (bit & 31))) & 1) != 0;
    }
    if (collected)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, ((flags | 0x10) & 0xfffffbff) | 0x20);
    }
}

uint32 G3CoinCollect(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000264, "G3L_72");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = r_u32(object + 0x128);
    uint32 camera = r_u32(game + 0x4c);
    (void)camera;
    uint32 state = object + 0x128;
    if ((flags & 1) != 0)
        return 0;
    if (G3Function8004DACC() != 0)
        return 0;
    uint32 intro = r_u32(object + 0x20);
    if (intro != 0 && (level_resources.Placement(intro).flags & 0x80) != 0)
        return 0;
    G3Function800193F8(0x80000000, object, frame);
    flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags | 1);
    uint32 kind = r_u32(state + 0xc);
    if (kind == 0)
    {
        uint32 count = game_progress.item_count_a;
        uint32 level = game_progress.current_level;
        game_progress.item_count_a = count + 1;
        if (level < 28)
        {
            intro = r_u32(object + 0x20);
            if (intro != 0)
            {
                uint32 bit = G3PlacementResourceOrdinal(intro);
                level = game_progress.current_level;
                uint32 mask = game_progress.ReadLevelItemMask(game, 0, level);
                game_progress.WriteLevelItemMask(game, 0, level, mask | (1u << (bit & 31)));
            }
        }
        if ((sint32)game_progress.item_count_a >= 25)
        {
            sint32 lives = (sint32)(sint16)game_progress.health_maximum;
            uint32 current = game_progress.health_maximum;
            if (lives < 8)
            {
                uint32 next = current + 1;
                game_progress.health_current = (uint16)(next);
                uint32 value = (uint32)(sint32)(sint16)game_progress.health_current;
                count = game_progress.item_count_a;
                game_progress.health_maximum = (uint16)(next);
                game_progress.item_count_a = count - 25;
                game_progress.hud.Show(7, value);
            }
        }
        game_progress.hud.Show(4, game_progress.item_count_a);
    }
    else if (kind == 1)
    {
        uint32 count = game_progress.item_count_b;
        uint32 level = game_progress.current_level;
        game_progress.item_count_b = count + 1;
        if (level < 28)
        {
            intro = r_u32(object + 0x20);
            if (intro != 0)
            {
                uint32 bit = G3PlacementResourceOrdinal(intro);
                level = game_progress.current_level;
                uint32 mask = game_progress.ReadLevelItemMask(game, 1, level);
                game_progress.WriteLevelItemMask(game, 1, level, mask | (1u << (bit & 31)));
            }
        }
        game_progress.hud.Show(2, game_progress.item_count_b);
    }
    LevelCodeBinding binding;
    uint32 target = G3FindLevelBehaviorByName((const uint8 *)"reward__", &binding);
    if (target != 0)
    {
        uint32 current_game = game_progress.game_root_address;
        w_u32(object + 0xec, target);
        if (binding.native_event != 0 || binding.native_module_event != 0)
            binding.Invoke(object, current_game, 1, 0, frame);
        else
            G3DispatchStateEvent(target, object, current_game, 1, 0, frame);
    }
    return 1;
}

void G3CoinCollide(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000045c, "G3L_72");
    uint32 frame = guest_stack - 0x18;
    uint32 contact = r_u32(object + 0xb0);
    uint32 other = r_u32(contact + 0x14);
    uint32 player = player_lifecycle.object_address;
    if (other == player && (r_u32(other + 0x128) & 0x20000) == 0)
        G3CoinCollect(object, game, frame);
}

void G3CoinUpdate(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004ac, "G3L_72");
    uint32 frame = guest_stack - 0x28;
    uint32 rotation = r_u16(object + 0x64);
    w_u16(object + 0x64, rotation + 0x80);
    uint32 sound = r_u32(object + 0x40);
    uint32 state = object + 0x128;
    if (sound != 0)
    {
        w_u32(frame + 0x10, 1500);
        sound = r_u32(object + 0x40);
        G3Function8003E7E4(object, sound, 0, 0x7f, frame);
    }
    uint32 timer = r_u16(object + 0x9e);
    uint32 flags = r_u32(object + 0x128);
    w_u16(object + 0x9e, timer + 1);
    if (flags == 0)
        return;
    uint32 remaining = r_u32(state + 0x10);
    if (remaining == 0)
        return;
    G3BlinkCollectedObject800389E0(object, 450, (sint32)remaining);
    remaining = r_u32(state + 0x10) - 1;
    w_u32(state + 0x10, remaining);
    if (remaining == 0)
    {
        G3Function800193F8(0x00040000, object, frame);
        G3Function8002A9AC(object, frame);
    }
}

void G3BlinkCollectedObject800389E0(uint32 object, sint32 duration, sint32 counter)
{
    uint32 adjusted = (uint32)duration;
    if (duration < 0)
        adjusted += 3;
    sint32 quarter = (sint32)adjusted >> 2;
    uint32 mask = counter < quarter ? 1 : 2;
    uint32 half_word = (uint32)duration + ((uint32)duration >> 31);
    sint32 half = (sint32)half_word >> 1;
    if (counter >= half)
        return;
    uint32 flags = r_u32(object + 0x10);
    if (((uint32)counter & mask) != 0)
        w_u32(object + 0x10, flags | 0x800);
    else
        w_u32(object + 0x10, flags & 0xfffff7ff);
}

uint32 G3CoverEvent(uint32 object, uint32, uint32 message, uint32, uint32 module_base, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_54");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        G3CoverInitialize(module_base, object);
        return 1;
    }
    if (message == 2)
    {
        G3CoverUpdate(object, frame);
        return 1;
    }
    return message == 4 ? 1 : 0;
}

void G3CoverInitialize(uint32 module_base, uint32 object)
{
    FUNCTION_MARKER(0x00000078, "G3L_54");
    uint32 state = object + 0x104;
    uint32 parent = r_u32(object + 0x2c);
    uint32 resource = r_u32(object + 0x1c);
    sint32 model_index = r_s16(parent + 0xa2);
    uint32 parent_resource = r_u32(parent + 0x1c);
    uint32 data = r_u32(resource + 0x1c);
    uint32 models = level_resources.Resource(parent_resource)->models;
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    sint32 count = level_resources.Model(model).segment_count;
    w_u32(object + 0x104, count >= 2 ? 1 : 0);
    w_u32(state + 4, (uint32)count - 1);
    sint32 divisor = r_s32(data);
    uint32 quotient = divisor == 0 ? (count < 0 ? 1 : 0xffffffff) : (uint32)(count / divisor);
    w_u32(state + 0xc, 0);
    w_u32(state + 8, quotient + 1);
    parent = r_u32(object + 0x2c);
    w_u32(object + 0xf0, module_base + 0x31c);
    uint32 flags = r_u32(parent + 0x10);
    w_u32(parent + 0x10, flags | 0x400);
    flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x400);
    flags = r_u32(object + 0x14);
    w_u32(object + 0x14, flags | 0x02000000);
}

void G3CoverUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000124, "G3L_54");
    uint32 frame = guest_stack - 0x18;
    uint32 state = object + 0x104;
    uint32 timer = r_u32(state + 0xc) + 1;
    w_u32(state + 0xc, timer);
    uint32 parent = r_u32(object + 0x2c);
    uint32 matrices = r_u32(parent + 0x30);
    if (matrices != 0)
    {
        uint32 index = r_u32(object + 0x104);
        uint32 component = r_u16(matrices + (index << 5) + 0x14);
        parent = r_u32(object + 0x2c);
        w_u16(object + 0x58, component);
        index = r_u32(object + 0x104);
        matrices = r_u32(parent + 0x30);
        component = r_u16(matrices + (index << 5) + 0x18);
        parent = r_u32(object + 0x2c);
        w_u16(object + 0x5a, component);
        index = r_u32(object + 0x104);
        matrices = r_u32(parent + 0x30);
        w_u16(object + 0x5c, r_u16(matrices + (index << 5) + 0x1c));
    }
    timer = r_u32(state + 0xc);
    if ((sint32)timer < 32)
    {
        uint32 scale = timer << 7;
        w_u16(object + 0x68, scale);
        w_u16(object + 0x6a, scale);
        w_u16(object + 0x6c, scale);
    }
    bool shrink_cover = false;
    if (r_s32(state + 0xc) >= 71)
    {
        parent = r_u32(object + 0x2c);
        sint32 parent_scale = r_s16(parent + 0x6c);
        uint32 scale = r_u16(parent + 0x6c);
        if (parent_scale < 201)
            shrink_cover = true;
        else
            w_u16(parent + 0x6c, scale - 200);
    }
    if (!shrink_cover)
    {
        parent = r_u32(object + 0x2c);
        if (r_s16(parent + 0x6c) >= 201)
            return;
    }
    sint32 cover_scale = r_s16(object + 0x6c);
    uint32 scale = r_u16(object + 0x6c);
    if (cover_scale >= 129)
        w_u16(object + 0x6c, scale - 128);
    parent = r_u32(object + 0x2c);
    if (r_s16(parent + 0x6c) >= 201 || r_s16(object + 0x6c) >= 129)
        return;
    uint32 flags = r_u32(object + 0x10);
    parent = r_u32(object + 0x2c);
    w_u32(object + 0x10, flags & 0xfffffbff);
    flags = r_u32(parent + 0x10);
    w_u32(parent + 0x10, flags & 0xfffffbff);
    flags = r_u32(object + 0x10);
    parent = r_u32(object + 0x2c);
    w_u32(object + 0x10, flags | 0x10);
    flags = r_u32(parent + 0x10);
    w_u32(parent + 0x10, flags | 0x10);
    flags = r_u32(object + 0x10);
    parent = r_u32(object + 0x2c);
    w_u32(object + 0x10, flags | 0x20);
    flags = r_u32(parent + 0x10);
    w_u32(parent + 0x10, flags | 0x20);
    parent = r_u32(object + 0x2c);
    G3Function800193F8(0x40000, parent, frame);
    parent = r_u32(object + 0x2c);
    uint32 intro = r_u32(parent + 0x20);
    if (intro != 0 && (level_resources.Placement(intro).flags & 4) != 0)
        SpawnCounterEffect(parent, frame);
}

uint32 G3CoverRender(uint32 scene, uint32 object, uint32 vertices, uint32 packets, uint32 incoming_order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000031c, "G3L_54");
    uint32 frame = guest_stack - 0x50;
    uint32 parent = r_u32(object + 0x2c);
    uint32 matrices = r_u32(parent + 0x30);
    uint32 order_table = incoming_order_table;
    uint32 state = object + 0x104;
    if (matrices == 0)
        return 0;
    if (r_u32(object + 0x30) == 0)
        return 0;
    uint32 resource = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    sint32 original_time = r_s16(object + 0x9e);
    uint32 models = level_resources.Resource(resource)->models;
    uint32 lookup = models + ((uint32)model_index << 2);
    uint32 component = r_u16(object + 0x58);
    uint32 model = r_u32(lookup);
    uint16 saved_position[3];
    saved_position[0] = (uint16)component;
    saved_position[1] = r_u16(object + 0x5a);
    saved_position[2] = r_u16(object + 0x5c);
    uint32 index = r_u32(object + 0x104);
    uint32 last = r_u32(state + 4);
    while ((sint32)index <= (sint32)last)
    {
        uint32 time = r_u16(object + 0x9e) + 1;
        w_u16(object + 0x9e, time);
        uint32 sequence = level_resources.Model(model).texture_animation;
        AnimateModelTextures(sequence, (uint32)(sint32)(sint16)time, 0, 0);
        parent = r_u32(object + 0x2c);
        uint32 offset = index << 5;
        matrices = r_u32(parent + 0x30);
        parent = r_u32(object + 0x2c);
        component = r_u16(matrices + offset + 0x14);
        w_u16(object + 0x58, component);
        matrices = r_u32(parent + 0x30);
        component = r_u16(matrices + offset + 0x18);
        w_u16(object + 0x5a, component);
        matrices = r_u32(parent + 0x30);
        component = r_u16(matrices + offset + 0x1c);
        uint32 output = r_u32(object + 0x30);
        sint32 x = r_s16(object + 0x58);
        w_u16(object + 0x5c, component);
        w_u32(output + 0x14, (uint32)x);
        output = r_u32(object + 0x30);
        w_u32(output + 0x18, (uint32)r_s16(object + 0x5a));
        output = r_u32(object + 0x30);
        w_u32(output + 0x1c, (uint32)r_s16(object + 0x5c));
        G3Function80033BA8(object, (const uint8 *)psx_addr(scene, 32), vertices, packets, order_table, 0, 0, frame);
        uint32 step = r_u32(state + 8);
        last = r_u32(state + 4);
        index += step;
    }
    w_u16(object + 0x9e, (uint32)original_time);
    uint32 sequence = level_resources.Model(model).texture_animation;
    AnimateModelTextures(sequence, (uint32)original_time, 0, 0);
    w_u16(object + 0x58, saved_position[0]);
    w_u16(object + 0x5a, saved_position[1]);
    w_u16(object + 0x5c, saved_position[2]);
    return 0;
}

uint32 G3CowboyEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_10");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3CowboyInitialize(object, frame);
        return 1;
    case 2:
        G3CowboyUpdate(object, game, frame);
        return 1;
    case 3:
        G3CowboyCollide(object, game, frame);
        return 1;
    case 5:
    {
        uint32 data = r_u32(payload + 0x1c);
        if (data != 0)
            w_u16(data + 0x16, 0);
        return 1;
    }
    case 8:
    case 0x7e4:
    {
        uint32 mode = r_u32(object + 0x150);
        if (mode == 0 || mode == 7 || mode == 6)
            return 1;
        uint32 state = object + 0x104;
        uint32 health = r_u16(state + 0x30) - 1;
        uint32 resource = r_u32(object + 0x1c);
        uint32 config = r_u32(resource + 0x1c);
        if ((sint16)health > 0)
        {
            w_u32(object + 0x150, 7);
            w_u16(object + 0x6e, 0);
            w_u16(object + 0x5e, 0);
            uint32 persisted = r_u32(state + 0x34);
            w_u16(state + 0x30, health);
            if (persisted != 0)
                w_u16(persisted, health);
            uint32 cooldown = r_u16(config + 0x1e);
            w_u16(state + 0x28, cooldown);
        }
        else
        {
            uint32 selector = (uint32)r_s16(config + 0x26);
            uint32 range = (uint32)r_s16(config + 0x28);
            G3Function80038798(object, selector, range, frame);
        }
        return 1;
    }
    default:
        return 0;
    }
}

void G3CowboyInitialize(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000014c, "G3L_10");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = r_u32(object + 0x1c);
    uint32 custom = r_u32(object + 0x28);
    uint32 x = r_u16(object + 0x58);
    uint32 config = r_u32(resource + 0x1c);
    uint32 state = object + 0x104;
    w_u16(state + 0xc, x);
    uint32 y = r_u16(object + 0x5a);
    w_u16(state + 0xe, y);
    uint32 z = r_u16(object + 0x5c);
    w_u16(state + 0x10, z);
    uint32 parameters = custom == 0 ? config + 0x2a : custom;
    uint32 radius = (uint32)r_s16(parameters);
    w_u32(state, radius * radius);
    radius = (uint32)r_s16(parameters + 2);
    w_u32(state + 4, radius * radius);
    uint32 origins[3] = { x, y, z };
    for (uint32 index = 0; index != 9; ++index)
    {
        uint32 offset = r_u16(parameters + 4 + index * 2);
        w_u16(state + 0x12 + index * 2, origins[index % 3] + offset);
    }
    if (custom != 0)
    {
        sint32 health = r_s16(custom + 0x16);
        uint32 health_half = r_u16(custom + 0x16);
        if (health != 0)
            w_u16(state + 0x30, health_half);
        else
        {
            health_half = r_u16(config + 0x20);
            w_u16(state + 0x30, health_half);
        }
        w_u32(state + 0x34, custom + 0x16);
    }
    else
    {
        uint32 health = r_u16(config + 0x20);
        w_u32(state + 0x34, 0);
        w_u16(state + 0x30, health);
    }
    if (r_s16(config + 0x40) == 0)
    {
        sint32 turn = (sint32)((uint32)r_s16(config) << 12);
        sint32 threshold = (sint32)((uint32)r_s16(config + 2) << 12);
        sint32 projectile_angle = (sint32)((uint32)r_s16(config + 0x1a) << 12);
        sint32 rotation = (sint32)((uint32)r_s16(config + 0x22) << 12);
        w_u16(config + 0x40, 1);
        w_u16(config, (uint32)(turn / 21600));
        sint32 scale = (sint32)((uint32)r_s16(config + 0x24) << 12);
        w_u16(config + 2, (uint32)(threshold / 21600));
        w_u16(config + 0x1a, (uint32)(projectile_angle / 360));
        w_u16(config + 0x22, (uint32)(rotation / 21600));
        w_u16(config + 0x24, (uint32)(scale / 1000));
    }
    uint32 flags = r_u32(object + 0x10);
    uint32 yaw = (uint32)r_s16(object + 0x64);
    w_u32(object + 0x150, 0);
    w_u32(object + 0x10, flags | 0x800);
    w_u32(state + 8, yaw);
    uint32 random = game_random.Next();
    w_u16(state + 0x26, 0);
    w_u16(state + 0x28, 0);
    w_u16(state + 0x24, (uint32)((sint64)(sint32)random % 3));
    uint32 projectile_resource = G3FindLevelResourceByNativeName((const uint8 *)"cowball_");
    w_u32(state + 0x2c, projectile_resource);
    if (projectile_resource == 0)
        G3Function80038798(object, 0, 0, frame);
}

void G3CowboyShoot(uint32 object, uint32 game, uint32 offset, uint32 bone, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004a0, "G3L_10");
    uint32 frame = guest_stack - 0x38;
    uint32 resource = r_u32(object + 0x1c);
    uint32 projectile_resource = r_u32(object + 0x130);
    uint32 config = r_u32(resource + 0x1c);
    uint32 projectile = G3SpawnResourceObject(object, projectile_resource, frame);
    if (projectile == 0)
        return;
    uint32 heading = (uint32)r_s16(object + 0x64) - 0x400;
    uint32 heading_sine = G3Function8005B590(heading);
    uint32 heading_cosine = G3Function8005B470(heading);
    uint32 matrix = r_u32(object + 0x30);
    uint32 x = (uint32)r_s16(offset);
    matrix += (uint32)(sint32)(sint16)bone << 5;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        if (axis != 0)
            x = (uint32)r_s16(offset);
        uint32 a = (uint32)r_s16(matrix + axis * 6);
        uint32 product_x = x * a;
        uint32 y = (uint32)r_s16(offset + 2);
        uint32 b = (uint32)r_s16(matrix + axis * 6 + 2);
        uint32 product_y = y * b;
        uint32 z = (uint32)r_s16(offset + 4);
        uint32 c = (uint32)r_s16(matrix + axis * 6 + 4);
        uint32 product_z = z * c;
        uint32 position = (uint32)((sint32)product_x >> 12) + (uint32)((sint32)product_y >> 12) + (uint32)((sint32)product_z >> 12);
        w_u16(projectile + 0x58 + axis * 2, position);
    }
    for (uint32 axis = 0; axis != 2; ++axis)
    {
        uint32 position = r_u16(projectile + 0x58 + axis * 2);
        uint32 translation = r_u16(matrix + 0x14 + axis * 4);
        w_u16(projectile + 0x58 + axis * 2, position + translation);
    }
    uint32 position = r_u16(projectile + 0x5c);
    uint32 translation = r_u16(matrix + 0x1c);
    w_u16(projectile + 0x62, 0);
    w_u16(projectile + 0x60, 0);
    w_u16(projectile + 0x5c, position + translation);
    uint32 yaw = r_u16(object + 0x64);
    w_u16(projectile + 0x64, yaw);
    uint32 speed = (uint32)r_s16(config + 0x18);
    uint32 product = speed * heading_cosine;
    w_u16(frame + 0x10, (uint32)((sint32)product >> 12));
    speed = (uint32)r_s16(config + 0x18);
    product = speed * heading_sine;
    w_u16(frame + 0x12, (uint32)((sint32)product >> 12));
    uint32 pitch = (uint32)r_s16(config + 0x1a);
    uint32 pitch_cosine = G3Function8005B470(pitch);
    pitch = (uint32)r_s16(config + 0x1a);
    uint32 pitch_sine = G3Function8005B590(pitch);
    uint32 vx = (uint32)r_s16(frame + 0x10);
    uint32 product_x = vx * pitch_cosine;
    uint32 vy = (uint32)r_s16(frame + 0x12);
    uint32 product_y = vy * pitch_cosine;
    w_u16(frame + 0x10, (uint32)((sint32)product_x >> 12));
    w_u16(frame + 0x12, (uint32)((sint32)product_y >> 12));
    speed = (uint32)r_s16(config + 0x18);
    product = speed * pitch_sine;
    w_u16(frame + 0x14, 0u - (uint32)((sint32)product >> 12));
    uint32 callback = r_u32(projectile + 0xec);
    if (callback != 0)
        G3DispatchStateEvent(callback, projectile, game, 0x7d9, frame + 0x10, frame);
}

void G3CowboyCollide(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000da4, "G3L_10");
    uint32 frame = guest_stack - 0x38;
    uint32 state = object + 0x104;
    uint32 contact = r_u32(object + 0xb0);
    uint32 resource = r_u32(object + 0x1c);
    uint32 player = r_u32(game + 0x50);
    uint32 config = r_u32(resource + 0x1c);
    G3Function8003C548(contact, frame + 0x10, frame + 0x11);
    if (r_u32(contact + 0x14) != player)
        return;
    uint32 kind = r_u8(frame + 0x11);
    if (kind == 9 || kind - 3 < 3)
    {
        uint32 mode = r_u32(object + 0x150);
        if (mode != 0 && mode != 6 && r_s16(state + 0x26) != 0)
        {
            G3Function80074044(object, game, frame);
            return;
        }
    }
    kind = r_u8(frame + 0x11);
    if (kind - 6 >= 4)
        return;
    uint32 mode = r_u32(object + 0x150);
    if (mode == 0 || mode == 7 || mode == 6)
        return;
    if ((r_u32(player + 0x154) & 0xa0) != 0)
        return;
    uint32 health = r_u16(state + 0x30) - 1;
    if ((sint16)health > 0)
    {
        w_u32(object + 0x150, 7);
        w_u16(object + 0x6e, 0);
        w_u16(object + 0x5e, 0);
        uint32 persisted_health = r_u32(state + 0x34);
        w_u16(state + 0x30, health);
        if (persisted_health != 0)
            w_u16(persisted_health, health);
        uint32 cooldown = r_u16(config + 0x1e);
        w_u16(state + 0x28, cooldown);
    }
    else
    {
        uint32 selector = (uint32)r_s16(config + 0x26);
        uint32 random_range = (uint32)r_s16(config + 0x28);
        G3Function80038798(object, selector, random_range, frame);
    }
}

void G3CowboyUpdate(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000744, "G3L_10");
    uint32 frame = guest_stack - 0x30;
    uint32 player = r_u32(game + 0x50);
    uint32 mode = r_u32(object + 0x150);
    uint32 player_position = player + 0x58;
    uint32 resource = r_u32(object + 0x1c);
    uint32 config = r_u32(resource + 0x1c);
    uint32 state = object + 0x104;
    if (mode >= 8)
        return;
    switch (mode)
    {
    case 0:
    {
        {
            uint32 source = state + 0xc;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << lane) & 15);
            uint32 keep = lane == 0 ? 0 : 0xffffffff << ((4 - lane) * 8);
            uint32 position = ((high << ((3 - high_lane) * 8)) & keep) | (low >> (lane * 8));
            uint32 z = (uint32)r_s16(source + 4);
            uint32 destination = object + 0x58;
            high_address = destination + 3;
            high_lane = high_address & 3;
            lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, position >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, position << (lane * 8), (15u << lane) & 15);
            w_u16(object + 0x5c, z);
        }
        uint32 hidden_z = r_u16(object + 0x5c);
        w_u16(object + 0x5c, hidden_z - 1000);
        sint32 timer = r_s16(state + 0x28);
        uint32 timer_half = r_u16(state + 0x28);
        if (timer > 0)
        {
            --timer_half;
            w_u16(state + 0x28, timer_half);
            if ((timer_half & 0xffff) != 0)
                return;
        }
        uint32 distance = 0;
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 origin = r_u16(state + 0xc + axis * 2);
            uint32 coordinate = r_u16(player_position + axis * 2);
            uint32 delta = origin - coordinate;
            uint32 signed_delta = (uint32)(sint32)(sint16)delta;
            distance += signed_delta * signed_delta;
            w_u16(frame + 0x10 + axis * 2, delta);
        }
        uint32 radius = r_u32(state);
        if ((sint32)radius < (sint32)distance)
            return;
        w_u32(object + 0x150, 1);
        uint32 flags = r_u32(object + 0x10);
        w_u16(object + 0x6e, 0);
        w_u16(object + 0x5e, 0);
        w_u32(object + 0x10, flags & 0xfffff7ff);
        uint32 selected = (uint32)r_s16(state + 0x24);
        uint32 source = state + selected * 6 + 0x12;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << lane) & 15);
        uint32 keep = lane == 0 ? 0 : 0xffffffff << ((4 - lane) * 8);
        uint32 position = ((high << ((3 - high_lane) * 8)) & keep) | (low >> (lane * 8));
        uint32 z = (uint32)r_s16(source + 4);
        uint32 destination = object + 0x58;
        high_address = destination + 3;
        high_lane = high_address & 3;
        lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, position >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, position << (lane * 8), (15u << lane) & 15);
        w_u16(object + 0x5c, z);
        w_u16(object + 0x6c, 0);
        w_u16(object + 0x6a, 0);
        w_u16(object + 0x68, 0);
        return;
    }
    case 1:
    {
        G3Function80029F0C(object, 0xffffffff, frame);
        uint32 scale = r_u16(object + 0x68);
        uint32 speed = r_u16(config + 0x24);
        scale += speed;
        w_u16(object + 0x68, scale);
        if ((sint16)scale >= 0x1000)
        {
            w_u16(object + 0x6c, 0x1000);
            w_u16(object + 0x6a, 0x1000);
            w_u16(object + 0x68, 0x1000);
            w_u16(state + 0x26, 0);
            w_u32(object + 0x150, 2);
            w_u16(object + 0x6e, 0);
            w_u16(object + 0x5e, 0);
            return;
        }
        scale = r_u16(object + 0x6a);
        speed = r_u16(config + 0x24);
        w_u16(object + 0x6a, scale + speed);
        scale = r_u16(object + 0x6c);
        speed = r_u16(config + 0x24);
        w_u16(object + 0x6c, scale + speed);
        uint32 yaw = r_u16(object + 0x64);
        uint32 rotation = r_u16(config + 0x22);
        w_u16(object + 0x64, yaw + rotation);
        return;
    }
    case 2:
    {
        uint32 distance = 0;
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 coordinate = r_u16(player_position + axis * 2);
            uint32 origin = r_u16(state + 0xc + axis * 2);
            uint32 delta = coordinate - origin;
            uint32 signed_delta = (uint32)(sint32)(sint16)delta;
            distance += signed_delta * signed_delta;
            w_u16(frame + 0x10 + axis * 2, delta);
        }
        uint32 radius = r_u32(state + 4);
        if ((sint32)distance >= (sint32)radius)
        {
            w_u32(object + 0x150, 5);
            w_u16(object + 0x6e, 4);
            w_u16(object + 0x5e, 0);
            return;
        }
        G3Function80029F0C(object, 0xffffffff, frame);
        uint32 player_x = r_u16(player_position);
        uint32 object_x = r_u16(object + 0x58);
        uint32 delta_x = player_x - object_x;
        w_u16(frame + 0x10, delta_x);
        uint32 player_y = r_u16(player_position + 2);
        uint32 object_y = r_u16(object + 0x5a);
        uint32 delta_y = player_y - object_y;
        w_u16(frame + 0x12, delta_y);
        uint32 player_z = r_u16(player_position + 4);
        uint32 object_z = r_u16(object + 0x5c);
        w_u16(frame + 0x14, player_z - object_z);
        uint32 angle = G3AngleFromXY((uint32)(sint32)(sint16)delta_y, (uint32)(sint32)(sint16)delta_x);
        uint32 yaw = (uint32)r_s16(object + 0x64);
        sint32 difference = (sint16)G3Function80038B48(yaw, (uint32)(sint32)(sint16)(angle + 0x400));
        if (difference < 0)
        {
            sint32 threshold = r_s16(config + 2);
            if (difference < -threshold)
            {
                yaw = r_u16(object + 0x64);
                uint32 speed = r_u16(config);
                w_u16(object + 0x64, yaw - speed);
                return;
            }
        }
        else
        {
            sint32 threshold = r_s16(config + 2);
            if (threshold < difference)
            {
                yaw = r_u16(object + 0x64);
                uint32 speed = r_u16(config);
                w_u16(object + 0x64, yaw + speed);
                return;
            }
        }
        sint32 timer = r_s16(state + 0x28);
        uint32 timer_half = r_u16(state + 0x28);
        bool attack = timer <= 0;
        if (!attack)
        {
            --timer_half;
            w_u16(state + 0x28, timer_half);
            attack = (timer_half & 0xffff) == 0;
        }
        if (attack)
        {
            if (r_s16(state + 0x26) == 0)
            {
                w_u32(object + 0x150, 3);
                w_u16(object + 0x6e, 1);
                w_u16(object + 0x5e, 0);
            }
            else
            {
                w_u32(object + 0x150, 4);
                w_u16(object + 0x6e, 2);
                w_u16(object + 0x5e, 0);
                w_u16(state + 0x2a, 0);
            }
        }
        yaw = r_u16(object + 0x64);
        w_u16(object + 0x64, yaw + (uint32)difference);
        return;
    }
    case 3:
    {
        uint32 flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags & ~0x10u);
        G3Function80029F0C(object, 0xffffffff, frame);
        if ((r_u32(object + 0x14) & 0x10) != 0)
        {
            w_u32(object + 0x150, 4);
            w_u16(object + 0x6e, 2);
            w_u16(object + 0x5e, 0);
            w_u16(state + 0x2a, 0);
            w_u16(state + 0x26, 1);
        }
        return;
    }
    case 4:
    {
        uint32 flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags & ~0x10u);
        G3Function80029F0C(object, 0xffffffff, frame);
        uint32 fired = r_u16(state + 0x2a);
        bool first_shot = false;
        if ((fired & 1) == 0)
        {
            sint32 animation_frame = r_s16(object + 0x5e);
            sint32 fire_frame = r_s16(config + 4);
            if (animation_frame == fire_frame)
            {
                uint32 bone = (uint32)r_s16(config + 6);
                G3CowboyShoot(object, game, config + 8, bone, frame);
                fired = r_u16(state + 0x2a);
                w_u16(state + 0x2a, fired | 1);
                first_shot = true;
            }
        }
        if (!first_shot)
        {
            fired = r_u16(state + 0x2a);
            if ((fired & 2) == 0)
            {
                sint32 animation_frame = r_s16(object + 0x5e);
                sint32 fire_frame = r_s16(config + 0xe);
                if (animation_frame == fire_frame)
                {
                    uint32 bone = (uint32)r_s16(config + 0x10);
                    G3CowboyShoot(object, game, config + 0x12, bone, frame);
                    fired = r_u16(state + 0x2a);
                    w_u16(state + 0x2a, fired | 2);
                }
            }
        }
        if ((r_u32(object + 0x14) & 0x10) != 0)
        {
            uint32 timer = r_u16(config + 0x1c);
            w_u16(state + 0x28, timer);
            w_u32(object + 0x150, 2);
            w_u16(object + 0x6e, 3);
            w_u16(object + 0x5e, 0);
        }
        return;
    }
    case 5:
    {
        uint32 flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags & ~0x10u);
        G3Function80029F0C(object, 0xffffffff, frame);
        if ((r_u32(object + 0x14) & 0x10) != 0)
        {
            w_u32(object + 0x150, 6);
            w_u16(object + 0x6e, 0);
            w_u16(object + 0x5e, 0);
            w_u16(state + 0x26, 0);
        }
        return;
    }
    case 6:
    {
        uint32 scale = r_u16(object + 0x68);
        uint32 speed = r_u16(config + 0x24);
        scale -= speed;
        w_u16(object + 0x68, scale);
        if ((sint16)scale <= 0)
        {
            uint32 flags = r_u32(object + 0x10);
            w_u32(object + 0x150, 0);
            w_u32(object + 0x10, flags | 0x800);
            uint32 random = game_random.Next();
            uint32 selected = r_u16(state + 0x24);
            selected += 1 + (random & 1);
            w_u16(state + 0x24, selected);
            if ((sint16)selected >= 3)
                w_u16(state + 0x24, selected - 3);
            return;
        }
        scale = r_u16(object + 0x6a);
        speed = r_u16(config + 0x24);
        w_u16(object + 0x6a, scale - speed);
        scale = r_u16(object + 0x6c);
        speed = r_u16(config + 0x24);
        w_u16(object + 0x6c, scale - speed);
        uint32 yaw = r_u16(object + 0x64);
        uint32 rotation = r_u16(config + 0x22);
        w_u16(object + 0x64, yaw - rotation);
        return;
    }
    case 7:
        w_u32(object + 0x150, 6);
        return;
    default:
        return;
    }
}
