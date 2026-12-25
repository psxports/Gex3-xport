#include "xport.h"
#include "psx.h"
#include "game_functions.h"

struct CameraPathTarget
{
    uint32 radius;
    uint16 focus[3];
    uint16 previous[3];
};

typedef uint32 (*CameraPathScore)(const SVECTOR &position, const CameraPathTarget &target);

static uint32 ScoreCameraProximity(const SVECTOR &position, const CameraPathTarget &target)
{
    FUNCTION_MARKER(0x8004F85C, "SLUS_008.06");
    sint32 x = (sint16)(target.focus[0] - position.vx);
    sint32 y = (sint16)(target.focus[1] - position.vy);
    return (uint32)(x * x) + (uint32)(y * y);
}

static uint32 ScoreCameraRadiusPenalty(const SVECTOR &position, const CameraPathTarget &target, uint32 squared_focus_x)
{
    FUNCTION_MARKER(0x8004FAC8, "SLUS_008.06");
    uint32 coordinate = (uint16)position.vy;
    uint32 previous = target.focus[1];
    uint32 delta_y = coordinate - previous;
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    uint32 radius = target.radius;
    uint32 squared_radius = radius * radius;
    coordinate = (uint16)position.vx;
    previous = target.previous[0];
    uint32 delta_x = coordinate - previous;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    previous = target.previous[1];
    coordinate = (uint16)position.vy;
    delta_y = coordinate - previous;
    radius = target.radius;
    sint64 product = (sint64)(sint32)radius * 0x55555556;
    uint32 high_product = (uint32)(product >> 32);
    y = (sint16)delta_y;
    uint32 squared_second_y = (uint32)(y * y);
    uint32 sign = (uint32)((sint32)radius >> 31);
    uint32 third = high_product - sign;
    uint32 squared_third = third * third;
    uint32 result = squared_focus_x + squared_y - squared_radius;
    if ((sint32)result < 0)
        result = 0u - result;
    uint32 second_distance = squared_x + squared_second_y;
    uint32 half = radius - sign;
    if ((sint32)squared_third < (sint32)second_distance)
    {
        half = (uint32)((sint32)half >> 1);
        result += half * half;
    }
    return result;
}

static uint32 ScoreCameraRadius(const SVECTOR &position, const CameraPathTarget &target)
{
    FUNCTION_MARKER(0x8004FAAC, "SLUS_008.06");
    uint32 coordinate = (uint16)position.vx;
    uint32 previous = target.focus[0];
    uint32 delta_x = coordinate - previous;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    return ScoreCameraRadiusPenalty(position, target, squared_x);
}

