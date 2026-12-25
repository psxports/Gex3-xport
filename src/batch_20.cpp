#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "level_selection.h"

uint32 G3Function8002AF90(uint32 command)
{
    FUNCTION_MARKER(0x8002af90, "SLUS_008.06");
    static const uint32 object_word = 0x656a626f;
    static const uint32 clear_word = 0x61656c63;
    static const uint32 set_word = 0x5f746573;
    static const uint32 semi_word = 0x696d6573;
    static const uint32 mirror_word = 0x7272696d;
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    uint32 object = 0;
    while (record < end)
    {
        uint32 word = r_u32(record);
        uint32 expected = object_word;
        if (word == expected)
        {
            uint32 step = r_u32(record + 8);
            record += step << 2;
            if (record < end)
                object = G3FindLevelResourceByName(record);
        }
        else
        {
            expected = clear_word;
            bool clear = word == expected;
            bool selected = clear;
            if (!selected)
            {
                expected = set_word;
                selected = word == expected;
            }
            if (selected)
            {
                word = r_u32(record + 12);
                expected = semi_word;
                if (word == expected)
                {
                    word = r_u32(record + 16);
                    expected = mirror_word;
                    if (word == expected && object != 0)
                    {
                        uint32 flags = r_u32(object + 0x30);
                        w_u32(object + 0x30, clear ? flags & 0xff7fffff : flags | 0x00800000);
                    }
                }
            }
        }
        uint32 step = r_u32(record + 8);
        record += step << 2;
    }
    return 0;
}

uint32 G3Function80027960(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027960, "SLUS_008.06");
    static const uint32 remember_0 = 0x656d6572;
    static const uint32 remember_1 = 0x7265626d;
    static const uint32 forget_0 = 0x67726f66;
    static const uint32 forget_1 = 0x5f5f7465;
    static const uint32 if_word = 0x5f5f6669;
    static const uint32 if_coin_0 = 0x6f636669;
    static const uint32 if_coin_1 = 0x6f626e69;
    static const uint32 call_word = 0x6c6c6163;
    uint32 frame = guest_stack - 0x28;
    uint32 word = r_u32(command + 12);
    uint32 expected = remember_0;
    if (word == expected)
    {
        word = r_u32(command + 16);
        expected = remember_1;
        if (word == expected)
        {
            uint32 game = game_progress.game_root_address;
            game_progress.SetNamedFlag(game, (const uint8 *)psx_addr(command + 24, 8), 1);
            return 0;
        }
    }
    word = r_u32(command + 12);
    expected = forget_0;
    if (word == expected)
    {
        uint32 second = r_u32(command + 16);
        expected = forget_1;
        if (second == expected)
        {
            uint32 game = game_progress.game_root_address;
            game_progress.SetNamedFlag(game, (const uint8 *)psx_addr(command + 24, 8), 0);
            return 0;
        }
    }
    else
        word = r_u32(command + 12);
    expected = if_word;
    if (word == expected)
    {
        uint32 game = game_progress.game_root_address;
        uint32 value;
        uint32 valid = game_progress.ReadNamedFlag(game, (const uint8 *)psx_addr(command + 24, 8), &value, 0);
        if (valid == 0)
            return 0xffffffff;
        uint32 branch = G3Function80027904(command, call_word);
        if (branch != 0)
            return value != 0 ? r_u32(branch + 12) : 0xfffffffe;
        return value != 0 ? 0xfffffffe : 0xffffffff;
    }
    expected = if_coin_0;
    if (word != expected)
        return 0;
    word = r_u32(command + 16);
    expected = if_coin_1;
    if (word != expected)
        return 0;
    uint32 placement = r_u32(command + 24);
    if (placement == 0)
        return 0;
    uint32 bit = G3PlacementResourceOrdinal(placement);
    uint32 game = game_progress.game_root_address;
    uint32 index = game_progress.current_level;
    sint32 flags = (sint16)game_progress.ReadLevelItemMask(game, 1, index);
    return (((uint32)(flags >> (bit & 31))) & 1) != 0 ? 0xfffffffe : 0xffffffff;
}

