#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "script_suspension.h"

uint32 LennyBState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_78");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).LennyBInitialize(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).LennyBUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).LennyBCollide(game, frame);
            return 1;
        case 9:
            ObjectSlot::Checked(event_slot).LennyBActivate();
            return 1;
        default:
            return 0;
    }
}

void LennyBState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x00000094, "G3L_78");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 1:
            {
                minimum = command.parameters[0];
                maximum = command.parameters[1];
                uint32 wake = (uint32)command.parameters[2];
                wake_distance_sq = (sint32)(wake * wake);
                uint32 sleep = (uint32)command.parameters[3];
                sleep_distance_sq = (sint32)(sleep * sleep);
                break;
            }
            case 0x87:
            {
                sequence = command.parameters.ScriptAddress();
                break;
            }
            case 0x88:
            case 0x31:
            case 0x55:
            {
                sint32 scaled = (sint32)((uint32)command.parameters[0] << 12);
                sint16 angle = (sint16)(scaled / 3600);
                if (kind == 0x88)
                    trigger_yaw = angle;
                else if (kind == 0x31)
                    turn_step = angle;
                else
                    spin = angle;
                break;
            }
            case 0x5a:
                command.parameters.CopyVector(muzzle_offset.component);
                break;
            case 0x52:
            {
                uint32 data = command.payload;
                uint32 resource = level_res.FindByCommandName(data);
                projectile = resource;
                break;
            }
            case 0x5b:
                fire_frame = command.parameters[0];
                break;
            case 0x5c:
                bone = command.parameters[0];
                break;
            case 0x76:
                gravity = command.parameters[0];
                break;
            case 0x9d:
                speed = command.parameters[0];
                break;
            case 0x89:
                speed = (sint16)(0u - (uint16)command.parameters[0]);
                break;
            case 0x8e:
                prediction_scale = command.parameters[0];
                break;
            case 0xa0:
                spin_axis = command.parameters[0];
                break;
            case 0x69:
                health = command.parameters[0];
                break;
        }
    }
}

void ObjectSlot::LennyBInitialize(uint32)
{
    FUNCTION_MARKER(0x000003d0, "G3L_78");
    LennyBState &actor_state = this->state.behavior.lenny_b;
    actor_state.wake_distance_sq = 0x005f5e10;
    actor_state.sleep_distance_sq = 0x00895440;
    actor_state.sequence = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    actor_state.turn_step = 0x5b;
    actor_state.muzzle_offset.xyz.z = 0x4b0;
    actor_state.fire_frame = 10;
    actor_state.gravity = -7;
    actor_state.minimum = 0x280;
    actor_state.maximum = 0xa00;
    actor_state.speed = 0x50;
    actor_state.spin_axis = 2;
    actor_state.activated = 0;
    actor_state.muzzle_offset.xyz.x = 0;
    actor_state.muzzle_offset.xyz.y = 0;
    actor_state.bone = 0;
    actor_state.fired = 0;
    actor_state.prediction_scale = 0;
    actor_state.spin = 0;
    actor_state.health = 3;
    actor_state.saved_health = 0;
    actor_state.trigger_yaw = (sint16)yaw;
    actor_state.initial_yaw = (sint16)yaw;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    actor_state.Configure(commands);
    commands = actor.custom_data;
    if (commands != 0)
    {
        PlacementCommandHeader &placement = LevelPlacement::Checked(actor.placement).CommandHeader();
        if (placement.kind == 0)
        {
            actor_state.saved_health = placement.BindHealth(actor_state.health);
        }
        commands = actor.custom_data;
        actor_state.Configure(commands);
    }
    resource = actor.resource;
    actor_state.mode = 6;
    actor.pose.animation = 1;
    uint32 length = (uint16)level_res.Resource(resource)->AnimationAt(1).frame_count;
    actor.pose.frame = (sint16)(length - 1);
}

void PlayerLifecycle::PredictLennyBAim(sint16 (&output)[3], uint32 factor)
{
    FUNCTION_MARKER(0x0000052c, "G3L_78");
    ObjectSlot *player = &this->default_slot;
    uint32 index = (uint32)this->asset.runtime.movement.speed_idx;
    const PlayerSpeedCurve &table = this->asset.active_speeds->horizontal;
    uint32 sample = (uint32)table[(sint32)index];
    uint32 product = sample * (uint32)(sint32)(sint16)factor;
    uint32 yaw = (uint16)player->state.render.pose.angles.euler.z;
    uint32 heading = (uint32)(sint32)(sint16)(yaw - 0x400);
    uint32 distance = (uint32)((sint32)product >> 8);
    uint32 cosine = FixedCosine(heading);
    product = distance * cosine;
    player = &this->default_slot;
    uint32 x = (uint16)player->state.render.ground_pos.xyz.x;
    output[0] = (sint16)(x + (uint32)((sint32)product >> 12));
    uint32 sine = FixedSine(heading);
    product = distance * sine;
    player = &this->default_slot;
    uint32 y = (uint16)player->state.render.ground_pos.xyz.y;
    output[1] = (sint16)(y + (uint32)((sint32)product >> 12));
    uint32 z = (uint16)player->state.render.ground_pos.xyz.z;
    output[2] = (sint16)z;
}

