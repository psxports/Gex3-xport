#include "psx.h"
#include "xport.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "controller_input.h"
#include "script_suspension.h"

#include "archive_directory.h"
#include "archive_queue.h"
#include "voice_stream.h"

#include <string.h>

void G3Function80028F78(void)
{
    FUNCTION_MARKER(0x80028f78, "SLUS_008.06");
    game_progress.controller_auxiliary = 0;
}

void G3Function80081010(void)
{
    FUNCTION_MARKER(0x80081010, "SLUS_008.06");
    controller_vibration.enabled = 0;
}

void G3Function8004D8B0(uint32 camera, uint32 value)
{
    FUNCTION_MARKER(0x8004d8b0, "SLUS_008.06");
    w_u32(camera + 0x88, value);
}

uint32 G3Function8004DF4C(uint32 enabled, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8004df4c, "SLUS_008.06");
    game_progress.camera_bypass = enabled;
    return incoming_v0;
}

uint32 G3Function800151AC(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800151ac, "SLUS_008.06");
    script_suspension.ClearAuxiliaryVariables();
    return 0;
}

























bool G3LevelPathFits(size_t root_length, size_t level_length)
{
    return root_length <= 63 && level_length <= 31 && level_length * 2 <= 63 - root_length;
}

static void G3SetLevelArchiveNames(const uint8 *root, const uint8 *level)
{
    uint8 *destination = game_progress.level_archive_base;
    const char prefix[] = "\\g3\\level\\";
    uint32 position = 0;
    while (prefix[position] != 0)
    {
        destination[position] = (uint8)prefix[position];
        ++position;
    }
    for (uint32 index = 0; root[index] != 0; ++index)
        destination[position++] = root[index];
    destination[position++] = '\\';
    for (uint32 index = 0; level[index] != 0; ++index)
        destination[position++] = level[index];
    destination[position++] = '\\';
    for (uint32 index = 0; level[index] != 0; ++index)
        destination[position++] = level[index];
    destination[position] = 0;
    uint8 *outputs[] = {game_progress.level_drm, game_progress.level_vrm, game_progress.level_bin, game_progress.level_dat};
    const char *suffixes[] = {".drm", ".vrm", ".bin", ".dat"};
    for (uint32 item = 0; item < 4; ++item)
    {
        for (uint32 index = 0; index < position; ++index)
            outputs[item][index] = destination[index];
        for (uint32 index = 0; index < 5; ++index)
            outputs[item][position + index] = (uint8)suffixes[item][index];
    }
}

uint32 G3LoadLevel80027348(const uint8 *root, const uint8 *level_name, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027348, "SLUS_008.06");
    uint32 frame = guest_stack - 0xa0;
    if (!G3LevelPathFits(strlen((const char *)root), strlen((const char *)level_name)))
        return 0xffffffff;
    G3SetLevelArchiveNames(root, level_name);
    uint32 result = G3FindLevelIndexNative(level_name);
    return (uint32)((sint32)(result << 16) >> 16);
}

void G3Function80081C58(void)
{
    FUNCTION_MARKER(0x80081c58, "SLUS_008.06");
    PadSetAct(0, controller_vibration.motor_output[0], 2);
}



uint32 G3Function8003F088(uint32 handle)
{
    FUNCTION_MARKER(0x8003f088, "SLUS_008.06");
    return audio_state.IsHandlePlaying(handle) & 0xffff;
}

uint32 G3Function8003F0A8(uint32 handle)
{
    FUNCTION_MARKER(0x8003f0a8, "SLUS_008.06");
    return audio_state.mixer_storage.commands.FindHandle(handle) & 0xffff;
}

uint32 G3Function8003F0C8(uint32 sound)
{
    FUNCTION_MARKER(0x8003f0c8, "SLUS_008.06");
    return audio_state.IsSoundPlaying(sound & 0xffff, 0) & 0xffff;
}

uint32 G3Function8003F0E8(uint32 sound, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x8003f0e8, "SLUS_008.06");
    return audio_state.mixer_storage.commands.FindSound(sound & 0xffff, third_glyph) & 0xffff;
}

