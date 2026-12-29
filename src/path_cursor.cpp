#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 PathTracks::BoundaryStatus(const PathCursor *state) const
{
    FUNCTION_MARKER(0x8003fae4, "SLUS_008.06");
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 path = axis == 0 ? position : axis == 1 ? rotation : scale;
        if (path != 0 && (sint16)result == 0)
            result = state[axis].BoundaryStatus(path);
    }
    return (uint32)(sint32)(sint16)result;
}

uint32 PathCursor::ConvertTime(const PathChannel &track, uint32 mode, uint32 *converted_product)
{
    FUNCTION_MARKER(0x8003f4a0, "SLUS_008.06");
    uint32 result = time_and_mode & 1;
    if ((result != 0 && mode != 0) || (result == 0 && mode == 0))
        return result;
    if ((time_and_mode & 0xfffe) != 0)
    {
        sint32 index = (sint16)seg;
        uint32 duration = (uint32)track.Duration(index);
        if (mode == 0 || duration != 0)
        {
            uint32 flags = time_and_mode;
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
            time_and_mode = (uint16)((flags & 1) | (converted << 1));
        }
    }
    uint32 flags = time_and_mode;
    result = mode != 0 ? flags | 1 : flags & 0xfffe;
    time_and_mode = (uint16)(result);
    return result;
}

uint32 PathCursor::Seek(uint32 channel, uint32 key)
{
    FUNCTION_MARKER(0x8003f93c, "SLUS_008.06");
    uint32 flags = time_and_mode;
    seg = 0;
    time_and_mode = (uint16)(flags & 1);
    if (channel == 0)
        return 0xffffffff;
    const PathChannel &path = PathChannel::FromLevel(channel);
    uint32 total = 0;
    if ((key & 0xffff) != 0)
    {
        for (;;)
        {
            sint32 index = (sint16)seg;
            sint32 count = path.count;
            if (index >= count)
                break;
            uint32 difference = key - total;
            sint32 remaining = (sint16)(difference & 0xffff);
            sint32 length = path.Duration(index);
            if (remaining < length)
            {
                flags = time_and_mode;
                time_and_mode = (uint16)((flags & 1) | (difference << 1));
                break;
            }
            total = (total & 0xffff) + (uint32)length;
            sint32 numerator = index + 1;
            sint32 remainder = count == 0 ? numerator : numerator % count;
            seg = (uint16)remainder;
            if ((total & 0xffff) >= (key & 0xffff))
                break;
        }
    }
    flags = time_and_mode;
    time_and_mode = (uint16)(flags & 0xfffe);
    return 0;
}

uint32 PathCursor::BoundaryStatus(uint32 path) const
{
    FUNCTION_MARKER(0x8003fa8c, "SLUS_008.06");
    uint32 flags = time_and_mode;
    if ((flags & 0xfffe) == 0)
    {
        if ((sint16)seg == 0)
            return 0xffffffff;
    }
    flags = time_and_mode;
    sint32 count = PathChannel::FromLevel(path).count;
    if ((sint32)(flags >> 1) != count - 1)
        return 0;
    return (sint16)seg == 0;
}

uint32 PathCursor::ResetRotation(uint32 channel)
{
    FUNCTION_MARKER(0x8003fb7c, "SLUS_008.06");
    if (channel == 0)
        return 0;
    Clear();
    return PathChannel::FromLevel(channel).points + 2;
}

uint32 PathCursor::ResetVector(uint32 channel)
{
    FUNCTION_MARKER(0x8003fbb0, "SLUS_008.06");
    if (channel == 0)
        return 0;
    Clear();
    return PathChannel::FromLevel(channel).points + 2;
}

uint32 Quat16::ToEulerAngles(sint16 (&output)[4], uint32 order) const
{
    FUNCTION_MARKER(0x80020258, "SLUS_008.06");
    MATRIX matrix;
    ToMatrix(matrix);
    return MatrixToEulerAngles(matrix, output, order);
}

