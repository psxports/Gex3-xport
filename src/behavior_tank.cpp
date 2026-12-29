#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"
#include "level_code_registry.h"

uint32 TankState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_27");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    TankProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address))
        return 1;
    TankState &state = event_slot->state.behavior.tank;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot->state.render, settings);
            return 1;
        case 2:
            state.Cleanup(event_slot->state.render);
            return 1;
        case 3:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 4:
            pad_vibration.StopEffect(0, 0x5d50);
            return 1;
        case 0x7ea:
            state.Update(event_slot, settings, frame);
            return 1;
        case 0x7e2:
            event_slot->state.render.pose.Translate(*event_data.translation);
            return 1;
        case 0x7ed:
            game_progress.camera_tracking.CopyObjectPosition(event_slot->state.render.pose, 800);
            return 1;
        case 0x7eb:
            event_slot->state.render.pose.pos.xyz.x = (sint16)((uint16)event_slot->state.render.pose.pos.xyz.x - 700);
            state.exit_requested = 1;
            return 1;
        case 0x7f1:
        case 0x7f2:
            if (state.mode != 1)
                return 0;
            break;
        case 0x7f3:
            break;
        default:
            return 0;
    }
    sint32 z = event_slot->state.render.pose.pos.xyz.z;
    sint32 floor = player_lifecycle.default_slot.state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    if (difference >= 5)
        return 0;
    if (message != 0x7f3 && state.speed != 0)
        return 0;
    return 1;
}

void TankState::Initialize(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x0000024c, "G3L_27");
    this->mode = 0;
    this->vertical_speed = 0;
    this->slope.normal.xyz.x = 0;
    this->slope.normal.xyz.y = 0;
    this->slope.normal.xyz.z = 0;
    this->cooldown = 0;
    this->vibrating = 0;
    uint32 animation = settings.anims[2];
    uint32 flags = actor.flags;
    actor.pose.frame = 0;
    actor.flags = flags | 0x20080;
    actor.pose.animation = (uint16)animation;
}

uint32 TankState::Steer(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x000003dc, "G3L_27");
    uint32 target = 0;
    sint32 direction = 0;
    uint32 y = game_progress.raw_controls[0].axis_y;
    bool input = y != 0;
    if (!input)
        input = game_progress.raw_controls[0].axis_x != 0;
    if (input)
    {
        sint32 x = (sint32)game_progress.raw_controls[0].axis_x;
        if (x < -64)
        {
            uint32 current = (uint16)this->heading;
            uint32 step = (uint16)settings.data->turn_step;
            target = current + step;
        }
        else if (x > 64)
        {
            uint32 current = (uint16)this->heading;
            uint32 step = (uint16)settings.data->turn_step;
            target = current - step + 0x1000;
        }
        sint32 forward = (sint32)game_progress.raw_controls[0].axis_y;
        if (forward < -64)
            direction = 1;
        else if (forward > 64)
            direction = -1;
        uint32 signed_target = (uint32)(sint32)(sint16)target;
        if (signed_target != 0)
        {
            uint32 step = (uint32)settings.data->turn_step;
            StepTowardAngle(this->heading, signed_target, step);
            uint32 heading_val = (uint32)this->heading;
            step = (uint32)settings.data->body_turn_step;
            StepTowardAngle(actor.pose.angles.euler.z, heading_val, step);
        }
        if (this->vibrating == 0)
        {
            pad_vibration.StartEffect(0, 1, 0x5d50, 0x2b8, 0xffffffff, true);
            this->vibrating = 1;
        }
    }
    else if (this->vibrating != 0)
    {
        pad_vibration.StopEffect(0, 0x5d50);
        this->vibrating = 0;
    }
    this->desired_heading = (sint16)(target);
    return (uint32)direction;
}

