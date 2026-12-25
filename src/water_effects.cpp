#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static const uint16 droplet_acceleration[3] = {0, 0, 0xfffb};
static const uint16 bubble_acceleration[3] = {0, 0, 1};

static bool BindWaterAnimation(uint32 effect, uint32 parameters, uint32 descriptor)
{
    w_u32(effect + 0x44, parameters);
    if (r_u32(descriptor + 0x1c) != 0)
    {
        uint32 flags = r_u32(effect + 0xc);
        uint32 source = r_u32(effect + 8);
        w_u32(effect + 0xc, flags | 4);
        uint32 first = r_u32(source);
        uint32 second = r_u32(source + 4);
        uint32 third = r_u32(source + 8);
        uint32 fourth = r_u32(source + 0xc);
        w_u32(effect + 0x60, first);
        w_u32(effect + 0x64, second);
        w_u32(effect + 0x68, third);
        w_u32(effect + 0x6c, fourth);
        uint32 script = r_u32(descriptor + 0x1c);
        w_u16(effect + 0x74, 0);
        w_u32(effect + 0x70, script + 4);
        return true;
    }
    return false;
}

static uint32 SpawnWaterParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 surface_height, uint32 parameters, uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045288, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    if (parameters == 0)
        return 0;
    sint32 count = r_s16(parameters + 8);
    sint32 index = (sint32)(sint16)selector;
    if (count - 1 < index)
        return 0;
    uint32 table = r_u32(parameters + 0xc);
    uint32 descriptor = r_u32(table + ((uint32)index << 2));
    uint32 pool = game_progress.effect_pool_address;
    uint32 payload = r_u32(descriptor + 0x14);
    G3EffectSpawnArguments arguments = {acceleration, pool, InitializeQuadParticle, 0x8004512c, 0, (uint32)(sint32)(sint16)surface_height};
    uint32 effect = SpawnParticle(descriptor, payload + 0xc, position, velocity, arguments, frame);
    if (effect == 0)
        return 0;
    BindWaterAnimation(effect, parameters, descriptor);
    return effect;
}

void SpawnWaterRipple(uint32 position, uint32 parameters, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045804, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    if (parameters == 0)
        return;
    sint32 count = r_s16(parameters + 8);
    uint32 table = r_u32(parameters + 0xc);
    uint32 descriptor = r_u32(table + (count >= 2 ? 4 : 0));
    uint32 pool = game_progress.effect_pool_address;
    uint32 payload = r_u32(descriptor + 0x14);
    G3EffectSpawnArguments arguments = {0, pool, InitializeQuadParticle, 0x800456ec, 0, 0xffffffffu};
    uint16 particle_position[3];
    particle_position[0] = r_u16(position);
    particle_position[1] = r_u16(position + 0x2);
    particle_position[2] = r_u16(position + 0x4);
    uint32 effect = SpawnParticle(descriptor, payload, particle_position, 0, arguments, frame);
    if (effect == 0)
        return;
    if (!BindWaterAnimation(effect, parameters, descriptor))
        w_u16(effect + 0x22, 30);
}

