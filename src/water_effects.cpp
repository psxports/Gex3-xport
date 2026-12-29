#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

StateEventPayload::StateEventPayload(EffectState &source)
{
    particle = &source;
    value = source.links.address;
}

static const uint16 droplet_acceleration[3] = {0, 0, 0xfffb};
static const uint16 bubble_acceleration[3] = {0, 0, 1};

static bool BindWaterAnimation(EffectState &effect_state, uint32 parameters, uint32 desc)
{
    effect_state.parameters[0] = (uint16)parameters;
    effect_state.parameters[1] = (uint16)(parameters >> 16);
    if (level_res.Model(desc).tex_anim != 0)
    {
        effect_state.StartTextureAnimation(desc);
        return true;
    }
    return false;
}

EffectState *EffectPool::SpawnWaterParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 surface_height, uint32 parameters, uint32 selector)
{
    FUNCTION_MARKER(0x80045288, "SLUS_008.06");
    if (parameters == 0)
        return 0;
    const LevelResource &res = *level_res.Resource(parameters);
    sint32 count = (sint16)res.model_count;
    sint32 index = (sint32)(sint16)selector;
    if (count - 1 < index)
        return 0;
    uint32 desc = res.ModelEntry((uint32)index);
    uint32 payload = level_res.Model(desc).faces;
    EffectSpawnArguments arguments = {acceleration, EffectState::InitializeQuadParticle, EffectState::UpdateWaterParticle, 0, (uint32)(sint32)(sint16)surface_height};
    EffectState *effect = this->SpawnParticle(desc, payload + 0xc, position, velocity, arguments);
    if (effect == 0)
        return 0;
    BindWaterAnimation(*effect, parameters, desc);
    return effect;
}

uint32 ObjectSlot::UpdateWaterContact(uint32 parameters)
{
    FUNCTION_MARKER(0x80072fb0, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    ObjectRenderState &actor = this->state.render;
    uint16 velocity[3];
    uint32 result = actor.render_flags & 1;
    if (result != 0)
        return result;
    uint32 default_parameters = named_res.Get(ResourceWaterfx);
    bool standard = parameters == default_parameters;
    if (actor.surface.Present())
    {
        uint32 count = player_lifecycle.asset.runtime.water.counter + 1;
        player_lifecycle.asset.runtime.water.counter = count;
        uint32 mode = player_motion.action;
        if (mode != 0x1000)
        {
            if (mode == 1)
            {
                if ((sint32)count % 5 == 0)
                    game_progress.effect_pool.SpawnWaterRipple(actor.terrain_pos.component, parameters);
                if (standard)
                {
                    if ((sint32)(sint16)game_progress.play_mode != 6 && (game_random.Next() & 0x1f) == 0 && audio_state.IsEffectPlaying(0x831) == 0)
                    {
                        uint32 random = game_random.Next();
                        uint32 pitch = (uint32)(sint32)(sint16)((random & 0x1f) - 15u);
                        this->state.render.PlaySpatialSound(0x831, pitch, 20, 1500);
                    }
                }
            }
            else
                game_progress.effect_pool.SpawnWaterRipple(actor.terrain_pos.component, parameters);
            mode = player_motion.action;
        }
        if (mode != 1 && mode != 0x1000 && standard && (game_random.Next() & 3) == 3)
        {
            sint32 random = (sint32)game_random.Next();
            velocity[0] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[1] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[2] = (uint16)(random % 10 + 20);
            uint32 surface_height = (uint32)actor.terrain_pos.xyz.z;
            uint16 particle_pos[3];
            particle_pos[0] = (uint16)actor.terrain_pos.xyz.x;
            particle_pos[1] = (uint16)actor.terrain_pos.xyz.y;
            particle_pos[2] = (uint16)surface_height;
            game_progress.effect_pool.SpawnWaterParticle(particle_pos, velocity, droplet_acceleration, surface_height, parameters, 2);
        }
    }
    bool departing = false;
    bool entering = false;
    bool captured_zero = false;
    if (player_lifecycle.asset.runtime.water.face != 0)
    {
        if (!actor.surface.Present())
            departing = true;
        else
            entering = player_lifecycle.asset.runtime.water.face == 0;
    }
    else
    {
        result = actor.surface.face;
        if (result == 0)
            captured_zero = true;
        else
            entering = player_lifecycle.asset.runtime.water.face == 0;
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
                uint32 surface_height = (uint32)player_lifecycle.asset.runtime.water.point.xyz.z;
                uint16 particle_pos[3];
                particle_pos[0] = (uint16)player_lifecycle.asset.runtime.water.point.xyz.x;
                particle_pos[1] = (uint16)player_lifecycle.asset.runtime.water.point.xyz.y;
                particle_pos[2] = (uint16)surface_height;
                game_progress.effect_pool.SpawnWaterParticle(particle_pos, velocity, droplet_acceleration, surface_height, parameters, 2);
            }
            if (audio_state.IsEffectPlaying(0x831) == 0)
            {
                uint32 random = game_random.Next();
                this->state.render.PlaySpatialSound(0x831, (random & 0x1f) + 15, 60, 2000);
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
                uint32 surface_height = (uint32)actor.terrain_pos.xyz.z;
                uint16 particle_pos[3];
                particle_pos[0] = (uint16)actor.terrain_pos.xyz.x;
                particle_pos[1] = (uint16)actor.terrain_pos.xyz.y;
                particle_pos[2] = (uint16)surface_height;
                game_progress.effect_pool.SpawnWaterParticle(particle_pos, velocity, droplet_acceleration, surface_height, parameters, 2);
            }
            if (audio_state.IsEffectPlaying(0x831) == 0)
            {
                this->state.render.PlaySpatialSound(0x831, 0, 80, 2000);
            }
        }
        audio_state.SetScriptVariable(0x7f, 1);
    }
    if (!captured_zero)
        result = actor.surface.face;
    player_lifecycle.asset.runtime.water.face = result;
    PlayerWaterContact &water = player_lifecycle.asset.runtime.water;
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        water.point.component[axis] = actor.terrain_pos.component[axis];
    }
    return result;
}

