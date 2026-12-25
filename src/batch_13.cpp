#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "level_selection.h"
#include <string.h>

uint32 G3Function8005B8D4(uint32 angle, uint32 matrix)
{
    FUNCTION_MARKER(0x8005B8D4, "SLUS_008.06");
    G3AnglePair pair = G3Function8005B6B0(angle);
    uint32 negative_sine = (0u - pair.sine) << 16;
    uint32 cosine = pair.cosine & 0xffff;
    uint32 packed = cosine | negative_sine;
    uint32 sine = pair.sine << 16;
    w_u32(matrix, 0x1000);
    w_u32(matrix + 4, 0);
    w_u32(matrix + 8, packed);
    w_u32(matrix + 0xc, sine);
    w_u32(matrix + 0x10, cosine);
    return pair.cosine;
}

uint32 G3Function8004D9C0(void)
{
    FUNCTION_MARKER(0x8004D9C0, "SLUS_008.06");
    return game_progress.camera_view_mode;
}

uint32 G3Function8004D9F0(void)
{
    FUNCTION_MARKER(0x8004D9F0, "SLUS_008.06");
    return game_progress.camera_active_matrix_address;
}







void G3Function80026904(void)
{
    FUNCTION_MARKER(0x80026904, "SLUS_008.06");
}

uint32 G3Function8002690C(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002690C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = game_progress.game_flags;
    if ((flags & 0x40000) == 0)
        return 0xfffb0000;
    flags &= 0xfffbffff;
    game_progress.game_flags = flags;
    return G3Function80024254(game, flags, frame);
}

uint32 G3Function80026EC4(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026EC4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.frame_service_stage = 1;
    uint32 result = G3Function80011854(game, frame);
    game_progress.frame_service_stage = 1;
    return result;
}

void G3Function80026EFC(void)
{
    FUNCTION_MARKER(0x80026EFC, "SLUS_008.06");
}

uint32 G3Function80026F04(uint32 game)
{
    FUNCTION_MARKER(0x80026F04, "SLUS_008.06");
    sint32 value = (sint32)(sint16)game_progress.transition_pending;
    if (value != 0)
        game_progress.transition_pending = (uint16)(0);
    return (uint32)value;
}

void G3Function80026F20(void)
{
    FUNCTION_MARKER(0x80026F20, "SLUS_008.06");
}


uint32 G3Function8002B0F0(uint32 game)
{
    FUNCTION_MARKER(0x8002B0F0, "SLUS_008.06");
    uint32 result = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3ActiveObjects active_objects(result);
    const uint32 &object = active_objects.current;
    while (object != 0)
    {
        result = r_u16(object + 0x58);
        uint32 position_y = r_u16(object + 0x5a);
        uint32 position_z = r_u16(object + 0x5c);
        uint32 rotation_x = r_u16(object + 0x60);
        uint32 rotation_y = r_u16(object + 0x62);
        uint32 rotation_z = r_u16(object + 0x64);
        uint32 scale_x = r_u16(object + 0x68);
        uint32 scale_y = r_u16(object + 0x6a);
        uint32 scale_z = r_u16(object + 0x6c);
        w_u16(object + 0x70, result);
        w_u16(object + 0x72, position_y);
        w_u16(object + 0x74, position_z);
        w_u16(object + 0x78, rotation_x);
        w_u16(object + 0x7a, rotation_y);
        w_u16(object + 0x7c, rotation_z);
        w_u16(object + 0x80, scale_x);
        w_u16(object + 0x82, scale_y);
        w_u16(object + 0x84, scale_z);
        active_objects.Advance();
    }
    return result;
}

uint32 G3Function8004DACC(void)
{
    FUNCTION_MARKER(0x8004DACC, "SLUS_008.06");
    return game_progress.camera_current_state == 5 ? 1 : 0;
}

uint32 G3Function80027118(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027118, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if ((sint32)(sint16)game_progress.play_mode == 4)
        debug_menu_state.SaveSelection(frame);
    uint32 owner = r_u32(game + 0x50);
    game_progress.play_mode = (uint16)(0);
    uint32 flags = r_u32(owner + 0x10);
    w_u32(owner + 0x10, flags & 0xfffffeff);
    return owner;
}

