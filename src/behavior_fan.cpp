#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 FanState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_77");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 22)
        return 0;
    switch (index)
    {
        case 0:
            ObjectSlot::Checked(event_slot).FanInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).FanUpdate(game, frame);
            return 1;
        case 3:
        case 6:
            ObjectSlot::Checked(event_slot).FanRelease();
            return 1;
        case 9:
        {
            uint32 resource = level_res.FindByName((const uint8 *)"fan_____");
            if (resource != 0)
            {
                FanActivity *activity = FanActivity::FromLevel(level_res.Resource(resource)->custom_data);
                if (activity)
                    activity->count = 0;
            }
            return 1;
        }
        case 19:
        case 21:
            ObjectSlot::Checked(event_slot).FanDisengage();
            return 1;
        default:
            return 0;
    }
}

uint32 ObjectSlot::FanEngage()
{
    FUNCTION_MARKER(0x000000c0, "G3L_77");
    uint32 desc = this->state.render.resource;
    FanState &state = this->state.behavior.fan;
    sint32 engaged = state.engaged;
    uint32 counter = level_res.Resource(desc)->custom_data;
    if (engaged != 0)
        return 0;
    state.engaged = 1;
    if (counter != 0)
    {
        FanActivity *activity = FanActivity::FromLevel(counter);
        uint32 count = activity->count + 1;
        activity->count = count;
        if (count == 1)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            player->state.behavior.player.ability_flags = player->state.behavior.player.ability_flags | 0x201;
        }
    }
    return 1;
}

uint32 ObjectSlot::FanDisengage()
{
    FUNCTION_MARKER(0x00000120, "G3L_77");
    uint32 desc = this->state.render.resource;
    FanState &state = this->state.behavior.fan;
    sint32 engaged = state.engaged;
    uint32 counter = level_res.Resource(desc)->custom_data;
    if (engaged == 0)
        return 0;
    state.engaged = 0;
    if (counter != 0)
    {
        FanActivity *activity = FanActivity::FromLevel(counter);
        uint32 count = activity->count - 1;
        activity->count = count;
        if (count == 0)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            player->state.behavior.player.ability_flags = player->state.behavior.player.ability_flags & 0xfffffdfe;
        }
    }
    return 1;
}

void ObjectSlot::FanRelease()
{
    FUNCTION_MARKER(0x00000188, "G3L_77");
    FanState &actor_state = this->state.behavior.fan;
    uint32 handle = actor_state.sound_handle;
    if (handle != 0)
    {
        audio_state.StopEffect(handle);
        actor_state.sound_handle = 0;
        this->FanDisengage();
    }
}

void ObjectSlot::FanInitialize()
{
    FUNCTION_MARKER(0x000001d8, "G3L_77");
    FanState &actor_state = this->state.behavior.fan;
    FanSettings &settings = actor_state.settings;
    ObjectRenderState &actor = this->state.render;
    actor.flags = actor.flags | 0x100c00;
    uint32 commands = actor.custom_data;
    actor_state.mode = 0;
    if (commands != 0)
    {
        settings = FanSettings::FromLevel(commands);
    }
    else
    {
        settings.radius = (sint16)0x118;
        settings.extent = (sint16)0x800;
        settings.maximum_speed = (sint16)0x10e;
        settings.response_shift = 5;
        settings.duration = 0;
        settings.off_time = 0;
        settings.emission_rate = (sint16)0xbd6;
        settings.delay_force = 0;
    }
    sint32 response = settings.response_shift;
    uint32 clamped = (uint16)settings.response_shift;
    if (response < 3)
        clamped = 3;
    else if (response >= 5)
        clamped = 5;
    sint32 off_time = settings.off_time;
    settings.response_shift = (sint16)clamped;
    if (off_time == 0)
        actor_state.speed = (uint32)settings.maximum_speed;
    if (settings.initial_delay != 0)
        actor_state.mode = 1;
    else
        actor_state.timer = (uint32)settings.off_time;
    actor_state.strength = (sint16)0x40;
    sint32 rate = settings.emission_rate;
    sint32 whole = rate / 100;
    sint32 fraction = rate % 100;
    if (whole >= 100)
        whole = 99;
    actor_state.flow_rate = (sint16)((whole * 256) / 30);
    uint32 main_rate = (uint16)actor_state.flow_rate;
    actor_state.flow_accumulator = 0;
    actor_state.player_accumulator = 0;
    actor_state.flow_spread = (sint16)((sint32)(sint16)main_rate >> 3);
    sint32 extra_rate = (fraction * 256) / 30;
    actor_state.player_rate = (sint16)((uint32)extra_rate);
    actor_state.player_spread = (sint16)((sint32)(sint16)extra_rate >> 3);
    sint32 delay = settings.delay_force;
    whole = delay / 100;
    fraction = delay % 100;
    if (whole >= 100)
        whole = 99;
    settings.delay_force = (sint16)(whole * 256 + fraction);
    actor_state.force_timer = 0 - (uint32)whole;
    sint32 width = settings.extent;
    sint32 height = settings.radius;
    uint32 radius = (uint32)(height < width ? width : height);
    actor_state.radius_squared = radius * radius;
    if (actor.pose.angles.euler.y != 0)
    {
        actor.pose.angles.euler.z = 0;
        actor.pose.angles.euler.x = 0;
    }
    actor_state.sound_handle = 0;
    actor_state.reserved_2c = 0;
    actor_state.reserved_28 = 100;
    uint32 random = game_random.Next();
    actor_state.random_offset = (random & 0x3f) - 0x20;
    actor_state.at_speed = 0;
    actor_state.transition = 0;
    actor_state.engaged = 0;
}

