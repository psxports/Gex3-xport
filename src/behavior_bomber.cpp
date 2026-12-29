#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 BomberState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_58");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).BomberInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).BomberUpdate(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).BomberCollide();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::BomberConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x0000007c, "G3L_58");
    BomberState &actor_state = this->state.behavior.bomber;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        uint32 kind = (uint32)(sint32)(sint16)(command.kind - 1);
        if (kind >= 0xa8)
            continue;
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = command.payload - file.address;
        if (!file.data || offset > file.bytes || command.size > file.bytes - offset)
            abort();
        if (kind == 95)
        {
            actor_state.path = command.payload;
            actor_state.point_count = (sint16)((sint16)command.size / 6);
            continue;
        }
        if (kind == 81)
        {
            if (command.size < 8)
                abort();
            actor_state.projectile = level_res.FindByCommandName(command.payload);
            continue;
        }
        if (kind != 0 && kind != 48 && kind != 84 && kind != 166 && kind != 167 && kind != 89 && kind != 149 && kind != 91 && kind != 90 && kind != 117 && kind != 141 && kind != 93 && kind != 60 && kind != 104 && kind != 156 && kind != 136 && kind != 159)
            continue;
        uint32 required = kind == 0 ? 8 : kind == 89 ? 6 : kind == 149 ? 4 : 2;
        if (command.size < required)
            abort();
        sint16 value = command.parameters[0];
        switch (kind)
        {
            case 0:
                actor_state.minimum = value;
                actor_state.maximum = command.parameters[1];
                for (uint32 axis = 0; axis < 2; ++axis)
                {
                    uint32 radius = (uint32)command.parameters[2 + axis];
                    actor_state.radius_squared[axis] = (sint32)(radius * radius);
                }
                break;
            case 48:
            case 84:
            case 166:
            case 167:
            {
                sint16 angle = (sint16)((sint32)((uint32)value << 12) / 3600);
                if (kind == 48)
                    actor_state.turn_step = angle;
                else if (kind == 84)
                    actor_state.spin = angle;
                else if (kind == 166)
                    actor_state.deflection_limit = angle;
                else
                    actor_state.deflection_factor = angle;
                break;
            }
            case 89:
                command.parameters.CopyVector(actor_state.offset.component);
                break;
            case 149:
                actor_state.start_frame = value;
                actor_state.end_frame = command.parameters[1];
                break;
            case 91:
                actor_state.bone = value;
                break;
            case 90:
                actor_state.fire_frame = value;
                break;
            case 117:
                actor_state.gravity = value;
                break;
            case 141:
                actor_state.lead = value;
                break;
            case 93:
                actor_state.delay = value;
                break;
            case 60:
                actor_state.shots = value;
                break;
            case 104:
                actor_state.health = value;
                break;
            case 156:
                actor_state.speed = value;
                break;
            case 136:
                actor_state.speed = (sint16)-value;
                break;
            case 159:
                actor_state.spin_axis = value;
                break;
        }
    }
}

