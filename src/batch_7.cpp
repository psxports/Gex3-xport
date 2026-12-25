#include "psx.h"
#include "xport.h"
#include "game_functions.h"

uint32 G3Function80058D50(const uint8 *position, const uint8 *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058d50, "SLUS_008.06");
    sint32 target_angle = (sint16)game_progress.camera_motion_target_heading;
    sint32 current_angle = (sint16)game_progress.camera_motion_heading;
    uint32 frame = guest_stack - 0x28;
    if (target_angle == current_angle)
        return (uint32)current_angle;
    uint32 flags = game_progress.camera_motion_flags;
    if ((flags & 1) != 0)
        return 1;
    uint32 controlled = player_lifecycle.object_address;
    uint32 movement = G3Function80078834(controlled, frame);
    if (movement == 0)
        return 0;
    uint32 state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    uint32 delta_x = state_x - position_x;
    sint32 x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(x * x);
    uint32 state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    uint32 delta_y = state_y - position_y;
    sint32 y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(y * y);
    uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 saved_angle = (uint16)game_progress.camera_motion_heading;
    uint32 delta_z = state_z - position_z;
    uint32 square_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)square_sum > 0x08000000)
    {
        uint32 root = G3SquareRoot12(square_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)square_sum > 0x00080000)
    {
        uint32 root = G3FixedSquareRoot(square_sum << 4, 4);
        horizontal = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = G3SquareRoot12(square_sum << 12);
        horizontal = (uint32)((sint32)root >> 12);
    }
    uint32 angle = G3AngleFromXY((uint32)(sint32)(sint16)(delta_z & 0xffff), horizontal);
    uint32 difference = G3Function80038B48(angle & 0xfff, (uint32)(sint32)(sint16)(saved_angle & 0xffff));
    sint32 signed_difference = (sint16)(difference & 0xffff);
    sint32 threshold = r_s32(0x8009edcc);
    uint32 result = uint32(0) - (uint32)signed_difference;
    if (threshold < (sint32)result)
    {
        uint32 current_flags = game_progress.camera_motion_flags;
        result = current_flags | 0x4000;
        game_progress.camera_motion_flags = result;
    }
    return result;
}

uint32 G3Function80058ED0(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058ed0, "SLUS_008.06");
    uint32 active = game_progress.camera_target_moving;
    if (active == 0)
        return 0;
    uint32 offset = game_progress.camera_height_offset;
    if (offset == 0)
        return active;
    uint32 magnitude = (sint32)offset < 0 ? uint32(0) - offset : offset;
    if ((sint32)magnitude < 81)
    {
        game_progress.camera_height_offset = (uint32)(0);
        return 1;
    }
    uint32 result = (sint32)offset <= 0 ? offset + 80 : offset - 80;
    game_progress.camera_height_offset = (uint32)(result);
    return result;
}

uint32 G3Function80078834(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80078834, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 movement = r_u32(object + 0x150);
    uint32 state = r_u32(object + 0x24);
    if (movement == 1)
        return 1;
    uint32 mode = r_u32(object + 0x154);
    if (mode == 0x8000)
        return 1;
    uint32 linked = r_u32(state + 0x1fc);
    if (linked != 0)
    {
        uint32 target = r_u32(linked + 0xec);
        if (target == 0)
            return 0;
        uint32 game = game_progress.game_root_address;
        return G3DispatchStateEvent(target, linked, game, 2035, 0, frame);
    }
    if (state == 0)
        return 0;
    uint32 flags = r_u16(state + 0xce);
    return (flags & 0x80) != 0 ? 1 : 0;
}

