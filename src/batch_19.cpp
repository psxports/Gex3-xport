#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 G3Function800551D0(uint32 object, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800551D0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    if (event == 0)
    {
        game_progress.camera_timed_mode = payload;
        uint8 delta[6];
        uint32 coordinate = r_u16(object);
        uint32 previous = game_progress.camera_position[0];
        WriteLe16(delta, coordinate - previous);
        coordinate = r_u16(object + 2);
        previous = game_progress.camera_position[1];
        uint32 owner = game_progress.camera_tracking.object_address;
        WriteLe16(delta + 2, coordinate - previous);
        coordinate = r_u16(object + 4);
        previous = game_progress.camera_position[2];
        WriteLe16(delta + 4, coordinate - previous);
        G3Function80054DB8((const uint8 *)psx_addr(object, 6), (const uint8 *)psx_addr(object + 0x10, 8), (const uint8 *)game_progress.camera_tracking.position, (const uint8 *)psx_addr(owner + 0x60, 8), delta, frame);
        return 1;
    }
    if (event == 1)
    {
        uint8 pose[20];
        WriteLe16(pose + 18, r_u16(frame + 0x3a));
        uint32 completed = G3Function80055170(pose, pose + 12, 40, payload, frame) & 0xff;
        uint32 distance = (uint32)(sint16)game_progress.camera_base_distance;
        w_u32(frame + 0x3c, distance);
        game_progress.ApplyCameraPose(object, pose);
        uint32 game = game_progress.game_root_address;
        if ((game_progress.system_flags & 0x800) != 0)
        {
            for (uint32 point = 0; point < 2; ++point)
            {
                uint32 state = game_progress.camera_timed_workspace_address;
                uint32 source = state + (point == 0 ? 0x20 : 0x12);
                uint32 high_address = source + 3;
                uint32 high_lane = high_address & 3;
                uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                uint32 low_lane = source & 3;
                uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
                uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
                uint32 z = (uint32)r_s16(source + 4);
                high_address = frame + 0x4b;
                high_lane = high_address & 3;
                w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                uint32 destination = frame + 0x48;
                low_lane = destination & 3;
                w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15u << low_lane) & 15);
                w_u16(frame + 0x4c, z);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 y = (uint32)r_s16(frame + 0x4a);
                    uint32 x = (uint32)r_s16(frame + 0x48);
                    w_u32(frame + 0x10, y);
                    z = (uint32)r_s16(frame + 0x4c);
                    w_u32(frame + 0x14, z);
                    uint32 endpoint_x = x;
                    if (axis == 0)
                        endpoint_x = (uint32)(sint16)(r_u16(frame + 0x48) + 0x100);
                    w_u32(frame + 0x18, endpoint_x);
                    uint32 endpoint_y = axis == 1 ? (uint32)(sint16)(r_u16(frame + 0x4a) + 0x100) : (uint32)r_s16(frame + 0x4a);
                    w_u32(frame + 0x1c, endpoint_y);
                    uint32 endpoint_z = axis == 2 ? (uint32)(sint16)(r_u16(frame + 0x4c) + 0x100) : (uint32)r_s16(frame + 0x4c);
                    w_u32(frame + 0x20, endpoint_z);
                    G3Function800126E4(endpoint_z);
                }
            }
        }
        if (completed != 0)
        {
            uint32 mode = game_progress.camera_timed_mode;
            G3Function80013C94(object, mode, frame);
        }
        return 1;
    }
    if (event == 2)
    {
        uint32 value = game_progress.camera_timed_flag_active;
        if (value != 0)
        {
            game_progress.camera_timed_flag_active = 0;
            value = G3Function80016F24();
        }
        G3Function80055150(value);
        return 1;
    }
    if (event == 6)
    {
        G3Function80055194();
        return 1;
    }
    return 0;
}

uint32 G3Function80055194(void)
{
    FUNCTION_MARKER(0x80055194, "SLUS_008.06");
    game_progress.camera_timed_mode = 0;
    game_progress.camera_timed_flag_active = 0;
    uint32 state = game_progress.camera_timed_workspace_address;
    return G3FillMemory80086094(state, 0, 96);
}

uint32 G3Function80055150(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80055150, "SLUS_008.06");
    return G3Function8006479C(incoming_v0);
}

uint32 G3Function80055170(uint8 *position, uint8 *rotation, uint32 blend, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055170, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return G3Function80054660(position, rotation, (uint32)(sint16)blend, argument3, frame) & 0xff;
}

uint32 G3Function800126E4(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800126E4, "SLUS_008.06");
    return incoming_v0;
}

uint32 G3Function8006479C(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8006479C, "SLUS_008.06");
    return incoming_v0;
}





