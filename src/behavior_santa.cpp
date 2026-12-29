#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"
#include "controller_input.h"

uint32 SantaState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_51");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).SantaInitialize(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).SantaUpdate(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).SantaCollide();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::SantaConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x0000007c, "G3L_51");
    SantaState &actor_state = this->state.behavior.santa;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        if (command.kind == 0)
            continue;
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = command.payload - file.address;
        if (!file.data || offset > file.bytes || command.size > file.bytes - offset)
            abort();
        switch (command.kind)
        {
            case 1:
                if (command.size < 4)
                    abort();
                for (uint32 axis = 0; axis != 2; ++axis)
                {
                    uint32 radius = (uint32)command.parameters[axis];
                    actor_state.radius_squared[axis] = (sint32)(radius * radius);
                }
                break;
            case 0x52:
                if (command.size < 8)
                    abort();
                actor_state.projectile = level_res.FindByCommandName(command.payload);
                break;
            case 0x60:
                actor_state.path = command.payload;
                actor_state.point_count = (sint16)((sint16)command.size / 6);
                break;
            case 0x96:
                if (command.size < 4)
                    abort();
                actor_state.start_frame = command.parameters[0];
                actor_state.end_frame = command.parameters[1];
                break;
            case 0x69:
            case 0x9f:
            case 0x9e:
                if (command.size < 2)
                    abort();
                if (command.kind == 0x69)
                    actor_state.health = command.parameters[0];
                if (command.kind == 0x9f)
                    actor_state.height_offset = command.parameters[0];
                if (command.kind == 0x9e)
                    actor_state.target_height = command.parameters[0];
                break;
            default:
                actor_state.attack.Configure(command);
                break;
        }
    }
}

void ObjectSlot::SantaInitialize(uint32)
{
    FUNCTION_MARKER(0x00000364, "G3L_51");
    SantaState &actor_state = this->state.behavior.santa;
    actor_state.radius_squared[0] = 0x005f5e10;
    actor_state.attack.turn_step = 0x5b;
    actor_state.attack.offset.xyz.z = 0x4b0;
    actor_state.attack.fire_frame = 10;
    actor_state.attack.speed = 0x50;
    actor_state.attack.delay = 0x1e;
    actor_state.end_frame = 1;
    actor_state.target_height = 100;
    actor_state.height_offset = 0x96;
    actor_state.radius_squared[1] = 0x00895440;
    actor_state.attack.offset.xyz.x = 0;
    actor_state.attack.offset.xyz.y = 0;
    actor_state.attack.bone = 0;
    actor_state.attack.spin = 0;
    actor_state.attack.fired = 0;
    actor_state.path = 0;
    actor_state.start_frame = 0;
    actor_state.health = 3;
    actor_state.saved_health = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->SantaConfigure(commands);
    commands = actor.custom_data;
    if (commands != 0)
    {
        PlacementCommandHeader &placement = LevelPlacement::Checked(actor.placement).CommandHeader();
        if (placement.kind == 0)
        {
            actor_state.saved_health = placement.BindHealth(actor_state.health);
            commands += 4;
        }
        this->SantaConfigure(commands);
    }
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
    actor_state.attack.home_yaw = (sint16)(yaw);
}