uint32 G3Function80058BA4(const uint8 *vector, const uint8 *position, const uint8 *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058ba4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 saved_z = (uint32)vector[4] | ((uint32)vector[5] << 8);
    sint32 x = (sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 square_x = (uint32)(x * x);
    sint32 y = (sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 square_y = (uint32)(y * y);
    uint32 square_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)square_sum > 0x08000000)
    {
        uint32 root = G3SquareRoot12(square_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)square_sum > 0x00080000)
    {
        uint32 root = G3FixedSquareRoot(square_sum << 4, 4);
        horizontal = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = G3SquareRoot12(square_sum << 12);
        horizontal = (uint32)((sint32)root >> 12);
    }
    uint32 tilt = G3AngleFromXY((uint32)(sint32)(sint16)(saved_z & 0xffff), horizontal);
    uint32 limit = game_progress.camera_tuning[0];
    uint32 angle = tilt & 0xfff;
    if ((sint32)limit < (sint32)angle || angle < 0x404)
    {
        uint32 previous = game_progress.camera_movement_timer;
        sint32 threshold = r_s32(0x8009edd8);
        uint32 incremented = previous + 1;
        game_progress.camera_movement_timer = (uint32)(incremented);
        if ((sint32)incremented >= threshold)
        {
            uint32 flags = game_progress.camera_motion_flags;
            game_progress.camera_motion_flags = flags | 0x4000;
        }
    }
    else
    {
        uint32 margin = game_progress.camera_tuning[1];
        if ((sint32)angle < (sint32)(limit - margin))
            game_progress.camera_movement_timer = (uint32)(0);
    }
    sint32 position_z = (sint16)((uint32)position[4] | ((uint32)position[5] << 8));
    sint32 state_z = (sint16)((uint32)state[4] | ((uint32)state[5] << 8));
    if (state_z >= position_z + 700 || state_z <= position_z - 2000)
    {
        uint32 flags = game_progress.camera_motion_flags;
        uint32 result = flags | 0x4000;
        game_progress.camera_motion_flags = result;
        return result;
    }
    return 1;
}

uint32 G3Function800599E0(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800599e0, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x20;
    uint32 controlled = r_u32(game + 0x4c);
    uint32 active = game_progress.camera_target_moving;
    uint32 saved_angle = r_u16(controlled + 0x1c);
    if (active != 0)
    {
        uint32 flags = game_progress.camera_tracking_input.flags;
        game_progress.camera_tracking_input.flags = (uint32)(flags & 0xffffffcf);
    }
    uint32 fixed_scale = game_progress.camera_input_timeout;
    uint32 scale = 4096;
    if (fixed_scale == 0)
        scale = game_progress.camera_turn_scale;
    G3Function80059740(position, state, delta, scale, frame);
    uint32 flags = game_progress.camera_tracking_input.flags;
    if ((flags & 2) == 0)
        return uint32(0xfffffffd);
    game_progress.camera_tracking_input.flags = (uint32)(flags & 0xfffffffd);
    uint32 object = game_progress.camera_tracking.object_address;
    uint32 facing = r_u16(object + 0x64);
    uint32 opposite = facing + 2048;
    uint32 difference = G3Function80038B48((uint32)(sint32)(sint16)(opposite & 0xffff), (uint32)(sint32)(sint16)(saved_angle & 0xffff));
    sint32 signed_difference = (sint16)(difference & 0xffff);
    if (signed_difference == 0)
        return uint32(0xffffffcf);
    uint32 current_flags = game_progress.camera_tracking_input.flags;
    uint32 cleared = current_flags & 0xffffffcf;
    game_progress.camera_tracking_input.flags = (uint32)(cleared);
    uint32 direction = signed_difference > 0 ? uint32(0x10) : uint32(0x20);
    game_progress.camera_tracking_input.flags = (uint32)(cleared | direction);
    uint32 signed_opposite = (uint32)(sint32)(sint16)(opposite & 0xffff);
    uint32 duration = game_progress.camera_tuning[8];
    uint32 result = signed_opposite - 1024;
    game_progress.camera_tracking_input.turn_angle = (uint32)(result);
    game_progress.camera_tracking_input.turn_duration = (uint32)(duration);
    return result;
}