static void FanFinish(void)
{
    FUNCTION_MARKER(0x000012e4, "G3L_77");
}

static uint32 FanParticleModel(uint32 desc)
{
    const LevelResource &resource = *level_res.Resource(desc);
    sint32 count = (sint16)resource.model_count;
    if (count <= 0)
        abort();
    return level_res.ModelTable(resource, (uint32)count)[count - 1];
}

void ObjectSlot::FanUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004c0, "G3L_77");
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 origin = (uint16)actor.pose.pos.xyz.x;
    uint32 x = origin - (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
    uint32 model = FanParticleModel(desc);
    player = game_progress.level_bindings.player;
    origin = (uint16)actor.pose.pos.xyz.y;
    uint32 y = origin - (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
    player = game_progress.level_bindings.player;
    origin = (uint16)actor.pose.pos.xyz.z;
    uint32 z = origin - (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    FanState &actor_state = this->state.behavior.fan;
    const FanSettings &settings = actor_state.settings;
    sint32 radius_squared = (sint32)actor_state.radius_squared;
    x = (uint32)(sint32)(sint16)x;
    y = (uint32)(sint32)(sint16)y;
    z = (uint32)(sint32)(sint16)z;
    sint32 distance = (sint32)(x * x + y * y + z * z) >> 8;
    sint32 far_threshold = (radius_squared >> 5) + (radius_squared >> 8);
    if (distance < (radius_squared >> 6))
        actor.flags = actor.flags | 0x400;
    else if (distance > far_threshold)
        actor.flags = actor.flags & 0xfffffbff;
    uint32 mode = actor_state.mode;
    if (mode == 1)
    {
        uint32 timer = actor_state.timer + 1;
        actor_state.timer = timer;
        if ((sint32)timer >= settings.initial_delay)
        {
            actor_state.timer = (uint32)settings.off_time;
            actor_state.mode = 0;
        }
    }
    else if (mode == 0)
    {
        uint32 timer = actor_state.timer + 1;
        actor_state.timer = timer;
        if ((sint32)timer >= settings.off_time)
        {
            actor_state.mode = 2;
            actor_state.timer = 0;
            actor_state.transition = 1;
        }
    }
    else if (mode == 2)
    {
        if (settings.off_time != 0)
        {
            sint32 duration = settings.duration;
            if ((sint32)actor_state.timer < (sint32)(sint16)(duration / 3))
            {
                uint32 speed = actor_state.speed;
                sint32 maximum = settings.maximum_speed;
                uint32 accelerated = speed + 14;
                if ((sint32)accelerated < maximum)
                    actor_state.speed = accelerated;
                else
                {
                    actor_state.speed = (uint32)maximum;
                    actor_state.at_speed = 1;
                }
            }
            if (settings.off_time != 0)
            {
                duration = settings.duration;
                if ((duration * 2) / 3 < (sint32)actor_state.timer)
                {
                    uint32 decelerated = actor_state.speed - 14;
                    if ((sint32)decelerated > 0)
                    {
                        uint32 handle = actor_state.sound_handle;
                        actor_state.speed = decelerated;
                        actor_state.at_speed = 0;
                        if (handle != 0)
                        {
                            actor_state.transition = 2;
                            audio_state.StopEffect(handle);
                            actor_state.sound_handle = 0;
                        }
                    }
                    else
                        actor_state.speed = 0;
                }
            }
        }
        uint32 timer = actor_state.timer + 1;
        actor_state.timer = timer;
        if (settings.off_time != 0 && (sint32)timer >= settings.duration)
        {
            actor_state.mode = 0;
            actor_state.timer = 0;
        }
        uint32 increment;
        uint32 accumulated;
        if (actor_state.flow_spread != 0)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 divisor = actor_state.flow_spread * 2;
            uint32 remainder = divisor == 0 ? (uint32)random : (uint32)((sint64)random % divisor);
            increment = (uint16)actor_state.flow_rate + remainder;
            uint32 spread = (uint16)actor_state.flow_spread;
            accumulated = (uint16)actor_state.flow_accumulator;
            increment -= spread;
        }
        else
        {
            accumulated = (uint16)actor_state.flow_accumulator;
            increment = (uint16)actor_state.flow_rate;
        }
        actor_state.flow_accumulator = (sint16)(accumulated + increment);
        uint32 rate = (uint16)actor_state.flow_accumulator;
        sint32 emissions = (sint32)(sint16)rate >> 8;
        actor_state.flow_accumulator = (sint16)(rate & 0xff);
        sint32 maximum = settings.maximum_speed;
        if ((sint32)actor_state.speed != maximum)
            emissions >>= 1;
        if (emissions > 0)
        {
            sint32 variants = level_res.Model(model).face_count - 1;
            if (variants >= 2)
            {
                do
                {
                    --emissions;
                    sint32 random = (sint32)game_random.Next();
                    actor_state.Emit(this, (uint32)(random % variants));
                } while (emissions != 0);
            }
            else
            {
                do
                {
                    actor_state.Emit(this, 0);
                    --emissions;
                } while (emissions != 0);
            }
        }
        actor_state.AffectPlayer(this, game, frame);
    }
    FanFinish();
}

void FanState::Emit(ObjectSlot *event_slot, uint32 index)
{
    FUNCTION_MARKER(0x000008b0, "G3L_77");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 desc = actor.resource;
    sint32 radius = this->settings.radius;
    uint32 model = FanParticleModel(desc);
    uint32 records = level_res.Model(model).faces;
    SVECTOR particle_offset;
    particle_offset.vx = 0;
    sint32 face_count = level_res.Model(model).face_count;
    if (face_count <= 0 || index >= (uint32)face_count)
        abort();
    uint32 data = records + index * (uint32)sizeof(ModelFace);
    sint32 random = (sint32)game_random.Next();
    sint32 divisor = radius * 2;
    uint32 remainder = divisor == 0 ? (uint32)random : (uint32)((sint64)random % divisor);
    particle_offset.vy = (sint16)(remainder - (uint32)radius);
    random = (sint32)game_random.Next();
    remainder = divisor == 0 ? (uint32)random : (uint32)((sint64)random % divisor);
    particle_offset.vz = (sint16)(remainder - (uint32)radius);
    SegmentMatrixSlot matrix = actor.matrices;
    particle_offset.pad = 0;
    SVECTOR t_vector;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &particle_offset, &t_vector);
    uint16 particle_pos[3];
    const ObjectTranslation offset_delta = ObjectTranslation::FromVector(t_vector);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 coord = offset_delta.axis[axis];
        uint32 origin = (uint16)actor.pose.pos.component[axis];
        particle_pos[axis] = (uint16)(coord + origin);
    }
    random = (sint32)game_random.Next();
    sint32 speed = (sint32)(sint16)(random % 20 + 50);
    sint32 extent = this->settings.extent;
    uint16 velocity[3];
    sint32 tilt = actor.pose.angles.euler.y;
    uint32 lifetime = (uint32)(extent / speed);
    if (tilt == 0)
    {
        uint32 cosine = FixedCosine((uint32)actor.pose.angles.euler.z);
        uint32 cur_speed = this->speed;
        sint32 product = (sint32)((uint32)speed * cur_speed);
        divisor = this->settings.maximum_speed;
        uint32 scaled = divisor == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / divisor);
        velocity[0] = (uint16)((sint32)(scaled * cosine) >> 12);
        uint32 sine = FixedSine((uint32)actor.pose.angles.euler.z);
        cur_speed = this->speed;
        product = (sint32)((uint32)speed * cur_speed);
        divisor = this->settings.maximum_speed;
        scaled = divisor == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / divisor);
        velocity[2] = 0;
        velocity[1] = (uint16)((sint32)(scaled * sine) >> 12);
    }
    else
    {
        velocity[0] = 0;
        velocity[1] = 0;
        uint32 sine = FixedSine(0 - (uint32)actor.pose.angles.euler.y);
        uint32 cur_speed = this->speed;
        sint32 product = (sint32)((uint32)speed * cur_speed);
        divisor = this->settings.maximum_speed;
        uint32 scaled = divisor == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / divisor);
        velocity[2] = (uint16)((sint32)(scaled * sine) >> 12);
    }
    EffectSpawnArguments spawn_arguments_6 = {0, EffectState::InitializeTriangleParticle, EffectState::UpdateTransformedEffect, 0, (uint32)(sint32)(sint16)lifetime};
    game_progress.effect_pool.SpawnParticle(model, data, particle_pos, velocity, spawn_arguments_6);
}

