#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 CountdownState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_21");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 12)
        return 0;
    switch (index)
    {
        case 0:
            ObjectSlot::Checked(event_slot).CountdownInitialize(frame);
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).CountdownUpdate(frame);
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).CountdownConfigure(event_data.value, frame);
            return 1;
        case 4:
        case 11:
            LevelPlacement::Checked(event_data.placement).MarkCountdown();
            return 1;
        default:
            return 0;
    }
}

void LevelPlacement::MarkCountdown()
{
    FUNCTION_MARKER(0x00000094, "G3L_21");
    this->flags |= 0x80;
}

uint32 CountdownState::Recalculate()
{
    FUNCTION_MARKER(0x000000a8, "G3L_21");
    remaining = (uint32)minutes * 60 + (uint32)seconds;
    return remaining;
}

void ObjectSlot::CountdownInitialize(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000000cc, "G3L_21");
    uint32 frame = guest_stack - 0x20;
    CountdownState &actor_state = this->state.behavior.countdown;
    actor_state.minutes = 0;
    actor_state.seconds = 10;
    ObjectRenderState &actor = this->state.render;
    uint32 properties = actor.private_data;
    if (properties != 0)
        this->CountdownConfigure(properties, frame);
    properties = actor.custom_data;
    if (properties != 0)
        this->CountdownConfigure(properties, frame);
    actor_state.Recalculate();
    uint32 resource = actor.resource;
    level_res.Resource(resource)->event_flags |= 8;
    actor.flags = actor.flags | 0xc00;
}

void ObjectSlot::CountdownUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000164, "G3L_21");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x28;
    CountdownState &actor_state = this->state.behavior.countdown;
    if (!actor_state.Ending())
    {
        LevelPlacement *intro = actor.placement;
        if (intro != 0 && (intro->flags & 0x80) != 0)
            return;
        if (actor_state.ticks >= 30)
            actor_state.ticks = 0;
        sint32 total = (sint32)actor_state.remaining;
        sint32 minutes = total / 60;
        sint32 seconds = total % 60;
        bool expired = (sint16)minutes <= 0 && (sint16)seconds <= 0;
        if (expired || actor_state.aborted != 0)
        {
            uint32 sequence = actor_state.sequence;
            if (sequence != 0)
                script_suspension.RunObjectScript(this, sequence + 4, frame);
            if (!actor_state.Ending())
            {
                uint32 flags = actor.flags;
                intro = actor.placement;
                actor.flags = flags & 0xfffffbff;
                LevelPlacement::Checked(intro).flags |= 0x80;
                return;
            }
        }
        if (game_progress.camera_modes.InCinematicMode() == 0)
        {
            uint32 disp_minutes = (uint32)(sint32)(sint16)minutes;
            uint32 disp_seconds = (uint32)(sint32)(sint16)seconds;
            uint32 ticks = (uint32)actor_state.ticks;
            game_progress.DisplayTimer(disp_minutes, disp_seconds, ticks);
        }
        if (game_progress.camera_modes.InCinematicMode() != 0)
            return;
        if ((game_progress.system_flags & 0x10000) != 0)
            return;
        if (game_progress.transition_remaining != 0)
            return;
        if (actor_state.ticks == 0)
            --actor_state.remaining;
        actor_state.ticks = (sint16)((uint16)actor_state.ticks + 1);
        return;
    }
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
    sint32 completed = actor_state.completed;
    uint32 raw_completed = (uint16)actor_state.completed;
    uint32 token;
    bool finished;
    if (completed != 0)
    {
        uint32 next = raw_completed - 1;
        actor_state.completed = (sint16)next;
        finished = (sint16)next == 0;
        if (!finished)
        {
            game_text_state.QueueLargeDepth(320);
            token = 0x47;
        }
    }
    else
    {
        uint32 next = (uint16)actor_state.time_up - 1;
        actor_state.time_up = (sint16)next;
        finished = (sint16)next == 0;
        if (!finished)
        {
            game_text_state.QueueLargeDepth(450);
            token = 0x46;
        }
    }
    if (finished)
    {
        uint32 flags = actor.flags;
        LevelPlacement *intro = actor.placement;
        actor.flags = flags & 0xfffffbff;
        LevelPlacement::Checked(intro).flags |= 0x80;
        level_selection.EnterDestination(LevelSelection::Cave, frame);
    }
    else
    {
        game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(token), 120, 0, 0, 0);
    }
}

void ObjectSlot::CountdownConfigure(uint32 properties, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003f8, "G3L_21");
    uint32 frame = guest_stack - 0x30;
    CountdownState &actor_state = this->state.behavior.countdown;
    bool recalculate = false;
    uint32 cursor = properties;
    if (properties == 0)
        return;
    for (;;)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = cursor - file.address;
        if (!file.data || offset > file.bytes || file.bytes - offset < 8)
            abort();
        const uint8 *name = file.data + offset;
        if (memcmp(name, "end_____", 8) == 0)
            break;
        uint32 words = 2;
        bool recognized = true;
        if (memcmp(name, "val_mins", 8) == 0)
        {
            if (file.bytes - offset < 12)
                abort();
            recalculate = true;
            words = 3;
            memcpy(&actor_state.minutes, name + 8, sizeof(actor_state.minutes));
        }
        else if (memcmp(name, "val_secs", 8) == 0)
        {
            if (file.bytes - offset < 12)
                abort();
            sint32 value;
            memcpy(&value, name + 8, sizeof(value));
            recalculate = true;
            ++words;
            actor_state.seconds = (sint16)(value % 60);
        }
        else if ((memcmp(name, "val_time", 8) == 0) || (memcmp(name, "val_more", 8) == 0))
        {
            if (file.bytes - offset < 12)
                abort();
            uint32 old_time = actor_state.remaining;
            uint32 value;
            memcpy(&value, name + 8, sizeof(value));
            ++words;
            actor_state.remaining = old_time + value;
        }
        else if (memcmp(name, "ptr_sigs", 8) == 0)
        {
            if (file.bytes - offset < 12)
                abort();
            memcpy(&actor_state.sequence, name + 8, sizeof(actor_state.sequence));
            ++words;
        }
        else if (memcmp(name, "timeup__", 8) == 0)
            actor_state.time_up = 60;
        else if (memcmp(name, "complete", 8) == 0)
        {
            ObjectSlot *reward = game_progress.AwardLevelPickup(&game_progress, frame);
            if (reward != 0)
            {
                ObjectEventHandler target = reward->state.render.event_handler;
                if (!target.Empty())
                {
                    target.Invoke(reward, &game_progress, 2030, 0, frame);
                }
            }
            actor_state.completed = 90;
        }
        else if (memcmp(name, "cmd_die_", 8) == 0)
        {
            this->RequestRemoval();
            return;
        }
        else if (memcmp(name, "cmd_abor", 8) == 0)
            actor_state.aborted = 1;
        else
            recognized = false;
        if (recognized)
        {
            cursor += words * 4;
        }
        else
        {
            uint32 skipped = LevelPropertyKey::SkipCommand(cursor);
            if (skipped == 0)
                break;
        }
    }
    if (recalculate)
        actor_state.Recalculate();
}