uint32 G3Function8003F22C(uint32 handle, uint32 volume, uint32 pan, uint32 pitch)
{
    FUNCTION_MARKER(0x8003f22c, "SLUS_008.06");
    if (handle == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    if (game_progress.sound.active == 0)
        return 0;
    if (game_progress.sound.enabled_a == 0)
        return 0;
    uint32 signed_pitch = (uint32)((sint32)(pitch << 16) >> 16);
    return audio_state.EnqueueSoundParameters(handle, volume & 0xffff, pan & 0xffff, signed_pitch);
}







uint32 G3Function800361FC(uint32 instance, uint32 distance)
{
    FUNCTION_MARKER(0x800361fc, "SLUS_008.06");
    uint32 angle = (uint32)r_s16(instance + 0x64) + 0xc00;
    uint32 cosine = G3Function8005B470(angle);
    uint32 product = cosine * distance;
    uint32 x = r_u16(instance + 0x58);
    uint32 delta = (uint32)((sint32)product >> 12);
    w_u16(instance + 0x58, x + delta);
    uint32 sine = G3Function8005B590(angle);
    product = sine * distance;
    uint32 y = r_u16(instance + 0x5a);
    delta = (uint32)((sint32)product >> 12);
    uint32 result = y + delta;
    w_u16(instance + 0x5a, result);
    return result;
}

uint32 G3Function80036278(const uint8 *direction, uint8 *output, uint32 scale, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036278, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 y = (uint32)(sint16)ReadLe16(direction + 2);
    uint32 x = (uint32)(sint16)ReadLe16(direction);
    uint32 angle = G3Atan2(y, x) - 0x400;
    angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 cosine = G3Function8005B470(angle);
    uint8 rotation_axis[6];
    WriteLe16(rotation_axis, (uint16)cosine);
    uint32 sine = G3Function8005B590(angle);
    WriteLe16(rotation_axis + 2, (uint16)sine);
    WriteLe16(rotation_axis + 4, 0);
    MATRIX local_matrix;
    memcpy(&local_matrix, psx_addr(frame + 0x10, 20), 20);
    uint32 component = ReadLe16(direction);
    WriteLe16((uint8 *)&local_matrix + 4, (uint16)component);
    component = ReadLe16(direction + 2);
    WriteLe16((uint8 *)&local_matrix + 10, (uint16)component);
    component = ReadLe16(direction + 4);
    WriteLe16((uint8 *)&local_matrix + 16, (uint16)component);
    G3Function8002F630(rotation_axis, (uint8 *)&local_matrix, 0xfffffc00, frame);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        component = (uint32)(sint16)ReadLe16((const uint8 *)&local_matrix + 4 + axis * 6);
        uint32 product = scale * component;
        uint32 z = (uint32)(sint16)ReadLe16(direction + 4);
        uint32 factor = 0x1000 - z;
        uint32 first = (uint32)((sint32)product >> 12);
        product = first * factor;
        result = (uint32)((sint32)product >> 12);
        WriteLe16(output + axis * 2, (uint16)result);
    }
    return result;
}

void G3Function8002F630(const uint8 *axis, uint8 *matrix, uint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002f630, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    angle = (uint32)((sint32)(angle << 16) >> 16);
    if (angle == 0)
        return;
    uint32 y = (uint32)(sint16)ReadLe16(axis + 2);
    uint32 y_square = y * y;
    uint32 z = (uint32)(sint16)ReadLe16(axis + 4);
    uint32 squares = y_square + z * z + 0x800;
    uint32 length = G3SquareRoot12((uint32)((sint32)squares >> 12));
    y = (uint32)(sint16)ReadLe16(axis + 2);
    z = (uint32)(sint16)ReadLe16(axis + 4);
    uint32 first = G3AngleFromXY(y, z);
    SVECTOR rotation;
    MATRIX basis;
    MATRIX inverse_basis;
    WriteLe16((uint8 *)&rotation, (uint16)(0u - first));
    uint32 x = (uint32)(sint16)ReadLe16(axis);
    uint32 second = G3AngleFromXY(x, length);
    WriteLe16((uint8 *)&rotation + 2, (uint16)second);
    WriteLe16((uint8 *)&rotation + 4, 0);
    WriteLe16((uint8 *)&basis + 18, r_u16(frame + 0x2a));
    BuildRotationMatrix((const uint8 *)&rotation, (uint8 *)&basis);
    TransposeMatrix(&basis, &inverse_basis);
    WriteLe16((uint8 *)&inverse_basis + 18, r_u16(frame + 0x4a));
    MulMatrix2(&inverse_basis, (MATRIX *)matrix);
    RotateMatrixRowsZ(angle, matrix);
    MulMatrix2(&basis, (MATRIX *)matrix);
}

