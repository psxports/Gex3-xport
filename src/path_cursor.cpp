#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 ResetRotationCursor(uint32 channel, uint8 *state)
{
    FUNCTION_MARKER(0x8003fb7c, "SLUS_008.06");
    if (channel == 0)
        return 0;
    uint32 flags = state[2] | ((uint32)state[3] << 8);
    state[0] = 0;
    state[1] = 0;
    flags &= 1;
    state[2] = (uint8)flags;
    state[3] = 0;
    state[2] = (uint8)(flags & 0xfffe);
    state[3] = 0;
    return r_u32(channel) + 2;
}

uint32 ResetVectorCursor(uint32 channel, uint8 *state)
{
    FUNCTION_MARKER(0x8003fbb0, "SLUS_008.06");
    if (channel == 0)
        return 0;
    uint32 flags = state[2] | ((uint32)state[3] << 8);
    state[0] = 0;
    state[1] = 0;
    flags &= 1;
    state[2] = (uint8)flags;
    state[3] = 0;
    state[2] = (uint8)(flags & 0xfffe);
    state[3] = 0;
    return r_u32(channel) + 2;
}

uint32 SeekPathCursor(uint32 channel, uint32 state, uint32 key)
{
    FUNCTION_MARKER(0x8003f93c, "SLUS_008.06");
    uint32 flags = r_u16(state + 2);
    w_u16(state, 0);
    w_u16(state + 2, flags & 1);
    if (channel == 0 || state == 0)
        return 0xffffffff;
    uint32 short_cursor = r_u32(channel);
    uint32 format = r_u8(channel + 6);
    uint32 long_cursor = short_cursor;
    uint32 total = 0;
    if ((key & 0xffff) != 0)
    {
        for (;;)
        {
            sint32 index = r_s16(state);
            sint32 count = r_s16(channel + 4);
            if (index >= count)
                break;
            uint32 difference = key - total;
            sint32 remaining = (sint16)(difference & 0xffff);
            uint32 cursor = format == 1 ? short_cursor : long_cursor;
            sint32 length = r_s16(cursor);
            if (remaining < length)
            {
                flags = r_u16(state + 2);
                w_u16(state + 2, (flags & 1) | (difference << 1));
                break;
            }
            length = r_s16(cursor);
            total = (total & 0xffff) + (uint32)length;
            index = r_s16(state);
            count = r_s16(channel + 4);
            sint32 numerator = index + 1;
            sint32 remainder = count == 0 ? numerator : numerator % count;
            w_u16(state, (uint32)remainder);
            long_cursor += 0x20;
            if ((remainder & 0xffff) != 0)
                short_cursor += 10;
            else
            {
                short_cursor = r_u32(channel);
                long_cursor = short_cursor;
            }
            if ((total & 0xffff) >= (key & 0xffff))
                break;
        }
    }
    flags = r_u16(state + 2);
    w_u16(state + 2, flags & 0xfffe);
    return 0;
}

uint32 ConvertPathCursorTime(uint32 path, uint8 *state, uint32 mode, uint32 *converted_product)
{
    FUNCTION_MARKER(0x8003f4a0, "SLUS_008.06");
    uint32 result = ReadLe16(state + 2) & 1;
    if ((result != 0 && mode != 0) || (result == 0 && mode == 0))
        return result;
    if ((ReadLe16(state + 2) & 0xfffe) != 0)
    {
        uint32 format = r_u8(path + 6);
        sint32 index = (sint16)ReadLe16(state);
        uint32 points = r_u32(path);
        uint32 offset = format == 1 ? (uint32)index * 10 : (uint32)index << 5;
        uint32 duration = (uint32)r_s16(points + offset);
        if (mode == 0 || duration != 0)
        {
            uint32 flags = ReadLe16(state + 2);
            uint32 converted;
            if (mode != 0)
                converted = ((flags >> 1) << 15) / duration;
            else
            {
                uint32 product = (flags >> 1) * duration;
                if (converted_product != 0)
                    *converted_product = product;
                converted = product >> 15;
            }
            WriteLe16(state + 2, (uint16)((flags & 1) | (converted << 1)));
        }
    }
    uint32 flags = ReadLe16(state + 2);
    result = mode != 0 ? flags | 1 : flags & 0xfffe;
    WriteLe16(state + 2, (uint16)(result));
    return result;
}