uint32 EffectState::GrowWaterParticle()
{
    FUNCTION_MARKER(0x80044e1c, "SLUS_008.06");
    uint32 particle_flags = this->flags;
    uint32 axis;
    if ((particle_flags & 0x10000) != 0)
        axis = 2;
    else if ((particle_flags & 0x2000) != 0)
        axis = 1;
    else
        return particle_flags & 0x2000;
    uint32 result = 0;
    for (uint32 coord = 0; coord < 2; ++coord)
    {
        uint16 &size = this->vertices[coord * 2].coord[axis];
        uint32 value = size;
        uint32 step = this->parameters[2];
        uint32 sum = value + step;
        size = (uint16)sum;
        sint32 limit = (sint16)this->parameters[3];
        sint32 advanced = (sint16)sum;
        result = this->parameters[3];
        if (limit < advanced)
            size = (uint16)result;
    }
    return result;
}

uint32 EffectState::UpdateRisingBubble(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044f14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = effect.flags;
    effect.flags = flags | 0x2000;
    effect.GrowWaterParticle();
    EffectState::UpdateWaterParticle(effect, frame);
    uint32 result = effect.flags & 4;
    if (result != 0)
        result = effect.AdvanceTexture();
    return result;
}

uint32 EffectState::UpdateAirpodParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80044f7c, "SLUS_008.06");
    uint32 remaining = effect.parameters[2] - 1;
    effect.parameters[2] = (uint16)remaining;
    if ((sint16)remaining <= 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    uint32 flags = effect.flags;
    effect.flags = flags | 0x2000;
    EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, 0);
    effect.AdvanceMotion();
    sint32 value = (sint16)effect.motion.velocity[0];
    sint32 factor = (sint16)effect.damping;
    uint32 result = DampVelocityComponent(value, factor);
    value = (sint16)effect.motion.velocity[1];
    factor = (sint16)effect.damping;
    effect.motion.velocity[0] = (uint16)result;
    result = DampVelocityComponent(value, factor);
    value = (sint16)effect.motion.velocity[2];
    factor = (sint16)effect.damping;
    effect.motion.velocity[1] = (uint16)result;
    result = DampVelocityComponent(value, factor);
    effect.motion.velocity[2] = (uint16)result;
    return result;
}

EffectState *EffectPool::SpawnWaterDroplet(const uint16 position[3], const uint16 *velocity, uint32 surface_height)
{
    FUNCTION_MARKER(0x800453a0, "SLUS_008.06");
    uint32 parameters = named_res.Get(ResourceWaterfx);
    return this->SpawnWaterParticle(position, velocity, droplet_acceleration, surface_height, parameters, 2);
}