uint32 G3Function80038AA8(uint32 angle_address, uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x80038aa8, "SLUS_008.06");
    uint32 current = (uint32)r_s16(angle_address);
    uint32 requested = (uint32)((sint32)(target << 16) >> 16);
    uint32 difference = G3Function80038B48(current, requested);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_step = (sint32)(step << 16) >> 16;
    uint32 result = 0;
    if (signed_difference < -signed_step)
        current -= step;
    else if (signed_step < signed_difference)
        current += step;
    else
    {
        current = target;
        result = 1;
    }
    w_u16(angle_address, current & 0xfff);
    return result;
}

uint32 G3Function80036738(uint32 instance, uint32 target, uint32 distance, uint32 turn, uint32 aligned_output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036738, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 target_x = (uint32)r_s16(target);
    uint32 instance_x = (uint32)r_s16(instance + 0x58);
    uint32 target_y = (uint32)r_s16(target + 2);
    uint32 instance_y = (uint32)r_s16(instance + 0x5a);
    uint32 dx = target_x - instance_x;
    uint32 dy = target_y - instance_y;
    if ((dx | dy) == 0)
    {
        if (aligned_output != 0)
            w_u32(aligned_output, 1);
        return 1;
    }
    uint32 previous = r_u16(instance + 0x64) - 0x400;
    uint32 angle = G3AngleFromXY(dy, dx);
    previous = (uint32)((sint32)(previous << 16) >> 16);
    uint32 signed_angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 difference = G3Function80038B48(previous, signed_angle);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_turn = (sint32)(turn << 16) >> 16;
    if (signed_difference < -signed_turn)
    {
        uint32 current = r_u16(instance + 0x64);
        w_u16(instance + 0x64, current - turn);
    }
    else if (signed_turn < signed_difference)
    {
        uint32 current = r_u16(instance + 0x64);
        w_u16(instance + 0x64, current + turn);
    }
    else
    {
        w_u16(instance + 0x64, angle + 0x400);
        if (aligned_output != 0)
            w_u32(aligned_output, 1);
        uint32 squares = dx * dx + dy * dy;
        distance = (uint32)((sint32)(distance << 16) >> 16);
        uint32 radius_square = distance * distance;
        if ((sint32)radius_square >= (sint32)squares)
        {
            uint32 x = r_u16(target);
            w_u16(instance + 0x58, x);
            uint32 y = r_u16(target + 2);
            w_u16(instance + 0x5a, y);
            return 1;
        }
        uint32 cosine = G3Function8005B470(signed_angle);
        uint32 product = distance * cosine;
        uint32 x = r_u16(instance + 0x58);
        uint32 delta = (uint32)((sint32)product >> 12);
        w_u16(instance + 0x58, x + delta);
        uint32 sine = G3Function8005B590(signed_angle);
        product = distance * sine;
        uint32 y = r_u16(instance + 0x5a);
        delta = (uint32)((sint32)product >> 12);
        w_u16(instance + 0x5a, y + delta);
        return 0;
    }
    if (aligned_output != 0)
        w_u32(aligned_output, 0);
    return 0;
}

