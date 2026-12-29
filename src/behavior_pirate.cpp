#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 PirateState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_41");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).PirateInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).PirateUpdate(game);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).PirateCollide(game, frame);
            return 1;
        case 9:
            ObjectSlot::Checked(event_slot).PirateReact();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::PirateConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x000000a0, "G3L_41");
    PirateState &actor_state = this->state.behavior.pirate;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind != 1 && (kind < 0x28 || kind > 0x33) && kind != 0x99)
            continue;
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = command.payload - file.address;
        uint32 required = kind == 1 ? 8 : kind == 0x28 ? sizeof(MovementBounds) : 2;
        if (!file.data || command.size < required || offset > file.bytes || file.bytes - offset < required)
            abort();
        if (kind == 1)
        {
            uint32 distance = (uint32)command.parameters[0];
            actor_state.attack_distance_sq = (sint32)(distance * distance);
            distance = (uint32)command.parameters[1];
            actor_state.chase_distance_sq = (sint32)(distance * distance);
            distance = (uint32)command.parameters[2];
            actor_state.alert_distance_sq = (sint32)(distance * distance);
            distance = (uint32)command.parameters[3];
            actor_state.return_distance_sq = (sint32)(distance * distance);
            continue;
        }
        if (kind == 0x28)
        {
            actor_state.bounds = command.payload;
            continue;
        }
        sint16 value = command.parameters[0];
        switch (kind)
        {
            case 0x29:
                actor_state.idle_duration = value;
                break;
            case 0x2a:
                actor_state.patrol_duration = value;
                break;
            case 0x2b:
                actor_state.attack_recovery = value;
                break;
            case 0x2c:
                actor_state.attack_delay = value;
                break;
            case 0x2d:
                actor_state.reaction_duration = value;
                break;
            case 0x2e:
                actor_state.defense_duration = value;
                break;
            case 0x2f:
                actor_state.turn_delay = value;
                break;
            case 0x30:
                actor_state.chase_timeout = value;
                break;
            case 0x31:
                actor_state.turn_step = value;
                break;
            case 0x32:
                actor_state.turn_threshold = value;
                break;
            case 0x33:
                actor_state.attack_threshold = value;
                break;
            case 0x99:
                actor_state.defense_delay = value;
                break;
        }
    }
}

void ObjectSlot::PirateInitialize()
{
    FUNCTION_MARKER(0x000002e8, "G3L_41");
    PirateState &actor_state = this->state.behavior.pirate;
    actor_state.attack_distance_sq = 0x15f900;
    actor_state.chase_distance_sq = 0x225510;
    actor_state.alert_distance_sq = 0x6f3c90;
    actor_state.return_distance_sq = 0xd0e490;
    actor_state.patrol_duration = 180;
    actor_state.attack_recovery = 75;
    actor_state.attack_delay = 8;
    actor_state.turn_delay = 15;
    actor_state.chase_timeout = 1800;
    actor_state.reaction_duration = 90;
    actor_state.defense_delay = 90;
    actor_state.turn_step = 45;
    actor_state.turn_threshold = 10;
    actor_state.bounds = 0;
    actor_state.idle_duration = 30;
    actor_state.defense_duration = 30;
    actor_state.attack_threshold = 2;
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    uint32 commands = level_res.Resource(desc)->custom_data;
    this->PirateConfigure(commands);
    commands = actor.custom_data;
    this->PirateConfigure(commands);
    actor_state.mode = 2;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor_state.turn_timer = 0;
    actor_state.timer = 0;
    actor.flags = actor.flags | 0x100400;
    actor_state.cursor.Clear();
    uint32 path = this->FindPositionTrack();
    actor_state.path = path;
}

