#ifndef G3_ROTATION_AXES_H
#define G3_ROTATION_AXES_H

#include "xport.h"

inline uint32 G3EulerFirstAxis(uint32 index)
{
    static const uint8 axes[4] = {0, 1, 2, 0};
    return axes[index];
}

inline uint32 G3EulerNextAxis(uint32 index)
{
    static const uint8 axes[4] = {1, 2, 0, 1};
    return axes[index];
}

#endif
