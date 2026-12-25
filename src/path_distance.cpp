#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 InterpolateHermitePoint(uint8 *output, uint32 alpha, const uint8 *first, const uint8 *second)
{
    FUNCTION_MARKER(0x8003f290, "SLUS_008.06");
    if (alpha == 0)
    {
        uint32 value = ReadLe16(first + 2);
        WriteLe16(output, (uint16)value);
        value = ReadLe16(first + 4);
        WriteLe16(output + 2, (uint16)value);
        value = ReadLe16(first + 6);
        WriteLe16(output + 4, (uint16)value);
        return value;
    }
    uint32 square = (uint32)((sint32)(alpha * alpha) >> 15);
    uint32 cube = (uint32)((sint32)(square * alpha) >> 15);
    uint32 first_weight = (cube << 1) - ((square << 1) + square) + 0x8000;
    uint32 second_weight = (square << 1) - (cube << 1) + square;
    uint32 first_tangent_weight = cube - (square << 1) + alpha;
    uint32 second_tangent_weight = cube - square;
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 first_position = (uint32)(sint16)ReadLe16(first + 2 + axis * 2);
        uint32 second_position = (uint32)(sint16)ReadLe16(second + 2 + axis * 2);
        uint32 first_tangent = ReadLe32(first + 8 + axis * 4);
        uint32 second_tangent = ReadLe32(second + 0x14 + axis * 4);
        uint32 sum = first_position * first_weight + second_position * second_weight;
        sum += first_tangent * first_tangent_weight;
        sum += second_tangent * second_tangent_weight;
        result = (uint32)((sint32)sum >> 15);
        WriteLe16(output + axis * 2, (uint16)result);
    }
    return result;
}

static const uint8 *SeekLastPathPoint(const uint8 *path, uint8 *state)
{
    FUNCTION_MARKER(0x8003FBE4, "SLUS_008.06");
    if (path == 0)
        return 0;
    uint32 fraction = ReadLe16(state + 2) & 1;
    WriteLe16(state + 2, (uint16)fraction);
    uint32 count = ReadLe16(path + 4);
    fraction = ReadLe16(state + 2) & 0xfffe;
    WriteLe16(state, (uint16)(count - 1));
    WriteLe16(state + 2, (uint16)fraction);
    uint32 segment = (uint32)(sint16)ReadLe16(state);
    uint32 points = ReadLe32(path);
    return (const uint8 *)psx_addr(points + (segment << 5) + 2, 8);
}