void TankState::UpdateSpeed(uint32 input, const TankProfile &settings)
{
    FUNCTION_MARKER(0x00000540, "G3L_27");
    sint32 direction = (sint16)input;
    bool accelerate = false;
    if (direction > 0)
        accelerate = this->reversing == 0;
    else if (direction < 0)
        accelerate = this->reversing != 0;
    if (accelerate)
        accelerate = this->can_move != 0;
    if (accelerate)
    {
        sint32 count = settings.data->speed_count;
        sint32 maximum = settings.speeds.thresholds[count - 1] - 1;
        sint32 speed_val = this->speed;
        uint32 speed_bits = (uint16)this->speed;
        if (speed_val < maximum)
            this->speed = (sint16)(speed_bits + 1);
    }
    else
    {
        sint32 speed_val = this->speed;
        sint32 step = settings.data->drag;
        uint32 step_bits = (uint16)settings.data->drag;
        uint32 speed_bits = (uint16)this->speed;
        if (step < speed_val)
        {
            this->speed = (sint16)(speed_bits - step_bits);
            return;
        }
        this->speed = 0;
        if (direction < 0 && this->reversing == 0)
            this->reversing = 1;
        else
            this->reversing = 0;
    }
}

void TankState::Animate(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x00000614, "G3L_27");
    sint32 speed_val = this->speed;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (speed_val != 0)
    {
        actor.tex_time = (sint16)((uint16)actor.tex_time + 1);
        uint32 phase = (uint16)ObjectSlot::Checked(player).state.render.pose.frame & 7;
        uint32 random = game_random.Next();
        if (phase == (random & 7))
        {
            uint32 heading_val = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x600);
            actor.pose.EmitTankDust(heading_val, 16);
            heading_val = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x200);
            actor.pose.EmitTankDust(heading_val, 16);
        }
    }
    actor.AdvanceAnimationWithWrapEvent(0xffffffff);
    if ((actor.event_flags & 0x10) != 0)
    {
        actor.pose.animation = (uint16)(settings.anims[0]);
    }
}

void ObjectPose::EmitTankDust(uint32 heading, uint32 speed) const
{
    FUNCTION_MARKER(0x00000290, "G3L_27");
    SVECTOR effect_size = {0x3000, 0x3000, 0x3000, 0};
    uint32 resource = named_res.Get(ResourcePuffa);
    if (resource == 0)
        return;
    heading = (uint32)(sint32)(sint16)heading;
    uint32 cosine = FixedCosine(heading);
    uint32 x = (uint32)((sint32)(cosine * speed) >> 12);
    uint32 sine = FixedSine(heading);
    uint32 y = (uint32)((sint32)(sine * speed) >> 12);
    uint32 random = game_random.Next();
    uint32 origin = (uint16)this->pos.xyz.x;
    SVECTOR effect_pos;
    effect_pos.vx = (sint16)(origin + x * 8 + (random & 31) - 7);
    random = game_random.Next();
    origin = (uint16)this->pos.xyz.y;
    effect_pos.vy = (sint16)(origin + y * 8 + (random & 31) - 7);
    random = game_random.Next();
    origin = (uint16)this->pos.xyz.z;
    effect_pos.vz = (sint16)(origin + (random & 15) + 5);
    effect_pos.pad = 0;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, model, 20);
    if (effect != 0)
    {
        EffectPool::SetPairVelocity(effect, x, y, 8, effect->links.address);
        EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, 0);
    }
}

void TankState::AlignToSlope(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x000006ec, "G3L_27");
    const sint16 default_n[4] = {0, 0, 4096, 0};
    ObjectSlot *player = game_progress.level_bindings.player;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    const sint16 *normal = default_n;
    if (difference < 65)
    {
        player = game_progress.level_bindings.player;
        normal = ObjectSlot::Checked(player).state.render.surface_n.component;
    }
    this->slope.Align(normal, actor.pose.angles.component, settings.data->slope_step);
}

