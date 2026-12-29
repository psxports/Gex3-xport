#include <stdlib.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_resources.h"

struct CameraPathSample
{
    uint32 cursor;
    Vector3s position;
    uint32 score;
};

struct CameraPathTarget;
typedef uint32 (CameraPathTarget::*CameraPathScore)(const sint16 (&position)[3]) const;

struct CameraPathSearch
{
    CameraPathSample best;
    CameraPathSample after;
    CameraPathSample before;

    void SearchRange(const PathChannel &path, CameraPathScore score_point, const CameraPathTarget &target, uint32 step, uint32 lower, uint32 upper);
};

struct CameraPathTarget
{
    uint32 radius;
    uint16 focus[3];
    uint16 previous[3];

    CameraPathSample Search(const PathChannel &path, CameraPathScore score_point) const;
    uint32 ScoreCameraProximity(const sint16 (&position)[3]) const;
    uint32 ScoreCameraRadius(const sint16 (&position)[3]) const;
    uint32 ScoreCameraRadiusPenalty(const sint16 (&position)[3], uint32 sq_focus_x) const;
};

void CameraPathSearch::SearchRange(const PathChannel &path, CameraPathScore score_point, const CameraPathTarget &target, uint32 step, uint32 lower, uint32 upper)
{
    FUNCTION_MARKER(0x8003FCF4, "SLUS_008.06");
    bool prev_best = false;
    best.cursor = 0xfffeffffu;
    best.position.xyz.x = 0;
    best.position.xyz.y = 0;
    best.position.xyz.z = 0;
    best.score = 0x7fffffff;
    after = best;
    before = best;
    CameraPathSample prev_candidate = before;
    sint16 candidate[3] = {};
    uint32 fraction = (uint16)(lower >> 16) >> 1;
    uint32 seg = (uint32)(sint16)lower;
    sint32 upper_seg = (sint16)upper;
    uint16 cur_step = (uint16)step;
    if (upper_seg < (sint32)seg)
        return;
    for (;;)
    {
        if ((sint32)fraction <= 0x7fff)
        {
            sint32 signed_seg = (sint16)seg;
            const VectorPathKey &start_key = path.VectorKey(signed_seg);
            for (;;)
            {
                // camera traversal uses the segment and the 15-bit fraction only
                uint32 packed = (uint16)seg | (fraction << 17);
                if ((packed & 0xfffe0000) == 0)
                {
                    candidate[0] = start_key.sample.xyz.x;
                    candidate[1] = start_key.sample.xyz.y;
                    candidate[2] = start_key.sample.xyz.z;
                }
                else
                {
                    uint32 alpha = (packed >> 17) << 15;
                    if ((sint32)alpha < 0)
                        alpha += 0x7fff;
                    start_key.InterpolateHermitePoint(candidate, alpha >> 15, (alpha >> 15) != 0 ? &path.VectorKey(signed_seg + 1) : 0);
                }
                uint32 score = (target.*score_point)(candidate);
                CameraPathSample current = {packed, {{candidate[0], candidate[1], candidate[2]}}, score};
                if (prev_best)
                {
                    prev_best = false;
                    after = current;
                }
                if ((sint32)score < (sint32)best.score)
                {
                    prev_best = true;
                    before = prev_candidate;
                    best = current;
                    after.cursor |= 0xffffu;
                }
                upper_seg = (sint16)upper;
                fraction += (uint32)(sint16)cur_step;
                if (signed_seg >= upper_seg)
                {
                    uint32 upper_fraction = (uint16)(upper >> 16) >> 1;
                    if ((sint32)fraction >= (sint32)upper_fraction)
                        break;
                }
                prev_candidate = current;
                if ((sint32)fraction > 0x7fff)
                    break;
            }
        }
        seg += 1;
        upper_seg = (sint16)upper;
        fraction = 0;
        if (upper_seg < (sint32)(sint16)seg)
            break;
    }
}

