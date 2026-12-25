#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 G3Function80056894(uint32 object, uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056894, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 enabled = game_progress.camera_override_active;
    if (enabled == 0)
        return G3Function8005664C(payload, (uint8 *)&game_progress.camera_follow_position, object, game, frame);
    G3Function80056A74((uint8 *)&game_progress.camera_follow_position, frame);
    game_progress.CopyCameraOverridePosition(payload);
    uint32 result = G3VectorDirectionAndDistance((uint8 *)psx_addr(payload + 12, 6), (const uint8 *)game_progress.camera_follow_position.current, (const uint8 *)psx_addr(payload, 6));
    w_u32(payload + 20, result);
    return result;
}







uint32 G3Function800564A4(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800564a4, "SLUS_008.06");
    uint32 mode = game_progress.camera_tracking_mode;
    uint32 frame = guest_stack - 0x38;
    bool eligible = mode == 0 || mode == 3;
    if (eligible)
    {
        uint32 delay = game_progress.camera_tuning[16];
        eligible = (sint32)delay >= 2;
    }
    if (eligible)
    {
        uint32 blocked = game_progress.camera_effect_timer;
        eligible = blocked == 0;
    }
    if (!eligible)
        game_progress.camera_tracking_timer = (uint32)(0);
    else
    {
        uint32 flags = game_progress.camera_tracking_input.flags;
        game_progress.camera_tracking_input.flags = (uint32)(flags & 0xfffffffd);
        if (G3Function80056464() != 0)
        {
            uint32 timer = game_progress.camera_tracking_timer;
            uint32 delay = game_progress.camera_tuning[16];
            if ((sint32)timer < (sint32)delay)
                timer = delay;
            game_progress.camera_tracking_timer = (uint32)(timer);
        }
        uint32 blocked = game_progress.camera_input_timeout;
        if (blocked != 0)
            game_progress.camera_tracking_timer = (uint32)(0);
        uint32 timer = game_progress.camera_tracking_timer;
        if ((sint32)timer > 0)
        {
            --timer;
            game_progress.camera_tracking_timer = (uint32)(timer);
            if (timer == 0)
            {
                mode = game_progress.camera_tracking_mode;
                if (mode == 3)
                {
                    G3Function80013C94(object, 19, frame);
                    G3Function80055544(frame);
                    uint32 index = game_progress.camera_current_state;
                    G3CameraHandler target = G3CameraStateHandler(index);
                    if (target == 0)
                        return 0;
                    uint32 current_game = game_progress.game_root_address;
                    return G3InvokeCameraHandler(target, object, current_game, 1, 0, frame);
                }
                flags = game_progress.camera_tracking_input.flags;
                game_progress.camera_tracking_input.flags = (uint32)(flags | 2);
            }
        }
    }
    G3Function8005664C(frame + 0x10, (uint8 *)&game_progress.camera_follow_position, object, game, frame);
    game_progress.ApplyCameraPose(object, (const uint8 *)psx_addr(frame + 0x10, 20));
    uint32 flags = game_progress.camera_options;
    uint32 result = flags & 0x80;
    if (result != 0)
        return G3Function800563A0(object, frame);
    return result;
}

uint32 G3Function80056464(void)
{
    FUNCTION_MARKER(0x80056464, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 flags = r_u32(game + 0x70);
    if ((flags & 14) != 0)
        return 1;
    uint32 blocked = game_progress.camera_tracking.moved;
    return blocked != 0 ? 1 : 0;
}

uint32 G3Function80055544(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055544, "SLUS_008.06");
    uint32 mode = game_progress.camera_current_state;
    if (mode != 19)
        return 19;
    G3Function80016F00();
    game_progress.camera_timed_flag_active = 1;
    return 1;
}

uint32 G3Function80016F00(void)
{
    FUNCTION_MARKER(0x80016f00, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x90;
    return 1;
}



uint32 G3Function800563A0(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800563a0, "SLUS_008.06");
    uint32 flags = game_progress.camera_options;
    uint32 frame = guest_stack - 0x38;
    if ((flags & 0x80) == 0)
        return 0;
    uint32 rotation = (uint32)(sint32)r_s16(object + 0x14);
    uint32 tilt = (uint32)(sint32)r_s16(object + 0x10);
    uint32 coordinate = (uint32)(sint32)r_s16(object + 2);
    uint32 origin = (uint32)(sint32)(sint16)game_progress.camera_position[1];
    uint32 camera_x = (uint32)(sint32)r_s16(object);
    w_u32(frame + 0x10, coordinate - origin);
    coordinate = (uint32)(sint32)r_s16(object + 4);
    origin = (uint32)(sint32)(sint16)game_progress.camera_position[2];
    w_u32(frame + 0x14, coordinate - origin);
    coordinate = (uint32)(sint32)r_s16(object + 4);
    uint32 player = player_lifecycle.object_address;
    w_u32(frame + 0x18, coordinate);
    coordinate = (uint32)(sint32)r_s16(player + 0x58);
    origin = (uint32)(sint32)r_s16(player + 0x70);
    w_u32(frame + 0x1c, coordinate - origin);
    coordinate = (uint32)(sint32)r_s16(player + 0x5a);
    origin = (uint32)(sint32)r_s16(player + 0x72);
    uint32 origin_x = (uint32)(sint32)(sint16)game_progress.camera_position[0];
    w_u32(frame + 0x20, coordinate - origin);
    coordinate = (uint32)(sint32)r_s16(player + 0x5c);
    origin = (uint32)(sint32)r_s16(player + 0x74);
    uint32 relative_x = camera_x - origin_x;
    w_u32(frame + 0x24, coordinate - origin);
    coordinate = (uint32)(sint32)r_s16(player + 0x5c);
    w_u32(frame + 0x28, coordinate);
    return G3PrintCameraDiagnostic(rotation, tilt, relative_x, frame);
}

