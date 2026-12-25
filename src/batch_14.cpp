#include <stdlib.h>
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "costume_state.h"

#include "voice_stream.h"

uint32 G3Function8007620C(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007620C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 player = player_lifecycle.object_address;
    uint32 state = r_u32(player + 0x150);
    uint32 data = r_u32(player + 0x24);
    if (state != 0)
        return 0;
    if ((r_u32(data + 0xb8) & 2) != 0)
        return 0;
    if ((r_u16(data + 0xce) & 4) != 0)
        return 0;
    uint32 flags = r_u32(player + 0x154);
    if (flags == 1)
        return 1;
    if (flags != 0x80000000)
        return 0;
    uint32 linked = r_u32(data + 0x1fc);
    if (linked == 0)
        return 0;
    uint32 target = r_u32(linked + 0xec);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    return G3DispatchStateEvent(target, linked, game, 2033, 0, frame) != 0 ? 1 : 0;
}

uint32 G3Function800762C0(uint32 object)
{
    FUNCTION_MARKER(0x800762C0, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 data = r_u32(player + 0x24);
    w_u32(object + 0x150, 6);
    uint32 linked = r_u32(data + 0x1fc);
    if (linked == 0)
        w_u16(object + 0x6e, 0);
    return linked;
}

uint32 G3Function80052088(uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052088, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 saved = (uint16)game_progress.camera_transition_mode;
    game_progress.camera_transition_mode = 8;
    uint32 result = G3Function80013C54(camera, frame);
    game_progress.camera_transition_mode = (uint32)(sint32)(sint16)saved;
    return result;
}

uint32 G3Function80055014(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055014, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 owner = game_progress.camera_tracking.object_address;
    uint32 target_angle = r_u16(owner + 0x64);
    uint32 game = game_progress.game_root_address;
    target_angle = (target_angle + 2048) & 0xfff;
    uint32 camera = r_u32(game + 0x4c);
    uint32 camera_angle = r_u16(camera + 0x1c) & 0xfff;
    uint32 difference = G3Function80038B48(camera_angle, target_angle);
    if (target_angle == camera_angle)
        return 0;
    uint32 point = game_progress.camera_timed_workspace_address;
    owner = game_progress.camera_tracking.object_address;
    game = game_progress.game_root_address;
    w_u32(frame + 0x14, 1);
    w_u32(frame + 0x10, owner + 0x60);
    camera = r_u32(game + 0x4c);
    if (G3Function80054034((uint8 *)psx_addr(point + 0x12, 6), (uint8 *)psx_addr(point + 0x18, 8), (const uint8 *)psx_addr(camera, 6), (const uint8 *)game_progress.camera_tracking.position, (const uint8 *)psx_addr(owner + 0x60, 8), 1, frame) == 0)
        return 0;
    sint32 angle_distance = (sint32)(difference << 16) >> 16;
    if (angle_distance < 0)
        angle_distance = -angle_distance;
    if (angle_distance >= 256)
        return 1;
    game = game_progress.game_root_address;
    point = game_progress.camera_timed_workspace_address;
    camera = r_u32(game + 0x4c);
    uint16 difference_vector[3];
    uint32 first = r_u16(point + 0x12);
    uint32 second = r_u16(camera);
    difference_vector[0] = (uint16)(first - second);
    camera = r_u32(game + 0x4c);
    first = r_u16(point + 0x14);
    second = r_u16(camera + 2);
    difference_vector[1] = (uint16)(first - second);
    camera = r_u32(game + 0x4c);
    first = r_u16(point + 0x16);
    second = r_u16(camera + 4);
    difference_vector[2] = (uint16)(first - second);
    return (sint32)G3VectorLength((const uint8 *)difference_vector) < 257 ? 1 : 0;
}

uint32 G3Function80051FE4(uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051FE4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 mode = game_progress.camera_current_state;
    uint32 result = 6;
    if (mode == 6)
    {
        G3Function80052088(camera, frame);
        if (G3Function80055014(frame) != 0)
            G3Function80013C94(camera, 19, frame);
        uint32 game = game_progress.game_root_address;
        result = game_progress.game_flags & 0xff7fffff;
        game_progress.game_flags = result;
    }
    game_progress.camera_hold_frames = 0;
    game_progress.camera_recovery_timer = 0;
    return result;
}

uint32 G3Function80014970(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80014970, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 mode = game_progress.camera_current_state;
    uint32 camera = r_u32(game + 0x4c);
    uint32 controls = game + 0x70;
    if (mode == 8)
        return 8;
    if ((game_progress.camera_flags & 4) == 0 && (r_u32(object + 0x10) & 0x100) == 0)
    {
        G3CameraHandler target = G3CameraStateHandler(mode);
        bool changed = false;
        bool permitted = false;
        if (target != 0)
        {
            uint32 current_game = game_progress.game_root_address;
            permitted = G3InvokeCameraHandler(target, camera, current_game, 9, mode, frame) != 0;
        }
        if (permitted)
        {
            if ((r_u32(controls) & 0x100) != 0)
            {
                changed = true;
                game_progress.camera_input_negative = 1;
            }
            if ((r_u32(controls) & 0x200) != 0)
            {
                changed = true;
                game_progress.camera_input_positive = 1;
            }
        }
        if (changed)
        {
            uint32 timeout = game_progress.camera_input_timeout;
            sint32 minimum = (sint32)game_progress.camera_tuning[9];
            game_progress.camera_input_override = 1;
            if ((sint32)timeout < minimum)
                timeout = (uint32)minimum;
            game_progress.camera_input_timeout = timeout;
        }
        uint32 timeout = game_progress.camera_input_timeout;
        if (timeout != 0)
            game_progress.camera_input_timeout = timeout - 1;
    }
    if ((sint32)(sint16)game_progress.game_mode == 1)
    {
        uint32 input = r_u32(controls);
        if ((input & 0x4001) == 0x4001)
        {
            uint32 height = r_u16(object + 0x5c);
            w_u32(object + 0x10c, 0);
            w_u16(object + 0x5c, height + 100);
        }
        else if ((input & 0x4002) == 0x4002)
        {
            uint32 height = r_u16(object + 0x5c);
            w_u32(object + 0x10c, 0);
            w_u16(object + 0x5c, height - 100);
        }
    }
    bool cycle_held = false;
    if ((r_u32(object + 0x10) & 0x100) == 0 && (game_progress.camera_control_flags & 0x800) == 0)
    {
        if ((r_u32(controls) & 0x400) != 0)
        {
            uint32 count = game_progress.camera_cycle_hold;
            game_progress.camera_cycle_hold = count + 1;
            cycle_held = true;
        }
        else
        {
            uint32 count = game_progress.camera_cycle_hold;
            if (count != 0 && (sint32)count < 10)
            {
                mode = game_progress.camera_current_state;
                G3CameraHandler target = G3CameraStateHandler(mode);
                bool permitted = false;
                if (target != 0)
                {
                    uint32 current_game = game_progress.game_root_address;
                    permitted = G3InvokeCameraHandler(target, camera, current_game, 8, mode, frame) != 0;
                }
                if (permitted)
                {
                    count = game_progress.camera_zoom_index + 1;
                    game_progress.camera_zoom_index = count;
                    if ((sint32)count >= 3)
                        game_progress.camera_zoom_index = 0;
                    G3Function80014900();
                    mode = game_progress.camera_current_state;
                    target = G3CameraStateHandler(mode);
                    if (target != 0)
                    {
                        uint32 current_game = game_progress.game_root_address;
                        uint32 selection = game_progress.camera_zoom_index;
                        G3InvokeCameraHandler(target, camera, current_game, 12, selection, frame);
                    }
                }
            }
        }
    }
    if (!cycle_held)
        game_progress.camera_cycle_hold = 0;
    bool recover = true;
    uint32 timer;
    if ((r_u32(controls) & 0x10) != 0 && (r_u32(object + 0x10) & 0x100) == 0)
    {
        timer = game_progress.camera_recovery_timer;
        if (timer == 0)
        {
            if (game_progress.camera_tracking.moved == 0)
                recover = false;
            else
                timer = game_progress.camera_recovery_timer;
        }
    }
    else
        timer = game_progress.camera_recovery_timer;
    if (recover)
    {
        if ((sint32)timer > 0)
            game_progress.camera_recovery_timer = timer - 1;
        if (game_progress.camera_recovery_timer == 0 || (sint32)game_progress.camera_hold_frames < 10)
        {
            game_progress.camera_gate = (uint16)(1);
            G3Function80051FE4(camera, frame);
        }
    }
    else if ((sint16)game_progress.camera_gate != 0 && game_progress.camera_current_state != 5)
    {
        uint32 count = game_progress.camera_hold_frames + 1;
        game_progress.camera_hold_frames = count;
        if (count == 10 && G3Function8007620C(frame) != 0 && (game_progress.camera_flags & 0x200) == 0)
        {
            G3Function80013C94(camera, 6, frame);
            if (game_progress.camera_current_state == 6)
            {
                G3Function800762C0(object);
                uint32 current_game = game_progress.game_root_address;
                uint32 flags = game_progress.game_flags;
                game_progress.game_flags = flags | 0x800000;
            }
        }
    }
    uint32 first = r_u16(object + 0x58);
    uint32 second = r_u16(object + 0x70);
    w_u16(frame + 0x10, first - second);
    first = r_u16(object + 0x5a);
    second = r_u16(object + 0x72);
    w_u16(frame + 0x14, 0);
    w_u16(frame + 0x12, first - second);
    uint32 result = r_u32(object + 0x10) & 0x100;
    if (result == 0)
    {
        result = game_progress.camera_control_flags & 0x100;
        if (result == 0)
        {
            if ((r_u32(controls) & 0x10) != 0)
            {
                result = G3Function80078834(object, frame);
                if (result != 0)
                {
                    result = r_s16(frame + 0x10);
                    if (result == 0)
                    {
                        result = r_s16(frame + 0x12);
                        if (result == 0)
                        {
                            result = r_s16(frame + 0x14);
                            if (result == 0)
                            {
                                result = r_u32(controls) & 15;
                                if (result == 0)
                                {
                                    result = (sint16)game_progress.camera_gate;
                                    if (result != 0)
                                    {
                                        result = game_progress.camera_idle_counter + 1;
                                        game_progress.camera_idle_counter = result;
                                    }
                                    return result;
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                uint32 count = game_progress.camera_idle_counter;
                result = (sint32)count < 10 ? 1 : 0;
                if (count != 0 && result != 0)
                {
                    result = game_progress.camera_flags & 1;
                    if (result == 0)
                    {
                        result = G3Function80055014(frame);
                        if (result != 0)
                        {
                            G3Function80013C94(camera, 19, frame);
                            result = G3Function80055544(frame);
                        }
                    }
                }
            }
        }
    }
    game_progress.camera_idle_counter = 0;
    return result;
}

void G3Function800775F4(uint32 object, uint32 data)
{
    FUNCTION_MARKER(0x800775F4, "SLUS_008.06");
    uint32 linked = r_u32(data + 0x174);
    if (linked == 0)
        return;
    uint32 segment = r_s16(data + 0x178);
    uint32 matrices = r_u32(object + 0x30);
    uint32 matrix = matrices + (segment << 5);
    uint32 value = r_u16(matrix + 0x14);
    w_u16(linked + 0x58, value);
    linked = r_u32(data + 0x174);
    value = r_u16(matrix + 0x18);
    w_u16(linked + 0x5a, value);
    linked = r_u32(data + 0x174);
    value = r_u16(matrix + 0x1c);
    w_u16(linked + 0x5c, value);
}

uint32 G3Function8002A1C8(uint32 object, uint32 rate, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002A1C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 models = r_u32(descriptor + 0x10);
    uint32 step = 1;
    if (models == 0)
    {
        uint32 flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 0x10);
        return r_u32(object + 0x14) & 0x10;
    }
    uint32 magnitude = (sint32)rate < 0 ? 0 - rate : rate;
    if ((sint32)magnitude >= 1001)
    {
        rate += (sint32)rate > 0 ? 0xfffffc18 : 1000;
        step = 0xffffffff;
    }
    descriptor = r_u32(object + 0x1c);
    uint32 selector = r_u16(object + 0x6e);
    models = r_u32(descriptor + 0x10);
    uint32 model = r_u32(models + (selector << 2));
    sint32 frame_count = r_s16(model + 2);
    if ((sint32)rate > 0)
    {
        uint32 displacement[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 current = r_s16(object + 0x58 + axis * 2);
            sint32 previous = r_s16(object + 0x70 + axis * 2);
            displacement[axis] = (uint32)(current - previous);
        }
        uint32 distance = ApproximateDisplacementLength(displacement);
        uint32 accumulated = r_u16(object + 0xa0) + distance;
        w_u16(object + 0xa0, accumulated);
        sint32 signed_accumulated = (sint32)(accumulated << 16) >> 16;
        while ((sint32)rate < signed_accumulated)
        {
            uint32 next = r_u16(object + 0x5e) + step;
            w_u16(object + 0x5e, next);
            if (((sint32)(next << 16) >> 16) >= frame_count)
            {
                uint32 flags = r_u32(object + 0x14);
                w_u16(object + 0x5e, 0);
                w_u32(object + 0x14, flags | 0x10);
            }
            if (r_s16(object + 0x5e) < 0)
            {
                uint32 flags = r_u32(object + 0x14);
                w_u16(object + 0x5e, (uint32)frame_count - 1);
                w_u32(object + 0x14, flags | 0x10);
            }
            accumulated = r_u16(object + 0xa0);
            descriptor = r_u32(object + 0x1c);
            w_u16(object + 0xa0, accumulated - rate);
            if ((r_u32(descriptor + 0x30) & 0x2000) != 0)
                G3Function8003E314(object, frame);
            signed_accumulated = r_s16(object + 0xa0);
        }
    }
    else
    {
        uint32 next = r_u16(object + 0xa0) - 1;
        w_u16(object + 0xa0, next);
        if ((sint32)(next << 16) > 0)
            w_u16(object + 0xa0, 0);
        if ((sint32)rate >= r_s16(object + 0xa0))
        {
            next = r_u16(object + 0x5e) + step;
            w_u16(object + 0x5e, next);
            if (((sint32)(next << 16) >> 16) >= frame_count)
            {
                uint32 flags = r_u32(object + 0x14);
                w_u16(object + 0x5e, 0);
                w_u32(object + 0x14, flags | 0x10);
            }
            if (r_s16(object + 0x5e) < 0)
            {
                uint32 flags = r_u32(object + 0x14);
                w_u16(object + 0x5e, (uint32)frame_count - 1);
                w_u32(object + 0x14, flags | 0x10);
            }
            descriptor = r_u32(object + 0x1c);
            w_u16(object + 0xa0, 0);
            if ((r_u32(descriptor + 0x30) & 0x2000) != 0)
                G3Function8003E314(object, frame);
        }
    }
    return r_u32(object + 0x14) & 0x10;
}

uint32 G3Function8006BFB8(uint32 object, uint32 data)
{
    FUNCTION_MARKER(0x8006BFB8, "SLUS_008.06");
    uint32 animation = r_u16(object + 0x6e);
    uint32 table = r_u32(data + 0x40);
    uint32 command = r_u32(table + (animation << 2));
    sint32 key = r_s16(object + 0x5e);
    if (command == 0)
    {
        uint32 first = r_u32(0x800a00d8);
        w_u32(data + 0x58, first);
        uint32 second = r_u32(0x800a00dc);
        w_u32(data + 0x54, 0);
        w_u32(data + 0x60, 0);
        w_u32(data + 0x68, first);
        w_u32(data + 0x5c, second);
        uint32 result = r_u32(0x800a00dc);
        w_u32(data + 0x64, 0);
        w_u32(data + 0x70, 0);
        w_u32(data + 0x6c, result);
        return result;
    }
    uint32 accumulated = 0;
    if (key > 0)
    {
        for (;;)
        {
            uint32 duration = r_u32(command);
            accumulated += duration;
            if (duration == 0)
                break;
            bool more = (sint32)accumulated < key;
            command += 0x24;
            if (!more)
                break;
        }
    }
    if (key != 0)
        command -= 0x24;
    uint32 first = r_u32(0x800a00cc);
    uint32 second = r_u32(command + 8);
    bool new_animation = first == second;
    if (new_animation)
    {
        first = r_u32(0x800a00d0);
        second = r_u32(command + 0xc);
        new_animation = first == second;
    }
    if (new_animation)
    {
        uint32 result = r_u32(command + 4) << 4;
        uint32 slot = data + result;
        uint32 linked = r_u32(slot + 0x50);
        uint32 requested = r_u32(command + 0x14);
        if (linked == 0)
            return result;
        result = r_u16(linked + 0x6e);
        if (result == requested)
            return result;
        w_u16(linked + 0x6e, requested);
        linked = r_u32(slot + 0x50);
        w_u16(linked + 0x5e, 0);
        linked = r_u32(slot + 0x50);
        result = r_u16(object + 0x6e);
        w_u32(linked + 0x104, result);
        return result;
    }
    uint32 value = r_u32(command + 8);
    w_u32(data + 0x58, value);
    value = r_u32(command + 0xc);
    w_u32(data + 0x5c, value);
    value = r_u32(command + 4);
    w_u32(data + 0x54, value);
    value = r_u32(command + 0x18);
    w_u32(data + 0x68, value);
    value = r_u32(command + 0x1c);
    w_u32(data + 0x6c, value);
    value = r_u32(command + 0x14);
    w_u32(data + 0x64, value);
    return value;
}

void G3Function80026C00(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026C00, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x20;
    game_progress.player_stage = 1;
    uint32 state = r_u32(player + 0x150);
    if (state != 7)
    {
        G3Function800779B0(game, frame);
        game_progress.player_stage = 1;
    }
}

uint32 G3Function80080134(uint32 object, uint32 data)
{
    FUNCTION_MARKER(0x80080134, "SLUS_008.06");
    sint32 timer = r_s16(data + 0x120);
    uint32 raw_timer = r_u16(data + 0x120);
    uint32 next = raw_timer - 1;
    if (timer == 0)
        return 0;
    w_u16(data + 0x120, next);
    uint32 state = r_u32(object + 0x154);
    uint32 result = next & 2;
    if (state == 0x04000000)
        return result;
    uint32 flags = r_u32(object + 0x10);
    result = result != 0 ? flags | 0x800 : flags & 0xfffff7ff;
    w_u32(object + 0x10, result);
    return result;
}

void G3Function8006F34C(uint32 animation, uint32 key, uint32 duration)
{
    FUNCTION_MARKER(0x8006F34C, "SLUS_008.06");
    w_u16(animation + 0xc, key);
    w_u16(animation + 0xe, duration);
}

uint32 G3Function800779B0(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800779B0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 object = r_u32(game + 0x50);
    uint32 object_flags = r_u32(object + 0x10);
    uint32 data = r_u32(object + 0x24);
    uint32 controls = (object_flags & 0x100) != 0 ? 0x800a0d28 : game + 0x70;
    uint32 current_game = game_progress.game_root_address;
    uint32 flags = game_progress.main_flags;
    if ((flags & 0x8000) != 0)
    {
        uint32 level = r_u32(game + 0x48);
        level_resources.Header(level).minimum_height = -65536;
        flags = game_progress.main_flags;
        game_progress.main_flags = flags & 0xffff7fff;
    }
    if ((sint32)game_progress.lives <= 0)
        return 6;
    if ((sint32)(sint16)game_progress.play_mode == 6)
        return 1;
    if ((sint32)(sint16)game_progress.game_mode == 1)
    {
        G3Function80014970(object, game, frame);
        w_u16(data + 0xe2, 0);
        w_u16(data + 0xe0, 0);
        uint32 state = r_u32(object + 0x154);
        if (state == 0x20000000)
            return G3Function8006D8C4(object, game, data, controls, frame);
        return 0x20000000;
    }
    uint32 flags14 = r_u32(object + 0x14);
    uint32 flags128 = r_u32(object + 0x128);
    w_u32(object + 0x14, flags14 & 0xffffffef);
    w_u32(object + 0x128, flags128 & 0xfbffffff);
    uint32 value = r_u16(data + 0x1c8);
    uint32 animation = r_u16(object + 0x6e);
    w_u16(object + 0x70, value);
    value = r_u16(data + 0x1ca);
    w_u16(object + 0x72, value);
    value = r_u16(data + 0x1cc);
    w_u16(object + 0x74, value);
    bool advance = true;
    uint32 rate;
    if (animation == 12 && (r_u32(data + 0xb8) & 1) == 0)
        rate = 30;
    else if (r_u32(object + 0x150) == 1 && r_u32(object + 0x154) == 0x01000000)
        rate = 1001;
    else if (r_u32(object + 0x150) == 0 && (r_u32(object + 0x154) & 6) != 0)
        rate = r_s16(data + 0xa6);
    else
    {
        uint32 state = r_u32(object + 0x150);
        rate = 0xffffffff;
        if (state - 2 >= 2)
        {
            if (r_u32(object + 0x154) == 0x80000000 && state != 4)
                advance = false;
            else
                rate = r_s16(data + 0xa8);
        }
    }
    if (advance)
        G3Function8002A1C8(object, rate, frame);
    flags = r_u32(data + 0xb8);
    uint32 cleared = flags & 0xffffffeb;
    w_u32(data + 0xb8, cleared);
    w_u32(data + 0xb8, (flags & 1) != 0 ? cleared | 2 : cleared & 0xfffffffd);
    flags = r_u32(data + 0xb8);
    w_u32(data + 0xb8, flags & 0xfffffffe);
    flags = r_u32(object + 0x128);
    sint32 height = r_s16(object + 0x5c);
    sint32 previous_height = r_s16(object + 0x74);
    flags &= 0xffffffdf;
    w_u32(object + 0x128, flags);
    w_u32(object + 0x128, previous_height < height ? flags | 0x80000000 : flags & 0x7fffffff);
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    uint32 z = r_u16(object + 0x5c);
    w_u16(object + 0x70, x);
    w_u16(object + 0x72, y);
    w_u16(object + 0x74, z);
    w_u16(data + 0x1c8, x);
    value = r_u16(object + 0x5a);
    w_u16(data + 0x1ca, value);
    value = r_u16(object + 0x5c);
    w_u16(data + 0x1cc, value);
    value = r_u16(object + 0x60);
    w_u16(data + 0x1c0, value);
    value = r_u16(object + 0x62);
    w_u16(data + 0x1c2, value);
    value = r_u16(object + 0x64);
    w_u16(data + 0x1c4, value);
    G3Function800775F4(object, data);
    G3Function8006BFB8(object, data);
    G3Function80080134(object, data);
    costume_state.ResetPlayerModelChannels(data);
    uint32 channel = r_u32(data + 0xf8);
    uint32 key = r_s16(data + 0x18a);
    uint32 keylist = r_u32(channel + 0xc);
    G3Function8006F34C(keylist, key, 102);
    value = r_u32(data);
    w_u32(object + 0xa4, value);
    w_u16(data + 0x26e, 0);
    w_u16(data + 0x270, 0);
    w_u16(data + 0x272, 0);
    uint32 state = r_u32(object + 0x150);
    if (state < 9)
    {
        uint32 target = r_u32(0x8009a154 + (state << 2));
        if (target != 0)
        {
            if (state != 0)
            {
                flags = r_u32(object + 0x134);
                w_u32(object + 0x134, flags & 0xfffffff7);
            }
            state = r_u32(object + 0x150);
            target = r_u32(0x8009a154 + (state << 2));
            G3DispatchPlayerUpdate(target, object, game, data, controls, frame);
        }
    }
    uint32 result = game_progress.lives;
    if ((sint32)result <= 0)
        return result;
    result = r_u32(object + 0x128) & 0x04000000;
    if (result != 0)
        return result;
    G3Function80014970(object, game, frame);
    if (((r_u16(data + 0xce) & 1) != 0 && r_u32(object + 0x154) != 0x10000) || r_u32(object + 0x150) == 1)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags & 0xfffffeff);
    }
    current_game = game_progress.game_root_address;
    bool state_captured = false;
    if ((game_progress.main_flags & 0x08000010) == 0)
    {
        sint32 timer = r_s16(data + 0x122);
        uint32 raw_timer = r_u16(data + 0x122);
        if (timer > 0 && r_u32(object + 0x150) != 7)
        {
            uint32 next = raw_timer - 1;
            w_u16(data + 0x122, next);
            if ((next << 16) == 0)
                G3Function800737E4(object, game, frame);
        }
        if (r_s16(data + 0x1d6) > 0)
        {
            state = r_u32(object + 0x150);
            if (state == 7)
                state_captured = true;
            else
            {
                uint32 counter = r_u16(data + 0x1f0);
                uint32 pattern = r_u16(data + 0x1f2);
                uint32 next = counter + 1;
                w_u16(data + 0x1f0, next);
                if (((sint32)(next << 16) >> 16) == (sint32)(pattern >> 8))
                {
                    w_u32(frame + 0x10, 2500);
                    G3Function8003E518(object, 0x819, 0, 250, frame);
                    pattern = r_u16(data + 0x1f2);
                    w_u16(data + 0x1f0, 0);
                    if ((pattern >> 8) >= 4)
                        w_u16(data + 0x1f2, pattern - 0x55);
                }
                next = r_u16(data + 0x1d6) - 1;
                w_u16(data + 0x1d6, next);
                if ((next << 16) == 0)
                {
                    w_u32(frame + 0x10, 2500);
                    G3Function8003E518(object, 0x806, 0xffffff80, 100, frame);
                    G3Function800737E4(object, game, frame);
                }
            }
        }
    }
    if (!state_captured)
        state = r_u32(object + 0x150);
    if (state != 1)
    {
        value = r_u16(data + 0xce);
        w_u16(data + 0xce, value & 0xff80);
    }
    state = r_u32(object + 0x150);
    if (state - 4 >= 2)
    {
        uint32 level = r_u32(game + 0x48);
        height = r_s16(object + 0x5c);
        sint32 floor = level_resources.Header(level).minimum_height;
        if (height < floor)
            G3Function80074AB0(object, game, frame);
    }
    G3Function8007E548(object, game, data, frame);
    flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags & 0xbffffdff);
    flags = r_u32(data + 0x204);
    w_u32(data + 0x204, flags & 0xfffffff7);
    if ((sint32)(sint16)game_progress.health_current == 1)
        G3Function8007446C(game);
    return UpdateCharacterTextures(object, game, data);
}

void G3Function800737E4(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800737E4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 data = r_u32(object + 0x24);
    uint32 linked = r_u32(data + 0x174);
    if (linked == 0)
        return;
    uint32 descriptor = r_u32(linked + 0x1c);
    uint32 name = r_u32(descriptor + 0x20);
    uint32 expected = r_u32(0x800a02ac);
    uint32 actual = r_u32(name);
    if (actual != expected)
        return;
    actual = r_u32(name + 4);
    expected = r_u32(0x800a02b0);
    if (actual == expected)
        G3Function80081E08(linked, game, frame);
}

uint32 G3Function8007E548(uint32 object, uint32 game, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007E548, "SLUS_008.06");
    uint32 phase = voice_stream.phase;
    if (phase == 3 && voice_stream.mode == 0)
    {
        uint32 count = voice_stream.buffer[4];
        if (count != 0)
        {
            uint32 current = game_progress.elapsed_fields;
            uint32 start = voice_stream.started_field;
            uint32 index = ((current - start) >> 1) + 1;
            if ((sint32)index < 0)
                index = 0;
            if ((sint32)index >= (sint32)count)
                index = count - 1;
            uint32 value = voice_stream.buffer[5 + index];
            uint32 matrix = r_u32(data);
            w_u16(matrix + 0x10, value << 2);
        }
    }
    else
    {
        uint32 matrix = r_u32(data);
        w_u16(matrix + 0x10, 0);
        matrix = r_u32(data);
        w_u16(matrix + 0x18, 0);
    }
    sint32 current = r_s16(data + 0x25e);
    uint32 raw_current = r_u16(data + 0x25e);
    if (current == 0)
    {
        sint32 target = r_s16(data + 0x260);
        if (target == 0)
            return 0;
    }
    uint32 animation = r_u16(object + 0x6e);
    if (animation == 34)
        return 34;
    sint32 target = r_s16(data + 0x260);
    if (current != target)
    {
        uint32 next = current < target ? raw_current + 1 : raw_current - 1;
        w_u16(data + 0x25e, next);
        uint32 value = r_s16(data + 0x25e);
        uint32 matrix = r_u32(data);
        w_u16(matrix + 0x10, value * 125);
    }
    else if (current != 0)
        w_u16(data + 0x260, 0);
    uint32 value = r_s16(data + 0x25e);
    uint32 matrix = r_u32(data);
    w_u16(matrix + 0x10, value * 125);
    value = r_s16(data + 0x25e);
    matrix = r_u32(data);
    uint32 result = 0 - value * 125;
    w_u16(matrix + 0x18, result);
    w_u16(data + 0x1b6, 0);
    w_u16(data + 0x22a, 0);
    return result;
}

uint32 G3Function8006CBB4(uint32 data)
{
    FUNCTION_MARKER(0x8006CBB4, "SLUS_008.06");
    uint32 linked = r_u32(data + 0x1bc);
    if (linked == 0)
        return 1;
    uint32 descriptor = r_u32(linked + 0x1c);
    uint32 name = r_u32(descriptor + 0x24);
    uint32 first = r_u32(name);
    uint32 expected = r_u32(0x800a018c);
    if (first == expected)
        return 1;
    expected = r_u32(0x800a0194);
    return first == expected ? 1 : 0;
}

uint32 G3Function8006D8C4(uint32 object, uint32 game, uint32 data, uint32 controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006D8C4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    if (G3Function8006CBB4(data) != 0)
        return G3Function8006D6A0(object, game, data, controls, frame);
    return G3Function8006D820(object, game, data, controls, frame);
}

uint32 G3Function80073630(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073630, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 state = r_u32(object + 0x150);
    uint32 data = r_u32(object + 0x24);
    if (state - 4 < 2)
        return 1;
    uint32 flags = game_progress.main_flags;
    if ((flags & 0x40000) == 0)
    {
        uint32 level = r_u32(game + 0x48);
        sint32 height = r_s16(object + 0x5c);
        sint32 floor = level_resources.Header(level).minimum_height;
        if (height >= floor)
            return 3;
    }
    if (state == 3 && r_s16(data + 0x252) <= 0)
        w_u16(data + 0x252, 0xffffffff);
    else
    {
        w_u16(data + 0x252, 187);
        if (r_u32(object + 0x150) == 1)
            G3Function800726FC(object, game, data, frame);
    }
    w_u32(object + 0x150, 4);
    sint32 choice = (sint32)game_random.Next() % 7;
    switch (choice)
    {
    case 0: w_u16(object + 0x6e, 13); break;
    case 1: w_u16(object + 0x6e, 45); break;
    case 2: w_u16(object + 0x6e, 73); break;
    case 3: w_u16(object + 0x6e, 74); break;
    case 4: w_u16(object + 0x6e, 75); break;
    case 5: w_u16(object + 0x6e, 76); break;
    case 6: w_u16(object + 0x6e, 77); break;
    default: break;
    }
    if (r_u32(data + 0x1fc) != 0)
        w_u16(object + 0x6e, 76);
    w_u16(object + 0x5e, 0);
    w_u32(object + 0x10c, 0);
    w_u32(object + 0x118, 0);
    uint32 matrix = r_u32(data);
    w_u16(data + 0xe2, 0);
    w_u16(data + 0xe0, 0);
    w_u16(matrix + 2, 0);
    flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags & 0xffffffef);
    flags = game_progress.game_flags;
    game_progress.game_flags = flags | 4;
    game_progress.hud.Hide(5);
    return game_progress.hud.Hide(6);
}

