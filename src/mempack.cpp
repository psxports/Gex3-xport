#include <stdio.h>
#include "mempack.h"
#include "object_pool.h"
#include "collectibles.h"
#include "psx.h"
#include "level_code_registry.h"
#include "audio_state.h"
#include "level_resources.h"

sint32 G3MemPack::Init(void)
{
    FUNCTION_MARKER(0x80048130, "SLUS_008.06");
    level_code_registry.Reset();
    audio_state.sound_bank.Clear();
    level_resources.Clear();
    object_pool.Clear();
    collectibles.Clear();
    uint32 free_bytes = 0x801fc000 - 0x800b339c;

    this->base = 0x800b339c;
    this->capacity = free_bytes;
    this->depth = 0;
    this->Cursor(0) = 0x800b339c;
    this->Remaining(0) = free_bytes;
    {
#ifndef NDEBUG
        return printf("MemPack init: %d free bytes\n", (sint32)free_bytes);
#else
        return 33;
#endif
    }
}

uint32 G3MemPack::Push(void)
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

uint32 G3MemPack::Pop(void)
{
    FUNCTION_MARKER(0x80048320, "SLUS_008.06");
    uint32 depth = this->depth;
    uint32 result = depth - 1;
    if (depth != 0)
    {
        this->depth = result;
        level_code_registry.Pop(depth);
        if (collectibles.depth >= depth)
            collectibles.Clear();
        if (object_pool.depth >= depth)
            object_pool.Clear();
        if (level_resources.depth >= depth)
            level_resources.Clear();
        if (audio_state.sound_bank.depth >= depth)
            audio_state.sound_bank.Clear();
    }
    return result;
}

uint32 G3MemPack::Allocate(uint32 bytes)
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
    audio_state.sound_bank.InvalidateSpan(allocation, rounded);
    level_resources.InvalidateSpan(allocation, rounded);
    object_pool.InvalidateSpan(allocation, rounded);
    collectibles.InvalidateSpan(allocation, rounded);
    return allocation;
}

uint32 G3MemPack::Release(uint32 bytes)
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
    audio_state.sound_bank.InvalidateSpan(cursor - rounded, rounded);
    level_resources.InvalidateSpan(cursor - rounded, rounded);
    object_pool.InvalidateSpan(cursor - rounded, rounded);
    collectibles.InvalidateSpan(cursor - rounded, rounded);
    return remaining;
}
