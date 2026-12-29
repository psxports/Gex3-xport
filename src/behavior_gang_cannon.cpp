#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 GangCannonState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_76");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).GangCannonInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).GangCannonUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).GangCannonCollide(game, frame);
            return 1;
        case 7:
            ObjectSlot::Checked(event_slot).GangCannonDisable(game, frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::GangCannonConfigure(uint32 properties)
{
    FUNCTION_MARKER(0x000000a0, "G3L_76");
    GangCannonState &actor_state = this->state.behavior.gang_cannon;
    LevelCommandCursor command(properties);
    if (properties == 0)
        return;
    while (command.Next() != 0)
    {
        if ((sint16)command.kind == 1)
        {
            uint32 value = (uint32)command.parameters[0];
            actor_state.near_distance_sq = (sint32)(value * value);
            value = (uint32)command.parameters[1];
            actor_state.activation_distance_sq = (sint32)(value * value);
            value = (uint32)command.parameters[2];
            actor_state.far_distance_sq = (sint32)(value * value);
        }
    }
}

void ObjectSlot::GangCannonInitialize()
{
    FUNCTION_MARKER(0x0000013c, "G3L_76");
    GangCannonState &actor_state = this->state.behavior.gang_cannon;
    actor_state.near_distance_sq = 0x3d090;
    actor_state.activation_distance_sq = 0x6f3c90;
    actor_state.far_distance_sq = 0xd0e490;
    actor_state.shooter_placement = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    this->GangCannonConfigure(level_res.Resource(resource)->custom_data);
    this->GangCannonConfigure(actor.custom_data);
    LevelPlacement *intro = actor.placement;
    actor_state.mode = 0;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    const PlacementGroup *table = LevelPlacement::Checked(intro).grp;
    if (table != 0)
    {
        const PlacementGroup &grp = *table;
        sint32 count = (sint32)grp.count;
        if (count > 0)
        {
            for (sint32 index = 0; index < count; ++index)
            {
                LevelPlacement *entry = grp.members[index];
                LevelPlacement *own = actor.placement;
                if (entry != own)
                {
                    uint32 desc = LevelPlacement::Checked(entry).resource;
                    const uint8 *entry_name = level_res.Name(level_res.Resource(desc)->behavior_name);
                    if (memcmp(entry_name, "shooter_", 8) == 0)
                    {
                        actor_state.shooter_placement = entry;
                        break;
                    }
                }
            }
        }
    }
}

void ObjectSlot::GangCannonEnable(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000250, "G3L_76");
    uint32 frame = guest_stack - 0x20;
    const ShooterActivation request = {1, 1};
    LevelPlacement *entry = this->state.behavior.gang_cannon.shooter_placement;
    if (entry != 0)
    {
        ObjectSlot *receiver = entry->object;
        if (receiver != 0)
        {
            ObjectEventHandler target = receiver->state.render.event_handler;
            if (!target.Empty())
                target.Invoke(receiver, game, 9, request, frame);
        }
    }
}

void ObjectSlot::GangCannonDisable(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002ac, "G3L_76");
    uint32 frame = guest_stack - 0x28;
    GangCannonState &actor_state = this->state.behavior.gang_cannon;
    const ShooterActivation request = {0, 0};
    LevelPlacement *entry = actor_state.shooter_placement;
    if (entry != 0)
    {
        ObjectSlot *receiver = entry->object;
        if (receiver != 0)
        {
            ObjectEventHandler target = receiver->state.render.event_handler;
            if (!target.Empty())
                target.Invoke(receiver, game, 9, request, frame);
        }
    }
}

static sint32 CannonDistanceSquared(const ObjectPose &cannon, const ObjectPose &player)
{
    uint32 distance = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 delta = ((sint16)(player.pos.component[axis] - cannon.pos.component[axis]));
        distance += delta * delta;
    }
    return distance;
}

void ObjectSlot::GangCannonUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000324, "G3L_76");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *player = game_progress.level_bindings.player;
    GangCannonState &actor_state = this->state.behavior.gang_cannon;
    uint32 mode = actor_state.mode;
    if (mode >= 7)
        return;
    bool face_player = false;
    switch (mode)
    {
        case 0:
        {
            sint32 distance = CannonDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
            sint32 threshold = actor_state.activation_distance_sq;
            if (threshold >= distance)
            {
                actor_state.mode = 1;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                face_player = true;
            }
            break;
        }
        case 2:
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            LevelPlacement *entry = actor_state.shooter_placement;
            if (entry != 0)
            {
                ObjectSlot *receiver = entry->object;
                if (receiver != 0)
                    actor.pose.FaceShooterAim(*receiver, game, frame);
            }
            sint32 distance = CannonDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
            sint32 far_threshold = actor_state.far_distance_sq;
            uint32 next;
            if (distance >= far_threshold)
                next = 3;
            else
            {
                sint32 near_threshold = actor_state.near_distance_sq;
                if (near_threshold < distance)
                    break;
                next = 4;
            }
            actor_state.mode = next;
            actor.pose.animation = 2;
            actor.pose.frame = 0;
            this->GangCannonDisable(game, frame);
            break;
        }
        case 3:
        {
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 resource = actor.resource;
            uint32 sel = actor.pose.animation;
            sint32 last = level_res.Resource(resource)->AnimationAt(sel).frame_count - 1;
            sint32 current = actor.pose.frame;
            if (current == last)
            {
                actor_state.mode = 0;
            }
            break;
        }
        case 4:
        {
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 resource = actor.resource;
            uint32 sel = actor.pose.animation;
            sint32 last = level_res.Resource(resource)->AnimationAt(sel).frame_count - 1;
            sint32 current = actor.pose.frame;
            if (current == last)
            {
                actor_state.mode = 5;
            }
            break;
        }
        case 1:
        case 6:
        {
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 resource = actor.resource;
            uint32 sel = actor.pose.animation;
            sint32 last = level_res.Resource(resource)->AnimationAt(sel).frame_count - 1;
            sint32 current = actor.pose.frame;
            if (current == last)
            {
                actor_state.mode = 2;
                actor.pose.animation = 1;
                actor.pose.frame = 0;
                this->GangCannonEnable(game, frame);
            }
            break;
        }
        case 5:
        {
            sint32 distance = CannonDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
            sint32 near_threshold = actor_state.near_distance_sq;
            if (near_threshold < distance)
            {
                actor_state.mode = 6;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                face_player = true;
            }
            break;
        }
        default:
            break;
    }
    if (face_player)
    {
        const ObjectPose &target = ObjectSlot::Checked(player).state.render.pose;
        sint16 dx = (sint16)(target.pos.xyz.x - actor.pose.pos.xyz.x);
        sint16 dy = (sint16)(target.pos.xyz.y - actor.pose.pos.xyz.y);
        uint32 angle = AngleFromXY((uint32)dy, (uint32)dx);
        actor.pose.angles.euler.z = (sint16)(angle + 0x400);
    }
}

void ObjectSlot::GangCannonCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000076c, "G3L_76");
    uint32 frame = guest_stack - 0x28;
    ContactPacket &event_packet = this->contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    uint32 other_class = classes.other;
    if (other_class - 6 >= 4)
        return;
    uint32 recipient_class = classes.recipient;
    if (recipient_class != 9 && recipient_class - 3 >= 3)
        return;
    uint32 mode = this->state.behavior.gang_cannon.mode;
    if (mode == 0 || mode == 5)
        return;
    this->GangCannonDisable(game, frame);
    this->StartDestruction(0, 0, frame);
}