uint32 UpdateWaterContact(uint32 object, uint32 parameters, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80072fb0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 state = r_u32(object + 0x24);
    uint32 words[2];
    uint16 velocity[3];
    uint32 result = r_u32(object + 0x18) & 1;
    if (result != 0)
        return result;
    uint32 default_parameters = named_resources.Get(G3ResourceWaterfx);
    bool standard = parameters == default_parameters;
    if (r_u32(object + 0xf8) != 0)
    {
        uint32 count = r_u32(state + 0x220) + 1;
        w_u32(state + 0x220, count);
        uint32 mode = r_u32(object + 0x154);
        if (mode != 0x1000)
        {
            if (mode == 1)
            {
                if ((sint32)count % 5 == 0)
                    SpawnWaterRipple(object + 0xfc, parameters, frame);
                if (standard)
                {
                    uint32 game = game_progress.game_root_address;
                    if ((sint32)(sint16)game_progress.play_mode != 6 && (game_random.Next() & 0x1f) == 0 && G3Function8003F0C8(0x831) == 0)
                    {
                        uint32 random = game_random.Next();
                        w_u32(frame + 0x10, 1500);
                        uint32 pitch = (uint32)(sint32)(sint16)((random & 0x1f) - 15u);
                        G3Function8003E518(object, 0x831, pitch, 20, frame);
                    }
                }
            }
            else
                SpawnWaterRipple(object + 0xfc, parameters, frame);
            mode = r_u32(object + 0x154);
        }
        if (mode != 1 && mode != 0x1000 && standard && (game_random.Next() & 3) == 3)
        {
            sint32 random = (sint32)game_random.Next();
            velocity[0] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[1] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[2] = (uint16)(random % 10 + 20);
            uint32 surface_height = (uint32)r_s16(object + 0x100);
            uint16 particle_position[3];
            particle_position[0] = r_u16(object + 0xfc);
            particle_position[1] = r_u16(object + 0xfe);
            particle_position[2] = (uint16)surface_height;
            SpawnWaterParticle(particle_position, velocity, droplet_acceleration, surface_height, parameters, 2, frame);
        }
    }
    bool departing = false;
    bool entering = false;
    bool captured_zero = false;
    if (r_u32(state + 0x214) != 0)
    {
        if (r_u32(object + 0xf8) == 0)
            departing = true;
        else
            entering = r_u32(state + 0x214) == 0;
    }
    else
    {
        result = r_u32(object + 0xf8);
        if (result == 0)
            captured_zero = true;
        else
            entering = r_u32(state + 0x214) == 0;
    }
    if (departing)
    {
        if (standard)
        {
            for (uint32 particle = 0; particle < 10; ++particle)
            {
                sint32 random = (sint32)game_random.Next();
                velocity[0] = (uint16)(random % 30 - 15);
                random = (sint32)game_random.Next();
                velocity[1] = (uint16)(random % 30 - 15);
                random = (sint32)game_random.Next();
                velocity[2] = (uint16)(random % 10 + 25);
                uint32 surface_height = (uint32)r_s16(state + 0x21c);
                uint16 particle_position[3];
                particle_position[0] = r_u16(state + 0x218);
                particle_position[1] = r_u16(state + 0x21a);
                particle_position[2] = (uint16)surface_height;
                SpawnWaterParticle(particle_position, velocity, droplet_acceleration, surface_height, parameters, 2, frame);
            }
            if (G3Function8003F0C8(0x831) == 0)
            {
                uint32 random = game_random.Next();
                w_u32(frame + 0x10, 2000);
                G3Function8003E518(object, 0x831, (random & 0x1f) + 15, 60, frame);
            }
        }
        audio_state.SetScriptVariable(0x7f, 0);
    }
    else if (entering)
    {
        if (standard)
        {
            for (uint32 particle = 0; particle < 16; ++particle)
            {
                sint32 random = (sint32)game_random.Next();
                velocity[0] = (uint16)(random % 30 - 15);
                random = (sint32)game_random.Next();
                velocity[1] = (uint16)(random % 30 - 15);
                random = (sint32)game_random.Next();
                velocity[2] = (uint16)(random % 15 + 25);
                uint32 surface_height = (uint32)r_s16(object + 0x100);
                uint16 particle_position[3];
                particle_position[0] = r_u16(object + 0xfc);
                particle_position[1] = r_u16(object + 0xfe);
                particle_position[2] = (uint16)surface_height;
                SpawnWaterParticle(particle_position, velocity, droplet_acceleration, surface_height, parameters, 2, frame);
            }
            if (G3Function8003F0C8(0x831) == 0)
            {
                w_u32(frame + 0x10, 2000);
                G3Function8003E518(object, 0x831, 0, 80, frame);
            }
        }
        audio_state.SetScriptVariable(0x7f, 1);
    }
    if (!captured_zero)
        result = r_u32(object + 0xf8);
    w_u32(state + 0x214, result);
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 source = object + 0xfc + word * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffcu, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffcu, (15u << low_lane) & 15);
        words[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 destination = state + 0x218 + word * 4;
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffcu, words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        uint32 low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffcu, words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    return result;
}