uint32 G3Function80059740(const uint8 *position, const uint8 *state, uint8 *delta, uint32 scale, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059740, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint16 axis[3];
    uint32 active = game_progress.camera_target_moving;
    if (active == 0)
        return 0;
    uint32 state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    axis[0] = (uint16)(state_x - position_x);
    uint32 state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    axis[2] = (uint16)(0);
    axis[1] = (uint16)(state_y - position_y);
    sint32 current_x = (sint16)((uint32)state[0] | ((uint32)state[1] << 8));
    sint32 previous_x = (sint16)((uint32)state[6] | ((uint32)state[7] << 8));
    uint32 motion_x = (uint32)(current_x - previous_x);
    sint32 current_y = (sint16)((uint32)state[2] | ((uint32)state[3] << 8));
    sint32 previous_y = (sint16)((uint32)state[8] | ((uint32)state[9] << 8));
    uint32 motion_z = 0;
    uint32 motion_y = (uint32)(current_y - previous_y);
    G3VectorRotateXY((uint8 *)axis, uint32(0xfffffc00));
    G3NormalizeVector((uint8 *)axis);
    uint32 axis_x = (uint32)(sint32)(sint16)axis[0];
    uint32 product_x = motion_x * axis_x;
    uint32 axis_y_bits = axis[1];
    uint32 axis_y = (uint32)(sint32)(sint16)(axis_y_bits & 0xffff);
    uint32 product_y = motion_y * axis_y;
    uint32 axis_z_bits = axis[2];
    uint32 axis_z = (uint32)(sint32)(sint16)(axis_z_bits & 0xffff);
    uint32 product_z = motion_z * axis_z;
    uint32 sum = product_x + product_y + product_z;
    if ((sint32)sum < 0)
        sum += 4095;
    uint32 projection = (uint32)((sint32)sum >> 12);
    uint32 flags = game_progress.camera_options;
    if ((flags & 0x80000) != 0)
    {
        uint32 timer = (uint16)game_progress.camera_tracking_delay;
        uint32 begin = (uint16)game_progress.camera_tuning[4];
        uint32 elapsed = timer - begin;
        if ((elapsed & 0x8000) != 0)
            elapsed = 0;
        uint32 end = (uint16)game_progress.camera_tuning[5];
        sint32 duration = (sint16)((end - begin) & 0xffff);
        if (duration > 0)
        {
            uint32 coefficient = game_progress.camera_tuning[6];
            uint32 scaled = projection * coefficient;
            scaled *= (uint32)(sint32)(sint16)(elapsed & 0xffff);
            projection = (uint32)((sint32)scaled / (duration * 100));
        }
    }
    uint32 negative_projection = uint32(0) - projection;
    uint32 quotients[3];
    for (uint32 index = 0; index != 3; ++index)
    {
        uint32 component;
        if (index == 0)
            component = (uint32)(sint32)(sint16)axis[0];
        else
        {
            uint32 bits = axis[index];
            component = (uint32)(sint32)(sint16)(bits & 0xffff);
        }
        uint32 numerator = component * negative_projection;
        if (scale == 0)
            quotients[index] = (sint32)numerator < 0 ? 1 : uint32(0xffffffff);
        else if (numerator == 0x80000000 && scale == 0xffffffff)
            quotients[index] = uint32(0x80000000);
        else
            quotients[index] = (uint32)((sint32)numerator / (sint32)scale);
    }
    sint32 x = (sint32)quotients[0];
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    delta[0] = (uint8)((uint32)x);
    delta[1] = (uint8)(((uint32)x) >> 8);
    sint32 y = (sint32)quotients[1];
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    delta[2] = (uint8)((uint32)y);
    delta[3] = (uint8)(((uint32)y) >> 8);
    sint32 z = (sint32)quotients[2];
    if (z < -32767)
        z = -32767;
    uint32 result = z > 32767 ? 1 : 0;
    if (result != 0)
        z = 32767;
    delta[4] = (uint8)((uint32)z);
    delta[5] = (uint8)(((uint32)z) >> 8);
    return result;
}