uint32 Quat16::ToMatrix(MATRIX &matrix) const
{
    FUNCTION_MARKER(0x80020608, "SLUS_008.06");
    sint32 w = xyzw.w;
    sint32 x = xyzw.x;
    sint32 y = xyzw.y;
    sint32 z = xyzw.z;
    sint32 wx = (w * x) >> 11;
    sint32 wy = (w * y) >> 11;
    sint32 wz = (w * z) >> 11;
    sint32 xx = (x * x) >> 11;
    sint32 xy = (x * y) >> 11;
    sint32 yy = (y * y) >> 11;
    sint32 zz = (z * z) >> 11;
    sint32 xz = (x * z) >> 11;
    sint32 yz = (y * z) >> 11;
    matrix.m[0][0] = ((uint16)(ONE - (yy + zz)));
    matrix.m[0][1] = ((uint16)(xy - wz));
    matrix.m[1][0] = ((uint16)(xy + wz));
    matrix.m[1][1] = ((uint16)(ONE - (xx + zz)));
    matrix.m[0][2] = ((uint16)(xz + wy));
    matrix.m[2][0] = ((uint16)(xz - wy));
    matrix.m[2][2] = ((uint16)(ONE - (xx + yy)));
    uint32 result = (yz - wx);
    matrix.m[1][2] = ((uint16)result);
    matrix.m[2][1] = ((uint16)(yz + wx));
    return result;
}

uint32 Quat16::InterpolateTo(uint32 alpha, const Quat16 &end_quat, Quat16 &output, uint32 turns) const
{
    FUNCTION_MARKER(0x80020714, "SLUS_008.06");
    uint32 dot = 0;
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        sint32 start_component = component[axis];
        sint32 end_component = end_quat.component[axis];
        dot += (start_component * end_component);
    }
    uint32 cosine = ((sint32)dot >> 12);
    bool negate_end = (sint16)(cosine & 0xffff) < 0;
    if (negate_end)
        cosine = 0 - cosine;
    cosine = ((sint16)(cosine & 0xffff));
    uint32 start_weight = ONE - alpha;
    uint32 end_weight = alpha;
    if (ONE - (sint32)cosine > 0)
    {
        uint32 angle_word = AngleFromCosine(cosine);
        uint32 angle = ((sint16)(angle_word & 0xffff));
        uint32 phase_word = angle_word + (turns << 12);
        uint32 sine = FixedSine(angle);
        uint32 phase = ((sint16)(phase_word & 0xffff));
        uint32 interpolation_angle = ((sint32)(alpha * phase) >> 12);
        uint32 start_s = FixedSine(angle - interpolation_angle);
        sint32 numerator = (start_s << 12);
        sint32 denominator = (sint16)(sine & 0xffff);
        if (denominator == 0)
            start_weight = numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == -2147483647 - 1 && denominator == -1)
            start_weight = 0x80000000;
        else
            start_weight = (uint32)(numerator / denominator);
        uint32 end_s = FixedSine(interpolation_angle);
        numerator = (end_s << 12);
        if (denominator == 0)
            end_weight = numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == -2147483647 - 1 && denominator == -1)
            end_weight = 0x80000000;
        else
            end_weight = (uint32)(numerator / denominator);
    }
    if (negate_end)
        end_weight = 0 - end_weight;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 start_component = component[axis];
        uint32 end_component = end_quat.component[axis];
        uint32 start_term = ((sint32)(start_weight * start_component) >> 12);
        uint32 end_term = ((sint32)(end_weight * end_component) >> 12);
        output.component[axis] = ((uint16)(start_term + end_term));
    }
    uint32 start_component = xyzw.w;
    uint32 end_component = end_quat.xyzw.w;
    uint32 start_term = ((sint32)(start_weight * start_component) >> 12);
    uint32 end_term = ((sint32)(end_weight * end_component) >> 12);
    uint32 w_word = start_term + end_term;
    sint32 w = (sint16)(w_word & 0xffff);
    uint32 sqs = (w * w);
    sint32 x = output.xyzw.x;
    sqs += (x * x);
    sint32 y = output.xyzw.y;
    sqs += (y * y);
    sint32 z = output.xyzw.z;
    uint32 z_sq = (z * z);
    output.component[3] = (sint16)w;
    sqs += z_sq;
    sqs += 2048;
    uint32 length = FixedSquareRoot12((uint32)((sint32)sqs >> 12));
    uint32 quotients[4];
    const uint32 normalization_order[4] = {3, 0, 1, 2};
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        sint32 value = output.component[normalization_order[axis]];
        sint32 numerator = ((uint32)value << 12);
        if (length == 0)
            quotients[axis] = numerator < 0 ? 1 : 0xffffffff;
        else
            quotients[axis] = (uint32)(numerator / (sint32)length);
    }
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        output.component[normalization_order[axis]] = ((uint16)quotients[axis]);
    }
    return length;
}

const sint16 *PathCursor::SampleForward(const PathChannel *channel, sint16 (&output)[4])
{
    FUNCTION_MARKER(0x8003fc34, "SLUS_008.06");
    if (Advance(channel) == 0)
        return 0;
    return Interpolate(channel, output) != 0 ? output : 0;
}