uint32 G3Function80056A74(uint8 *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056a74, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 target_x = ((uint32)state[12] | ((uint32)state[13] << 8));
    uint32 target_y = ((uint32)state[14] | ((uint32)state[15] << 8));
    uint32 target_z = ((uint32)state[16] | ((uint32)state[17] << 8));
    { uint32 value = x; state[6] = (uint8)value; state[7] = (uint8)(value >> 8); }
    { uint32 value = y; state[8] = (uint8)value; state[9] = (uint8)(value >> 8); }
    { uint32 value = z; state[10] = (uint8)value; state[11] = (uint8)(value >> 8); }
    { uint32 value = target_x; state[18] = (uint8)value; state[19] = (uint8)(value >> 8); }
    { uint32 value = target_y; state[20] = (uint8)value; state[21] = (uint8)(value >> 8); }
    { uint32 value = target_z; state[22] = (uint8)value; state[23] = (uint8)(value >> 8); }
    const uint16 *source = game_progress.camera_tracking.position;
    G3UpdateCameraSmoothing((const uint8 *)source);
    uint16 smoothed[3];
    uint32 flags = game_progress.camera_options;
    if ((flags & 0x8000) == 0)
        G3WriteSmoothedCameraPosition((uint8 *)smoothed);
    else
    {
        uint32 value = ((uint32)source[0] | ((uint32)source[1] << 16));
        uint32 tail = source[2];
        smoothed[0] = (uint16)value;
        smoothed[1] = (uint16)(value >> 16);
        smoothed[2] = (uint16)tail;
    }
    if (G3Function80058B54() != 0)
    {
        uint32 height = source[2];
        smoothed[2] = (uint16)height;
    }
    {
        uint32 value = ((uint32)source[0] | ((uint32)source[1] << 16));
        uint32 tail = source[2];
        state[12] = (uint8)(value >> 0);
        state[13] = (uint8)(value >> 8);
        state[14] = (uint8)(value >> 16);
        state[15] = (uint8)(value >> 24);
        state[16] = (uint8)tail;
        state[17] = (uint8)(tail >> 8);
    }
    target_x = ((uint32)state[12] | ((uint32)state[13] << 8));
    uint32 offset_x = game_progress.camera_target_offset[0];
    uint32 offset_y = game_progress.camera_target_offset[1];
    uint32 offset_z = game_progress.camera_target_offset[2];
    { uint32 value = target_x + offset_x; state[12] = (uint8)value; state[13] = (uint8)(value >> 8); }
    target_y = ((uint32)state[14] | ((uint32)state[15] << 8));
    target_z = ((uint32)state[16] | ((uint32)state[17] << 8));
    { uint32 value = target_y + offset_y; state[14] = (uint8)value; state[15] = (uint8)(value >> 8); }
    { uint32 value = target_z + offset_z; state[16] = (uint8)value; state[17] = (uint8)(value >> 8); }
    {
        uint32 value = (uint32)smoothed[0] | ((uint32)smoothed[1] << 16);
        uint32 tail = smoothed[2];
        state[0] = (uint8)(value >> 0);
        state[1] = (uint8)(value >> 8);
        state[2] = (uint8)(value >> 16);
        state[3] = (uint8)(value >> 24);
        state[4] = (uint8)tail;
        state[5] = (uint8)(tail >> 8);
    }
    uint32 current = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 previous = ((uint32)state[6] | ((uint32)state[7] << 8));
    uint32 dx = current - previous;
    current = ((uint32)state[2] | ((uint32)state[3] << 8));
    previous = ((uint32)state[8] | ((uint32)state[9] << 8));
    uint32 dy = current - previous;
    current = ((uint32)state[4] | ((uint32)state[5] << 8));
    previous = ((uint32)state[10] | ((uint32)state[11] << 8));
    uint32 dz = current - previous;
    uint32 result = ((dx | dy | dz) & 0xffff) != 0 ? 1 : 0;
    game_progress.camera_target_moving = result;
    return result;
}

uint32 G3Function80058B54(void)
{
    FUNCTION_MARKER(0x80058b54, "SLUS_008.06");
    uint32 distance = game_progress.camera_motion_radius;
    if ((sint32)distance < 1300)
        return 1;
    uint32 enabled = game_progress.camera_heading_override;
    if (enabled != 0)
        return 1;
    uint32 state = game_progress.camera_bypass;
    return state != 0 ? 1 : 0;
}



uint32 G3Function8005664C(uint32 output, uint8 *state, uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005664c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = game_progress.camera_motion_flags;
    game_progress.camera_motion_flags = flags & 0xfff3f7ff;
    G3Function80056A74(state, frame);
    G3Function80057284(output, state, object, frame);
    uint32 distance = G3VectorDirectionAndDistance((uint8 *)psx_addr(output + 12, 6), state + 12, (const uint8 *)psx_addr(output, 6));
    uint32 heading = r_u16(output + 12);
    w_u32(output + 20, distance);
    game_progress.camera_motion_target_heading = (uint16)(heading);
    uint32 angle = (uint32)(sint32)r_s16(output + 12);
    G3Function800594EC(angle, frame);
    flags = game_progress.camera_options;
    if ((flags & 0x800) == 0)
    {
        distance = G3VectorDirectionAndDistance((uint8 *)psx_addr(output + 12, 6), state + 12, (const uint8 *)psx_addr(output, 6));
        w_u32(output + 20, distance);
        uint32 control = game_progress.camera_motion_flags;
        heading = (control & 0x200) != 0 ? r_u16(output + 12) : game_progress.camera_base_pitch;
        flags = game_progress.camera_options;
        if ((flags & 0x1000) != 0)
        {
            uint32 degrees = game_progress.camera_tuning[13];
            uint32 scaled = degrees << 12;
            heading += (uint32)((sint32)scaled / 360);
        }
        heading &= 0xfff;
        if (heading >= 0x800)
            heading |= 0xfffff000;
        uint32 tilt = (uint32)(sint32)r_s16(output + 16);
        uint32 value = G3Function8005A088(output, state + 12, heading, tilt, frame);
        w_u16(output + 12, value);
    }
    uint32 tilt = (uint32)(sint32)r_s16(output + 16);
    game_progress.camera_motion_tilt = (uint32)(tilt);
    uint32 a = r_u16(output);
    uint32 b = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 dx = a - b;
    sint32 signed_x = (sint16)(dx & 0xffff);
    uint32 xx = (uint32)(signed_x * signed_x);
    w_u16(frame + 0x10, dx);
    a = r_u16(output + 2);
    b = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 dy = a - b;
    sint32 signed_y = (sint16)(dy & 0xffff);
    uint32 yy = (uint32)(signed_y * signed_y);
    w_u16(frame + 0x12, dy);
    b = ((uint32)state[4] | ((uint32)state[5] << 8));
    a = r_u16(output + 4);
    w_u16(frame + 0x14, a - b);
    uint32 squared = xx + yy;
    uint32 result;
    if ((sint32)squared > 0x08000000)
    {
        result = G3SquareRoot12(squared);
        if ((sint32)result < 0)
            result += 63;
        result = (uint32)((sint32)result >> 6);
    }
    else if ((sint32)squared > 0x00080000)
    {
        result = G3FixedSquareRoot(squared << 4, 4);
        result = (uint32)((sint32)(result + 8) >> 4);
    }
    else
    {
        result = G3SquareRoot12(squared << 12);
        result = (uint32)((sint32)result >> 12);
    }
    game_progress.camera_motion_radius = (uint32)(result);
    uint32 destination = output + 6;
    uint32 value = (uint32)state[0] | ((uint32)state[1] << 8) | ((uint32)state[2] << 16) | ((uint32)state[3] << 24);
    uint32 tail = (uint32)state[4] | ((uint32)state[5] << 8);
    uint32 high_address = destination + 3;
    uint32 high_byte = high_address & 3;
    uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
    uint32 previous = r_u32(high_address & ~uint32(3));
    w_u32(high_address & ~uint32(3), (previous & preserve) | (value >> ((3 - high_byte) << 3)));
    uint32 low_byte = destination & 3;
    preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
    previous = r_u32(destination & ~uint32(3));
    w_u32(destination & ~uint32(3), (previous & preserve) | (value << (low_byte << 3)));
    w_u16(destination + 4, tail);
    return result;
}