uint32 G3Function800547F0(const uint8 *polar, uint8 *output)
{
    FUNCTION_MARKER(0x800547F0, "SLUS_008.06");
    uint32 angle;
    uint16 component;
    memcpy(&angle, polar, sizeof(angle));
    uint32 wave = G3Function8005B470(angle - 0x400);
    memcpy(&component, polar + 4, sizeof(component));
    uint32 radius = (uint32)(sint32)(sint16)component;
    uint32 product = radius * wave;
    component = (uint16)((sint32)product >> 12);
    memcpy(output, &component, sizeof(component));
    memcpy(&angle, polar, sizeof(angle));
    wave = G3Function8005B590(angle - 0x400);
    memcpy(&component, polar + 4, sizeof(component));
    radius = (uint32)(sint32)(sint16)component;
    product = radius * wave;
    uint32 state = game_progress.camera_timed_workspace_address;
    component = (uint16)((sint32)product >> 12);
    memcpy(output + 2, &component, sizeof(component));
    memcpy(&component, polar + 6, sizeof(component));
    memcpy(output + 4, &component, sizeof(component));
    memcpy(&component, output, sizeof(component));
    uint32 coordinate = component;
    uint32 origin = r_u16(state + 0x20);
    component = (uint16)(coordinate + origin);
    memcpy(output, &component, sizeof(component));
    memcpy(&component, output + 2, sizeof(component));
    coordinate = component;
    origin = r_u16(state + 0x22);
    uint32 result = coordinate + origin;
    component = (uint16)result;
    memcpy(output + 2, &component, sizeof(component));
    return result;
}

uint32 G3Function8005489C(uint8 *direction, uint8 *current, uint8 *target)
{
    FUNCTION_MARKER(0x8005489C, "SLUS_008.06");
    uint32 magnitude;
    memcpy(&magnitude, direction, sizeof(magnitude));
    if ((sint32)magnitude < 0)
        magnitude = 0u - magnitude;
    memcpy(direction, &magnitude, sizeof(magnitude));
    uint32 target_angle;
    uint32 current_angle;
    memcpy(&target_angle, target, sizeof(target_angle));
    memcpy(&current_angle, current, sizeof(current_angle));
    if ((sint32)current_angle < (sint32)target_angle)
    {
        uint32 result = 0u - magnitude;
        if ((sint32)(target_angle - current_angle) >= 0x801)
        {
            memcpy(direction, &result, sizeof(result));
            memcpy(&result, current, sizeof(result));
            result += 0x1000;
            memcpy(current, &result, sizeof(result));
        }
        return result;
    }
    if ((sint32)(current_angle - target_angle) < 0x800)
    {
        uint32 result = 0u - magnitude;
        memcpy(direction, &result, sizeof(result));
        return result;
    }
    uint32 result = target_angle + 0x1000;
    memcpy(target, &result, sizeof(result));
    return result;
}

uint32 G3Function80054918(uint32 angle, uint8 *radius, uint8 *height)
{
    FUNCTION_MARKER(0x80054918, "SLUS_008.06");
    uint16 stored;
    uint32 state = game_progress.camera_timed_workspace_address;
    uint32 target = r_u32(state + 0x58);
    if (angle == target)
    {
        uint32 value = r_u16(state + 0x5c);
        stored = (uint16)value;
        memcpy(radius, &stored, sizeof(stored));
        state = game_progress.camera_timed_workspace_address;
        value = r_u16(state + 0x5e);
        stored = (uint16)value;
        memcpy(height, &stored, sizeof(stored));
        return value;
    }
    uint32 current = r_u32(state + 0x48);
    uint32 span = target - current;
    if (angle == current)
    {
        uint32 value = r_u16(state + 0x4c);
        stored = (uint16)value;
        memcpy(radius, &stored, sizeof(stored));
    }
    else
    {
        uint32 target_radius = (uint32)r_s16(state + 0x5c);
        uint32 current_radius = (uint32)r_s16(state + 0x4c);
        uint32 target_height = (uint32)r_s16(state + 0x5e);
        uint32 current_height = (uint32)r_s16(state + 0x4e);
        uint32 radius_origin = r_u16(state + 0x4c);
        uint32 radius_delta = target_radius - current_radius;
        uint32 height_delta = target_height - current_height;
        if (span != 0)
        {
            uint32 radius_slope = (uint32)((sint32)(radius_delta << 12) / (sint32)span);
            uint32 height_slope = (uint32)((sint32)(height_delta << 12) / (sint32)span);
            uint32 product = radius_slope * (angle - current);
            uint32 value = radius_origin + (uint32)((sint32)product >> 12);
            stored = (uint16)value;
            memcpy(radius, &stored, sizeof(stored));
            state = game_progress.camera_timed_workspace_address;
            uint32 reloaded_angle = r_u32(state + 0x48);
            product = height_slope * (angle - reloaded_angle);
            uint32 height_origin = r_u16(state + 0x4e);
            value = height_origin + (uint32)((sint32)product >> 12);
            stored = (uint16)value;
            memcpy(height, &stored, sizeof(stored));
            return value;
        }
        uint32 value = r_u16(state + 0x48);
        stored = (uint16)value;
        memcpy(radius, &stored, sizeof(stored));
    }
    state = game_progress.camera_timed_workspace_address;
    uint32 value = r_u16(state + 0x4e);
    stored = (uint16)value;
    memcpy(height, &stored, sizeof(stored));
    return value;
}