const sint16 *PathCursor::SampleBackward(const PathChannel *channel, sint16 (&output)[4])
{
    FUNCTION_MARKER(0x8003fc94, "SLUS_008.06");
    if (Retreat(channel) == 0)
        return 0;
    return Interpolate(channel, output) != 0 ? output : 0;
}

uint32 PathCursor::Interpolate(const PathChannel *channel, sint16 (&output)[4]) const
{
    FUNCTION_MARKER(0x80041008, "SLUS_008.06");
    if (channel == 0)
        return 0;
    uint32 format = channel->format;
    sint32 index = (sint16)seg;
    sint32 count = channel->count;
    if (index >= count || index < 0)
        return 0;
    Quat16 rotation;
    sint32 duration = 0x8000;
    uint32 flags = time_and_mode;
    if ((flags & 1) == 0)
    {
        duration = channel->Duration(index);
    }
    uint32 fraction = 0;
    if (duration != 0)
        fraction = time_and_mode;
    if (duration != 0 && (fraction & 0xfffe) != 0)
    {
        if (format == 1)
        {
            sint32 numerator = (sint32)((fraction >> 1) << 12);
            uint32 alpha = (uint32)(numerator / duration);
            index = (sint16)seg;
            const RotationPathKey &start_rot_key = channel->RotationKey(index);
            const RotationPathKey &end_rot_key = channel->RotationKey(index + 1);
            start_rot_key.rotation.InterpolateTo(alpha, end_rot_key.rotation, rotation, 0);
        }
        else
        {
            sint32 numerator = (sint32)((fraction >> 1) << 15);
            uint32 alpha = (uint32)(numerator / duration);
            index = (sint16)seg;
            channel->VectorKey(index).InterpolateHermitePoint(output, alpha, alpha != 0 ? &channel->VectorKey(index + 1) : 0);
        }
    }
    else if (format == 1)
    {
        index = (sint16)seg;
        const RotationPathKey &key = channel->RotationKey(index);
        rotation = key.rotation;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            index = (sint16)seg;
            output[axis] = channel->VectorKey(index).sample.component[axis];
        }
    }
    if (format == 1)
    {
        rotation.ToEulerAngles(output, 0x15);
    }
    return 1;
}

uint32 PathCursor::Advance(const PathChannel *channel)
{
    FUNCTION_MARKER(0x80041230, "SLUS_008.06");
    if (channel == 0)
        return 0;
    sint32 index = (sint16)seg;
    sint32 count = channel->count;
    if (index >= count)
        return 0;
    sint32 duration = channel->Duration(index);
    ConvertTime(*channel, 0, 0);
    uint32 flags = time_and_mode;
    uint32 advanced = (flags & 1) | ((flags & 0xfffe) + 2);
    time_and_mode = (uint16)(advanced);
    if ((sint32)((advanced & 0xffff) >> 1) < duration)
        return 1;
    uint32 next = seg;
    flags = time_and_mode;
    seg = (uint16)(next + 1);
    time_and_mode = (uint16)(flags & 1);
    count = channel->count;
    index = (sint16)seg;
    uint32 unsigned_count = (uint16)channel->count;
    sint32 last = count - 1;
    if (index < last)
        return 1;
    uint32 result = index <= last;
    uint32 path_flags = channel->flags;
    seg = (uint16)((path_flags & 6) != 0 ? 0 : unsigned_count - 1);
    return result;
}

uint32 PathCursor::Retreat(const PathChannel *channel)
{
    FUNCTION_MARKER(0x8004136c, "SLUS_008.06");
    if (channel == 0)
        return 0;
    ConvertTime(*channel, 0, 0);
    sint32 index = (sint16)seg;
    sint32 count = channel->count;
    if (index >= count)
        return 0;
    uint32 flags = time_and_mode;
    uint32 ticks = flags & 0xfffe;
    if (ticks != 0)
    {
        time_and_mode = (uint16)((flags & 1) | (ticks - 2));
        return 1;
    }
    index = (sint16)seg;
    uint32 previous = seg - 1;
    if (index <= 0)
    {
        uint32 path_flags = channel->flags;
        if ((path_flags & 6) == 0)
        {
            flags = time_and_mode;
            seg = (uint16)(0);
            time_and_mode = (uint16)(flags & 1);
            return 0;
        }
        previous = (uint16)channel->count - 2;
    }
    seg = (uint16)(previous);
    sint32 duration = channel->Duration((sint16)previous);
    flags = time_and_mode;
    time_and_mode = (uint16)((flags & 1) | (((uint32)duration - 1) << 1));
    return 1;
}