void G3Function800271F8(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800271F8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (((game_progress.main_flags & 0x40000) == 0 || (game_progress.script_flags & 0x4810) != 0) && (r_u32(game + 0x74) & 0x8000) != 0)
    {
        sint32 mode = (sint32)(sint16)game_progress.play_mode;
        if (mode == 0)
            game_progress.play_mode = (uint16)(4);
        else if (mode == 7)
        {
            game_progress.frame_buffers.ResetDisplayPages();
            game_progress.play_mode = (uint16)(0);
        }
        else if (mode != 6)
            G3Function80027118(game, frame);
    }
    G3Function80012A28(frame);
    uint32 global_game = game_progress.game_root_address;
    if ((game_progress.raw_controls[0].pressed & 0x4000) != 0 && (game_progress.main_flags & 0x40000) != 0)
    {
        r_u32(game + 0x4c);
        if (G3Function8004DACC() == 0 && (sint32)(sint16)game_progress.play_mode == 0)
            G3Function80012AB4(game, frame);
    }
    if ((game_progress.game_flags & 0x200000) != 0)
    {
        G3Function80012C5C(game, frame);
        uint32 flags = game_progress.game_flags;
        game_progress.game_flags = flags & 0xffdfffff;
    }
    if ((sint32)(sint16)game_progress.session_mode != 0)
        G3Function80027118(game, frame);
}







void G3Function80012A28(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012A28, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (G3Function80012A14() != 0)
    {
        G3Function80021A74(540);
        G3TextMeasureOperands operands;
        G3Function800234A0(G3NativeText(64), 200, 0, 0, frame, &operands);
        G3Function800234A0(G3NativeText(65), 240, operands.second_glyph, operands.third_glyph, frame, 0);
        uint32 game = game_progress.game_root_address;
        if ((sint32)(sint16)game_progress.play_mode == 0 && game_progress.current_level != 27)
            G3Function80012AB4(game, frame);
    }
}

void G3Function80012AB4(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012AB4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if ((game_progress.main_flags & 0x40000) == 0)
        return;
    uint32 player = player_lifecycle.object_address;
    uint32 state = r_u32(player + 0x150);
    if (state == 4 || state == 5)
        return;
    if (game_progress.transition_remaining != 0 || state == 6)
        return;
    if ((game_progress.game_flags & 0x80) != 0)
        return;
    if (game_progress.current_level == 255 && game_progress.controller_missing_count == 0)
        return;
    G3Function8003EEAC(frame);
    voice_stream.StopVoices();
    if (game_progress.current_level != 255)
        G3Function8003F1C4(0x81b, 0x74, 0x40, 0);
    uint32 owner = r_u32(game + 0x50);
    player = player_lifecycle.object_address;
    uint32 saved_flags = r_u32(owner + 0x10);
    uint32 player_flags = r_u32(player + 0x10);
    state = r_u32(player + 0x150);
    w_u32(player + 0x150, 7);
    w_u32(player + 0x10, player_flags | 0x100);
    uint32 resource = r_u32(game + 0x67e4);
    w_u32(0x8009cc04, 0);
    game_progress.pause_snapshot.player_flags = saved_flags;
    game_progress.pause_snapshot.player_mode = state;
    G3Function8006A580(resource, frame);
    uint32 level = game_progress.current_level;
    game_progress.play_mode = (uint16)(6);
    if (level < 255)
        game_progress.main_flags = game_progress.main_flags | 0x10;
    G3Function8006C610(game);
    uint32 value = game_progress.lives;
    game_progress.hud.Show(0, value);
    G3Function8007446C(game);
    uint32 input = r_u32(game + 0x74);
    uint32 count = game_progress.render_frames;
    game_progress.pause_snapshot.control_74 = input;
    game_progress.pause_snapshot.control_70 = r_u32(game + 0x70);
    game_progress.pause_snapshot.axis_x = game_progress.raw_controls[0].axis_x;
    value = game_progress.raw_controls[0].axis_y;
    game_progress.pause_menu_ready = 0;
    game_progress.pause_snapshot.render_frames = count;
    game_progress.pause_snapshot.axis_y = value;
    game_progress.frame_buffers.CapturePauseFrame();
    controller_vibration.PauseEffects();
}