static const CameraPathSample &SearchCameraPathRange(const uint8 *path, CameraPathScore score_point, const CameraPathTarget &target, uint32 step, uint32 lower, uint32 upper, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003FCF4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    bool previous_best = false;
    uint32 points = ReadLe32(path);
    CameraPathSample &best = game_progress.camera_path_results[0];
    CameraPathSample &after = game_progress.camera_path_results[1];
    CameraPathSample &before = game_progress.camera_path_results[2];
    best.cursor |= 0xfffeffffu;
    best.position.vx = 0;
    best.position.vy = 0;
    best.position.vz = 0;
    best.score = 0x7fffffff;
    after = best;
    before = best;
    CameraPathSample previous_candidate = before;
    SVECTOR candidate;
    uint32 fraction = (uint16)(lower >> 16) >> 1;
    uint32 segment = (uint32)(sint16)lower;
    sint32 upper_segment = (sint16)upper;
    uint16 current_step = (uint16)step;
    if (upper_segment < (sint32)segment)
        return game_progress.camera_path_results[0];
    uint32 candidate_cursor = ((uint32)r_u16(frame + 0x12) & 1u) << 16;
    for (;;)
    {
        candidate_cursor = (candidate_cursor & 0xffff0000u) | (uint16)segment;
        if ((sint32)fraction <= 0x7fff)
        {
            sint32 signed_segment = (sint16)segment;
            uint32 offset = (uint32)signed_segment << 5;
            uint32 first = points + offset;
            uint32 second = points + offset + 0x20;
            for (;;)
            {
                uint32 packed = (candidate_cursor & 0x1ffff) | (fraction << 17);
                candidate_cursor = packed;
                if ((packed & 0xfffe0000) == 0)
                {
                    const uint8 *node = (const uint8 *)psx_addr(first, 8);
                    candidate.vx = (sint16)ReadLe16(node + 2);
                    candidate.vy = (sint16)ReadLe16(node + 4);
                    candidate.vz = (sint16)ReadLe16(node + 6);
                }
                else
                {
                    uint32 alpha = (packed >> 17) << 15;
                    if ((sint32)alpha < 0)
                        alpha += 0x7fff;
                    InterpolateHermitePoint((uint8 *)&candidate, alpha >> 15, (const uint8 *)psx_addr(first, (alpha >> 15) == 0 ? 8 : 20), (alpha >> 15) != 0 ? (const uint8 *)psx_addr(second, 32) : 0);
                }
                uint32 score = score_point(candidate, target);
                candidate.pad = r_s16(frame + 0x1a);
                CameraPathSample current = {candidate_cursor, candidate, score};
                if (previous_best)
                {
                    previous_best = false;
                    after = current;
                }
                if ((sint32)score < (sint32)best.score)
                {
                    previous_best = true;
                    before = previous_candidate;
                    best = current;
                    after.cursor |= 0xffffu;
                }
                upper_segment = (sint16)upper;
                fraction += (uint32)(sint16)current_step;
                if (signed_segment >= upper_segment)
                {
                    uint32 upper_fraction = (uint16)(upper >> 16) >> 1;
                    if ((sint32)fraction >= (sint32)upper_fraction)
                        break;
                }
                previous_candidate = current;
                if ((sint32)fraction > 0x7fff)
                    break;
            }
        }
        segment += 1;
        upper_segment = (sint16)upper;
        fraction = 0;
        if (upper_segment < (sint32)(sint16)segment)
            break;
    }
    return game_progress.camera_path_results[0];
}

static const CameraPathSample &SearchCameraPath(const uint8 *path, CameraPathScore score_point, const CameraPathTarget &target, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004002C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 lower = ((uint32)r_u16(frame + 0x1a) & 1u) << 16;
    uint32 count = ReadLe16(path + 4);
    uint32 upper = (((uint32)r_u16(frame + 0x22) & 1u) << 16) | (uint16)(count - 1);
    SearchCameraPathRange(path, score_point, target, 0x666, lower, upper, frame);
    const CameraPathSample &best = game_progress.camera_path_results[0];
    const CameraPathSample &after = game_progress.camera_path_results[1];
    const CameraPathSample &before = game_progress.camera_path_results[2];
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
        SearchCameraPathRange(path, score_point, target, pass == 0 ? 0x199 : 40, lower, upper, frame);
    }
    return best;
}