CameraPathSample CameraPathTarget::Search(const PathChannel &path, CameraPathScore score_point) const
{
    FUNCTION_MARKER(0x8004002C, "SLUS_008.06");
    CameraPathSearch search;
    uint32 lower = 0;
    uint32 count = (uint16)path.count;
    uint32 upper = (uint16)(count - 1);
    search.SearchRange(path, score_point, *this, 0x666, lower, upper);
    const CameraPathSample &best = search.best;
    const CameraPathSample &after = search.after;
    const CameraPathSample &before = search.before;
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        if ((sint16)before.cursor < 0)
        {
            lower = best.cursor;
            upper = after.cursor;
        }
        else
        {
            lower = before.cursor;
            upper = (sint16)after.cursor < 0 ? best.cursor : after.cursor;
        }
        search.SearchRange(path, score_point, *this, pass == 0 ? 0x199 : 40, lower, upper);
    }
    return best;
}

uint32 CameraPathTarget::ScoreCameraProximity(const sint16 (&position)[3]) const
{
    FUNCTION_MARKER(0x8004F85C, "SLUS_008.06");
    sint32 x = (sint16)(this->focus[0] - position[0]);
    sint32 y = (sint16)(this->focus[1] - position[1]);
    return (uint32)(x * x) + (uint32)(y * y);
}

uint32 CameraPathTarget::ScoreCameraRadius(const sint16 (&position)[3]) const
{
    FUNCTION_MARKER(0x8004FAAC, "SLUS_008.06");
    uint32 coord = (uint16)position[0];
    uint32 prior_coordinate = this->focus[0];
    uint32 delta_x = coord - prior_coordinate;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    return ScoreCameraRadiusPenalty(position, squared_x);
}

uint32 CameraPathTarget::ScoreCameraRadiusPenalty(const sint16 (&position)[3], uint32 sq_focus_x) const
{
    FUNCTION_MARKER(0x8004FAC8, "SLUS_008.06");
    uint32 coord = (uint16)position[1];
    uint32 prior_coordinate = this->focus[1];
    uint32 delta_y = coord - prior_coordinate;
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    uint32 desired_radius = this->radius;
    uint32 sq_desired_radius = desired_radius * desired_radius;
    coord = (uint16)position[0];
    prior_coordinate = this->previous[0];
    uint32 delta_x = coord - prior_coordinate;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    prior_coordinate = this->previous[1];
    coord = (uint16)position[1];
    delta_y = coord - prior_coordinate;
    desired_radius = this->radius;
    sint64 product = (sint64)(sint32)desired_radius * 0x55555556;
    uint32 high_product = (uint32)(product >> 32);
    y = (sint16)delta_y;
    uint32 sq_second_y = (uint32)(y * y);
    uint32 sign = (uint32)((sint32)desired_radius >> 31);
    uint32 radius_third = high_product - sign;
    uint32 radius_third_sq = radius_third * radius_third;
    uint32 result = sq_focus_x + squared_y - sq_desired_radius;
    if ((sint32)result < 0)
        result = 0u - result;
    uint32 second_distance = squared_x + sq_second_y;
    uint32 half = desired_radius - sign;
    if ((sint32)radius_third_sq < (sint32)second_distance)
    {
        half = (uint32)((sint32)half >> 1);
        result += half * half;
    }
    return result;
}

uint32 CameraPose::PathHeading() const
{
    FUNCTION_MARKER(0x80040220, "SLUS_008.06");
    uint32 x = 0u - position[0];
    uint32 y = 0u - position[1];
    uint32 result = AngleFromXY((uint32)(sint16)y, (uint32)(sint16)x);
    return (uint32)(sint16)result;
}

uint32 PathCamera::Reset()
{
    FUNCTION_MARKER(0x8004F764, "SLUS_008.06");
    this->cursor.Clear();
    this->resource = 0;
    this->radius = 0;
    return 0x800a22f8;
}