uint32 ObjectSlot::PirateNearbyBall(GameProgress *game)
{
    FUNCTION_MARKER(0x00000404, "G3L_41");
    ObjectRenderState &actor = this->state.render;
    if (game != &game_progress)
        abort();
    CategoryObjects objects(ObjectPool::ForLevel(), 23);
    if (objects.current == 0)
        return 0;
    do
    {
        const ObjectRenderState &other = objects.current->state.render;
        uint32 desc = other.resource;
        const uint8 *name = level_res.Name(level_res.Resource(desc)->behavior_name);
        if (memcmp(name, "canbalb_", 8) == 0)
        {
            uint32 x = (uint16)other.pose.pos.xyz.x;
            uint32 origin = (uint16)actor.pose.pos.xyz.x;
            x -= origin;
            uint32 sx = (uint32)(sint32)(sint16)x;
            uint32 xx = sx * sx;
            uint32 y = (uint16)other.pose.pos.xyz.y;
            origin = (uint16)actor.pose.pos.xyz.y;
            y -= origin;
            uint32 sy = (uint32)(sint32)(sint16)y;
            uint32 yy = sy * sy;
            uint32 z = (uint16)other.pose.pos.xyz.z;
            origin = (uint16)actor.pose.pos.xyz.z;
            z -= origin;
            uint32 sz = (uint32)(sint32)(sint16)z;
            uint32 zz = sz * sz;
            sint32 distance = (sint32)(xx + yy + zz);
            if (distance <= 0x225510)
                return 1;
        }
        objects.Advance();
    } while (objects.current != 0);
    return 0;
}

static sint32 MeasurePirateOffset(sint16 (&delta)[3], const sint16 *origin, const sint16 *target)
{
    uint32 squared = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        delta[axis] = (sint16)(target[axis] - origin[axis]);
        uint32 component = delta[axis];
        squared += component * component;
    }
    return squared;
}