uint32 G3Function800594EC(uint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800594ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    bool direct = G3Function80058B54() != 0;
    if (!direct)
    {
        uint32 offset = game_progress.camera_height_offset;
        direct = offset != 0;
    }
    uint32 target;
    uint32 limit;
    if (direct)
    {
        target = angle;
        limit = 32;
    }
    else
    {
        uint32 flags = game_progress.camera_motion_flags;
        if ((flags & 0x80000) == 0)
            return 0;
        uint32 height = (uint32)(sint32)(sint16)game_progress.camera_motion_height;
        uint32 distance = (uint32)(sint32)(sint16)game_progress.camera_motion_distance;
        target = G3AngleFromXY(uint32(0) - height, distance);
        limit = (uint16)game_progress.camera_tuning[2];
    }
    sint32 step = (sint16)(limit & 0xffff);
    if (step == 0)
        return 0;
    uint32 current = (uint32)(sint32)(sint16)game_progress.camera_motion_heading;
    uint32 requested = (uint32)(sint32)(sint16)(target & 0xffff);
    uint32 difference = G3Function80038B48(current, requested);
    sint32 delta = (sint16)(difference & 0xffff);
    if (delta != 0)
    {
        sint32 selected = -step;
        if (selected < delta)
            selected = delta;
        if (selected >= step)
            selected = step;
        uint32 previous = (uint16)game_progress.camera_motion_heading;
        game_progress.camera_motion_heading = (uint16)(previous + (uint32)selected);
    }
    uint32 value = (uint16)game_progress.camera_motion_heading;
    uint32 wrapped = value & 0xfff;
    game_progress.camera_motion_heading = (uint16)(wrapped);
    uint32 result = wrapped - 4096;
    if (wrapped >= 0x800)
        game_progress.camera_motion_heading = (uint16)(result);
    return result;
}

uint32 G3Function80038B48(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80038b48, "SLUS_008.06");
    uint32 delta = ((second & 0xfff) - (first & 0xfff)) & 0xfff;
    if (delta >= 0x800)
        delta |= 0xf000;
    return (uint32)(sint32)(sint16)(delta & 0xffff);
}



