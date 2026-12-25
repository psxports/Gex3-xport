#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 FindObjectPaths(uint32 object, ObjectPathSource *source)
{
    FUNCTION_MARKER(0x8008345c, "SLUS_008.06");
    if (source != 0)
        *source = PathFromIntro;
    if (object != 0)
    {
        uint32 intro = r_u32(object + 0x20);
        if (intro != 0)
        {
            uint32 data = level_resources.Placement(intro).paths;
            if (data != 0)
                return data;
        }
    }
    uint32 linked = r_u32(object + 0x2c);
    if (linked != 0)
    {
        uint32 flags = r_u32(object + 0x10);
        if ((flags & 0x100000) == 0)
        {
            uint32 intro = r_u32(linked + 0x20);
            if (intro != 0)
            {
                uint32 data = level_resources.Placement(intro).paths;
                if (data != 0)
                {
                    if (source != 0)
                        *source = PathFromLinkedObject;
                    return data;
                }
            }
        }
    }
    uint32 resource = r_u32(object + 0x1c);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models);
    if (model == 0)
        return 0;
    uint32 data = r_u32(model + 0x30);
    if (data != 0 && source != 0)
        *source = PathFromModel;
    return data;
}

uint32 FindIntroPathState(uint32 object, ObjectPathSource source)
{
    FUNCTION_MARKER(0x8008354c, "SLUS_008.06");
    if (source != PathFromIntro)
        return 0;
    uint32 intro = r_u32(object + 0x20);
    uint32 data = level_resources.Placement(intro).paths;
    return data + 0x10;
}

uint32 ObjectPathDuration(uint32 object)
{
    FUNCTION_MARKER(0x80083578, "SLUS_008.06");
    uint32 data = FindObjectPaths(object, 0);
    if (data == 0)
        return 0;
    uint32 channel = r_u32(data);
    uint32 stride = 0x20;
    if (channel == 0)
    {
        channel = r_u32(data + 4);
        stride = 10;
        if (channel == 0)
        {
            channel = r_u32(data + 8);
            stride = 0x20;
            if (channel == 0)
                return 0;
        }
    }
    sint32 count = r_s16(channel + 4);
    uint32 cursor = r_u32(channel);
    uint32 sum = 0;
    uint32 index = 0;
    if (count > 0)
    {
        do
        {
            ++index;
            uint32 length = r_u16(cursor);
            cursor += stride;
            sum += length;
        } while ((sint16)(index & 0xffff) < count);
    }
    return (uint32)(sint32)(sint16)(sum & 0xffff);
}

static uint32 ApplyIntroPathRotation(uint32 object, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800828d4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 intro = r_u32(object + 0x20);
    if (intro == 0)
        return incoming_v0;
    uint32 rotation = ReadLe32((const uint8 *)level_resources.Placement(intro).rotation);
    if (rotation == 0)
    {
        sint32 z = (sint16)level_resources.Placement(intro).rotation[2];
        if (z == 0)
            return 0;
    }
    MATRIX object_matrix;
    WriteLe16((uint8 *)&object_matrix + 18, r_u16(frame + 0x22));
    BuildRotationMatrix((const uint8 *)psx_addr(object + 0x60, 6), (uint8 *)&object_matrix);
    MATRIX intro_matrix;
    WriteLe16((uint8 *)&intro_matrix + 18, r_u16(frame + 0x42));
    BuildRotationMatrix((const uint8 *)level_resources.Placement(intro).rotation, (uint8 *)&intro_matrix);
    MulMatrix0(&intro_matrix, &object_matrix, &object_matrix);
    uint8 angles[8];
    G3MatrixToAngles((const uint8 *)&object_matrix, angles, 0x15);
    uint32 result = ReadLe16(angles);
    w_u16(object + 0x60, result);
    result = ReadLe16(angles + 2);
    w_u16(object + 0x62, result);
    result = ReadLe16(angles + 4);
    w_u16(object + 0x64, result);
    return result;
}