uint32 G3Function80059B18(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059b18, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint16 radial[3];
    uint16 target[3];
    uint16 correction[3];
    sint32 initial_radius = (sint16)game_progress.camera_motion_distance;
    (void)game_progress.game_root_address;
    uint32 square_radius = (uint32)(initial_radius * initial_radius);
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    uint32 flags = game_progress.camera_motion_flags;
    if ((flags & 0x200) != 0)
        return 0x200;
    uint32 active = game_progress.camera_target_moving;
    if (active == 0)
        return 0;
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    uint32 state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 delta_x = position_x - state_x;
    sint32 x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(x * x);
    radial[0] = (uint16)(delta_x);
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    uint32 state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 delta_y = position_y - state_y;
    sint32 y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(y * y);
    radial[2] = (uint16)(0);
    uint32 square_sum = square_x + square_y;
    radial[1] = (uint16)(delta_y);
    if (square_sum == square_radius)
        return (uint32)y;
    if (x != 0 || y != 0)
    {
        uint32 radius = (uint32)(sint32)(sint16)game_progress.camera_motion_distance;
        G3VectorScaleToLength((uint8 *)target, radius, (const uint8 *)radial);
        uint32 local_x = target[0];
        state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
        target[0] = (uint16)(local_x + state_x);
        uint32 local_y = target[1];
        state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
        target[1] = (uint16)(local_y + state_y);
        uint32 local_z = target[2];
        uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
        target[2] = (uint16)(local_z + state_z);
    }
    else
    {
        uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_motion_tilt;
        uint32 radius = (uint16)game_progress.camera_motion_distance;
        target[0] = (uint16)(0);
        target[2] = (uint16)(0);
        target[1] = (uint16)(uint32(0) - radius);
        G3VectorRotateXY((uint8 *)target, angle);
    }
    uint32 local_x = target[0];
    position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    correction[0] = (uint16)(local_x - position_x);
    uint32 local_y = target[1];
    position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    correction[2] = (uint16)(0);
    correction[1] = (uint16)(local_y - position_y);
    uint32 distance;
    if ((sint32)square_sum > 0x08000000)
    {
        uint32 root = G3SquareRoot12(square_sum);
        if ((sint32)root < 0)
            root += 63;
        distance = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)square_sum > 0x00080000)
    {
        uint32 root = G3FixedSquareRoot(square_sum << 4, 4);
        distance = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = G3SquareRoot12(square_sum << 12);
        distance = (uint32)((sint32)root >> 12);
    }
    uint32 radius = (uint16)game_progress.camera_motion_distance;
    sint32 difference = (sint16)((radius - distance) & 0xffff);
    if (difference < 0)
        difference = -difference;
    sint32 limit = (sint32)game_progress.camera_tuning[3];
    sint32 short_difference = (sint16)((uint32)difference & 0xffff);
    if (short_difference < limit)
        limit = short_difference;
    uint32 length = (uint32)(sint32)(sint16)((uint32)limit & 0xffff);
    G3VectorScaleToLength((uint8 *)correction, length, (const uint8 *)correction);
    uint32 previous_x = ((uint32)delta[0] | ((uint32)delta[1] << 8));
    uint32 correction_x = correction[0];
    delta[0] = (uint8)(previous_x + correction_x);
    delta[1] = (uint8)((previous_x + correction_x) >> 8);
    uint32 previous_y = ((uint32)delta[2] | ((uint32)delta[3] << 8));
    uint32 correction_y = correction[1];
    delta[2] = (uint8)(previous_y + correction_y);
    delta[3] = (uint8)((previous_y + correction_y) >> 8);
    uint32 previous_z = ((uint32)delta[4] | ((uint32)delta[5] << 8));
    uint32 correction_z = correction[2];
    uint32 result = previous_z + correction_z;
    delta[4] = (uint8)(result);
    delta[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3Function80058F48(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058f48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint16 controlled_position[3];
    uint16 motion[3];
    uint16 change[3];
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    uint32 object = game_progress.camera_tracking.object_address;
    uint32 movement = G3Function80078834(object, frame);
    uint32 controlled = player_lifecycle.object_address;
    uint32 controlled_x = r_u16(controlled + 0xdc);
    controlled_position[0] = (uint16)(controlled_x);
    uint32 controlled_y = r_u16(controlled + 0xde);
    controlled_position[1] = (uint16)(controlled_y);
    uint32 controlled_z = r_u16(controlled + 0xe0);
    controlled_position[2] = (uint16)(controlled_z);
    if (movement == 0)
    {
        sint32 signed_z = r_s16(controlled + 0xe0);
        sint32 previous_z = (sint16)game_progress.camera_previous_position[2];
        uint32 previous_bits = game_progress.camera_previous_position[2];
        if (signed_z < previous_z)
            controlled_position[2] = (uint16)(previous_bits);
    }
    uint32 local_x = controlled_position[0];
    uint32 previous_x = game_progress.camera_previous_position[0];
    uint32 local_y = controlled_position[1];
    uint32 previous_y = game_progress.camera_previous_position[1];
    uint32 local_z = controlled_position[2];
    change[0] = (uint16)(local_x - previous_x);
    uint32 previous_z = game_progress.camera_previous_position[2];
    change[1] = (uint16)(local_y - previous_y);
    uint32 height_change = local_z - previous_z;
    change[2] = (uint16)(height_change);
    sint32 absolute_change = (sint16)(height_change & 0xffff);
    if (absolute_change < 0)
        absolute_change = -absolute_change;
    if (absolute_change >= 61)
        motion[2] = (uint16)(0);
    game_progress.camera_previous_position[0] = (uint16)(local_x);
    game_progress.camera_previous_position[1] = (uint16)(local_y);
    game_progress.camera_previous_position[2] = (uint16)(local_z);
    uint32 current_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 old_x = ((uint32)state[6] | ((uint32)state[7] << 8));
    motion[0] = (uint16)(current_x - old_x);
    uint32 current_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 old_y = ((uint32)state[8] | ((uint32)state[9] << 8));
    motion[1] = (uint16)(current_y - old_y);
    uint32 current_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 old_z = ((uint32)state[10] | ((uint32)state[11] << 8));
    motion[2] = (uint16)(current_z - old_z);
    if (movement == 0)
    {
        uint32 previous_movement = game_progress.camera_previous_movement;
        if (previous_movement != 0)
        {
            uint32 game = game_progress.game_root_address;
            uint32 current_object = r_u32(game + 0x4c);
            uint32 saved_z = (uint32)(sint32)r_s16(current_object + 4);
            game_progress.camera_previous_z = (uint32)(saved_z);
        }
    }
    uint32 motion_x = motion[0];
    delta[0] = (uint8)(motion_x);
    delta[1] = (uint8)((motion_x) >> 8);
    uint32 motion_y = motion[1];
    delta[2] = (uint8)(motion_y);
    delta[3] = (uint8)((motion_y) >> 8);
    uint32 direct = G3Function80058B54();
    if (direct != 0)
    {
        uint32 motion_z = motion[2];
        delta[4] = (uint8)(motion_z);
        delta[5] = (uint8)((motion_z) >> 8);
        return motion_z;
    }
    uint32 flags = game_progress.camera_motion_flags;
    uint32 blocked = flags & 0x440;
    if (blocked != 0)
    {
        delta[4] = (uint8)(0);
        delta[5] = (uint8)((0) >> 8);
        return blocked;
    }
    if (movement != 0)
    {
        sint32 motion_z = (sint16)motion[2];
        sint32 limit = r_s32(0x8009eddc);
        if (motion_z < 0)
            motion_z = -motion_z;
        sint32 short_motion = (sint16)((uint32)motion_z & 0xffff);
        if (short_motion < limit)
            limit = short_motion;
        limit = (sint16)((uint32)limit & 0xffff);
        uint32 change_bits = change[2];
        delta[4] = (uint8)(change_bits);
        delta[5] = (uint8)((change_bits) >> 8);
        sint32 change = (sint16)(change_bits & 0xffff);
        sint32 selected = -limit;
        if (selected < change)
            selected = change;
        uint32 result = selected < limit ? 1 : 0;
        if (result == 0)
            selected = limit;
        delta[4] = (uint8)((uint32)selected);
        delta[5] = (uint8)(((uint32)selected) >> 8);
        return result;
    }
    if ((flags & 0x4000) != 0)
    {
        uint32 motion_z = motion[2];
        delta[4] = (uint8)(motion_z);
        delta[5] = (uint8)((motion_z) >> 8);
        return motion_z;
    }
    sint32 motion_z = (sint16)motion[2];
    if (motion_z >= 0)
        return 0;
    sint32 position_z = (sint16)((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 saved_z = game_progress.camera_previous_z;
    uint32 result = (sint32)saved_z < position_z ? 1 : 0;
    uint32 correction = saved_z - (uint32)position_z;
    if (result == 0)
        return 0;
    result = (sint32)correction < motion_z ? 1 : 0;
    if (result != 0)
        correction = (uint32)motion_z;
    if ((sint32)correction > 0)
        correction = 0;
    motion[2] = (uint16)(correction);
    return result;
}

uint32 G3Function8005F3A8(uint32 object, const uint8 *delta)
{
    FUNCTION_MARKER(0x8005f3a8, "SLUS_008.06");
    uint32 matrix = r_u32(object + 0x30);
    if (matrix == 0)
        return 0;
    sint32 component = (sint16)ReadLe16(delta);
    if (component == 0)
    {
        component = (sint16)ReadLe16(delta + 2);
        if (component == 0)
        {
            component = (sint16)ReadLe16(delta + 4);
            if (component == 0)
                return 0;
        }
    }
    uint32 flags = r_u32(object + 0x18);
    uint32 resource = r_u32(object + 0x1c);
    w_u32(object + 0x18, flags | 0x100);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    sint32 segments = r_s16(model + 6);
    matrix = r_u32(object + 0x30);
    uint32 end = matrix + ((uint32)segments << 5);
    uint32 result = matrix < end ? 1 : 0;
    uint32 translation = matrix + 0x1c;
    while (result != 0)
    {
        uint32 change = (uint32)(sint16)ReadLe16(delta);
        uint32 value = r_u32(translation - 8);
        w_u32(translation - 8, value + change);
        change = (uint32)(sint16)ReadLe16(delta + 2);
        value = r_u32(translation - 4);
        w_u32(translation - 4, value + change);
        change = (uint32)(sint16)ReadLe16(delta + 4);
        value = r_u32(translation);
        matrix += 0x20;
        w_u32(translation, value + change);
        result = matrix < end ? 1 : 0;
        translation += 0x20;
    }
    return result;
}

uint32 G3Function8005F47C(uint32 object, const uint8 *delta, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8005f47c, "SLUS_008.06");
    uint32 matrix = r_u32(object + 0x34);
    if (matrix == 0)
        return incoming_v0;
    uint32 resource = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    sint32 segments = r_s16(model + 6);
    uint32 end = matrix + ((uint32)segments << 5) + 0x20;
    uint32 result = matrix < end ? 1 : 0;
    uint32 translation = matrix + 0x1c;
    while (result != 0)
    {
        uint32 change = (uint32)(sint16)ReadLe16(delta);
        uint32 value = r_u32(translation - 8);
        w_u32(translation - 8, value + change);
        change = (uint32)(sint16)ReadLe16(delta + 2);
        value = r_u32(translation - 4);
        w_u32(translation - 4, value + change);
        change = (uint32)(sint16)ReadLe16(delta + 4);
        value = r_u32(translation);
        matrix += 0x20;
        w_u32(translation, value + change);
        result = matrix < end ? 1 : 0;
        translation += 0x20;
    }
    return result;
}

uint32 G3Function8006C610(uint32 game)
{
    FUNCTION_MARKER(0x8006c610, "SLUS_008.06");
    uint32 value = game_progress.item_count_a;
    return game_progress.hud.Show(4, value);
}

uint32 G3Function8007446C(uint32 game)
{
    FUNCTION_MARKER(0x8007446c, "SLUS_008.06");
    uint32 value = (uint32)(sint32)(sint16)game_progress.health_current;
    return game_progress.hud.Show(7, value);
}

uint32 G3Function800786F0(uint32 object)
{
    FUNCTION_MARKER(0x800786f0, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x10);
    if ((flags & 0x40000) != 0)
        return 0;
    uint32 mode = r_u32(object + 0x154);
    return (mode & 0x01881607) != 0 ? 1 : 0;
}

uint32 G3Function8003ACFC(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003acfc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    switch (message)
    {
    case 1:
    case 2:
    case 3:
    case 8:
    {
        if (message != 1)
        {
            uint32 flags = r_u16(object + 0x116);
            if ((flags & 0x100) != 0)
            {
                w_u32(frame + 0x10, 0);
                uint32 target = r_u32(object + 0x12c);
                if (G3DispatchObjectEvent(target, object, game, message, payload, 0, frame) == 0)
                    return 1;
            }
        }
        if (message == 1)
            G3Function8003B120(object, game, frame);
        else if (message == 2)
            G3Function8003B48C(object, game, frame);
        else if (message == 3)
            G3Function8003BA38(object, game, frame);
        else
            G3Function8003B8A8(object, game, payload, frame);
        uint32 flags = r_u16(object + 0x116);
        if ((flags & 0x100) != 0)
        {
            w_u32(frame + 0x10, 1);
            uint32 target = r_u32(object + 0x12c);
            G3DispatchObjectEvent(target, object, game, message, payload, 1, frame);
        }
        return 1;
    }
    case 5:
        G3Function8003CD64(payload, 8);
        return 1;
    case 9:
        G3Function8003C4F8(object, game, payload, frame);
        return 1;
    case 2010:
        G3Function8003B9A4(object, frame);
        return 1;
    case 2013:
    {
        uint32 resource = r_u32(object + 0x1c);
        uint32 flags = r_u32(resource + 0x3c);
        if ((flags & 1) == 0)
            return 0;
        uint32 selector = (uint32)r_s8(object + 0x115);
        G3Function80082648(object, selector, frame);
        return 1;
    }
    case 2015:
        G3Function8003C520(object, payload, frame);
        return 1;
    case 2018:
        G3Function8003CCE8(object, game, payload, frame);
        return 1;
    case 2020:
        G3Function800193F8(0x01000000, object, frame);
        return 1;
    default:
        return 0;
    }
}

uint32 G3Function8003B9A4(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b9a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function800193F8(0x8000, object, frame);
    uint32 resource = r_u32(object + 0x1c);
    uint32 flags = r_u32(resource);
    if ((flags & 0x4000) == 0)
        return 0;
    flags = r_u32(object + 0x10);
    if ((flags & 0x100000) != 0)
        return 0x10000;
    uint32 properties = r_u32(object + 0x14);
    if ((properties & 0x10000) == 0)
        w_u32(object + 0x14, properties | 0x1000);
    flags = r_u32(object + 0x10);
    if ((flags & 0x100000) != 0)
        return 0x02000000;
    uint32 result = flags | 0x02000000;
    w_u32(object + 0x10, result);
    return result;
}

uint32 G3Function8003C520(uint32 object, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c520, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 selector = (uint32)(sint16)(value & 0xffff);
    return SeekObjectPath(object, selector, object + 0x104, frame);
}

uint32 G3Function8003CCE8(uint32 object, uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003cce8, "SLUS_008.06");
    uint32 result = FindObjectPaths(object, 0);
    if (result != 0)
        return result;
    uint32 value = r_u16(object + 0x58);
    uint32 change = r_u16(payload);
    w_u16(object + 0x58, value + change);
    value = r_u16(object + 0x5a);
    change = r_u16(payload + 2);
    w_u16(object + 0x5a, value + change);
    value = r_u16(object + 0x5c);
    change = r_u16(payload + 4);
    result = value + change;
    w_u16(object + 0x5c, result);
    return result;
}

uint32 G3Function8003CD64(uint32 payload, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8003cd64, "SLUS_008.06");
    if (payload == 0)
        return incoming_v0;
    uint32 resource = r_u32(payload);
    if (resource == 0)
        return 0;
    uint32 flags = r_u32(resource);
    uint32 result = flags & 0x800000;
    if (result != 0)
        return result;
    flags = r_u32(payload + 0x18);
    result = flags & 0xfffff7ff;
    w_u32(payload + 0x18, result);
    return result;
}