uint32 G3Function80057C44(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057c44, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    static const uint32 keys[15][2] = {
        {0x706d756a, 0x65766f6d}, // Jumpmove
        {0x706d756a, 0x746c6974}, // Jumptilt
        {0x74736964, 0x5f78616d}, // Distmax_
        {0x6f746f67, 0x5f6d6163}, // Gotocam_
        {0x6f746f67, 0x5f736f70}, // Gotopos_
        {0x6f746f67, 0x70646e65}, // Gotoendp
        {0x73657270, 0x69647465}, // Presetdi
        {0x6d627573, 0x5f65646f}, // Submode_
        {0x6d697773, 0x6c696563}, // Swimceil
        {0x6c6c6f63, 0x5f656469}, // Collide_
        {0x6f626f6e, 0x5f5f5f78}, // Nobox___
        {0x726f6f64, 0x6e65706f}, // Dooropen
        {0x726f6f64, 0x736f6c63}, // Doorclos
        {0x6d697773, 0x75726874}, // Swimthru
        {0x6e727574, 0x69646172}, // Turnradi
    };
    uint32 word = 0;
    bool previous_first_match = false;
    for (uint32 operation = 0; operation < 15; ++operation)
    {
        if (operation == 0 || (operation & 1) != 0 || !previous_first_match)
            word = r_u32(command + 12);
        uint32 expected = keys[operation][0];
        previous_first_match = word == expected;
        if (!previous_first_match)
            continue;
        uint32 second = r_u32(command + 16);
        expected = keys[operation][1];
        if (second != expected)
            continue;
        switch (operation)
        {
        case 0:
        {
            game_progress.camera_heading_override = (uint32)(1);
            uint32 result = r_u16(camera + 0x18);
            game_progress.camera_motion_heading = (uint16)(result);
            return result;
        }
        case 1:
            game_progress.camera_heading_override = (uint32)(0);
            return 0x800a0000;
        case 2:
        {
            uint32 distance = r_u32(command + 24);
            uint32 current = game_progress.camera_motion_radius;
            if ((sint32)distance >= (sint32)current)
                return 0;
            game_progress.camera_motion_radius = (uint32)(distance);
            uint32 value = r_u16(command + 24);
            game_progress.camera_motion_distance = (uint16)(value);
            value = r_u32(command + 24);
            game_progress.camera_motion_radius_previous = (uint32)(value);
            return value;
        }
        case 3:
        {
            uint32 result = game_progress.HasSavedPosition();
            if (result != 0)
                return result;
            uint32 source = r_u32(command + 24);
            if (source == 0)
                return 0;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 target = r_u16(source + axis * 2);
                uint32 current = r_u16(camera + axis * 2);
                (void)target;
                (void)current;
            }
            uint32 target_angle = r_u16(source + 0xc);
            uint32 current_angle = r_u16(camera + 0x1c);
            uint32 game = game_progress.game_root_address;
            return G3Function80057A34(camera, game, (sint16)(target_angle - current_angle), frame);
        }
        case 4:
        case 5:
        {
            uint32 result = game_progress.HasSavedPosition();
            if (result != 0)
                return result;
            uint32 source = r_u32(command + 24);
            if (source == 0)
                return 0;
            uint32 offset = operation == 4 ? 0 : 0x10;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 value = r_u16(source + offset + axis * 2);
                w_u16(camera + axis * 2, value);
            }
            return G3Function8005798C(camera, frame);
        }
        case 6:
        {
            uint32 tilt = game_progress.camera_base_pitch;
            uint32 distance = game_progress.camera_base_distance;
            game_progress.camera_motion_distance = (uint16)(distance);
            game_progress.camera_motion_heading = (uint16)(tilt);
            uint32 result = G3Function800571F8((uint32)(sint32)(sint16)tilt, (uint32)(sint32)(sint16)distance);
            game_progress.camera_motion_height = (uint16)(result);
            return result;
        }
        case 7:
        {
            uint32 mode = r_u32(command + 24);
            expected = 0x6f736261;
            if (mode == expected)
            {
                game_progress.camera_tracking_mode = (uint32)(2);
                return 2;
            }
            expected = 0x6c6c6f66;
            game_progress.camera_tracking_mode = (uint32)(mode == expected ? 1 : 0);
            return 1;
        }
        case 8:
        case 13:
        {
            uint32 result = r_u32(command + 24) == 0;
            if (operation == 8)
                game_progress.camera_horizontal_lock = result;
            else
                game_progress.camera_vertical_lock = result;
            return result;
        }
        case 9:
        {
            uint32 result = game_progress.camera_control_flags | 0x200;
            game_progress.camera_control_flags = result;
            uint32 words[3];
            for (uint32 index = 0; index < 3; ++index)
            {
                uint32 source = command + 24 + index * 4;
                uint32 high_address = source + 3;
                uint32 high_lane = high_address & 3;
                uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                uint32 low_lane = source & 3;
                uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
                words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            }
            for (uint32 index = 0; index < 3; ++index)
            {
                game_progress.SetCameraClipWord(index, words[index]);
            }
            return result;
        }
        case 10:
        case 11:
        case 12:
        {
            uint32 flags = game_progress.camera_control_flags;
            uint32 result = operation == 10 ? flags & 0xfffffdff : (operation == 11 ? flags | 0x400 : flags & 0xfffffbff);
            game_progress.camera_control_flags = result;
            return result;
        }
        case 14:
        {
            uint32 mode = r_u32(command + 24);
            expected = 0x68676974;
            uint32 result = mode == expected ? 1638 : 2340;
            game_progress.camera_turn_scale = (uint32)(result);
            return result;
        }
        }
    }
    return previous_first_match ? 0x800a0000 : 0x8009edb0;
}