static uint32 ApplyRelativePathPosition(uint32 object, const uint8 *vector)
{
    FUNCTION_MARKER(0x80083038, "SLUS_008.06");
    uint32 intro = r_u32(object + 0x20);
    bool rotated = false;
    if (intro != 0)
    {
        uint32 xy_rotation = ReadLe32((const uint8 *)level_resources.Placement(intro).rotation);
        if (xy_rotation != 0)
            rotated = true;
        else
            rotated = (sint16)level_resources.Placement(intro).rotation[2] != 0;
    }
    if (!rotated)
    {
        uint32 base = r_u16(object + 0x88);
        uint32 value = ReadLe16(vector);
        w_u16(object + 0x58, base + value);
        base = r_u16(object + 0x8a);
        value = ReadLe16(vector + 2);
        w_u16(object + 0x5a, base + value);
        base = r_u16(object + 0x8c);
        value = ReadLe16(vector + 4);
        uint32 result = base + value;
        w_u16(object + 0x5c, result);
        return result;
    }
    uint32 x_word = ReadLe16(vector);
    uint32 y_word = ReadLe16(vector + 2);
    uint32 z_word = ReadLe16(vector + 4);
    intro = r_u32(object + 0x20);
    MATRIX orientation;
    BuildRotationMatrix((const uint8 *)level_resources.Placement(intro).rotation, (uint8 *)&orientation);
    const uint8 *matrix = (const uint8 *)&orientation;
    sint32 x = (sint16)x_word;
    sint32 m00 = (sint16)ReadLe16(matrix);
    sint32 y = (sint16)y_word;
    sint32 m01 = (sint16)ReadLe16(matrix + 2);
    sint32 z = (sint16)z_word;
    sint32 m02 = (sint16)ReadLe16(matrix + 4);
    sint32 m10 = (sint16)ReadLe16(matrix + 6);
    sint32 m11 = (sint16)ReadLe16(matrix + 8);
    sint32 m12 = (sint16)ReadLe16(matrix + 10);
    sint32 m20 = (sint16)ReadLe16(matrix + 12);
    sint32 m21 = (sint16)ReadLe16(matrix + 14);
    sint32 m22 = (sint16)ReadLe16(matrix + 16);
    sint32 transformed_x = ((x * m00) >> 12) + ((y * m01) >> 12) + ((z * m02) >> 12);
    sint32 transformed_y = ((x * m10) >> 12) + ((y * m11) >> 12) + ((z * m12) >> 12);
    sint32 transformed_z = ((x * m20) >> 12) + ((y * m21) >> 12) + ((z * m22) >> 12);
    uint32 base_x = r_u16(object + 0x88);
    uint32 base_y = r_u16(object + 0x8a);
    w_u16(object + 0x58, (uint32)transformed_x + base_x);
    uint32 result = (uint16)transformed_y;
    w_u16(object + 0x5a, result + base_y);
    result = (uint16)transformed_z;
    uint32 base_z = r_u16(object + 0x8c);
    result += base_z;
    w_u16(object + 0x5c, result);
    return result;
}

uint32 ResetObjectPath(uint32 object, uint32 state, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082988, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectPathSource source;
    uint32 result = FindObjectPaths(object, &source);
    if (result == 0)
        return 0;
    uint32 data = result;
    if (state == 0)
    {
        result = FindIntroPathState(object, source);
        state = result;
        if (state == 0)
            return result;
    }
    uint32 position_channel = r_u32(data);
    uint32 rotation_channel = r_u32(data + 4);
    uint32 scale_channel = r_u32(data + 8);
    uint32 scale_state = state + 8;
    if (rotation_channel != 0)
    {
        uint32 quaternion = ResetRotationCursor(rotation_channel, rotation_channel != 0 ? (uint8 *)psx_addr(state + 4, 4) : 0);
        uint8 angles[8];
        QuaternionToAngles((const uint8 *)psx_addr(quaternion, 8), angles, 0);
        result = ReadLe16(angles + 0);
        w_u16(object + 0x60, result);
        result = ReadLe16(angles + 2);
        w_u16(object + 0x62, result);
        result = ReadLe16(angles + 4);
        w_u16(object + 0x64, result);
        if (source == PathFromModel)
            result = ApplyIntroPathRotation(object, result, frame);
    }
    if (position_channel != 0)
    {
        result = ResetVectorCursor(position_channel, position_channel != 0 ? (uint8 *)psx_addr(state, 4) : 0);
        uint32 vector = result;
        if (vector != 0)
        {
            if (source == PathFromModel)
            {
                uint32 base = r_u16(object + 0x88);
                uint32 value = r_u16(vector);
                w_u16(object + 0x58, base + value);
                base = r_u16(object + 0x8a);
                value = r_u16(vector + 2);
                w_u16(object + 0x5a, base + value);
                base = r_u16(object + 0x8c);
                value = r_u16(vector + 4);
                result = base + value;
            }
            else
            {
                result = r_u16(vector);
                w_u16(object + 0x58, result);
                result = r_u16(vector + 2);
                w_u16(object + 0x5a, result);
                result = r_u16(vector + 4);
            }
            w_u16(object + 0x5c, result);
        }
    }
    if (scale_channel != 0)
    {
        result = ResetVectorCursor(scale_channel, scale_channel != 0 ? (uint8 *)psx_addr(scale_state, 4) : 0);
        uint32 vector = result;
        if (vector != 0)
        {
            result = r_u16(vector);
            w_u16(object + 0x68, result);
            result = r_u16(vector + 2);
            w_u16(object + 0x6a, result);
            result = r_u16(vector + 4);
            w_u16(object + 0x6c, result);
        }
    }
    return result;
}

