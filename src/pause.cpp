#include <string.h>

#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "save_slots.h"
#include "level_selection.h"

uint32 GameProgress::ControllerMissingForSixteenTicks() const
{
    FUNCTION_MARKER(0x80012a14, "SLUS_008.06");
    sint32 count = (sint32)this->pad_missing_count;
    return count >= 0x10 ? 1 : 0;
}

void GameProgress::CheckMissingController()
{
    FUNCTION_MARKER(0x80012A28, "SLUS_008.06");
    if (ControllerMissingForSixteenTicks() != 0)
    {
        game_text_state.QueueLargeDepth(540);
        TextFormatOperands operands;
        game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(64), 200, 0, 0, &operands);
        game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(65), 240, operands.fmt_arg1, operands.fmt_arg2, 0);
        if ((sint32)(sint16)this->play_mode == 0 && this->cur_level != 27)
            this->PauseGame();
    }
}

void GameProgress::PauseGame()
{
    FUNCTION_MARKER(0x80012AB4, "SLUS_008.06");
    if ((this->main_flags & 0x40000) == 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 state = player->state.behavior.player.mode;
    if (state == 4 || state == 5)
        return;
    if (this->transition_remaining != 0 || state == 6)
        return;
    if ((this->game_flags & 0x80) != 0)
        return;
    if (this->cur_level == 255 && this->pad_missing_count == 0)
        return;
    audio_state.PauseGameAudio();
    voice_stream.StopVoices();
    if (this->cur_level != 255)
        audio_state.PlayEffect(0x81b, 0x74, 0x40, 0);
    ObjectSlot *owner = this->level_bindings.player;
    player = &player_lifecycle.default_slot;
    uint32 saved_flags = ObjectSlot::Checked(owner).state.render.flags;
    uint32 player_flags = player->state.render.flags;
    state = player->state.behavior.player.mode;
    player->state.behavior.player.mode = 7;
    player->state.render.flags = player_flags | 0x100;
    this->pause_transition_word = 0;
    this->pause_snapshot.player_flags = saved_flags;
    this->pause_snapshot.player_mode = state;
    save_menu_layout.StartPause();
    uint32 level = this->cur_level;
    this->play_mode = (uint16)(6);
    if (level < 255)
        this->main_flags = this->main_flags | 0x10;
    this->hud.ShowPawCoins();
    uint32 value = this->lives;
    this->hud.Show(0, value);
    this->hud.ShowHealth();
    uint32 input = this->mapped_controls[0].buttons.pressed;
    uint32 count = this->pacing.render_frames;
    this->pause_snapshot.pressed_buttons = input;
    this->pause_snapshot.held_buttons = this->mapped_controls[0].buttons.held;
    this->pause_snapshot.axis_x = this->raw_controls[0].axis_x;
    value = this->raw_controls[0].axis_y;
    this->pause_menu_ready = 0;
    this->pause_snapshot.render_frames = count;
    this->pause_snapshot.axis_y = value;
    this->frame_buffers.CapturePauseFrame();
    pad_vibration.PauseEffects();
}

void GameProgress::ResumePausedGame()
{
    FUNCTION_MARKER(0x80012C5C, "SLUS_008.06");
    uint32 active = this->pause_menu_ready;
    if (active == 0 || (sint32)(sint16)this->play_mode != 6)
        return;
    this->frame_buffers.ReleasePauseFrame();
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 flags = this->main_flags;
    uint32 state = this->pause_snapshot.player_mode;
    this->main_flags = flags & 0xffffffef;
    player->state.behavior.player.mode = state;
    flags = player->state.render.flags;
    uint32 saved_flags = this->pause_snapshot.player_flags;
    player->state.render.flags = flags & 0xfffffeff;
    player->state.render.flags = saved_flags;
    this->ResumePlay();
    this->pause_transition_word = 0;
    audio_state.ResumeGameAudio();
    uint32 count = this->pause_snapshot.render_frames;
    this->play_mode = (uint16)(0);
    this->pacing.render_frames = count;
    this->mapped_controls[0].buttons.pressed = this->pause_snapshot.pressed_buttons;
    this->raw_controls[0].axis_x = this->pause_snapshot.axis_x;
    this->raw_controls[0].axis_y = this->pause_snapshot.axis_y;
    audio_state.PlayEffect(0x81b, 0x74, 0x40, 0xffffff9c);
    pad_vibration.ResumeEffects();
}

void GameTextState::RenderPauseText()
{
    FUNCTION_MARKER(0x80012da0, "SLUS_008.06");
    this->Render();
}

void GameProgress::UpdatePauseMenu(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012dc0, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 frame = guest_stack - 0x38;
    sint32 mode = (sint32)(sint16)this->session_mode;
    if (mode != 0)
        return;
    voice_stream.Update();
    uint32 flags = this->main_flags;
    player = &player_lifecycle.default_slot;
    this->main_flags = flags | 0x10;
    flags = player->state.render.flags;
    player->state.render.flags = flags | 0x100;
    this->CheckMissingController();
    CardinalDirections dirs;
    this->mapped_controls[0].ReadCardinalDirections(dirs);
    if (this->pause_menu_ready != 0 && (this->raw_controls[0].pressed & 0x4000) != 0)
    {
        if (save_session.MenuActive() == 0)
        {
            uint32 result = this->game_flags | 0x200000;
            this->game_flags = result;
            return;
        }
    }
    player = &player_lifecycle.default_slot;
    uint32 activity = player->state.behavior.player.action;
    bool menu = activity == 1;
    if (!menu && activity == 0x80000000)
    {
        ObjectSlot *mount = player_lifecycle.objects.mount;
        if (mount != 0)
        {
            ObjectEventHandler callback = mount->state.render.event_handler;
            if (!callback.Empty())
                menu = callback.Invoke(mount, this, 0x7f2, 0, frame) != 0;
        }
    }
    if (menu && (sint32)this->pad_missing_count < 16)
    {
        save_menu_layout.DrawPage(1, frame);
    }
    else
    {
        this->frame_buffers.DrawPauseBackdrop();
        game_text_state.QueueLargeDepth(0x21c);
        game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(0x2e), 0x50, 0, 0, 0);
    }
    uint32 value = this->lives;
    this->pause_menu_ready = 1;
    this->hud.Show(0, value);
    value = (uint32)(sint32)(sint16)this->health_cur;
    this->hud.Show(7, value);
    value = this->level_item_count;
    this->hud.Show(1, value);
    value = this->bonus_coins;
    this->hud.Show(2, value);
    value = this->paw_coins;
    this->hud.Show(4, value);
    value = this->remote_count;
    this->hud.Show(3, value);
    game_text_state.RenderPauseText();
}