const uint8 *AdvancePathByDistance(const uint8 *path, uint32 distance, uint8 *state)
{
    FUNCTION_MARKER(0x80040B70, "SLUS_008.06");
    uint32 stride = 0xfffffe00;
    if ((sint32)distance > 0)
        stride = 0x200;
    if (path == 0)
        return 0;
    uint8 *current_state = state;
    if (current_state == 0)
        return 0;
    uint32 requested = distance;
    if (requested == 0)
        return 0;
    uint32 fraction = ReadLe16(current_state + 2) >> 1;
    uint32 segment = (uint32)(sint16)ReadLe16(current_state);
    sint32 count = (sint16)ReadLe16(path + 4);
    bool crossed = false;
    uint32 last_length = 0;
    if ((sint32)segment >= count - 1)
    {
        uint32 flags = ReadLe32(path + 4);
        if ((flags & 0x06000000) != 0)
        {
            fraction = 0;
            segment = 0;
        }
        else
        {
            requested = distance;
            if ((sint32)requested > 0)
            {
                const uint8 *endpoint = SeekLastPathPoint(path, current_state);
                uint32 words[2];
                for (uint32 index = 0; index < 2; ++index)
                {
                    words[index] = ReadLe32(endpoint + index * 4);
                }
                for (uint32 index = 0; index < 2; ++index)
                {
                    WriteLe32(game_progress.path_distance_result + index * 4, words[index]);
                }
                return game_progress.path_distance_result;
            }
        }
    }
    uint16 current_point[3];
    uint16 previous_point[3];
    uint32 accumulated = 0;
    uint32 points = ReadLe32(path);
    uint32 offset = (uint32)((sint32)(segment << 16) >> 11);
    uint32 first = points + offset;
    uint32 second = points + offset + 0x20;
    if (fraction == 0)
    {
        const uint8 *node = (const uint8 *)psx_addr(first, 8);
        for (uint32 index = 0; index < 3; ++index)
        {
            current_point[index] = ReadLe16(node + 2 + index * 2);
        }
    }
    else
    {
        uint32 alpha = fraction << 15;
        if ((sint32)alpha < 0)
            alpha += 0x7fff;
        InterpolateHermitePoint((uint8 *)current_point, (uint32)((sint32)alpha >> 15), (const uint8 *)psx_addr(first, ((uint32)((sint32)alpha >> 15)) == 0 ? 8 : 20), ((uint32)((sint32)alpha >> 15)) != 0 ? (const uint8 *)psx_addr(second, 32) : 0);
    }
    requested = distance;
    uint32 magnitude = (sint32)requested < 0 ? 0u - requested : requested;
    fraction += stride;
    bool finished = false;
    for (;;)
    {
        crossed = false;
        accumulated += last_length;
        for (uint32 index = 0; index < 3; ++index)
        {
            previous_point[index] = current_point[index];
        }
        for (;;)
        {
            uint32 sample_node = 0;
            bool copy_node = false;
            bool end_node = false;
            uint32 end_segment = 0;
            requested = distance;
            if ((sint32)requested > 0 && (sint32)fraction > 0x7fff)
            {
                crossed = true;
                segment += 1;
                count = (sint16)ReadLe16(path + 4);
                uint32 unsigned_count = ReadLe16(path + 4);
                bool inside = (sint32)(sint16)segment < count - 1;
                fraction = 0;
                if (!inside)
                {
                    uint32 flags = ReadLe32(path + 4);
                    segment = 0;
                    if ((flags & 0x06000000) == 0)
                    {
                        sample_node = second;
                        copy_node = true;
                        end_node = true;
                        end_segment = unsigned_count - 1;
                    }
                }
                if (!end_node)
                {
                    first = second;
                    points = ReadLe32(path);
                    offset = (uint32)((sint32)(segment << 16) >> 11);
                    sample_node = first;
                    copy_node = true;
                }
            }
            else
            {
                requested = distance;
                if ((sint32)requested < 0)
                {
                    if ((sint32)fraction < 0)
                    {
                        fraction += 0x8000;
                        segment -= 1;
                        crossed = true;
                        if ((sint32)(segment << 16) < 0)
                        {
                            uint32 flags = ReadLe32(path + 4);
                            if ((flags & 0x06000000) == 0)
                            {
                                fraction = 0;
                                segment = 0;
                                finished = true;
                                break;
                            }
                            segment = ReadLe16(path + 4) - 2;
                        }
                        second = first;
                        points = ReadLe32(path);
                        offset = (uint32)((sint32)(segment << 16) >> 11);
                        first = points + offset;
                    }
                    else if (fraction == 0)
                    {
                        sample_node = first;
                        copy_node = true;
                    }
                }
            }
            if (copy_node)
            {
                const uint8 *node = (const uint8 *)psx_addr(sample_node, 8);
                for (uint32 index = 0; index < 3; ++index)
                {
                    current_point[index] = ReadLe16(node + 2 + index * 2);
                }
                if (end_node)
                {
                    segment = end_segment;
                    finished = true;
                    break;
                }
                if ((sint32)requested > 0)
                    second = points + offset;
            }
            else
            {
                uint32 alpha = fraction << 15;
                if ((sint32)alpha < 0)
                    alpha += 0x7fff;
                InterpolateHermitePoint((uint8 *)current_point, (uint32)((sint32)alpha >> 15), (const uint8 *)psx_addr(first, ((uint32)((sint32)alpha >> 15)) == 0 ? 8 : 20), ((uint32)((sint32)alpha >> 15)) != 0 ? (const uint8 *)psx_addr(second, 32) : 0);
            }
            uint32 deltas[3];
            uint32 squared = 0;
            for (uint32 index = 0; index < 3; ++index)
            {
                uint32 previous = previous_point[index];
                uint32 current = current_point[index];
                deltas[index] = previous - current;
                sint32 delta = (sint16)deltas[index];
                squared += (uint32)(delta * delta);
            }
            if ((sint32)squared < 2 && !crossed)
            {
                stride <<= 1;
                fraction += stride;
                continue;
            }
            uint32 root = G3SquareRoot12(squared << 12);
            last_length = (uint32)((sint32)root >> 12);
            uint32 travelled = accumulated + last_length;
            uint32 error = travelled - magnitude;
            if ((sint32)error < 0)
                error = 0u - error;
            if ((sint32)error <= 2)
            {
                finished = true;
                break;
            }
            fraction += stride;
            if ((sint32)magnitude >= (sint32)travelled)
                break;
            uint32 stride_magnitude = (sint32)stride < 0 ? 0u - stride : stride;
            fraction -= stride;
            if ((sint32)stride_magnitude < 3)
            {
                finished = true;
                break;
            }
            stride = (uint32)((sint32)stride >> 1);
            if (crossed)
            {
                finished = true;
                break;
            }
            fraction -= stride;
        }
        if (finished)
            break;
    }
    uint32 packed_fraction = ReadLe16(current_state + 2);
    WriteLe16(current_state, (uint16)segment);
    WriteLe16(current_state + 2, (uint16)((packed_fraction & 1) | (fraction << 1)));
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coordinate = current_point[index];
        WriteLe16(game_progress.path_distance_result + index * 2, (uint16)coordinate);
    }
    return crossed ? 0 : game_progress.path_distance_result;
}