void FanState::EmitPlayerParticles(ObjectSlot *event_slot, const SVECTOR &position)
{
    FUNCTION_MARKER(0x00000b34, "G3L_77");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 desc = actor.resource;
    uint32 model = FanParticleModel(desc);
    sint32 variants = level_res.Model(model).face_count;
    sint32 radius = this->settings.radius;
    uint32 records = level_res.Model(model).faces;
    if (variants <= 0)
        abort();
    uint32 player_face = records + (uint32)(variants - 1) * (uint32)sizeof(ModelFace);
    sint32 divisor = this->settings.maximum_speed;
    sint32 cur_speed = (sint32)this->speed;
    uint32 scale = divisor == 0 ? (cur_speed < 0 ? 1 : 0xffffffff) : (uint32)((sint64)cur_speed / divisor);
    sint32 spread = this->player_spread;
    uint32 increment;
    uint32 accumulated;
    if (spread != 0)
    {
        sint32 random = (sint32)game_random.Next();
        divisor = this->player_spread * 2;
        uint32 remainder = divisor == 0 ? (uint32)random : (uint32)((sint64)random % divisor);
        increment = (uint16)this->player_rate + remainder;
        uint32 fresh_spread = (uint16)this->player_spread;
        accumulated = (uint16)this->player_accumulator;
        increment -= fresh_spread;
    }
    else
    {
        accumulated = (uint16)this->player_accumulator;
        increment = (uint16)this->player_rate;
    }
    this->player_accumulator = (sint16)(accumulated + increment);
    uint32 rate = (uint16)this->player_accumulator;
    sint32 emissions = (sint32)(sint16)rate >> 8;
    this->player_accumulator = (sint16)(rate & 0xff);
    if (emissions <= 0)
        return;
    ObjectSlot *player = game_progress.level_bindings.player;
    sint32 vertical_speed = (sint32)ObjectSlot::Checked(player).state.behavior.player.velocity[2] >> 2;
    uint32 threshold = (uint16)((emissions * 2) / 3);
    do
    {
        SVECTOR particle_offset;
        particle_offset.vx = position.vx;
        sint32 random = (sint32)game_random.Next();
        uint32 coord = (uint16)position.vy;
        particle_offset.vy = (sint16)(coord + (uint32)(random % 256) - 0x80);
        random = (sint32)game_random.Next();
        coord = (uint16)position.vz;
        uint32 z = coord + (uint32)(random % 256) - 0x80;
        particle_offset.vz = (sint16)z;
        if (actor.pose.angles.euler.y != 0)
            particle_offset.vx = (sint16)((uint16)particle_offset.vx - 0x80);
        if ((uint32)(uint16)emissions == threshold)
            radius >>= 2;
        if (particle_offset.vy <= radius && (sint32)(sint16)z <= radius)
        {
            SegmentMatrixSlot matrix = actor.matrices;
            uint16 particle_pos[3];
            SVECTOR t_vector;
            particle_offset.pad = 0;
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &particle_offset, &t_vector);
            const ObjectTranslation offset_delta = ObjectTranslation::FromVector(t_vector);
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 origin = (uint16)actor.pose.pos.component[axis];
                uint32 transformed = offset_delta.axis[axis];
                particle_pos[axis] = (uint16)(origin + transformed);
            }
            uint32 random_bits = game_random.Next();
            uint32 speed = ((random_bits & 7) + 10) * scale;
            uint16 velocity[3];
            sint32 tilt = actor.pose.angles.euler.y;
            if (tilt != 0)
            {
                velocity[0] = 0;
                velocity[1] = 0;
                uint32 sine = FixedSine(0 - (uint32)actor.pose.angles.euler.y);
                uint32 product = (uint32)(sint32)(sint16)speed * (sine * 6);
                sint32 rise = (sint32)product >> 12;
                uint32 player_speed = (uint32)vertical_speed;
                velocity[2] = (uint16)((uint32)rise + player_speed);
            }
            else
            {
                uint32 z_offset = (uint32)particle_offset.vz;
                uint32 y_offset = (uint32)particle_offset.vy;
                uint32 direction = AngleFromXY(z_offset, y_offset);
                uint32 cosine = FixedCosine((uint32)actor.pose.angles.euler.z);
                uint32 sine = FixedSine((uint32)actor.pose.angles.euler.z);
                speed = (uint32)(sint32)(sint16)speed;
                velocity[0] = (uint16)((sint32)(speed * (cosine + sine)) >> 12);
                sine = FixedSine((uint32)actor.pose.angles.euler.z);
                direction = (uint32)(sint32)(sint16)direction;
                cosine = FixedCosine(direction);
                velocity[1] = (uint16)((sint32)(speed * (sine + cosine * 2)) >> 12);
                sine = FixedSine(direction);
                velocity[2] = (uint16)((sint32)(speed * (sine * 2)) >> 12);
            }
            static const uint16 acceleration[3] = {0, 0, 0xffff};
            uint32 speed_bits = this->speed;
            divisor = this->settings.maximum_speed;
            sint32 product = (sint32)(speed_bits * 15);
            uint32 lifetime = divisor == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / divisor);
            uint32 data = player_face;
            EffectSpawnArguments spawn_arguments_7 = {acceleration, EffectState::InitializeTriangleParticle, EffectState::UpdateTransformedEffect, 0, (uint32)(sint32)(sint16)lifetime};
            game_progress.effect_pool.SpawnParticle(model, data, particle_pos, velocity, spawn_arguments_7);
        }
        --emissions;
    } while ((emissions & 0xffff) != 0);
}