void ObjectSlot::BomberInitialize()
{
    FUNCTION_MARKER(0x0000039c, "G3L_58");
    BomberState &actor_state = this->state.behavior.bomber;
    actor_state.radius_squared[0] = 0x005f5e10;
    actor_state.turn_step = 0x5b;
    actor_state.offset.xyz.z = 0x4b0;
    actor_state.fire_frame = 10;
    actor_state.gravity = -7;
    actor_state.maximum = 32000;
    actor_state.delay = 30;
    actor_state.shots = 1;
    actor_state.end_frame = 1;
    actor_state.health = 3;
    actor_state.speed = 0x50;
    actor_state.radius_squared[1] = 0x00895440;
    actor_state.offset.xyz.x = 0;
    actor_state.offset.xyz.y = 0;
    actor_state.bone = 0;
    actor_state.minimum = 0;
    actor_state.fired = 0;
    actor_state.lead = 0;
    actor_state.path = 0;
    actor_state.start_frame = 0;
    actor_state.saved_health = 0;
    actor_state.spin = 0;
    actor_state.spin_axis = 2;
    actor_state.deflection_factor = 0;
    actor_state.deflection_limit = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->BomberConfigure(commands);
    commands = actor.custom_data;
    if (commands != 0)
    {
        PlacementCommandHeader &placement = LevelPlacement::Checked(actor.placement).CommandHeader();
        if (placement.kind == 0)
        {
            actor_state.saved_health = placement.BindHealth(actor_state.health);
            commands += 4;
        }
        this->BomberConfigure(commands);
    }
    actor_state.mode = 4;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    uint32 source = actor_state.path;
    if (source != 0)
    {
        actor_state.start_idx = 0;
        const PatrolPoint &point = PatrolPoint::FromLevel(source, 0, actor_state.point_count);
        actor.pose.pos = point.position;
    }
    sint32 end_frame = actor_state.end_frame;
    sint32 start_frame = actor_state.start_frame;
    sint32 duration = end_frame - start_frame;
    uint32 step = duration == 0 ? 0xffffffff : (uint32)(4096 / duration);
    actor_state.phase_step = (sint16)(step);
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    actor_state.home_yaw = (sint16)(yaw);
}

