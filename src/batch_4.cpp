#include "xport.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "level_selection.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "level_code_registry.h"

void G3Function80011F98(void)
{
    FUNCTION_MARKER(0x80011f98, "SLUS_008.06");
}

void G3Function8001294C(void)
{
    FUNCTION_MARKER(0x8001294c, "SLUS_008.06");
}

void G3Function800126BC(void)
{
    FUNCTION_MARKER(0x800126bc, "SLUS_008.06");
}

void G3Function800126C4(void)
{
    FUNCTION_MARKER(0x800126c4, "SLUS_008.06");
}

void G3Function800126CC(void)
{
    FUNCTION_MARKER(0x800126cc, "SLUS_008.06");
}

void G3Function800126D4(void)
{
    FUNCTION_MARKER(0x800126d4, "SLUS_008.06");
}

void G3Function800126DC(void)
{
    FUNCTION_MARKER(0x800126dc, "SLUS_008.06");
}

void G3Function800126EC(void)
{
    FUNCTION_MARKER(0x800126ec, "SLUS_008.06");
}

void G3Function80012F94(void)
{
    FUNCTION_MARKER(0x80012f94, "SLUS_008.06");
}

void G3Function80012F9C(void)
{
    FUNCTION_MARKER(0x80012f9c, "SLUS_008.06");
}