uint32 G3Function8003639C(uint32 instance, uint32 turn, uint32 speed, const uint8 *target, uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003639c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 result = 2;
    if (speed == 0)
        return result;
    uint32 instance_x = (uint32)r_s16(instance + 0x58);
    uint32 target_x = (uint32)(sint16)ReadLe16(target);
    uint32 instance_y = (uint32)r_s16(instance + 0x5a);
    uint32 target_y = (uint32)(sint16)ReadLe16(target + 2);
    uint32 original_speed = r_u16(speed);
    uint32 dx = instance_x - target_x;
    uint32 dy = instance_y - target_y;
    uint32 instance_z = (uint32)r_s16(instance + 0x5c);
    uint32 target_z = (uint32)(sint16)ReadLe16(target + 4);
    uint32 dz = instance_z - target_z;
    uint32 angle = G3AngleFromXY(dy, dx);
    uint32 desired = angle + 0xc00;
    uint32 signed_turn = (uint32)((sint32)(turn << 16) >> 16);
    G3Function80038AA8(instance + 0x64, (angle + 0x2c00) & 0xfff, signed_turn);
    uint32 desired_low = desired & 0xffff;
    uint32 normalized = ((uint32)((sint32)(desired << 16) >> 16) + 0x2000) & 0xfff;
    uint32 current = (uint32)r_s16(instance + 0x64);
    sint32 difference = (sint32)(normalized - ((current + 0x2000) & 0xfff));
    if (difference < 0)
        difference = -difference;
    sint32 half_turn = (sint32)(turn + (turn >> 31)) >> 1;
    if (half_turn >= difference)
        result = 0x42;
    bool reached = false;
    bool check_progress = false;
    uint32 previous_distance = 0;
    if ((flags & 0x40) != 0)
    {
        if ((result & 0x40) != 0)
        {
            uint32 radius;
            if ((flags & 0x80) != 0)
            {
                sint32 current_speed = r_s16(speed);
                sint32 maximum = r_s16(speed + 4);
                uint32 unsigned_speed = r_u16(speed);
                if (current_speed < maximum)
                {
                    w_u16(speed, unsigned_speed << 1);
                    maximum = r_s16(speed + 4);
                    sint32 doubled = (sint32)(unsigned_speed << 17) >> 16;
                    uint32 unsigned_maximum = r_u16(speed + 4);
                    if (maximum < doubled)
                        w_u16(speed, unsigned_maximum);
                }
                radius = (uint32)r_s16(speed);
            }
            else
                radius = (uint32)((sint32)(original_speed << 16) >> 16);
            uint32 squares = dx * dx + dy * dy + dz * dz;
            reached = (sint32)(radius * radius) >= (sint32)squares;
        }
        else
        {
            check_progress = true;
            previous_distance = dx * dx + dy * dy + dz * dz;
        }
    }
    if (reached)
    {
        w_u16(instance + 0x64, desired_low);
        uint32 x = ReadLe16(target);
        w_u16(instance + 0x58, x);
        uint32 y = ReadLe16(target + 2);
        result |= 8;
        w_u16(instance + 0x5a, y);
    }
    else
        G3Function800361FC(instance, (uint32)((sint32)(original_speed << 16) >> 16));
    if (check_progress)
    {
        instance_x = (uint32)r_s16(instance + 0x58);
        target_x = (uint32)(sint16)ReadLe16(target);
        dx = instance_x - target_x;
        instance_y = (uint32)r_s16(instance + 0x5a);
        target_y = (uint32)(sint16)ReadLe16(target + 2);
        dy = instance_y - target_y;
        uint32 next_distance = dx * dx + dy * dy + dz * dz;
        if (next_distance >= previous_distance)
        {
            uint32 backwards = 0 - (uint32)((sint32)(original_speed << 16) >> 16);
            backwards = (uint32)((sint32)(backwards + (backwards >> 31)) >> 1);
            G3Function800361FC(instance, backwards);
            G3Function80038AA8(instance + 0x64, (desired_low + 0x2000) & 0xfff, signed_turn);
            result |= 0x10;
            if ((flags & 0x80) != 0)
            {
                uint32 value = r_u16(speed);
                sint32 signed_value = (sint32)(value << 16) >> 16;
                sint32 half = (signed_value + (sint32)(value >> 15)) >> 1;
                sint32 minimum = r_s16(speed + 2);
                w_u16(speed, (uint32)half);
                uint32 unsigned_minimum = r_u16(speed + 2);
                if (half < minimum)
                    w_u16(speed, unsigned_minimum);
            }
        }
    }
    return result;
}