void PlayerLifecycle::PredictBomberAim(sint16 (&output)[3], uint32 factor)
{
    FUNCTION_MARKER(0x00000538, "G3L_58");
    ObjectSlot *player = &this->default_slot;
    uint32 index = (uint32)this->asset.runtime.movement.speed_idx;
    const PlayerSpeedCurve &table = this->asset.active_speeds->horizontal;
    uint32 sample = (uint32)table[(sint32)index];
    uint32 product = sample * (uint32)(sint32)(sint16)factor;
    uint32 yaw = (uint16)player->state.render.pose.angles.euler.z;
    uint32 heading = (uint32)(sint32)(sint16)(yaw - 0x400);
    uint32 distance = (uint32)((sint32)product >> 2);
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

void ObjectSlot::BomberUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000610, "G3L_58");
    BomberState &actor_state = this->state.behavior.bomber;
    uint32 frame = guest_stack - 0x58;
    uint32 mode = actor_state.mode;
    if (mode >= 8)
        return;
    ObjectRenderState &actor = this->state.render;
    uint32 flags;
    switch (mode)
    {
        case 0:
        {
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 index = (uint16)actor_state.end_idx;
                actor_state.start_idx = (sint16)(index);
                const PatrolPoint &point = PatrolPoint::FromLevel(actor_state.path, actor_state.start_idx, actor_state.point_count);
                actor.pose.pos = point.position;
                goto EnterWait;
            }
            sint32 anim_frame = actor.pose.frame;
            sint32 start_frame = actor_state.start_frame;
            if (anim_frame < start_frame)
                return;
            const PatrolPoint &end = PatrolPoint::FromLevel(actor_state.path, actor_state.end_idx, actor_state.point_count);
            if (anim_frame >= actor_state.end_frame)
            {
                actor.pose.pos = end.position;
                return;
            }
            const PatrolPoint &start = PatrolPoint::FromLevel(actor_state.path, actor_state.start_idx, actor_state.point_count);
            uint32 phase_half = (uint16)actor_state.phase;
            uint32 phase_step = (uint16)actor_state.phase_step;
            uint32 phase = phase_half + phase_step;
            actor_state.phase = (sint16)(phase);
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 end_val = (uint32)end.position.component[axis];
                uint32 start_val = (uint32)start.position.component[axis];
                uint32 factor = axis == 0 ? (uint32)(sint32)(sint16)phase : (uint32)actor_state.phase;
                uint32 product = (end_val - start_val) * factor;
                uint32 base = (uint16)start.position.component[axis];
                actor.pose.pos.component[axis] = (sint16)(base + (uint32)((sint32)product >> 12));
            }
            return;
        }
        case 1:
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 timer = (uint16)actor_state.timer;
            ObjectSlot *player = &player_lifecycle.default_slot;
            actor_state.timer = (sint16)(timer + 1);
            uint32 other = (uint16)player->state.render.pose.pos.xyz.x;
            uint32 own = (uint16)actor.pose.pos.xyz.x;
            uint32 dx = other - own;
            uint32 x = (uint32)(sint32)(sint16)dx;
            uint32 square_x = x * x;
            other = (uint16)player->state.render.pose.pos.xyz.y;
            own = (uint16)actor.pose.pos.xyz.y;
            uint32 dy = other - own;
            uint32 y = (uint32)(sint32)(sint16)dy;
            uint32 square_y = y * y;
            other = (uint16)player->state.render.pose.pos.xyz.z;
            own = (uint16)actor.pose.pos.xyz.z;
            uint32 dz = other - own;
            uint32 z = (uint32)(sint32)(sint16)dz;
            uint32 square_z = z * z;
            uint32 distance = square_x + square_y + square_z;
            uint32 heading = AngleFromXY(y, x);
            sint32 radius = actor_state.radius_squared[1];
            if ((sint32)distance >= radius)
            {
                actor_state.mode = 4;
                return;
            }
            uint32 step = (uint32)actor_state.turn_step;
            if (StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step) == 0)
                return;
            sint32 elapsed = actor_state.timer;
            sint32 delay = actor_state.delay;
            if (elapsed < delay)
                return;
            actor_state.mode = 2;
            actor.pose.animation = 3;
            actor.pose.frame = 0;
            actor_state.fired = 0;
            return;
        }
        case 2:
        {
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if (actor_state.fired == 0)
            {
                ObjectSlot *player = &player_lifecycle.default_slot;
                uint32 own = (uint16)actor.pose.pos.xyz.x;
                uint32 other = (uint16)player->state.render.pose.pos.xyz.x;
                uint32 dx = other - own;
                other = (uint16)player->state.render.pose.pos.xyz.y;
                own = (uint16)actor.pose.pos.xyz.y;
                uint32 dy = other - own;
                uint32 heading = AngleFromXY((uint32)(sint32)(sint16)dy, (uint32)(sint32)(sint16)dx);
                uint32 step = (uint32)actor_state.turn_step;
                StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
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
                            shot.RotateSegmentOffset(seg.m, actor_state.offset.component);
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                shot.pos.component[axis] = (sint16)((uint16)shot.pos.component[axis] + (uint16)seg.t[axis]);
                            }
                            WakballLaunch packet;
                            packet.gravity = actor_state.gravity;
                            uint32 factor = (uint32)actor_state.lead;
                            sint16 aim[3];
                            player_lifecycle.PredictBomberAim(aim, factor);
                            uint32 target_y = (uint32)aim[1];
                            uint32 projectile_y = (uint32)shot.pos.xyz.y;
                            uint32 target_x = (uint32)aim[0];
                            uint32 projectile_x = (uint32)shot.pos.xyz.x;
                            uint32 projectile_heading = AngleFromXY(target_y - projectile_y, target_x - projectile_x);
                            shot.angles.euler.z = (sint16)(projectile_heading + 0x400);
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
                            packet.horizontal = (sint16)launch.horizontal;
                            packet.vertical = (sint16)launch.vertical;
                            packet.spin = actor_state.spin;
                            packet.spin_axis = actor_state.spin_axis;
                            packet.deflection_limit = actor_state.deflection_limit;
                            packet.deflection_factor = actor_state.deflection_factor;
                            ObjectSlot &launch_slot = *projectile;
                            ObjectEventHandler callback = launch_slot.state.render.event_handler;
                            if (!callback.Empty())
                                packet.Dispatch(callback, launch_slot);
                        }
                    }
                }
            }
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 remaining = (uint16)actor_state.remaining - 1;
            actor_state.remaining = (sint16)(remaining);
            if ((sint16)remaining <= 0 && actor_state.path != 0)
                goto ChooseNext;
            actor_state.mode = 1;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            actor_state.timer = 0;
            return;
        }
        case 4:
        {
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            ObjectSlot *player = &player_lifecycle.default_slot;
            uint32 own = (uint16)actor.pose.pos.xyz.x;
            uint32 other = (uint16)player->state.render.pose.pos.xyz.x;
            sint16 delta_x = (sint16)(other - own);
            other = (uint16)player->state.render.pose.pos.xyz.y;
            own = (uint16)actor.pose.pos.xyz.y;
            sint16 delta_y = (sint16)(other - own);
            other = (uint16)player->state.render.pose.pos.xyz.z;
            own = (uint16)actor.pose.pos.xyz.z;
            sint16 delta_z = (sint16)(other - own);
            uint32 yaw = (uint32)actor_state.home_yaw;
            uint32 step = (uint32)actor_state.turn_step;
            StepTowardAngle(actor.pose.angles.euler.z, yaw, step);
            uint32 x = (uint32)delta_x;
            uint32 square_x = x * x;
            uint32 y = (uint32)delta_y;
            uint32 square_y = y * y;
            uint32 z = (uint32)delta_z;
            uint32 square_z = z * z;
            sint32 radius = actor_state.radius_squared[0];
            if ((sint32)(square_x + square_y + square_z) >= radius)
                return;
            actor_state.mode = 5;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            return;
        }
        case 3:
        case 5:
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                return;
            if (mode == 3 && actor_state.path != 0)
                goto ChooseNext;
            goto EnterWait;
        case 6:
        case 7:
            this->StartDestruction(0, 0, frame);
            return;
        default:
            return;
    }
