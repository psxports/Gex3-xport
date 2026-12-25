#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 AdvanceEffectMotion(uint32 effect)
{
    FUNCTION_MARKER(0x80044b60, "SLUS_008.06");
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
    w_u16(effect + 0x50, velocity_z + acceleration_z);
    uint32 y = r_u16(effect + 0x1e);
    velocity_y = r_u16(effect + 0x4e);
    w_u16(effect + 0x1c, x + velocity_x);
    uint32 z = r_u16(effect + 0x20);
    velocity_z = r_u16(effect + 0x50);
    uint32 result = y + velocity_y;
    w_u16(effect + 0x1e, result);
    w_u16(effect + 0x20, z + velocity_z);
    return result;
}

uint32 SpawnParticle(uint32 descriptor, uint32 data, const uint16 position[3], const uint16 *velocity, const G3EffectSpawnArguments &arguments, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004257c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    G3EffectSpawnArguments forwarded = arguments;
    forwarded.storage = 0;
    forwarded.lifetime = (uint32)(sint32)(sint16)arguments.lifetime;
    return SpawnParticleWithStorage(descriptor, data, position, velocity, forwarded, frame);
}

uint32 SpawnParticleWithStorage(uint32 owner, uint32 data, const uint16 position[3], const uint16 *velocity, const G3EffectSpawnArguments &arguments, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004242c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 storage = arguments.storage;
    uint32 pool = arguments.pool;
    G3NativeEffectInitializer initializer = arguments.initializer;
    uint32 callback = arguments.callback;
    uint32 lifetime = arguments.lifetime;
    uint32 resource = r_u32(owner + 8);
    if (storage == 0)
    {
        storage = AllocateEffectTransform(pool);
        if (storage == 0)
            return 0;
    }
    uint32 effect = AllocateEffect(pool);
    if (effect == 0)
        return 0;
    G3EffectInitializeArguments initialize = {data, resource, position, velocity, arguments.acceleration, pool, (uint32)(sint32)(sint16)lifetime};
    if (initializer != 0)
        initializer(effect, callback, storage, 0, initialize, frame);
    else
        InitializeTriangleParticle(effect, callback, storage, 0, initialize, frame);
    InsertListNodeAfter(pool + 0x11c10, effect);
    return effect;
}

uint32 InitializeQuadParticle(uint32 effect, uint32 callback, uint32 storage, uint32, const G3EffectInitializeArguments &arguments, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044bc4, "SLUS_008.06");
    uint32 vertices = arguments.vertices;
    uint32 data = arguments.data;
    const uint16 *position = arguments.position;
    const uint16 *velocity = arguments.velocity;
    const uint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    SetIdentityRotation((uint8 *)psx_addr(storage + 0xc, 18));
    uint32 coordinate = position[0];
    uint32 flags = r_u32(effect + 0xc);
    w_u16(effect + 0x1c, coordinate);
    w_u16(effect + 0x1e, position[1]);
    w_u16(effect + 0x20, position[2]);
    for (uint32 vertex = 0; vertex < 3; ++vertex)
    {
        uint32 source = vertices + (vertex == 2 ? 0x18 : vertex * 8);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            w_u16(effect + 0x24 + vertex * 8 + axis * 2, r_u16(source + axis * 2));
        }
    }
    w_u16(effect + 0x3c, r_u16(vertices + 0x10));
    w_u16(effect + 0x3e, r_u16(vertices + 0x12));
    coordinate = r_u16(vertices + 0x14);
    w_u32(effect + 0xc, flags | 8);
    w_u16(effect + 0x40, coordinate);
    uint32 color;
    if ((r_u8(data + 7) & 2) != 0)
    {
        w_u32(effect + 0xc, flags | 9);
        uint32 texture = r_u32(data + 8);
        w_u32(effect + 8, texture);
        color = (r_u32(texture + 0xc) & 0x03ffffffu) | 0x2c000000u;
    }
    else
    {
        w_u32(effect + 0xc, (flags | 8) & 0xfffffffeu);
        color = (r_u32(data + 8) & 0x03ffffffu) | 0x28000000u;
    }
    w_u32(effect + 0x18, color);
    w_u32(effect + 0x10, callback != 0 ? callback : 0x8004197c);
    w_u32(effect + 0x14, storage);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = velocity != 0 ? velocity[axis] : 0;
        w_u16(effect + 0x4c + axis * 2, value);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = acceleration != 0 ? acceleration[axis] : 0;
        w_u16(effect + 0x52 + axis * 2, value);
    }
    flags = r_u32(effect + 0xc);
    uint32 result = flags | 0x4000;
    w_u16(effect + 0x22, lifetime);
    w_u32(effect + 0xc, result);
    return result;
}