static uint32 GrowWaterParticle(uint32 effect)
{
    FUNCTION_MARKER(0x80044e1c, "SLUS_008.06");
    uint32 flags = r_u32(effect + 0xc);
    uint32 offset;
    if ((flags & 0x10000) != 0)
        offset = 0x28;
    else if ((flags & 0x2000) != 0)
        offset = 0x26;
    else
        return flags & 0x2000;
    uint32 result = 0;
    for (uint32 coordinate = 0; coordinate < 2; ++coordinate)
    {
        uint32 address = effect + offset + coordinate * 0x10;
        uint32 value = r_u16(address);
        uint32 step = r_u16(effect + 0x48);
        uint32 sum = value + step;
        w_u16(address, sum);
        sint32 limit = r_s16(effect + 0x4a);
        sint32 advanced = (sint16)sum;
        result = r_u16(effect + 0x4a);
        if (limit < advanced)
            w_u16(address, result);
    }
    return result;
}

uint32 UpdateWaterParticle(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004512c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 game = game_progress.game_root_address;
    uint32 storage = r_u32(effect + 0x14);
    uint32 transform = r_u32(game + 0x4c);
    BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
    sint32 before_height = r_s16(effect + 0x20);
    sint32 before_limit = r_s16(effect + 0x22);
    uint32 before = before_height < before_limit;
    AdvanceEffectMotion(effect);
    sint32 height = r_s16(effect + 0x20);
    sint32 limit = r_s16(effect + 0x22);
    uint32 result = height < limit;
    uint32 reset_height = r_u16(effect + 0x22);
    if (before == result)
        return result;
    uint32 parameters = r_u32(effect + 0x44);
    w_u16(effect + 0x20, reset_height);
    if (parameters != 0)
    {
        uint32 descriptors = r_u32(parameters + 0xc);
        uint32 descriptor = r_u32(descriptors);
        uint32 child_pool = game_progress.effect_pool_address;
        uint32 data = r_u32(descriptor + 0x14);
        G3EffectSpawnArguments arguments = {0, child_pool, InitializeQuadParticle, 0x8004508c, 0, 0};
        uint16 particle_position[3];
        particle_position[0] = r_u16(effect + 0x1c);
        particle_position[1] = r_u16(effect + 0x1e);
        particle_position[2] = r_u16(effect + 0x20);
        uint32 child = SpawnParticle(descriptor, data, particle_position, 0, arguments, frame);
        if (child != 0)
        {
            uint32 random = game_random.Next() & 0xfff;
            w_u16(child + 0x28, random >> 1);
            uint32 flags = r_u32(child + 0xc);
            w_u32(child + 0xc, flags | 0x10000);
            w_u16(child + 0x38, random >> 2);
            w_u16(child + 0x48, (random >> 3) + 1);
            w_u16(child + 0x4a, random * 3);
        }
    }
    return ReleaseEffect(effect, pool);
}

uint32 UpdateWaterImpact(uint32 effect, uint32 pool)
{
    FUNCTION_MARKER(0x8004508c, "SLUS_008.06");
    uint32 flags = r_u32(effect + 0xc);
    w_u32(effect + 0xc, flags | 0x10000);
    GrowWaterParticle(effect);
    sint32 height = r_s16(effect + 0x28);
    sint32 limit = r_s16(effect + 0x4a);
    if (height == limit)
        return ReleaseEffect(effect, pool);
    uint32 result = (uint32)height << 7;
    if (limit != 0)
    {
        sint32 quotient = (height * 128) / limit;
        uint32 intensity = 127 - (uint32)quotient;
        uint32 components = intensity | (intensity << 16) | (intensity << 8);
        uint32 color = r_u32(effect + 0x18);
        result = (color & 0xfe000000) | components;
        w_u32(effect + 0x18, result);
    }
    return result;
}