static void SelectCameraPathPosition(uint8 *output, uint32 path, uint8 *state, const uint8 *focus, uint32 limit, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004FBB8, "SLUS_008.06");
    uint32 radius = (uint32)(sint16)game_progress.camera_path_radius;
    uint32 frame = guest_stack - 0x80;
    uint32 game = game_progress.game_root_address;
    CameraPathTarget score_context;
    score_context.radius = radius;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coordinate = ReadLe16(focus + index * 2);
        score_context.focus[index] = (uint16)coordinate;
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 target = r_u32(game + 0x4c);
        uint32 coordinate = r_u16(target + index * 2);
        score_context.previous[index] = (uint16)coordinate;
    }
    uint32 target = r_u32(game + 0x4c);
    uint32 coordinate = r_u16(target + 4);
    score_context.previous[2] = (uint16)coordinate;
    const CameraPathSample selected = SearchCameraPath((const uint8 *)psx_addr(path, 8), ScoreCameraRadius, score_context, frame);
    game = game_progress.game_root_address;
    uint32 squares[3];
    for (uint32 index = 0; index < 3; ++index)
    {
        target = r_u32(game + 0x4c);
        coordinate = ReadLe16((const uint8 *)&selected.position + index * 2);
        uint32 previous = r_u16(target + index * 2);
        uint32 delta = coordinate - previous;
        sint32 signed_delta = (sint16)delta;
        squares[index] = (uint32)(signed_delta * signed_delta);
    }
    sint32 signed_limit = (sint16)limit;
    uint32 result = squares[0] + squares[1];
    uint32 squared = result + squares[2];
    bool bounded = false;
    if (signed_limit > 0)
    {
        uint32 squared_limit = (uint32)(signed_limit * signed_limit);
        result = (sint32)squared_limit < (sint32)squared;
        bounded = result != 0;
    }
    const uint8 *copy_source;
    if (bounded)
    {
        sint32 selected_index = (sint16)selected.cursor;
        sint32 current_index = (sint16)ReadLe16(state);
        bool forward;
        if (selected_index == current_index)
        {
            uint32 selected_state = selected.cursor;
            uint32 current_fraction = ReadLe16(state + 2);
            forward = (current_fraction >> 1) < (selected_state >> 17);
        }
        else
            forward = current_index < selected_index;
        uint32 distance = forward ? (uint32)signed_limit : 0u - (uint32)signed_limit;
        copy_source = AdvancePathByDistance(path != 0 ? (const uint8 *)psx_addr(path, 8) : 0, distance, state);
        if (copy_source == 0)
        {
            uint16 difference[3];
            game = game_progress.game_root_address;
            for (uint32 index = 0; index < 3; ++index)
            {
                target = r_u32(game + 0x4c);
                coordinate = ReadLe16((const uint8 *)&selected.position + index * 2);
                uint32 previous = r_u16(target + index * 2);
                difference[index] = (uint16)(coordinate - previous);
            }
            G3VectorScaleToLength((uint8 *)difference, (uint32)signed_limit, (const uint8 *)difference);
            game = game_progress.game_root_address;
            for (uint32 index = 0; index < 3; ++index)
            {
                target = r_u32(game + 0x4c);
                coordinate = difference[index];
                uint32 previous = r_u16(target + index * 2);
                result = coordinate + previous;
                WriteLe16(output + index * 2, (uint16)result);
            }
            return;
        }
    }
    else
    {
        WriteLe32(state, selected.cursor);
        copy_source = (const uint8 *)&selected.position;
    }
    uint32 words[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        words[index] = ReadLe32(copy_source + index * 4);
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        WriteLe32(output + index * 4, words[index]);
    }
    return;
}

static uint32 CameraPathHeading(const uint8 *position)
{
    FUNCTION_MARKER(0x80040220, "SLUS_008.06");
    uint32 x = 0u - ReadLe16(position);
    uint32 y = 0u - ReadLe16(position + 2);
    uint32 result = G3AngleFromXY((uint32)(sint16)y, (uint32)(sint16)x);
    return (uint32)(sint16)result;
}

static uint32 ResetPathCamera(void)
{
    FUNCTION_MARKER(0x8004F764, "SLUS_008.06");
    game_progress.camera_path_cursor.Clear();
    game_progress.camera_path_resource = 0;
    game_progress.camera_path_radius = 0;
    return 0x800a22f8;
}

static uint32 GetPathCameraPose(uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F790, "SLUS_008.06");
    uint32 path_reference = game_progress.camera_path_reference;
    uint32 frame = guest_stack - 0x30;
    if (path_reference != 0)
    {
        uint32 x = game_progress.camera_tracking.position[0];
        uint32 y = game_progress.camera_tracking.position[1];
        uint32 z = game_progress.camera_tracking.position[2];
        uint16 focus[3];
        uint8 position[8];
        focus[0] = (uint16)x;
        focus[1] = (uint16)y;
        focus[2] = (uint16)z;
        uint32 path = r_u32(path_reference);
        SelectCameraPathPosition(position, path, game_progress.camera_path_cursor.bytes, (const uint8 *)focus, 0xffffffff, frame);
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 coordinate = ReadLe16(position + index * 2);
            WriteLe16(output + index * 2, (uint16)coordinate);
        }
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 coordinate = focus[index];
            WriteLe16(output + 6 + index * 2, (uint16)coordinate);
        }
    }
    uint32 result = G3VectorDirectionAndDistance(output + 0x0c, output + 6, output);
    WriteLe32(output + 0x14, result);
    return result;
}

