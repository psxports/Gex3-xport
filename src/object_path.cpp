#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 ObjectSlot::ApplyPlacementPathRotation(uint32 no_placement_result)
{
    FUNCTION_MARKER(0x800828d4, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *intro = actor.placement;
    if (intro == 0)
        return no_placement_result;
    const uint16 *src_angles = LevelPlacement::Checked(intro).rotation;
    if (src_angles[0] == 0 && src_angles[1] == 0 && src_angles[2] == 0)
        return 0;
    MATRIX object_matrix;
    SetMatrixScaleFlag(object_matrix, 0);
    BuildRotationMatrix(actor.pose.angles.euler.x, actor.pose.angles.euler.y, actor.pose.angles.euler.z, object_matrix);
    MATRIX intro_matrix;
    SetMatrixScaleFlag(intro_matrix, 0);
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], intro_matrix);
    MulMatrix0(&intro_matrix, &object_matrix, &object_matrix);
    sint16 angles[4];
    MatrixToEulerAngles(object_matrix, angles, 0x15);
    uint32 result = (uint16)angles[0];
    actor.pose.angles.euler.x = (sint16)result;
    result = (uint16)angles[1];
    actor.pose.angles.euler.y = (sint16)result;
    result = (uint16)angles[2];
    actor.pose.angles.euler.z = (sint16)result;
    return result;
}

uint32 ObjectSlot::ResetPath(PathCursor *cursors)
{
    FUNCTION_MARKER(0x80082988, "SLUS_008.06");
    ObjectPathSource source;
    uint32 result = FindPaths(&source);
    if (result == 0)
        return 0;
    ObjectRenderState &actor = this->state.render;
    PathTracks &tracks = PathTracks::FromLevel(result);
    if (cursors == 0)
    {
        result = FindPlacementPathState(source);
        if (result == 0)
            return result;
        cursors = tracks.cursors;
    }
    uint32 pos_channel = tracks.position;
    uint32 rot_channel = tracks.rotation;
    uint32 scale_channel = tracks.scale;
    if (rot_channel != 0)
    {
        cursors[1].ResetRotation(rot_channel);
        sint16 angles[4];
        PathChannel::FromLevel(rot_channel).RotationKey(0).rotation.ToEulerAngles(angles, 0);
        result = (uint16)angles[0];
        actor.pose.angles.euler.x = (sint16)result;
        result = (uint16)angles[1];
        actor.pose.angles.euler.y = (sint16)result;
        result = (uint16)angles[2];
        actor.pose.angles.euler.z = (sint16)result;
        if (source == PathFromModel)
            result = ApplyPlacementPathRotation(result);
    }
    if (pos_channel != 0)
    {
        result = cursors[0].ResetVector(pos_channel);
        if (result != 0)
        {
            const Vector3s &start_pos = PathChannel::FromLevel(pos_channel).VectorKey(0).sample;
            if (source == PathFromModel)
            {
                uint32 base = (uint16)actor.initial_pos.xyz.x;
                uint32 value = (uint16)start_pos.xyz.x;
                actor.pose.pos.xyz.x = (sint16)(base + value);
                base = (uint16)actor.initial_pos.xyz.y;
                value = (uint16)start_pos.xyz.y;
                actor.pose.pos.xyz.y = (sint16)(base + value);
                base = (uint16)actor.initial_pos.xyz.z;
                value = (uint16)start_pos.xyz.z;
                result = base + value;
            }
            else
            {
                result = (uint16)start_pos.xyz.x;
                actor.pose.pos.xyz.x = (sint16)result;
                result = (uint16)start_pos.xyz.y;
                actor.pose.pos.xyz.y = (sint16)result;
                result = (uint16)start_pos.xyz.z;
            }
            actor.pose.pos.xyz.z = (sint16)result;
        }
    }
    if (scale_channel != 0)
    {
        result = cursors[2].ResetVector(scale_channel);
        if (result != 0)
        {
            const Vector3s &start_scale = PathChannel::FromLevel(scale_channel).VectorKey(0).sample;
            result = (uint16)start_scale.xyz.x;
            actor.pose.scale.xyz.x = (sint16)result;
            result = (uint16)start_scale.xyz.y;
            actor.pose.scale.xyz.y = (sint16)result;
            result = (uint16)start_scale.xyz.z;
            actor.pose.scale.xyz.z = (sint16)result;
        }
    }
    return result;
}