void ObjectSlot::LennyBUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000604, "G3L_78");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x60;
    LennyBState &actor_state = this->state.behavior.lenny_b;
    uint32 mode = actor_state.mode;
    if (mode >= 8)
        return;
    switch (mode)
    {
        case 0:
        case 1:
        {
            uint32 distance = 0;
            uint32 dx = 0;
            uint32 dy = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.component[axis];
                uint32 own = (uint16)actor.pose.pos.component[axis];
                uint32 delta = other - own;
                uint32 signed_delta = (uint32)(sint32)(sint16)delta;
                distance += signed_delta * signed_delta;
                if (axis == 0)
                    dx = signed_delta;
                else if (axis == 1)
                    dy = signed_delta;
            }
            if (mode == 0)
            {
                uint32 heading = AngleFromXY(dy, dx);
                uint32 step = (uint32)actor_state.turn_step;
                StepTowardAngle(this->state.render.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
            }
            sint32 radius = actor_state.sleep_distance_sq;
            if (radius < (sint32)distance)
            {
                actor_state.mode = 5;
                return;
            }
            if (mode == 0)
            {
                if (actor_state.activated != 0)
                    actor_state.mode = 1;
                return;
            }
            uint32 yaw = (uint32)actor_state.trigger_yaw;
            uint32 step = (uint32)actor_state.turn_step;
            if (StepTowardAngle(this->state.render.pose.angles.euler.z, yaw, step) == 0)
                return;
            uint32 sequence = actor_state.sequence;
            if (sequence != 0)
                script_suspension.RunObjectScript(this, sequence + 4, frame);
            actor_state.mode = 2;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            actor_state.activated = 0;
            return;
        }
        case 2:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
                actor_state.mode = 3;
            return;
        }
        case 3:
        {
            uint32 other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
            uint32 own = (uint16)actor.pose.pos.xyz.x;
            uint32 dx = other - own;
            other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
            own = (uint16)actor.pose.pos.xyz.y;
            uint32 dy = other - own;
            uint32 heading = AngleFromXY((uint32)(sint32)(sint16)dy, (uint32)(sint32)(sint16)dx);
            uint32 step = (uint32)actor_state.turn_step;
            uint32 aligned = StepTowardAngle(this->state.render.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
            if (aligned != 0)
            {
                actor_state.mode = 4;
                actor.pose.animation = 1;
                actor.pose.frame = 0;
                actor_state.fired = 0;
            }
            return;
        }
        case 4:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if (actor_state.fired == 0)
            {
                uint32 other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
                uint32 own = (uint16)actor.pose.pos.xyz.x;
                uint32 dx = other - own;
                other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
                own = (uint16)actor.pose.pos.xyz.y;
                uint32 dy = other - own;
                uint32 heading = AngleFromXY((uint32)(sint32)(sint16)dy, (uint32)(sint32)(sint16)dx);
                uint32 step = (uint32)actor_state.turn_step;
                StepTowardAngle(this->state.render.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
                sint32 anim_frame = actor.pose.frame;
                sint32 fire_frame = actor_state.fire_frame;
                if (anim_frame >= fire_frame)
                {
                    uint32 resource = actor_state.projectile;
                    actor_state.fired = 1;
                    if (resource != 0)
                    {
                        ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
                        if (projectile != 0)
                        {
                            uint32 bone = (uint32)actor_state.bone;
                            const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance((sint32)bone));
                            ObjectPose &shot = projectile->state.render.pose;
                            shot.RotateSegmentOffset(seg.m, actor_state.muzzle_offset.component);
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                shot.pos.component[axis] = (sint16)((uint16)shot.pos.component[axis] + (uint16)seg.t[axis]);
                            }
                            const ProjectileVector acceleration = {0, 0, (sint16)actor_state.gravity};
                            ObjectSlot &projectile_recipient = *projectile;
                            ObjectEventHandler callback = projectile_recipient.state.render.event_handler;
                            if (!callback.Empty())
                                callback.Invoke(&projectile_recipient, game, 0x7e0, acceleration, frame);
                            uint32 factor = (uint32)actor_state.prediction_scale;
                            sint16 aim[3];
                            player_lifecycle.PredictLennyBAim(aim, factor);
                            uint32 speed = (uint32)actor_state.speed;
                            uint32 gravity = (uint32)actor_state.gravity;
                            uint32 minimum = (uint32)actor_state.minimum;
                            uint32 maximum = (uint32)actor_state.maximum;
                            LaunchVelocity launch;
                            if (launch.Calculate(shot.pos.component, aim, speed, gravity, minimum, maximum) == 0)
                            {
                                launch.horizontal = 0;
                                launch.vertical = 500;
                            }
                            uint32 target_y = (uint32)aim[1];
                            uint32 projectile_y = (uint32)shot.pos.xyz.y;
                            uint32 target_x = (uint32)aim[0];
                            uint32 projectile_x = (uint32)shot.pos.xyz.x;
                            uint32 projectile_heading = AngleFromXY(target_y - projectile_y, target_x - projectile_x);
                            callback = projectile->state.render.event_handler;
                            shot.angles.euler.z = (sint16)(projectile_heading + 0x400);
                            if (!callback.Empty())
                            {
                                callback.Invoke(projectile, game, 0x7e9, launch, frame);
                                callback = projectile->state.render.event_handler;
                                if (!callback.Empty())
                                {
                                    uint32 value = (uint32)actor_state.spin;
                                    callback.Invoke(projectile, game, 0x7d8, value, frame);
                                    callback = projectile->state.render.event_handler;
                                    if (!callback.Empty())
                                    {
                                        value = (uint32)actor_state.spin_axis;
                                        callback.Invoke(projectile, game, 0x7f0, value, frame);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 distance = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.component[axis];
                uint32 own = (uint16)actor.pose.pos.component[axis];
                uint32 delta = other - own;
                uint32 signed_delta = (uint32)(sint32)(sint16)delta;
                distance += signed_delta * signed_delta;
            }
            sint32 radius = actor_state.sleep_distance_sq;
            actor_state.mode = radius < (sint32)distance ? 5 : 0;
            return;
        }
        case 5:
        {
            uint32 yaw = (uint32)actor_state.initial_yaw;
            uint32 step = (uint32)actor_state.turn_step;
            if (StepTowardAngle(this->state.render.pose.angles.euler.z, yaw, step) != 0)
                actor_state.mode = 6;
            return;
        }
        case 6:
        {
            uint32 distance = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 other = (uint16)player_lifecycle.default_slot.state.render.pose.pos.component[axis];
                uint32 own = (uint16)actor.pose.pos.component[axis];
                uint32 delta = other - own;
                uint32 signed_delta = (uint32)(sint32)(sint16)delta;
                distance += signed_delta * signed_delta;
            }
            sint32 radius = actor_state.wake_distance_sq;
            if ((sint32)distance < radius)
                actor_state.mode = 0;
            return;
        }
        case 7:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 resource = actor.resource;
                actor_state.mode = 0;
                actor.pose.animation = 1;
                uint32 length = (uint16)level_res.Resource(resource)->AnimationAt(1).frame_count;
                actor.pose.frame = (sint16)(length - 1);
            }
            return;
        }
        default:
            return;
    }
}