uint32 PathCamera::GetPose(CameraPose &pose)
{
    FUNCTION_MARKER(0x8004F790, "SLUS_008.06");
    uint32 path_reference = this->reference;
    if (!path_reference)
        abort();
    uint32 x = game_progress.camera_tracking.position[0];
    uint32 y = game_progress.camera_tracking.position[1];
    uint32 z = game_progress.camera_tracking.position[2];
    uint16 focus[3];
    focus[0] = (uint16)x;
    focus[1] = (uint16)y;
    focus[2] = (uint16)z;
    uint32 path = PathTracks::FromLevel(path_reference).position;
    this->SelectPosition(pose.position, path, focus, 0xffffffff);
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coord = focus[index];
        pose.pivot[index] = (uint16)coord;
    }
    uint32 result = ComputeDirectionAndDistance(pose.angles, pose.pivot, pose.position);
    pose.distance = result;
    return result;
}

uint32 PathCamera::Initialize()
{
    FUNCTION_MARKER(0x8004F8C8, "SLUS_008.06");
    this->Reset();
    uint32 path = this->resource;
    if (path == 0)
    {
        uint32 path_reference = this->reference;
        if (path_reference != 0)
        {
            path = PathTracks::FromLevel(path_reference).position;
            this->resource = path;
        }
        path = this->resource;
        if (path == 0)
            return path;
    }
    path = this->resource;
    this->cursor.time_and_mode |= 1;
    CameraPathTarget score_context = {0};
    game_progress.camera_aim.CopyPosition(score_context.focus);
    const CameraPathSample sel = score_context.Search(PathChannel::FromLevel(path), &CameraPathTarget::ScoreCameraProximity);
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    this->cursor.SetPacked(sel.cursor);
    uint32 coord = (uint16)game_progress.camera_aim.position.xyz.x;
    const ObjectPose &tracked = ObjectSlot::Checked(subject).state.render.pose;
    uint32 previous = (uint16)tracked.pos.xyz.x;
    uint32 delta_x = coord - previous;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    coord = (uint16)game_progress.camera_aim.position.xyz.y;
    previous = (uint16)tracked.pos.xyz.y;
    uint32 delta_y = coord - previous;
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    coord = (uint16)game_progress.camera_aim.position.xyz.z;
    previous = (uint16)tracked.pos.xyz.z;
    uint32 delta_z = coord - previous;
    sint32 signed_z = (sint16)delta_z;
    uint32 squared = squared_x + squared_y + (uint32)(signed_z * signed_z);
    uint32 result;
    if ((sint32)squared > 0x08000000)
    {
        result = FixedSquareRoot12(squared);
        if ((sint32)result < 0)
            result += 63;
        result = (uint32)((sint32)result >> 6);
    }
    else if ((sint32)squared > 0x00080000)
    {
        result = FixedSquareRoot(squared << 4, 4);
        result = (uint32)((sint32)(result + 8) >> 4);
    }
    else
    {
        result = FixedSquareRoot12(squared << 12);
        result = (uint32)((sint32)result >> 12);
    }
    this->radius = (uint16)result;
    return result;
}