uint32 G3Function80036988(uint32 instance, uint32 target, uint32 distance, uint32 turn, uint32 threshold, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036988, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 target_x = r_u16(target);
    uint32 instance_x = r_u16(instance + 0x58);
    uint32 dx = target_x - instance_x;
    uint32 target_y = r_u16(target + 2);
    uint32 instance_y = r_u16(instance + 0x5a);
    uint32 dy = target_y - instance_y;
    uint32 target_z = r_u16(target + 4);
    uint32 instance_z = r_u16(instance + 0x5c);
    uint32 dz = target_z - instance_z;
    if (((dx | dy) << 16) == 0)
        return 1;
    dx = (uint32)((sint32)(dx << 16) >> 16);
    dy = (uint32)((sint32)(dy << 16) >> 16);
    dz = (uint32)((sint32)(dz << 16) >> 16);
    uint32 squares = dx * dx + dy * dy + dz * dz;
    uint32 previous = r_u16(instance + 0x64) - 0x400;
    uint32 angle = G3AngleFromXY(dy, dx);
    previous = (uint32)((sint32)(previous << 16) >> 16);
    uint32 signed_angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 difference = G3Function80038B48(previous, signed_angle);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_turn = (sint32)(turn << 16) >> 16;
    bool aligned = false;
    if (signed_difference < -signed_turn)
    {
        uint32 current = r_u16(instance + 0x64);
        w_u16(instance + 0x64, current - turn);
    }
    else if (signed_turn < signed_difference)
    {
        uint32 current = r_u16(instance + 0x64);
        w_u16(instance + 0x64, current + turn);
    }
    else
    {
        uint32 signed_distance = (uint32)((sint32)(distance << 16) >> 16);
        uint32 radius_square = signed_distance * signed_distance;
        w_u16(instance + 0x64, angle + 0x400);
        aligned = true;
        if ((sint32)radius_square >= (sint32)squares)
        {
            uint32 high_address = target + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low_lane = target & 3;
            uint32 low = r_masked_u32(target & 0xfffffffc, (15 << low_lane) & 15);
            uint32 word = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
            uint32 z = (uint32)r_s16(target + 4);
            uint32 destination = instance + 0x58;
            high_address = destination + 3;
            high_lane = high_address & 3;
            w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            low_lane = destination & 3;
            w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15 << low_lane) & 15);
            w_u16(instance + 0x5c, z);
            return 1;
        }
    }
    if (!aligned && (sint32)threshold >= (sint32)squares)
        return 0;
    uint32 current_angle = (uint32)r_s16(instance + 0x64);
    uint32 sine = G3Function8005B590(current_angle);
    distance = (uint32)((sint32)(distance << 16) >> 16);
    uint32 product = distance * sine;
    current_angle = (uint32)r_s16(instance + 0x64);
    uint32 x = r_u16(instance + 0x58);
    uint32 delta = (uint32)((sint32)product >> 12);
    w_u16(instance + 0x58, x + delta);
    uint32 cosine = G3Function8005B470(current_angle);
    product = distance * cosine;
    uint32 y = r_u16(instance + 0x5a);
    delta = (uint32)((sint32)product >> 12);
    w_u16(instance + 0x5a, y - delta);
    return 0;
}