uint32 InitializeTriangleParticle(uint32 effect, uint32 callback, uint32 storage, uint32, const G3EffectInitializeArguments &arguments, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80042230, "SLUS_008.06");
    const uint16 *position = arguments.position;
    uint32 data = arguments.data;
    uint32 x = position[0];
    uint32 first_index = r_u16(data);
    uint32 second_index = r_u16(data + 2);
    uint32 third_index = r_u16(data + 4);
    w_u16(effect + 0x1c, x);
    w_u16(effect + 0x1e, position[1]);
    w_u16(effect + 0x20, position[2]);
    uint32 table = arguments.vertices;
    uint32 first = table + (first_index << 3);
    w_u16(effect + 0x24, r_u16(first));
    w_u16(effect + 0x26, r_u16(first + 2));
    w_u16(effect + 0x28, r_u16(first + 4));
    uint32 second = table + (second_index << 3);
    w_u16(effect + 0x2c, r_u16(second));
    w_u16(effect + 0x2e, r_u16(second + 2));
    w_u16(effect + 0x30, r_u16(second + 4));
    uint32 third = table + (third_index << 3);
    w_u16(effect + 0x34, r_u16(third));
    w_u16(effect + 0x36, r_u16(third + 2));
    w_u16(effect + 0x38, r_u16(third + 4));
    uint32 attributes = r_u8(data + 7);
    const uint16 *velocity = arguments.velocity;
    const uint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    uint32 color;
    if ((attributes & 2) != 0)
    {
        w_u32(effect + 0xc, r_u32(effect + 0xc) | 1);
        uint32 texture = r_u32(data + 8);
        w_u32(effect + 8, texture);
        color = (r_u32(texture + 0xc) & 0x03ffffffu) | 0x24000000u;
    }
    else
    {
        w_u32(effect + 0xc, r_u32(effect + 0xc) & 0xfffffffeu);
        color = (r_u32(data + 8) & 0x03ffffffu) | 0x20000000u;
    }
    w_u32(effect + 0x18, color);
    w_u32(effect + 0x10, callback != 0 ? callback : 0x80041de0);
    w_u32(effect + 0x14, storage);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = velocity != 0 ? velocity[axis] : 0;
        w_u16(effect + 0x4c + axis * 2, value);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = acceleration != 0 ? acceleration[axis] : 0;
        w_u16(effect + 0x52 + axis * 2, value);
    }
    uint32 game = game_progress.game_root_address;
    uint32 transform = r_u32(game + 0x4c);
    uint32 result = BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
    w_u16(effect + 0x22, lifetime);
    return result;
}

void SpawnTransitionParticles(uint32 resource, uint32 game, uint32 count, uint32 vertical_range, const uint16 center[3], uint32 horizontal_range, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800258D0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x78;
    uint32 context = AllocateEffectTransform(resource);
    uint32 descriptor = game == G3LevelBindings::root ? game_progress.level_bindings.transition_resource : r_u32(game + 0x68b8);
    if (descriptor == 0 || context == 0 || (sint32)count <= 0)
        return;
    uint32 diameter = vertical_range << 1;
    uint32 index = 0;
    do
    {
        uint32 random = game_random.Next();
        uint32 horizontal_diameter = horizontal_range << 1;
        uint32 remainder = horizontal_diameter == 0 ? random : (uint32)((sint32)random % (sint32)horizontal_diameter);
        uint32 height_offset = remainder - horizontal_range;
        uint32 displacement[3];
        uint32 magnitude;
        do
        {
            for (uint32 component = 0; component != 3; ++component)
            {
                random = game_random.Next();
                remainder = diameter == 0 ? random : (uint32)((sint32)random % (sint32)diameter);
                displacement[component] = remainder - vertical_range;
            }
            magnitude = ApproximateDisplacementLength(displacement);
        } while (magnitude == 0);
        uint32 x = displacement[0];
        uint32 y = displacement[1];
        uint32 z = displacement[2];
        uint32 numerators[8];
        numerators[0] = (0u - x) << 9;
        numerators[1] = (0u - y) << 9;
        numerators[2] = (0u - z) << 9;
        numerators[3] = ((0u - y) * 5) << 10;
        numerators[4] = (x * 5) << 10;
        numerators[5] = x * vertical_range;
        numerators[6] = y * vertical_range;
        numerators[7] = z * vertical_range;
        uint32 quotients[8];
        for (uint32 component = 0; component != 8; ++component)
        {
            uint32 numerator = numerators[component];
            quotients[component] = numerator == 0x80000000 && magnitude == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)magnitude);
        }
        const uint16 velocity[3] = {(uint16)quotients[3], (uint16)quotients[4], 0};
        const uint16 acceleration[3] = {(uint16)quotients[0], (uint16)quotients[1], (uint16)quotients[2]};
        uint16 particle_position[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            particle_position[axis] = (uint16)(center[axis] + (uint16)quotients[axis + 5]);
        }
        descriptor = game == G3LevelBindings::root ? game_progress.level_bindings.transition_resource : r_u32(game + 0x68b8);
        uint32 table = level_resources.Resource(descriptor)->models;
        uint32 effect_resource = game_progress.effect_pool_address;
        uint32 owner = r_u32(table);
        G3EffectSpawnArguments arguments = {acceleration, effect_resource, InitializeQuadParticle, 0x80025644, context, 30};
        uint32 data = r_u32(owner + 0x14);
        uint32 effect = SpawnParticleWithStorage(owner, data, particle_position, velocity, arguments, frame);
        if (effect != 0)
        {
            w_u16(effect + 0x44, center[0]);
            w_u16(effect + 0x46, center[1]);
            w_u16(effect + 0x48, center[2] + height_offset);
        }
        ++index;
    } while ((sint32)index < (sint32)count);
}