uint32 GameProgress::ResumePlay()
{
    FUNCTION_MARKER(0x80027118, "SLUS_008.06");
    if ((sint32)(sint16)this->play_mode == 4)
        debug_menu_state.SaveSelection();
    ObjectSlot *owner = this->level_bindings.player;
    this->play_mode = (uint16)(0);
    ObjectSlot::Checked(owner).state.render.flags &= 0xfffffeff;
    return PackedObjectIdentity::From(owner).identity;
}

void GameProgress::HandleMenuButtons()
{
    FUNCTION_MARKER(0x800271F8, "SLUS_008.06");
    if (((this->main_flags & 0x40000) == 0 || (this->script_flags & 0x4810) != 0) && (this->mapped_controls[0].buttons.pressed & 0x8000) != 0)
    {
        sint32 mode = (sint32)(sint16)this->play_mode;
        if (mode == 0)
            this->play_mode = (uint16)(4);
        else if (mode == 7)
        {
            this->frame_buffers.ResetDisplayPages();
            this->play_mode = (uint16)(0);
        }
        else if (mode != 6)
            this->ResumePlay();
    }
    this->CheckMissingController();
    if ((this->raw_controls[0].pressed & 0x4000) != 0 && (this->main_flags & 0x40000) != 0)
    {
        if (this->camera_modes.InCinematicMode() == 0 && (sint32)(sint16)this->play_mode == 0)
            this->PauseGame();
    }
    if ((this->game_flags & 0x200000) != 0)
    {
        this->ResumePausedGame();
        uint32 flags = this->game_flags;
        this->game_flags = flags & 0xffdfffff;
    }
    if ((sint32)(sint16)this->session_mode != 0)
        this->ResumePlay();
}