uint32 UpdateRisingBubble(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044f14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = r_u32(effect + 0xc);
    w_u32(effect + 0xc, flags | 0x2000);
    GrowWaterParticle(effect);
    UpdateWaterParticle(effect, pool, frame);
    uint32 result = r_u32(effect + 0xc) & 4;
    if (result != 0)
        result = AdvanceEffectTexture(effect, pool);
    return result;
}

uint32 UpdateAirpodParticle(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044f7c, "SLUS_008.06");
    uint32 remaining = r_u16(effect + 0x48) - 1;
    w_u16(effect + 0x48, remaining);
    if ((sint16)remaining <= 0)
        return ReleaseEffect(effect, pool);
    uint32 storage = r_u32(effect + 0x14);
    uint32 flags = r_u32(effect + 0xc);
    uint32 game = game_progress.game_root_address;
    w_u32(effect + 0xc, flags | 0x2000);
    uint32 transform = r_u32(game + 0x4c);
    BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
    AdvanceEffectMotion(effect);
    sint32 value = r_s16(effect + 0x4c);
    sint32 factor = r_s16(effect + 0x58);
    uint32 result = G3Function80039DBC(value, factor);
    value = r_s16(effect + 0x4e);
    factor = r_s16(effect + 0x58);
    w_u16(effect + 0x4c, result);
    result = G3Function80039DBC(value, factor);
    value = r_s16(effect + 0x50);
    factor = r_s16(effect + 0x58);
    w_u16(effect + 0x4e, result);
    result = G3Function80039DBC(value, factor);
    w_u16(effect + 0x50, result);
    return result;
}

void EmitWaterRipple(uint32 position, uint32 parameters, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045900, "SLUS_008.06");
    SpawnWaterRipple(position, parameters, guest_stack - 0x18);
}

uint32 SpawnWaterDroplet(const uint16 position[3], const uint16 *velocity, uint32 surface_height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800453a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 parameters = named_resources.Get(G3ResourceWaterfx);
    return SpawnWaterParticle(position, velocity, droplet_acceleration, surface_height, parameters, 2, frame);
}

uint32 SpawnRisingBubble(const uint16 position[3], uint32 surface_height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800453d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 parameters = named_resources.Get(G3ResourceWaterfx);
    uint32 effect = SpawnWaterParticle(position, 0, bubble_acceleration, surface_height, parameters, 3, frame);
    if (effect == 0)
        return 0;
    uint32 flags = r_u32(effect + 0xc);
    w_u16(effect + 0x26, 0);
    w_u16(effect + 0x36, 0);
    w_u32(effect + 0xc, flags | 0x2000);
    uint32 random = game_random.Next();
    w_u16(effect + 0x48, (random & 0x1f) + 0x20);
    w_u16(effect + 0x4a, 0x2000);
    w_u32(effect + 0x10, 0x80044f14);
    return 0x80044f14;
}

uint32 SpawnAirpodParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 factor, uint32 lifetime, uint32 size, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045448, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 parameters = named_resources.Get(G3ResourceWaterfx);
    uint32 effect = SpawnWaterParticle(position, velocity, acceleration, 0, parameters, 3, frame);
    if (effect == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 storage = r_u32(effect + 0x14);
    uint32 transform = r_u32(game + 0x4c);
    BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
    uint32 flags = r_u32(effect + 0xc);
    w_u16(effect + 0x26, size);
    w_u16(effect + 0x36, size);
    w_u16(effect + 0x48, lifetime);
    w_u32(effect + 0x10, 0x80044f7c);
    w_u16(effect + 0x58, factor);
    w_u32(effect + 0xc, flags | 0x2000);
    return 0x80044f7c;
}