uint32 G3Function80074AB0(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074AB0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3Function80073630(object, game, frame);
    uint32 flags = game_progress.game_flags;
    uint32 enabled = game_progress.sound.active;
    game_progress.game_flags = flags | 0x20000;
    if (enabled != 0)
    {
        uint32 current_game = game_progress.game_root_address;
        if ((uint16)((uint32)game_progress.sound.enabled_a | ((uint32)game_progress.sound.enabled_b << 8)) != 0)
            audio_state.ResetLevelAudio();
    }
    uint32 current_game = game_progress.game_root_address;
    game_progress.health_current = (uint16)(0);
    game_progress.transition_effect_counter = (uint16)(0xffffffe2);
    game_progress.transition_effect_duration = (uint16)(30);
    game_progress.transition_effect_mode = (uint16)(0);
    w_u16(object + 0x6e, 19);
    uint32 camera = r_u32(game + 0x4c);
    uint32 result = G3Function8004DABC(camera, frame);
    if (result != 2)
    {
        camera = r_u32(game + 0x4c);
        result = G3Function80013CDC(camera, 8, frame);
    }
    return result;
}

uint32 G3Function8006D670(uint32 game)
{
    FUNCTION_MARKER(0x8006D670, "SLUS_008.06");
    uint32 buttons = game_progress.raw_controls[0].pressed;
    if ((buttons & 0x40) != 0)
        return 3;
    if ((buttons & 0x80) != 0)
        return 2;
    return 1;
}