uint32 G3Function800158E4(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800158e4, "SLUS_008.06");
    static const uint32 command_keys[7][2] = {
        {0x656e6963, 0x6974616d}, // Cinemati
        {0x6d6d6163, 0x5f65646f}, // Cammode_
        {0x726d6163, 0x5f656369}, // Camrice_
        {0x656d6163, 0x5f5f6172}, // Camera__
        {0x72746e69, 0x5f5f5f6f}, // Intro___
        {0x656a626f, 0x5f5f7463}, // Object__
        {0x656d6167, 0x74617473}, // Gamestat
    };
    uint32 frame = guest_stack - 0x20;
    uint32 data = command + 4;
    uint32 word = r_u32(command + 4);
    uint32 expected = command_keys[0][0];
    uint32 count = r_u32(data + 8);
    bool previous_first_match = false;
    for (uint32 operation = 0; operation < 7; ++operation)
    {
        if (operation != 0)
        {
            if ((operation & 1) != 0 || !previous_first_match)
                word = r_u32(data);
            expected = command_keys[operation][0];
        }
        previous_first_match = word == expected;
        if (!previous_first_match)
            continue;
        uint32 second = r_u32(data + 4);
        expected = command_keys[operation][1];
        if (second != expected)
            continue;
        uint32 game = game_progress.game_root_address;
        uint32 camera = r_u32(game + 0x4c);
        switch (operation)
        {
        case 0:
            cinematic_sequences.Configure(camera, data, frame);
            break;
        case 1:
            G3Function8004DB64(camera, data, frame);
            break;
        case 2:
            G3Function80057C44(camera, data, frame);
            break;
        case 3:
            G3Function8004DD0C(camera, data, frame);
            break;
        case 4:
            G3Function8002AD3C(data, frame);
            break;
        case 5:
            G3Function8002AF90(data);
            break;
        case 6:
        {
            uint32 branch = G3Function80027960(data, frame);
            if (branch == 0xffffffff)
                return 0;
            if (branch != 0 && branch != 0xfffffffe)
                script_suspension.RunObjectScript(object, branch + 4, frame);
            break;
        }
        }
        return count + 1;
    }
    return count + 1;
}

uint32 G3Function8004F584(uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8004f584, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 mode = game_progress.camera_current_state;
    if (mode != 5)
        return 0xffffffff;
    uint32 descriptor = cinematic_sequences.camera_path;
    uint32 path = r_u32(descriptor);
    if (operands != 0)
        operands->first_glyph = 0x800a22c0;
    return VectorPathElapsedTime(path, cinematic_sequences.camera_cursor.bytes, frame, operands) & 0xffff;
}