void PathCamera::SelectPosition(uint16 (&output)[3], uint32 path, const uint16 (&focus)[3], uint32 limit)
{
    FUNCTION_MARKER(0x8004FBB8, "SLUS_008.06");
    uint32 search_radius = (uint32)(sint16)this->radius;
    PathCursor *state = &cursor;
    CameraPathTarget score_context;
    score_context.radius = search_radius;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coord = focus[index];
        score_context.focus[index] = (uint16)coord;
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 coord = (uint16)game_progress.camera_aim.position.component[index];
        score_context.previous[index] = (uint16)coord;
    }
    uint32 coord = (uint16)game_progress.camera_aim.position.xyz.z;
    score_context.previous[2] = (uint16)coord;
    const CameraPathSample sel = score_context.Search(PathChannel::FromLevel(path), &CameraPathTarget::ScoreCameraRadius);
    uint32 sqs[3];
    for (uint32 index = 0; index < 3; ++index)
    {
        coord = (uint16)sel.position.component[index];
        uint32 previous = (uint16)game_progress.camera_aim.position.component[index];
        uint32 delta = coord - previous;
        sint32 signed_delta = (sint16)delta;
        sqs[index] = (uint32)(signed_delta * signed_delta);
    }
    sint32 signed_limit = (sint16)limit;
    uint32 result = sqs[0] + sqs[1];
    uint32 squared = result + sqs[2];
    bool bounded = false;
    if (signed_limit > 0)
    {
        uint32 sq_limit = (uint32)(signed_limit * signed_limit);
        result = (sint32)sq_limit < (sint32)squared;
        bounded = result != 0;
    }
    const sint16 *copy_source;
    if (bounded)
    {
        sint32 sel_idx = (sint16)sel.cursor;
        sint32 cur_idx = (sint16)state->seg;
        bool forward;
        if (sel_idx == cur_idx)
        {
            uint32 sel_state = sel.cursor;
            uint32 cur_fraction = state->time_and_mode;
            forward = (cur_fraction >> 1) < (sel_state >> 17);
        }
        else
            forward = cur_idx < sel_idx;
        uint32 distance = forward ? (uint32)signed_limit : 0u - (uint32)signed_limit;
        copy_source = state->AdvanceByDistance(PathChannel::Optional(path), distance);
        if (copy_source == 0)
        {
            uint16 difference[3];
            for (uint32 index = 0; index < 3; ++index)
            {
                coord = (uint16)sel.position.component[index];
                uint32 previous = (uint16)game_progress.camera_aim.position.component[index];
                difference[index] = (uint16)(coord - previous);
            }
            ScaleVectorToLength(difference, (uint32)signed_limit, difference[0], difference[1], difference[2]);
            for (uint32 index = 0; index < 3; ++index)
            {
                coord = difference[index];
                uint32 previous = (uint16)game_progress.camera_aim.position.component[index];
                result = coord + previous;
                output[index] = (uint16)result;
            }
            return;
        }
    }
    else
    {
        state->SetPacked(sel.cursor);
        copy_source = sel.position.component;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output[axis] = (uint16)copy_source[axis];
    }
    return;
}

uint32 PathCamera::Update()
{
    FUNCTION_MARKER(0x8004FE9C, "SLUS_008.06");
    uint32 path = this->resource;
    if (path == 0)
        return path;
    uint16 focus[3];
    CameraPose pose;
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    const ObjectPose &tracked = ObjectSlot::Checked(subject).state.render.pose;
    for (uint32 index = 0; index < 3; ++index)
    {
        focus[index] = (uint16)tracked.pos.component[index];
    }
    this->SelectPosition(pose.position, path, focus, 100);
    uint32 result = ComputeDirectionAndDistance(pose.angles, focus, pose.position);
    game_progress.ApplyCameraPose(pose);
    subject = game_progress.camera_tracking.subject;
    uint32 angle = ((uint16)ObjectSlot::Checked(subject).state.render.pose.angles.euler.z - 0x400) & 0xfff;
    result = pose.PathHeading();
    return AngleDifference(angle, (uint32)(sint16)result);
}

uint32 PathCamera::HandleEvent(uint32 event, const CameraEventPayload &data)
{
    FUNCTION_MARKER(0x80050024, "SLUS_008.06");
    uint32 payload = data.value;
    switch (event)
    {
        case 0:
            this->Initialize();
            return 1;
        case 1:
            this->Update();
            return 1;
        case 4:
            this->GetPose(*data.pose);
            return 1;
        case 6:
            this->Reset();
            return 1;
        case 7:
        case 8:
        case 22:
            return 1;
        case 24:
            return payload == 19;
        default:
            return 0;
    }
}