void ObjectSlot::PirateUpdate(GameProgress *game)
{
    FUNCTION_MARKER(0x00000504, "G3L_41");
    uint32 object = links.token.identity;
    PirateState &actor_state = this->state.behavior.pirate;
    uint32 mode = actor_state.mode;
    ObjectSlot *player = game_progress.level_bindings.player;
    sint16 *home_pos = actor_state.home_pos.component;
    ObjectRenderState &actor = this->state.render;
    sint16 delta[3];
    uint32 next_anim = 0;
    switch (mode)
    {
        case 0:
        {
            actor_state.timer = (sint16)((uint16)actor_state.timer + 1);
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            if (distance <= actor_state.alert_distance_sq)
            {
                actor_state.mode = 3;
                uint32 time = (uint16)actor_state.attack_delay;
                actor_state.phase = 1;
                actor_state.turn_timer = 0;
                actor_state.timer = (sint16)(time);
                return;
            }
            if (this->PirateNearbyBall(game) != 0)
            {
                actor_state.mode = 6;
                next_anim = 4;
                goto restart_anim;
            }
            PathCursor cursor = actor_state.cursor;
            const PathChannel *track = PathChannel::Optional(actor_state.path);
            cursor.Advance(track);
            if ((sint16)actor_state.cursor.seg == 0)
                actor.flags = actor.flags | 0x400;
            else if ((sint16)cursor.seg == 0)
                actor.flags = actor.flags & 0xfffffbff;
            sint16 pos_sample[4];
            uint32 sampled = cursor.Interpolate(track, pos_sample);
            actor_state.cursor = cursor;
            if (sampled)
            {
                uint32 x = (uint16)pos_sample[0];
                uint32 origin = (uint16)actor.pose.pos.xyz.x;
                x -= origin;
                uint32 y = (uint16)pos_sample[1];
                origin = (uint16)actor.pose.pos.xyz.y;
                y -= origin;
                if (((x | y) & 0xffff) != 0)
                {
                    uint32 angle = AngleFromXY((uint32)(sint32)(sint16)y, (uint32)(sint32)(sint16)x);
                    actor.pose.angles.euler.z = (sint16)(angle + 0x400);
                }
                memcpy(actor.pose.pos.component, pos_sample, 6);
            }
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 anim_id = actor.pose.animation;
            if (anim_id == 10)
                goto idle_mode;
            sint32 time = actor_state.timer;
            sint32 maximum = actor_state.patrol_duration;
            if (maximum < time)
            {
                actor.pose.animation = 10;
                actor.pose.frame = 0;
            }
            else if (anim_id == 5)
            {
                actor.pose.animation = 6;
                actor.pose.frame = 0;
            }
            return;
        }
        case 1:
        {
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            if (distance <= actor_state.alert_distance_sq)
                goto alert_mode;
            if (this->PirateNearbyBall(game) != 0)
            {
                actor_state.mode = 6;
                next_anim = 4;
                goto restart_anim;
            }
            if ((actor.event_flags & 0x10) == 0)
                return;
            if (actor_state.path == 0)
                goto reset_idle;
            if ((game_random.Next() & 1) == 0)
                goto reset_idle;
            actor_state.mode = 0;
            actor.pose.animation = 5;
            goto clear_all_timers;
        }
        case 2:
        {
            actor_state.timer = (sint16)((uint16)actor_state.timer + 1);
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            if (distance <= actor_state.alert_distance_sq)
                goto alert_mode;
            if (this->PirateNearbyBall(game) != 0)
            {
                actor_state.mode = 6;
                next_anim = 4;
                goto restart_anim;
            }
            if ((actor.event_flags & 0x10) == 0)
                return;
            if (actor.pose.animation == 10)
            {
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                actor_state.timer = 0;
                return;
            }
            sint32 time = actor_state.timer;
            sint32 maximum = actor_state.idle_duration;
            if (time <= maximum)
                return;
            if (actor_state.path != 0 && (game_random.Next() & 1) != 0)
            {
                actor_state.mode = 0;
                actor.pose.animation = 5;
                actor.pose.frame = 0;
                actor_state.timer = 0;
            }
            else
            {
                actor_state.mode = 1;
                actor.pose.animation = 1;
                actor.pose.frame = 0;
            }
            return;
        }
        case 3:
        {
            uint32 turn_time = (uint16)actor_state.turn_timer;
            uint32 time = (uint16)actor_state.timer;
            actor_state.turn_timer = (sint16)(turn_time + 1);
            actor_state.timer = (sint16)(time + 1);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            uint32 angle = AngleFromXY((uint32)delta[1], (uint32)delta[0]);
            uint32 target = (uint32)(sint32)(sint16)angle;
            uint32 heading = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z - 0x400);
            uint32 first_turn = AngleDifference(heading, target);
            bool negative = (sint16)first_turn < 0;
            heading = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z - 0x400);
            uint32 turn = AngleDifference(heading, target);
            if (negative)
                turn = 0u - turn;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if (actor_state.attack_distance_sq >= distance)
            {
                bool defend = (ObjectSlot::Checked(player).state.behavior.player.action & 0x2010) != 0;
                if (defend)
                {
                    sint32 elapsed = actor_state.timer;
                    sint32 delay = actor_state.defense_delay;
                    defend = delay < elapsed;
                }
                if (defend)
                {
                    actor_state.mode = 5;
                    actor.pose.animation = 2;
                    actor.pose.frame = 0;
                    actor_state.phase = 0;
                }
                else if ((ObjectSlot::Checked(player).state.behavior.player.action & 0x88) != 0)
                {
                    actor_state.mode = 7;
                    actor.pose.animation = 14;
                    actor.pose.frame = 0;
                }
                else if ((sint16)turn < actor_state.attack_threshold)
                {
                    sint32 elapsed = actor_state.timer;
                    sint32 delay = actor_state.attack_delay;
                    if (delay < elapsed)
                    {
                        actor_state.mode = 4;
                        actor.pose.animation = 3;
                        actor.pose.frame = 0;
                        actor_state.phase = 0;
                    }
                }
            }
            else if (distance >= actor_state.return_distance_sq)
            {
                bool route = actor_state.path != 0;
                if (route)
                {
                    sint32 x = actor.pose.pos.xyz.x;
                    sint32 home_x = home_pos[0];
                    if (x == home_x)
                    {
                        sint32 y = actor.pose.pos.xyz.y;
                        sint32 home_y = home_pos[1];
                        route = y != home_y;
                    }
                }
                if (route)
                {
                    uint32 path = actor_state.path;
                    SVECTOR position;
                    position.vx = actor.pose.pos.xyz.x;
                    position.vy = actor.pose.pos.xyz.y;
                    position.vz = actor.pose.pos.xyz.z;
                    PathProjection match;
                    match.Project(PathChannel::FromLevel(path), position, object + 0x104 + (uint32)offsetof(PirateState, cursor));
                    home_pos[0] = match.position.vx;
                    home_pos[1] = match.position.vy;
                    home_pos[2] = match.position.vz;
                    actor_state.home_padding = match.position.pad;
                    actor_state.cursor = match.cursor;
                    actor_state.mode = 9;
                    actor.pose.animation = 6;
                }
                else
                {
                    actor_state.mode = 2;
                    actor.pose.animation = 0;
                }
                actor.pose.frame = 0;
                actor_state.turn_timer = 0;
                actor_state.timer = 0;
            }
            else if (actor_state.chase_distance_sq < distance)
            {
                sint32 elapsed = actor_state.turn_timer;
                sint32 delay = actor_state.turn_delay;
                if (delay < elapsed)
                {
                    const MovementBounds *bounds = MovementBounds::FromCommand(actor_state.bounds);
                    bool allowed = bounds == 0;
                    if (bounds != 0)
                    {
                        sint32 dir_x = delta[0];
                        allowed = dir_x == 0;
                        if (dir_x < 0)
                        {
                            sint32 x = actor.pose.pos.xyz.x;
                            sint32 minimum = bounds->lower.xyz.x;
                            allowed = minimum < x;
                        }
                        else if (dir_x > 0)
                        {
                            sint32 x = actor.pose.pos.xyz.x;
                            sint32 maximum = bounds->upper.xyz.x;
                            allowed = x < maximum;
                        }
                        if (allowed)
                        {
                            sint32 dir_y = delta[1];
                            allowed = dir_y == 0;
                            if (dir_y < 0)
                            {
                                bounds = MovementBounds::FromCommand(actor_state.bounds);
                                sint32 y = actor.pose.pos.xyz.y;
                                sint32 minimum = bounds->lower.xyz.y;
                                allowed = minimum < y;
                            }
                            else if (dir_y > 0)
                            {
                                bounds = MovementBounds::FromCommand(actor_state.bounds);
                                sint32 y = actor.pose.pos.xyz.y;
                                sint32 maximum = bounds->upper.xyz.y;
                                allowed = y < maximum;
                            }
                        }
                    }
                    if (allowed)
                    {
                        actor_state.mode = 8;
                        actor.pose.animation = 8;
                        actor.pose.frame = 0;
                        actor_state.turn_timer = 0;
                        actor_state.timer = 0;
                    }
                }
            }
            if (actor_state.mode == 3)
            {
                sint32 threshold = actor_state.turn_threshold;
                bool changed = false;
                if ((sint16)turn < threshold)
                {
                    if (actor_state.phase != 0)
                    {
                        sint32 elapsed = actor_state.turn_timer;
                        sint32 delay = actor_state.turn_delay;
                        if (delay < elapsed)
                        {
                            actor.pose.animation = 0;
                            actor.pose.frame = 0;
                            actor_state.phase = 0;
                            changed = true;
                        }
                    }
                }
                else if (actor_state.phase == 0)
                {
                    sint32 elapsed = actor_state.turn_timer;
                    sint32 delay = actor_state.turn_delay;
                    if (delay < elapsed)
                    {
                        actor.pose.animation = 15;
                        actor.pose.frame = 0;
                        actor_state.phase = 1;
                        changed = true;
                    }
                }
                if (changed)
                    actor_state.turn_timer = 0;
            }
            uint32 step = (uint32)actor_state.turn_step;
            target = (uint32)(sint32)(sint16)(angle + 0x400);
            StepTowardAngle(actor.pose.angles.euler.z, target, step);
            return;
        }
        case 4:
        {
            if (actor_state.phase != 0)
            {
                uint32 time = (uint16)actor_state.timer;
                sint32 delay = actor_state.attack_recovery;
                ++time;
                actor_state.timer = (sint16)(time);
                if ((sint16)time <= delay)
                    return;
                actor.pose.animation = 12;
                goto reset_anim;
            }
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 anim_id = actor.pose.animation;
            if (anim_id == 3)
                actor_state.phase = 1;
            else if (anim_id == 12)
            {
                actor_state.mode = 3;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                actor_state.phase = 0;
            }
            else
                return;
            actor_state.timer = 0;
            return;
        }
        case 5:
        {
            MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            uint32 angle = AngleFromXY((uint32)delta[1], (uint32)delta[0]);
            actor.pose.angles.euler.z = (sint16)(angle + 0x400);
            if ((ObjectSlot::Checked(player).state.behavior.player.action & 0x2010) != 0 && actor.pose.animation == 13)
            {
                sint32 current = actor.pose.frame;
                actor.pose.animation = 2;
                if (current == 0)
                {
                    actor_state.phase = 1;
                    actor_state.timer = 0;
                }
                else
                    actor_state.phase = 0;
                goto reverse_anim;
            }
            if (actor_state.phase != 0)
            {
                sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
                uint32 time = (uint16)actor_state.timer;
                sint32 delay = actor_state.defense_duration;
                ++time;
                actor_state.timer = (sint16)(time);
                if ((sint16)time > delay)
                {
                    next_anim = 13;
                    goto restart_anim;
                }
                sint32 limit = actor_state.alert_distance_sq;
                if (distance <= limit)
                    return;
                actor.pose.animation = 13;
                goto reset_anim;
            }
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 anim_id = actor.pose.animation;
            if (anim_id == 2)
            {
                actor_state.phase = 1;
                actor_state.timer = 0;
            }
            else if (anim_id == 13)
            {
                actor_state.mode = 3;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                actor_state.phase = 0;
                actor_state.turn_timer = 0;
                actor_state.timer = 0;
            }
            return;
        }
        case 6:
        {
            MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            uint32 angle = AngleFromXY((uint32)delta[1], (uint32)delta[0]);
            uint32 target = (uint32)(sint32)(sint16)(angle + 0x400);
            uint32 step = (uint16)actor_state.turn_step;
            step = (uint32)(sint32)(sint16)(step * 2);
            StepTowardAngle(actor.pose.angles.euler.z, target, step);
            if (this->PirateNearbyBall(game) != 0)
            {
                if (actor_state.phase != 0)
                {
                    actor_state.timer = 0;
                    return;
                }
                if (actor.pose.animation == 11)
                {
                    sint32 current = actor.pose.frame;
                    actor.pose.animation = 4;
                    if (current == 0)
                    {
                        actor_state.phase = 1;
                        actor_state.timer = 0;
                    }
                    else
                        actor_state.phase = 0;
                    goto reverse_anim;
                }
                actor.event_flags = actor.event_flags & 0xffffffef;
                actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
                if ((actor.event_flags & 0x10) == 0)
                    return;
                actor_state.phase = 1;
                actor_state.timer = 0;
                return;
            }
            if (actor_state.phase != 0)
            {
                uint32 time = (uint16)actor_state.timer;
                sint32 delay = actor_state.reaction_duration;
                ++time;
                actor_state.timer = (sint16)(time);
                if ((sint16)time <= delay)
                    return;
                next_anim = 11;
                goto restart_anim;
            }
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                return;
            uint32 anim_id = actor.pose.animation;
            if (anim_id == 4)
            {
                actor_state.phase = 1;
                actor_state.timer = 0;
            }
            else if (anim_id == 11)
                goto idle_mode;
            return;
        }
        case 7:
        {
            MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            uint32 angle = AngleFromXY((uint32)delta[1], (uint32)delta[0]);
            actor.pose.angles.euler.z = (sint16)(angle + 0x400);
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
                goto alert_mode;
            return;
        }
        case 8:
        {
            uint32 turn_time = (uint16)actor_state.turn_timer;
            uint32 time = (uint16)actor_state.timer;
            actor_state.turn_timer = (sint16)(turn_time + 1);
            actor_state.timer = (sint16)(time + 1);
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            if (distance <= actor_state.chase_distance_sq)
            {
                sint32 time = actor_state.turn_timer;
                sint32 delay = actor_state.turn_delay;
                if (delay < time)
                    goto alert_mode;
            }
            sint32 time_now = actor_state.timer;
            sint32 timeout = actor_state.chase_timeout;
            if (timeout < time_now)
                goto alert_mode;
            actor.pose.MoveTowardXY(ObjectSlot::Checked(player).state.render.pose.pos.component, 60, 95, 0);
            const MovementBounds *bounds = MovementBounds::FromCommand(actor_state.bounds);
            if (bounds == 0)
                return;
            sint32 x = actor.pose.pos.xyz.x;
            sint32 minimum = bounds->lower.xyz.x;
            uint32 value = (uint16)bounds->lower.xyz.x;
            bool clamped = x < minimum;
            if (!clamped)
            {
                sint32 maximum = bounds->upper.xyz.x;
                value = (uint16)bounds->upper.xyz.x;
                clamped = maximum < x;
            }
            bool changed = false;
            if (clamped)
            {
                actor.pose.pos.xyz.x = (sint16)value;
                changed = true;
            }
            bounds = MovementBounds::FromCommand(actor_state.bounds);
            sint32 y = actor.pose.pos.xyz.y;
            minimum = bounds->lower.xyz.y;
            value = (uint16)bounds->lower.xyz.y;
            clamped = y < minimum;
            if (!clamped)
            {
                sint32 maximum = bounds->upper.xyz.y;
                value = (uint16)bounds->upper.xyz.y;
                clamped = maximum < y;
            }
            if (clamped)
            {
                actor.pose.pos.xyz.y = (sint16)value;
                changed = true;
            }
            if (changed)
                goto alert_mode;
            return;
        }
        case 9:
        {
            uint32 turn_time = (uint16)actor_state.turn_timer;
            uint32 time = (uint16)actor_state.timer;
            actor_state.turn_timer = (sint16)(turn_time + 1);
            actor_state.timer = (sint16)(time + 1);
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            sint32 distance = MeasurePirateOffset(delta, actor.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component);
            if (distance <= actor_state.alert_distance_sq)
            {
                if (actor_state.chase_distance_sq < distance)
                {
                    sint32 time = actor_state.turn_timer;
                    sint32 delay = actor_state.turn_delay;
                    if (delay < time)
                    {
                        actor_state.mode = 8;
                        actor.pose.animation = 8;
                        goto clear_all_timers;
                    }
                }
            }
            if (actor.pose.MoveTowardXY(home_pos, 30, 95, 0) == 0)
                return;
            goto reset_idle;
        }
        default:
            return;
    }