void G3Function80012C5C(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012C5C, "SLUS_008.06");
    uint32 active = game_progress.pause_menu_ready;
    uint32 frame = guest_stack - 0x18;
    if (active == 0 || (sint32)(sint16)game_progress.play_mode != 6)
        return;
    game_progress.frame_buffers.ReleasePauseFrame();
    uint32 global_game = game_progress.game_root_address;
    uint32 player = player_lifecycle.object_address;
    uint32 flags = game_progress.main_flags;
    uint32 state = game_progress.pause_snapshot.player_mode;
    game_progress.main_flags = flags & 0xffffffef;
    w_u32(player + 0x150, state);
    flags = r_u32(player + 0x10);
    uint32 saved_flags = game_progress.pause_snapshot.player_flags;
    w_u32(player + 0x10, flags & 0xfffffeff);
    w_u32(player + 0x10, saved_flags);
    G3Function80027118(game, frame);
    w_u32(0x8009cc04, 0);
    G3Function8003EEE4(frame);
    global_game = game_progress.game_root_address;
    uint32 count = game_progress.pause_snapshot.render_frames;
    game_progress.play_mode = (uint16)(0);
    game_progress.render_frames = count;
    w_u32(game + 0x74, game_progress.pause_snapshot.control_74);
    game_progress.raw_controls[0].axis_x = game_progress.pause_snapshot.axis_x;
    game_progress.raw_controls[0].axis_y = game_progress.pause_snapshot.axis_y;
    G3Function8003F1C4(0x81b, 0x74, 0x40, 0xffffff9c);
    controller_vibration.ResumeEffects();
}

void GameControllerVibration::PauseEffects()
{
    FUNCTION_MARKER(0x80081038, "SLUS_008.06");
    for (uint32 group = 0; group != 2; ++group)
    {
        this->motor_output[group][1] = 0;
        this->motor_output[group][0] = 0;
        for (uint32 index = 0; index != 4; ++index)
        {
            uint32 address = 0x800a2aa2 + group * 0xd0 + index * 0x34;
            uint32 flags = r_u16(address);
            if ((flags & 1) != 0)
                w_u16(address, flags | 4);
        }
    }
}

void GameControllerVibration::ResumeEffects()
{
    FUNCTION_MARKER(0x800810A8, "SLUS_008.06");
    for (uint32 group = 0; group != 2; ++group)
    {
        for (uint32 index = 0; index != 4; ++index)
        {
            uint32 address = 0x800a2aa2 + group * 0xd0 + index * 0x34;
            uint32 flags = r_u16(address);
            w_u16(address, flags & 0xfffb);
        }
    }
}



void G3Function8002BD64(void)
{
    FUNCTION_MARKER(0x8002BD64, "SLUS_008.06");
}

void G3Function8002BD6C(void)
{
    FUNCTION_MARKER(0x8002BD6C, "SLUS_008.06");
}


void G3Function80026438(void)
{
    FUNCTION_MARKER(0x80026438, "SLUS_008.06");
}