uint32 ObjectSlot::StepPathPosition(const PathTracks &tracks, PathCursor *cursors, uint32 direction, ObjectPathSource source)
{
    FUNCTION_MARKER(0x80082b34, "SLUS_008.06");
    uint32 path = tracks.position;
    if (path == 0)
        return 0xffffffff;
    const PathChannel *track = &PathChannel::FromLevel(path);
    const sint16 *point = 0;
    sint16 sample[4];
    if ((sint32)direction > 0)
    {
        point = cursors[0].SampleForward(track, sample);
    }
    else if ((sint32)direction < 0)
    {
        point = cursors[0].SampleBackward(track, sample);
    }
    else
    {
        uint32 result = cursors[0].Interpolate(track, sample);
        if (result != 0)
            point = sample;
    }
    if (point == 0)
        return 1;
    if (source == PathFromModel)
        ApplyRelativePathPosition(point);
    else
    {
        ObjectRenderState &actor = this->state.render;
        actor.pose.pos.xyz.x = point[0];
        actor.pose.pos.xyz.y = point[1];
        actor.pose.pos.xyz.z = point[2];
    }
    return 0;
}

uint32 ObjectSlot::StepPathRotation(const PathTracks &tracks, PathCursor *cursors, uint32 direction, ObjectPathSource source)
{
    FUNCTION_MARKER(0x80082c10, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.render_flags;
    uint32 path = tracks.rotation;
    if ((flags & 2) != 0)
    {
        sint32 x = actor.pose.pos.xyz.x;
        sint32 y = actor.pose.pos.xyz.y;
        sint32 prev_y = actor.prev_pose.pos.xyz.y;
        sint32 prev_x = actor.prev_pose.pos.xyz.x;
        uint32 angle = AngleFromXY((uint32)(y - prev_y), (uint32)(x - prev_x));
        actor.pose.angles.euler.z = (sint16)(angle + 0x400);
        return 0xffffffff;
    }
    if (path == 0)
        return 0xffffffff;
    const PathChannel *track = &PathChannel::FromLevel(path);
    uint32 result = 0;
    if ((sint32)direction > 0)
        result = cursors[1].Advance(track) == 0;
    else if ((sint32)direction < 0)
        result = cursors[1].Retreat(track) == 0;
    if (result != 0)
        return result;
    sint16 angles[4];
    if (cursors[1].Interpolate(track, angles) == 0)
        return 1;
    actor.pose.angles.euler.x = angles[0];
    actor.pose.angles.euler.y = angles[1];
    uint32 angle = (uint16)angles[2];
    actor.pose.angles.euler.z = (sint16)angle;
    if (source == PathFromModel)
        ApplyPlacementPathRotation(angle);
    return 0;
}

uint32 ObjectSlot::StepPathScale(const PathTracks &tracks, PathCursor *cursors, uint32 direction)
{
    FUNCTION_MARKER(0x80082d30, "SLUS_008.06");
    uint32 path = tracks.scale;
    if (path == 0)
        return 0xffffffff;
    const PathChannel *track = &PathChannel::FromLevel(path);
    const sint16 *point = 0;
    sint16 sample[4];
    if ((sint32)direction > 0)
        point = cursors[2].SampleForward(track, sample);
    else if ((sint32)direction < 0)
        point = cursors[2].SampleBackward(track, sample);
    else if (cursors[2].Interpolate(track, sample) != 0)
        point = sample;
    if (point == 0)
        return 1;
    ObjectRenderState &actor = this->state.render;
    actor.pose.scale.xyz.x = point[0];
    actor.pose.scale.xyz.y = point[2];
    actor.pose.scale.xyz.z = point[1];
    return 0;
}

uint32 ObjectSlot::StepPath(PathCursor *cursors, uint32 direction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082de4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    ObjectPathSource source;
    uint32 track_address = FindPaths(&source);
    if (track_address == 0)
        return 0xffffffff;
    if (!cursors && !FindPlacementPathState(source))
        return 0xffffffff;
    PathTracks &tracks = PathTracks::FromLevel(track_address);
    if (!cursors)
        cursors = tracks.cursors;
    uint32 translation = StepPathPosition(tracks, cursors, direction, source);
    uint32 rotation = StepPathRotation(tracks, cursors, direction, source);
    uint32 scale = StepPathScale(tracks, cursors, direction);
    uint32 result = 0xffffffff;
    if (translation != 0xffffffff || rotation != 0xffffffff || scale != 0xffffffff)
        result = translation != 0 && rotation != 0 && scale != 0;
    if (result == 1)
        RunEventScript(0x4000, frame);
    return result;
}

uint32 ObjectSlot::ApplyRelativePathPosition(const sint16 *vector)
{
    FUNCTION_MARKER(0x80083038, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *intro = actor.placement;
    bool rotated = false;
    if (intro != 0)
    {
        const uint16 *rotation = LevelPlacement::Checked(intro).rotation;
        rotated = rotation[0] != 0 || rotation[1] != 0 || rotation[2] != 0;
    }
    if (!rotated)
    {
        uint32 base = (uint16)actor.initial_pos.xyz.x;
        uint32 value = (uint16)vector[0];
        actor.pose.pos.xyz.x = (sint16)(base + value);
        base = (uint16)actor.initial_pos.xyz.y;
        value = (uint16)vector[1];
        actor.pose.pos.xyz.y = (sint16)(base + value);
        base = (uint16)actor.initial_pos.xyz.z;
        value = (uint16)vector[2];
        uint32 result = base + value;
        actor.pose.pos.xyz.z = (sint16)result;
        return result;
    }
    uint32 x_word = (uint16)vector[0];
    uint32 y_word = (uint16)vector[1];
    uint32 z_word = (uint16)vector[2];
    intro = actor.placement;
    MATRIX orientation;
    const uint16 *src_angles = LevelPlacement::Checked(intro).rotation;
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], orientation);
    sint32 x = (sint16)x_word;
    sint32 m00 = orientation.m[0][0];
    sint32 y = (sint16)y_word;
    sint32 m01 = orientation.m[0][1];
    sint32 z = (sint16)z_word;
    sint32 m02 = orientation.m[0][2];
    sint32 m10 = orientation.m[1][0];
    sint32 m11 = orientation.m[1][1];
    sint32 m12 = orientation.m[1][2];
    sint32 m20 = orientation.m[2][0];
    sint32 m21 = orientation.m[2][1];
    sint32 m22 = orientation.m[2][2];
    sint32 transformed_x = ((x * m00) >> 12) + ((y * m01) >> 12) + ((z * m02) >> 12);
    sint32 transformed_y = ((x * m10) >> 12) + ((y * m11) >> 12) + ((z * m12) >> 12);
    sint32 transformed_z = ((x * m20) >> 12) + ((y * m21) >> 12) + ((z * m22) >> 12);
    uint32 base_x = (uint16)actor.initial_pos.xyz.x;
    uint32 base_y = (uint16)actor.initial_pos.xyz.y;
    actor.pose.pos.xyz.x = (sint16)((uint32)transformed_x + base_x);
    uint32 result = (uint16)transformed_y;
    actor.pose.pos.xyz.y = (sint16)(result + base_y);
    result = (uint16)transformed_z;
    uint32 base_z = (uint16)actor.initial_pos.xyz.z;
    result += base_z;
    actor.pose.pos.xyz.z = (sint16)result;
    return result;
}