restart_anim:
    actor.pose.animation = (uint16)next_anim;
reset_anim:
    actor.pose.frame = 0;
    actor_state.phase = 0;
    return;
idle_mode:
    actor_state.mode = 2;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    return;
reset_idle:
    actor_state.mode = 2;
    actor.pose.animation = 0;
clear_all_timers:
    actor.pose.frame = 0;
    actor_state.turn_timer = 0;
    actor_state.timer = 0;
    return;
alert_mode:
    actor_state.mode = 3;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    {
        uint32 time = (uint16)actor_state.attack_delay;
        actor_state.phase = 0;
        actor_state.turn_timer = 0;
        actor_state.timer = (sint16)(time);
    }
    return;
reverse_anim:
{
    uint32 desc = actor.resource;
    uint32 anim_id = actor.pose.animation;
    uint32 current = (uint16)actor.pose.frame;
    uint32 count = (uint16)level_res.Resource(desc)->AnimationAt(anim_id).frame_count;
    actor.pose.frame = (sint16)(count - (current + 1));
}
}

void ObjectSlot::PirateCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001540, "G3L_41");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    ContactPacket &event_packet = this->contact.Current();
    if ((sint32)event_packet.other_kind != 1)
        return;
    ContactParticipant other = event_packet.other;
    PirateState &actor_state = this->state.behavior.pirate;
    bool damage = false;
    if (!other.Empty())
    {
        uint32 desc = other.RequireSlot().state.render.resource;
        uint32 name = level_res.Resource(desc)->behavior_name;
        if (name != 0)
            damage = memcmp(level_res.Name(name), "canbalb_", 8) == 0;
    }
    if (!damage)
    {
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind != 1)
            return;
        other = event_packet.other;
        ObjectSlot *player = game_progress.level_bindings.player;
        if (other.Matches(player))
        {
            uint32 desc = event_packet.other_prim;
            if (level_res.ContactSphere(desc).type >= 6)
            {
                player = &player_lifecycle.default_slot;
                uint32 activity = ObjectSlot::Checked(player).state.behavior.player.action;
                if (activity != 0x80 && activity != 0x20 && (sint32)event_packet.kind == kind)
                {
                    uint32 mode = actor_state.mode;
                    damage = mode != 5 && mode != 7;
                }
            }
        }
    }
    if (damage)
    {
        this->StartDestruction(1, 0, frame);
        return;
    }
    if ((sint32)event_packet.other_kind != 1)
        return;
    other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    bool repel = false;
    uint32 player_x = 0;
    uint32 delta_y = 0;
    if (other.Matches(player))
    {
        uint32 desc = event_packet.other_prim;
        if (level_res.ContactSphere(desc).type >= 6)
        {
            player = &player_lifecycle.default_slot;
            if ((ObjectSlot::Checked(player).state.behavior.player.action & 0xa0) == 0 && actor_state.mode == 5)
            {
                uint32 player_y = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
                uint32 object_y = (uint16)actor.pose.pos.xyz.y;
                player_x = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
                delta_y = player_y - object_y;
                repel = true;
            }
        }
    }
    if (!repel)
    {
        if ((sint32)event_packet.other_kind != 1)
            return;
        other = event_packet.other;
        player = game_progress.level_bindings.player;
        if (!other.Matches(player))
            return;
        if ((sint32)event_packet.kind != 5)
            return;
        if (actor_state.mode != 4)
            return;
        player_lifecycle.ReceiveHit(this, game, frame);
        player = &player_lifecycle.default_slot;
        uint32 object_y = (uint16)actor.pose.pos.xyz.y;
        uint32 player_y = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
        player_x = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
        delta_y = player_y - object_y;
    }
    uint32 object_x = (uint16)actor.pose.pos.xyz.x;
    uint32 delta_x = player_x - object_x;
    uint32 angle = AngleFromXY((uint32)(sint32)(sint16)delta_y, (uint32)(sint32)(sint16)delta_x);
    angle = (uint32)(sint32)(sint16)angle;
    uint32 cosine = FixedCosine(angle);
    player = &player_lifecycle.default_slot;
    ObjectSlot::Checked(player).state.behavior.player.velocity[0] = (uint32)((sint32)(cosine << 7) >> 12);
    uint32 sine = FixedSine(angle);
    player = &player_lifecycle.default_slot;
    ObjectSlot::Checked(player).state.behavior.player.velocity[1] = (uint32)((sint32)(sine << 7) >> 12);
    player_lifecycle.BeginKnockback();
}