uint32 G3Function80036B80(uint32 source, uint32 target, uint32 speed, uint32 gravity, uint32 minimum, uint32 maximum, uint32 vertical_output, uint32 speed_output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036b80, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 target_x = (uint32)r_s16(target);
    uint32 source_x = (uint32)r_s16(source);
    uint32 dx = target_x - source_x;
    uint32 x_square = dx * dx;
    uint32 target_y = (uint32)r_s16(target + 2);
    uint32 source_y = (uint32)r_s16(source + 2);
    uint32 dy = target_y - source_y;
    uint32 squares = x_square + dy * dy;
    uint32 length = G3FixedSquareRoot(squares, 0);
    sint32 signed_maximum = (sint32)(maximum << 16) >> 16;
    if (signed_maximum < (sint32)length)
        length = (uint32)signed_maximum;
    else
    {
        sint32 signed_minimum = (sint32)(minimum << 16) >> 16;
        if ((sint32)length < signed_minimum)
            length = (uint32)signed_minimum;
    }
    sint32 signed_speed = (sint32)(speed << 16) >> 16;
    if ((sint32)length <= 0 || signed_speed == 0)
        return 0;
    if (signed_speed < 0)
    {
        uint32 product = length * (0 - (uint32)signed_speed);
        speed = product >> 12;
    }
    if (speed_output != 0)
        w_u16(speed_output, speed);
    if (vertical_output != 0)
    {
        uint32 target_z = (uint32)r_s16(target + 4);
        uint32 source_z = (uint32)r_s16(source + 4);
        uint32 velocity = (uint32)((sint32)(speed << 16) >> 16);
        uint32 product = (target_z - source_z) * velocity;
        product *= velocity;
        uint32 signed_gravity = (uint32)((sint32)(gravity << 16) >> 16);
        uint32 gravity_term = squares * signed_gravity;
        uint32 numerator = (product << 1) - gravity_term;
        uint32 denominator = (velocity * length) << 1;
        uint32 quotient;
        if (denominator == 0)
            quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
        else
            quotient = (uint32)((sint64)(sint32)numerator / (sint64)(sint32)denominator);
        w_u16(vertical_output, quotient);
    }
    return 1;
}

uint32 G3Function80036D1C(uint32 object, uint32 upper, uint32 lower, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036d1c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 flags = r_u32(object + 0x10);
    if ((flags & 0x08000000) != 0)
        return 0x10000000;
    if ((flags & 0x10000000) == 0)
        w_u32(object + 0x10, flags | 0x08000000);
    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 source = object + 0x58;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
        uint32 word = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
        uint32 z = (uint32)r_s16(object + 0x5c);
        uint32 destination = frame + 0x40 + i * 8;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15 << low_lane) & 15);
        w_u16(destination + 4, z);
    }
    w_u32(frame + 0x34, 0x17);
    w_u32(frame + 0x24, frame + 0x40);
    w_u32(frame + 0x28, frame + 0x48);
    uint32 first_z = r_u16(frame + 0x44);
    uint32 second_z = r_u16(frame + 0x4c);
    w_u32(frame + 0x38, object);
    w_u16(frame + 0x44, first_z - lower);
    w_u16(frame + 0x4c, second_z + upper);
    flags = r_u32(object + 0x10);
    uint32 game = game_progress.game_root_address;
    w_u32(object + 0x10, flags | 0x40);
    collision_state.QueryObjectBuckets(frame + 0x10, game, frame);
    flags = r_u32(object + 0x10) & 0xffffffbf;
    w_u32(object + 0x10, flags);
    uint32 kind = r_u32(frame + 0x10);
    uint32 result = 1;
    if (kind == 1)
    {
        result = 0x1000;
        w_u16(object + 0xb4, 0);
        w_u16(object + 0xb6, 0);
        w_u16(object + 0xb8, result);
    }
    else if (kind != 0)
    {
        if (kind == 3)
        {
            uint32 face = r_u32(frame + 0x14);
            uint32 face_flags = r_u16(face + 6);
            if ((face_flags & 0x801) == 0x800)
                w_u32(object + 0x10, flags | 0x200000);
            face = r_u32(frame + 0x14);
            w_u32(object + 0xa8, face);
        }
        else
            w_u32(object + 0x10, flags & 0xffdfffff);
        uint32 component = r_u16(frame + 0x1c);
        w_u16(object + 0xb4, component);
        component = r_u16(frame + 0x1e);
        w_u16(object + 0xb6, component);
        result = r_u16(frame + 0x20);
        w_u16(object + 0xb8, result);
    }
    uint32 source = frame + 0x40;
    uint32 high_address = source + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
    uint32 low_lane = source & 3;
    uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
    uint32 word = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
    uint32 z = (uint32)r_s16(frame + 0x44);
    uint32 destination = object + 0xdc;
    high_address = destination + 3;
    high_lane = high_address & 3;
    w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
    low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15 << low_lane) & 15);
    w_u16(object + 0xe0, z);
    return result;
}