uint32 G3Function8004D880(uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8004d880, "SLUS_008.06");
    return G3Function8004F584(guest_stack - 0x18, operands);
}

uint32 G3Function8004F5D4(void)
{
    FUNCTION_MARKER(0x8004f5d4, "SLUS_008.06");
    cinematic_sequences.skip_requested = 1;
    return 1;
}

uint32 G3Function8004DAFC(void)
{
    FUNCTION_MARKER(0x8004dafc, "SLUS_008.06");
    return G3Function8004F5D4();
}


uint32 G3Function8006A5C0(uint32 context)
{
    FUNCTION_MARKER(0x8006a5c0, "SLUS_008.06");
    return save_menu_layout.Game(context);
}

uint32 G3Function8006B83C(uint32 context)
{
    FUNCTION_MARKER(0x8006b83c, "SLUS_008.06");
    uint32 game = G3Function8006A5C0(context);
    game_progress.lives = 5;
    game_progress.seen_sequences = 0;
    game_progress.health_current = (uint16)(4);
    game_progress.health_maximum = (uint16)(4);
    game_progress.item_count_a = 0;
    game_progress.item_count_b = 0;
    game_progress.item_count_c = 0;
    game_progress.fifty_reward_claimed = 0;
    game_progress.level_completion_flags = 0;
    for (uint32 index = 0; index < 4; ++index)
        game_progress.named_flags[index] = 0;
    game_progress.ResetLevelItemMasks();
    game_progress.ResetLevelMarks();
    return game + 0x67f8;
}




uint32 G3Function8006A538(uint32 context, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8006a538, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function8006B83C(context);
    uint32 argument = r_u32(0x800a0060);
    save_menu_layout.StartPages(context, G3Function8006A350, 0, argument, frame);
    uint32 result = save_menu_layout.SetScale(0xaf0);
    if (operands != 0)
    {
        operands->first_glyph = 0xaf0;
        operands->second_glyph = 0;
        operands->third_glyph = argument;
    }
    return result;
}


uint32 G3Function800275E0(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800275e0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    game_progress.replay_pending = (uint8)(1);
    uint32 state = level_selection.NextReplayLevel();
    return G3Function80027584(state, frame);
}

uint32 G3Function800635FC(uint32 context, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800635fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 object = r_u32(context + 0x14);
    uint32 flags = G3Function80063594(object);
    uint32 callback = r_u32(context + 8);
    if (callback != 0)
        return collision_state.QueryLevel((uint8 *)psx_addr(context, 28), (uint8 *)psx_addr(r_u32(context), 20), (const uint8 *)psx_addr(r_u32(context + 4), 6), level, flags, 0, frame);
    return 0;
}

uint32 G3Function800634FC(const uint16 *position, uint32 radius, uint32 bounds)
{
    FUNCTION_MARKER(0x800634fc, "SLUS_008.06");
    sint32 extent = (sint32)(radius << 16) >> 16;
    sint32 coordinate = (sint16)position[2];
    sint32 limit = r_s16(bounds + 0xa);
    if (coordinate - extent >= limit)
        return 0;
    limit = r_s16(bounds + 4);
    if (limit >= coordinate + extent)
        return 0;
    coordinate = (sint16)position[1];
    limit = r_s16(bounds + 8);
    if (coordinate - extent >= limit)
        return 0;
    limit = r_s16(bounds + 2);
    if (limit >= coordinate + extent)
        return 0;
    coordinate = (sint16)position[0];
    limit = r_s16(bounds + 6);
    if (coordinate - extent >= limit)
        return 0;
    limit = r_s16(bounds);
    return limit < coordinate + extent ? 1 : 0;
}







uint32 G3Function8006340C(uint32 current, uint32 previous, uint32 geometry, uint32 output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006340c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 detail;
    return collision_state.QueryPlaneIntersection((uint8 *)psx_addr(current, 20), (const uint8 *)psx_addr(previous, 6), geometry, output, (uint8 *)&detail, 0, frame);
}