uint32 G3Function8006D6A0(uint32 object, uint32 game, uint32 data, uint32 controls, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x30;
    sint32 initial_phase = r_s16(data + 0xc4);
    uint32 raw_phase = r_u16(data + 0xc4);
    uint32 status = 1;
    if (initial_phase < 9)
    {
        uint32 next = raw_phase + 1;
        w_u16(data + 0xc4, next);
        uint32 phase = (uint32)(sint32)(sint16)next;
        if ((sint32)phase < 9)
            DrawResultsFade(game, phase);
    }
    sint32 phase = r_s16(data + 0xc4);
    if (phase == 8)
    {
        game_progress.results_scene.SetUp(game, frame);
        voice_stream.Resume();
        voice_stream.Request(0x120, 3, frame);
        phase = r_s16(data + 0xc4);
    }
    if (phase >= 9)
    {
        game_progress.results_scene.Render(object, game, frame);
        status = G3Function8006D670(game);
    }
    w_u16(object + 0x5e, 0);
    uint32 flags = game_progress.main_flags;
    game_progress.play_mode = (uint16)(8);
    game_progress.main_flags = flags | 0x08000000;
    if (status != 2)
        return 2;
    flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags & 0xfdffffff);
    uint32 camera = r_u32(game + 0x4c);
    G3Function80013C54(camera, frame);
    uint32 level = game_progress.current_level;
    uint32 root;
    uint32 name;
    if (level == 22)
    {
        game_progress.saved_position[0] = (uint16)(0);
        game_progress.saved_position[1] = (uint16)(0);
        game_progress.saved_position[2] = (uint16)(0);
        root = level_selection.fly_root_address;
        name = level_selection.fly_name_address;
    }
    else
    {
        root = level_selection.cave_root_address;
        name = level_selection.cave_name_address;
    }
    sint32 previous_mode = (sint32)(sint16)game_progress.session_mode;
    G3Function80027644(level_selection.TransitionString(root), level_selection.TransitionString(name), game, frame);
    uint32 result = game_progress.sequence_level_b;
    game_progress.sequence_level_a = (uint16)(result);
    if (previous_mode == 0)
        G3NativeAutosaveGame(game, frame);
    return result;
}