uint32 AdvancePathCursor(uint32 path, uint8 *state)
{
    FUNCTION_MARKER(0x80041230, "SLUS_008.06");
    if (path == 0 || state == 0)
        return 0;
    uint32 format = r_u8(path + 6);
    sint32 index = (sint16)ReadLe16(state);
    sint32 count = r_s16(path + 4);
    if (index >= count)
        return 0;
    uint32 offset = format == 1 ? (uint32)index * 10 : (uint32)index << 5;
    uint32 points = r_u32(path);
    sint32 duration = r_s16(points + offset);
    ConvertPathCursorTime(path, state, 0, 0);
    uint32 flags = ReadLe16(state + 2);
    uint32 advanced = (flags & 1) | ((flags & 0xfffe) + 2);
    WriteLe16(state + 2, (uint16)(advanced));
    if ((sint32)((advanced & 0xffff) >> 1) < duration)
        return 1;
    uint32 next = ReadLe16(state);
    flags = ReadLe16(state + 2);
    WriteLe16(state, (uint16)(next + 1));
    WriteLe16(state + 2, (uint16)(flags & 1));
    count = r_s16(path + 4);
    index = (sint16)ReadLe16(state);
    uint32 unsigned_count = r_u16(path + 4);
    sint32 last = count - 1;
    if (index < last)
        return 1;
    uint32 result = index <= last;
    uint32 path_flags = r_u32(path + 4);
    WriteLe16(state, (uint16)((path_flags & 0x06000000) != 0 ? 0 : unsigned_count - 1));
    return result;
}

uint32 RetreatPathCursor(uint32 path, uint8 *state)
{
    FUNCTION_MARKER(0x8004136c, "SLUS_008.06");
    if (path == 0 || state == 0)
        return 0;
    ConvertPathCursorTime(path, state, 0, 0);
    uint32 format = r_u8(path + 6);
    sint32 index = (sint16)ReadLe16(state);
    sint32 count = r_s16(path + 4);
    if (index >= count)
        return 0;
    uint32 flags = ReadLe16(state + 2);
    uint32 ticks = flags & 0xfffe;
    if (ticks != 0)
    {
        WriteLe16(state + 2, (uint16)((flags & 1) | (ticks - 2)));
        return 1;
    }
    index = (sint16)ReadLe16(state);
    uint32 previous = ReadLe16(state) - 1;
    if (index <= 0)
    {
        uint32 path_flags = r_u32(path + 4);
        if ((path_flags & 0x06000000) == 0)
        {
            flags = ReadLe16(state + 2);
            WriteLe16(state, (uint16)(0));
            WriteLe16(state + 2, (uint16)(flags & 1));
            return 0;
        }
        previous = r_u16(path + 4) - 2;
    }
    WriteLe16(state, (uint16)(previous));
    uint32 offset;
    uint32 points;
    if (format == 1)
    {
        sint32 previous_index = (sint32)(previous << 16) >> 16;
        offset = (uint32)previous_index * 10;
        points = r_u32(path);
    }
    else
    {
        points = r_u32(path);
        offset = (uint32)((sint32)(previous << 16) >> 11);
    }
    sint32 duration = r_s16(points + offset);
    flags = ReadLe16(state + 2);
    WriteLe16(state + 2, (uint16)((flags & 1) | (((uint32)duration - 1) << 1)));
    return 1;
}