void TankState::Move(ObjectSlot *event_slot, const TankProfile &settings)
{
    FUNCTION_MARKER(0x00000a18, "G3L_27");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 input = this->Steer(actor, settings);
    player_lifecycle.asset.runtime.movement.input_heading = (sint16)(input);
    this->UpdateSpeed((uint32)(sint32)(sint16)input, settings);
    if (this->can_move != 0)
    {
        this->speed_idx = settings.speeds.Index(this->speed);
        uint32 stride = settings.speeds.strides[this->speed_idx];
        const ObjectTranslation delta = actor.pose.MoveOnSlope(this->heading, (sint16)(this->reversing != 0 ? stride : 0u - stride));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            player_lifecycle.asset.runtime.travel.displacement.component[axis] = (sint16)delta.axis[axis];
        }
    }
    this->AlignToSlope(actor, settings);
    this->Animate(actor, settings);
}

void TankState::CheckFooting(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000bf4, "G3L_27");
    uint32 frame = guest_stack - 0x68;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 velocity = this->vertical_speed;
    this->can_move = 1;
    if (velocity != 0)
    {
        uint32 heading_val = (uint32)this->heading - 0x400;
        uint32 cosine = FixedCosine(heading_val);
        player = &player_lifecycle.default_slot;
        uint32 coord = (uint16)player->state.render.pose.pos.xyz.x;
        ray_end[0] = (sint16)(coord + (uint32)((sint32)(cosine * 96) >> 12));
        heading_val = (uint32)this->heading - 0x400;
        uint32 sine = FixedSine(heading_val);
        player = &player_lifecycle.default_slot;
        coord = (uint16)player->state.render.pose.pos.xyz.y;
        ray_end[1] = (sint16)(coord + (uint32)((sint32)(sine * 96) >> 12));
        ray_end[2] = (sint16)((uint16)player->state.render.pose.pos.xyz.z);
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                ray_origin[axis] = ray_end[axis];
            }
        }
        query.flags = 31;
        query.point = ray_end;
        query.origin = ray_origin;
        uint32 bottom = (uint16)ray_end[2];
        uint32 top = (uint16)ray_origin[2];
        query.source = player;
        ray_origin[2] = (sint16)(top + 128);
        ray_end[2] = (sint16)(bottom - 256);
        uint32 flags = player->state.render.flags;
        player->state.render.flags = flags | 0x40;
        col_state.QueryObjectBuckets(query, &game_progress, frame);
        player = &player_lifecycle.default_slot;
        player->state.render.flags = player->state.render.flags & 0xffffffbf;
        if (query.kind == 3 && query.normal.xyz.z < 3800)
        {
            uint32 face = query.primitive;
            uint32 material = level_res.CollisionFace(face).material;
            if ((game_progress.level_bindings.Level().SurfaceMaterial(material).flags & 8) == 0)
                this->can_move = 0;
        }
    }
    const SavedGroundQuery &ground = player_lifecycle.ground_query;
    uint32 face = ground.primitive;
    bool blocked_val = false;
    if (face != 0)
    {
        if (ground.normal.xyz.z >= 3801)
            blocked_val = true;
        else
        {
            uint32 material = ground.FootingMaterial();
            blocked_val = (game_progress.level_bindings.Level().SurfaceMaterial(material).flags & 8) != 0;
        }
    }
    this->blocked = (uint8)(blocked_val ? 1 : 0);
}

void TankState::FollowPlatform(ObjectSlot *event_slot, const TankProfile &settings)
{
    FUNCTION_MARKER(0x00000de4, "G3L_27");
    if (this->blocked != 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = player->state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    if (difference >= 5)
        return;
    player = &player_lifecycle.default_slot;
    uint32 scale = settings.data->platform_scale;
    sint16 movement[3];
    ComputeSlopeMovement(player->state.render.surface_n.component, movement, scale);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 coord = (uint16)actor.pose.pos.component[axis];
        uint32 change = (uint16)movement[axis];
        actor.pose.pos.component[axis] = (sint16)(coord + change);
    }
}