uint32 G3Function8005A088(uint32 output, const uint8 *target, uint32 angle, uint32 tilt, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005a088, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 output_x = r_u16(output);
    uint32 target_x = ((uint32)target[0] | ((uint32)target[1] << 8));
    uint16 difference[3];
    difference[0] = (uint16)(output_x - target_x);
    uint32 output_y = r_u16(output + 2);
    uint32 target_y = ((uint32)target[2] | ((uint32)target[3] << 8));
    difference[1] = (uint16)(output_y - target_y);
    uint32 target_z = ((uint32)target[4] | ((uint32)target[5] << 8));
    uint32 output_z = r_u16(output + 4);
    difference[2] = (uint16)(output_z - target_z);
    uint32 value = G3Function80059FD8((const uint8 *)difference, (uint32)(sint32)(sint16)(tilt & 0xffff), frame);
    uint32 left_width = (uint16)game_progress.camera_limits[2];
    uint32 left_radius = (uint16)game_progress.camera_limits[4];
    uint32 right_width = (uint16)game_progress.camera_limits[1];
    uint32 left_center = angle - left_width;
    uint32 left_lower = left_center - left_radius;
    uint32 left_upper = left_radius + left_center;
    uint32 right_center = angle + right_width;
    uint32 right_radius = (uint16)game_progress.camera_limits[3];
    uint32 right_lower = right_center - right_radius;
    uint32 right_upper = right_radius + right_center;
    sint32 signed_value = (sint16)(value & 0xffff);
    uint32 result;
    if ((sint16)(left_lower & 0xffff) >= signed_value)
        result = value + left_width;
    else if ((sint16)(left_upper & 0xffff) >= signed_value)
    {
        sint32 delta = (sint16)((left_upper - value) & 0xffff);
        sint32 square = delta * delta;
        uint32 radius = game_progress.camera_limits[4];
        sint32 denominator = (sint32)(radius << 2);
        uint32 quotient = denominator == 0 ? uint32(0xffffffff) : (uint32)(square / denominator);
        result = angle - quotient;
    }
    else if ((sint16)(right_lower & 0xffff) >= signed_value)
        result = angle;
    else if ((sint16)(right_upper & 0xffff) < signed_value)
        result = value - right_width;
    else
    {
        sint32 delta = (sint16)((value - right_lower) & 0xffff);
        sint32 square = delta * delta;
        uint32 radius = game_progress.camera_limits[3];
        sint32 denominator = (sint32)(radius << 2);
        uint32 quotient = denominator == 0 ? uint32(0xffffffff) : (uint32)(square / denominator);
        result = angle + quotient;
    }
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

uint32 G3Function80059FD8(const uint8 *vector, uint32 tilt, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059fd8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 shifted_angle = (uint32)(sint32)(sint16)((tilt + 1024) & 0xffff);
    uint16 axis[3] = {4096, 0, 0};
    G3VectorRotateXY((uint8 *)axis, shifted_angle);
    sint32 axis_x = (sint16)axis[0];
    sint32 vector_x = (sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 product_x = (uint32)(axis_x * vector_x);
    sint32 axis_y = (sint16)axis[1];
    sint32 vector_y = (sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 product_y = (uint32)(axis_y * vector_y);
    sint32 vector_z = (sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    sint32 axis_z = (sint16)axis[2];
    uint32 product_z = (uint32)(axis_z * vector_z);
    uint32 projection = uint32(0) - (product_x + product_y + product_z);
    if ((sint32)projection < 0)
        projection += 4095;
    uint32 horizontal = (uint32)((sint32)projection >> 12);
    uint32 result = G3AngleFromXY(uint32(0) - (uint32)vector_z, horizontal);
    return (uint32)(sint32)(sint16)(result & 0xffff);
}



uint32 G3Function80056934(uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056934, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 kind = r_u32(payload + 4);
    if (kind != 16)
    {
        game_progress.camera_override_active = 0;
        return 16;
    }
    uint32 mode = r_u32(payload);
    if (mode != 6)
    {
        uint32 result = 20;
        if (mode == 5)
            result = 7;
        else if (mode == 7)
            result = 8;
        else if (mode == 8)
            result = 15;
        if (mode == 5 || mode == 7 || mode == 8 || mode == 15 || mode == 20)
        {
            game_progress.camera_target_offset[0] = (uint16)(0);
            game_progress.camera_target_offset[1] = (uint16)(0);
            game_progress.camera_target_offset[2] = (uint16)(0);
        }
        else
            game_progress.camera_override_active = 0;
        return result;
    }
    uint32 index = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(index);
    uint32 angle = 0;
    if (target != 0)
    {
        uint32 game = game_progress.game_root_address;
        uint32 object = r_u32(game + 0x4c);
        angle = G3InvokeCameraHandler(target, object, game, 25, 0, frame);
    }
    uint32 opposite = (uint32)(sint32)(sint16)((angle + 2048) & 0xffff);
    uint32 controlled = player_lifecycle.object_address;
    game_progress.camera_motion_tilt = (uint32)((uint32)(sint32)(sint16)(angle & 0xffff));
    G3Function800772D8(controlled, opposite);
    G3CalculateCameraTargetPosition((uint8 *)psx_addr(frame + 0x10, 6));
    uint32 blocked = G3Function80052B10(0, (const uint8 *)psx_addr(frame + 0x10, 6), frame);
    if (blocked != 0)
        return 1;
    game_progress.camera_override_active = 1;
    game_progress.SetCameraOverridePosition(frame + 0x10);
    return 1;
}

uint32 G3Function800772D8(uint32 object, uint32 angle)
{
    FUNCTION_MARKER(0x800772d8, "SLUS_008.06");
    uint32 state = r_u32(object + 0x24);
    w_u16(state + 0xc6, angle);
    w_u16(state + 0xc8, angle);
    w_u16(object + 0x64, angle);
    return state;
}



uint32 G3Function80052B10(uint32 mode, const uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052b10, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 object = game_progress.camera_tracking.object_address;
    uint32 target = r_u32(object + 0xec);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 available = G3DispatchStateEvent(target, object, game, 2024, frame + 0x18, frame);
    if (available == 0)
        return 0;
    uint32 copied = r_u32(frame + 0x18);
    uint32 tail = r_u16(frame + 0x1c);
    uint16 origin[3];
    origin[0] = (uint16)copied;
    origin[1] = (uint16)(copied >> 16);
    origin[2] = (uint16)tail;
    uint32 radius = (uint32)(sint32)r_s16(frame + 0x1e);
    uint32 angle = (uint32)(sint32)(sint16)(mode & 0xffff);
    return G3Function80052514((const uint8 *)origin, radius, angle, output, frame);
}

uint32 GameProgress::UpdateCameraHeightOffset(uint32 object, const uint8 *state)
{
    FUNCTION_MARKER(0x80059e70, "SLUS_008.06");
    uint32 current = (uint32)(sint32)r_s16(object + 0x18);
    uint32 target = (uint32)(sint32)(sint16)this->camera_motion_target_heading;
    uint32 difference = G3Function80038B48(current, target);
    if ((difference << 16) == 0)
        return difference << 16;
    uint32 state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 object_x = r_u16(object);
    uint32 delta_x = state_x - object_x;
    sint32 signed_x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(signed_x * signed_x);
    uint32 state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 object_y = r_u16(object + 2);
    uint32 delta_y = state_y - object_y;
    sint32 signed_y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(signed_y * signed_y);
    uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 object_z = r_u16(object + 4);
    uint32 delta_z = state_z - object_z;
    uint32 square_sum = square_x + square_y;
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
    uint8 rotated_vector[6];
    WriteLe16(rotated_vector, 0);
    WriteLe16(rotated_vector + 2, uint32(0) - distance);
    WriteLe16(rotated_vector + 4, delta_z);
    G3VectorRotateYZ(rotated_vector, (uint32)(sint32)(sint16)(difference & 0xffff));
    uint32 rotated = ReadLe16(rotated_vector + 4);
    uint32 original = (uint16)delta_z;
    this->camera_target_offset[3] = 0;
    uint32 result = rotated - original;
    this->camera_target_offset[2] = (uint16)result;
    return result;
}

uint32 G3Function80057A34(uint32 object, uint32 game, sint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057a34, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint16 ray_end[4];
    uint16 ray_start[3];
    uint32 object_x = r_u16(object);
    uint32 origin_x = game_progress.camera_follow_position.current[0];
    ray_end[0] = (uint16)(object_x - origin_x);
    uint32 object_y = r_u16(object + 2);
    uint32 origin_y = game_progress.camera_follow_position.current[1];
    ray_end[1] = (uint16)(object_y - origin_y);
    uint32 object_z = r_u16(object + 4);
    uint32 origin_z = game_progress.camera_follow_position.current[2];
    ray_end[2] = (uint16)(object_z - origin_z);
    G3VectorRotateXY((uint8 *)ray_end, (uint32)angle);
    G3Function80056A74((uint8 *)&game_progress.camera_follow_position, frame);
    origin_x = game_progress.camera_follow_position.current[0];
    uint32 local_x = ray_end[0];
    origin_y = game_progress.camera_follow_position.current[1];
    uint32 local_y = ray_end[1];
    origin_z = game_progress.camera_follow_position.current[2];
    uint32 local_z = ray_end[2];
    uint32 flags = game_progress.camera_control_flags;
    uint32 end_x = origin_x + local_x;
    uint32 end_y = origin_y + local_y;
    uint32 end_z = origin_z + local_z;
    ray_end[0] = (uint16)(end_x);
    ray_end[1] = (uint16)(end_y);
    ray_end[2] = (uint16)(end_z);
    ray_start[0] = (uint16)(origin_x);
    ray_start[1] = (uint16)(origin_y);
    ray_start[2] = (uint16)(origin_z);
    uint32 mask = (flags & 0x400) == 0 ? uint32(0x01d529e8) : uint32(0x01d52be8);
    uint32 current_game = game_progress.game_root_address;
    uint32 world_pointer = r_u32(current_game + 0x48);
    uint32 world = r_u32(world_pointer);
    G3Function8006238C(world, (uint8 *)ray_end, (const uint8 *)ray_start, 1, 0, mask, frame);
    uint32 x = ray_end[0];
    w_u16(object, x);
    uint32 y = ray_end[1];
    w_u16(object + 2, y);
    uint32 z = ray_end[2];
    w_u16(object + 4, z);
    return G3Function8005798C(object, frame);
}

uint32 G3Function8005798C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005798c, "SLUS_008.06");
    uint32 x = r_u16(object);
    uint32 y = r_u16(object + 2);
    uint32 z = r_u16(object + 4);
    game_progress.camera_position[0] = (uint16)x;
    game_progress.camera_position[1] = (uint16)y;
    game_progress.camera_position[2] = (uint16)z;
    for (uint32 axis = 0; axis < 3; ++axis)
        game_progress.camera_follow_position.previous[axis] = game_progress.camera_follow_position.current[axis];
    game_progress.CancelCameraSearch();
    game_progress.ClearCameraOverride();
    uint32 angle = game_progress.camera_base_pitch;
    uint32 distance = game_progress.camera_base_distance;
    game_progress.camera_motion_distance = (uint16)(distance);
    game_progress.camera_motion_heading = (uint16)(angle);
    uint32 result = G3Function800571F8((uint32)(sint32)(sint16)(angle & 0xffff), (uint32)(sint32)(sint16)(distance & 0xffff));
    game_progress.camera_motion_height = (uint16)(result);
    return result;
}



uint32 G3Function80057284(uint32 output, const uint8 *state, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057284, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 initial_x = r_u16(object);
    w_u16(frame + 0x10, initial_x);
    uint32 initial_y = r_u16(object + 2);
    w_u16(frame + 0x12, initial_y);
    uint32 initial_z = r_u16(object + 4);
    w_u16(frame + 0x14, initial_z);
    uint32 bypass = game_progress.camera_bypass;
    uint32 game = game_progress.game_root_address;
    if (bypass == 0)
    {
        uint32 flags = r_u32(game + 0x70);
        if ((flags & 12) == 0)
            game_progress.camera_tracking_delay = (uint16)(0);
        else
        {
            uint32 old_timer = (uint16)game_progress.camera_tracking_delay;
            uint32 incremented = old_timer + 1;
            game_progress.camera_tracking_delay = (uint16)(incremented);
            sint32 timer = (sint16)(incremented & 0xffff);
            sint32 limit = (sint32)game_progress.camera_tuning[5];
            uint32 selected;
            if (timer > 0 ? timer < limit : limit > 0)
            {
                sint32 signed_timer = (sint16)game_progress.camera_tracking_delay;
                uint32 timer_bits = (uint16)game_progress.camera_tracking_delay;
                selected = signed_timer < 0 ? 0 : timer_bits;
            }
            else
                selected = (uint16)game_progress.camera_tuning[5];
            game_progress.camera_tracking_delay = (uint16)(selected);
        }
        uint16 tracking_delta[3];
        G3Function800587E0((const uint8 *)psx_addr(frame + 0x10, 6), (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        uint32 active = game_progress.camera_target_moving;
        if (active != 0)
        {
            uint32 mode = game_progress.camera_motion_flags;
            if ((mode & 6) != 0)
            {
                uint32 diagnostics = game_progress.camera_options;
                if ((diagnostics & 4) == 0)
                {
                    G3Function8005851C(object, state, (uint8 *)tracking_delta);
                    {
                        uint32 x = r_u16(frame + 0x10);
                        uint32 dx = tracking_delta[0];
                        uint32 dy = tracking_delta[1];
                        uint32 dz = tracking_delta[2];
                        w_u16(frame + 0x10, x + dx);
                        uint32 y = r_u16(frame + 0x12);
                        uint32 z = r_u16(frame + 0x14);
                        w_u16(frame + 0x12, y + dy);
                        w_u16(frame + 0x14, z + dz);
                    }
                    G3Function80058680((uint8 *)tracking_delta, frame);
                    {
                        uint32 x = r_u16(frame + 0x10);
                        uint32 dx = tracking_delta[0];
                        uint32 dy = tracking_delta[1];
                        uint32 dz = tracking_delta[2];
                        w_u16(frame + 0x10, x + dx);
                        uint32 y = r_u16(frame + 0x12);
                        uint32 z = r_u16(frame + 0x14);
                        w_u16(frame + 0x12, y + dy);
                        w_u16(frame + 0x14, z + dz);
                    }
                }
            }
        }
        G3Function80053C78((const uint8 *)psx_addr(frame + 0x10, 6), object, state, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {
            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 z = r_u16(frame + 0x14);
            uint32 dz = tracking_delta[2];
            uint32 y = r_u16(frame + 0x12);
            uint32 adjusted_x = x + dx;
            w_u16(frame + 0x10, adjusted_x);
            w_u16(frame + 0x14, z + dz);
            w_u16(frame + 0x12, y + dy);
            w_u16(object, adjusted_x);
            uint32 adjusted_y = r_u16(frame + 0x12);
            w_u16(object + 2, adjusted_y);
            uint32 adjusted_z = r_u16(frame + 0x14);
            w_u16(object + 4, adjusted_z);
            game_progress.CancelCameraSearch();
        }
        G3Function80058F48((const uint8 *)psx_addr(frame + 0x10, 6), state, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3Function80059624((const uint8 *)psx_addr(frame + 0x10, 6), state, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3Function800536AC((const uint8 *)psx_addr(frame + 0x10, 6), state, &game_progress.camera_tracking_input, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3Function80059200((const uint8 *)psx_addr(frame + 0x10, 6), state, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3Function80059B18((const uint8 *)psx_addr(frame + 0x10, 6), state, (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        uint32 previous_flags = game_progress.camera_motion_flags;
        game_progress.camera_trace_delta[0] = 0;
        game_progress.camera_trace_delta[1] = 0;
        game_progress.camera_trace_delta[2] = 0;
        game_progress.camera_motion_flags = previous_flags & 0xfffffff9;
        G3UpdateCameraTrace(object, state, (const uint8 *)psx_addr(frame + 0x10, 6), (uint8 *)tracking_delta, frame);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {
            uint32 lock = game_progress.camera_vertical_lock;
            if (lock != 0)
            {
                uint32 enabled = game_progress.camera_saved_tracking_mode;
                if (enabled != 0)
                    tracking_delta[2] = 0;
            }

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3CalculateCameraCeilingCorrection((const uint8 *)psx_addr(frame + 0x10, 6), object, (uint8 *)tracking_delta);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
        G3CalculateCameraBoundsCorrection((const uint8 *)psx_addr(frame + 0x10, 6), (uint8 *)tracking_delta);
        if ((sint16)tracking_delta[0] != 0 || (sint16)tracking_delta[1] != 0 || (sint16)tracking_delta[2] != 0)
        {

            uint32 x = r_u16(frame + 0x10);
            uint32 dx = tracking_delta[0];
            uint32 dy = tracking_delta[1];
            uint32 dz = tracking_delta[2];
            w_u16(frame + 0x10, x + dx);
            uint32 y = r_u16(frame + 0x12);
            uint32 z = r_u16(frame + 0x14);
            w_u16(frame + 0x12, y + dy);
            w_u16(frame + 0x14, z + dz);
        }
    }
    uint32 final_x = r_u16(frame + 0x10);
    w_u16(output, final_x);
    uint32 final_y = r_u16(frame + 0x12);
    w_u16(output + 2, final_y);
    uint32 final_z = r_u16(frame + 0x14);
    w_u16(output + 4, final_z);
    uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    sint32 height = (sint16)((final_z - state_z) & 0xffff);
    if (height <= 0)
        return (uint32)height;
    sint32 offset = (sint32)game_progress.camera_height_offset;
    if (offset < 0)
        offset = 0;
    uint32 result = offset < height ? 1 : 0;
    game_progress.camera_height_offset = (uint32)((uint32)(offset < height ? offset : height));
    return result;
}

uint32 G3Function8005851C(uint32 object, const uint8 *state, uint8 *delta)
{
    FUNCTION_MARKER(0x8005851c, "SLUS_008.06");
    delta[0] = (uint8)0;
    delta[1] = (uint8)(0 >> 8);
    delta[2] = (uint8)0;
    delta[3] = (uint8)(0 >> 8);
    delta[4] = (uint8)0;
    delta[5] = (uint8)(0 >> 8);
    uint32 flags = game_progress.camera_motion_flags;
    if ((flags & 4) != 0)
        game_progress.camera_motion_flags = flags | 1;
    flags = game_progress.camera_motion_flags;
    if ((flags & 1) == 0)
        return 0;
    uint32 angle = game_progress.camera_tuning[12];
    uint32 sine = G3Function8005B590(angle);
    uint32 distance = (uint32)(sint32)(sint16)game_progress.camera_motion_distance;
    uint32 product = distance * sine;
    uint32 object_z = r_u16(object + 4);
    uint32 offset = (uint16)game_progress.camera_height_offset;
    uint32 bound = (uint32)((sint32)(uint32(0) - product) >> 12) + offset;
    uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 difference = object_z - (state_z - 32);
    sint32 signed_difference = (sint16)(difference & 0xffff);
    sint32 signed_bound = (sint16)(bound & 0xffff);
    uint32 selected;
    if (signed_difference > 0 ? signed_difference >= signed_bound : signed_bound <= 0)
        selected = bound;
    else
        selected = (sint16)(difference & 0xffff) < 0 ? 0 : difference;
    state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    object_z = r_u16(object + 4);
    uint32 correction = state_z + selected - object_z;
    sint32 signed_correction = (sint16)(correction & 0xffff);
    if (signed_correction >= 32)
        correction = 32;
    else if (signed_correction < 0)
        correction = 0;
    uint32 previous = ((uint32)delta[4] | ((uint32)delta[5] << 8));
    uint32 result = correction + previous;
    delta[4] = (uint8)result;
    delta[5] = (uint8)(result >> 8);
    return result;
}

uint32 G3Function80058680(uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058680, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    delta[0] = (uint8)0;
    delta[1] = (uint8)(0 >> 8);
    delta[2] = (uint8)0;
    delta[3] = (uint8)(0 >> 8);
    delta[4] = (uint8)0;
    delta[5] = (uint8)(0 >> 8);
    uint32 flags = game_progress.camera_motion_flags;
    uint32 game = game_progress.game_root_address;
    if ((flags & 1) != 0)
        return 1;
    sint32 turn = (sint16)game_progress.camera_trace_turn;
    if (turn < 0)
        turn = -turn;
    bool active = false;
    if (turn < 100)
    {
        uint32 mode = r_u32(game + 0x70);
        active = (mode & 15) == 2;
    }
    if (!active)
    {
        uint32 diagnostics = game_progress.camera_options;
        if ((diagnostics & 16) == 0)
            return 0;
    }
    uint32 direction = game_progress.camera_trace_direction;
    uint32 x = game_progress.camera_trace_delta[0];
    uint32 y = game_progress.camera_trace_delta[1];
    uint32 z = game_progress.camera_trace_delta[2];
    uint8 vector[6];
    vector[0] = (uint8)x;
    vector[1] = (uint8)(x >> 8);
    vector[2] = (uint8)y;
    vector[3] = (uint8)(y >> 8);
    vector[4] = (uint8)z;
    vector[5] = (uint8)(z >> 8);
    uint32 angle = (direction & 0x8000) != 0 ? uint32(1024) : uint32(0xfffffc00);
    G3VectorRotateXY(vector, angle);
    G3VectorScaleToLength(vector, 32, vector);
    x = (uint32)vector[0] | ((uint32)vector[1] << 8);
    delta[0] = (uint8)x;
    delta[1] = (uint8)(x >> 8);
    y = (uint32)vector[2] | ((uint32)vector[3] << 8);
    delta[2] = (uint8)y;
    delta[3] = (uint8)(y >> 8);
    z = (uint32)vector[4] | ((uint32)vector[5] << 8);
    delta[4] = (uint8)z;
    delta[5] = (uint8)(z >> 8);
    return z;
}

uint32 G3Function800587E0(const uint8 *position, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800587e0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    delta[0] = (uint8)0;
    delta[1] = (uint8)(0 >> 8);
    delta[2] = (uint8)0;
    delta[3] = (uint8)(0 >> 8);
    delta[4] = (uint8)0;
    delta[5] = (uint8)(0 >> 8);
    uint32 flags = game_progress.camera_motion_flags;
    uint32 radius_bits = (uint16)game_progress.camera_radius_limit;
    if ((flags & 0x200) == 0)
        return 0;
    game_progress.camera_motion_flags = flags | 0x80000;
    uint16 correction[3];
    uint8 target[6];
    G3CalculateCameraTargetPosition(target);
    uint32 target_x = ((uint32)target[0] | ((uint32)target[1] << 8));
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    uint32 target_y = ((uint32)target[2] | ((uint32)target[3] << 8));
    uint32 difference_x = target_x - position_x;
    correction[0] = (uint16)difference_x;
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    uint32 difference_y = target_y - position_y;
    uint32 target_z = ((uint32)target[4] | ((uint32)target[5] << 8));
    correction[1] = (uint16)difference_y;
    uint32 position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 difference_z = target_z - position_z;
    correction[2] = (uint16)difference_z;
    bool position_finished = false;
    if (((difference_x | difference_y | difference_z) & 0xffff) != 0)
    {
        sint32 x = (sint16)correction[0];
        uint32 square_x = (uint32)(x * x);
        sint32 y = (sint16)correction[1];
        uint32 square_y = (uint32)(y * y);
        sint32 z = (sint16)correction[2];
        uint32 square_z = (uint32)(z * z);
        sint32 radius = (sint16)(radius_bits & 0xffff);
        sint32 square_radius = radius * radius;
        uint32 square_sum = square_x + square_y + square_z;
        if (square_radius < (sint32)square_sum)
            G3VectorScaleToLength((uint8 *)correction, (uint32)radius, (const uint8 *)correction);
        else
        {
            uint32 game = game_progress.game_root_address;
            uint32 controlled = r_u32(game + 0x4c);
            uint32 angle = r_u16(controlled + 0x18);
            position_finished = true;
            game_progress.camera_motion_heading = (uint16)(angle);
        }
        uint32 x_out = correction[0];
        delta[0] = (uint8)x_out;
        delta[1] = (uint8)(x_out >> 8);
        uint32 y_out = correction[1];
        delta[2] = (uint8)y_out;
        delta[3] = (uint8)(y_out >> 8);
        uint32 z_out = correction[2];
        delta[4] = (uint8)z_out;
        delta[5] = (uint8)(z_out >> 8);
    }
    else
        position_finished = true;
    uint32 result = ((uint32)game_progress.camera_target_offset[0] | ((uint32)game_progress.camera_target_offset[1] << 16));
    bool offset_active = result != 0;
    if (!offset_active)
    {
        result = (uint32)(sint32)(sint16)game_progress.camera_target_offset[2];
        offset_active = result != 0;
    }
    bool offset_finished = false;
    if (offset_active)
    {
        sint32 x = (sint16)game_progress.camera_target_offset[0];
        uint32 square_x = (uint32)(x * x);
        sint32 y = (sint16)game_progress.camera_target_offset[1];
        uint32 square_y = (uint32)(y * y);
        sint32 z = (sint16)game_progress.camera_target_offset[2];
        uint32 square_z = (uint32)(z * z);
        uint32 limit_bits = r_u16(0x8009edd4);
        uint32 square_sum = square_x + square_y + square_z;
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
        sint32 limit = (sint16)(limit_bits & 0xffff);
        uint32 current_radius = (uint32)(sint32)(sint16)game_progress.camera_target_offset[3];
        uint32 change = G3Function80064680((uint32)(sint32)(sint16)(distance & 0xffff), current_radius, (uint32)limit);
        uint32 previous_radius = game_progress.camera_target_offset[3];
        sint32 increment = (sint16)(change & 0xffff);
        uint32 updated = previous_radius + (uint32)increment;
        game_progress.camera_target_offset[3] = (uint16)(updated);
        sint32 selected = -limit;
        sint32 signed_updated = (sint16)(updated & 0xffff);
        if (selected < signed_updated)
            selected = signed_updated;
        if (selected >= limit)
            selected = limit;
        game_progress.camera_target_offset[3] = (uint16)((uint32)selected);
        sint32 half_limit = (limit + (limit < 0 ? 1 : 0)) >> 1;
        if (increment == 0 && half_limit >= (sint16)((uint32)selected & 0xffff))
        {
            offset_finished = true;
            game_progress.camera_target_offset[0] = (uint16)(0);
            game_progress.camera_target_offset[1] = (uint16)(0);
            game_progress.camera_target_offset[2] = (uint16)(0);
            game_progress.camera_target_offset[3] = (uint16)(0);
            result = 0;
        }
        else
        {
            sint32 signed_radius = (sint16)game_progress.camera_target_offset[3];
            uint32 unsigned_radius = game_progress.camera_target_offset[3];
            if (signed_radius != 0)
            {
                uint32 negative_radius = uint32(0) - unsigned_radius;
                uint32 length = (uint32)(sint32)(sint16)(negative_radius & 0xffff);
                G3VectorScaleToLength((uint8 *)correction, length, (const uint8 *)game_progress.camera_target_offset);
            }
            uint32 offset_x = game_progress.camera_target_offset[0];
            uint32 correction_x = correction[0];
            game_progress.camera_target_offset[0] = (uint16)(offset_x - correction_x);
            uint32 offset_y = game_progress.camera_target_offset[1];
            uint32 correction_y = correction[1];
            uint32 offset_z = game_progress.camera_target_offset[2];
            uint32 correction_z = correction[2];
            result = offset_y - correction_y;
            game_progress.camera_target_offset[1] = (uint16)(result);
            game_progress.camera_target_offset[2] = (uint16)(offset_z - correction_z);
        }
    }
    else
        offset_finished = true;
    if (position_finished && offset_finished)
    {
        uint32 current_flags = game_progress.camera_motion_flags;
        result = current_flags & 0xfffffdff;
        game_progress.camera_motion_flags = result;
    }
    return result;
}



uint32 G3Function80064680(uint32 target, uint32 current, uint32 limit)
{
    FUNCTION_MARKER(0x80064680, "SLUS_008.06");
    sint32 signed_target = (sint16)(target & 0xffff);
    sint32 signed_current = (sint16)(current & 0xffff);
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 first = G3Function80064638((uint32)signed_target, (uint32)signed_current, (uint32)signed_limit, 0);
    sint32 increment = -signed_limit;
    if ((first & 0xff) != 0 ? signed_target < 0 : signed_current < 0)
        increment = signed_limit;
    uint32 second = G3Function80064638((uint32)signed_target, (uint32)signed_current, (uint32)signed_limit, (uint32)increment);
    sint32 result = increment;
    if ((second & 0xff) == 0)
    {
        sint32 cancellation = -(signed_target + signed_current);
        if (cancellation < signed_limit && signed_target < signed_limit)
            result = cancellation;
        else
            result = (sint32)G3Function8006459C((uint32)signed_target, (uint32)signed_current, (uint32)signed_limit);
    }
    if (result < -32767)
        result = -32767;
    if (result > 32767)
        result = 32767;
    return (uint32)result;
}

uint32 G3Function80064638(uint32 target, uint32 current, uint32 limit, uint32 increment)
{
    FUNCTION_MARKER(0x80064638, "SLUS_008.06");
    uint32 next_current = current + increment;
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 result = G3Function8006459C(target + next_current, next_current, (uint32)signed_limit);
    if ((sint32)result < 0)
        result = uint32(0) - result;
    return signed_limit >= (sint32)result ? 1 : 0;
}

uint32 G3Function8006459C(uint32 target, uint32 current, uint32 limit)
{
    FUNCTION_MARKER(0x8006459c, "SLUS_008.06");
    if (current == 0)
        return 0;
    bool same_sign = ((sint32)target < 0) == ((sint32)current < 0);
    uint32 denominator = (target << 1) - current;
    if (same_sign || denominator == 0)
    {
        sint32 edge = (sint16)(limit & 0xffff);
        uint32 amount = (uint32)(edge + 1);
        return (sint32)current < 0 ? amount : uint32(0) - amount;
    }
    uint32 square = current * current;
    return (uint32)((sint32)square / (sint32)denominator);
}





uint32 G3Function80059624(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059624, "SLUS_008.06");
    uint32 mode = game_progress.camera_tracking_mode;
    uint32 frame = guest_stack - 0x18;
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    uint32 flags = game_progress.camera_motion_flags;
    uint32 game = game_progress.game_root_address;
    if ((flags & 0x400) != 0)
        return 0x400;
    uint32 controlled = player_lifecycle.object_address;
    uint32 movement = r_u32(controlled + 0x150);
    if (movement == 1)
        return 1;
    uint32 game_flags = r_u32(game + 0x70);
    if ((game_flags & 0x400) == 0)
        game_progress.camera_input_hold_timer = (uint32)(0);
    else
    {
        uint32 counter = game_progress.camera_input_hold_timer;
        if (counter == 0)
        {
            uint32 angle = game_progress.camera_motion_radius;
            game_progress.camera_motion_radius_previous = (uint32)(angle);
        }
        uint32 input_flags = game_progress.camera_control_flags;
        uint32 incremented = counter + 1;
        game_progress.camera_input_hold_timer = (uint32)(incremented);
        if ((input_flags & 0x100) == 0 && (sint32)incremented >= 10)
        {
            uint32 current_mode = game_progress.camera_tracking_mode;
            mode = current_mode != 1 ? 1 : 0;
        }
    }
    if (mode == 1)
        return G3Function80059740(position, state, delta, 4096, frame);
    if (mode == 0 || mode == 3)
        return G3Function80059AF8(position, state, delta, frame);
    return 3;
}

uint32 G3Function80059AF8(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059af8, "SLUS_008.06");
    return G3Function800599E0(position, state, delta, guest_stack - 0x18);
}

uint32 G3Function80059200(const uint8 *position, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059200, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    G3Function80058D50(position, state, frame);
    uint16 relative[3];
    uint32 state_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    relative[0] = (uint16)(state_x - position_x);
    uint32 state_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    relative[1] = (uint16)(state_y - position_y);
    uint32 state_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    relative[2] = (uint16)(state_z - position_z);
    G3Function80058BA4((const uint8 *)relative, position, state, frame);
    uint32 controlled = player_lifecycle.object_address;
    uint32 movement = G3Function80078834(controlled, frame);
    uint32 selection = 0;
    uint32 active = game_progress.camera_target_moving;
    uint32 flags;
    if (active == 0)
        flags = game_progress.camera_motion_flags;
    else
    {
        flags = game_progress.camera_motion_flags;
        if ((flags & 6) == 0 && (movement & 0xffff) != 0)
        {
            selection = (flags & 0x800) == 0 ? 1 : 0;
            flags = game_progress.camera_motion_flags;
        }
    }
    if ((flags & 0x4000) != 0)
        selection = 2;
    if ((flags & 2) == 0)
    {
        uint32 current_active = game_progress.camera_target_moving;
        if (current_active != 0 && (flags & 1) != 0)
            game_progress.camera_motion_flags = flags & 0xfffffffe;
    }
    uint32 state_height = ((uint32)state[16] | ((uint32)state[17] << 8));
    uint32 tilt_height = (uint16)game_progress.camera_motion_height;
    uint32 offset = (uint16)game_progress.camera_height_offset;
    position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 difference = state_height + tilt_height + offset - position_z;
    uint32 limit_bits = r_u16((movement & 0xffff) != 0 ? 0x8009edc8 : 0x8009edc4);
    if ((difference & 0xffff) != 0 && selection != 0)
    {
        uint32 previous = (uint16)game_progress.camera_vertical_speed;
        uint32 increment = (uint16)game_progress.camera_limits[0];
        uint32 updated = previous + increment;
        game_progress.camera_vertical_speed = (uint16)(updated);
        sint32 signed_updated = (sint16)(updated & 0xffff);
        sint32 signed_limit = (sint16)(limit_bits & 0xffff);
        uint32 selected = limit_bits;
        if (signed_updated > 0 ? signed_updated < signed_limit : signed_limit > 0)
        {
            sint32 current_speed = (sint16)game_progress.camera_vertical_speed;
            selected = current_speed < 0 ? 0 : (uint32)current_speed;
        }
        game_progress.camera_vertical_speed = (uint16)(selected);
    }
    else
    {
        uint32 previous = (uint16)game_progress.camera_vertical_speed;
        sint32 increment = (sint32)game_progress.camera_limits[0];
        sint32 reduced = (sint32)(previous << 16) >> 17;
        game_progress.camera_vertical_speed = (uint16)((uint32)reduced);
        if (reduced < increment)
            game_progress.camera_vertical_speed = (uint16)(0);
    }
    sint32 absolute_difference = (sint16)(difference & 0xffff);
    sint32 speed = (sint16)game_progress.camera_vertical_speed;
    if (absolute_difference < 0)
        absolute_difference = -absolute_difference;
    if (absolute_difference < speed && (movement & 0xffff) != 0)
    {
        uint32 current_flags = game_progress.camera_motion_flags;
        game_progress.camera_motion_flags = current_flags & 0xffffbfff;
    }
    if (selection != 0)
    {
        delta[4] = (uint8)(difference);
        delta[5] = (uint8)((difference) >> 8);
        sint32 current_speed = (sint16)game_progress.camera_vertical_speed;
        if (current_speed != 0)
        {
            sint32 selected = -current_speed;
            sint32 signed_difference = (sint16)(difference & 0xffff);
            if (selected < signed_difference)
                selected = signed_difference;
            if (selected >= current_speed)
                selected = current_speed;
            delta[4] = (uint8)((uint32)selected);
            delta[5] = (uint8)(((uint32)selected) >> 8);
        }
        uint32 current_flags = game_progress.camera_motion_flags;
        game_progress.camera_motion_flags = current_flags | 0x80000;
    }
    G3Function80058ED0(frame);
    uint32 result = (uint32)(sint32)(sint16)(movement & 0xffff);
    game_progress.camera_previous_movement = (uint32)(result);
    return result;
}