uint32 ObjectSlot::SeekPath(uint32 selector, PathCursor *cursors)
{
    FUNCTION_MARKER(0x8008321c, "SLUS_008.06");
    ObjectPathSource source;
    uint32 result = FindPaths(&source);
    if (result == 0)
        return 0;
    ObjectRenderState &actor = this->state.render;
    PathTracks &tracks = PathTracks::FromLevel(result);
    if (cursors == 0)
    {
        result = FindPlacementPathState(source);
        if (result == 0)
            return result;
        cursors = tracks.cursors;
    }
    uint32 key = selector;
    result = (uint32)(sint16)(selector & 0xffff);
    if ((sint32)result == -1)
    {
        result = PathDuration();
        key = result;
    }
    uint32 pos_channel = tracks.position;
    uint32 rot_channel = tracks.rotation;
    uint32 scale_channel = tracks.scale;
    if (pos_channel != 0)
    {
        cursors[0].Seek(pos_channel, key & 0xffff);
        sint16 pos_sample[4];
        if (cursors[0].Interpolate(&PathChannel::FromLevel(pos_channel), pos_sample) != 0)
        {
            result = source == PathFromModel;
            if (result != 0)
                result = ApplyRelativePathPosition(pos_sample);
            else
            {
                result = (uint16)pos_sample[0];
                actor.pose.pos.xyz.x = (sint16)result;
                result = (uint16)pos_sample[1];
                actor.pose.pos.xyz.y = (sint16)result;
                result = (uint16)pos_sample[2];
                actor.pose.pos.xyz.z = (sint16)result;
            }
        }
        else
            result = 0;
    }
    if (rot_channel != 0)
    {
        cursors[1].Seek(rot_channel, key & 0xffff);
        sint16 angles[4];
        if (cursors[1].Interpolate(&PathChannel::FromLevel(rot_channel), angles) != 0)
        {
            uint32 components = PathChannel::FromLevel(rot_channel).format == 1 ? 4 : 3;
            for (uint32 axis = 0; axis < components; ++axis)
            {
                actor.pose.angles.component[axis] = angles[axis];
            }
        }
        result = source == PathFromModel;
        if (result != 0)
            result = ApplyPlacementPathRotation(result);
    }
    if (scale_channel != 0)
    {
        cursors[2].Seek(scale_channel, key & 0xffff);
        sint16 scale_sample[4];
        if (cursors[2].Interpolate(&PathChannel::FromLevel(scale_channel), scale_sample) != 0)
        {
            result = (uint16)scale_sample[0];
            actor.pose.scale.xyz.x = (sint16)result;
            result = (uint16)scale_sample[2];
            actor.pose.scale.xyz.y = (sint16)result;
            result = (uint16)scale_sample[1];
            actor.pose.scale.xyz.z = (sint16)result;
        }
        else
            result = 0;
    }
    return result;
}