uint32 G3Function80054A14(uint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054A14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 state = game_progress.camera_timed_workspace_address;
    uint8 polar_local[8];
    uint8 stride_local[4];
    uint8 previous_local[6];
    uint8 next_local[6];
    uint32 physical = state & 0x1fffffff;
    uint32 segment = state & 0xe0000000;
    bool state_is_ram = state < PSX_DRAM_SIZE ||
        ((segment == 0x80000000 || segment == 0xa0000000) && physical < 0x800000);
    uint32 state_offset = physical & (PSX_DRAM_SIZE - 1);
    uint32 scratch_offset = (frame + 0x10) & (PSX_DRAM_SIZE - 1);
    bool guest_scratch = !state_is_ram || state_offset > PSX_DRAM_SIZE - 96 ||
        scratch_offset > PSX_DRAM_SIZE - 38 ||
        (state_offset < scratch_offset + 38 && scratch_offset < state_offset + 96);
    uint8 *polar = guest_scratch ? (uint8 *)psx_addr(frame + 0x10, 8) : polar_local;
    uint8 *stride_slot = guest_scratch ? (uint8 *)psx_addr(frame + 0x18, 4) : stride_local;
    uint8 *previous_vector = guest_scratch ? (uint8 *)psx_addr(frame + 0x20, 6) : previous_local;
    uint8 *next_vector = guest_scratch ? (uint8 *)psx_addr(frame + 0x28, 6) : next_local;
    uint32 initial_stride = 102;
    memcpy(stride_slot, &initial_stride, sizeof(initial_stride));
    uint32 total = 0;
    if (r_s32(state + 0x44) < 0)
    {
        initial_stride = 0xffffff9a;
        memcpy(stride_slot, &initial_stride, sizeof(initial_stride));
    }
    uint32 first_word = r_u32(state + 0x58);
    uint32 second_word = r_u32(state + 0x5c);
    memcpy(polar, &first_word, sizeof(first_word));
    memcpy(polar + 4, &second_word, sizeof(second_word));
    G3Function800547F0(polar, previous_vector);
    state = game_progress.camera_timed_workspace_address;
    uint32 target = (uint32)(sint16)angle;
    uint32 current = r_u32(state + 0x58);
    for (;;)
    {
        uint32 stride;
        memcpy(&stride, stride_slot, sizeof(stride));
        if (!((sint32)stride > 0 && (sint32)target < (sint32)current) && !((sint32)stride < 0 && (sint32)current < (sint32)target))
            break;
        memcpy(&stride, stride_slot, sizeof(stride));
        uint32 magnitude = (sint32)stride < 0 ? 0u - stride : stride;
        uint32 difference = current - target;
        if ((sint32)difference < 0)
            difference = target - current;
        uint32 sample;
        if ((sint32)difference < (sint32)magnitude)
        {
            sample = target;
            memcpy(polar, &sample, sizeof(sample));
        }
        else
        {
            memcpy(&sample, polar, sizeof(sample));
            memcpy(&stride, stride_slot, sizeof(stride));
            sample -= stride;
            memcpy(polar, &sample, sizeof(sample));
        }
        G3Function80054918(sample, polar + 4, polar + 6);
        G3Function800547F0(polar, next_vector);
        uint32 deltas[3];
        uint32 squared = 0;
        for (uint32 index = 0; index < 3; ++index)
        {
            uint16 previous;
            uint16 coordinate;
            memcpy(&previous, previous_vector + index * 2, sizeof(previous));
            memcpy(&coordinate, next_vector + index * 2, sizeof(coordinate));
            deltas[index] = (uint32)previous - coordinate;
            sint32 delta = (sint16)deltas[index];
            squared += (uint32)(delta * delta);
        }
        if (guest_scratch)
        {
            w_u16(frame + 0x30, deltas[0]);
            w_u16(frame + 0x32, deltas[1]);
            w_u16(frame + 0x34, deltas[2]);
        }
        uint32 length;
        if ((sint32)squared > 0x08000000)
        {
            uint32 root = G3SquareRoot12(squared);
            if ((sint32)root < 0)
                root += 63;
            length = (uint32)((sint32)root >> 6);
        }
        else if ((sint32)squared > 0x00080000)
        {
            uint32 root = G3FixedSquareRoot(squared << 4, 4);
            length = (uint32)((sint32)(root + 8) >> 4);
        }
        else
        {
            uint32 root = G3SquareRoot12(squared << 12);
            length = (uint32)((sint32)root >> 12);
        }
        if (guest_scratch)
        {
            uint32 source = frame + 0x28;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low_lane = source & 3;
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            uint32 z = (uint32)r_s16(frame + 0x2c);
            high_address = frame + 0x23;
            high_lane = high_address & 3;
            w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
            uint32 destination = frame + 0x20;
            low_lane = destination & 3;
            w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15u << low_lane) & 15);
            w_u16(frame + 0x24, z);
        }
        else
        {
            memcpy(previous_vector, next_vector, 4);
            memcpy(previous_vector + 4, next_vector + 4, 2);
        }
        memcpy(&stride, stride_slot, sizeof(stride));
        total += length;
        current -= stride;
    }
    return total;
}