uint32 G3Function8003F1C4(uint32 sound, uint32 volume, uint32 pan, uint32 option)
{
    FUNCTION_MARKER(0x8003f1c4, "SLUS_008.06");
    sound &= 0xffff;
    if (sound == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 enabled = game_progress.sound.active;
    if (enabled == 0)
        return 0;
    enabled = game_progress.sound.enabled_a;
    if (enabled == 0)
        return 0;
    uint32 pitch = (uint32)(sint32)(sint16)(option & 0xffff);
    return audio_state.EnqueueSound(sound, volume & 0xffff, pan & 0xffff, pitch);
}

uint32 G3Function80012A14(void)
{
    FUNCTION_MARKER(0x80012a14, "SLUS_008.06");
    sint32 count = (sint32)game_progress.controller_missing_count;
    return count >= 0x10 ? 1 : 0;
}

uint32 G3Function8001292C(uint32 game)
{
    FUNCTION_MARKER(0x8001292c, "SLUS_008.06");
    uint32 object = player_lifecycle.object_address;
    uint32 flags = r_u32(object + 0x10) | 0x100;
    w_u32(object + 0x10, flags);
    return flags;
}

uint32 G3Function80013864(uint32 object, uint32 state, uint32 transition, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013864, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 effect = 0;
    bool popped = false;
    if ((sint32)state < 0)
    {
        uint32 count = game_progress.camera_history_count;
        if (count == 0 || count > 4)
            return 0;
        --count;
        game_progress.camera_history_count = count;
        state = game_progress.camera_history[count];
        popped = true;
        game_progress.camera_history[count] = 0;
    }
    uint32 previous_state = game_progress.camera_current_state;
    if (state - 0x0a < 2)
    {
        game_progress.camera_view_mode = state == 0x0a ? 1 : 0;
        return 0;
    }
    G3CameraHandler target = G3CameraStateHandler(state);
    if (target == 0)
        return 0;
    if (!popped)
    {
        target = G3CameraStateHandler(previous_state);
        if (target != 0)
        {
            uint32 game = game_progress.game_root_address;
            uint32 rejected = G3InvokeCameraHandler(target, object, game, 0x18, state, frame);
            if (rejected != 0)
                return 0;
        }
    }
    uint32 current = game_progress.camera_current_state;
    if (state == current)
    {
        uint32 game = game_progress.game_root_address;
        target = G3CameraStateHandler(state);
        uint32 accepted = G3InvokeCameraHandler(target, object, game, 0x15, 0, frame);
        if (accepted == 0)
            return 0;
    }
    current = game_progress.camera_current_state;
    w_u32(frame + 0x14, state);
    w_u32(frame + 0x10, current);
    G3Function80053F98(object, 0, 0x0a, frame + 0x10, frame);
    bool push = !popped && (state == 5 || state == 7 || state == 8 || state == 0x0f || state == 0x14 || state == 6);
    if (push)
    {
        current = game_progress.camera_current_state;
        target = G3CameraStateHandler(current);
        uint32 accepted = 0;
        if (target != 0)
        {
            uint32 game = game_progress.game_root_address;
            accepted = G3InvokeCameraHandler(target, object, game, 0x16, state, frame);
        }
        if (accepted == 0)
            return 0;
        uint32 count = game_progress.camera_history_count;
        if (count >= 4)
            return 0;
        current = game_progress.camera_current_state;
        game_progress.camera_history[count] = current;
        count = game_progress.camera_history_count;
        game_progress.camera_history_count = count + 1;
    }
    else
    {
        current = game_progress.camera_current_state;
        target = G3CameraStateHandler(current);
        if (target != 0)
        {
            uint32 game = game_progress.game_root_address;
            G3InvokeCameraHandler(target, object, game, 2, state, frame);
        }
    }
    if (transition != 0)
    {
        target = G3CameraStateHandler(state);
        if (target != 0)
        {
            uint32 game = game_progress.game_root_address;
            effect = G3InvokeCameraHandler(target, object, game, 7, frame + 0x18, frame);
        }
    }
    if (!popped)
    {
        uint32 game = game_progress.game_root_address;
        current = game_progress.camera_current_state;
        target = G3CameraStateHandler(state);
        G3InvokeCameraHandler(target, object, game, 0, current, frame);
    }
    if (effect != 0)
    {
        uint32 game = game_progress.game_root_address;
        target = G3CameraStateHandler(17);
        G3InvokeCameraHandler(target, object, game, 0, state, frame);
        game_progress.camera_blend.SetGate(transition);
        G3Function80015098(0x11);
        uint32 direction = game_progress.camera_transition_mode;
        if ((sint32)direction < 0)
            game_progress.camera_transition_mode = uint32(0) - direction;
    }
    else
    {
        G3Function80015098(state);
        if (previous_state != 0x13)
        {
            current = game_progress.camera_current_state;
            target = G3CameraStateHandler(current);
            if (target != 0)
            {
                uint32 game = game_progress.game_root_address;
                G3InvokeCameraHandler(target, object, game, 0x10, 0, frame);
            }
        }
    }
    return 1;
}

uint32 G3Function80013C40(uint32 value)
{
    FUNCTION_MARKER(0x80013c40, "SLUS_008.06");
    if ((sint32)value < 0)
        return 0xffffffff;
    return value != 0 ? 1 : 0;
}

uint32 G3Function80013C54(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013c54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 direction = game_progress.camera_transition_mode;
    uint32 transition = G3Function80013C40(direction);
    return G3Function80013864(object, 0xffffffff, transition, frame);
}

uint32 G3Function80013C94(uint32 object, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013c94, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 direction = game_progress.camera_transition_mode;
    uint32 transition = G3Function80013C40(direction);
    return G3Function80013864(object, state, transition, frame);
}

uint32 G3Function80013CDC(uint32 object, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013cdc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 current = game_progress.camera_current_state;
    w_u32(frame + 0x1c, state);
    if (current == 6)
        return 6;
    if (current == 0x14)
        return 0x14;
    uint32 allowed = G3Function80053F40(frame + 0x1c);
    if (allowed == 0)
        return 0;
    state = r_u32(frame + 0x1c);
    return G3Function80013C94(object, state, frame);
}

uint32 G3Function80014900(void)
{
    FUNCTION_MARKER(0x80014900, "SLUS_008.06");
    uint32 flags = game_progress.camera_flags;
    if ((flags & 1) == 0)
    {
        uint32 index = game_progress.camera_zoom_index;
        uint32 value = (uint16)game_progress.camera_distance_presets[(index & 0x3fffffff) < 9 ? (index & 0x3fffffff) : 1];
        game_progress.camera_base_distance = (uint16)(value);
    }
    if ((flags & 2) == 0)
    {
        uint32 index = game_progress.camera_zoom_index;
        uint32 value = (uint16)game_progress.camera_pitch_presets[(index & 0x3fffffff) < 9 ? (index & 0x3fffffff) : 1];
        game_progress.camera_base_pitch = (uint16)(value);
        return value;
    }
    return flags & 2;
}

uint32 G3Function800140E4(uint32 object, uint32 index, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800140e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.WriteCameraParameter(index, value);
    G3Function80014900();
    uint32 state = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(state);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    return G3InvokeCameraHandler(target, object, game, 0x0d, index, frame);
}

void G3Function80014288(uint32 object, uint32 direction)
{
    FUNCTION_MARKER(0x80014288, "SLUS_008.06");
    game_progress.camera_transition_mode = direction;
}

uint32 G3Function80014298(uint32 object, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80014298, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 game = game_progress.game_root_address;
    uint32 result = G3Function80053F98(object, game, 0x13, value & 0x0fff, frame);
    w_u16(object + 0x1c, value);
    w_u16(object + 0x14, value);
    w_u16(object + 0x0c, value);
    game_progress.camera_state_parameter = (uint32)(sint32)(sint16)(value & 0xffff);
    return result;
}

uint32 G3Function80053F40(uint32 state)
{
    FUNCTION_MARKER(0x80053f40, "SLUS_008.06");
    uint32 value = r_u32(state);
    if (value == 0 || value == 0x10)
        value = 0x10;
    else if ((sint32)value < 0 || (value >= 0x10 && value != 0x12))
    {
        w_u32(state, 0);
        return 0;
    }
    w_u32(state, value);
    return 1;
}

void G3Function80015098(uint32 state)
{
    FUNCTION_MARKER(0x80015098, "SLUS_008.06");
    game_progress.camera_current_state = state;
}

uint32 G3Function80053F98(uint32 object, uint32 sender, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80053f98, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 index = 0;
    do
    {
        G3CameraHandler target = G3CameraStateHandler(index);
        if (target != 0)
            G3InvokeCameraHandler(target, object, sender, message, payload, frame);
        ++index;
    } while (index < 0x17);
    return 0;
}

uint32 G3Function80013D38(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013d38, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 sum_x = 0;
    uint32 sum_y = 0;
    uint32 sum_z = 0;
    G3FillMemory80086094(object, 0, 0x94);
    game_progress.camera_tracking.Clear();
    game_progress.camera_transition_mode = 0;
    game_progress.camera_flags = 0;
    game_progress.camera_hold_frames = 0;
    game_progress.camera_zoom_index = 0;
    game_progress.camera_current_state = 0;
    game_progress.camera_state_parameter = 0;
    game_progress.ClearCameraHistory();
    game_progress.ClearCameraInputTimers();
    game_progress.ClearCameraBaseParameters();
    game_progress.ClearCameraClipBounds();
    game_progress.ClearCameraShakeAndCycle();
    game_progress.ClearCameraCoefficients();
    game_progress.camera_view_mode = 0;
    game_progress.camera_matrix_active = 0;
    game_progress.camera_distance_target = 0;
    game_progress.camera_path_reference = 0;
    game_progress.camera_target_resource = 0;
    game_progress.camera_primary_matrix_address = 0;
    game_progress.camera_active_matrix_address = 0;
    game_progress.camera_secondary_reference = 0;
    game_progress.ClearProjectionVectors();
    game_progress.ClearCameraPresets();
    game_progress.ClearCameraParameters();
    game_progress.ClearCameraPosition();
    game_progress.ClearCameraVectors();
    game_progress.ClearCameraMatrixParameters();
    G3Function80053F98(object, 0, 6, 0, frame);
    uint32 index = 0;
    do
    {
        sint16 *point = game_progress.camera_shake_offsets[index];
        uint32 random = game_random.Next();
        uint32 x = (uint32)((sint32)random % 256) - 0x80;
        point[0] = (sint16)x;
        random = game_random.Next();
        uint32 y = (uint32)((sint32)random % 256) - 0x80;
        point[1] = (sint16)y;
        random = game_random.Next();
        uint32 z = (uint32)((sint32)random % 256) - 0x80;
        sum_z += (uint32)(sint32)(sint16)(z & 0xffff);
        x = (uint32)(sint32)point[0];
        point[2] = (sint16)z;
        y = (uint32)(sint32)point[1];
        sum_x += x;
        sum_y += y;
        ++index;
    } while (index < 0x0f);
    game_progress.camera_shake_offsets[15][0] = (sint16)(uint32(0) - sum_x);
    game_progress.camera_shake_offsets[15][1] = (sint16)(uint32(0) - sum_y);
    game_progress.camera_shake_offsets[15][2] = (sint16)(uint32(0) - sum_z);
    uint32 first = 0x800a062c;
    uint32 second = 0x800a05a8;
    uint32 third = 0x800a05c8;
    uint32 matrix = 0x800a0608;
    game_progress.camera_distance_presets[0] = 0x44c;
    game_progress.camera_distance_presets[1] = 0x640;
    game_progress.camera_distance_presets[2] = 0x8ca;
    game_progress.camera_pitch_presets[0] = 0xfd2;
    game_progress.camera_pitch_presets[1] = 0xf7d;
    game_progress.camera_pitch_presets[2] = 0xf55;
    w_u32(object + 0x84, 0x32);
    w_u32(object + 0x88, 0x2fa8);
    uint32 other_matrix = 0x800a05e8;
    w_u32(object + 0x78, first);
    w_u32(object + 0x7c, second);
    w_u32(object + 0x80, third);
    game_progress.camera_active_matrix_address = other_matrix;
    game_progress.camera_primary_matrix_address = matrix;
    game_progress.camera_matrix_scale = (uint16)(0x1000);
    game_progress.camera_matrix_factor = (uint16)(0x1000);
    SetIdentityRotation((uint8 *)psx_addr(matrix, 18));
    other_matrix = game_progress.camera_active_matrix_address;
    SetIdentityRotation((uint8 *)psx_addr(other_matrix, 18));
    G3InitializeCameraRotation(game_progress.camera_matrix_vectors[0]);
    G3InitializeCameraRotation(game_progress.camera_matrix_vectors[1]);
    game_progress.camera_transition_mode = 0x10;
    game_progress.camera_parameters[0] = 0x200;
    game_progress.camera_parameters[1] = 0x1000;
    uint32 first_limit = (uint16)game_progress.camera_distance_presets[1];
    uint32 second_limit = (uint16)game_progress.camera_pitch_presets[1];
    game_progress.camera_zoom_index = 1;
    game_progress.camera_base_distance = (uint16)(first_limit);
    game_progress.camera_base_pitch = (uint16)(second_limit);
    w_u16(object + 0x18, second_limit);
    uint32 copy = 0;
    do
    {
        uint32 values[2];
        uint32 word = 0;
        do
        {
            uint32 source = object + 0x18 + (word << 2);
            uint32 upper = r_u32((source + 3) & ~uint32(3));
            uint32 lower = r_u32(source & ~uint32(3));
            uint32 shift = (source & 3) << 3;
            values[word] = shift == 0 ? lower : (upper << (32 - shift)) | (lower >> shift);
            ++word;
        } while (word < 2);
        word = 0;
        do
        {
            uint32 destination = object + 0x10 - (copy << 3) + (word << 2);
            uint32 value = values[word];
            uint32 high_address = destination + 3;
            uint32 high_byte = high_address & 3;
            uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
            uint32 previous = r_u32(high_address & ~uint32(3));
            w_u32(high_address & ~uint32(3), (previous & preserve) | (value >> ((3 - high_byte) << 3)));
            uint32 low_byte = destination & 3;
            preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
            previous = r_u32(destination & ~uint32(3));
            w_u32(destination & ~uint32(3), (previous & preserve) | (value << (low_byte << 3)));
            ++word;
        } while (word < 2);
        ++copy;
    } while (copy < 2);
    game_progress.camera_view_mode = 0;
    game_progress.camera_parameters[8] = 0x0bb8;
    game_progress.camera_coefficients[2] = (uint16)(0x1000);
    game_progress.camera_coefficients[1] = (uint16)(0x1000);
    game_progress.camera_coefficients[0] = (uint16)(0x1000);
    G3Function8001380C(object, 0x140, frame);
    uint32 player = player_lifecycle.object_address;
    game_progress.camera_tracking.object_address = player;
    game_progress.UpdateTrackedCameraPosition(1, frame);
    G3Function80013864(object, 0x10, 0, frame);
    uint32 game = game_progress.game_root_address;
    uint32 enabled = game_progress.HasSavedPosition();
    if (enabled != 0)
    {
        game = game_progress.game_root_address;
        uint32 level = r_u32(game + 0x48);
        uint32 camera = r_u32(game + 0x4c);
        uint32 scale = (uint32)(sint32)(sint16)level_resources.Header(level).start_heading;
        G3Function80014298(camera, scale, frame);
    }
    uint32 state = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(state);
    if (target != 0)
    {
        game = game_progress.game_root_address;
        G3InvokeCameraHandler(target, object, game, 0x10, 0, frame);
    }
    game_progress.camera_view_mode = 1;
    game_progress.camera_effect_timer = 0x64;
    return 0x64;
}

uint32 G3Function8001380C(uint32 object, uint32 width, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001380c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    SetGeomScreen((sint32)width);
    w_u32(object + 0x90, width);
    G3Function80012FA4(object, frame);
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    return G3UpdateFogTable(level_resources.Header(level));
}

uint32 G3UpdateFogTable(G3LevelHeader &level)
{
    FUNCTION_MARKER(0x8002c50c, "SLUS_008.06");
    uint32 fog_far = level.fog_far;
    uint32 fog_near = level.fog_near;
    uint32 table = level.depth_buckets;
    if (fog_far == fog_near)
        return fog_near;
    uint32 numerator = fog_far * fog_near;
    uint32 denominator = fog_far - fog_near;
    uint32 quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    uint32 game = game_progress.game_root_address;
    uint32 camera = r_u32(game + 0x4c);
    uint32 width = r_u32(camera + 0x90);
    uint32 limit = (uint32)((sint32)((width << 15) - width) >> 8);
    uint32 depth = 0 - quotient;
    uint32 negative_limit = 0 - limit;
    if ((sint32)limit < (sint32)depth || (sint32)depth < (sint32)negative_limit)
    {
        if ((sint32)depth < (sint32)negative_limit)
            limit = negative_limit;
        numerator = limit * fog_far;
        denominator = limit - fog_far;
        quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
        level.fog_near = (uint16)quotient;
        fog_far = level.fog_far;
        fog_near = level.fog_near;
        numerator = fog_far * fog_near;
        denominator = fog_far - fog_near;
        quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
        depth = 0 - quotient;
    }
    fog_near = level.fog_near;
    fog_far = level.fog_far;
    game = game_progress.game_root_address;
    numerator = fog_far << 12;
    denominator = fog_far - fog_near;
    w_u32(game + 0x0c, fog_near);
    sint32 override_distance = (sint16)(level.blend & 0xffff);
    uint32 scale = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    if (override_distance == -1)
    {
        uint32 value = level.blend;
        w_u32(game + 8, value);
    }
    else
        w_u32(game + 8, fog_near);
    depth <<= 12;
    uint32 length = level.ordering_bucket_count;
    uint32 shift = level.depth_bucket_shift;
    uint32 end = (length << (shift & 31)) + 0x620;
    uint32 distance = 1;
    w_u16(table, 0);
    if ((sint32)distance < (sint32)end)
    {
        do
        {
            quotient = distance == 0 ? ((sint32)depth < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)depth / (sint32)distance);
            uint32 value = scale + quotient;
            if ((sint32)value >= 0x1001)
                value = 0x1000;
            if ((sint32)value < 0)
                value = 0;
            shift = level.depth_bucket_shift;
            uint32 index = (uint32)((sint32)distance >> (shift & 31));
            w_u16(table + (index << 1), value);
            shift = level.depth_bucket_shift;
            distance += uint32(1) << (shift & 31);
        } while ((sint32)distance < (sint32)end);
    }
    game = game_progress.game_root_address;
    camera = r_u32(game + 0x4c);
    width = r_u32(camera + 0x90);
    quotient = width == 0 ? ((sint32)depth < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)depth / (sint32)width);
    gte_SetDQA((sint32)quotient >> 4);
    gte_SetDQB((sint32)(scale << 12));
    return camera;
}

