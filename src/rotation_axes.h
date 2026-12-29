#ifndef ROTATION_AXES_H
#define ROTATION_AXES_H

#include "xport.h"

inline uint32 EulerFirstAxis(uint32 index)
{
    static const uint8 axes[4] = {0, 1, 2, 0};
    return axes[index];
}

inline uint32 EulerNextAxis(uint32 index)
{
    static const uint8 axes[4] = {1, 2, 0, 1};
    return axes[index];
}

#endif