uint32 G3Function80054DB8(const uint8 *object, const uint8 *rotation, const uint8 *position, const uint8 *owner_rotation, const uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054DB8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 state = game_progress.camera_timed_workspace_address;
    uint32 identifier = r_u32(state);
    G3FillMemory80086094(state, 0, 96);
    state = game_progress.camera_timed_workspace_address;
    w_u32(state, identifier);
    uint32 word = ReadLe32(object);
    uint32 z = (uint32)(sint16)ReadLe16(object + 4);
    uint32 high_address = state + 7;
    uint32 high_lane = high_address & 3;
    uint32 low_lane;
    w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    uint32 destination = state + 4;
    low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(state + 8, z);
    uint32 words[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        words[index] = ReadLe32(rotation + index * 4);
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        destination = state + 0x0a + index * 4;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, words[index] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, words[index] << (low_lane * 8), (15u << low_lane) & 15);
    }
    G3Function8005437C(object, rotation, position, owner_rotation, frame);
    state = game_progress.camera_timed_workspace_address;
    uint32 angle = r_u16(state + 0x0e) & 0xfff;
    w_u16(state + 0x0e, angle);
    if (angle >= 0x800)
        w_u16(state + 0x0e, angle - 0x1000);
    state = game_progress.camera_timed_workspace_address;
    angle = r_u16(state + 0x1c) & 0xfff;
    w_u16(state + 0x1c, angle);
    if (angle >= 0x800)
        w_u16(state + 0x1c, angle - 0x1000);
    state = game_progress.camera_timed_workspace_address;
    words[0] = r_u32(state + 0x48);
    words[1] = r_u32(state + 0x4c);
    w_u32(state + 0x50, words[0]);
    w_u32(state + 0x54, words[1]);
    word = ReadLe32(position);
    z = (uint32)(sint16)ReadLe16(position + 4);
    high_address = state + 0x23;
    high_lane = high_address & 3;
    w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    destination = state + 0x20;
    low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(state + 0x24, z);
    for (uint32 index = 0; index < 2; ++index)
    {
        words[index] = ReadLe32(owner_rotation + index * 4);
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        destination = state + 0x26 + index * 4;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, words[index] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, words[index] << (low_lane * 8), (15u << low_lane) & 15);
    }
    angle = (uint32)r_s16(state + 0x50);
    uint32 result = G3Function80054A14(angle, frame);
    state = game_progress.camera_timed_workspace_address;
    w_u32(state + 0x3c, result);
    sint32 x = (sint16)ReadLe16(delta);
    if (x == 0)
    {
        if ((sint16)ReadLe16(delta + 2) == 0 && (sint16)ReadLe16(delta + 4) == 0)
            return 0;
        x = (sint16)ReadLe16(delta);
    }
    uint32 squared_x = (uint32)(x * x);
    sint32 y = (sint16)ReadLe16(delta + 2);
    uint32 squared_y = (uint32)(y * y);
    sint32 signed_z = (sint16)ReadLe16(delta + 4);
    uint32 squared = squared_x + squared_y + (uint32)(signed_z * signed_z);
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
    state = game_progress.camera_timed_workspace_address;
    result = 0u - result;
    w_u32(state + 0x40, result);
    return result;
}

