#include <stdio.h>

#include "mempack.h"
#include "game_progress.h"
#include "object_pool.h"
#include "collectibles.h"
#include "psx.h"
#include "level_code_registry.h"
#include "audio_state.h"
#include "level_resources.h"

sint32 MemPack::Init(void)
{
    FUNCTION_MARKER(0x80048130, "SLUS_008.06");
    game_progress.frame_buffers.ReleaseBuffers();
    level_code_registry.Reset();
    audio_state.sound_bank.Clear();
    level_res.Clear();
    player_lifecycle.asset.Clear();
    object_pool.Clear();
    game_progress.level_allocations.lights.Clear();
    collectibles.Clear();
    uint32 free_bytes = stack_limit - origin;

    this->base = origin;
    this->capacity = free_bytes;
    this->depth = 0;
    this->Cursor(0) = origin;
    this->Remaining(0) = free_bytes;
    {
#ifndef NDEBUG
        return printf("MemPack init: %d free bytes\n", (sint32)free_bytes);
#else
        return 33;
#endif
    }
}

uint32 MemPack::Allocate(uint32 bytes)
{
    FUNCTION_MARKER(0x80048190, "SLUS_008.06");
    /* SRA by two followed by SLL by two clears the low two bits */
    uint32 rounded = (bytes + 3) & 0xfffffffc;
    uint32 depth = this->depth;
    uint32 allocation = this->Cursor(depth);
    this->Cursor(depth) = allocation + rounded;
    depth = this->depth;
    uint32 remaining = this->Remaining(depth);
    this->Remaining(depth) = remaining - rounded;
    depth = this->depth;
    remaining = this->Remaining(depth);
    if ((sint32)remaining < 0)
    {
#ifndef NDEBUG
        printf("ERROR: MemPack - out of memory by %d bytes\n", (sint32)(0 - remaining));
#endif
    }
    this->last_allocation_size = rounded;
    level_code_registry.InvalidateSpan(allocation, rounded);
    level_res.InvalidateSpan(allocation, rounded);
    player_lifecycle.asset.InvalidateSpan(allocation, rounded);
    object_pool.InvalidateSpan(allocation, rounded);
    game_progress.level_allocations.lights.InvalidateSpan(allocation, rounded);
    collectibles.InvalidateSpan(allocation, rounded);
    return allocation;
}

uint32 MemPack::Release(uint32 bytes)
{
    FUNCTION_MARKER(0x80048248, "SLUS_008.06");
    uint32 depth = this->depth;
    uint32 cursor = this->Cursor(depth);
    uint32 rounded = bytes & 0xfffffffc;
    this->Cursor(depth) = cursor - rounded;
    depth = this->depth;
    uint32 remaining = this->Remaining(depth);
    remaining += rounded;
    this->Remaining(depth) = remaining;
    level_code_registry.InvalidateSpan(cursor - rounded, rounded);
    level_res.InvalidateSpan(cursor - rounded, rounded);
    player_lifecycle.asset.InvalidateSpan(cursor - rounded, rounded);
    object_pool.InvalidateSpan(cursor - rounded, rounded);
    game_progress.level_allocations.lights.InvalidateSpan(cursor - rounded, rounded);
    collectibles.InvalidateSpan(cursor - rounded, rounded);
    return remaining;
}

uint32 MemPack::Push(void)
{
    FUNCTION_MARKER(0x8004829c, "SLUS_008.06");
    uint32 depth = this->depth;
    if ((sint32)depth >= 32)
        return 0;
    uint32 value = this->Cursor(depth);
    this->Cursor(depth + 1) = value;
    depth = this->depth;
    value = this->Remaining(depth);
    this->Remaining(depth + 1) = value;
    depth = this->depth + 1;
    this->depth = depth;
    return depth;
}

uint32 MemPack::Pop(void)
{
    FUNCTION_MARKER(0x80048320, "SLUS_008.06");
    uint32 depth = this->depth;
    uint32 result = depth - 1;
    if (depth != 0)
    {
        this->depth = result;
        level_code_registry.Pop(depth);
        if (game_progress.frame_buffers.allocation_depth >= depth)
            game_progress.frame_buffers.ReleaseBuffers();
        if (collectibles.depth >= depth)
            collectibles.Clear();
        if (game_progress.level_allocations.lights.depth >= depth)
            game_progress.level_allocations.lights.Clear();
        if (object_pool.depth >= depth)
            object_pool.Clear();
        if (player_lifecycle.asset.depth >= depth)
            player_lifecycle.asset.Clear();
        // keep the outgoing map icons until LoadObject replaces the archive
        if (level_res.depth >= depth)
            level_res.Detach();
    }
    return result;
}