uint32 EffectPool::SpawnRisingBubble(const uint16 position[3], uint32 surface_height)
{
    FUNCTION_MARKER(0x800453d0, "SLUS_008.06");
    uint32 parameters = named_res.Get(ResourceWaterfx);
    EffectState *effect = this->SpawnWaterParticle(position, 0, bubble_acceleration, surface_height, parameters, 3);
    if (effect == 0)
        return 0;
    EffectState &effect_state = *effect;
    uint32 flags = effect_state.flags;
    effect_state.vertices[0].coord[1] = 0;
    effect_state.vertices[2].coord[1] = 0;
    effect_state.flags = flags | 0x2000;
    uint32 random = game_random.Next();
    effect_state.parameters[2] = (uint16)((random & 0x1f) + 0x20);
    effect_state.parameters[3] = 0x2000;
    effect_state.update = EffectState::UpdateRisingBubble;
    return 0x80044f14;
}

uint32 EffectPool::SpawnAirpodParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 factor, uint32 lifetime, uint32 size)
{
    FUNCTION_MARKER(0x80045448, "SLUS_008.06");
    uint32 parameters = named_res.Get(ResourceWaterfx);
    EffectState *effect = this->SpawnWaterParticle(position, velocity, acceleration, 0, parameters, 3);
    if (effect == 0)
        return 0;
    EffectState &effect_state = *effect;
    EffectOrigin(effect_state.position).BuildBillboardMatrix(effect_state.transform->matrix, game_progress.camera_aim.position.component, 0);
    uint32 flags = effect_state.flags;
    effect_state.vertices[0].coord[1] = (uint16)size;
    effect_state.vertices[2].coord[1] = (uint16)size;
    effect_state.parameters[2] = (uint16)lifetime;
    effect_state.update = EffectState::UpdateAirpodParticle;
    effect_state.damping = (uint16)factor;
    effect_state.flags = flags | 0x2000;
    return 0x80044f7c;
}

uint32 EffectPool::SpawnWaterFanParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, ObjectSlot &fan, uint32 lifetime, uint32 size)
{
    FUNCTION_MARKER(0x800454f4, "SLUS_008.06");
    uint32 parameters = named_res.Get(ResourceWaterfx);
    EffectState *effect = this->SpawnWaterParticle(position, velocity, acceleration, 0, parameters, 3);
    if (effect == 0)
        return 0;
    EffectState &effect_state = *effect;
    EffectOrigin(effect_state.position).BuildBillboardMatrix(effect_state.transform->matrix, game_progress.camera_aim.position.component, 0);
    uint32 flags = effect_state.flags;
    effect_state.vertices[0].coord[1] = (uint16)size;
    effect_state.vertices[2].coord[1] = (uint16)size;
    effect_state.parameters[2] = (uint16)lifetime;
    effect_state.update = EffectState::UpdateWaterFanParticle;
    effect_state.fan = &fan;
    effect_state.flags = flags | 0x2000;
    return 0x8004502c;
}

void EffectPool::EmitWaterSpray(const sint16 position[3], sint32 count, uint32 radius, uint32 parameters)
{
    FUNCTION_MARKER(0x800455a0, "SLUS_008.06");
    uint32 selector = 0;
    if (parameters == 0)
    {
        parameters = named_res.Get(ResourceWaterfx);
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
        uint32 surface_height = (uint32)position[2];
        uint16 particle_pos[3];
        particle_pos[0] = (uint16)position[0];
        particle_pos[1] = (uint16)position[1];
        particle_pos[2] = (uint16)surface_height;
        this->SpawnWaterParticle(particle_pos, velocity, droplet_acceleration, surface_height, parameters, selector);
    }
}

void EffectPool::SpawnWaterRipple(const sint16 position[3], uint32 parameters)
{
    FUNCTION_MARKER(0x80045804, "SLUS_008.06");
    if (parameters == 0)
        return;
    const LevelResource &res = *level_res.Resource(parameters);
    sint32 count = (sint16)res.model_count;
    uint32 desc = res.ModelEntry(count >= 2 ? 1 : 0);
    uint32 payload = level_res.Model(desc).faces;
    EffectSpawnArguments arguments = {0, EffectState::InitializeQuadParticle, EffectState::UpdateWaterRipple, 0, 0xffffffffu};
    uint16 particle_pos[3];
    particle_pos[0] = (uint16)position[0];
    particle_pos[1] = (uint16)position[1];
    particle_pos[2] = (uint16)position[2];
    EffectState *effect = this->SpawnParticle(desc, payload, particle_pos, 0, arguments);
    if (effect == 0)
        return;
    if (!BindWaterAnimation(*effect, parameters, desc))
        effect->lifetime_or_height = (uint16)(30);
}