uint32 G3Function80054C38(uint32 distance, uint32 velocity)
{
    FUNCTION_MARKER(0x80054c38, "SLUS_008.06");
    uint32 result = G3Function80064680((uint32)(sint32)(sint16)(distance & 0xffff), (uint32)(sint32)(sint16)(velocity & 0xffff), 32);
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

uint32 G3Function80054C6C(uint32 velocity, uint8 *polar)
{
    FUNCTION_MARKER(0x80054c6c, "SLUS_008.06");
    sint16 polar_radius;
    memcpy(&polar_radius, polar + 4, sizeof(polar_radius));
    sint32 radius = polar_radius;
    uint32 step = 0;
    if (radius != 0)
    {
        uint32 numerator = ((velocity << 3) - velocity) << 12;
        sint32 denominator = radius * 44;
        step = (uint32)((sint32)numerator / denominator);
    }
    uint32 state = game_progress.camera_timed_workspace_address;
    sint32 direction = r_s32(state + 0x44);
    if ((sint32)step < 0)
        step = uint32(0) - step;
    if (direction <= 0)
        step = uint32(0) - step;
    if (step != 0)
    {
        state = game_progress.camera_timed_workspace_address;
        uint32 current;
        memcpy(&current, polar, sizeof(current));
        uint32 target = r_u32(state + 0x58);
        uint32 magnitude = (sint32)step < 0 ? uint32(0) - step : step;
        uint32 difference = current - target;
        uint32 distance = (sint32)difference < 0 ? target - current : difference;
        if ((sint32)magnitude >= (sint32)distance)
        {
            state = game_progress.camera_timed_workspace_address;
            memcpy(&current, polar, sizeof(current));
            target = r_u32(state + 0x58);
            w_u32(state + 0x40, 0);
            step = target - current;
        }
        state = game_progress.camera_timed_workspace_address;
        memcpy(&current, polar, sizeof(current));
        target = r_u32(state + 0x58);
        uint32 next = current + step;
        if (((sint32)target >= (sint32)current && (sint32)next >= (sint32)target) || ((sint32)next <= (sint32)target && (sint32)current >= (sint32)target))
        {
            step = target - current;
            w_u32(state + 0x40, 0);
        }
    }
    uint32 angle;
    memcpy(&angle, polar, sizeof(angle));
    angle += step;
    memcpy(polar, &angle, sizeof(angle));
    return G3Function80054918(angle, polar + 4, polar + 6);
}

uint32 G3Function80054660(uint8 *position, uint8 *rotation, uint32 blend, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054660, "SLUS_008.06");
    uint32 state = game_progress.camera_timed_workspace_address;
    uint32 frame = guest_stack - 0x28;
    uint32 completed = 0;
    if (r_u32(state + 0x3c) == 0)
    {
        uint32 first_game = game_progress.game_root_address;
        uint32 second_game = game_progress.game_root_address;
        uint32 target = r_u32(first_game + 0x4c);
        uint32 high_address = target + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = target & 3;
        uint32 low = r_masked_u32(target & 0xfffffffc, (15u << low_lane) & 15);
        uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        sint32 z = r_s16(target + 4);
        WriteLe32(position, word);
        WriteLe16(position + 4, (uint32)z);
        target = r_u32(second_game + 0x4c);
        uint32 words[2];
        for (uint32 index = 0; index < 2; ++index)
        {
            uint32 source = target + 0x18 + index * 4;
            high_address = source + 3;
            high_lane = high_address & 3;
            high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            low_lane = source & 3;
            low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 index = 0; index < 2; ++index)
        {
            WriteLe32(rotation + index * 4, words[index]);
        }
        return 1;
    }
    uint32 angle = (uint32)r_s16(state + 0x50);
    uint32 distance = G3Function80054A14(angle, frame);
    if ((sint32)distance < 128)
    {
        state = game_progress.camera_timed_workspace_address;
        uint32 velocity = r_u32(state + 0x40);
        if ((sint32)velocity < 0)
            velocity = uint32(0) - velocity;
        if ((sint32)velocity < 65)
        {
            uint32 target_angle = r_u32(state + 0x58);
            uint32 target_radius_height = r_u32(state + 0x5c);
            w_u32(state + 0x50, target_angle);
            w_u32(state + 0x54, target_radius_height);
            completed = 1;
        }
    }
    if (completed == 0)
    {
        state = game_progress.camera_timed_workspace_address;
        uint32 velocity = r_u32(state + 0x40);
        uint32 change = G3Function80054C38(distance, velocity);
        state = game_progress.camera_timed_workspace_address;
        velocity = r_u32(state + 0x40) + change;
        w_u32(state + 0x40, velocity);
        if ((sint32)velocity < -700)
            velocity = (uint32)-700;
        if ((sint32)velocity > 700)
            velocity = 700;
        w_u32(state + 0x40, velocity);
        G3Function80054C6C(velocity, (uint8 *)psx_addr(state + 0x50, 8));
    }
    state = game_progress.camera_timed_workspace_address;
    G3Function800547F0((const uint8 *)psx_addr(state + 0x50, 8), position);
    state = game_progress.camera_timed_workspace_address;
    G3VectorDirection(rotation, (const uint8 *)psx_addr(state + 0x20, 6), position);
    return completed;
}