uint32 G3Function80012FA4(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012fa4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 width = r_u16(object + 0x90);
    w_u16(frame, 0xff60);
    w_u16(frame + 0x10, 0xff60);
    w_u16(frame + 8, 0xa0);
    w_u16(frame + 0x18, 0xa0);
    w_u16(frame + 2, 0xff88);
    w_u16(frame + 0x0a, 0xff88);
    w_u16(frame + 0x12, 0x78);
    w_u16(frame + 0x1a, 0x78);
    uint32 product = 240 * (uint32)(sint32)(sint16)width;
    game_progress.projection_vectors[0].vx = (sint16)(0);
    game_progress.projection_vectors[0].vy = (sint16)(0);
    game_progress.projection_vectors[1].vy = (sint16)(0);
    game_progress.projection_vectors[1].vz = (sint16)(9);
    game_progress.projection_vectors[0].vz = (sint16)(0x1000);
    w_u16(frame + 4, width);
    w_u16(frame + 0x0c, width);
    w_u16(frame + 0x14, width);
    w_u16(frame + 0x1c, width);
    sint32 component = (sint32)product >> 12;
    sint32 magnitude = component < 0 ? -component : component;
    game_progress.projection_vectors[1].vx = (sint16)((uint32)component);
    sint32 maximum = magnitude > 9 ? magnitude : 9;
    sint32 middle = magnitude > 9 ? 9 : magnitude;
    sint32 divisor = (30 * maximum + 12 * middle) / 8;
    if (divisor != 0)
    {
        sint32 x = game_progress.projection_vectors[1].vx;
        uint32 normalized_x = (uint32)(x * 0x4000 / divisor);
        sint32 y = game_progress.projection_vectors[1].vy;
        uint32 normalized_y = (uint32)(y * 0x4000 / divisor);
        sint32 z = game_progress.projection_vectors[1].vz;
        uint32 normalized_z = (uint32)(z * 0x4000 / divisor);
        game_progress.projection_vectors[1].vx = (sint16)(normalized_x);
        game_progress.projection_vectors[1].vy = (sint16)(normalized_y);
        game_progress.projection_vectors[1].vz = (sint16)(normalized_z);
    }
    uint32 result = 0;
    for (uint32 plane = 0; plane < 3; ++plane)
    {
        uint32 first = plane == 0 ? frame + 8 : plane == 1 ? frame : frame + 0x18;
        uint32 second = plane == 0 ? frame + 0x18 : plane == 1 ? frame + 8 : frame + 0x10;
        SVECTOR &output = game_progress.projection_vectors[plane + 2];
        uint32 first_y_bits = plane == 1 ? r_u16(first + 2) : (uint32)(sint32)r_s16(first + 2);
        sint32 second_z = r_s16(second + 4);
        sint32 first_y = (sint16)(first_y_bits & 0xffff);
        uint32 first_product = (uint32)first_y * (uint32)second_z;
        uint32 first_z_bits = plane == 1 ? r_u16(first + 4) : (uint32)(sint32)r_s16(first + 4);
        sint32 first_z = (sint16)(first_z_bits & 0xffff);
        sint32 second_y = r_s16(second + 2);
        uint32 second_product = (uint32)first_z * (uint32)second_y;
        sint32 first_x = r_s16(first);
        uint32 third_product = (uint32)first_x * (uint32)second_z;
        sint32 second_x = r_s16(second);
        uint32 fourth_product = (uint32)first_z * (uint32)second_x;
        uint32 fifth_product = (uint32)first_x * (uint32)second_y;
        uint32 x_bits = (uint32)((sint32)(first_product - second_product) >> 12);
        uint32 sixth_product = (uint32)first_y * (uint32)second_x;
        sint32 absolute_x = (sint16)(x_bits & 0xffff);
        if (absolute_x < 0)
            absolute_x = -absolute_x;
        uint32 y_bits = 0 - (uint32)((sint32)(third_product - fourth_product) >> 12);
        sint32 absolute_y = (sint16)(y_bits & 0xffff);
        if (absolute_y < 0)
            absolute_y = -absolute_y;
        output.vx = (sint16)(x_bits);
        output.vy = (sint16)(y_bits);
        uint32 z_bits = (uint32)((sint32)(fifth_product - sixth_product) >> 12);
        sint32 absolute_z = (sint16)(z_bits & 0xffff);
        if (absolute_z < 0)
            absolute_z = -absolute_z;
        sint32 minimum = (sint16)absolute_x;
        middle = (sint16)absolute_y;
        maximum = (sint16)absolute_z;
        output.vz = (sint16)(z_bits);
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        if (middle > maximum)
        {
            sint32 temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        result = (uint32)(9 * minimum);
        divisor = (30 * maximum + 12 * middle + (sint32)result) / 8;
        if (divisor != 0)
        {
            sint32 x = output.vx;
            uint32 normalized_x = (uint32)(x * 0x4000 / divisor);
            sint32 y = output.vy;
            uint32 normalized_y = (uint32)(y * 0x4000 / divisor);
            sint32 z = output.vz;
            result = (uint32)(z * 0x4000 / divisor);
            output.vx = (sint16)(normalized_x);
            output.vy = (sint16)(normalized_y);
            output.vz = (sint16)(result);
        }
    }
    return result;
}

uint32 G3Function8001471C(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001471c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    uint32 camera = r_u32(game + 0x4c);
    if (mode == 4)
        return 4;
    game_progress.UpdateTrackedCameraPosition(0, frame);
    uint32 coordinate = r_u16(camera);
    game_progress.camera_position[0] = (uint16)(coordinate);
    coordinate = r_u16(camera + 2);
    game_progress.camera_position[1] = (uint16)(coordinate);
    coordinate = r_u16(camera + 4);
    game_progress.camera_position[2] = (uint16)(coordinate);
    uint32 state = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(state);
    if (target != 0)
    {
        uint32 current_game = game_progress.game_root_address;
        G3InvokeCameraHandler(target, camera, current_game, 1, 0, frame);
    }
    uint32 count = game_progress.camera_shake_frames;
    if ((sint32)count > 0)
    {
        for (uint32 component = 0; component < 3; ++component)
        {
            if (component != 0)
                count = game_progress.camera_shake_frames;
            sint32 index = (sint32)count % 16;
            sint32 displacement = game_progress.camera_shake_offsets[index][component];
            uint32 amplitude = game_progress.camera_shake_amplitude;
            uint32 product = (uint32)displacement * amplitude;
            coordinate = r_u16(camera + component * 2);
            uint32 delta = (uint32)((sint32)product >> 12);
            w_u16(camera + component * 2, coordinate + delta);
        }
        count = game_progress.camera_shake_frames;
        game_progress.camera_shake_frames = count - 1;
    }
    uint32 timer = game_progress.camera_effect_timer;
    game_progress.camera_input_negative = 0;
    game_progress.camera_input_positive = 0;
    game_progress.camera_input_override = 0;
    uint32 result = timer - 1;
    if (timer != 0)
        game_progress.camera_effect_timer = result;
    return result;
}

uint32 G3FindLevelIndexNative(const uint8 *name)
{
    for (uint32 index = 0; index < 0x1c; ++index)
    {
        const uint8 *candidate = G3LevelName(index);
        uint32 character = 0;
        while (name[character] != 0 &&
               (uint8)G3Lowercase800894BC(name[character]) == candidate[character])
            ++character;
        if (name[character] == 0 && candidate[character] == 0)
            return index;
    }
    return 0xffffffff;
}


uint32 G3Function80028498(void)
{
    FUNCTION_MARKER(0x80028498, "SLUS_008.06");
    PadInitDirectPSX(0x800a0cbc, 0x800a0d04);
    G3Function80081C58();
    PadStartCom();
    G3FillMemory80086094(0x800a0d28, 0, 0x10);
    G3FillMemory80086094(0x800a0cbc, 0, 0x22);
    G3FillMemory80086094(0x800a0d04, 0, 0x22);
    game_progress.pad_snapshot[0].SetButtons(0xffff);
    game_progress.pad_snapshot[0].bytes[0] = 0;
    game_progress.pad_snapshot[1].SetButtons(0xffff);
    game_progress.pad_snapshot[1].bytes[0] = 0;
    return 0xffff;
}

uint32 G3Function80027168(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80027168, "SLUS_008.06");
    uint32 owner = player_lifecycle.object_address;
    if (owner == 0)
        return incoming_v0;
    uint32 object = r_u32(owner + 0x1c);
    uint32 attributes = r_u32(object + 0x1c);
    uint32 game = game_progress.game_root_address;
    uint32 value = (uint32)(sint32)r_s16(attributes + 0x1a);
    game_progress.lives = value;
    object = r_u32(owner + 0x1c);
    attributes = r_u32(object + 0x1c);
    value = r_u16(attributes + 0x18);
    game_progress.health_current = (uint16)(value);
    return value;
}

