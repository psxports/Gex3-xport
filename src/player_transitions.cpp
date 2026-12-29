#include <stdlib.h>
#include <string.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "costume_state.h"
#include "voice_stream.h"

uint32 PlayerLifecycle::IsResultsTransition()
{
    FUNCTION_MARKER(0x8006CBB4, "SLUS_008.06");
    ObjectSlot *linked = this->objects.sequence_tv;
    if (linked == 0)
        return 1;
    uint32 desc = ObjectSlot::Checked(linked).state.render.resource;
    const uint8 *name = level_res.Name(level_res.Resource(desc)->name);
    return memcmp(name, "tven", 4) == 0 || memcmp(name, "endt", 4) == 0;
}

uint32 GameProgress::ReadResultsChoice()
{
    FUNCTION_MARKER(0x8006D670, "SLUS_008.06");
    uint32 buttons = this->raw_controls[0].pressed;
    if ((buttons & 0x40) != 0)
        return 3;
    if ((buttons & 0x80) != 0)
        return 2;
    return 1;
}

uint32 PlayerLifecycle::UpdateResultsTransition(ObjectSlot *event_slot, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x30;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    sint32 initial_phase = motion_state.phase;
    uint32 raw_phase = (uint16)motion_state.phase;
    uint32 status = 1;
    if (initial_phase < 9)
    {
        uint32 next = raw_phase + 1;
        motion_state.phase = (sint16)(next);
        uint32 phase = (uint32)(sint32)(sint16)next;
        if ((sint32)phase < 9)
            game_progress.frame_buffers.DrawResultsFade(phase);
    }
    sint32 phase = motion_state.phase;
    if (phase == 8)
    {
        game_progress.results_scene.SetUp(frame);
        voice_stream.Resume();
        voice_stream.Request(0x120, 3);
        phase = motion_state.phase;
    }
    if (phase >= 9)
    {
        game_progress.results_scene.Render(ObjectSlot::Checked(event_slot).state.render, frame);
        status = game_progress.ReadResultsChoice();
    }
    ObjectSlot::Checked(event_slot).state.render.pose.frame = 0;
    uint32 flags = game_progress.main_flags;
    game_progress.play_mode = (uint16)(8);
    game_progress.main_flags = flags | 0x08000000;
    if (status != 2)
        return 2;
    flags = ObjectSlot::Checked(event_slot).state.behavior.player.flags;
    ObjectSlot::Checked(event_slot).state.behavior.player.flags = flags & 0xfdffffff;
    game_progress.camera_modes.Pop(frame);
    uint32 level = game_progress.cur_level;
    if (level == 22)
    {
        game_progress.saved_pos[0] = (uint16)(0);
        game_progress.saved_pos[1] = (uint16)(0);
        game_progress.saved_pos[2] = (uint16)(0);
    }
    sint32 prev_mode = (sint32)(sint16)game_progress.session_mode;
    level_selection.EnterDestination(level == 22 ? LevelSelection::Fly : LevelSelection::Cave, frame);
    uint32 result = game_progress.sequence_level_b;
    game_progress.sequence_level_a = (uint16)(result);
    if (prev_mode == 0)
        save_session.Autosave();
    return result;
}

uint32 PlayerLifecycle::EnterSelectedLevel(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006D820, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    uint32 frame = guest_stack - 0x70;
    ObjectSlot::Checked(event_slot).state.render.pose.frame = 0;
    game_progress.play_mode = (uint16)(8);
    uint32 flags = game_progress.main_flags;
    game_progress.main_flags = flags | 0x08000000;
    flags = player_motion.flags;
    player_motion.flags = flags & 0xfdffffff;
    game_progress.camera_modes.Pop(frame);
    ObjectSlot *linked = this->objects.sequence_tv;
    uint32 desc = ObjectSlot::Checked(linked).state.render.custom_data;
    const LevelTvSettings &settings = LevelTvSettings::FromLevel(desc);
    const uint8 *root_name = (const uint8 *)settings.name;
    char *level_name = FormatTvLevelName(game_progress.results_scene.text + 12, root_name, (uint32)settings.suffix);
    level_selection.EnterLevel(root_name, (uint8 *)level_name, frame);
    free(level_name);
    uint32 result = game_progress.sequence_level_b;
    game_progress.sequence_level_a = (uint16)(result);
    return result;
}

uint32 PlayerLifecycle::UpdateTvTransition(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006D8C4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    if (player_lifecycle.IsResultsTransition() != 0)
        return player_lifecycle.UpdateResultsTransition(event_slot, frame);
    return player_lifecycle.EnterSelectedLevel(event_slot, frame);
}

uint32 PlayerLifecycle::CheckDeathHeight(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80073630, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 state = player_motion.mode;
    if (state - 4 < 2)
        return 1;
    uint32 flags = game_progress.main_flags;
    if ((flags & 0x40000) == 0)
    {
        sint32 height = actor.pose.pos.xyz.z;
        sint32 floor = game_progress.level_bindings.Level().minimum_height;
        if (height >= floor)
            return 3;
    }
    if (state == 3 && this->asset.runtime.travel.air <= 0)
        this->asset.runtime.travel.air = (sint16)(0xffffffff);
    else
    {
        this->asset.runtime.travel.air = (sint16)(187);
        if (player_motion.mode == 1)
            this->ClearPlayerContacts(event_slot);
    }
    player_motion.mode = 4;
    sint32 choice = (sint32)game_random.Next() % 7;
    switch (choice)
    {
        case 0:
            actor.pose.animation = 13;
            break;
        case 1:
            actor.pose.animation = 45;
            break;
        case 2:
            actor.pose.animation = 73;
            break;
        case 3:
            actor.pose.animation = 74;
            break;
        case 4:
            actor.pose.animation = 75;
            break;
        case 5:
            actor.pose.animation = 76;
            break;
        case 6:
            actor.pose.animation = 77;
            break;
        default:
            break;
    }
    if (this->objects.mount != 0)
        actor.pose.animation = 76;
    actor.pose.frame = 0;
    player_motion.velocity[2] = 0;
    player_motion.acceleration[2] = 0;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    this->asset.rots.commands[0].y = (sint16)(0);
    flags = player_motion.flags;
    player_motion.flags = flags & 0xffffffef;
    flags = game_progress.game_flags;
    game_progress.game_flags = flags | 4;
    game_progress.hud.Hide(5);
    return game_progress.hud.Hide(6);
}

uint32 PlayerLifecycle::BeginDeathFade(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074AB0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->CheckDeathHeight(event_slot);
    uint32 flags = game_progress.game_flags;
    uint32 enabled = game_progress.sound.active;
    game_progress.game_flags = flags | 0x20000;
    if (enabled != 0)
    {
        if ((uint16)((uint32)game_progress.sound.effects_enabled | ((uint32)game_progress.sound.music_enabled << 8)) != 0)
            audio_state.ResetLevelAudio();
    }
    game_progress.health_cur = (uint16)(0);
    game_progress.transition_effect_counter = (uint16)(0xffffffe2);
    game_progress.transition_effect_duration = (uint16)(30);
    game_progress.transition_effect_mode = (uint16)(0);
    ObjectSlot::Checked(event_slot).state.render.pose.animation = 19;
    uint32 result = game_progress.camera_modes.Current();
    if (result != 2)
    {
        result = game_progress.camera_modes.Request(8, frame);
    }
    return result;
}