void FanState::AffectPlayer(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000f30, "G3L_77");
    uint32 frame = guest_stack - 0x78;
    uint32 affected = 0;
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 origin = (uint16)actor.pose.pos.xyz.x;
    uint32 coord = (uint16)player->state.render.pose.pos.xyz.x;
    SegmentMatrixSlot matrix = actor.matrices;
    SVECTOR input_vector;
    MATRIX inverse_rot;
    input_vector.vx = (sint16)(coord - origin);
    coord = (uint16)player->state.render.pose.pos.xyz.y;
    origin = (uint16)actor.pose.pos.xyz.y;
    input_vector.vy = (sint16)(coord - origin);
    origin = (uint16)actor.pose.pos.xyz.z;
    coord = (uint16)player->state.render.pose.pos.xyz.z;
    input_vector.vz = (sint16)(coord - (origin - 0x80));
    TransposeMatrix(game_progress.frame_buffers.MatrixSpan(matrix), &inverse_rot);
    SetMatrixScaleFlag(inverse_rot, 0);
    input_vector.pad = 0;
    SVECTOR transformed;
    ApplyMatrixSV(&inverse_rot, &input_vector, &transformed);
    sint32 radius = this->settings.radius;
    sint32 y = transformed.vy;
    if (y >= -radius && y <= radius)
    {
        sint32 z = transformed.vz;
        if (z >= -radius && z <= radius)
        {
            if (actor.pose.angles.euler.y != 0)
            {
                sint32 extent = this->settings.extent;
                sint32 x = transformed.vx;
                if (x >= -(extent >> 1) && x <= extent * 2)
                {
                    if (ObjectSlot::Checked(event_slot).FanEngage() == 0)
                    {
                        sint32 position = transformed.vx;
                        sint32 previous = this->prev_x;
                        affected = (uint32)position - (uint32)previous;
                    }
                    this->prev_x = transformed.vx;
                    sint32 maximum = this->settings.maximum_speed;
                    if ((sint32)this->speed != maximum)
                        return;
                    uint32 old_timer = this->force_timer;
                    extent = this->settings.extent;
                    x = transformed.vx;
                    uint32 timer = old_timer + 1;
                    uint32 distance = (uint32)extent - (uint32)x;
                    this->force_timer = timer;
                    uint32 force;
                    if ((sint32)old_timer < 0)
                    {
                        force = (uint8)this->settings.delay_force;
                        if (timer == 0)
                            this->force_timer = 12;
                    }
                    else
                    {
                        uint32 wave = FixedSine(timer * 80);
                        sint32 divided = (sint32)wave / 70;
                        sint32 displacement = (sint32)((uint32)divided + distance) >> 5;
                        if (displacement < -10)
                            displacement = -10;
                        if (displacement > 8)
                            displacement = 8;
                        force = (uint32)displacement;
                    }
                    uint32 shift = (uint32)this->settings.response_shift;
                    player = &player_lifecycle.default_slot;
                    ObjectEventHandler target = player->state.render.event_handler;
                    uint32 payload = force - (uint32)((sint32)affected >> (shift & 31));
                    if (!target.Empty())
                    {
                        target.Invoke(player, game, 0x3ee, payload, frame);
                        player = &player_lifecycle.default_slot;
                        target = player->state.render.event_handler;
                        if (!target.Empty())
                            target.Invoke(player, game, 0x3ed, 6, frame);
                    }
                    player = &player_lifecycle.default_slot;
                    sint32 speed = (sint32)player->state.behavior.player.velocity[2];
                    sint32 limit = (sint32)player->state.behavior.player.speed_limit[2];
                    affected = 1;
                    if (limit < speed)
                        player->state.behavior.player.velocity[2] = (uint32)limit;
                }
            }
            else
            {
                sint32 x = transformed.vx;
                if (x > 0)
                {
                    sint32 extent = this->settings.extent;
                    if (x < extent || extent == 0)
                    {
                        player = &player_lifecycle.default_slot;
                        if (player->state.behavior.player.mode == 1)
                            player->state.behavior.player.flags = player->state.behavior.player.flags | 0x100;
                        else
                        {
                            ObjectSlot::Checked(event_slot).FanEngage();
                            sint32 maximum = this->settings.maximum_speed;
                            if ((sint32)this->speed != maximum)
                                return;
                            uint32 heading = (uint32)actor.pose.angles.euler.z;
                            uint32 cosine = FixedCosine(heading);
                            uint32 strength = (uint32)this->strength;
                            ObjectTranslation impulse;
                            impulse.axis[0] = (uint16)((sint32)(cosine * strength) >> 12);
                            uint32 sine = FixedSine(heading);
                            strength = (uint32)this->strength;
                            affected = 1;
                            impulse.axis[2] = 0;
                            impulse.axis[1] = (uint16)((sint32)(sine * strength) >> 12);
                            player_lifecycle.ApplyPlayerImpulse(impulse, frame);
                        }
                    }
                }
            }
            if (affected != 0)
            {
                EmitPlayerParticles(event_slot, transformed);
                player = &player_lifecycle.default_slot;
                if (player->state.behavior.player.mode == 6)
                {
                    game_progress.camera_modes.ExitLookMode(frame);
                }
                return;
            }
        }
    }
    sint32 delay = this->settings.delay_force >> 8;
    this->force_timer = 0 - (uint32)delay;
    ObjectSlot::Checked(event_slot).FanDisengage();
}
