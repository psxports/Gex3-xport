#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

uint32 VectorPathKey::InterpolateHermitePoint(sint16 output[3], uint32 alpha, const VectorPathKey *end_key) const
{
    FUNCTION_MARKER(0x8003f290, "SLUS_008.06");
    if (alpha == 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output[axis] = this->sample.component[axis];
        }
        return (uint16)output[2];
    }
    uint32 a_sq = (uint32)((sint32)(alpha * alpha) >> 15);
    uint32 a_cube = (uint32)((sint32)(a_sq * alpha) >> 15);
    uint32 start_weight = (a_cube << 1) - ((a_sq << 1) + a_sq) + 0x8000;
    uint32 end_weight = (a_sq << 1) - (a_cube << 1) + a_sq;
    uint32 out_weight = a_cube - (a_sq << 1) + alpha;
    uint32 in_weight = a_cube - a_sq;
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 start_pos = (uint32)this->sample.component[axis];
        uint32 end_pos = (uint32)end_key->sample.component[axis];
        uint32 out_tangent = this->outgoing.component[axis];
        uint32 in_tangent = end_key->incoming.component[axis];
        uint32 sum = start_pos * start_weight + end_pos * end_weight;
        sum += out_tangent * out_weight;
        sum += in_tangent * in_weight;
        result = (uint32)((sint32)sum >> 15);
        output[axis] = (sint16)(uint16)result;
    }
    return result;
}

uint32 PathChannel::PrefixDuration(uint32 limit) const
{
    FUNCTION_MARKER(0x8003f400, "SLUS_008.06");
    uint32 sum = 0;
    if (count <= 0)
        return 0;
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 index = 0;
    do
    {
        if ((sint16)(index & 0xffff) >= signed_limit)
            break;
        uint32 value = (uint16)Duration((sint32)index);
        sum += value;
        ++index;
    } while ((sint16)(index & 0xffff) < count);
    return (uint32)(sint32)(sint16)(sum & 0xffff);
}

void PathCursor::Synchronize(const PathChannel &src_path, const PathCursor &source, uint32 target_path, uint32 incoming_fraction)
{
    FUNCTION_MARKER(0x8003f5b8, "SLUS_008.06");
    if (target_path == 0)
        return;
    uint32 src_flags = source.time_and_mode;
    if ((src_flags & 1) == 0)
    {
        uint32 key = source.VectorElapsedTime(&src_path, 0, 0);
        Seek(target_path, key & 0xffff);
        return;
    }
    uint32 src_idx = (uint32)(sint16)source.seg;
    uint32 src_prefix = src_path.PrefixDuration(src_idx);
    src_prefix = (uint32)((sint32)(src_prefix << 16) >> 16);
    Seek(target_path, src_prefix & 0xffff);
    uint32 target_idx = (uint32)(sint16)seg;
    const PathChannel &target = PathChannel::FromLevel(target_path);
    uint32 target_prefix = target.PrefixDuration(target_idx);
    target_prefix = (uint32)((sint32)(target_prefix << 16) >> 16);
    src_idx = (uint32)(sint16)source.seg;
    uint32 src_duration = (uint32)src_path.Duration((sint32)src_idx);
    target_idx = (uint32)(sint16)seg;
    uint32 target_duration = (uint32)target.Duration((sint32)target_idx);
    if (target_duration == 0)
        target_duration = 1;
    uint32 fraction = incoming_fraction;
    if (src_prefix == target_prefix && target_duration == src_duration)
    {
        src_flags = source.time_and_mode;
        uint32 target_flags = time_and_mode;
        time_and_mode = (uint16)((src_flags & 0xfffe) | (target_flags & 1));
    }
    else
    {
        src_flags = source.time_and_mode;
        uint32 product = src_duration * (src_flags >> 1);
        uint32 target_flags = time_and_mode;
        uint32 numerator = product + ((target_flags >> 1) << 15);
        fraction = numerator / target_duration;
        time_and_mode = (uint16)((target_flags & 1) | (fraction << 1));
    }
    if (fraction > 0x7fff)
    {
        src_flags = source.time_and_mode;
        uint32 product = (src_flags >> 1) * src_duration;
        uint32 distance = product >> 15;
        uint32 key = (distance + src_prefix) & 0xffff;
        Seek(target_path, key);
        target_idx = (uint32)(sint16)seg;
        target_duration = (uint32)target.Duration((sint32)target_idx);
        if (target_duration == 0 || src_duration == 0)
            return;
        uint32 consumed = (distance << 15) / src_duration;
        src_flags = source.time_and_mode;
        uint32 remaining = (src_flags >> 1) - consumed;
        product = remaining * src_duration;
        uint32 converted = product / target_duration;
        uint32 target_flags = time_and_mode;
        uint32 numerator = ((target_flags >> 1) << 15) + converted;
        uint32 result = numerator / target_duration;
        time_and_mode = (uint16)((result << 1) | 1);
    }
    else
    {
        uint32 target_flags = time_and_mode;
        time_and_mode = (uint16)(target_flags | 1);
    }
}

