#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 ClackerState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_35");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.clacker.Initialize(slot.state.render);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.clacker.Update(slot, frame);
        return 1;
    }
    if (message == 3)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.clacker.RecordPlayerContact(slot);
    }
    return 0;
}

void ClackerState::Initialize(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000080, "G3L_35");
    uint32 flags = actor.flags;
    player_contact = 0;
    flags |= 0x80;
    actor.flags = flags;
    actor.flags = flags | 0x40;
}

void ClackerState::RecordPlayerContact(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000009c, "G3L_35");
    ContactPacket &event_packet = slot.contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (other.Matches(player) && player_contact == 0)
        player_contact = 1;
}

void ClackerState::Update(ObjectSlot &slot, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x000000d8, "G3L_35");
    uint32 frame = guest_stack - 0x20;
    ObjectRenderState &actor = slot.state.render;
    uint32 rotation = (uint16)actor.pose.angles.euler.z;
    uint32 collided = player_contact;
    actor.pose.angles.euler.z = (sint16)(rotation + 0x80);
    if (collided == 0)
        return;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x10;
    slot.RunEventScript(0x40000, frame);
    slot.RequestRemoval();
    uint32 level = game_progress.cur_level;
    game_progress.sequence_level_b = (uint16)(level);
    voice_stream.Request(0x120, 3);
}