uint32 G3Function80034730(const uint8 *vertices, uint8 *output, const uint8 *model, const uint8 *transform, uint32 matrices)
{
    FUNCTION_MARKER(0x80034730, "SLUS_008.06");
    uint8 rotated_matrix[20] = {0};
    uint32 translation[3];
    sint32 count = (sint16)ReadLe16(model + 6);
    uint32 records = ReadLe32(model + 0x18);
    if (count <= 0)
        return (uint32)count;
    uint32 record = records + 0xa;
    uint32 offset = 0;
    uint32 index = 0;
    do
    {
        uint32 current_records = ReadLe32(model + 0x18);
        sint32 end_index = r_s16(current_records + offset + 0xa);
        if (end_index != -1)
        {
            const uint8 *segment_matrix = (const uint8 *)psx_addr(matrices, 32);
            uint32 start_index = (uint32)r_s16(record - 2);
            uint32 last_index = (uint32)r_s16(record);
            const uint8 *vertex = vertices + (start_index << 3);
            const uint8 *last = vertices + (last_index << 3);
            uint32 first = ReadLe32(transform);
            uint32 second = ReadLe32(transform + 4);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32(transform + 8);
            second = ReadLe32(transform + 0xc);
            uint32 third = ReadLe32(transform + 0x10);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            for (uint32 column = 0; column < 3; ++column)
            {
                first = ReadLe16(segment_matrix + column * 2);
                second = ReadLe16(segment_matrix + column * 2 + 6);
                third = ReadLe16(segment_matrix + column * 2 + 0xc);
                xport_gte_write_data(9, first);
                xport_gte_write_data(10, second);
                xport_gte_write_data(11, third);
                xport_gte_execute(0x49e012);
                first = xport_gte_read_data(9);
                second = xport_gte_read_data(10);
                third = xport_gte_read_data(11);
                WriteLe16(rotated_matrix + 0x000 + column * 2, first);
                WriteLe16(rotated_matrix + 0x006 + column * 2, second);
                WriteLe16(rotated_matrix + 0x00c + column * 2, third);
            }
            first = ReadLe32(transform + 0x14);
            second = ReadLe32(transform + 0x18);
            xport_gte_write_control(5, first);
            third = ReadLe32(transform + 0x1c);
            xport_gte_write_control(6, second);
            xport_gte_write_control(7, third);
            uint32 y = ReadLe16(segment_matrix + 0x18);
            uint32 x = ReadLe16(segment_matrix + 0x14);
            xport_gte_write_data(0, x | (y << 16));
            xport_gte_write_data(1, ReadLe32(segment_matrix + 0x1c));
            xport_gte_execute(0x480012);
            for (uint32 axis = 0; axis < 3; ++axis)
                translation[axis] = xport_gte_read_data(25 + axis);
            first = ReadLe32(rotated_matrix + 0x000);
            second = ReadLe32(rotated_matrix + 0x004);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32(rotated_matrix + 0x008);
            second = ReadLe32(rotated_matrix + 0x00c);
            third = ReadLe32(rotated_matrix + 0x010);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            first = translation[0];
            second = translation[1];
            xport_gte_write_control(5, first);
            third = translation[2];
            xport_gte_write_control(6, second);
            xport_gte_write_control(7, third);
            while (last >= vertex)
            {
                xport_gte_write_data(0, ReadLe32(vertex));
                xport_gte_write_data(1, ReadLe32(vertex + 4));
                xport_gte_execute(0x480012);
                uint32 transformed[3];
                for (uint32 axis = 0; axis < 3; ++axis)
                    transformed[axis] = xport_gte_read_data(25 + axis);
                uint32 component = transformed[0] & 0xffff;
                WriteLe16(output, component);
                component = (transformed[1] & 0xffff);
                vertex += 8;
                WriteLe16(output + 2, component);
                component = (transformed[2] & 0xffff);
                WriteLe16(output + 4, component);
                output += 8;
            }
        }
        record += 0x18;
        matrices += 0x20;
        count = (sint16)ReadLe16(model + 6);
        ++index;
        offset += 0x18;
    } while ((sint32)index < count);
    return 0;
}

