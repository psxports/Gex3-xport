#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static uint32 PathDistanceSquared(const SVECTOR &position, sint32 x, sint32 y, sint32 z)
{
    uint32 dx = (uint32)(position.vx - x);
    uint32 dy = (uint32)(position.vy - y);
    uint32 dz = (uint32)(position.vz - z);
    return dx * dx + dy * dy + dz * dz;
}

void PathProjection::FindNearest(const PathChannel &path, const SVECTOR &query, uint32 initial_idx)
{
    FUNCTION_MARKER(0x80040280, "SLUS_008.06");
    uint32 best = 0x7fffffff;
    uint32 closest = initial_idx;
    sint32 count = path.count;
    for (sint32 index = 0; index < count; ++index)
    {
        const VectorPathKey &node = path.VectorKey(index);
        uint32 distance = PathDistanceSquared(query, node.sample.xyz.x, node.sample.xyz.y, node.sample.xyz.z);
        if ((sint32)distance < (sint32)best)
        {
            best = distance;
            closest = (uint32)index;
        }
    }
    uint32 node_distance = best;
    uint32 neighbor;
    if (closest == 0)
        neighbor = 1;
    else if (closest == (uint32)count - 1)
        neighbor = (uint32)count - 2;
    else
    {
        uint32 distances[2];
        for (uint32 side = 0; side < 2; ++side)
        {
            const VectorPathKey &node = path.VectorKey((sint32)(closest + 2 * side - 1));
            distances[side] = PathDistanceSquared(query, node.sample.xyz.x, node.sample.xyz.y, node.sample.xyz.z);
        }
        neighbor = (sint32)distances[1] < (sint32)distances[0] ? closest + 1 : closest - 1;
    }
    bool before = (sint32)neighbor < (sint32)closest;
    sint16 seg = (sint16)(before ? neighbor : closest);
    PathCursor sample_cursor;
    sample_cursor.seg = (uint16)seg;
    sample_cursor.time_and_mode = 0;
    sint32 samples = path.VectorKey(seg).duration;
    uint32 best_sample = 0;
    sint16(&point)[4] = game_progress.nearest_path_point.component;
    has_candidate = false;
    for (sint32 sample = 0; sample < samples; ++sample)
    {
        sample_cursor.Interpolate(&path, point);
        sample_cursor.time_and_mode = (uint16)(sample_cursor.time_and_mode + 2);
        uint32 distance = PathDistanceSquared(query, point[0], point[1], point[2]);
        if ((sint32)distance < (sint32)best)
        {
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                candidate.component[axis] = point[axis];
            }
            has_candidate = true;
            best = distance;
            best_sample = (uint32)sample;
        }
    }
    bool use_neighbor = before && (sint32)best < (sint32)node_distance;
    cursor.seg = (uint16)(use_neighbor ? neighbor : closest);
    cursor.time_and_mode = (uint16)((!before || use_neighbor) ? best_sample << 1 : 0);
    cursor.Interpolate(&path, point);
    position.vx = point[0];
    position.vy = point[1];
    position.vz = point[2];
    position.pad = point[3];
}

uint32 PathProjection::Refine(const PathChannel &path, const SVECTOR &query)
{
    FUNCTION_MARKER(0x80040654, "SLUS_008.06");
    sint32 old_x = (sint16)(position.vx - query.vx);
    sint32 old_y = (sint16)(position.vy - query.vy);
    uint32 distance = (uint32)(old_x * old_x) + (uint32)(old_y * old_y);
    if ((sint32)distance < 26)
        return 1;
    PathCursor sample_cursor = cursor;
    if (sample_cursor.Advance(&path) == 0)
        return 0;

    // the previous search and this sample share the same candidate
    sint16(&next)[4] = candidate.component;
    if (!has_candidate)
        next[3] = 0;
    if (!sample_cursor.Interpolate(&path, next) && !has_candidate)
        return 0;
    sint32 x = (sint16)(next[0] - query.vx);
    sint32 y = (sint16)(next[1] - query.vy);
    bool side = x * old_y < old_x * y;
    distance = (uint32)(x * x) + (uint32)(y * y);
    for (;;)
    {
        if (sample_cursor.seg == cursor.seg && (sample_cursor.time_and_mode & 0xfffe) == (cursor.time_and_mode & 0xfffe))
            return 0;
        if (sample_cursor.Advance(&path) == 0)
            return 0;
        sample_cursor.Interpolate(&path, next);
        old_x = x;
        old_y = y;
        x = (sint16)(next[0] - query.vx);
        y = (sint16)(next[1] - query.vy);
        bool next_side = x * old_y < old_x * y;
        uint32 next_distance = (uint32)(x * x) + (uint32)(y * y);
        if (next_side != side && (sint32)distance < (sint32)next_distance)
        {
            position.vx = next[0];
            position.vy = next[1];
            position.vz = next[2];
            position.pad = next[3];
            cursor = sample_cursor;
            return 1;
        }
        distance = next_distance;
        side = next_side;
    }
}

uint32 PathProjection::Project(const PathChannel &path, const SVECTOR &query, uint32 initial_idx)
{
    FUNCTION_MARKER(0x80040a40, "SLUS_008.06");
    FindNearest(path, query, initial_idx);
    return Refine(path, query);
}