static uint32 InitializePathCamera(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F8C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    ResetPathCamera();
    uint32 path = game_progress.camera_path_resource;
    if (path == 0)
    {
        uint32 reference = game_progress.camera_path_reference;
        if (reference != 0)
        {
            path = r_u32(reference);
            game_progress.camera_path_resource = path;
        }
        path = game_progress.camera_path_resource;
        if (path == 0)
            return path;
    }
    uint32 flags = ReadLe32(game_progress.camera_path_cursor.bytes);
    path = game_progress.camera_path_resource;
    WriteLe32(game_progress.camera_path_cursor.bytes, flags | 0x10000);
    uint32 high_address = object + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
    uint32 low_lane = object & 3;
    uint32 low = r_masked_u32(object & 0xfffffffc, (15u << low_lane) & 15);
    uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    uint32 z = (uint32)r_s16(object + 4);
    CameraPathTarget score_context = {0};
    score_context.focus[0] = (uint16)word;
    score_context.focus[1] = (uint16)(word >> 16);
    score_context.focus[2] = (uint16)z;
    uint32 angle = r_u16(object + 0x10);
    (void)angle;
    const CameraPathSample &selected = SearchCameraPath((const uint8 *)psx_addr(path, 8), ScoreCameraProximity, score_context, frame);
    uint32 owner = game_progress.camera_tracking.object_address;
    WriteLe32(game_progress.camera_path_cursor.bytes, selected.cursor);
    uint32 coordinate = r_u16(object);
    uint32 previous = r_u16(owner + 0x58);
    uint32 delta_x = coordinate - previous;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    coordinate = r_u16(object + 2);
    previous = r_u16(owner + 0x5a);
    uint32 delta_y = coordinate - previous;
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    coordinate = r_u16(object + 4);
    previous = r_u16(owner + 0x5c);
    uint32 delta_z = coordinate - previous;
    sint32 signed_z = (sint16)delta_z;
    uint32 squared = squared_x + squared_y + (uint32)(signed_z * signed_z);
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
    game_progress.camera_path_radius = (uint16)result;
    return result;
}

static uint32 UpdatePathCamera(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004FE9C, "SLUS_008.06");
    uint32 path = game_progress.camera_path_resource;
    uint32 frame = guest_stack - 0x48;
    if (path == 0)
        return path;
    uint16 focus[3];
    uint8 pose[20];
    uint32 owner = game_progress.camera_tracking.object_address;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coordinate = r_u16(owner + 0x58 + index * 2);
        focus[index] = (uint16)coordinate;
    }
    SelectCameraPathPosition(pose, path, game_progress.camera_path_cursor.bytes, (const uint8 *)focus, 100, frame);
    uint32 result = G3VectorDirectionAndDistance(pose + 12, (const uint8 *)focus, pose);
    WriteLe16(pose + 18, r_u16(frame + 0x2a));
    game_progress.ApplyCameraPose(object, pose);
    owner = game_progress.camera_tracking.object_address;
    uint32 angle = (r_u16(owner + 0x64) - 0x400) & 0xfff;
    result = CameraPathHeading(pose);
    return G3Function80038B48(angle, (uint32)(sint16)result);
}

uint32 HandlePathCameraEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80050024, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (event)
    {
    case 0:
        InitializePathCamera(object, frame);
        return 1;
    case 1:
        UpdatePathCamera(object, frame);
        return 1;
    case 4:
        GetPathCameraPose((uint8 *)psx_addr(payload, 24), frame);
        return 1;
    case 6:
        ResetPathCamera();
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
