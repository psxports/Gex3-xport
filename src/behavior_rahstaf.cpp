#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 RahstafState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_19");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.rahstaf.Initialize(slot.state.render);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.rahstaf.UpdateAnimation(slot.state.render);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.rahstaf.CollectOnContact(slot, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void RahstafState::Initialize(const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000088, "G3L_19");
    ObjectSlot *parent = actor.parent;
    collected = 0;
    spawned_with_parent = parent != 0 ? 1 : 0;
}

void RahstafState::UpdateAnimation(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x0000009c, "G3L_19");
    if (collected != 0)
        return;
    if (spawned_with_parent != 0)
    {
        if (actor.pose.animation == 0)
        {
            uint32 resource = actor.resource;
            sint32 count = level_res.Resource(resource)->AnimationAt(0).frame_count;
            sint32 current = actor.pose.frame;
            if (current == count - 1)
            {
                actor.pose.animation = 1;
                actor.pose.frame = 0;
                return;
            }
        }
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    }
    else
    {
        sint32 angle = actor.pose.angles.euler.z;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        actor.pose.angles.euler.z = (sint16)((uint32)((angle - 64) % 4096));
    }
}

void RahstafState::CollectOnContact(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000158, "G3L_19");
    uint32 frame = guest_stack - 0x18;
    if (collected != 0)
        return;
    if (spawned_with_parent != 0)
        return;
    ContactPacket &event_packet = slot.contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (other.Matches(player))
    {
        collected = 1;
        slot.StartDestruction(0, 0, frame);
    }
}