uint32 G3Function8003B120(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b120, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    uint32 data = r_u32(model + 0x1c);
    w_u8(object + 0x114, 1);
    w_u8(object + 0x115, 1);
    w_u16(object + 0x116, 1);
    w_u32(object + 0x128, 0xffffffff);
    w_u32(object + 0x12c, 0);
    if (data != 0)
    {
        uint32 value = r_u8(data + 0xc);
        w_u8(object + 0x11e, value);
        value = r_u8(data + 8);
        w_u8(object + 0x11d, value - 1);
    }
    uint32 commands = r_u32(object + 0x24);
    if (commands != 0)
        G3Function8003BA9C(object, commands, frame);
    commands = r_u32(object + 0x28);
    if (commands != 0)
        G3Function8003BA9C(object, commands, frame);
    uint32 intro = r_u32(object + 0x20);
    uint32 intro_flags = 0;
    if (intro != 0)
        intro_flags = level_resources.Placement(intro).flags;
    if (intro != 0 && (intro_flags & 0x800) != 0)
    {
        uint32 value = ObjectPathDuration(object);
        uint32 selector = (uint32)(sint16)(value & 0xffff);
        SeekObjectPath(object, selector, object + 0x104, frame);
        uint32 flags = r_u32(object + 0x10);
        w_u32(object + 0x10, (flags ^ 0x01000000) | 0x100000);
    }
    else
    {
        uint32 current_game = game_progress.game_root_address;
        ResetObjectPath(object, object + 0x104, current_game, frame);
    }
    resource = r_u32(object + 0x1c);
    uint32 resource_flags = r_u32(resource + 0x30);
    if ((resource_flags & 0x200000) != 0)
    {
        uint32 flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 8);
    }
    uint32 flags = r_u16(object + 0x116);
    if ((flags & 0x80) != 0)
        return G3Function8003CDA8(object, game, 0x80, frame);
    return 0;
}