void ObjectSlot::LennyBCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000d90, "G3L_78");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    ContactPacket &event_packet = this->contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    if (classes.recipient - 6u < 4)
    {
        uint32 kind = classes.other;
        if (kind == 9 || kind - 3u < 3)
        {
            player_lifecycle.ReceiveHit(this, game, frame);
            return;
        }
    }
    if (classes.other - 6u >= 4)
        return;
    uint32 kind = classes.recipient;
    if (kind != 9 && kind - 3u >= 3)
        return;
    LennyBState &actor_state = this->state.behavior.lenny_b;
    uint32 mode = actor_state.mode;
    if (mode == 7 || mode == 8)
        return;
    if (mode - 2 < 2 || (mode == 4 && actor_state.fired == 0))
    {
        uint32 resource = actor_state.projectile;
        if (resource != 0)
        {
            ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
            if (projectile != 0)
            {
                uint32 bone = (uint32)actor_state.bone;
                const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance((sint32)bone));
                ObjectPose &shot = projectile->state.render.pose;
                shot.RotateSegmentOffset(seg.m, actor_state.muzzle_offset.component);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    shot.pos.component[axis] = (sint16)((uint16)shot.pos.component[axis] + (uint16)seg.t[axis]);
                }
                const ProjectileVector acceleration = {0, 0, (sint16)actor_state.gravity};
                ObjectSlot &projectile_recipient = *projectile;
                ObjectEventHandler callback = projectile_recipient.state.render.event_handler;
                if (!callback.Empty())
                    callback.Invoke(&projectile_recipient, game, 0x7e0, acceleration, frame);
                const LaunchVelocity launch = {20, 0};
                callback = projectile->state.render.event_handler;
                if (!callback.Empty())
                {
                    callback.Invoke(projectile, game, 0x7e9, launch, frame);
                    callback = projectile->state.render.event_handler;
                    if (!callback.Empty())
                    {
                        callback.Invoke(projectile, game, 0x7d8, 25, frame);
                        callback = projectile->state.render.event_handler;
                        if (!callback.Empty())
                            callback.Invoke(projectile, game, 0x7f0, 2, frame);
                    }
                }
            }
        }
    }
    uint32 health = (uint16)actor_state.health;
    sint16 *persisted = actor_state.saved_health;
    actor_state.health = (sint16)(health - 1);
    if (persisted != 0)
        *persisted = (sint16)(health - 1);
    if (actor_state.health <= 0)
    {
        actor_state.mode = 8;
        this->StartDestruction(0, 0, frame);
    }
    else
    {
        actor_state.mode = 7;
        actor.pose.animation = 2;
        actor.pose.frame = 0;
    }
}

uint32 ObjectSlot::LennyBActivate()
{
    FUNCTION_MARKER(0x00001118, "G3L_78");
    this->state.behavior.lenny_b.activated = 1;
    return 1;
}
