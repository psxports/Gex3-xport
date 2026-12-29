#ifndef PATH_CURSOR_H
#define PATH_CURSOR_H

#include <stddef.h>

#include "game_vectors.h"
#include "xport.h"
#include "psx.h"

// signed Q12 components in path file order
union Quat16
{
    struct
    {
        sint16 x, y, z, w;
    } xyzw;

    sint16 component[4];

    uint32 ToEulerAngles(sint16 (&output)[4], uint32 order) const;

private:
    uint32 ToMatrix(MATRIX &matrix) const;

public:
    uint32 InterpolateTo(uint32 alpha, const Quat16 &end_quat, Quat16 &output, uint32 turns) const;
};

typedef char Quat16Layout[sizeof(Quat16) == 8 && offsetof(Quat16, xyzw.x) == 0 && offsetof(Quat16, xyzw.y) == 2 && offsetof(Quat16, xyzw.z) == 4 && offsetof(Quat16, xyzw.w) == 6 ? 1 : -1];

enum ObjectPathSource
{
    PathFromIntro,
    PathFromLinkedObject,
    PathFromModel
};

struct PathChannel;
struct VectorPathKey;
struct TextFormatOperands;

struct PathCursor
{
    uint16 seg;
    // bit zero selects normalized time, bits 1..15 store ticks or the fraction
    uint16 time_and_mode;

    uint32 ConvertTime(const PathChannel &track, uint32 mode, uint32 *converted_product);
    void Synchronize(const PathChannel &src_path, const PathCursor &source, uint32 target_path, uint32 incoming_fraction);
    uint32 VectorElapsedTime(const PathChannel *path, uint32 text_dst, TextFormatOperands *operands) const;
    uint32 Seek(uint32 channel, uint32 key);
    uint32 BoundaryStatus(uint32 path) const;
    uint32 ResetRotation(uint32 channel);
    uint32 ResetVector(uint32 channel);
    const VectorPathKey *SeekLastPoint(const PathChannel *path);
    const sint16 *SampleForward(const PathChannel *channel, sint16 (&output)[4]);
    const sint16 *SampleBackward(const PathChannel *channel, sint16 (&output)[4]);
    const sint16 *AdvanceByDistance(const PathChannel *path, uint32 distance);
    uint32 Interpolate(const PathChannel *channel, sint16 (&output)[4]) const;
    uint32 Advance(const PathChannel *channel);
    uint32 Retreat(const PathChannel *channel);

    void Clear()
    {
        seg = 0;
        time_and_mode = 0;
    }

    uint32 Packed() const
    {
        return seg | ((uint32)time_and_mode << 16);
    }

    void SetPacked(uint32 value)
    {
        seg = (uint16)value;
        time_and_mode = (uint16)(value >> 16);
    }
};

typedef char PathCursorLayout[sizeof(PathCursor) == 4 && offsetof(PathCursor, time_and_mode) == 2 ? 1 : -1];

struct PathProjection
{
    PathCursor cursor;
    SVECTOR position;
    Vector3sAux candidate;
    bool has_candidate;

    void FindNearest(const PathChannel &path, const SVECTOR &query, uint32 initial_idx);
    uint32 Refine(const PathChannel &path, const SVECTOR &query);
    uint32 Project(const PathChannel &path, const SVECTOR &query, uint32 initial_idx);
};

#endif