uint32 PathCursor::VectorElapsedTime(const PathChannel *path, uint32 text_dst, TextFormatOperands *operands) const
{
    FUNCTION_MARKER(0x8003f8a4, "SLUS_008.06");
    if (path == 0)
        return 0xffff;
    uint32 value = Packed();
    PathCursor cursor = *this;
    uint32 count = (uint32)(sint16)seg;
    uint32 index = 0;
    uint32 total = 0;
    if (count != 0)
    {
        do
        {
            uint32 span = (uint16)path->VectorKey((sint32)index).duration;
            ++index;
            total += span;
        } while (index < count);
    }
    cursor.seg = (uint16)index;
    if (operands != 0)
    {
        operands->fmt_arg0 = text_dst;
        operands->fmt_arg1 = 0;
        operands->fmt_arg2 = value;
    }
    cursor.ConvertTime(*path, 0, operands != 0 ? &operands->fmt_arg2 : 0);
    return (total + (cursor.time_and_mode >> 1)) & 0xffff;
}

const VectorPathKey *PathCursor::SeekLastPoint(const PathChannel *path)
{
    FUNCTION_MARKER(0x8003FBE4, "SLUS_008.06");
    if (path == 0)
        return 0;
    uint32 fraction = time_and_mode & 1;
    time_and_mode = (uint16)fraction;
    uint32 count = (uint16)path->count;
    fraction = time_and_mode & 0xfffe;
    seg = (uint16)(count - 1);
    time_and_mode = (uint16)fraction;
    uint32 sample_seg = (uint32)(sint16)seg;
    return &path->VectorKey((sint32)sample_seg);
}