uint32 G3Function8003499C(const uint8 *vertices, const uint8 *model, const uint8 *transform, uint32 matrices)
{
    FUNCTION_MARKER(0x8003499c, "SLUS_008.06");
    uint8 rotated_matrix[20] = {0};
    uint8 *output = game_progress.level_allocations.normal_buffer;
    sint32 count = (sint16)ReadLe16(model + 6);
    uint32 records = ReadLe32(model + 0x18);
    if (count <= 0)
        return (uint32)count;
    uint32 record = records + 0xa;
    uint32 offset = 0;
    uint32 index = 0;
    do
    {
        uint32 current_records = ReadLe32(model + 0x18);
        sint32 end_index = r_s16(current_records + offset + 0xa);
        if (end_index != -1)
        {
            const uint8 *segment_matrix = (const uint8 *)psx_addr(matrices, 32);
            uint32 start_index = (uint32)r_s16(record - 2);
            uint32 last_index = (uint32)r_s16(record);
            const uint8 *vertex = vertices + (start_index << 3);
            const uint8 *last = vertices + (last_index << 3);
            uint32 first = ReadLe32(transform);
            uint32 second = ReadLe32(transform + 4);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32(transform + 8);
            second = ReadLe32(transform + 0xc);
            uint32 third = ReadLe32(transform + 0x10);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            for (uint32 column = 0; column < 3; ++column)
            {
                first = ReadLe16(segment_matrix + column * 2);
                second = ReadLe16(segment_matrix + column * 2 + 6);
                third = ReadLe16(segment_matrix + column * 2 + 0xc);
                xport_gte_write_data(9, first);
                xport_gte_write_data(10, second);
                xport_gte_write_data(11, third);
                xport_gte_execute(0x49e012);
                first = xport_gte_read_data(9);
                second = xport_gte_read_data(10);
                third = xport_gte_read_data(11);
                WriteLe16(rotated_matrix + 0x000 + column * 2, first);
                WriteLe16(rotated_matrix + 0x006 + column * 2, second);
                WriteLe16(rotated_matrix + 0x00c + column * 2, third);
            }
            first = ReadLe32(transform + 0x14);
            second = ReadLe32(transform + 0x18);
            xport_gte_write_control(5, first);
            third = ReadLe32(transform + 0x1c);
            xport_gte_write_control(6, second);
            xport_gte_write_control(7, third);
            uint32 y = ReadLe16(segment_matrix + 0x18);
            uint32 x = ReadLe16(segment_matrix + 0x14);
            xport_gte_write_data(0, x | (y << 16));
            xport_gte_write_data(1, ReadLe32(segment_matrix + 0x1c));
            xport_gte_execute(0x480012);
            for (uint32 axis = 0; axis < 3; ++axis)
                w_u32(0x1f800014 + axis * 4, xport_gte_read_data(25 + axis));
            first = ReadLe32(rotated_matrix + 0x000);
            second = ReadLe32(rotated_matrix + 0x004);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            first = ReadLe32(rotated_matrix + 0x008);
            second = ReadLe32(rotated_matrix + 0x00c);
            third = ReadLe32(rotated_matrix + 0x010);
            xport_gte_write_control(2, first);
            xport_gte_write_control(3, second);
            xport_gte_write_control(4, third);
            while (last >= vertex)
            {
                uint32 normal = ReadLe16(vertex + 6);
                uint32 normal_address = 0x80098838 + normal * 8;
                xport_gte_write_data(0, normal < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal]) : r_u32(normal_address));
                xport_gte_write_data(1, normal < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal] + 4) : r_u32(normal_address + 4));
                xport_gte_execute(0x486012);
                for (uint32 axis = 0; axis < 3; ++axis)
                    WriteLe32(output + axis * 4, xport_gte_read_data(25 + axis));
                vertex += 8;
                output += 12;
            }
        }
        record += 0x18;
        matrices += 0x20;
        count = (sint16)ReadLe16(model + 6);
        ++index;
        offset += 0x18;
    } while ((sint32)index < count);
    return 0;
}
