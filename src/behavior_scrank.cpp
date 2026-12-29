#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "script_suspension.h"

uint32 ScrankState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_48");
    uint32 frame = guest_stack - 0x18;
    if (message - 1 >= 3)
        return 0;
    ScrankState &crank = ObjectSlot::Checked(event_slot).state.behavior.crank;
    switch (message)
    {
        case 1:
            crank.Initialize(event_slot);
            return 1;
        case 2:
            crank.Update(event_slot, game, frame);
            return 1;
        case 3:
            crank.Collide(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void ScrankState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x0000007c, "G3L_48");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x31)
        {
            this->gain = command.parameters[0];
        }
        else if (kind == 0xa1)
        {
            this->acceleration = command.parameters[0];
        }
    }
}

void ScrankState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000114, "G3L_48");
    this->linked_placement = 0;
    this->gain = 0x100;
    this->acceleration = 9000;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->Configure(commands);
    commands = actor.custom_data;
    this->Configure(commands);
    LevelPlacement *intro = actor.placement;
    const PlacementGroup *entries = LevelPlacement::Checked(intro).grp;
    if (entries != 0)
    {
        const PlacementGroup &grp = *entries;
        sint32 count = (sint32)grp.count;
        for (sint32 index = 0; index < count; ++index)
        {
            LevelPlacement *entry = grp.members[index];
            intro = actor.placement;
            if (entry != intro)
            {
                this->linked_placement = entry;
                break;
            }
        }
    }
    this->was_touched = 0;
    this->touched = 0;
    this->target_speed = 0;
    this->angular_speed = 0;
}

void ScrankState::Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000001dc, "G3L_48");
    uint32 frame = guest_stack - 0x28;
    LevelPlacement *linked_intro = this->linked_placement;
    if (linked_intro == 0)
        this->target_speed = 0;
    else
    {
        ObjectSlot *linked = linked_intro->object;
        if (linked == 0)
            this->target_speed = 0;
        else
        {
            ObjectEventHandler target = linked->state.render.event_handler;
            PlankVelocityQuery query;
            if (!target.Empty() && target.Invoke(linked, game, 2028, query, frame) != 0)
            {
                sint32 value = query.velocity;
                sint32 cur_gain = this->gain;
                uint32 product = (uint32)(value * cur_gain);
                this->target_speed = (sint16)((uint32)((sint32)product >> 8));
            }
        }
    }
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 rotation = (uint16)actor.pose.angles.euler.z;
    uint32 velocity = (uint16)this->angular_speed;
    actor.pose.angles.euler.z = (sint16)(rotation + velocity);
    uint32 target = (uint32)this->target_speed;
    uint32 step = (uint32)this->acceleration;
    StepToward(this->angular_speed, target, step);
    uint32 cur_touched = (uint16)this->touched;
    this->touched = 0;
    this->was_touched = (sint16)cur_touched;
}

void ScrankState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000298, "G3L_48");
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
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
    if (this->was_touched == 0)
    {
        LevelPlacement *linked_intro = this->linked_placement;
        if (linked_intro != 0)
        {
            ObjectSlot *linked = linked_intro->object;
            if (linked != 0)
            {
                ObjectEventHandler target = linked->state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(linked, game, 9, 0, frame);
            }
        }
    }
    this->touched = 1;
}