void TankState::UpdateIdle(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x00000ea0, "G3L_27");
    uint32 animation = settings.anims[1];
    actor.pose.frame = 0;
    actor.pose.animation = (uint16)animation;
    this->fired = 0;
}

void TankState::UpdateGroundMotion(ObjectRenderState &actor, const TankProfile &settings)
{
    FUNCTION_MARKER(0x000010ac, "G3L_27");
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 player_z = player->state.render.pose.pos.xyz.z;
    sint32 floor = player->state.render.ground_pos.xyz.z;
    if (player_z - 64 < floor && floor < player_z + 256)
    {
        sint32 difference = actor.pose.pos.xyz.z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference >= 5)
        {
            player = &player_lifecycle.default_slot;
            actor.pose.pos.xyz.z = (sint16)((uint16)player->state.render.ground_pos.xyz.z);
        }
        this->vertical_speed = 0;
    }
    else
    {
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 velocity = (uint16)this->vertical_speed;
        actor.pose.pos.xyz.z = (sint16)(z + velocity);
        velocity = (uint16)this->vertical_speed;
        uint32 gravity = settings.data->gravity;
        this->vertical_speed = (sint16)(velocity + gravity);
    }
    if (this->vertical_speed < -100)
        this->vertical_speed = (sint16)(0xff9c);
}

void ObjectSlot::FireTankShell(const TankProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ebc, "G3L_27");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = this->state.render;
    sint16 launch_pos[3];
    const bool projected = !actor.matrices.Empty();
    if (projected)
    {
        SVECTOR muzzle;
        memcpy(&muzzle, settings.data->muzzle.component, sizeof(settings.data->muzzle.component));
        muzzle.pad = (sint16)settings.data->cooldown;
        actor.ProjectMuzzle(muzzle, launch_pos);
    }
    uint32 resource = level_res.FindByName(settings.data->shell_name);
    if (resource != 0)
    {
        ObjectSlot *shot = ObjectPool::SpawnResourceObject(this, resource, frame);
        if (shot != 0)
        {
            uint32 heading = (uint16)actor.pose.angles.euler.z;
            uint32 turn = settings.data->shell_turn;
            ObjectRenderState &projectile = shot->state.render;
            if (projected)
            {
                memcpy(projectile.pose.pos.component, launch_pos, sizeof(launch_pos));
                memcpy(projectile.prev_pose.pos.component, launch_pos, sizeof(launch_pos));
            }
            CannonShell &shell = shot->state.behavior.shell;
            uint32 zero_c = FixedCosine(0);
            heading = (uint32)(sint32)(sint16)(heading + turn);
            uint32 cosine = FixedCosine(heading);
            uint32 speed = (uint32)settings.data->shell_speed;
            uint32 lateral = (uint32)((sint32)(speed * zero_c) >> 12);
            shell.velocity[0] = (uint32)((sint32)(lateral * cosine) >> 12);
            zero_c = FixedCosine(0);
            uint32 sine = FixedSine(heading);
            speed = (uint32)settings.data->shell_speed;
            lateral = (uint32)((sint32)(speed * zero_c) >> 12);
            shell.velocity[1] = (uint32)((sint32)(lateral * sine) >> 12);
            sine = FixedSine(0);
            speed = (uint32)settings.data->shell_speed;
            uint32 vertical = (uint32)((sint32)(speed * sine) >> 12);
            shell.acceleration = 0;
            shell.minimum_vel = 0;
            shell.lifetime = 500;
            shell.velocity[2] = vertical;
            resource = level_res.FindByName(settings.data->trail_name);
            shell.trail_res = resource;
            shell.trail_interval = (uint32)settings.data->trail_interval;
        }
    }
    if (!projected)
        return;
    resource = level_res.FindByName(settings.data->flash_name);
    if (resource != 0)
    {
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(launch_pos, model, 0xffffffff);
        if (effect != 0)
        {
            sint16 scale_x = settings.data->flash_scale.xyz.x;
            sint16 scale_z = settings.data->flash_scale.xyz.z;
            EffectPool::ScalePair(effect, scale_x, scale_z, 0);
        }
    }
}

