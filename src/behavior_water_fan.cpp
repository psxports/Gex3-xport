#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

static void WaterFanCollide(void)
{
    FUNCTION_MARKER(0x00000b10, "G3L_56");
    // Original body contains only JR RA and its NOP delay slot
}

uint32 WaterFanState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_56");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).WaterFanInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).WaterFanUpdate(game, frame);
            return 1;
        case 3:
            WaterFanCollide();
            return 1;
        case 1000:
            if (event_data.particle == 0)
                abort();
            ObjectSlot::Checked(event_slot).WaterFanAffect(*event_data.particle);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::WaterFanConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x00000094, "G3L_56");
    WaterFanState &actor_state = this->state.behavior.water_fan;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    actor_state.upright = 0;
    while (command.Next() != 0)
    {
        if (command.kind == 5)
        {
            actor_state.upright = 1;
            continue;
        }
        if (command.kind < 6 || command.kind > 16)
            continue;
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = command.payload - file.address;
        uint32 bytes = command.kind <= 7 ? 4 : 2;
        if (!file.data || command.size < bytes || offset > file.bytes || file.bytes - offset < bytes)
            abort();
        sint32 value = command.parameters[0];
        switch (command.kind)
        {
            case 6:
            {
                sint32 outer = command.parameters[1];
                actor_state.inner_sq = value * value;
                actor_state.outer_sq = outer * outer;
                actor_state.radial_span = (sint32)(actor_state.outer_sq - actor_state.inner_sq);
                actor_state.radius = (sint16)value;
                break;
            }
            case 7:
                actor_state.min_height = (sint16)value;
                actor_state.max_height = command.parameters[1];
                actor_state.height_span = (sint16)(actor_state.max_height - actor_state.min_height);
                break;
            case 8:
                actor_state.strength = (sint16)value;
                break;
            case 9:
                actor_state.radius = (sint16)value;
                break;
            case 10:
                actor_state.damping = (sint16)((value * 4096) / 100);
                break;
            case 11:
                actor_state.velocity = (sint16)value;
                break;
            case 12:
                actor_state.acceleration = (sint16)value;
                break;
            case 13:
                actor_state.lifetime = (sint16)value;
                break;
            case 14:
                actor_state.scale = (uint32)((value * 4096) / 100);
                break;
            case 15:
                actor_state.increment = (uint16)((value * 256) / 60);
                break;
            case 16:
                actor_state.force_scale = (uint32)((value * 4096) / 100);
                break;
        }
    }
}

void ObjectSlot::WaterFanInitialize()
{
    FUNCTION_MARKER(0x000002d8, "G3L_56");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    WaterFanState &actor_state = this->state.behavior.water_fan;
    actor_state.inner_sq = 0x9c40;
    actor.flags = flags | 0x800;
    actor_state.outer_sq = 0x27100;
    actor_state.min_height = 400;
    actor_state.strength = 40;
    actor_state.upright = 1;
    actor_state.radius = 350;
    actor_state.damping = 0x400;
    actor_state.velocity = 100;
    actor_state.acceleration = 5;
    actor_state.lifetime = 45;
    actor_state.scale = 0x800;
    actor_state.force_scale = 0x1000;
    actor_state.increment = 0x100;
    actor_state.max_height = 1000;
    actor_state.phase = 0;
    actor_state.radial_span = (sint32)(actor_state.outer_sq - actor_state.inner_sq);
    actor_state.height_span = (sint16)(actor_state.max_height - actor_state.min_height);
    uint32 commands = level_res.Resource(actor.resource)->custom_data;
    this->WaterFanConfigure(commands);
    commands = actor.custom_data;
    this->WaterFanConfigure(commands);
    if (actor_state.upright != 0)
    {
        uint32 strength = (uint16)actor_state.strength;
        uint32 gravity = (uint16)player_lifecycle.asset.runtime.tuning.physics.gravity;
        actor_state.strength = (sint16)(strength - gravity);
    }
}

