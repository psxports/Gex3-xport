#ifndef PATH_CURSOR_H
#define PATH_CURSOR_H

#include "xport.h"
#include "psx.h"

enum ObjectPathSource
{
    PathFromIntro,
    PathFromLinkedObject,
    PathFromModel
};

struct PathCursor
{
    uint8 bytes[4];

    void Clear()
    {
        bytes[0] = 0;
        bytes[1] = 0;
        bytes[2] = 0;
        bytes[3] = 0;
    }
};

struct CameraPathSample
{
    uint32 cursor;
    SVECTOR position;
    uint32 score;
};

struct PathProjection
{
    PathCursor cursor;
    SVECTOR position;
    SVECTOR candidate;
    bool has_candidate;
};

inline uint16 ReadLe16(const uint8 *bytes)
{
    return (uint16)(bytes[0] | ((uint32)bytes[1] << 8));
}

inline uint32 ReadLe32(const uint8 *bytes)
{
    return (uint32)ReadLe16(bytes) | ((uint32)ReadLe16(bytes + 2) << 16);
}

inline void WriteLe16(uint8 *bytes, uint16 value)
{
    bytes[0] = (uint8)value;
    bytes[1] = (uint8)(value >> 8);
}

inline void WriteLe32(uint8 *bytes, uint32 value)
{
    WriteLe16(bytes, (uint16)value);
    WriteLe16(bytes + 2, (uint16)(value >> 16));
}

#endif
