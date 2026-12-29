#ifndef GAME_VECTORS_H
#define GAME_VECTORS_H

#include <stddef.h>

#include "xport.h"

union Vector3s
{
    struct
    {
        sint16 x, y, z;
    } xyz;

    sint16 component[3];
};

// packed transfers include the halfword following z
union Vector3sAux
{
    struct
    {
        sint16 x, y, z, aux;
    } xyz;

    sint16 component[4];
};

union PoseAngles
{
    struct
    {
        sint16 x, y, z, aux;
    } euler;

    sint16 component[4];
};

typedef char Vector3sLayout[sizeof(Vector3s) == 6 && offsetof(Vector3s, xyz.x) == 0 && offsetof(Vector3s, xyz.y) == 2 && offsetof(Vector3s, xyz.z) == 4 ? 1 : -1];
typedef char Vector3sAuxLayout[sizeof(Vector3sAux) == 8 && offsetof(Vector3sAux, xyz.x) == 0 && offsetof(Vector3sAux, xyz.y) == 2 && offsetof(Vector3sAux, xyz.z) == 4 && offsetof(Vector3sAux, xyz.aux) == 6 ? 1 : -1];
typedef char PoseAnglesLayout[sizeof(PoseAngles) == 8 && offsetof(PoseAngles, euler.x) == 0 && offsetof(PoseAngles, euler.y) == 2 && offsetof(PoseAngles, euler.z) == 4 && offsetof(PoseAngles, euler.aux) == 6 ? 1 : -1];

#endif