uint32 SpawnWaterFanParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 object, uint32 lifetime, uint32 size, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800454f4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 parameters = named_resources.Get(G3ResourceWaterfx);
    uint32 effect = SpawnWaterParticle(position, velocity, acceleration, 0, parameters, 3, frame);
    if (effect == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 storage = r_u32(effect + 0x14);
    uint32 transform = r_u32(game + 0x4c);
    BuildBillboardMatrix((uint8 *)psx_addr(storage + 0xc, 32), (const uint8 *)psx_addr(transform, 6), (const uint8 *)psx_addr(effect + 0x1c, 6), 0);
    uint32 flags = r_u32(effect + 0xc);
    w_u16(effect + 0x26, size);
    w_u16(effect + 0x36, size);
    w_u16(effect + 0x48, lifetime);
    w_u32(effect + 0x10, 0x8004502c);
    w_u32(effect + 0x5c, object);
    w_u32(effect + 0xc, flags | 0x2000);
    return 0x8004502c;
}

void EmitWaterSpray(uint32 position, sint32 count, uint32 radius, uint32 parameters, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800455a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 selector = 0;
    if (parameters == 0)
    {
        parameters = named_resources.Get(G3ResourceWaterfx);
        selector = 2;
    }
    if (parameters == 0 || count <= 0)
        return;
    uint16 velocity[3];
    sint32 signed_radius = (sint16)radius;
    sint32 diameter = signed_radius * 2;
    sint32 vertical_range = diameter / 3;
    sint32 vertical_base = (signed_radius * 5) / 3;
    for (sint32 index = 0; index < count; ++index)
    {
        uint32 random = game_random.Next();
        uint32 remainder = diameter == 0 ? random : (uint32)((sint64)(sint32)random % diameter);
        velocity[0] = (uint16)(remainder - radius);
        random = game_random.Next();
        remainder = diameter == 0 ? random : (uint32)((sint64)(sint32)random % diameter);
        velocity[1] = (uint16)(remainder - radius);
        random = game_random.Next();
        remainder = vertical_range == 0 ? random : (uint32)((sint64)(sint32)random % vertical_range);
        velocity[2] = (uint16)(remainder + (uint32)vertical_base);
        uint32 surface_height = (uint32)r_s16(position + 4);
        uint16 particle_position[3];
        particle_position[0] = r_u16(position);
        particle_position[1] = r_u16(position + 0x2);
        particle_position[2] = (uint16)surface_height;
        SpawnWaterParticle(particle_position, velocity, droplet_acceleration, surface_height, parameters, selector, frame);
    }
}

uint32 UpdateWaterFanParticle(uint32 effect, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004502c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 remaining = r_u16(effect + 0x48);
    uint32 object = r_u32(effect + 0x5c);
    --remaining;
    w_u16(effect + 0x48, remaining);
    if ((sint16)remaining <= 0)
        return ReleaseEffect(effect, pool);
    uint32 target = r_u32(object + 0xec);
    if (target != 0)
        return G3DispatchTimedObjectCallback(target, object, 0, 1000, effect, frame);
    return target;
}

uint32 UpdateWaterRipple(uint32 effect, uint32 pool)
{
    FUNCTION_MARKER(0x800456ec, "SLUS_008.06");
    UpdateParticleLifetime(effect, pool);
    const uint32 offsets[12] = {0x24, 0x26, 0x28, 0x2c, 0x2e, 0x30, 0x34, 0x36, 0x38, 0x3c, 0x3e, 0x40};
    sint32 coordinate = r_s16(effect + offsets[0]);
    sint32 result = 0;
    for (uint32 index = 0; index < 12; ++index)
    {
        sint32 product = coordinate * 7;
        sint32 next = index + 1 < 12 ? r_s16(effect + offsets[index + 1]) : 0;
        result = product >> 3;
        w_u16(effect + offsets[index], (uint32)result);
        coordinate = next;
    }
    return (uint32)result;
}