uint32 G3Function8005437C(const uint8 *object, const uint8 *rotation, const uint8 *position, const uint8 *owner_rotation, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005437c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 state = game_progress.camera_timed_workspace_address;
    uint32 angle = ReadLe16(rotation);
    w_u16(state + 0x18, angle);
    w_u16(state + 0x1a, 0);
    uint32 owner_angle = ReadLe16(owner_rotation + 4);
    angle = r_u16(state + 0x18) & 0xfff;
    w_u16(state + 0x1c, owner_angle + 0x800);
    w_u16(state + 0x18, angle);
    if (angle >= 0x800)
        w_u16(state + 0x18, angle - 0x1000);
    state = game_progress.camera_timed_workspace_address;
    sint32 signed_angle = r_s16(state + 0x18);
    angle = r_u16(state + 0x18);
    if (signed_angle < -950)
        angle = (uint32)-950;
    else if (signed_angle >= -100)
        angle = (uint32)-100;
    w_u16(state + 0x18, angle);
    uint32 first = ReadLe16(object);
    uint32 second = ReadLe16(position);
    uint32 difference = first - second;
    sint32 x = (sint16)(difference & 0xffff);
    uint32 square_x = (uint32)(x * x);
    first = ReadLe16(object + 2);
    second = ReadLe16(position + 2);
    difference = first - second;
    sint32 y = (sint16)(difference & 0xffff);
    uint32 square_y = (uint32)(y * y);
    uint32 squared = square_x + square_y;
    uint32 distance;
    if ((sint32)squared > 0x08000000)
    {
        distance = G3SquareRoot12(squared);
        if ((sint32)distance < 0)
            distance += 63;
        distance = (uint32)((sint32)distance >> 6);
    }
    else if ((sint32)squared > 0x00080000)
    {
        distance = G3FixedSquareRoot(squared << 4, 4);
        distance = (uint32)((sint32)(distance + 8) >> 4);
    }
    else
    {
        distance = G3SquareRoot12(squared << 12);
        distance = (uint32)((sint32)distance >> 12);
    }
    state = game_progress.camera_timed_workspace_address;
    w_u16(state + 0x4c, distance);
    uint32 height = ReadLe16(object + 4);
    w_u16(state + 0x4e, height);
    uint32 current_angle = (uint32)(sint16)ReadLe16(rotation + 4);
    w_u32(state + 0x48, current_angle);
    G3Function80054034((uint8 *)psx_addr(state + 0x12, 6), (uint8 *)psx_addr(state + 0x18, 8), object, position, owner_rotation, 1, frame);
    state = game_progress.camera_timed_workspace_address;
    second = ReadLe16(position);
    first = r_u16(state + 0x12);
    difference = first - second;
    x = (sint16)(difference & 0xffff);
    square_x = (uint32)(x * x);
    first = r_u16(state + 0x14);
    second = ReadLe16(position + 2);
    difference = first - second;
    y = (sint16)(difference & 0xffff);
    square_y = (uint32)(y * y);
    squared = square_x + square_y;
    if ((sint32)squared > 0x08000000)
    {
        distance = G3SquareRoot12(squared);
        if ((sint32)distance < 0)
            distance += 63;
        distance = (uint32)((sint32)distance >> 6);
    }
    else if ((sint32)squared > 0x00080000)
    {
        distance = G3FixedSquareRoot(squared << 4, 4);
        distance = (uint32)((sint32)(distance + 8) >> 4);
    }
    else
    {
        distance = G3SquareRoot12(squared << 12);
        distance = (uint32)((sint32)distance >> 12);
    }
    state = game_progress.camera_timed_workspace_address;
    height = r_u16(state + 0x16);
    uint32 target_angle = (uint32)r_s16(state + 0x1c);
    current_angle = r_u32(state + 0x48);
    w_u16(state + 0x5c, distance);
    current_angle &= 0xfff;
    w_u16(state + 0x5e, height);
    w_u32(state + 0x58, target_angle);
    w_u32(state + 0x48, current_angle);
    if (current_angle >= 0x800)
        w_u32(state + 0x48, current_angle - 0x1000);
    state = game_progress.camera_timed_workspace_address;
    target_angle = r_u32(state + 0x58) & 0xfff;
    w_u32(state + 0x58, target_angle);
    if (target_angle >= 0x800)
        w_u32(state + 0x58, target_angle - 0x1000);
    state = game_progress.camera_timed_workspace_address;
    w_u32(state + 0x44, 1);
    G3Function8005489C((uint8 *)psx_addr(state + 0x44, 4), (uint8 *)psx_addr(state + 0x48, 4), (uint8 *)psx_addr(state + 0x58, 4));
    state = game_progress.camera_timed_workspace_address;
    angle = r_u16(state + 0x1c) & 0xfff;
    w_u16(state + 0x1c, angle);
    return angle;
}









uint32 CinematicSequences::Configure(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004f044, "SLUS_008.06");
    static const uint32 key_isat = 0x74617369;
    static const uint32 key_look = 0x6b6f6f6c;
    static const uint32 key_spee = 0x65657073;
    static const uint32 key_when = 0x6e656877;
    static const uint32 key_atst = 0x74737461;
    static const uint32 key_fast = 0x74736166;
    static const uint32 key_nofa = 0x61666f6e;
    static const uint32 key_padding = 0x5f5f5f5f;
    static const uint32 key_done = 0x656e6f64;
    static const uint32 key_art = 0x5f747261;
    static const uint32 key_slow = 0x776f6c73;
    static const uint32 key_nosk = 0x6b736f6e;
    static const uint32 key_ip = 0x5f5f7069;
    static const uint32 key_st = 0x5f5f7473;
    static const uint32 key_keep = 0x7065656b;
    static const uint32 key_loop = 0x706f6f6c;
    static const uint32 key_back = 0x6b636162;
    uint32 frame = guest_stack - 0x38;
    uint32 when_done = 0;
    uint32 at_start = 0;
    uint32 allow_skip = 1;
    uint32 allow_fast = 1;
    uint32 extra = 0;
    uint32 loop_value = 0;
    uint32 loop_enabled = 0;
    this->Clear();
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    if (record < end)
    {
        uint32 is_at_key = key_isat;
        uint32 look_key = key_look;
        uint32 mode_key = key_spee;
        uint32 done_key = key_when;
        uint32 start_key = key_atst;
        uint32 first_mode = key_fast;
        uint32 no_fast_key = key_nofa;
        do
        {
            uint32 word = r_u32(record);
            uint32 second;
            uint32 expected;
            uint32 value;
            if (word == is_at_key)
            {
                second = r_u32(record + 4);
                expected = key_padding;
                if (second == expected)
                {
                    value = r_u32(record + 12);
                    if (value != 0)
                        value = r_u32(value + 0x24);
                    this->camera_path = value;
                    goto next_record;
                }
                word = r_u32(record);
            }
            if (word == look_key)
            {
                value = r_u32(record + 12);
                if (value != 0)
                    value = r_u32(value + 0x24);
                this->look_path = value;
                goto next_record;
            }
            if (word == done_key)
            {
                second = r_u32(record + 4);
                expected = key_done;
                if (second == expected)
                {
                    when_done = r_u32(record + 12);
                    goto next_record;
                }
            }
            word = r_u32(record);
            if (word == start_key)
            {
                second = r_u32(record + 4);
                expected = key_art;
                if (second == expected)
                {
                    at_start = r_u32(record + 12);
                    goto next_record;
                }
            }
            word = r_u32(record);
            if (word == mode_key)
            {
                value = r_u32(record + 12);
                if (value == first_mode)
                    game_progress.camera_transition_mode = 0;
                else
                {
                    expected = key_slow;
                    if (value == expected)
                        game_progress.camera_transition_mode = 8;
                }
                goto next_record;
            }
            expected = key_nosk;
            if (word == expected)
            {
                second = r_u32(record + 4);
                expected = key_ip;
                if (second == expected)
                {
                    allow_skip = 0;
                    goto next_record;
                }
            }
            word = r_u32(record);
            if (word == no_fast_key)
            {
                second = r_u32(record + 4);
                expected = key_st;
                if (second == expected)
                {
                    allow_fast = 0;
                    goto next_record;
                }
            }
            word = r_u32(record);
            expected = key_keep;
            if (word == expected)
            {
                extra = 1;
                goto next_record;
            }
            expected = key_loop;
            if (word == expected)
            {
                second = r_u32(record + 4);
                expected = key_back;
                if (second == expected)
                {
                    loop_value = r_u16(record + 12);
                    loop_enabled = 1;
                }
            }
        next_record:
            uint32 step = r_u32(record + 8);
            record += step << 2;
        }
        while (record < end);
    }
    uint32 result = this->camera_path;
    if (result == 0)
        return result;
    G3Function80016F00();
    result = G3Function80013C94(camera, 5, frame);
    if (result == 0)
        return G3Function80016F24();
    this->on_done = when_done;
    this->on_start = at_start;
    this->allow_skip = allow_skip;
    this->allow_fast = allow_fast;
    this->restore_camera = extra;
    this->loop_enabled = loop_enabled;
    this->loop_start = loop_value;
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.game_flags;
    if (allow_skip != 0)
    {
        result = flags | 0x80;
        game_progress.game_flags = result;
    }
    else
    {
        game_progress.game_flags = flags & 0xffffff7f;
        result = game;
    }
    return result;
}