static uint32 InterpolatePathQuaternion(uint32 alpha, const uint8 *first, const uint8 *second, uint8 *output, uint32 turns, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80020714, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 dot = 0;
    for (uint32 component = 0; component < 4; ++component)
    {
        sint32 a = (sint16)ReadLe16(first + component * 2);
        sint32 b = (sint16)ReadLe16(second + component * 2);
        dot += (uint32)(a * b);
    }
    uint32 cosine = (uint32)((sint32)dot >> 12);
    bool negate_second = (sint16)(cosine & 0xffff) < 0;
    if (negate_second)
        cosine = 0 - cosine;
    cosine = (uint32)(sint16)(cosine & 0xffff);
    uint32 first_weight = 4096 - alpha;
    uint32 second_weight = alpha;
    if (4096 - (sint32)cosine > 0)
    {
        uint32 angle_word = G3Function8002F290(cosine, frame);
        uint32 angle = (uint32)(sint16)(angle_word & 0xffff);
        uint32 phase_word = angle_word + (turns << 12);
        uint32 sine = G3Function8005B590(angle);
        uint32 phase = (uint32)(sint16)(phase_word & 0xffff);
        uint32 interpolation_angle = (uint32)((sint32)(alpha * phase) >> 12);
        uint32 first_sine = G3Function8005B590(angle - interpolation_angle);
        sint32 numerator = (sint32)(first_sine << 12);
        sint32 denominator = (sint16)(sine & 0xffff);
        if (denominator == 0)
            first_weight = numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == (-2147483647 - 1) && denominator == -1)
            first_weight = 0x80000000;
        else
            first_weight = (uint32)(numerator / denominator);
        uint32 second_sine = G3Function8005B590(interpolation_angle);
        numerator = (sint32)(second_sine << 12);
        if (denominator == 0)
            second_weight = numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == (-2147483647 - 1) && denominator == -1)
            second_weight = 0x80000000;
        else
            second_weight = (uint32)(numerator / denominator);
    }
    if (negate_second)
        second_weight = 0 - second_weight;
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 a = (uint32)(sint16)ReadLe16(first + component * 2);
        uint32 b = (uint32)(sint16)ReadLe16(second + component * 2);
        uint32 first_term = (uint32)((sint32)(first_weight * a) >> 12);
        uint32 second_term = (uint32)((sint32)(second_weight * b) >> 12);
        WriteLe16(output + component * 2, (uint16)(first_term + second_term));
    }
    uint32 a = (uint32)(sint16)ReadLe16(first + 6);
    uint32 b = (uint32)(sint16)ReadLe16(second + 6);
    uint32 first_term = (uint32)((sint32)(first_weight * a) >> 12);
    uint32 second_term = (uint32)((sint32)(second_weight * b) >> 12);
    uint32 w_word = first_term + second_term;
    sint32 w = (sint16)(w_word & 0xffff);
    uint32 squares = (uint32)(w * w);
    sint32 x = (sint16)ReadLe16(output);
    squares += (uint32)(x * x);
    sint32 y = (sint16)ReadLe16(output + 2);
    squares += (uint32)(y * y);
    sint32 z = (sint16)ReadLe16(output + 4);
    uint32 z_square = (uint32)(z * z);
    WriteLe16(output + 6, (uint16)(w_word));
    squares += z_square;
    squares += 2048;
    uint32 length = G3SquareRoot12((uint32)((sint32)squares >> 12));
    uint32 quotients[4];
    const uint32 offsets[4] = {6, 0, 2, 4};
    for (uint32 component = 0; component < 4; ++component)
    {
        sint32 value = (sint16)ReadLe16(output + offsets[component]);
        sint32 numerator = (sint32)((uint32)value << 12);
        if (length == 0)
            quotients[component] = numerator < 0 ? 1 : 0xffffffff;
        else
            quotients[component] = (uint32)(numerator / (sint32)length);
    }
    for (uint32 component = 0; component < 4; ++component)
    {
        WriteLe16(output + offsets[component], (uint16)(quotients[component]));
    }
    return length;
}