void TankState::UpdateRide(ObjectSlot *event_slot, const TankProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001174, "G3L_27");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = ObjectSlot::Checked(player).state.render.flags;
    const ControllerButtons *controls = (flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    ObjectSlot::Checked(player);
    this->CheckFooting(frame);
    this->Move(event_slot, settings);
    this->UpdateGroundMotion(ObjectSlot::Checked(event_slot).state.render, settings);
    this->FollowPlatform(event_slot, settings);
    bool cooling = this->cooldown > 0;
    if (!cooling)
    {
        uint32 animation = actor.pose.animation;
        cooling = animation == settings.anims[1];
    }
    if (cooling)
        this->cooldown = (sint16)((uint16)this->cooldown - 1);
    else if ((controls->pressed & 0x20) != 0)
    {
        this->cooldown = (sint16)(settings.data->cooldown);
        this->UpdateIdle(ObjectSlot::Checked(event_slot).state.render, settings);
    }
    uint32 animation = actor.pose.animation;
    if (animation == settings.anims[1])
    {
        sint32 current = actor.pose.frame;
        sint32 firing_frame = settings.data->firing_frame;
        if (current >= firing_frame && this->fired == 0)
        {
            ObjectSlot::Checked(event_slot).FireTankShell(settings, frame);
            this->fired = 1;
        }
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        ObjectSlot::Checked(player).state.render.pose.pos.component[axis] = actor.pose.pos.component[axis];
    }
    if (game_progress.cur_level - 11u < 5)
        return;
    bool exit = (controls->pressed & 0x40) != 0;
    if (!exit)
        exit = this->exit_requested != 0;
    if (!exit)
        return;
    this->mode = 2;
    this->cleanup_timer = 15;
    this->speed = 0;
    animation = settings.anims[2];
    ObjectSlot *cur_player = &player_lifecycle.default_slot;
    actor.pose.frame = 0;
    actor.pose.animation = (uint16)animation;
    ObjectSlot::Checked(cur_player).state.render.pose.angles.euler.x = 0;
    ObjectSlot::Checked(cur_player).state.render.pose.angles.euler.y = 0;
    cur_player = game_progress.level_bindings.player;
    ObjectSlot::Checked(cur_player).state.render.flags &= 0xfffff7ff;
    uint32 heading_val = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400;
    uint32 cosine = FixedCosine(heading_val);
    uint32 component = (uint32)((sint32)cosine >> 5);
    uint32 half = (uint32)((sint32)(component + (cosine >> 31)) >> 1);
    heading_val = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400;
    ObjectSlot::Checked(player).state.behavior.player.velocity[0] = component + half;
    uint32 sine = FixedSine(heading_val);
    component = (uint32)((sint32)sine >> 5);
    half = (uint32)((sint32)(component + (sine >> 31)) >> 1);
    ObjectSlot::Checked(player).state.behavior.player.velocity[1] = component + half;
    if (this->exit_requested != 0)
    {
        uint32 x = ObjectSlot::Checked(player).state.behavior.player.velocity[0];
        uint32 y = ObjectSlot::Checked(player).state.behavior.player.velocity[1];
        half = (uint32)((sint32)(x + (x >> 31)) >> 1);
        x += half;
        half = (uint32)((sint32)(y + (y >> 31)) >> 1);
        y += half;
        ObjectSlot::Checked(player).state.behavior.player.velocity[0] = x;
        ObjectSlot::Checked(player).state.behavior.player.velocity[1] = y;
    }
    ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 150;
    player_lifecycle.objects.mount = 0;
    uint32 vertical = ObjectSlot::Checked(player).state.behavior.player.velocity[2];
    uint32 z = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.z = (sint16)(z + vertical * 2);
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    uint32 player_flags = motion_state.flags;
    motion_state.flags = (uint16)(player_flags & 0xfffe);
    this->exit_requested = 0;
    pad_vibration.StopEffect(0, 0x5d50);
}