uint32 G3Function8003A114(G3SoundHandleView handle_pointer, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8003a114, "SLUS_008.06");
    uint32 handle = handle_pointer.Handle();
    if (handle == 0)
        return incoming_v0;
    uint32 result = G3Function8003F18C(handle);
    handle_pointer.SetHandle(0);
    return result;
}

uint32 G3Function8003F18C(uint32 handle)
{
    FUNCTION_MARKER(0x8003f18c, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 enabled = game_progress.sound.active;
    if (enabled != 0)
        return audio_state.EnqueueStopSound(handle);
    return enabled;
}

void G3Function8001946C(uint32 zsf3, uint32 zsf4)
{
    FUNCTION_MARKER(0x8001946c, "SLUS_008.06");
    xport_gte_write_control(29, zsf3);
    xport_gte_write_control(30, zsf4);
}

uint32 G3AllocateLevelBuffers(uint32 game, G3LevelHeader &level)
{
    FUNCTION_MARKER(0x80023850, "SLUS_008.06");
    uint32 allocation = game_progress.mempack.Allocate(G3ObjectPool::state_bytes);
    game_progress.level_allocations.state = allocation;
    allocation = game_progress.mempack.Allocate(G3ObjectPool::storage_bytes);
    game_progress.level_allocations.records = allocation;
    allocation = game_progress.mempack.Allocate(0x3dc);
    game_progress.level_allocations.arena = allocation;
    allocation = game_progress.mempack.Allocate(8);
    game_progress.level_allocations.aux_pool = allocation;
    allocation = game_progress.mempack.Allocate(0x11c20);
    game_progress.effect_pool_address = allocation;
    game_progress.mempack.shared_owner = allocation;
    uint32 count = 500;
    particle_trails.Reserve();
    allocation = game_progress.mempack.Allocate(0x804);
    uint32 length = level.ordering_bucket_count;
    game_progress.level_allocations.context = allocation;
    game_progress.ordering_bucket_count = length;
    uint32 bytes = (length + 0x80) << 3;
    uint32 shift = level.depth_bucket_shift;
    game_progress.depth_bucket_shift = shift;
    allocation = game_progress.mempack.Allocate(bytes);
    game_progress.frame_buffers.ordering_tables = allocation;
    game_progress.frame_buffers.active_order_table = allocation + 0x200;
    shift = level.depth_bucket_shift;
    length = game_progress.ordering_bucket_count;
    bytes = (length + (uint32)(sint32(0x620) >> (shift & 31))) << 1;
    allocation = game_progress.mempack.Allocate(bytes);
    level.depth_buckets = allocation;
    uint32 current_level = r_u32(game + 0x48);
    uint32 entries = level_resources.Header(current_level).item_count;
    collectibles.Allocate(game, entries);
    uint32 version = level.version;
    if (version == 2)
        count = level.normal_count;
    uint32 normal_bytes = ((count << 1) + count) << 2;
    allocation = game_progress.mempack.Allocate(normal_bytes);
    game_progress.level_allocations.normal_buffer = (uint8 *)psx_addr(allocation, normal_bytes);
    allocation = game_progress.mempack.Allocate(count << 3);
    uint32 depth = game_progress.mempack.depth;
    uint32 remaining = game_progress.mempack.Remaining(depth);
    game_progress.level_allocations.aux_pool = allocation;
    uint32 half = (uint32)(((sint32)remaining) / 2);
    uint32 slots = half - 12;
    if ((sint32)slots < 0)
        slots = half - 9;
    uint32 pool_bytes = (uint32)((sint32)remaining >> 1);
    pool_bytes &= 0xfffffffc;
    slots = (uint32)((sint32)slots >> 2);
    allocation = game_progress.mempack.Allocate(pool_bytes);
    game_progress.frame_buffers.packet_pages[0] = allocation;
    allocation = game_progress.mempack.Allocate(pool_bytes);
    game_progress.frame_buffers.packet_pages[1] = allocation;
    game_progress.frame_buffers.packet_capacity_words = slots;
    {
#ifndef NDEBUG
    printf("pmem=%d\n", (sint32)remaining >> 1);
#endif
    }
    count = game_progress.frame_buffers.packet_capacity_words;
    uint32 pool = game_progress.frame_buffers.packet_pages[0];
    w_u32(pool + 8, pool + (count << 2) + 12);
    pool = game_progress.frame_buffers.packet_pages[0];
    w_u32(pool + 4, pool + 12);
    count = game_progress.frame_buffers.packet_capacity_words;
    pool = game_progress.frame_buffers.packet_pages[1];
    w_u32(pool + 8, pool + (count << 2) + 12);
    pool = game_progress.frame_buffers.packet_pages[1];
    uint32 result = pool + 12;
    w_u32(pool + 4, result);
    return result;
}

uint32 G3Function800647A4(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800647a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (message != 3)
        return 0;
    G3Function800647E4(object, game, frame);
    return 1;
}

uint32 G3Function800647E4(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800647e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 parameters = r_u32(object + 0xb0);
    uint32 player = r_u32(game + 0x50);
    uint32 kind = r_u32(parameters + 4);
    uint32 player_data = r_u32(player + 0x24);
    if (kind != 0x40005)
        return 0x40005;
    uint32 result = r_u32(player_data + 0x1fc);
    if (result != 0)
        return result;
    uint32 detail = r_u32(parameters + 8);
    uint32 enabled = r_u8(detail + 2);
    if (enabled != 1)
        return 1;
    uint32 parent = r_u32(object + 0x2c);
    uint32 parent_data = r_u32(parent + 0x20);
    uint32 flags = r_u32(parent_data + 0x18);
    result = flags & 0x100;
    if (result != 0)
        return result;
    uint32 target = r_u32(parent + 0xec);
    result = G3DispatchStateEvent(target, parent, game, 0x7e5, 0, frame);
    if (result != 0)
        w_u16(object + 0xa2, enabled);
    return result;
}

uint32 G3Function8007C5D8(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007c5d8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3Function8007C734(object);
        return 1;
    case 2:
        G3Function8007C800(object, game, frame);
        return 1;
    case 3:
        G3Function8007CC8C(object, game);
        return 1;
    case 0x7d3:
        G3Function8007C6B8(object, payload);
        return 1;
    case 0x7d4:
        return G3Function8007C728(object);
    case 0x7ef:
        return G3Function8007C71C(object);
    default:
        return 0;
    }
}