EnterWait:
    actor_state.mode = 1;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    {
        uint32 shots = (uint16)actor_state.shots;
        actor_state.timer = 32000;
        actor_state.remaining = (sint16)(shots);
    }
    return;
ChooseNext:
    actor_state.mode = 0;
    actor.pose.animation = 2;
    actor.pose.frame = 0;
    uint32 random = game_random.Next();
    sint32 divisor = actor_state.point_count - 1;
    uint32 remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % divisor);
    uint32 current = (uint16)actor_state.start_idx;
    uint32 candidate = current + remainder + 1;
    sint32 count = actor_state.point_count;
    bool before_end = (sint16)candidate < count;
    actor_state.end_idx = (sint16)(candidate);
    uint32 count_half = (uint16)actor_state.point_count;
    if (!before_end)
        actor_state.end_idx = (sint16)(candidate - count_half);
    actor_state.phase = 0;
}

void ObjectSlot::BomberCollide()
{
    FUNCTION_MARKER(0x00000e0c, "G3L_58");
    BomberState &actor_state = this->state.behavior.bomber;
    ObjectRenderState &actor = this->state.render;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ContactClasses classes;
    event_packet.Classify(classes);
    ObjectSlot &other_recipient = other.RequireSlot();
    uint32 resource = other_recipient.state.render.resource;
    uint32 name = level_res.Resource(resource)->behavior_name;
    if (memcmp(level_res.Name(name), "wakball_", 8) != 0)
        return;
    if (other_recipient.state.behavior.wakball.mode != 2 || actor_state.mode == 0)
        return;
    uint32 health = (uint16)actor_state.health;
    sint16 *persisted = actor_state.saved_health;
    actor_state.health = (sint16)(health - 1);
    if (persisted != 0)
        *persisted = (sint16)(health - 1);
    if (actor_state.health <= 0)
        actor_state.mode = 6;
    else
    {
        actor_state.mode = 3;
        actor.pose.animation = 4;
        actor.pose.frame = 0;
    }
}