uint32 G3Function8003CDA8(uint32 object, uint32 game, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003cda8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 state = r_u32(object + 0x12c);
    if (state == 0)
        return incoming_v0;
    uint32 value = r_u32(state);
    if (value == 0)
        value = 256;
    uint32 next = r_u32(state + 4);
    w_u32(state, value);
    if (next == 0)
        next = 40;
    w_u32(state + 4, next);
    value = (uint32)r_s16(object + 0x5c);
    w_u32(state + 0xc, value);
    uint32 intro = r_u32(object + 0x20);
    value = 0;
    if (intro != 0)
        value = (uint32)(sint16)level_resources.Placement(intro).rotation[2];
    w_u32(state + 0x34, value);
    value = r_u16(object + 0x58);
    uint16 ray_end[4];
    uint16 ray_start[3];
    ray_start[0] = (uint16)(value);
    ray_end[0] = (uint16)(value);
    value = r_u16(object + 0x5a);
    ray_start[1] = (uint16)(value);
    ray_end[1] = (uint16)(value);
    value = r_u16(object + 0x5c);
    ray_end[2] = (uint16)(value);
    value = r_u16(object + 0x5c);
    ray_start[2] = (uint16)(value + 128);
    uint32 level = r_u32(game + 0x48);
    uint32 terrain = r_u32(level);
    return G3Function800622EC(terrain, (uint8 *)ray_end, (const uint8 *)ray_start, object, frame);
}