void ObjectSlot::SantaUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004dc, "G3L_51");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = this->state.render;
    uint32 anim_id = actor.pose.animation;
    SantaState &actor_state = this->state.behavior.santa;
    if (anim_id >= 10)
        return;
    uint32 flags;
    switch (anim_id)
    {
        case 0:
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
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
            uint32 yaw = (uint32)actor_state.attack.home_yaw;
            uint32 step = (uint32)actor_state.attack.turn_step;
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
            if (actor_state.path == 0)
                return;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            return;
        }
        case 2:
        {
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            ObjectSlot *player = &player_lifecycle.default_slot;
            uint32 own = (uint16)actor.pose.pos.xyz.x;
            uint32 other = (uint16)player->state.render.pose.pos.xyz.x;
            uint32 dx = other - own;
            other = (uint16)player->state.render.pose.pos.xyz.y;
            own = (uint16)actor.pose.pos.xyz.y;
            uint32 dy = other - own;
            uint32 heading = AngleFromXY((uint32)(sint32)(sint16)dy, (uint32)(sint32)(sint16)dx);
            uint32 step = (uint32)actor_state.attack.turn_step;
            StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 index = (uint16)actor_state.end_idx;
                actor_state.start_idx = (sint16)(index);
                const PatrolPoint &point = PatrolPoint::FromLevel(actor_state.path, actor_state.start_idx, actor_state.point_count);
                actor.pose.pos = point.position;
                actor.pose.animation = 3;
                actor.pose.frame = 0;
                actor_state.attack.fired = 0;
                return;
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
        case 3:
        {
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if (actor_state.attack.fired == 0)
            {
                ObjectSlot *player = &player_lifecycle.default_slot;
                uint32 own = (uint16)actor.pose.pos.xyz.x;
                uint32 other = (uint16)player->state.render.pose.pos.xyz.x;
                uint32 dx = other - own;
                other = (uint16)player->state.render.pose.pos.xyz.y;
                own = (uint16)actor.pose.pos.xyz.y;
                uint32 dy = other - own;
                uint32 heading = AngleFromXY((uint32)(sint32)(sint16)dy, (uint32)(sint32)(sint16)dx);
                uint32 step = (uint32)actor_state.attack.turn_step;
                StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
                sint32 anim_frame = actor.pose.frame;
                sint32 fire_frame = actor_state.attack.fire_frame;
                if (anim_frame >= fire_frame)
                {
                    uint32 resource = actor_state.projectile;
                    actor_state.attack.fired = 1;
                    if (resource != 0)
                    {
                        ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
                        if (projectile != 0)
                        {
                            uint32 bone = (uint32)actor_state.attack.bone;
                            const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance((sint32)bone));
                            ObjectPose &shot = projectile->state.render.pose;
                            shot.RotateSegmentOffset(seg.m, actor_state.attack.offset.component);
                            for (uint32 axis = 0; axis < 2; ++axis)
                            {
                                shot.pos.component[axis] = (sint16)((uint16)shot.pos.component[axis] + (uint16)seg.t[axis]);
                            }
                            uint32 shot_height = (uint16)shot.pos.xyz.z + (uint16)seg.t[2];
                            player = &player_lifecycle.default_slot;
                            shot.pos.xyz.z = (sint16)shot_height;
                            uint32 player_x = (uint32)player->state.render.pose.pos.xyz.x;
                            uint32 projectile_x = (uint32)shot.pos.xyz.x;
                            uint32 distance_x = player_x - projectile_x;
                            uint32 square_x = distance_x * distance_x;
                            uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
                            uint32 projectile_y = (uint32)shot.pos.xyz.y;
                            uint32 distance_y = player_y - projectile_y;
                            uint32 range = FixedSquareRoot(square_x + distance_y * distance_y, 0);
                            PongballLaunch packet;
                            if (range == 0)
                                packet.vertical = 0;
                            else
                            {
                                player = &player_lifecycle.default_slot;
                                uint32 height = (uint32)actor_state.target_height;
                                uint32 player_z = (uint32)player->state.render.pose.pos.xyz.z;
                                uint32 projectile_z = (uint32)shot.pos.xyz.z;
                                uint32 speed = (uint32)actor_state.attack.speed;
                                sint32 numerator = (sint32)(speed * (player_z + height - projectile_z));
                                sint64 quotient = (sint64)numerator / (sint64)(sint32)range;
                                packet.vertical = (sint16)quotient;
                            }
                            packet.speed = actor_state.attack.speed;
                            packet.spin = actor_state.attack.spin;
                            packet.height_offset = actor_state.height_offset;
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
            actor.pose.animation = 4;
            actor.pose.frame = 0;
            actor_state.attack.timer = 0;
            return;
        }
        case 4:
        {
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 timer = (uint16)actor_state.attack.timer;
            ObjectSlot *player = &player_lifecycle.default_slot;
            actor_state.attack.timer = (sint16)(timer + 1);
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
            uint32 step = (uint32)actor_state.attack.turn_step;
            StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)(heading + 0x400), step);
            sint32 radius = actor_state.radius_squared[1];
            if ((sint32)distance >= radius)
            {
                actor.pose.animation = 9;
                actor.pose.frame = 0;
                return;
            }
            sint32 elapsed = actor_state.attack.timer;
            sint32 delay = actor_state.attack.delay;
            if (elapsed < delay)
                return;
            actor.pose.animation = 2;
            goto ChooseNext;
        }
        case 1:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            this->state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                return;
            if (anim_id == 1 || anim_id == 8)
            {
                actor.pose.animation = 2;
                goto ChooseNext;
            }
            if (anim_id == 5)
            {
                if (actor_state.health > 0)
                {
                    actor.pose.animation = 6;
                    flags = actor.flags;
                    actor.pose.frame = 0;
                    actor.flags = flags & ~0x400u;
                    return;
                }
                actor.pose.animation = 7;
            }
            else if (anim_id == 6)
                actor.pose.animation = 8;
            else if (anim_id == 7)
            {
                flags = actor.flags;
                actor.flags = flags & ~0x400u;
                this->StartDestruction(0, 0, frame);
                return;
            }
            else
                actor.pose.animation = 0;
            actor.pose.frame = 0;
            return;
        default:
            return;
    }
ChooseNext:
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

void ObjectSlot::SantaCollide()
{
    FUNCTION_MARKER(0x00000df0, "G3L_51");
    ObjectRenderState &actor = this->state.render;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot &other_recipient = other.RequireSlot();
    uint32 resource = other_recipient.state.render.resource;
    SantaState &actor_state = this->state.behavior.santa;
    uint32 name = level_res.Resource(resource)->behavior_name;
    if (memcmp(level_res.Name(name), "pongball", 8) != 0)
        return;
    if (other_recipient.state.behavior.pongball.mode != 1)
        return;
    if (actor.pose.animation == 2)
        return;
    uint32 health = (uint16)actor_state.health;
    sint16 *persisted = actor_state.saved_health;
    actor_state.health = (sint16)(health - 1);
    if (persisted != 0)
        *persisted = (sint16)(health - 1);
    uint32 flags = actor.flags;
    actor.pose.animation = 5;
    actor.pose.frame = 0;
    actor.flags = flags | 0x400;
}