bool WaterFanState::Force(sint16 x, sint16 y, sint16 height, uint32 &force) const
{
    if (height < 0 || height >= max_height)
        return false;
    uint32 distance = (uint32)x * x + (uint32)y * y;
    if ((sint32)distance >= (sint32)outer_sq)
        return false;
    force = (uint32)strength;
    if ((sint32)inner_sq < (sint32)distance)
    {
        sint32 product = (sint32)(force * (outer_sq - distance));
        force = radial_span == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / radial_span);
    }
    if (min_height < height)
    {
        sint32 product = (sint32)(force * (uint32)(max_height - height));
        force = height_span == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / height_span);
    }
    return true;
}

uint32 ObjectSlot::WaterFanForceAt(const EffectOrigin &position, ObjectTranslation &output)
{
    FUNCTION_MARKER(0x000003f0, "G3L_56");
    ObjectRenderState &actor = this->state.render;
    SegmentMatrixSlot matrix = actor.matrices;
    if (!matrix.Empty())
    {
        SVECTOR relative_pos = {(sint16)((uint16)position.x - actor.pose.pos.xyz.x), (sint16)((uint16)position.y - actor.pose.pos.xyz.y), (sint16)((uint16)position.z - actor.pose.pos.xyz.z), 0};
        SVECTOR transformed;
        MATRIX inverse_rot = {};
        TransposeMatrix(game_progress.frame_buffers.MatrixSpan(matrix), &inverse_rot);
        ApplyMatrixSV(&inverse_rot, &relative_pos, &transformed);
        uint32 force;
        if (this->state.behavior.water_fan.Force(transformed.vx, transformed.vy, transformed.vz, force))
        {
            SVECTOR force_vector = {0, 0, (sint16)force, 0};
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &force_vector, &force_vector);
            output.axis[0] = (uint16)force_vector.vx;
            output.axis[1] = (uint16)force_vector.vy;
            output.axis[2] = (uint16)force_vector.vz;
            return 1;
        }
    }
    output.axis[2] = 0;
    output.axis[1] = 0;
    output.axis[0] = 0;
    return 0;
}