uint32 ObjectSlot::FindPositionTrack()
{
    FUNCTION_MARKER(0x800833ec, "SLUS_008.06");
    uint32 data = FindPaths(0);
    if (data != 0)
        return PathTracks::FromLevel(data).position;
    return 0;
}

uint32 ObjectSlot::FindRotationTrack()
{
    FUNCTION_MARKER(0x80083424, "SLUS_008.06");
    uint32 track_address = FindPaths(0);
    if (track_address == 0)
        return 0;
    return PathTracks::FromLevel(track_address).rotation;
}

uint32 ObjectSlot::FindPaths(ObjectPathSource *source)
{
    FUNCTION_MARKER(0x8008345c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    if (source != 0)
        *source = PathFromIntro;
    if (actor.placement && actor.placement->paths)
        return actor.placement->paths;
    ObjectSlot *linked = actor.parent;
    if (linked != 0)
    {
        uint32 flags = actor.flags;
        if ((flags & 0x100000) == 0)
        {
            LevelPlacement *intro = ObjectSlot::Checked(linked).state.render.placement;
            if (intro != 0)
            {
                uint32 data = LevelPlacement::Checked(intro).paths;
                if (data != 0)
                {
                    if (source != 0)
                        *source = PathFromLinkedObject;
                    return data;
                }
            }
        }
    }
    uint32 resource = actor.resource;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    if (model == 0)
        return 0;
    uint32 data = level_res.Model(model).paths;
    if (data != 0 && source != 0)
        *source = PathFromModel;
    return data;
}

uint32 ObjectSlot::FindPlacementPathState(ObjectPathSource source)
{
    FUNCTION_MARKER(0x8008354c, "SLUS_008.06");
    if (source != PathFromIntro)
        return 0;
    LevelPlacement &intro = LevelPlacement::Checked(this->state.render.placement);
    uint32 data = intro.paths;
    return data + 0x10;
}

uint32 ObjectSlot::PathDuration()
{
    FUNCTION_MARKER(0x80083578, "SLUS_008.06");
    uint32 data = FindPaths(0);
    if (data == 0)
        return 0;
    const PathTracks &tracks = PathTracks::FromLevel(data);
    uint32 channel = tracks.position;
    bool rotation = false;
    if (channel == 0)
    {
        channel = tracks.rotation;
        rotation = channel != 0;
        if (channel == 0)
        {
            channel = tracks.scale;
            if (channel == 0)
                return 0;
        }
    }
    const PathChannel &path = PathChannel::FromLevel(channel);
    sint32 count = path.count;
    uint32 sum = 0;
    uint32 index = 0;
    if (count > 0)
    {
        do
        {
            uint32 length = (uint16)(rotation ? path.RotationKey(index).duration : path.VectorKey(index).duration);
            ++index;
            sum += length;
        } while ((sint16)(index & 0xffff) < count);
    }
    return (uint32)(sint32)(sint16)(sum & 0xffff);
}
