#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static void ApplyMonsterFriction(uint32 velocity, uint32 time)
{
    sint32 x = r_s8(velocity);
    sint32 y = r_s8(velocity + 1);
    uint32 motion[3] = {(uint32)x, (uint32)y, 0};
    sint32 length = (sint32)ApproximateDisplacementLength(motion);
    if (length == 0)
    {
        w_u8(velocity, 0);
        w_u8(velocity + 1, 0);
        return;
    }
    uint32 elapsed = (uint32)(sint16)time;
    uint32 adjustment[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 product = motion[axis] * elapsed;
        sint32 shifted = (sint32)product >> 3;
        adjustment[axis] = (uint32)(shifted / length);
    }
    if (ApproximateDisplacementLength(adjustment) == 0)
    {
        adjustment[0] = r_s8(velocity) < 0 ? (uint32)-1 : 1;
        adjustment[1] = r_s8(velocity + 1) < 0 ? (uint32)-1 : 1;
    }
    x = (sint32)((uint32)r_s8(velocity) - adjustment[0]);
    y = (sint32)((uint32)r_s8(velocity + 1) - adjustment[1]);
    if (x < -127) x = -127;
    if (x > 127) x = 127;
    if (y < -127) y = -127;
    if (y > 127) y = 127;
    w_u8(velocity, (uint8)x);
    w_u8(velocity + 1, (uint8)y);
}

static uint16 MonsterPlanarDistance(uint32 point, uint32 reference)
{
    sint32 x = r_s16(point);
    sint32 reference_x = r_s16(reference);
    sint32 y = r_s16(point + 2);
    sint32 reference_y = r_s16(reference + 2);
    uint32 displacement[3] = {(uint32)(x - reference_x), (uint32)(y - reference_y), 0};
    sint32 distance = (sint32)ApproximateDisplacementLength(displacement);
    if (distance < 0) distance = 0;
    if (distance > 0x10000) distance = 0x10000;
    return (uint16)distance;
}

static void MeasureMonsterDistances(uint32 output, uint32 origin, uint32 first, uint32 target, uint32 peer, uint32 last)
{
    if (first != 0 && origin != 0)
        w_u16(output, MonsterPlanarDistance(first, origin));
    if (target != 0 && origin != 0)
        w_u16(output + 4, MonsterPlanarDistance(target, origin));
    if (first != 0 && peer != 0)
        w_u16(output + 8, MonsterPlanarDistance(first, peer));
    if (origin != 0 && peer != 0)
    {
        w_u16(output + 2, MonsterPlanarDistance(origin, peer));
        uint32 peer_z = r_u16(peer + 4);
        uint32 origin_z = r_u16(origin + 4);
        w_u16(output + 0xa, peer_z - origin_z);
    }
    if (origin != 0 && last != 0)
        w_u16(output + 6, MonsterPlanarDistance(origin, last));
}

static void MeasureMonsterAngles(uint32 output, uint32 heading, uint32 yaw, uint32 origin, uint32 peer, uint32 first, uint32 target, uint32 last)
{
    uint32 adjusted_yaw = yaw - 0x400;
    if (origin == 0)
        return;
    const uint32 points[4] = {peer, first, target, last};
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 point = points[index];
        if (point == 0)
            continue;
        uint32 x = r_u16(point);
        uint32 origin_x = r_u16(origin);
        uint32 delta_x = x - origin_x;
        uint32 y = r_u16(point + 2);
        uint32 origin_y = r_u16(origin + 2);
        uint32 delta_y = y - origin_y;
        uint32 angle = G3Atan2((uint32)(sint16)delta_y, (uint32)(sint16)delta_x);
        uint32 difference = G3Function80038B48((uint32)(sint16)adjusted_yaw, (uint32)(sint16)angle);
        w_u16(output + index * 2, difference);
        if (index == 0)
        {
            difference = G3Function80038B48((uint32)(sint16)heading, (uint32)(sint16)(angle + 0x800));
            w_u16(output + 0xa, difference);
        }
    }
}

void G3MonsterFriction5F78(uint32 velocity, uint32 time)
{
    FUNCTION_MARKER(0x00005f78, "G3L_65");
    ApplyMonsterFriction(velocity, time);
}

static void G3MonsterMeasureDistances6638(uint32 output, uint32 origin, uint32 first, uint32 target, uint32 peer, uint32 last)
{
    FUNCTION_MARKER(0x00006638, "G3L_65");
    MeasureMonsterDistances(output, origin, first, target, peer, last);
}

static void G3MonsterMeasureAngles6880(uint32 output, uint32 heading, uint32 yaw, uint32 origin, uint32 peer, uint32 first, uint32 target, uint32 last)
{
    FUNCTION_MARKER(0x00006880, "G3L_65");
    MeasureMonsterAngles(output, heading, yaw, origin, peer, first, target, last);
}

void G3MonsterUpdateTarget6BD8(uint32 object, uint32 state, uint32 snapshot, uint32 output)
{
    FUNCTION_MARKER(0x00006bd8, "G3L_65");
    uint32 yaw = (uint32)r_s16(object + 0x64);
    uint32 current = r_u32(state + 0x1c);
    uint32 axis = state + 0x24;
    G3MonsterMeasureDistances6638(current + 0x14, current + 8, current + 0xe, axis, snapshot, output);
    current = r_u32(state + 0x1c);
    uint32 heading = (uint32)r_s16(current + 6);
    uint32 angles = current + 0x20;
    uint32 next = r_u32(state + 0x1c);
    G3MonsterMeasureAngles6880(angles, heading, yaw, current + 8, snapshot, next + 0xe, axis, output);
}

void G3MstrdbgFriction6870(uint32 velocity, uint32 time)
{
    FUNCTION_MARKER(0x00006870, "G3L_39");
    ApplyMonsterFriction(velocity, time);
}

static void G3MstrdbgMeasureDistances6F84(uint32 output, uint32 origin, uint32 first, uint32 target, uint32 peer, uint32 last)
{
    FUNCTION_MARKER(0x00006f84, "G3L_39");
    MeasureMonsterDistances(output, origin, first, target, peer, last);
}

static void G3MstrdbgMeasureAngles71CC(uint32 output, uint32 heading, uint32 yaw, uint32 origin, uint32 peer, uint32 first, uint32 target, uint32 last)
{
    FUNCTION_MARKER(0x000071cc, "G3L_39");
    MeasureMonsterAngles(output, heading, yaw, origin, peer, first, target, last);
}

void G3MstrdbgUpdateTarget7524(uint32 object, uint32 state, uint32 snapshot, uint32 output)
{
    FUNCTION_MARKER(0x00007524, "G3L_39");
    uint32 yaw = (uint32)r_s16(object + 0x64);
    uint32 current = r_u32(state + 0x1c);
    uint32 axis = state + 0x24;
    G3MstrdbgMeasureDistances6F84(current + 0x14, current + 8, current + 0xe, axis, snapshot, output);
    current = r_u32(state + 0x1c);
    uint32 heading = (uint32)r_s16(current + 6);
    uint32 angles = current + 0x20;
    uint32 next = r_u32(state + 0x1c);
    G3MstrdbgMeasureAngles71CC(angles, heading, yaw, current + 8, snapshot, next + 0xe, axis, output);
}