uint32 SeekObjectPath(uint32 object, uint32 selector, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008321c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    ObjectPathSource source;
    uint32 result = FindObjectPaths(object, &source);
    if (result == 0)
        return 0;
    uint32 data = result;
    if (state == 0)
    {
        result = FindIntroPathState(object, source);
        state = result;
        if (state == 0)
            return result;
    }
    uint32 rotation_state = state + 4;
    uint32 scale_state = state + 8;
    uint32 key = selector;
    result = (uint32)(sint16)(selector & 0xffff);
    if ((sint32)result == -1)
    {
        result = ObjectPathDuration(object);
        key = result;
    }
    uint32 position_channel = r_u32(data);
    uint32 rotation_channel = r_u32(data + 4);
    uint32 scale_channel = r_u32(data + 8);
    if (state != 0 && position_channel != 0)
    {
        SeekPathCursor(position_channel, state, key & 0xffff);
        uint8 position_sample[8];
        for (uint32 i = 0; i < 3; ++i)
        {
            WriteLe16(position_sample + i * 2, (uint16)r_u16(frame + 0x10 + i * 2));
        }
        InterpolatePath(position_channel, (position_channel != 0 && state != 0) ? (uint8 *)psx_addr(state, 4) : 0, position_sample, frame);
        result = source == PathFromModel;
        if (result != 0)
            result = ApplyRelativePathPosition(object, position_sample);
        else
        {
            result = ReadLe16(position_sample + 0);
            w_u16(object + 0x58, result);
            result = ReadLe16(position_sample + 2);
            w_u16(object + 0x5a, result);
            result = ReadLe16(position_sample + 4);
            w_u16(object + 0x5c, result);
        }
    }
    if (rotation_state != 0 && rotation_channel != 0)
    {
        SeekPathCursor(rotation_channel, rotation_state, key & 0xffff);
        uint8 angles[8];
        if (InterpolatePath(rotation_channel, (uint8 *)psx_addr(rotation_state, 4), angles, frame) != 0)
        {
            uint32 components = r_u8(rotation_channel + 6) == 1 ? 4 : 3;
            for (uint32 axis = 0; axis < components; ++axis)
            {
                w_u16(object + 0x60 + axis * 2, ReadLe16(angles + axis * 2));
            }
        }
        result = source == PathFromModel;
        if (result != 0)
            result = ApplyIntroPathRotation(object, result, frame);
    }
    if (scale_state != 0 && scale_channel != 0)
    {
        SeekPathCursor(scale_channel, scale_state, key & 0xffff);
        uint8 scale_sample[8];
        for (uint32 i = 0; i < 3; ++i)
        {
            WriteLe16(scale_sample + i * 2, (uint16)r_u16(frame + 0x18 + i * 2));
        }
        InterpolatePath(scale_channel, (scale_channel != 0 && scale_state != 0) ? (uint8 *)psx_addr(scale_state, 4) : 0, scale_sample, frame);
        result = ReadLe16(scale_sample + 0);
        w_u16(object + 0x68, result);
        result = ReadLe16(scale_sample + 4);
        w_u16(object + 0x6a, result);
        result = ReadLe16(scale_sample + 2);
        w_u16(object + 0x6c, result);
    }
    return result;
}