void TankState::Update(ObjectSlot *event_slot, const TankProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001478, "G3L_27");
    uint32 frame = guest_stack - 0x20;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    sint32 mode_val = this->mode;
    if (mode_val != 1)
    {
        if (mode_val == 0 || mode_val == 3)
            this->exit_requested = 0;
        return;
    }
    ObjectSlot *player = &player_lifecycle.default_slot;
    actor.CopyTerrainContact(player->state.render);
    ObjectSlot *active_player = game_progress.level_bindings.player;
    ObjectSlot::Checked(active_player).state.render.flags |= 0x800;
    this->UpdateRide(event_slot, settings, frame);
    player = &player_lifecycle.default_slot;
    uint32 heading_val = (uint16)actor.pose.angles.euler.z;
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    motion_state.heading.requested = (sint16)(heading_val);
    motion_state.heading.current = (sint16)(heading_val);
    player->state.render.pose.angles.euler.z = (sint16)heading_val;
}

void TankState::Cleanup(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00001564, "G3L_27");
    actor.event_flags = actor.event_flags & 0xffffffef;
    if (this->mode == 2)
    {
        uint32 timer = this->cleanup_timer - 1;
        this->cleanup_timer = (uint8)(timer);
        if ((timer & 255) == 0)
            this->mode = 0;
    }
}

void TankState::Collide(ObjectSlot *event_slot, GameProgress *game, const TankProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000015ac, "G3L_27");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 mode_val = this->mode;
    ContactParticipant other = event_packet.other;
    bool skip_player_check = mode_val == 0 && !other.Matches(player);
    if (mode_val == 0 && other.Matches(player) && ObjectSlot::Checked(player).state.behavior.player.action != 0x4000000)
    {
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind == 1)
        {
            uint32 desc = event_packet.other_prim;
            if (level_res.ContactSphere(desc).id == 0)
            {
                this->mode = (sint16)(kind);
                this->heading = (sint16)((uint16)actor.pose.angles.euler.z);
                uint32 animation = settings.anims[2];
                actor.pose.frame = 0;
                actor.pose.animation = (uint16)animation;
                player_lifecycle.LinkObject(event_slot);
                player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(0);
                this->exit_requested = 0;
                return;
            }
        }
    }
    if (!skip_player_check && other.Matches(&player_lifecycle.default_slot))
        return;
    if (other.Empty())
        return;
    if (other.Matches(player_lifecycle.objects.ptbug))
        return;
    ObjectSlot &other_recipient = other.RequireSlot();
    uint32 resource = other_recipient.state.render.resource;
    if (resource != 0)
    {
        const uint8 *name = level_res.Name(level_res.Resource(resource)->name);
        if (memcmp(name, "remred__", 8) == 0)
            return;
    }
    if (event_packet.RequiresSeparation(ContactPacket::AlwaysSeparate))
    {
        const ObjectTranslation separation = ObjectTranslation::FromVector(event_packet.delta);
        actor.pose.Translate(separation);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(separation);
        if (this->mode != 0)
        {
            player = &player_lifecycle.default_slot;
            ObjectSlot::Checked(player).state.render.pose.Translate(separation);
            player->state.render.TranslateSegmentMatrices(separation);
        }
    }
    ObjectEventHandler target = other_recipient.state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(&other_recipient, game, 0x7e7, 0, frame);
        target = other_recipient.state.render.event_handler;
        if (!target.Empty())
        {
            player = &player_lifecycle.default_slot;
            target.Invoke(&other_recipient, game, 0x7da, player->links.token, frame);
        }
    }
}