void ObjectSlot::WaterFanUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000598, "G3L_56");
    uint32 frame = guest_stack - 0x68;
    ObjectSlot *player = &player_lifecycle.default_slot;
    WaterFanState &actor_state = this->state.behavior.water_fan;
    sint32 upright = actor_state.upright;
    ObjectRenderState &actor = this->state.render;
    SegmentMatrixSlot matrix = actor.matrices;
    ObjectTranslation drift;
    if (upright != 0)
    {
        const ObjectPose &pose = player->state.render.pose;
        sint16 dx = (sint16)(pose.pos.xyz.x - actor.pose.pos.xyz.x);
        sint16 dy = (sint16)(pose.pos.xyz.y - actor.pose.pos.xyz.y);
        sint16 dz = (sint16)(pose.pos.xyz.z - actor.pose.pos.xyz.z);
        uint32 force;
        if (actor_state.Force(dx, dy, dz, force))
        {
            ObjectEventHandler callback = player->state.render.event_handler;
            if (!callback.Empty())
            {
                uint32 gravity = (uint32)player_lifecycle.asset.runtime.tuning.physics.gravity;
                callback.Invoke(player, game, 1006, force + gravity, frame);
            }
        }
    }
    else if (this->WaterFanForceAt(player->state.render.pose.pos.component, drift) != 0)
    {
        ObjectSlot *cur_player = &player_lifecycle.default_slot;
        ObjectEventHandler callback = cur_player->state.render.event_handler;
        if (!callback.Empty())
            callback.Invoke(cur_player, game, 1008, drift, frame);
    }
    uint32 phase = actor_state.phase;
    uint32 increment = actor_state.increment;
    phase += increment;
    sint32 particles = (sint32)(phase << 16) >> 24;
    actor_state.phase = (uint16)(phase & 0xff);
    while (particles > 0)
    {
        sint32 random_radius = (sint32)game_random.Next();
        sint32 radius = actor_state.radius;
        uint32 radial = radius == 0 ? (uint32)random_radius : (uint32)((sint64)random_radius % radius);
        sint32 random_angle = (sint32)game_random.Next();
        uint32 angle = (uint32)(random_angle % 4096);
        uint32 cosine = FixedCosine(angle);
        uint32 product = radial * cosine;
        SVECTOR offset = {};
        offset.vx = (sint16)((sint32)product >> 12);
        uint32 sine = FixedSine(angle);
        product = radial * sine;
        offset.vz = 1;
        offset.vy = (sint16)((sint32)product >> 12);
        if (upright == 0 && !matrix.Empty())
        {
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &offset, &offset);
        }
        uint16 particle_pos[3];
        particle_pos[0] = (uint16)((uint16)actor.pose.pos.xyz.x + offset.vx);
        particle_pos[1] = (uint16)((uint16)actor.pose.pos.xyz.y + offset.vy);
        particle_pos[2] = (uint16)((uint16)actor.pose.pos.xyz.z + offset.vz);
        if (upright != 0)
        {
            --particles;
            const uint16 velocity[3] = {0, 0, (uint16)actor_state.velocity};
            const uint16 acceleration[3] = {0, 0, (uint16)actor_state.acceleration};
            uint32 lifetime = (uint32)actor_state.lifetime;
            uint32 scale = actor_state.scale;
            game_progress.effect_pool.SpawnWaterFanParticle(particle_pos, velocity, acceleration, *this, lifetime, scale);
        }
        else
        {
            SVECTOR rotated_vel = {0, 0, (sint16)actor_state.velocity, 0};
            if (!matrix.Empty())
            {
                ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &rotated_vel, &rotated_vel);
            }
            const uint16 velocity[3] = {(uint16)rotated_vel.vx, (uint16)rotated_vel.vy, (uint16)rotated_vel.vz};
            const uint16 acceleration[3] = {0, 0, (uint16)actor_state.acceleration};
            uint32 lifetime = (uint32)actor_state.lifetime;
            uint32 scale = actor_state.scale;
            --particles;
            game_progress.effect_pool.SpawnWaterFanParticle(particle_pos, velocity, acceleration, *this, lifetime, scale);
        }
    }
}

void ObjectSlot::WaterFanAffect(EffectState &effect_state)
{
    FUNCTION_MARKER(0x000009d4, "G3L_56");
    WaterFanState &actor_state = this->state.behavior.water_fan;
    uint32 flags = effect_state.flags;
    effect_state.flags = flags | 0x2000;
    EffectOrigin(effect_state.position).BuildBillboardMatrix(effect_state.transform->matrix, game_progress.camera_aim.position.component, 0);
    effect_state.AdvanceMotion();
    ObjectTranslation force_vector;
    if (this->WaterFanForceAt(effect_state.position, force_vector) != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 product = (uint32)(sint16)force_vector.axis[axis] * actor_state.force_scale;
            force_vector.axis[axis] = (uint16)((sint32)product >> 12);
        }
    }
    sint32 old_x = (sint16)effect_state.motion.velocity[0];
    sint32 damping = actor_state.damping;
    uint32 damped = DampVelocityComponent(old_x, damping);
    uint32 force = force_vector.axis[0];
    sint32 old_y = (sint16)effect_state.motion.velocity[1];
    effect_state.motion.velocity[0] = (uint16)(force + damped);
    damping = actor_state.damping;
    damped = DampVelocityComponent(old_y, damping);
    force = force_vector.axis[1];
    sint32 old_z = (sint16)effect_state.motion.velocity[2];
    effect_state.motion.velocity[1] = (uint16)(force + damped);
    damping = actor_state.damping;
    damped = DampVelocityComponent(old_z, damping);
    force = force_vector.axis[2];
    effect_state.motion.velocity[2] = (uint16)(force + damped);
}