static uint32 PathPrefixDuration(uint32 descriptor, uint32 limit)
{
    FUNCTION_MARKER(0x8003f400, "SLUS_008.06");
    uint32 values = r_u32(descriptor);
    uint32 sum = 0;
    if (descriptor == 0)
        return 0;
    uint32 kind = r_u8(descriptor + 6);
    sint32 count = r_s16(descriptor + 4);
    if (count <= 0)
        return 0;
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 stride = kind == 1 ? 10 : 32;
    uint32 index = 0;
    do
    {
        if ((sint16)(index & 0xffff) >= signed_limit)
            break;
        uint32 value = r_u16(values);
        sum += value;
        values += stride;
        ++index;
    } while ((sint16)(index & 0xffff) < count);
    return (uint32)(sint32)(sint16)(sum & 0xffff);
}

uint32 VectorPathElapsedTime(uint32 path, const uint8 *state, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8003f8a4, "SLUS_008.06");
    if (path == 0 || state == 0)
        return 0xffff;
    uint32 frame = guest_stack - 0x20;
    uint32 entry = r_u32(path);
    uint32 value = ReadLe16(state) | ((uint32)ReadLe16(state + 2) << 16);
    uint32 destination = frame + 0x10;
    PathCursor cursor;
    WriteLe32(cursor.bytes, value);
    uint32 count = (uint32)(sint16)ReadLe16(state);
    uint32 index = 0;
    uint32 total = 0;
    if (count != 0)
    {
        do
        {
            ++index;
            uint32 span = r_u16(entry);
            total += span;
            entry += 0x20;
        } while (index < count);
    }
    WriteLe16(cursor.bytes, (uint16)index);
    if (operands != 0)
    {
        operands->first_glyph = destination;
        operands->second_glyph = 0;
        operands->third_glyph = value;
    }
    ConvertPathCursorTime(path, cursor.bytes, 0, operands != 0 ? &operands->third_glyph : 0);
    value = ReadLe32(cursor.bytes);
    return (total + (value >> 17)) & 0xffff;
}