uint32 G3Function8006D820(uint32 object, uint32 game, uint32 data, uint32 controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006D820, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    w_u16(object + 0x5e, 0);
    game_progress.play_mode = (uint16)(8);
    uint32 flags = game_progress.main_flags;
    game_progress.main_flags = flags | 0x08000000;
    flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags & 0xfdffffff);
    uint32 camera = r_u32(game + 0x4c);
    G3Function80013C54(camera, frame);
    uint32 linked = r_u32(data + 0x1bc);
    uint32 descriptor = r_u32(linked + 0x28);
    uint32 name = descriptor + 4;
    uint32 suffix = r_s16(descriptor + 2);
    const uint8 *root_name = (const uint8 *)psx_addr(name, G3StringLength8008929C(name) + 1);
    char *level_name = G3FormatStringIntegerFragment(game_progress.results_scene.text + 12, 8, 0x800a0210, root_name, suffix);
    G3Function80027644(root_name, (uint8 *)level_name, game, frame);
    free(level_name);
    uint32 result = game_progress.sequence_level_b;
    game_progress.sequence_level_a = (uint16)(result);
    return result;
}

uint32 G3Function8006C634(void)
{
    FUNCTION_MARKER(0x8006C634, "SLUS_008.06");
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"boskeyb_");
    if (resource == 0)
    {
        resource = G3FindLevelResourceByNativeName((const uint8 *)"boskeyc_");
        if (resource == 0)
            resource = G3FindLevelResourceByNativeName((const uint8 *)"remred__");
    }
    uint32 game = game_progress.game_root_address;
    uint32 level = game_progress.current_level;
    if (level - 11 < 5)
        resource = 0;
    return resource;
}