const sint16 *PathCursor::AdvanceByDistance(const PathChannel *path, uint32 distance)
{
    FUNCTION_MARKER(0x80040B70, "SLUS_008.06");
    uint32 stride = 0xfffffe00;
    if ((sint32)distance > 0)
        stride = 0x200;
    if (path == 0)
        return 0;
    uint32 requested = distance;
    if (requested == 0)
        return 0;
    uint32 fraction = time_and_mode >> 1;
    uint32 sample_seg = (uint32)(sint16)seg;
    sint32 count = path->count;
    bool crossed = false;
    uint32 last_len = 0;
    if ((sint32)sample_seg >= count - 1)
    {
        uint32 flags = path->flags;
        if ((flags & 6) != 0)
        {
            fraction = 0;
            sample_seg = 0;
        }
        else
        {
            requested = distance;
            if ((sint32)requested > 0)
            {
                const VectorPathKey &endpoint = *SeekLastPoint(path);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    game_progress.path_distance_result.component[axis] = endpoint.sample.component[axis];
                }
                // the endpoint copy includes the low half of the first tangent
                game_progress.path_distance_result.xyz.aux = (sint16)(uint16)endpoint.outgoing.xyz.x;
                return game_progress.path_distance_result.component;
            }
        }
    }
    sint16 cur_point[3];
    uint16 prev_point[3];
    uint32 accumulated = 0;
    sint32 start_key_idx = (sint16)sample_seg;
    sint32 end_key_idx = start_key_idx + 1;
    if (fraction == 0)
    {
        const VectorPathKey &node = path->VectorKey(start_key_idx);
        for (uint32 index = 0; index < 3; ++index)
        {
            cur_point[index] = node.sample.component[index];
        }
    }
    else
    {
        uint32 alpha = fraction << 15;
        if ((sint32)alpha < 0)
            alpha += 0x7fff;
        path->VectorKey(start_key_idx).InterpolateHermitePoint(cur_point, (uint32)((sint32)alpha >> 15), ((uint32)((sint32)alpha >> 15)) != 0 ? &path->VectorKey(end_key_idx) : 0);
    }
    requested = distance;
    uint32 mag = (sint32)requested < 0 ? 0u - requested : requested;
    fraction += stride;
    bool finished = false;
    for (;;)
    {
        crossed = false;
        accumulated += last_len;
        for (uint32 index = 0; index < 3; ++index)
        {
            prev_point[index] = (uint16)cur_point[index];
        }
        for (;;)
        {
            sint32 sample_node = 0;
            bool copy_node = false;
            bool end_node = false;
            uint32 end_seg = 0;
            requested = distance;
            if ((sint32)requested > 0 && (sint32)fraction > 0x7fff)
            {
                crossed = true;
                sample_seg += 1;
                count = path->count;
                uint32 unsigned_count = (uint16)path->count;
                bool inside = (sint32)(sint16)sample_seg < count - 1;
                fraction = 0;
                if (!inside)
                {
                    uint32 flags = path->flags;
                    sample_seg = 0;
                    if ((flags & 6) == 0)
                    {
                        sample_node = end_key_idx;
                        copy_node = true;
                        end_node = true;
                        end_seg = unsigned_count - 1;
                    }
                }
                if (!end_node)
                {
                    start_key_idx = end_key_idx;
                    sample_node = start_key_idx;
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
                        sample_seg -= 1;
                        crossed = true;
                        if ((sint32)(sample_seg << 16) < 0)
                        {
                            uint32 flags = path->flags;
                            if ((flags & 6) == 0)
                            {
                                fraction = 0;
                                sample_seg = 0;
                                finished = true;
                                break;
                            }
                            sample_seg = (uint16)path->count - 2;
                        }
                        end_key_idx = start_key_idx;
                        start_key_idx = (sint16)sample_seg;
                    }
                    else if (fraction == 0)
                    {
                        sample_node = start_key_idx;
                        copy_node = true;
                    }
                }
            }
            if (copy_node)
            {
                const VectorPathKey &node = path->VectorKey(sample_node);
                for (uint32 index = 0; index < 3; ++index)
                {
                    cur_point[index] = node.sample.component[index];
                }
                if (end_node)
                {
                    sample_seg = end_seg;
                    finished = true;
                    break;
                }
                if ((sint32)requested > 0)
                    end_key_idx = (sint16)sample_seg;
            }
            else
            {
                uint32 alpha = fraction << 15;
                if ((sint32)alpha < 0)
                    alpha += 0x7fff;
                path->VectorKey(start_key_idx).InterpolateHermitePoint(cur_point, (uint32)((sint32)alpha >> 15), ((uint32)((sint32)alpha >> 15)) != 0 ? &path->VectorKey(end_key_idx) : 0);
            }
            uint32 deltas[3];
            uint32 squared = 0;
            for (uint32 index = 0; index < 3; ++index)
            {
                uint32 previous = prev_point[index];
                uint32 current = (uint16)cur_point[index];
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
            uint32 root = FixedSquareRoot12(squared << 12);
            last_len = (uint32)((sint32)root >> 12);
            uint32 travelled = accumulated + last_len;
            uint32 error = travelled - mag;
            if ((sint32)error < 0)
                error = 0u - error;
            if ((sint32)error <= 2)
            {
                finished = true;
                break;
            }
            fraction += stride;
            if ((sint32)mag >= (sint32)travelled)
                break;
            uint32 stride_mag = (sint32)stride < 0 ? 0u - stride : stride;
            fraction -= stride;
            if ((sint32)stride_mag < 3)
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
    uint32 packed_fraction = time_and_mode;
    seg = (uint16)sample_seg;
    time_and_mode = (uint16)((packed_fraction & 1) | (fraction << 1));
    for (uint32 index = 0; index < 3; ++index)
    {
        game_progress.path_distance_result.component[index] = cur_point[index];
    }
    return crossed ? 0 : game_progress.path_distance_result.component;
}

uint32 ObjectSlot::MoveAlongPath(PathTracks *tracks, uint32 distance, uint32 incoming_fraction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082f30, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x30;
    if (!tracks)
        return 0;
    const PathChannel *pos_path = PathChannel::Optional(tracks->position);
    const sint16 *position = tracks->cursors[0].AdvanceByDistance(pos_path, distance);
    uint32 failed = 0;
    if (position == 0)
        failed = 1;
    else
    {
        uint32 component = (uint16)position[0];
        actor.pose.pos.xyz.x = (sint16)component;
        component = (uint16)position[1];
        actor.pose.pos.xyz.y = (sint16)component;
        component = (uint16)position[2];
        actor.pose.pos.xyz.z = (sint16)component;
        uint32 rot_path = tracks->rotation;
        if (rot_path != 0)
        {
            PathCursor *rot_state = &tracks->cursors[1];
            rot_state->Synchronize(*pos_path, tracks->cursors[0], rot_path, incoming_fraction);
            rot_path = tracks->rotation;
            sint16 rot_sample[4];
            if (rot_state->Interpolate(PathChannel::Optional(rot_path), rot_sample) == 0)
                failed = 1;
            else
            {
                component = (uint16)rot_sample[0];
                actor.pose.angles.euler.x = (sint16)component;
                component = (uint16)rot_sample[1];
                actor.pose.angles.euler.y = (sint16)component;
                component = (uint16)rot_sample[2];
                actor.pose.angles.euler.z = (sint16)component;
            }
        }
    }
    if (failed == 1)
        RunEventScript(0x4000, frame);
    return failed;
}
