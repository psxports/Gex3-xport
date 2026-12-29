#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "level_selection.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "level_code_registry.h"

uint32 TerrainFog::UpdateDepthTable(LevelHeader &level)
{
    FUNCTION_MARKER(0x8002c50c, "SLUS_008.06");
    uint32 fog_far = level.fog_far;
    uint32 fog_near = level.fog_near;
    if (fog_far == fog_near)
        return fog_near;
    uint32 numerator = fog_far * fog_near;
    uint32 denominator = fog_far - fog_near;
    uint32 quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    uint32 width = game_progress.frustum.scr_distance;
    uint32 limit = (uint32)((sint32)((width << 15) - width) >> 8);
    uint32 depth = 0 - quotient;
    uint32 negative_limit = 0 - limit;
    if ((sint32)limit < (sint32)depth || (sint32)depth < (sint32)negative_limit)
    {
        if ((sint32)depth < (sint32)negative_limit)
            limit = negative_limit;
        numerator = limit * fog_far;
        denominator = limit - fog_far;
        quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
        level.fog_near = (uint16)quotient;
        fog_far = level.fog_far;
        fog_near = level.fog_near;
        numerator = fog_far * fog_near;
        denominator = fog_far - fog_near;
        quotient = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
        depth = 0 - quotient;
    }
    fog_near = level.fog_near;
    fog_far = level.fog_far;
    numerator = fog_far << 12;
    denominator = fog_far - fog_near;
    game_progress.level_bindings.fog_distance = fog_near;
    sint32 override_distance = (sint16)(level.blend & 0xffff);
    uint32 scale = denominator == 0 ? ((sint32)numerator < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    if (override_distance == -1)
    {
        uint32 value = level.blend;
        game_progress.level_bindings.overlay_distance = value;
    }
    else
        game_progress.level_bindings.overlay_distance = fog_near;
    depth <<= 12;
    uint32 length = level.ordering_bucket_count;
    uint32 shift = level.depth_bucket_shift;
    uint32 end = (length << (shift & 31)) + 0x620;
    uint32 distance = 1;
    if (level.depth_buckets != this->address)
        abort();
    this->Set(0, 0);
    if ((sint32)distance < (sint32)end)
    {
        do
        {
            quotient = distance == 0 ? ((sint32)depth < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)depth / (sint32)distance);
            uint32 value = scale + quotient;
            if ((sint32)value >= 0x1001)
                value = 0x1000;
            if ((sint32)value < 0)
                value = 0;
            shift = level.depth_bucket_shift;
            uint32 index = (uint32)((sint32)distance >> (shift & 31));
            this->Set(index, value);
            shift = level.depth_bucket_shift;
            distance += uint32(1) << (shift & 31);
        } while ((sint32)distance < (sint32)end);
    }
    uint32 camera = game_progress.level_bindings.camera_bound ? 0x800a064cu : 0;
    width = game_progress.frustum.scr_distance;
    quotient = width == 0 ? ((sint32)depth < 0 ? 1 : uint32(0xffffffff)) : (uint32)((sint64)(sint32)depth / (sint32)width);
    gte_SetDQA((sint32)quotient >> 4);
    gte_SetDQB((sint32)(scale << 12));
    return camera;
}