void G3Function80025BA8(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80025BA8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    bool active = (sint32)game_progress.transition_remaining >= 2;
    if (active)
    {
        r_u32(game + 0x4c);
        if (G3Function8004DACC() != 0)
        {
            uint32 level = game_progress.current_level;
            active = level == 20 || level == 21;
        }
    }
    if (!active)
    {
        if (game_progress.transition_remaining == 1)
        {
            uint32 owner = r_u32(game + 0x50);
            w_u32(owner + 0x10, r_u32(owner + 0x10) & 0xfffffeff);
            owner = r_u32(game + 0x50);
            w_u32(owner + 0x14, r_u32(owner + 0x14) & 0xffffff7f);
            owner = r_u32(game + 0x50);
            w_u32(owner + 0x14, r_u32(owner + 0x14) & 0xfffffeff);
            owner = r_u32(game + 0x50);
            w_u32(owner + 0x14, r_u32(owner + 0x14) | 0x40);
            uint32 completed = game_progress.transition_count;
            game_progress.transition_remaining = 0;
            ++completed;
            game_progress.transition_count = completed;
            G3Function8004DF4C(0, completed);
        }
        return;
    }
    uint32 owner = r_u32(game + 0x50);
    uint32 duration = game_progress.transition_duration;
    uint32 state = r_u32(owner + 0x24);
    if (duration == 99)
    {
        w_u32(owner + 0x10, r_u32(owner + 0x10) | 0x800);
        w_u16(state + 0x120, 0);
        game_progress.transition_remaining = 0;
        return;
    }
    uint32 flags = r_u32(owner + 0x10);
    uint32 player = player_lifecycle.object_address;
    w_u32(owner + 0x10, flags | 0x100);
    w_u32(player + 0x14, r_u32(player + 0x14) | 0x180);
    uint32 current = game_progress.transition_remaining;
    duration = game_progress.transition_duration;
    if (current == duration)
    {
        owner = r_u32(game + 0x50);
        w_u32(owner + 0x14, r_u32(owner + 0x14) & 0xffffffbf);
        owner = r_u32(game + 0x50);
        w_u32(owner + 0x10, r_u32(owner + 0x10) & 0xfffff7ff);
        w_u16(state + 0x120, 0);
        w_u16(state + 0x1b6, 0);
    }
    if ((sint32)game_progress.transition_remaining >= 31)
    {
        player = player_lifecycle.object_address;
        uint16 center[3];
        center[0] = r_u16(player + 0x58);
        center[1] = r_u16(player + 0x5a);
        center[2] = (uint16)(r_u16(player + 0x5c) + 0x80);
        sint32 count = (sint32)game_progress.transition_remaining;
        uint32 resource = game_progress.effect_pool_address;
        SpawnTransitionParticles(resource, game, (uint32)(count / 10), 0x80, center, 0x80, frame);
        uint32 global_game = game_progress.game_root_address;
        if ((game_progress.game_flags & 0x10000) == 0 && G3Function8003F0C8(0x81c) == 0)
            G3Function8003F1C4(0x81c, 0x5c, 0x40, 0xfffffed4);
    }
    duration = game_progress.transition_duration;
    current = game_progress.transition_remaining;
    if ((sint32)current < 10)
    {
        owner = r_u32(game + 0x50);
        w_u32(owner + 0x14, r_u32(owner + 0x14) & 0xffffff7f);
        owner = r_u32(game + 0x50);
        w_u32(owner + 0x14, r_u32(owner + 0x14) & 0xfffffeff);
    }
    else
    {
        uint32 phase = (sint32)(duration - 10) < (sint32)current ? duration - 10 : current;
        phase -= 10;
        uint32 half = (uint32)((sint32)(duration - 20) / 2);
        sint32 distance = (sint32)(phase - half);
        uint32 amount = distance >= 0 ? half - (uint32)distance : phase;
        uint32 numerator = (amount << 8) - amount;
        uint32 green;
        if (half == 0)
            green = (sint32)numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == 0x80000000 && half == 0xffffffff)
            green = 0x80000000;
        else
            green = (uint32)((sint32)numerator / (sint32)half);
        current = game_progress.transition_remaining;
        amount = half - current;
        numerator = (amount << 8) - amount;
        uint32 alpha;
        if (half == 0)
            alpha = (sint32)numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == 0x80000000 && half == 0xffffffff)
            alpha = 0x80000000;
        else
            alpha = (uint32)((sint32)numerator / (sint32)half);
        game_progress.transition_tint[0] = (uint8)(0);
        game_progress.transition_tint[2] = (uint8)(0);
        game_progress.transition_tint[1] = (uint8)(green);
        game_progress.transition_fade[0] = (uint8)((sint32)alpha < 0 ? 0 : alpha);
        uint32 value = game_progress.transition_fade[0];
        game_progress.transition_fade[1] = (uint8)(value);
        game_progress.transition_fade[2] = (uint8)(value);
    }
    if (game_progress.current_level - 23u >= 4 && game_progress.transition_count == 0 && game_progress.replay_active == 0)
    {
        uint32 level = (uint8)game_progress.current_level;
        sint32 key = level < 28 ? G3LevelCompletionVoiceKey(level) : r_s16(0x80099708 + level * 28 + 0x18);
        if (key != -1)
        {
            current = game_progress.transition_remaining;
            if (current == 10)
                voice_stream.Request((uint32)key, 0, frame);
            else if (current == 6 && voice_stream.phase != 0)
                game_progress.transition_remaining = 8;
        }
    }
    if ((sint32)(sint16)game_progress.play_mode == 0)
    {
        current = game_progress.transition_remaining;
        uint32 next = current - 1;
        game_progress.transition_remaining = next;
        if ((sint32)next >= 4)
            game_progress.transition_remaining = current - 2;
    }
    if ((game_progress.raw_controls[0].pressed & 0x4080) != 0)
        game_progress.transition_remaining = 1;
}