uint32 InterpolatePath(uint32 channel, uint8 *state, uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80041008, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    if (channel == 0 || state == 0)
        return 0;
    uint32 format = r_u8(channel + 6);
    sint32 index = (sint16)ReadLe16(state);
    sint32 count = r_s16(channel + 4);
    if (index >= count || index < 0)
        return 0;
    uint8 quaternion[8];
    sint32 duration = 0x8000;
    uint32 flags = ReadLe16(state + 2);
    if ((flags & 1) == 0)
    {
        uint32 base = r_u32(channel);
        uint32 offset = (uint32)index * (format == 1 ? 10 : 32);
        duration = r_s16(base + offset);
    }
    uint32 fraction = 0;
    if (duration != 0)
        fraction = ReadLe16(state + 2);
    if (duration != 0 && (fraction & 0xfffe) != 0)
    {
        if (format == 1)
        {
            sint32 numerator = (sint32)((fraction >> 1) << 12);
            uint32 alpha = (uint32)(numerator / duration);
            index = (sint16)ReadLe16(state);
            uint32 base = r_u32(channel);
            uint32 offset = (uint32)index * 10;
            InterpolatePathQuaternion(alpha, (const uint8 *)psx_addr(base + offset + 2, 8), (const uint8 *)psx_addr(base + offset + 12, 8), quaternion, 0, frame);
        }
        else
        {
            sint32 numerator = (sint32)((fraction >> 1) << 15);
            uint32 alpha = (uint32)(numerator / duration);
            index = (sint16)ReadLe16(state);
            uint32 base = r_u32(channel);
            uint32 current = base + ((uint32)index << 5);
            InterpolateHermitePoint(output, alpha, (const uint8 *)psx_addr(current, alpha == 0 ? 8 : 20), alpha != 0 ? (const uint8 *)psx_addr(current + 0x20, 32) : 0);
        }
    }
    else if (format == 1)
    {
        index = (sint16)ReadLe16(state);
        uint32 base = r_u32(channel);
        uint32 current = base + (uint32)index * 10;
        uint32 words[2];
        for (uint32 i = 0; i < 2; ++i)
        {
            uint32 address = current + 2 + i * 4;
            uint32 high_address = address + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low_lane = address & 3;
            uint32 low = r_masked_u32(address & 0xfffffffc, (15 << low_lane) & 15);
            words[i] = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 i = 0; i < 2; ++i)
        {
            WriteLe32(quaternion + i * 4, words[i]);
        }
    }
    else
    {
        index = (sint16)ReadLe16(state);
        uint32 base = r_u32(channel);
        uint32 value = r_u16(base + ((uint32)index << 5) + 2);
        WriteLe16(output, (uint16)value);
        index = (sint16)ReadLe16(state);
        base = r_u32(channel);
        value = r_u16(base + ((uint32)index << 5) + 4);
        WriteLe16(output + 2, (uint16)value);
        index = (sint16)ReadLe16(state);
        base = r_u32(channel);
        value = r_u16(base + ((uint32)index << 5) + 6);
        WriteLe16(output + 4, (uint16)value);
    }
    if (format == 1)
    {
        uint8 angles[8];
        QuaternionToAngles(quaternion, angles, 0x15);
        for (uint32 i = 0; i < 4; ++i)
        {
            WriteLe16(output + i * 2, ReadLe16(angles + i * 2));
        }
    }
    return 1;
}

const uint8 *SamplePathForward(uint32 path, uint8 *state, uint8 output[8], uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003fc34, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (AdvancePathCursor(path, state) == 0)
        return 0;
    return InterpolatePath(path, state, output, frame) != 0 ? output : 0;
}

const uint8 *SamplePathBackward(uint32 path, uint8 *state, uint8 output[8], uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003fc94, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (RetreatPathCursor(path, state) == 0)
        return 0;
    return InterpolatePath(path, state, output, frame) != 0 ? output : 0;
}