uint32 G3Function80020A44(uint32 object)
{
    FUNCTION_MARKER(0x80020a44, "SLUS_008.06");
    uint32 resource = object != 0 ? G3FindLevelResourceByName(object) : named_resources.Get(G3ResourceDbgfont);
    if (resource == 0)
        return 0;
    uint32 pointer = r_u32(resource + 0xc);
    pointer = r_u32(pointer);
    pointer = r_u32(pointer + 0x14);
    uint32 primitive = r_u32(pointer + 8);
    uint32 value = r_u16(primitive + 6);
    game_text_state.texture_page = (uint16)(value);
    value = r_u16(primitive + 2);
    game_text_state.palette = (uint16)(value);
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 first = r_u8(primitive + axis);
        uint32 second = r_u8(primitive + 4 + axis);
        uint32 third = r_u8(primitive + 8 + axis);
        if (first < second)
            value = first < third ? r_u8(primitive + axis) : r_u8(primitive + 8 + axis);
        else
            value = second < third ? r_u8(primitive + 4 + axis) : r_u8(primitive + 8 + axis);
        game_text_state.texture_origin[axis] = (uint16)value;
    }
    uint32 first = r_u8(primitive);
    uint32 second = r_u8(primitive + 4);
    uint32 third = r_u8(primitive + 8);
    uint32 maximum;
    if (second < first)
        maximum = third < first ? first : r_u8(primitive + 8);
    else
        maximum = third < second ? r_u8(primitive + 4) : r_u8(primitive + 8);
    first = r_u8(primitive);
    second = r_u8(primitive + 4);
    third = r_u8(primitive + 8);
    uint32 minimum;
    if (first < second)
        minimum = first < third ? first : r_u8(primitive + 8);
    else
        minimum = second < third ? r_u8(primitive + 4) : r_u8(primitive + 8);
    uint32 result = maximum - minimum;
    game_text_state.texture_width = (uint16)(result);
    return result;
}

uint32 G3Function8004DC7C(uint32 command)
{
    FUNCTION_MARKER(0x8004dc7c, "SLUS_008.06");
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    if (record >= end)
        return 0x800a0000;
    uint32 key = 0x756e616d;
    do
    {
        uint32 word = r_u32(record);
        if (word == key)
        {
            uint32 enabled = r_u32(record + 12);
            uint32 flags = game_progress.camera_control_flags;
            game_progress.camera_control_flags = enabled != 0 ? flags | 1 : flags & 0xfffffffe;
        }
        uint32 step = r_u32(record + 8);
        record += step << 2;
    }
    while (record < end);
    return 0;
}

