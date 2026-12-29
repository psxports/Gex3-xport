#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

sint32 TumbleState::DistanceSquared(const ObjectPose &pose, const sint16 (&point)[3]) const
{
    const sint16 *origin = use_actor_pos ? pose.pos.component : center.component;
    uint32 sum = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 delta = (sint16)(point[axis] - origin[axis]);
        sum += (uint32)(delta * delta);
    }
    return (sint32)sum;
}

uint32 TumbleState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_18");
    uint32 frame = guest_stack - 0x18;
    if (message != 1 && message != 2 && message != 3 && message != 8 && message != 2020)
        return 0;
    TumbleState &state = ObjectSlot::Checked(event_slot).state.behavior.tumble;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot, frame);
            return 1;
        case 2:
            state.Update(event_slot);
            return 1;
        case 3:
            state.Collide(event_slot, game, frame);
            return 1;
        case 8:
        case 2020:
        {
            uint32 destruction_effect = (uint32)state.effect;
            uint32 destruction_option = (uint32)state.option;
            ObjectSlot::Checked(event_slot).StartDestruction(destruction_effect, destruction_option, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void TumbleState::SetPathCenter(uint32 channel)
{
    const PathChannel &path = PathChannel::FromLevel(channel);
    sint32 count = path.count;
    if (count <= 0)
        return;
    uint32 sum[3] = {0, 0, 0};
    for (sint32 index = 0; index < count; ++index)
    {
        const VectorPathKey &key = path.VectorKey(index);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sum[axis] += (uint32)key.sample.component[axis];
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        center.component[axis] = (sint16)((sint32)sum[axis] / count);
    }
}

void TumbleState::Configure(uint32 properties)
{
    FUNCTION_MARKER(0x000000a8, "G3L_18");
    LevelCommandCursor command(properties);
    if (properties == 0)
        return;
    while (command.Next() != 0)
    {
        uint32 kind = command.kind;
        uint32 index = (uint32)(sint32)(sint16)(kind - 1);
        if (index >= 40)
            continue;
        switch (index)
        {
            case 0:
            {
                uint32 value = (uint32)command.parameters[0];
                activation_sq = (sint32)(value * value);
                value = (uint32)command.parameters[1];
                release_sq = (sint32)(value * value);
                break;
            }
            case 2:
                chase_speed = command.parameters[0];
                return_speed = command.parameters[1];
                break;
            case 3:
                chase_turn = command.parameters[0];
                return_turn = command.parameters[1];
                break;
            case 1:
                effect = command.parameters[0];
                option = command.parameters[1];
                break;
            case 39:
                use_actor_pos = 1;
                bounds = command.payload;
                break;
            default:
                continue;
        }
    }
}

void TumbleState::Initialize(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000001e8, "G3L_18");
    uint32 frame = guest_stack - 0x20;
    uint32 channel = ObjectSlot::Checked(event_slot).FindPositionTrack();
    if (channel == 0)
    {
        ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
        return;
    }
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.flags = actor.flags | 0x100000;
    cursor.Clear();
    uint32 flags = actor.flags;
    mode = 0;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor.flags = flags | 0x400;
    SetPathCenter(channel);
    bounds = 0;
    release_sq = (sint32)(0xa62b10);
    chase_speed = 45;
    return_speed = 35;
    chase_turn = 80;
    return_turn = 320;
    use_actor_pos = 0;
    activation_sq = (sint32)(0x19c990);
    effect = 1;
    option = 0;
    uint32 resource = actor.resource;
    Configure(level_res.Resource(resource)->custom_data);
    Configure(actor.custom_data);
    uint32 value = (uint32)return_speed;
    uint32 angle = (uint32)return_turn;
    turn_limit = TurningDistanceSquared(value, angle);
}

void TumbleState::Update(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000300, "G3L_18");
    uint32 object = PackedObjectIdentity::From(event_slot).identity;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    uint32 cur_mode = mode;
    if (cur_mode > 3)
        return;
    const ObjectPose &player_pose = ObjectSlot::Checked(player).state.render.pose;
    if (cur_mode == 0)
    {
        sint32 distance = DistanceSquared(actor.pose, player_pose.pos.component);
        sint32 threshold = activation_sq;
        if (threshold >= (sint32)distance)
        {
            mode = 1;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            return;
        }
        uint32 channel = ObjectSlot::Checked(event_slot).FindPositionTrack();
        PathCursor trial = cursor;
        sint16 sample[4];
        const sint16 *point = trial.SampleForward(PathChannel::Optional(channel), sample);
        if (point == 0)
            return;
        uint32 target_x = (uint16)point[0];
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 heading_dx = target_x - x;
        uint32 target_y = (uint16)point[1];
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 heading_dy = target_y - y;
        uint32 heading;
        if (((heading_dx | heading_dy) << 16) != 0)
            heading = AngleFromXY((uint32)(sint32)(sint16)heading_dy, (uint32)(sint32)(sint16)heading_dx) + 0x400;
        else
            heading = (uint16)actor.pose.angles.euler.z;
        uint32 turn = (uint32)chase_turn;
        if (StepTowardAngle(ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z, (uint32)(sint32)(sint16)heading, turn) == 0)
            return;
        if (cursor.seg == 0)
            actor.flags = actor.flags | 0x400;
        else if (trial.seg == 0)
            actor.flags = actor.flags & 0xfffffbff;
        cursor = trial;
        actor.pose.pos.xyz.x = point[0];
        actor.pose.pos.xyz.y = point[1];
        actor.pose.pos.xyz.z = point[2];
        return;
    }
    if (cur_mode == 1)
    {
        if ((actor.event_flags & 0x10) != 0)
        {
            mode = 2;
            actor.pose.animation = 2;
            actor.pose.frame = 0;
        }
    }
    if (cur_mode == 1 || cur_mode == 2)
    {
        sint32 distance = DistanceSquared(actor.pose, player_pose.pos.component);
        sint32 threshold = release_sq;
        if ((sint32)distance >= threshold)
        {
            uint32 channel = ObjectSlot::Checked(event_slot).FindPositionTrack();
            mode = 3;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            SVECTOR position;
            position.vx = actor.pose.pos.xyz.x;
            position.vy = actor.pose.pos.xyz.y;
            position.vz = actor.pose.pos.xyz.z;
            PathProjection match;
            match.Project(PathChannel::FromLevel(channel), position, object + 0x104 + (uint32)offsetof(TumbleState, cursor));
            cursor = match.cursor;
            return_point.xyz.x = match.position.vx;
            return_point.xyz.y = match.position.vy;
            return_point.xyz.z = match.position.vz;
            return;
        }
        ObjectSlot::Checked(event_slot).state.render.pose.SteerToward((uint32)chase_turn, (uint32)chase_speed, player_pose.pos.component, 0);
        const MovementBounds *limits = MovementBounds::FromCommand(bounds);
        if (limits)
            limits->ClampXY(actor.pose.pos.component);
        return;
    }
    if (cur_mode == 3)
    {
        sint32 distance = DistanceSquared(actor.pose, player_pose.pos.component);
        sint32 threshold = activation_sq;
        if (threshold >= (sint32)distance)
        {
            mode = 1;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            return;
        }
        if (actor.pose.MoveTowardPoint(return_point.component, (uint32)return_speed, (uint32)return_turn, turn_limit) != 0)
            mode = 0;
    }
}

void TumbleState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007bc, "G3L_18");
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    if (!other.Matches(player))
        return;
    uint32 type = classes.other;
    if (type == 9 || type - 3 < 3)
    {
        player_lifecycle.ReceiveHit(event_slot, game, frame);
        return;
    }
    if (((type - 6) & 0xff) >= 4)
        return;
    if ((ObjectSlot::Checked(player).state.behavior.player.action & 0xa0) != 0)
        return;
    uint32 destruction_effect = (uint32)effect;
    uint32 destruction_option = (uint32)option;
    ObjectSlot::Checked(event_slot).StartDestruction(destruction_effect, destruction_option, frame);
}