void ObjectSlot::PirateReact()
{
    FUNCTION_MARKER(0x000017b4, "G3L_41");
    PirateState &actor_state = this->state.behavior.pirate;
    ObjectRenderState &actor = this->state.render;
    uint32 mode = actor_state.mode;
    if (mode < 3)
    {
        actor_state.mode = 6;
        actor.pose.animation = 4;
        actor.pose.frame = 0;
        actor_state.phase = 0;
        return;
    }
    if (mode != 6)
        return;
    if (actor_state.phase != 0)
    {
        actor_state.timer = (sint16)((uint16)actor_state.reaction_duration);
        return;
    }
    if (actor.pose.animation != 11)
        return;
    sint32 current = actor.pose.frame;
    actor.pose.animation = 4;
    if (current == 0)
    {
        uint32 time = (uint16)actor_state.reaction_duration;
        actor_state.phase = 1;
        actor_state.timer = (sint16)(time);
    }
    else
        actor_state.phase = 0;
    uint32 desc = actor.resource;
    uint32 anim_id = actor.pose.animation;
    uint32 frame = (uint16)actor.pose.frame;
    uint32 count = (uint16)level_res.Resource(desc)->AnimationAt(anim_id).frame_count;
    actor.pose.frame = (sint16)(count - (frame + 1));
}