uint32 G3Function8003C864(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c864, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = r_u32(object + 0x1c);
    uint32 flags = r_u32(resource);
    if ((flags & 0x2000) == 0)
        return 0;
    uint32 controlled = player_lifecycle.object_address;
    uint32 target = r_u32(controlled + 0xec);
    if (target == 0)
        return 0;
    return G3DispatchStateEvent(target, controlled, game, 1003, object, frame);
}

uint32 G3Function8003BA38(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ba38, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = r_u16(object + 0x116);
    if ((flags & 0x80) != 0)
        return G3Function8003D270(object, game, frame);
    G3Function8003C6E0(object, game, frame);
    return G3Function8003C864(object, game, frame);
}

uint32 G3Function8002F290(uint32 cosine, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002f290, "SLUS_008.06");
    uint32 angle = 512;
    uint32 step = 256;
    bool negative = (sint16)(cosine & 0xffff) < 0;
    uint32 magnitude = negative ? 0 - cosine : cosine;
    sint32 target = (sint16)(magnitude & 0xffff);
    if (target != 0)
    {
        while ((step & 0xffff) != 0)
        {
            uint32 argument = (uint32)(sint16)(angle & 0xffff);
            uint32 word = G3Function8005B470(argument);
            sint32 value = (sint16)(word & 0xffff);
            if (value < target)
                angle -= step;
            else
                angle += step;
            step = (uint32)((sint32)(step << 16) >> 17);
            if (value == target)
                break;
        }
    }
    if (negative)
        angle = 2048 - angle;
    return (uint32)(sint32)(sint16)(angle & 0xffff);
}
