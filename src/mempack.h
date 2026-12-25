#ifndef G3_MEMPACK_H
#define G3_MEMPACK_H

#include "xport.h"

struct G3MemPackLevel
{
    uint32 cursor;
    uint32 remaining;
};

struct G3MemPack
{
    uint32 base;
    uint32 capacity;
    uint32 depth;
    G3MemPackLevel levels[32];
    uint32 last_allocation_size;
    uint32 shared_owner;

    sint32 Init();
    uint32 Push();
    uint32 Pop();
    uint32 Allocate(uint32 bytes);
    uint32 Release(uint32 bytes);

    uint32 &Cursor(uint32 index)
    {
        return index == 32 ? last_allocation_size : levels[index].cursor;
    }

    uint32 &Remaining(uint32 index)
    {
        return index == 32 ? shared_owner : levels[index].remaining;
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
        shared_owner = 0;
    }
};

#endif