uint32 G3Function8007C71C(uint32 object)
{
    FUNCTION_MARKER(0x8007c71c, "SLUS_008.06");
    return r_u32(object + 0x12c);
}

uint32 G3Function8007C728(uint32 object)
{
    FUNCTION_MARKER(0x8007c728, "SLUS_008.06");
    return r_u32(object + 0x118);
}

uint32 G3Function8007C6B8(uint32 object, uint32 value)
{
    FUNCTION_MARKER(0x8007c6b8, "SLUS_008.06");
    w_u32(object + 0x118, value);
    uint32 data = r_u32(object + 0x1c);
    data = r_u32(data + 12);
    data = r_u32(data);
    data = r_u32(data + 0x1c);
    uint32 scale = r_u32(data + 12);
    uint32 first = value * scale;
    w_u16(object + 0x11c, first);
    scale = r_u32(data + 12);
    uint32 result = (value + 1) * scale - 1;
    w_u16(object + 0x11e, result);
    w_u16(object + 0x9e, result);
    return result;
}

uint32 G3Function8007CC8C(uint32 object, uint32 game)
{
    FUNCTION_MARKER(0x8007cc8c, "SLUS_008.06");
    uint32 parameters = r_u32(object + 0xb0);
    uint32 collided = r_u32(parameters + 20);
    uint32 player = r_u32(game + 0x50);
    if (collided != player)
        return player;
    uint32 mode = r_u32(object + 0x128);
    uint32 result = (sint32)mode < 3 ? 1 : 0;
    if (result == 0)
        return result;
    uint32 player_data = r_u32(collided + 0x24);
    uint32 previous = r_u32(player_data + 0x17c);
    if (previous == object)
        return result;
    if (previous != 0)
        G3Function800740B0(previous);
    w_u32(player_data + 0x17c, object);
    w_u32(object + 0x128, 4);
    w_u32(object + 0x108, 0);
    return 4;
}
