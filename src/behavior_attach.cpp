#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 AttachmentState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_20");
    if (message == 1)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.attachment.Initialize(slot);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.attachment.FollowPartner(slot);
        return 1;
    }
    return 0;
}

void AttachmentState::Initialize(const ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000005c, "G3L_20");
    LevelPlacement &intro = LevelPlacement::Checked(slot.state.render.placement);
    const PlacementGroup *entries = intro.grp;
    uint32 attachment_index = entries != 0 ? slot.FindAttachmentIndex() : 0xffffffff;
    index = attachment_index;
    linked = 0;
}

void AttachmentState::FollowPartner(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x000000ac, "G3L_20");
    ObjectSlot *partner = linked;
    if (partner == 0)
    {
        uint32 next_idx = index + 1;
        sint32 selector = (sint32)next_idx % 2;
        partner = slot.FindAttachedObject(selector);
        linked = partner;
        if (partner == 0)
            return;
    }
    ObjectPose &pose = slot.state.render.pose;
    const ObjectPose &source = partner->state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.pos.component[axis] = source.pos.component[axis];
    }
}