void EffectPool::EmitWaterRipple(const sint16 position[3], uint32 parameters)
{
    FUNCTION_MARKER(0x80045900, "SLUS_008.06");
    this->SpawnWaterRipple(position, parameters);
}

uint32 EffectState::UpdateWaterFanParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004502c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 remaining = effect.parameters[2];
    ObjectSlot *fan = effect.fan;
    --remaining;
    effect.parameters[2] = (uint16)remaining;
    if ((sint16)remaining <= 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    ObjectEventHandler target = ObjectSlot::Checked(fan).state.render.event_handler;
    if (!target.Empty())
        return target.Invoke(fan, 0, 1000, effect, frame);
    return target.Token();
}

uint32 EffectState::UpdateWaterImpact(EffectState &effect, uint32)
{
    FUNCTION_MARKER(0x8004508c, "SLUS_008.06");
    uint32 flags = effect.flags;
    effect.flags = flags | 0x10000;
    effect.GrowWaterParticle();
    sint32 height = (sint16)effect.vertices[0].coord[2];
    sint32 limit = (sint16)effect.parameters[3];
    if (height == limit)
        return game_progress.effect_pool.ReleaseEffect(effect);
    uint32 result = (uint32)height << 7;
    if (limit != 0)
    {
        sint32 quotient = (height * 128) / limit;
        uint32 intensity = 127 - (uint32)quotient;
        uint32 components = intensity | (intensity << 16) | (intensity << 8);
        uint32 color = effect.color_command;
        result = (color & 0xfe000000) | components;
        effect.color_command = result;
    }
    return result;
}

uint32 EffectState::UpdateWaterParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004512c, "SLUS_008.06");
    EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, 0);
    sint32 before_height = (sint16)effect.position[2];
    sint32 before_limit = (sint16)effect.lifetime_or_height;
    uint32 before = before_height < before_limit;
    effect.AdvanceMotion();
    sint32 height = (sint16)effect.position[2];
    sint32 limit = (sint16)effect.lifetime_or_height;
    uint32 result = height < limit;
    uint32 reset_height = effect.lifetime_or_height;
    if (before == result)
        return result;
    uint32 parameters = effect.parameters[0] | ((uint32)effect.parameters[1] << 16);
    effect.position[2] = (uint16)reset_height;
    if (parameters != 0)
    {
        uint32 desc = level_res.Resource(parameters)->ModelEntry(0);
        uint32 data = level_res.Model(desc).faces;
        EffectSpawnArguments arguments = {0, EffectState::InitializeQuadParticle, EffectState::UpdateWaterImpact, 0, 0};
        uint16 particle_pos[3];
        particle_pos[0] = effect.position[0];
        particle_pos[1] = effect.position[1];
        particle_pos[2] = effect.position[2];
        EffectState *child = game_progress.effect_pool.SpawnParticle(desc, data, particle_pos, 0, arguments);
        if (child != 0)
        {
            uint32 random = game_random.Next() & 0xfff;
            EffectState &child_effect = *child;
            child_effect.vertices[0].coord[2] = (uint16)(random >> 1);
            uint32 flags = child_effect.flags;
            child_effect.flags = flags | 0x10000;
            child_effect.vertices[2].coord[2] = (uint16)(random >> 2);
            child_effect.parameters[2] = (uint16)((random >> 3) + 1);
            child_effect.parameters[3] = (uint16)(random * 3);
        }
    }
    return game_progress.effect_pool.ReleaseEffect(effect);
}

uint32 EffectState::UpdateWaterRipple(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800456ec, "SLUS_008.06");
    EffectState::UpdateParticleLifetime(effect, guest_stack);
    sint32 coord = (sint16)effect.vertices[0].coord[0];
    sint32 result = 0;
    for (uint32 index = 0; index < 12; ++index)
    {
        sint32 product = coord * 7;
        uint32 next_idx = index + 1;
        sint32 next = next_idx < 12 ? (sint16)effect.vertices[next_idx / 3].coord[next_idx % 3] : 0;
        result = product >> 3;
        effect.vertices[index / 3].coord[index % 3] = (uint16)result;
        coord = next;
    }
    return (uint32)result;
}
