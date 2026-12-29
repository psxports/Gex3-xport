#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 BombTimerState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_63");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 data = event_slot->state.render.custom_data;
    if (data == 0)
        return 1;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).BombTimerInitialize(BombTimerSettings::FromLevel(data));
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).BombTimerUpdate(BombTimerSettings::FromLevel(data), frame);
            return 1;
        case 9:
            ObjectSlot::Checked(event_slot).BombTimerConfigure(event_data.value);
            return 1;
        case 11:
        {
            collectibles.ResetPlacementFlags();
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectSlot::BombTimerInitialize(const BombTimerSettings &settings)
{
    FUNCTION_MARKER(0x000000c8, "G3L_63");
    BombTimerState &actor_state = this->state.behavior.bomb_timer;
    uint32 seconds = (uint32)settings.seconds;
    actor_state.delay = 1;
    actor_state.mode = 0;
    actor_state.ticks = seconds * 30;
    ObjectRenderState &actor = this->state.render;
    actor.flags = actor.flags | 0xc00;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.behavior.player.flags = ObjectSlot::Checked(player).state.behavior.player.flags | 0x4000;
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
    actor_state.goal_reached = 0;
}

static void DrawBombCountdown(uint32 value)
{
    const char *pattern = "        %2d";
    char rendered[20];
    int count = snprintf(rendered, sizeof(rendered), pattern, (int)(sint32)value);
    if (count < 0 || (size_t)count >= sizeof(rendered))
        abort();
    game_text_state.QueueFormattedText((const uint8 *)rendered, LargeText, TextArguments(), 0);
}

void ObjectSlot::BombTimerUpdate(const BombTimerSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000130, "G3L_63");
    BombTimerState &actor_state = this->state.behavior.bomb_timer;
    uint32 frame = guest_stack - 0x80;
    bool running = true;
    game_progress.hud.Show(5, (uint32)actor_state.delay);
    for (uint32 index = 1; index < 5; ++index)
    {
        game_progress.hud.Disable(index);
    }
    sint32 mode = actor_state.mode;
    if (mode == 0 || mode == 3)
    {
        if (actor_state.delay != 0)
        {
            sint32 collected = (sint32)game_progress.level_item_count;
            sint32 goal = game_progress.level_bindings.Level().item_goal;
            if (collected < goal)
            {
                if (voice_stream.phase != 0)
                    actor_state.wait_for_voice = 1;
                ObjectSlot *player = game_progress.level_bindings.player;
                ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
            }
            else
                game_progress.hud.Hide(5);
            uint32 delay = (uint16)actor_state.delay;
            running = false;
            actor_state.delay = (sint16)(delay - 1);
        }
        if (actor_state.wait_for_voice != 0 && voice_stream.phase != 0)
            running = false;
        if ((game_progress.game_flags & 0x10) != 0)
            running = false;
        if ((sint32)(sint16)game_progress.play_mode == 0 && running)
        {
            LevelPlacement *intro = this->state.render.placement;
            if (LevelPlacement::Checked(intro).event_sequences == 0 && game_progress.camera_modes.InCinematicMode() == 0)
            {
                if ((game_progress.system_flags & 0x10000) == 0 && game_progress.transition_remaining == 0)
                    actor_state.ticks = actor_state.ticks - 1;
            }
        }
        sint32 collected = (sint32)game_progress.level_item_count;
        sint32 goal = game_progress.level_bindings.Level().item_goal;
        if (collected >= goal && actor_state.goal_reached == 0)
        {
            actor_state.delay = 1;
            if (settings.command == 0x3f2)
            {
                uint32 sequence = settings.sequence;
                ObjectSlot *player = game_progress.level_bindings.player;
                script_suspension.RunObjectScript(player, sequence + 4, frame);
            }
            actor_state.goal_reached = 1;
            ObjectSlot *player = game_progress.level_bindings.player;
            ObjectSlot::Checked(player).state.behavior.player.flags = ObjectSlot::Checked(player).state.behavior.player.flags & 0xffbfffff;
        }
        if (actor_state.mode == 3)
        {
            actor_state.ticks = 60;
            actor_state.mode = 1;
            ObjectSlot *player = game_progress.level_bindings.player;
            ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
        }
        uint32 ticks = actor_state.ticks;
        if ((sint32)ticks < 0)
        {
            mode = actor_state.mode;
            if (mode != 3 && mode != 1)
            {
                game_progress.level_item_count = 0;
                actor_state.ticks = 60;
                actor_state.mode = 2;
                ObjectSlot *player = game_progress.level_bindings.player;
                ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
            }
        }
        if (actor_state.mode == 0 && game_progress.camera_modes.InCinematicMode() == 0)
        {
            ticks = actor_state.ticks;
            sint32 signed_ticks = (sint32)ticks;
            sint32 minutes = signed_ticks / 1800;
            sint32 seconds = (signed_ticks % 1800) / 30;
            if (signed_ticks >= 301 || signed_ticks % 15 >= 5)
                game_progress.DisplayTimer((uint32)minutes, (uint32)seconds, ticks);
            game_progress.game_flags = game_progress.game_flags | 0x1000000;
            if (actor_state.delay == 0)
            {
                collected = (sint32)game_progress.level_item_count;
                goal = game_progress.level_bindings.Level().item_goal;
                if (collected < goal)
                {
                    game_text_state.QueueLargeDepth(320);
                    game_text_state.SetLargePosition(40, 210);
                    uint32 progress = game_progress.level_item_count;
                    uint32 target = (uint32)game_progress.level_bindings.Level().item_goal;
                    DrawBombCountdown(target - progress);
                }
                else
                    game_progress.hud.Hide(5);
            }
        }
        if (game_progress.camera_modes.InCinematicMode() != 0)
            game_progress.hud.Hide(5);
    }
    else
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        ObjectSlot::Checked(player).state.render.flags = ObjectSlot::Checked(player).state.render.flags | 0x100;
        game_progress.system_flags = game_progress.system_flags | 0x10000;
        bool expired;
        uint32 token;
        if (actor_state.mode == 2)
        {
            game_progress.hud.Hide(5);
            uint32 next = actor_state.ticks - 1;
            actor_state.ticks = next;
            expired = (sint32)next < 0;
            if (!expired)
            {
                game_text_state.QueueLargeDepth(450);
                token = 0x46;
            }
        }
        else
        {
            game_progress.hud.Hide(5);
            uint32 next = actor_state.ticks - 1;
            actor_state.ticks = next;
            expired = (sint32)next < 0;
            if (!expired)
            {
                game_text_state.QueueLargeDepth(320);
                token = 0x47;
            }
        }
        if (expired)
        {
            level_selection.EnterDestination(LevelSelection::Cave, frame);
        }
        else
        {
            game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(token), 120, 0, 0, 0);
        }
    }
    game_text_state.QueueLargeDepth(320);
}

void ObjectSlot::BombTimerConfigure(uint32 properties)
{
    FUNCTION_MARKER(0x00000620, "G3L_63");
    BombTimerState &actor_state = this->state.behavior.bomb_timer;
    uint32 value = 0;
    uint32 done = 0;
    uint32 result = LevelValueProperty::ReadWordProperty(value, properties, (const uint8 *)"val_time", 0, 11);
    if (value != 0)
    {
        result = actor_state.ticks + value;
        actor_state.ticks = result;
    }
    LevelValueProperty::ReadWordProperty(value, properties, (const uint8 *)"val_more", 0, result);
    result = value << 4;
    if (value != 0)
    {
        result -= value;
        uint32 ticks = actor_state.ticks;
        result <<= 1;
        actor_state.ticks = ticks + result;
    }
    LevelValueProperty::ReadWordProperty(done, properties, (const uint8 *)"done____", 0, result);
    if (done != 0)
    {
        actor_state.mode = 3;
        game_progress.sequence_level_a = (uint16)(game_progress.sequence_level_b);
    }
}
