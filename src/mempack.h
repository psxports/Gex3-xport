#ifndef MEMPACK_H
#define MEMPACK_H

#include "xport.h"

struct MemPackLevel
{
    uint32 cursor;
    uint32 remaining;
};

struct MemPack
{
    static const uint32 origin = 0x800b339c;
    static const uint32 stack_limit = 0x801fc000;

    uint32 base;
    uint32 capacity;
    uint32 depth;
    MemPackLevel levels[32];
    uint32 last_allocation_size;
    // the depth 32 remaining word overlaps the effect reservation
    uint32 effect_storage;

    sint32 Init();
    uint32 Allocate(uint32 bytes);
    uint32 Release(uint32 bytes);
    uint32 Push();
    uint32 Pop();

    uint32 &Cursor(uint32 index)
    {
        return index == 32 ? last_allocation_size : levels[index].cursor;
    }

    uint32 &Remaining(uint32 index)
    {
        return index == 32 ? effect_storage : levels[index].remaining;
    }

    void Clear()
    {
        base = 0;
        capacity = 0;
        depth = 0;
        for (uint32 i = 0; i < 32; ++i)
        {
            levels[i].cursor = 0;
            levels[i].remaining = 0;
        }
        last_allocation_size = 0;
        effect_storage = 0;
    }
};

#endif