static uint32 StepPathPosition(uint32 object, uint32 links, uint32 state, uint32 direction, ObjectPathSource source, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082b34, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 path = r_u32(links);
    if (path == 0)
        return 0xffffffff;
    const uint8 *point = 0;
    uint8 sample[8];
    if ((sint32)direction > 0)
    {
        point = SamplePathForward(path, (path != 0 && state != 0) ? (uint8 *)psx_addr(state, 4) : 0, sample, frame);
    }
    else if ((sint32)direction < 0)
    {
        point = SamplePathBackward(path, (path != 0 && state != 0) ? (uint8 *)psx_addr(state, 4) : 0, sample, frame);
    }
    else
    {
        uint32 result = InterpolatePath(path, (path != 0 && state != 0) ? (uint8 *)psx_addr(state, 4) : 0, sample, frame);
        if (result != 0)
            point = sample;
    }
    if (point == 0)
        return 1;
    if (source == PathFromModel)
        ApplyRelativePathPosition(object, point);
    else
    {
        w_u16(object + 0x58, ReadLe16(point));
        w_u16(object + 0x5a, ReadLe16(point + 2));
        w_u16(object + 0x5c, ReadLe16(point + 4));
    }
    return 0;
}

static uint32 StepPathRotation(uint32 object, uint32 links, uint32 state, uint32 direction, ObjectPathSource source, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082c10, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = r_u32(object + 0x18);
    uint32 path = r_u32(links + 4);
    if ((flags & 2) != 0)
    {
        sint32 x = r_s16(object + 0x58);
        sint32 y = r_s16(object + 0x5a);
        sint32 previous_y = r_s16(object + 0x72);
        sint32 previous_x = r_s16(object + 0x70);
        uint32 angle = G3AngleFromXY((uint32)(y - previous_y), (uint32)(x - previous_x));
        w_u16(object + 0x64, angle + 0x400);
        return 0xffffffff;
    }
    if (path == 0)
        return 0xffffffff;
    uint32 result = 0;
    if ((sint32)direction > 0)
        result = AdvancePathCursor(path, (path != 0 && state + 4 != 0) ? (uint8 *)psx_addr(state + 4, 4) : 0) == 0;
    else if ((sint32)direction < 0)
        result = RetreatPathCursor(path, (path != 0 && state + 4 != 0) ? (uint8 *)psx_addr(state + 4, 4) : 0) == 0;
    if (result != 0)
        return result;
    uint8 angles[8];
    if (InterpolatePath(path, (path != 0 && state + 4 != 0) ? (uint8 *)psx_addr(state + 4, 4) : 0, angles, frame) == 0)
        return 1;
    w_u16(object + 0x60, ReadLe16(angles + 0));
    w_u16(object + 0x62, ReadLe16(angles + 2));
    uint32 angle = ReadLe16(angles + 4);
    w_u16(object + 0x64, angle);
    if (source == PathFromModel)
        ApplyIntroPathRotation(object, angle, frame);
    return 0;
}

static uint32 StepPathScale(uint32 object, uint32 links, uint32 state, uint32 direction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082d30, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 path = r_u32(links + 8);
    if (path == 0)
        return 0xffffffff;
    const uint8 *point = 0;
    uint8 sample[8];
    if ((sint32)direction > 0)
        point = SamplePathForward(path, (path != 0 && state + 8 != 0) ? (uint8 *)psx_addr(state + 8, 4) : 0, sample, frame);
    else if ((sint32)direction < 0)
        point = SamplePathBackward(path, (path != 0 && state + 8 != 0) ? (uint8 *)psx_addr(state + 8, 4) : 0, sample, frame);
    else if (InterpolatePath(path, (path != 0 && state + 8 != 0) ? (uint8 *)psx_addr(state + 8, 4) : 0, sample, frame) != 0)
        point = sample;
    if (point == 0)
        return 1;
    w_u16(object + 0x68, ReadLe16(point));
    w_u16(object + 0x6a, ReadLe16(point + 4));
    w_u16(object + 0x6c, ReadLe16(point + 2));
    return 0;
}

uint32 StepObjectPath(uint32 object, uint32 state, uint32 direction, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082de4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    ObjectPathSource source;
    uint32 links = FindObjectPaths(object, &source);
    if (links == 0)
        return 0xffffffff;
    if (state == 0)
    {
        state = FindIntroPathState(object, source);
        if (state == 0)
            return 0xffffffff;
    }
    uint32 translation = StepPathPosition(object, links, state, direction, source, frame);
    uint32 rotation = StepPathRotation(object, links, state, direction, source, frame);
    uint32 scale = StepPathScale(object, links, state, direction, frame);
    uint32 result = 0xffffffff;
    if (translation != 0xffffffff || rotation != 0xffffffff || scale != 0xffffffff)
        result = translation != 0 && rotation != 0 && scale != 0;
    if (result == 1)
        G3Function800193F8(0x4000, object, frame);
    return result;
}
