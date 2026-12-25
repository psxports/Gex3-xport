#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"

uint32 G3Function80011854(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011854, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 global_game = game_progress.game_root_address;
    uint32 flags = game_progress.game_flags;
    uint32 controls;
    bool raw_controls_selected = false;
    if ((flags & 0x10) == 0)
        controls = game + 0x70;
    else
    {
        controls = 0x800a0d28;
        flags = game_progress.main_flags;
        if ((flags & 0x40000) != 0)
            raw_controls_selected = true;
    }
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode == 0)
    {
        sint32 state = (sint32)(sint16)game_progress.game_mode;
        if (state == 1)
            G3Function80011F98();
    }
    else if (mode == 4)
    {
        uint32 value = game_progress.item_count_c;
        w_u32(0x80096000, value);
        debug_menu_state.Update(game, frame);
    }
    else if (mode == 6)
        G3Function80012DC0(game, frame);
    else if (mode == 7)
        G3Function8001292C(game);
    flags = game_progress.main_flags;
    if ((flags & 0x4000) != 0)
    {
        uint32 pressed = raw_controls_selected ? game_progress.raw_controls[0].pressed : r_u32(controls + 4);
        if ((pressed & 0x400) != 0)
            G3Function8001294C();
    }
    return code_sequence_recognizer.Update(game, frame);
}