static void SynchronizePathCursor(uint32 source_path, uint32 source_state, uint32 target_path, uint32 target_state, uint32 incoming_fraction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003f5b8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    if (source_path == 0 || source_state == 0 || target_path == 0 || target_state == 0)
        return;
    uint32 source_flags = r_u16(source_state + 2);
    if ((source_flags & 1) == 0)
    {
        uint32 key = VectorPathElapsedTime(source_path, (source_path != 0 && source_state != 0) ? (const uint8 *)psx_addr(source_state, 4) : 0, frame, 0);
        SeekPathCursor(target_path, target_state, key & 0xffff);
        return;
    }
    uint32 source_index = (uint32)r_s16(source_state);
    uint32 source_prefix = PathPrefixDuration(source_path, source_index);
    source_prefix = (uint32)((sint32)(source_prefix << 16) >> 16);
    SeekPathCursor(target_path, target_state, source_prefix & 0xffff);
    uint32 target_index = (uint32)r_s16(target_state);
    uint32 target_prefix = PathPrefixDuration(target_path, target_index);
    target_prefix = (uint32)((sint32)(target_prefix << 16) >> 16);
    uint32 format = r_u8(source_path + 6);
    source_index = (uint32)r_s16(source_state);
    uint32 entries = r_u32(source_path);
    uint32 source_duration = (uint32)r_s16(entries + source_index * (format == 1 ? 10 : 32));
    format = r_u8(target_path + 6);
    target_index = (uint32)r_s16(target_state);
    entries = r_u32(target_path);
    uint32 target_duration = (uint32)r_s16(entries + target_index * (format == 1 ? 10 : 32));
    if (target_duration == 0)
        target_duration = 1;
    uint32 fraction = incoming_fraction;
    if (source_prefix == target_prefix && target_duration == source_duration)
    {
        source_flags = r_u16(source_state + 2);
        uint32 target_flags = r_u16(target_state + 2);
        w_u16(target_state + 2, (source_flags & 0xfffe) | (target_flags & 1));
    }
    else
    {
        source_flags = r_u16(source_state + 2);
        uint32 product = source_duration * (source_flags >> 1);
        uint32 target_flags = r_u16(target_state + 2);
        uint32 numerator = product + ((target_flags >> 1) << 15);
        fraction = numerator / target_duration;
        w_u16(target_state + 2, (target_flags & 1) | (fraction << 1));
    }
    if (fraction > 0x7fff)
    {
        source_flags = r_u16(source_state + 2);
        uint32 product = (source_flags >> 1) * source_duration;
        uint32 distance = product >> 15;
        uint32 key = (distance + source_prefix) & 0xffff;
        SeekPathCursor(target_path, target_state, key);
        format = r_u8(target_path + 6);
        target_index = (uint32)r_s16(target_state);
        entries = r_u32(target_path);
        target_duration = (uint32)r_s16(entries + target_index * (format == 1 ? 10 : 32));
        if (target_duration == 0 || source_duration == 0)
            return;
        uint32 consumed = (distance << 15) / source_duration;
        source_flags = r_u16(source_state + 2);
        uint32 remaining = (source_flags >> 1) - consumed;
        product = remaining * source_duration;
        uint32 converted = product / target_duration;
        uint32 target_flags = r_u16(target_state + 2);
        uint32 numerator = ((target_flags >> 1) << 15) + converted;
        uint32 result = numerator / target_duration;
        w_u16(target_state + 2, (result << 1) | 1);
    }
    else
    {
        uint32 target_flags = r_u16(target_state + 2);
        w_u16(target_state + 2, target_flags | 1);
    }
}

uint32 MoveObjectAlongPath(uint32 object, uint32 paths, uint32 state, uint32 distance, uint32 incoming_fraction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082f30, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    if (state == 0)
        return 0;
    uint32 position_path = r_u32(paths);
    const uint8 *position = AdvancePathByDistance(position_path != 0 ? (const uint8 *)psx_addr(position_path, 8) : 0, distance, (uint8 *)psx_addr(state, 4));
    uint32 failed = 0;
    if (position == 0)
        failed = 1;
    else
    {
        uint32 component = ReadLe16(position);
        w_u16(object + 0x58, component);
        component = ReadLe16(position + 2);
        w_u16(object + 0x5a, component);
        component = ReadLe16(position + 4);
        w_u16(object + 0x5c, component);
        uint32 rotation_path = r_u32(paths + 4);
        if (rotation_path != 0)
        {
            uint32 rotation_state = state + 4;
            position_path = r_u32(paths);
            SynchronizePathCursor(position_path, state, rotation_path, rotation_state, incoming_fraction, frame);
            rotation_path = r_u32(paths + 4);
            uint8 rotation_sample[8];
            if (InterpolatePath(rotation_path, (rotation_path != 0 && rotation_state != 0) ? (uint8 *)psx_addr(rotation_state, 4) : 0, rotation_sample, frame) == 0)
                failed = 1;
            else
            {
                component = ReadLe16(rotation_sample + 0);
                w_u16(object + 0x60, component);
                component = ReadLe16(rotation_sample + 2);
                w_u16(object + 0x62, component);
                component = ReadLe16(rotation_sample + 4);
                w_u16(object + 0x64, component);
            }
        }
    }
    if (failed == 1)
        G3Function800193F8(0x4000, object, frame);
    return failed;
}