uint32 UpdateTransitionParticle(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80025644, "SLUS_008.06");
    sint32 lifetime = r_s16(effect + 0x22);
    uint32 lifetime_bits = r_u16(effect + 0x22);
    if (lifetime > 0)
    {
        w_u16(effect + 0x22, lifetime_bits - 1);
        lifetime = r_s16(effect + 0x22);
    }
    if (lifetime == 0)
        return ReleaseEffect(effect, pool);
    uint32 displacement[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 position = r_s16(effect + 0x1c + axis * 2);
        sint32 center = r_s16(effect + 0x44 + axis * 2);
        displacement[axis] = (uint32)(position - center);
    }
    uint32 length = ApproximateDisplacementLength(displacement);
    if (length != 0)
    {
        uint32 x = displacement[0];
        uint32 numerator = (0 - x) << 9;
        uint32 correction_x = (uint32)((sint64)(sint32)numerator / (sint32)length);
        uint32 y = displacement[1];
        numerator = (0 - y) << 9;
        uint32 correction_y = (uint32)((sint64)(sint32)numerator / (sint32)length);
        uint32 velocity = r_u16(effect + 0x4c);
        w_u16(effect + 0x4c, velocity + correction_x);
        velocity = r_u16(effect + 0x4e);
        uint32 correction = (uint16)correction_y;
        w_u16(effect + 0x4e, velocity + correction);
        velocity = r_u16(effect + 0x50);
        correction = 0;
        w_u16(effect + 0x50, velocity + correction);
    }
    uint32 velocity_x = r_u16(effect + 0x4c);
    uint32 position = r_u16(effect + 0x1c);
    uint32 velocity_y = r_u16(effect + 0x4e);
    uint32 velocity_z = r_u16(effect + 0x50);
    uint32 step_x = (uint32)((sint32)(velocity_x << 16) >> 24);
    uint32 step_y = (uint32)((sint32)(velocity_y << 16) >> 24);
    uint32 step_z = (uint32)((sint32)(velocity_z << 16) >> 24);
    w_u16(effect + 0x1c, position + step_x);
    position = r_u16(effect + 0x1e);
    sint32 updated_x = r_s16(effect + 0x1c);
    w_u16(effect + 0x1e, position + step_y);
    position = r_u16(effect + 0x20);
    sint32 center_x = r_s16(effect + 0x44);
    uint32 delta_x = (uint32)(updated_x - center_x);
    w_u16(effect + 0x20, position + step_z);
    displacement[0] = delta_x;
    for (uint32 axis = 1; axis < 3; ++axis)
    {
        sint32 coordinate = r_s16(effect + 0x1c + axis * 2);
        sint32 center = r_s16(effect + 0x44 + axis * 2);
        displacement[axis] = (uint32)(coordinate - center);
    }
    length = ApproximateDisplacementLength(displacement);
    if (length != 0)
    {
        uint32 correction[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = displacement[axis];
            uint32 numerator = (component - (component << 4)) << 1;
            correction[axis] = (uint32)((sint64)(sint32)numerator / (sint32)length);
        }
        position = r_u16(effect + 0x1c);
        w_u16(effect + 0x1c, position + correction[0]);
        position = r_u16(effect + 0x1e);
        uint32 half = (uint16)correction[1];
        w_u16(effect + 0x1e, position + half);
        position = r_u16(effect + 0x20);
        half = (uint16)correction[2];
        w_u16(effect + 0x20, position + half);
    }
    if ((r_u32(effect + 0xc) & 4) != 0)
        AdvanceEffectTexture(effect, pool);
    uint32 game = game_progress.game_root_address;
    uint32 output = r_u32(effect + 0x14);
    uint32 transform = r_u32(game + 0x4c);
    return BuildBillboardMatrix((uint8 *)psx_addr(output + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
}
