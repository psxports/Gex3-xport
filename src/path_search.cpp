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

void FindNearestPathPoint(uint32 channel, const SVECTOR &position, PathProjection &match, uint32 initial_index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80040280, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 best = 0x7fffffff;
    uint32 closest = initial_index;
    sint32 count = r_s16(channel + 4);
    uint32 table = r_u32(channel);
    for (sint32 index = 0; index < count; ++index)
    {
        uint32 node = table + (uint32)index * 32;
        uint32 distance = PathDistanceSquared(position, r_s16(node + 2), r_s16(node + 4), r_s16(node + 6));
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
            uint32 node = table + (closest + 2 * side - 1) * 32;
            distances[side] = PathDistanceSquared(position, r_s16(node + 2), r_s16(node + 4), r_s16(node + 6));
        }
        neighbor = (sint32)distances[1] < (sint32)distances[0] ? closest + 1 : closest - 1;
    }
    bool before = (sint32)neighbor < (sint32)closest;
    sint16 segment = (sint16)(before ? neighbor : closest);
    PathCursor cursor;
    WriteLe16(cursor.bytes, (uint16)segment);
    WriteLe16(cursor.bytes + 2, 0);
    sint32 samples = r_s16(table + ((uint32)(sint32)segment << 5));
    uint32 best_sample = 0;
    SVECTOR &point = game_progress.nearest_path_point;
    match.has_candidate = false;
    for (sint32 sample = 0; sample < samples; ++sample)
    {
        InterpolatePath(channel, cursor.bytes, (uint8 *)&point, frame);
        uint32 current = ReadLe32(cursor.bytes);
        WriteLe32(cursor.bytes, (current & 0x1ffff) | (((current >> 17) + 1) << 17));
        uint32 distance = PathDistanceSquared(position, point.vx, point.vy, point.vz);
        if ((sint32)distance < (sint32)best)
        {
            match.candidate = point;
            match.has_candidate = true;
            best = distance;
            best_sample = (uint32)sample;
        }
    }
    bool use_neighbor = before && (sint32)best < (sint32)node_distance;
    WriteLe16(match.cursor.bytes, (uint16)(use_neighbor ? neighbor : closest));
    WriteLe16(match.cursor.bytes + 2, (uint16)((!before || use_neighbor) ? best_sample << 1 : 0));
    InterpolatePath(channel, match.cursor.bytes, (uint8 *)&point, frame);
    match.position = point;
}

uint32 RefinePathProjection(uint32 channel, const SVECTOR &position, PathProjection &match, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80040654, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    sint32 old_x = (sint16)(match.position.vx - position.vx);
    sint32 old_y = (sint16)(match.position.vy - position.vy);
    uint32 distance = (uint32)(old_x * old_x) + (uint32)(old_y * old_y);
    if ((sint32)distance < 26)
        return 1;
    PathCursor cursor = match.cursor;
    if (AdvancePathCursor(channel, cursor.bytes) == 0)
        return 0;

    // the previous search and this sample share the same eight stack bytes
    SVECTOR &next = match.candidate;
    if (!match.has_candidate)
    {
        next.vx = r_s16(frame + 0x18);
        next.vy = r_s16(frame + 0x1a);
        next.vz = r_s16(frame + 0x1c);
        next.pad = r_s16(frame + 0x1e);
    }
    InterpolatePath(channel, cursor.bytes, (uint8 *)&next, frame);
    sint32 x = (sint16)(next.vx - position.vx);
    sint32 y = (sint16)(next.vy - position.vy);
    bool side = x * old_y < old_x * y;
    distance = (uint32)(x * x) + (uint32)(y * y);
    for (;;)
    {
        if (ReadLe16(cursor.bytes) == ReadLe16(match.cursor.bytes) &&
            (ReadLe16(cursor.bytes + 2) & 0xfffe) == (ReadLe16(match.cursor.bytes + 2) & 0xfffe))
            return 0;
        if (AdvancePathCursor(channel, cursor.bytes) == 0)
            return 0;
        InterpolatePath(channel, cursor.bytes, (uint8 *)&next, frame);
        old_x = x;
        old_y = y;
        x = (sint16)(next.vx - position.vx);
        y = (sint16)(next.vy - position.vy);
        bool next_side = x * old_y < old_x * y;
        uint32 next_distance = (uint32)(x * x) + (uint32)(y * y);
        if (next_side != side && (sint32)distance < (sint32)next_distance)
        {
            match.position = next;
            match.cursor = cursor;
            return 1;
        }
        distance = next_distance;
        side = next_side;
    }
}

uint32 ProjectOntoPath(uint32 channel, const SVECTOR &position, PathProjection &match, uint32 initial_index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80040a40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    FindNearestPathPoint(channel, position, match, initial_index, frame);
    return RefinePathProjection(channel, position, match, frame);
}