uint32 G3Function8004FF60(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004ff60, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    bool has_angle = false;
    uint32 angle = 0;
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    uint32 path = 0;
    if (record < end)
    {
        uint32 angle_key = 0x74736964;
        uint32 path_key = 0x74617369;
        do
        {
            uint32 word = r_u32(record);
            if (word == angle_key)
            {
                angle = r_u16(record + 12);
                has_angle = true;
            }
            else if (word == path_key)
            {
                uint32 source = r_u32(record + 12);
                path = source == 0 ? 0 : r_u32(source + 0x24);
            }
            uint32 step = r_u32(record + 8);
            record += step << 2;
        }
        while (record < end);
    }
    game_progress.camera_path_reference = path;
    uint32 result = G3Function80013C94(camera, 18, frame);
    if (has_angle)
        game_progress.camera_path_radius = (uint16)angle;
    return result;
}

uint32 G3Function80057B70(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057b70, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    if (record < end)
    {
        uint32 mode_key = 0x65657073;
        uint32 fast_key = 0x74736166;
        uint32 slow_key = 0x776f6c73;
        do
        {
            uint32 word = r_u32(record);
            if (word == mode_key)
            {
                uint32 mode = r_u32(record + 12);
                if (mode == fast_key)
                    game_progress.camera_transition_mode = 0;
                else if (mode == slow_key)
                    game_progress.camera_transition_mode = 8;
            }
            uint32 step = r_u32(record + 8);
            record += step << 2;
        }
        while (record < end);
    }
    G3Function80013C94(camera, 16, frame);
    return G3Function80057C44(camera, command, frame);
}

uint32 G3Function8004DB64(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004db64, "SLUS_008.06");
    static const uint32 key_pole = 0x656c6f70;
    static const uint32 key_head = 0x64616568;
    static const uint32 key_corr = 0x72726f63;
    static const uint32 key_defa = 0x61666564;
    static const uint32 key_trai = 0x69617274;
    static const uint32 key_nee = 0x5f65656e;
    uint32 frame = guest_stack - 0x18;
    uint32 mode = game_progress.camera_current_state;
    if (mode == 20)
        return 20;
    uint32 key = r_u32(command + 12);
    uint32 expected = key_pole;
    if (key == expected)
        return game_progress.ConfigureCameraTransition(camera, command, frame);
    expected = key_head;
    if (key == expected)
        return game_progress.orbit_camera.Configure(camera, command, frame);
    expected = key_corr;
    if (key == expected)
        return G3Function8004FF60(camera, command, frame);
    expected = key_defa;
    if (key == expected)
        return G3Function80057B70(camera, command, frame);
    expected = key_trai;
    if (key != expected)
        return 0x8009e978;
    key = r_u32(command + 16);
    expected = key_nee;
    return key == expected ? G3Function8004DC7C(command) : expected;
}

uint32 G3Function8004DD0C(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004dd0c, "SLUS_008.06");
    static const uint32 key_lock = 0x6b636f6c;
    static const uint32 key_padding = 0x5f5f5f5f;
    static const uint32 key_pani = 0x696e6170;
    static const uint32 key_c = 0x5f5f5f63;
    static const uint32 key_zoom = 0x6d6f6f7a;
    static const uint32 key_unlo = 0x6f6c6e75;
    static const uint32 key_ck = 0x5f5f6b63;
    static const uint32 key_goto = 0x6f746f67;
    static const uint32 key_zoom2 = 0x6d6f6f7a;
    uint32 frame = guest_stack - 0x18;
    uint32 word = r_u32(command + 12);
    uint32 expected = key_lock;
    bool matched = false;
    if (word == expected)
    {
        word = r_u32(command + 16);
        expected = key_padding;
        matched = word == expected;
    }
    if (matched)
    {
        word = r_u32(command + 24);
        expected = key_pani;
        matched = false;
        if (word == expected)
        {
            word = r_u32(command + 28);
            expected = key_c;
            matched = word == expected;
        }
        if (matched)
        {
            uint32 result = game_progress.camera_control_flags | 0x100;
            game_progress.camera_control_flags = result;
            return result;
        }
        word = r_u32(command + 24);
        expected = key_zoom;
        if (word != expected)
            return expected;
        uint32 result = game_progress.camera_control_flags | 0x800;
        game_progress.camera_control_flags = result;
        return result;
    }
    word = r_u32(command + 12);
    expected = key_unlo;
    matched = false;
    if (word == expected)
    {
        word = r_u32(command + 16);
        expected = key_ck;
        matched = word == expected;
    }
    if (matched)
    {
        word = r_u32(command + 24);
        expected = key_pani;
        matched = false;
        if (word == expected)
        {
            word = r_u32(command + 28);
            expected = key_c;
            matched = word == expected;
        }
        uint32 mask = 0xfffffeff;
        if (!matched)
        {
            word = r_u32(command + 24);
            expected = key_zoom;
            if (word != expected)
                return expected;
            mask = 0xfffff7ff;
        }
        uint32 result = game_progress.camera_control_flags & mask;
        game_progress.camera_control_flags = result;
        return result;
    }
    word = r_u32(command + 12);
    expected = key_goto;
    if (word != expected)
        return 0x8009e9b8;
    word = r_u32(command + 16);
    expected = key_zoom2;
    if (word != expected)
        return expected;
    uint32 zoom = r_u32(command + 24);
    game_progress.camera_zoom_index = zoom;
    G3Function80014900();
    uint32 mode = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(mode);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    zoom = game_progress.camera_zoom_index;
    return G3InvokeCameraHandler(target, camera, game, 13, zoom, frame);
}
