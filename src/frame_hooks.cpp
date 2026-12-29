#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "object_pool.h"

static void IgnoreGameModeOneInput(void)
{
    FUNCTION_MARKER(0x80011f98, "SLUS_008.06");
}

static void IgnoreOptionalButtonPress(void)
{
    FUNCTION_MARKER(0x8001294c, "SLUS_008.06");
}

uint32 GameProgress::UpdateMenusAndCodes(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011854, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = this->game_flags;
    const ControllerButtons *controls;
    bool raw_controls_sel = false;
    if ((flags & 0x10) == 0)
        controls = &this->mapped_controls[0].buttons;
    else
    {
        controls = &this->inactive_controls.buttons;
        flags = this->main_flags;
        if ((flags & 0x40000) != 0)
            raw_controls_sel = true;
    }
    sint32 mode = (sint32)(sint16)this->play_mode;
    if (mode == 0)
    {
        sint32 state = (sint32)(sint16)this->game_mode;
        if (state == 1)
            IgnoreGameModeOneInput();
    }
    else if (mode == 4)
    {
        debug_menu_state.RemoteRow().minimum = this->remote_count;
        debug_menu_state.Update(frame);
    }
    else if (mode == 6)
        UpdatePauseMenu(frame);
    else if (mode == 7)
        this->DisablePlayerInput();
    flags = this->main_flags;
    if ((flags & 0x4000) != 0)
    {
        uint32 pressed = raw_controls_sel ? this->raw_controls[0].pressed : controls->pressed;
        if ((pressed & 0x400) != 0)
            IgnoreOptionalButtonPress();
    }
    return code_sequence_recognizer.Update(frame);
}

void PlayerLifecycle::RunPlayerStage(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026C00, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 frame = guest_stack - 0x20;
    game_progress.player_stage = 1;
    uint32 state = player->state.behavior.player.mode;
    if (state != 7)
    {
        this->Update(frame);
        game_progress.player_stage = 1;
    }
}

void IgnoreOverlayCallback3(void)
{
    FUNCTION_MARKER(0x800126bc, "SLUS_008.06");
}

void IgnoreOverlayCallback4(void)
{
    FUNCTION_MARKER(0x800126c4, "SLUS_008.06");
}

void IgnoreOverlayCallback6(void)
{
    FUNCTION_MARKER(0x800126cc, "SLUS_008.06");
}

void IgnoreOverlayCallback5(void)
{
    FUNCTION_MARKER(0x800126d4, "SLUS_008.06");
}

void IgnoreOverlayCallback2(void)
{
    FUNCTION_MARKER(0x800126dc, "SLUS_008.06");
}

void IgnoreOverlayCallback1(void)
{
    FUNCTION_MARKER(0x800126ec, "SLUS_008.06");
}

void IgnoreOverlayCallback7(void)
{
    FUNCTION_MARKER(0x80012f94, "SLUS_008.06");
}

void IgnoreOverlayCallback8(void)
{
    FUNCTION_MARKER(0x80012f9c, "SLUS_008.06");
}

uint32 GameProgress::DisablePlayerInput()
{
    FUNCTION_MARKER(0x8001292c, "SLUS_008.06");
    uint32 flags = player_lifecycle.default_slot.state.render.flags | 0x100;
    player_lifecycle.default_slot.state.render.flags = flags;
    return flags;
}

void BeforeFrameUpdate(void)
{
    FUNCTION_MARKER(0x80026904, "SLUS_008.06");
}

uint32 GameProgress::RunFrameServices(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026EC4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->frame_service_stage = 1;
    uint32 result = this->UpdateMenusAndCodes(frame);
    this->frame_service_stage = 1;
    return result;
}

void AfterIntroUpdate(void)
{
    FUNCTION_MARKER(0x80026EFC, "SLUS_008.06");
}

uint32 GameProgress::ConsumePendingTransition()
{
    FUNCTION_MARKER(0x80026F04, "SLUS_008.06");
    sint32 value = (sint32)(sint16)this->transition_pending;
    if (value != 0)
        this->transition_pending = (uint16)(0);
    return (uint32)value;
}

void AfterFramePresentation(void)
{
    FUNCTION_MARKER(0x80026F20, "SLUS_008.06");
}

void BeforeFrameLighting(void)
{
    FUNCTION_MARKER(0x8002BD64, "SLUS_008.06");
}

void AfterFrameLighting(void)
{
    FUNCTION_MARKER(0x8002BD6C, "SLUS_008.06");
}

void AfterFrameOverlay(void)
{
    FUNCTION_MARKER(0x80026438, "SLUS_008.06");
}
