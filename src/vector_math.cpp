#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 AngleBetweenDirections(const sint16 *dir0, const sint16 *dir1)
{
    FUNCTION_MARKER(0x8002F540, "SLUS_008.06");
    uint32 left = dir0[0];
    uint32 right = dir1[0];
    uint32 product_x = left * right;
    if (left == right)
    {
        left = dir0[1];
        right = dir1[1];
        if (left == right)
        {
            left = dir0[2];
            right = dir1[2];
            if (left == right)
                return 0;
        }
        left = dir0[0];
        right = dir1[0];
        product_x = left * right;
    }
    left = dir0[1];
    right = dir1[1];
    uint32 product_y = left * right;
    left = dir0[2];
    right = dir1[2];
    uint32 product_z = left * right;
    uint32 rounded = product_x + product_y + product_z + 2048;
    sint32 dot = (sint32)rounded >> 12;
    if (dot > 4096)
        dot = 4096;
    if (dot < -4096)
        dot = -4096;
    uint32 square = dot * (uint32)dot;
    uint32 remainder = 4096 - ((sint32)square >> 12);
    uint32 root = FixedSquareRoot12(remainder);
    uint32 angle = AngleFromXY(root, (uint32)dot);
    return ((sint16)angle);
}

uint32 AngleDifference(uint32 start_angle, uint32 end_angle)
{
    FUNCTION_MARKER(0x80038b48, "SLUS_008.06");
    uint32 delta = (end_angle & 0xfff) - (start_angle & 0xfff) & 0xfff;
    if (delta >= 0x800)
        delta |= 0xf000;
    return ((sint16)(delta & 0xffff));
}

uint32 StepTowardAngle(sint16 &angle, uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x80038aa8, "SLUS_008.06");
    uint32 current = angle;
    uint32 requested = ((sint32)(target << 16) >> 16);
    uint32 difference = AngleDifference(current, requested);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_step = (sint32)(step << 16) >> 16;
    uint32 result = 0;
    if (signed_difference < -signed_step)
        current -= step;
    else if (signed_step < signed_difference)
        current += step;
    else
    {
        current = target;
        result = 1;
    }
    angle = (sint16)(current & 0xfff);
    return result;
}

uint32 ApproachCoordinate(sint16 &value, uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x800787e0, "SLUS_008.06");
    sint32 signed_step = (sint32)(step << 16) >> 16;
    sint32 signed_target = (sint32)(target << 16) >> 16;
    sint32 current = value;
    uint32 raw = (uint16)value;
    if (current + signed_step < signed_target)
        value = (sint16)(raw + step);
    current = value;
    bool decrease = signed_target < current - signed_step;
    raw = (uint16)value;
    uint32 result = raw - step;
    if (decrease)
        value = (sint16)result;
    return result;
}

const sint16 n_vectors[244][4] = {
#include "normal_vectors.inc"
};

const sint16 *ModelNormal(uint32 index)
{
    if (index >= sizeof(n_vectors) / sizeof(n_vectors[0]))
        abort();
    return n_vectors[index];
}

void LoadModelNormal(uint32 slot, uint32 index)
{
    const sint16 *normal = ModelNormal(index);
    xport_gte_write_data(slot * 2, (uint16)normal[0] | (uint32)(uint16)normal[1] << 16);
    xport_gte_write_data(slot * 2 + 1, (uint16)normal[2] | (uint32)(uint16)normal[3] << 16);
}

uint32 ComputeDirectionAngles(uint16 output[3], sint32 x, sint32 y, sint32 z)
{
    FUNCTION_MARKER(0x800144cc, "SLUS_008.06");
    uint32 delta_x = x;
    uint32 delta_y = y;
    uint32 delta_z = z;
    uint32 square_x = delta_x * delta_x;
    uint32 square_y = delta_y * delta_y;
    uint32 sq_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)sq_sum > 0x08000000)
    {
        uint32 root = FixedSquareRoot12(sq_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = ((sint32)root >> 6);
    }
    else if ((sint32)sq_sum > 0x00080000)
    {
        uint32 root = FixedSquareRoot(sq_sum << 4, 4);
        horizontal = ((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = FixedSquareRoot12(sq_sum << 12);
        horizontal = ((sint32)root >> 12);
    }
    uint32 pitch = AngleFromXY(delta_z, horizontal);
    uint32 output_pitch = uint32(0) - pitch;
    output[0] = (uint16)output_pitch;
    output[1] = 0;
    uint32 yaw = AngleFromXY(delta_y, delta_x);
    uint32 result = yaw + 1024;
    output[2] = (uint16)result;
    return result;
}

uint32 ComputeDirectionAndDistance(uint16 output[3], const uint16 origin[3], const uint16 target[3])
{
    FUNCTION_MARKER(0x8005a1d8, "SLUS_008.06");
    ComputeDirectionAngles(output, (sint16)target[0] - (sint16)origin[0], (sint16)target[1] - (sint16)origin[1], (sint16)target[2] - (sint16)origin[2]);
    sint16 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference[axis] = (sint16)(origin[axis] - target[axis]);
    }
    return FixedVectorLength(difference[0], difference[1], difference[2]);
}

uint32 EstimateVectorLength(const uint16 vector[3])
{
    FUNCTION_MARKER(0x8002FB10, "SLUS_008.06");
    uint32 x = ((sint16)vector[0]);
    uint32 z = ((sint16)vector[2]);
    if ((sint32)x < 0)
        x = 0 - x;
    uint32 y = ((sint16)vector[1]);
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)y < 0)
        y = 0 - y;
    if (x > y)
    {
        uint32 swap = x;
        x = y;
        y = swap;
    }
    if (y > z)
    {
        uint32 swap = y;
        y = z;
        z = swap;
    }
    if (x > y)
    {
        uint32 swap = x;
        x = y;
        y = swap;
    }
    uint32 weighted = z * 30 + y * 12 + x * 9;
    return (sint32)weighted >> 5;
}

uint32 FixedVectorLength(sint16 x, sint16 y, sint16 z)
{
    FUNCTION_MARKER(0x8002fa50, "SLUS_008.06");
    uint32 xx = (x * x);
    uint32 yy = (y * y);
    uint32 zz = (z * z);
    uint32 result = FixedSquareRoot((xx + yy + zz) << 4, 4);
    return (sint32)(result + 8) >> 4;
}

uint32 ScaleVectorToLength(uint16 output[3], uint32 length, sint16 x, sint16 y, sint16 z)
{
    FUNCTION_MARKER(0x8002f9a8, "SLUS_008.06");
    uint32 mag = FixedVectorLength(x, y, z);
    sint32 numerator = (sint32)(length << 16) >> 4;
    uint32 factor = mag == 0 ? 0 : (uint32)(numerator / (sint32)mag);
    output[0] = (uint16)((sint32)(factor * x) >> 12);
    output[1] = (uint16)((sint32)(factor * y) >> 12);
    uint32 result = ((sint32)(factor * z) >> 12);
    output[2] = (uint16)result;
    return result;
}

uint32 RotateVectorXY(uint16 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f8e4, "SLUS_008.06");
    uint32 signed_angle = ((sint16)(angle & 0xffff));
    uint32 x_bits = vector[0];
    uint32 y_bits = vector[1];
    uint32 s_bits = FixedSine(signed_angle);
    uint32 c_bits = FixedCosine(signed_angle);
    sint32 x = (sint16)(x_bits & 0xffff);
    sint32 y = (sint16)(y_bits & 0xffff);
    sint32 s = (sint16)(s_bits & 0xffff);
    sint32 c = (sint16)(c_bits & 0xffff);
    uint32 cx = (c * x);
    uint32 sy = (s * y);
    uint32 sx = (s * x);
    uint32 cy = (c * y);
    uint32 output_x = ((sint32)(cx - sy) >> 12);
    vector[0] = (uint16)output_x;
    uint32 output_y = ((sint32)(sx + cy) >> 12);
    vector[1] = (uint16)output_y;
    return output_y;
}

uint32 NormalizeVectorFixed(uint16 *vector)
{
    FUNCTION_MARKER(0x8002fee0, "SLUS_008.06");
    uint32 mag = FixedVectorLength(vector[0], vector[1], vector[2]);
    if (mag == 0)
        return 0;
    uint32 x = ((sint16)vector[0]);
    uint32 scaled_x = (uint32)((sint32)(x << 12) / (sint32)mag);
    uint32 y = ((sint16)vector[1]);
    uint32 scaled_y = (uint32)((sint32)(y << 12) / (sint32)mag);
    uint32 z = ((sint16)vector[2]);
    uint32 result = (uint32)((sint32)(z << 12) / (sint32)mag);
    vector[0] = (uint16)scaled_x;
    vector[1] = (uint16)scaled_y;
    vector[2] = (uint16)result;
    return result;
}

static const uint32 angle_samples[513] = {
    0x10000000, 0x10000006, 0x1000000d, 0x10000013, 0x10000019, 0x1000001f, 0x10000026, 0x1000002c, 0x10000032, 0x10000039, 0x1000003f, 0x0fff0045, 0x0fff004b, 0x0fff0052, 0x0fff0058, 0x0fff005e, 0x0fff0065, 0x0fff006b, 0x0ffe0071, 0x0ffe0077, 0x0ffe007e, 0x0ffe0084, 0x0ffe008a, 0x0ffd0090, 0x0ffd0097, 0x0ffd009d, 0x0ffd00a3, 0x0ffc00aa, 0x0ffc00b0, 0x0ffc00b6, 0x0ffc00bc, 0x0ffb00c3, 0x0ffb00c9, 0x0ffb00cf, 0x0ffa00d6, 0x0ffa00dc, 0x0ffa00e2, 0x0ff900e8, 0x0ff900ef, 0x0ff900f5, 0x0ff800fb, 0x0ff80101, 0x0ff80108, 0x0ff7010e, 0x0ff70114, 0x0ff6011b, 0x0ff60121, 0x0ff50127, 0x0ff5012d, 0x0ff40134, 0x0ff4013a, 0x0ff30140, 0x0ff30146, 0x0ff2014d, 0x0ff20153, 0x0ff10159, 0x0ff1015f, 0x0ff00166, 0x0ff0016c, 0x0fef0172, 0x0fef0178, 0x0fee017f, 0x0fed0185, 0x0fed018b, 0x0fec0191, 0x0fec0198, 0x0feb019e, 0x0fea01a4, 0x0fea01aa, 0x0fe901b1, 0x0fe801b7, 0x0fe801bd, 0x0fe701c3, 0x0fe601ca,
    0x0fe601d0, 0x0fe501d6, 0x0fe401dc, 0x0fe301e3, 0x0fe301e9, 0x0fe201ef, 0x0fe101f5, 0x0fe001fc, 0x0fe00202, 0x0fdf0208, 0x0fde020e, 0x0fdd0215, 0x0fdc021b, 0x0fdc0221, 0x0fdb0227, 0x0fda022d, 0x0fd90234, 0x0fd8023a, 0x0fd70240, 0x0fd60246, 0x0fd5024d, 0x0fd50253, 0x0fd40259, 0x0fd3025f, 0x0fd20265, 0x0fd1026c, 0x0fd00272, 0x0fcf0278, 0x0fce027e, 0x0fcd0284, 0x0fcc028b, 0x0fcb0291, 0x0fca0297, 0x0fc9029d, 0x0fc802a3, 0x0fc702aa, 0x0fc602b0, 0x0fc502b6, 0x0fc402bc, 0x0fc302c2, 0x0fc202c9, 0x0fc002cf, 0x0fbf02d5, 0x0fbe02db, 0x0fbd02e1, 0x0fbc02e8, 0x0fbb02ee, 0x0fba02f4, 0x0fb802fa, 0x0fb70300, 0x0fb60306, 0x0fb5030d, 0x0fb40313, 0x0fb30319, 0x0fb1031f, 0x0fb00325, 0x0faf032b, 0x0fae0332, 0x0fac0338, 0x0fab033e, 0x0faa0344, 0x0fa8034a, 0x0fa70350, 0x0fa60356, 0x0fa5035d, 0x0fa30363, 0x0fa20369, 0x0fa1036f, 0x0f9f0375, 0x0f9e037b, 0x0f9c0381, 0x0f9b0388, 0x0f9a038e, 0x0f980394,
    0x0f97039a, 0x0f9503a0, 0x0f9403a6, 0x0f9303ac, 0x0f9103b2, 0x0f9003b9, 0x0f8e03bf, 0x0f8d03c5, 0x0f8b03cb, 0x0f8a03d1, 0x0f8803d7, 0x0f8703dd, 0x0f8503e3, 0x0f8403e9, 0x0f8203ef, 0x0f8103f6, 0x0f7f03fc, 0x0f7d0402, 0x0f7c0408, 0x0f7a040e, 0x0f790414, 0x0f77041a, 0x0f760420, 0x0f740426, 0x0f72042c, 0x0f710432, 0x0f6f0438, 0x0f6d043e, 0x0f6c0444, 0x0f6a044b, 0x0f680451, 0x0f670457, 0x0f65045d, 0x0f630463, 0x0f610469, 0x0f60046f, 0x0f5e0475, 0x0f5c047b, 0x0f5a0481, 0x0f590487, 0x0f57048d, 0x0f550493, 0x0f530499, 0x0f51049f, 0x0f5004a5, 0x0f4e04ab, 0x0f4c04b1, 0x0f4a04b7, 0x0f4804bd, 0x0f4604c3, 0x0f4504c9, 0x0f4304cf, 0x0f4104d5, 0x0f3f04db, 0x0f3d04e1, 0x0f3b04e7, 0x0f3904ed, 0x0f3704f3, 0x0f3504f9, 0x0f3304ff, 0x0f310505, 0x0f2f050b, 0x0f2d0511, 0x0f2b0517, 0x0f29051d, 0x0f270523, 0x0f250529, 0x0f23052f, 0x0f210534, 0x0f1f053a, 0x0f1d0540, 0x0f1b0546, 0x0f19054c, 0x0f170552,
    0x0f150558, 0x0f13055e, 0x0f110564, 0x0f0e056a, 0x0f0c0570, 0x0f0a0576, 0x0f08057c, 0x0f060581, 0x0f040587, 0x0f02058d, 0x0eff0593, 0x0efd0599, 0x0efb059f, 0x0ef905a5, 0x0ef705ab, 0x0ef405b1, 0x0ef205b6, 0x0ef005bc, 0x0eee05c2, 0x0eeb05c8, 0x0ee905ce, 0x0ee705d4, 0x0ee405da, 0x0ee205df, 0x0ee005e5, 0x0edd05eb, 0x0edb05f1, 0x0ed905f7, 0x0ed605fd, 0x0ed40602, 0x0ed20608, 0x0ecf060e, 0x0ecd0614, 0x0ecb061a, 0x0ec8061f, 0x0ec60625, 0x0ec3062b, 0x0ec10631, 0x0ebf0637, 0x0ebc063c, 0x0eba0642, 0x0eb70648, 0x0eb5064e, 0x0eb20654, 0x0eb00659, 0x0ead065f, 0x0eab0665, 0x0ea8066b, 0x0ea60670, 0x0ea30676, 0x0ea1067c, 0x0e9e0682, 0x0e9b0687, 0x0e99068d, 0x0e960693, 0x0e940699, 0x0e91069e, 0x0e8f06a4, 0x0e8c06aa, 0x0e8906af, 0x0e8706b5, 0x0e8406bb, 0x0e8106c1, 0x0e7f06c6, 0x0e7c06cc, 0x0e7906d2, 0x0e7706d7, 0x0e7406dd, 0x0e7106e3, 0x0e6f06e8, 0x0e6c06ee, 0x0e6906f4, 0x0e6606f9, 0x0e6406ff,
    0x0e610705, 0x0e5e070a, 0x0e5b0710, 0x0e590715, 0x0e56071b, 0x0e530721, 0x0e500726, 0x0e4d072c, 0x0e4b0732, 0x0e480737, 0x0e45073d, 0x0e420742, 0x0e3f0748, 0x0e3c074e, 0x0e3a0753, 0x0e370759, 0x0e34075e, 0x0e310764, 0x0e2e076a, 0x0e2b076f, 0x0e280775, 0x0e25077a, 0x0e220780, 0x0e1f0785, 0x0e1c078b, 0x0e190790, 0x0e160796, 0x0e13079b, 0x0e1007a1, 0x0e0d07a6, 0x0e0a07ac, 0x0e0707b2, 0x0e0407b7, 0x0e0107bd, 0x0dfe07c2, 0x0dfb07c8, 0x0df807cd, 0x0df507d2, 0x0df207d8, 0x0def07dd, 0x0dec07e3, 0x0de907e8, 0x0de607ee, 0x0de307f3, 0x0ddf07f9, 0x0ddc07fe, 0x0dd90804, 0x0dd60809, 0x0dd3080e, 0x0dd00814, 0x0dcc0819, 0x0dc9081f, 0x0dc60824, 0x0dc3082a, 0x0dc0082f, 0x0dbc0834, 0x0db9083a, 0x0db6083f, 0x0db30845, 0x0db0084a, 0x0dac084f, 0x0da90855, 0x0da6085a, 0x0da2085f, 0x0d9f0865, 0x0d9c086a, 0x0d99086f, 0x0d950875, 0x0d92087a, 0x0d8f087f, 0x0d8b0885, 0x0d88088a, 0x0d85088f, 0x0d810895,
    0x0d7e089a, 0x0d7a089f, 0x0d7708a5, 0x0d7408aa, 0x0d7008af, 0x0d6d08b4, 0x0d6908ba, 0x0d6608bf, 0x0d6208c4, 0x0d5f08c9, 0x0d5c08cf, 0x0d5808d4, 0x0d5508d9, 0x0d5108de, 0x0d4e08e4, 0x0d4a08e9, 0x0d4708ee, 0x0d4308f3, 0x0d4008f8, 0x0d3c08fe, 0x0d390903, 0x0d350908, 0x0d32090d, 0x0d2e0912, 0x0d2a0918, 0x0d27091d, 0x0d230922, 0x0d200927, 0x0d1c092c, 0x0d180931, 0x0d150937, 0x0d11093c, 0x0d0e0941, 0x0d0a0946, 0x0d06094b, 0x0d030950, 0x0cff0955, 0x0cfb095a, 0x0cf8095f, 0x0cf40965, 0x0cf0096a, 0x0ced096f, 0x0ce90974, 0x0ce50979, 0x0ce1097e, 0x0cde0983, 0x0cda0988, 0x0cd6098d, 0x0cd20992, 0x0ccf0997, 0x0ccb099c, 0x0cc709a1, 0x0cc309a6, 0x0cc009ab, 0x0cbc09b0, 0x0cb809b5, 0x0cb409ba, 0x0cb009bf, 0x0cac09c4, 0x0ca909c9, 0x0ca509ce, 0x0ca109d3, 0x0c9d09d8, 0x0c9909dd, 0x0c9509e2, 0x0c9109e7, 0x0c8e09ec, 0x0c8a09f1, 0x0c8609f6, 0x0c8209fb, 0x0c7e09ff, 0x0c7a0a04, 0x0c760a09, 0x0c720a0e,
    0x0c6e0a13, 0x0c6a0a18, 0x0c660a1d, 0x0c620a22, 0x0c5e0a26, 0x0c5a0a2b, 0x0c560a30, 0x0c520a35, 0x0c4e0a3a, 0x0c4a0a3f, 0x0c460a44, 0x0c420a48, 0x0c3e0a4d, 0x0c3a0a52, 0x0c360a57, 0x0c320a5c, 0x0c2e0a60, 0x0c2a0a65, 0x0c260a6a, 0x0c220a6f, 0x0c1e0a73, 0x0c190a78, 0x0c150a7d, 0x0c110a82, 0x0c0d0a86, 0x0c090a8b, 0x0c050a90, 0x0c010a95, 0x0bfc0a99, 0x0bf80a9e, 0x0bf40aa3, 0x0bf00aa7, 0x0bec0aac, 0x0be80ab1, 0x0be30ab5, 0x0bdf0aba, 0x0bdb0abf, 0x0bd70ac3, 0x0bd20ac8, 0x0bce0acd, 0x0bca0ad1, 0x0bc60ad6, 0x0bc10adb, 0x0bbd0adf, 0x0bb90ae4, 0x0bb50ae8, 0x0bb00aed, 0x0bac0af2, 0x0ba80af6, 0x0ba30afb, 0x0b9f0aff, 0x0b9b0b04, 0x0b970b08, 0x0b920b0d, 0x0b8e0b11, 0x0b890b16, 0x0b850b1b, 0x0b810b1f, 0x0b7c0b24, 0x0b780b28, 0x0b740b2d, 0x0b6f0b31, 0x0b6b0b36, 0x0b660b3a, 0x0b620b3e, 0x0b5e0b43, 0x0b590b47, 0x0b550b4c, 0x0b500b50,
};

static uint32 FirstOctantCosine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b494, "SLUS_008.06");
    return ((sint16)(angle_samples[angle] >> 16));
}

static uint32 FirstOctantSine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b5b4, "SLUS_008.06");
    return ((sint16)angle_samples[angle]);
}

static AnglePair FirstOctantCosineAndSine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b6d4, "SLUS_008.06");
    uint32 sample = angle_samples[angle];
    AnglePair result;
    result.cosine = sample >> 16;
    result.sine = sample & 0xffff;
    return result;
}

uint32 FixedCosine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b470, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    uint32 component;
    bool negative;
    switch (angle >> 9)
    {
        case 0:
            return FirstOctantCosine(angle);
        case 1:
            index = 0x400 - angle;
            component = 0;
            negative = false;
            break;
        case 2:
            index = angle - 0x400;
            component = 0;
            negative = true;
            break;
        case 3:
            index = 0x800 - angle;
            component = 2;
            negative = true;
            break;
        case 4:
            index = angle - 0x800;
            component = 2;
            negative = true;
            break;
        case 5:
            index = 0x0c00 - angle;
            component = 0;
            negative = true;
            break;
        case 6:
            index = angle - 0x0c00;
            component = 0;
            negative = false;
            break;
        default:
            index = 0x1000 - angle;
            component = 2;
            negative = false;
            break;
    }
    sint32 value = (sint16)(angle_samples[index] >> (component * 8));
    return (uint32)(negative ? -value : value);
}

uint32 FixedSine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b590, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    uint32 component;
    bool negative;
    switch (angle >> 9)
    {
        case 0:
            return FirstOctantSine(angle);
        case 1:
            index = 0x400 - angle;
            component = 2;
            negative = false;
            break;
        case 2:
            index = angle - 0x400;
            component = 2;
            negative = false;
            break;
        case 3:
            index = 0x800 - angle;
            component = 0;
            negative = false;
            break;
        case 4:
            index = angle - 0x800;
            component = 0;
            negative = true;
            break;
        case 5:
            index = 0x0c00 - angle;
            component = 2;
            negative = true;
            break;
        case 6:
            index = angle - 0x0c00;
            component = 2;
            negative = true;
            break;
        default:
            index = 0x1000 - angle;
            component = 0;
            negative = true;
            break;
    }
    sint32 value = (sint16)(angle_samples[index] >> (component * 8));
    return (uint32)(negative ? -value : value);
}

AnglePair FixedCosineAndSine(uint32 angle)
{
    FUNCTION_MARKER(0x8005b6b0, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    bool swap;
    bool negate_c;
    bool negate_s;
    switch (angle >> 9)
    {
        case 0:
            return FirstOctantCosineAndSine(angle);
        case 1:
            index = 0x400 - angle;
            swap = true;
            negate_c = false;
            negate_s = false;
            break;
        case 2:
            index = angle - 0x400;
            swap = true;
            negate_c = true;
            negate_s = false;
            break;
        case 3:
            index = 0x800 - angle;
            swap = false;
            negate_c = true;
            negate_s = false;
            break;
        case 4:
            index = angle - 0x800;
            swap = false;
            negate_c = true;
            negate_s = true;
            break;
        case 5:
            index = 0x0c00 - angle;
            swap = true;
            negate_c = true;
            negate_s = true;
            break;
        case 6:
            index = angle - 0x0c00;
            swap = true;
            negate_c = false;
            negate_s = true;
            break;
        default:
            index = 0x1000 - angle;
            swap = false;
            negate_c = false;
            negate_s = true;
            break;
    }
    uint32 sample = angle_samples[index];
    AnglePair result;
    result.cosine = swap ? sample & 0xffff : sample >> 16;
    result.sine = swap ? sample >> 16 : sample & 0xffff;
    if (negate_c)
        result.cosine = 0 - result.cosine;
    if (negate_s)
        result.sine = 0 - result.sine;
    return result;
}

uint32 AngleFromCosine(uint32 cosine)
{
    FUNCTION_MARKER(0x8002f290, "SLUS_008.06");
    uint32 angle = 512;
    uint32 step = 256;
    bool negative = (sint16)(cosine & 0xffff) < 0;
    uint32 mag = negative ? 0 - cosine : cosine;
    sint32 target = (sint16)(mag & 0xffff);
    if (target != 0)
    {
        while ((step & 0xffff) != 0)
        {
            uint32 argument = ((sint16)(angle & 0xffff));
            uint32 word = FixedCosine(argument);
            sint32 value = (sint16)(word & 0xffff);
            if (value < target)
                angle -= step;
            else
                angle += step;
            step = ((sint32)(step << 16) >> 17);
            if (value == target)
                break;
        }
    }
    if (negative)
        angle = 2048 - angle;
    return ((sint16)(angle & 0xffff));
}

uint32 FixedSquareRoot(uint32 value, uint32 scale)
{
    FUNCTION_MARKER(0x8002f448, "SLUS_008.06");
    if (value == 0)
        return 0;
    uint32 leading = 31;
    uint32 mask = 0x80000000;
    if ((sint32)value >= 0)
    {
        do
        {
            mask = ((sint32)mask >> 1);
            --leading;
        } while ((mask & value) == 0);
    }
    uint32 exponent = leading >> 1;
    uint32 half_scale = ((sint32)(scale + (scale >> 31)) >> 1);
    uint32 root = uint32(1) << (exponent + half_scale & 31);
    uint32 place = root;
    uint32 trial = uint32(1) << (exponent << 1 & 31);
    uint32 increment = trial;
    uint32 remaining = exponent - 1;
    uint32 remainder = value - trial;
    if (remaining != 0xffffffff)
    {
        increment = ((sint32)increment >> 2);
        do
        {
            uint32 candidate = remainder - (trial + increment);
            place = ((sint32)place >> 1);
            trial = ((sint32)trial >> 1);
            if ((sint32)candidate >= 0)
            {
                remainder = candidate;
                trial += increment;
                root |= place;
            }
            --remaining;
            increment = ((sint32)increment >> 2);
        } while (remaining != 0xffffffff);
    }
    remainder <<= scale & 31;
    trial <<= scale & 31;
    place = ((sint32)place >> 1);
    increment = uint32(1) << (scale & 31);
    if (place == 0)
        return root;
    increment = ((sint32)increment >> 2);
    do
    {
        uint32 candidate = remainder - (trial + increment);
        trial = ((sint32)trial >> 1);
        if ((sint32)candidate >= 0)
        {
            remainder = candidate;
            trial += increment;
            root |= place;
        }
        place = ((sint32)place >> 1);
        increment = ((sint32)increment >> 2);
    } while (place != 0);
    return root;
}

uint32 FixedSquareRoot12(uint32 value)
{
    FUNCTION_MARKER(0x8002f368, "SLUS_008.06");
    if (value == 0)
        return 0;
    uint32 leading = 31;
    uint32 mask = 0x80000000;
    if ((sint32)value >= 0)
    {
        do
        {
            mask = ((sint32)mask >> 1);
            --leading;
        } while ((mask & value) == 0);
    }
    uint32 exponent = leading >> 1;
    uint32 root = uint32(1) << (exponent + 6 & 31);
    uint32 place = root;
    uint32 trial = uint32(1) << (exponent << 1 & 31);
    uint32 increment = trial;
    uint32 remaining = exponent - 1;
    uint32 remainder = value - trial;
    if (remaining != 0xffffffff)
    {
        increment = ((sint32)increment >> 2);
        do
        {
            uint32 candidate = remainder - (trial + increment);
            place = ((sint32)place >> 1);
            trial = ((sint32)trial >> 1);
            if ((sint32)candidate >= 0)
            {
                remainder = candidate;
                trial += increment;
                root |= place;
            }
            --remaining;
            increment = ((sint32)increment >> 2);
        } while (remaining != 0xffffffff);
    }
    remainder <<= 12;
    trial <<= 12;
    increment = 4096;
    for (;;)
    {
        place = ((sint32)place >> 1);
        increment = ((sint32)increment >> 2);
        if (place == 0)
            break;
        uint32 candidate = remainder - (trial + increment);
        trial = ((sint32)trial >> 1);
        if ((sint32)candidate >= 0)
        {
            remainder = candidate;
            trial += increment;
            root |= place;
        }
    }
    return root;
}

uint32 AngleFromXY(uint32 y, uint32 x)
{
    FUNCTION_MARKER(0x8002f240, "SLUS_008.06");
    if (x == 0)
        return (sint32)y < 0 ? uint32(0xfffffc00) : uint32(1024);
    if (y == 0)
        return (sint32)x < 1 ? uint32(2048) : uint32(0);
    uint32 result = ratan2((sint32)y, (sint32)x);
    return ((sint16)(result & 0xffff));
}

uint32 Atan2(uint32 y, uint32 x)
{
    FUNCTION_MARKER(0x8002f0c4, "SLUS_008.06");
    if (x == 0)
        x = 1;
    if (y == 0)
        return (sint32)x < 1 ? 0x800 : 0;
    uint32 absolute_x = (sint32)x < 0 ? 0 - x : x;
    uint32 absolute_y = (sint32)y < 0 ? 0 - y : y;
    uint32 numerator;
    uint32 denominator;
    uint32 base;
    bool subtract;
    if ((sint32)x > 0)
    {
        if ((sint32)y > 0)
        {
            subtract = (sint32)absolute_x < (sint32)absolute_y;
            numerator = subtract ? absolute_x : absolute_y;
            denominator = subtract ? absolute_y : absolute_x;
            base = subtract ? 0x400 : 0;
        }
        else
        {
            subtract = (sint32)absolute_y < (sint32)absolute_x;
            numerator = subtract ? absolute_y : absolute_x;
            denominator = subtract ? absolute_x : absolute_y;
            base = subtract ? 0x1000 : 0xc00;
        }
    }
    else if ((sint32)y > 0)
    {
        subtract = !((sint32)absolute_x < (sint32)absolute_y);
        numerator = subtract ? absolute_y : absolute_x;
        denominator = subtract ? absolute_x : absolute_y;
        base = subtract ? 0x800 : 0x400;
    }
    else
    {
        subtract = !((sint32)absolute_y < (sint32)absolute_x);
        numerator = subtract ? absolute_x : absolute_y;
        denominator = subtract ? absolute_y : absolute_x;
        base = subtract ? 0xc00 : 0x800;
    }
    numerator <<= 9;
    uint32 quotient = (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    uint32 result = subtract ? base - quotient : base + quotient;
    return (sint32)(result << 16) >> 16;
}

uint32 FixedPlanarLength(const uint16 vector[2])
{
    FUNCTION_MARKER(0x8002FD98, "SLUS_008.06");
    uint32 x = ((sint16)vector[0]);
    uint32 xx = x * x;
    uint32 y = ((sint16)vector[1]);
    uint32 yy = y * y;
    uint32 root = FixedSquareRoot((xx + yy) << 4, 4);
    return (sint32)(root + 8) >> 4;
}

uint32 RotateVectorYZ(uint16 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f75c, "SLUS_008.06");
    uint32 signed_angle = ((sint16)(angle & 0xffff));
    uint32 stored_y = vector[1];
    uint32 stored_z = vector[2];
    uint32 s_word = FixedSine(signed_angle);
    uint32 c_word = FixedCosine(signed_angle);
    sint32 sine = (sint16)(s_word & 0xffff);
    sint32 cosine = (sint16)(c_word & 0xffff);
    sint32 y = (sint16)(stored_y & 0xffff);
    sint32 z = (sint16)(stored_z & 0xffff);
    uint32 rotated_y = cosine * y - sine * z;
    uint32 rotated_z = sine * y + (uint32)(cosine * z);
    vector[1] = (uint16)((sint32)rotated_y >> 12);
    uint32 result = ((sint32)rotated_z >> 12);
    vector[2] = (uint16)result;
    return result;
}

uint32 RotateVectorXZ(uint16 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f820, "SLUS_008.06");
    uint32 x = vector[0];
    uint32 z = vector[2];
    uint32 signed_angle = ((sint16)angle);
    uint32 sine = FixedSine(signed_angle);
    uint32 cosine = FixedCosine(signed_angle);
    x = ((sint16)x);
    z = ((sint16)z);
    sine = ((sint16)sine);
    cosine = ((sint16)cosine);
    uint32 rotated_x = cosine * x + sine * z;
    uint32 rotated_z = cosine * z - sine * x;
    vector[0] = (uint16)((sint32)rotated_x >> 12);
    uint32 result = ((sint32)rotated_z >> 12);
    vector[2] = (uint16)result;
    return result;
}

MATRIX *ScaleRotationColumns(MATRIX &matrix, const uint32 *scale)
{
    FUNCTION_MARKER(0x8005adf0, "SLUS_008.06");
    const sint16(&rows)[3][3] = matrix.m;
    sint32 col0_x = rows[0][0];
    sint32 col1_x = rows[0][1];
    sint32 col2_x = rows[0][2];
    sint32 col0_y = rows[1][0];
    sint32 col1_y = rows[1][1];
    sint32 col2_y = rows[1][2];
    sint32 col0_z = rows[2][0];
    sint32 col1_z = rows[2][1];
    xport_gte_write_data(8, scale[0]);
    xport_gte_write_data(9, (uint32)col0_x);
    xport_gte_write_data(10, (uint32)col0_y);
    xport_gte_write_data(11, (uint32)col0_z);
    xport_gte_execute(0x198003d);
    uint32 scaled_col0_x = xport_gte_read_data(9);
    uint32 scaled_col0_y = xport_gte_read_data(10);
    uint32 scaled_col0_z = xport_gte_read_data(11);
    xport_gte_write_data(8, scale[1]);
    xport_gte_write_data(9, (uint32)col1_x);
    xport_gte_write_data(10, (uint32)col1_y);
    xport_gte_write_data(11, (uint32)col1_z);
    matrix.m[0][0] = (sint16)scaled_col0_x;
    xport_gte_execute(0x198003d);
    uint32 col2_z = rows[2][2];
    matrix.m[1][0] = (sint16)scaled_col0_y;
    matrix.m[2][0] = (sint16)scaled_col0_z;
    uint32 scaled_col1_x = xport_gte_read_data(9);
    uint32 scaled_col1_y = xport_gte_read_data(10);
    uint32 scaled_col1_z = xport_gte_read_data(11);
    xport_gte_write_data(8, scale[2]);
    xport_gte_write_data(9, (uint32)col2_x);
    xport_gte_write_data(10, (uint32)col2_y);
    xport_gte_write_data(11, col2_z);
    matrix.m[0][1] = (sint16)scaled_col1_x;
    xport_gte_execute(0x198003d);
    matrix.m[1][1] = (sint16)scaled_col1_y;
    matrix.m[2][1] = (sint16)scaled_col1_z;
    uint32 scaled_col2_x = xport_gte_read_data(9);
    uint32 scaled_col2_y = xport_gte_read_data(10);
    uint32 scaled_col2_z = xport_gte_read_data(11);
    matrix.m[0][2] = (sint16)scaled_col2_x;
    matrix.m[1][2] = (sint16)scaled_col2_y;
    matrix.m[2][2] = (sint16)scaled_col2_z;
    return &matrix;
}

void LoadRotationRows(const sint16 (&rows)[3][3])
{
    uint32 rot_word0 = (uint16)rows[0][0] | (uint32)(uint16)rows[0][1] << 16;
    uint32 rot_word1 = (uint16)rows[0][2] | (uint32)(uint16)rows[1][0] << 16;
    uint32 rot_word2 = (uint16)rows[1][1] | (uint32)(uint16)rows[1][2] << 16;
    uint32 rot_word3 = (uint16)rows[2][0] | (uint32)(uint16)rows[2][1] << 16;
    uint32 rot_word4 = (uint16)rows[2][2];
    xport_gte_write_control(0, rot_word0);
    xport_gte_write_control(1, rot_word1);
    xport_gte_write_control(2, rot_word2);
    xport_gte_write_control(3, rot_word3);
    xport_gte_write_control(4, rot_word4);
}

VECTOR RotatePackedVector(const sint16 (&rows)[3][3], uint32 xy, uint32 z_pad)
{
    FUNCTION_MARKER(0x8005ada0, "SLUS_008.06");
    LoadRotationRows(rows);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z_pad);
    xport_gte_execute(0x486012);
    VECTOR result;
    result.vx = xport_gte_read_data(25);
    result.vy = xport_gte_read_data(26);
    result.vz = xport_gte_read_data(27);
    result.pad = 0;
    return result;
}

void BuildRotationMatrix(uint16 x, uint16 y, uint16 z, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005bd00, "SLUS_008.06");
    uint32 angle_x = x;
    uint32 angle_y = y;
    uint32 angle_z = ((sint16)z);
    uint32 zero_mask = 0;
    if (angle_y == 0)
        zero_mask = 2;
    if (angle_x == 0)
        zero_mask |= 1;
    if (angle_z == 0)
        zero_mask |= 4;
    if (zero_mask == 0)
    {
        AnglePair x_pair = FixedCosineAndSine(angle_x);
        AnglePair y_pair = FixedCosineAndSine(angle_y);
        AnglePair z_pair = FixedCosineAndSine(angle_z);
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, z_pair.cosine);
        xport_gte_write_data(11, z_pair.sine);
        xport_gte_write_data(8, x_pair.cosine);
        uint32 cy_cz_product = y_pair.cosine * z_pair.cosine;
        xport_gte_execute(0x198003d);
        matrix.m[0][2] = ((uint16)y_pair.sine);
        uint32 cx_cz = xport_gte_read_data(10);
        uint32 cx_cy = xport_gte_read_data(9);
        uint32 cx_sz = xport_gte_read_data(11);
        matrix.m[2][2] = ((uint16)cx_cy);
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, z_pair.cosine);
        xport_gte_write_data(11, z_pair.sine);
        xport_gte_write_data(8, x_pair.sine);
        uint32 cy_sz_product = y_pair.cosine * z_pair.sine;
        xport_gte_execute(0x198003d);
        matrix.m[0][0] = ((uint16)((sint32)cy_cz_product >> 12));
        uint32 sx_cy = xport_gte_read_data(9);
        uint32 sx_cz = xport_gte_read_data(10);
        uint32 sx_sz = xport_gte_read_data(11);
        matrix.m[1][2] = ((uint16)(0 - sx_cy));
        xport_gte_write_data(9, cx_cz);
        xport_gte_write_data(10, cx_sz);
        xport_gte_write_data(11, sx_cz);
        xport_gte_write_data(8, y_pair.sine);
        uint32 sx_sz_sy_product = sx_sz * y_pair.sine;
        xport_gte_execute(0x198003d);
        matrix.m[0][1] = ((uint16) - ((sint32)cy_sz_product >> 12));
        uint32 cx_cz_sy = xport_gte_read_data(9);
        uint32 cx_sz_sy = xport_gte_read_data(10);
        uint32 sx_cz_sy = xport_gte_read_data(11);
        uint32 product_shift = ((sint32)sx_sz_sy_product >> 12);
        matrix.m[1][0] = ((uint16)(sx_cz_sy + cx_sz));
        matrix.m[2][0] = ((uint16)(sx_sz - cx_cz_sy));
        matrix.m[1][1] = ((uint16)(cx_cz - product_shift));
        matrix.m[2][1] = ((uint16)(cx_sz_sy + sx_cz));
        return;
    }
    // packed paths also clear the high half of the fifth GTE word
    if (zero_mask == 1 || zero_mask == 2)
    {
        AnglePair xy_rot = FixedCosineAndSine(zero_mask == 1 ? angle_y : angle_x);
        AnglePair z_rot = FixedCosineAndSine(angle_z);
        xport_gte_write_control(2, xy_rot.sine & 0xffff);
        xport_gte_write_control(0, xy_rot.cosine & 0xffff);
        xport_gte_write_control(4, xy_rot.cosine & 0xffff);
        xport_gte_write_control(1, 0);
        xport_gte_write_control(3, 0);
        xport_gte_write_data(9, z_rot.cosine);
        xport_gte_write_data(10, z_rot.cosine);
        xport_gte_write_data(11, z_rot.sine);
        uint32 product = xy_rot.sine * z_rot.sine;
        xport_gte_execute(0x49e012);
        if (zero_mask == 1)
        {
            matrix.m[0][2] = ((uint16)xy_rot.sine);
            matrix.m[1][0] = ((uint16)z_rot.sine);
            matrix.m[1][1] = ((uint16)z_rot.cosine);
            matrix.m[1][2] = 0;
            matrix.m[2][2] = ((uint16)xy_rot.cosine);
            SetMatrixScaleFlag(matrix, 0);
            uint32 product_shift = ((sint32)product >> 12);
            uint32 ir_x = xport_gte_read_data(9);
            uint32 ir_y = xport_gte_read_data(10);
            uint32 ir_z = xport_gte_read_data(11);
            matrix.m[0][0] = ((uint16)ir_x);
            matrix.m[0][1] = ((uint16)(0 - ir_z));
            matrix.m[2][0] = ((uint16)(0 - ir_y));
            matrix.m[2][1] = ((uint16)product_shift);
        }
        else
        {
            matrix.m[0][0] = ((uint16)z_rot.cosine);
            matrix.m[0][1] = ((uint16)(0 - z_rot.sine));
            uint32 product_shift = ((sint32)product >> 12);
            uint32 ir_z = xport_gte_read_data(11);
            matrix.m[0][2] = 0;
            matrix.m[1][0] = ((uint16)ir_z);
            uint32 ir_x = xport_gte_read_data(9);
            matrix.m[1][1] = ((uint16)ir_x);
            matrix.m[1][2] = ((uint16)(0 - xy_rot.sine));
            uint32 ir_y = xport_gte_read_data(10);
            matrix.m[2][0] = ((uint16)product_shift);
            matrix.m[2][1] = ((uint16)ir_y);
            matrix.m[2][2] = ((uint16)xy_rot.cosine);
            SetMatrixScaleFlag(matrix, 0);
        }
        return;
    }
    if (zero_mask == 4)
    {
        AnglePair y_pair = FixedCosineAndSine(angle_y);
        uint32 saved_c = y_pair.cosine & 0xffff;
        AnglePair x_pair = FixedCosineAndSine(angle_x);
        xport_gte_write_control(0, x_pair.cosine & 0xffff);
        xport_gte_write_control(4, x_pair.cosine & 0xffff);
        uint32 masked_s = x_pair.sine & 0xffff;
        xport_gte_write_control(2, masked_s);
        xport_gte_write_control(1, 0);
        xport_gte_write_control(3, 0);
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, y_pair.cosine);
        xport_gte_write_data(11, y_pair.sine);
        uint32 product = y_pair.sine * x_pair.sine;
        xport_gte_execute(0x49e012);
        matrix.m[0][0] = ((uint16)saved_c);
        matrix.m[0][1] = 0;
        uint32 product_shift = ((sint32)product >> 12);
        matrix.m[0][2] = ((uint16)y_pair.sine);
        matrix.m[1][0] = ((uint16)product_shift);
        uint32 ir_y = xport_gte_read_data(10);
        matrix.m[1][1] = ((uint16)x_pair.cosine);
        matrix.m[1][2] = ((uint16)(0 - ir_y));
        uint32 ir_z = xport_gte_read_data(11);
        matrix.m[2][0] = ((uint16)(0 - ir_z));
        matrix.m[2][1] = ((uint16)masked_s);
        uint32 ir_x = xport_gte_read_data(9);
        matrix.m[2][2] = ((uint16)ir_x);
        SetMatrixScaleFlag(matrix, 0);
        return;
    }
    if (zero_mask == 3)
    {
        matrix.m[2][0] = 0;
        matrix.m[2][1] = 0;
        AnglePair pair = FixedCosineAndSine(angle_z);
        matrix.m[0][2] = 0;
        matrix.m[1][0] = ((uint16)pair.sine);
        matrix.m[2][2] = 0x1000;
        SetMatrixScaleFlag(matrix, 0);
        uint32 masked_c = pair.cosine & 0xffff;
        matrix.m[1][1] = ((uint16)masked_c);
        matrix.m[1][2] = 0;
        matrix.m[0][0] = ((uint16)masked_c);
        matrix.m[0][1] = ((uint16)(0 - pair.sine));
        return;
    }
    if (zero_mask == 6)
    {
        matrix.m[0][2] = 0;
        matrix.m[1][0] = 0;
        AnglePair pair = FixedCosineAndSine(angle_x);
        matrix.m[2][0] = 0;
        matrix.m[2][1] = ((uint16)pair.sine);
        matrix.m[0][0] = 0x1000;
        matrix.m[0][1] = 0;
        uint32 masked_c = pair.cosine & 0xffff;
        matrix.m[2][2] = ((uint16)masked_c);
        SetMatrixScaleFlag(matrix, 0);
        matrix.m[1][1] = ((uint16)masked_c);
        matrix.m[1][2] = ((uint16)(0 - pair.sine));
        return;
    }
    if (zero_mask == 5)
    {
        AnglePair pair = FixedCosineAndSine(angle_y);
        matrix.m[1][1] = 0x1000;
        matrix.m[1][2] = 0;
        uint32 masked_s = pair.sine & 0xffff;
        uint32 masked_c = pair.cosine & 0xffff;
        matrix.m[0][2] = ((uint16)masked_s);
        matrix.m[1][0] = 0;
        matrix.m[0][0] = ((uint16)masked_c);
        matrix.m[0][1] = 0;
        matrix.m[2][2] = ((uint16)masked_c);
        SetMatrixScaleFlag(matrix, 0);
        matrix.m[2][0] = ((uint16)(0 - pair.sine));
        matrix.m[2][1] = 0;
        return;
    }
    matrix.m[0][0] = 0x1000;
    matrix.m[0][1] = 0;
    matrix.m[0][2] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = 0x1000;
    matrix.m[1][2] = 0;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = 0x1000;
    SetMatrixScaleFlag(matrix, 0);
}

// the game keeps the scale flag between the SDK rotation and translation
typedef char MatrixScaleLayout[sizeof(((MATRIX *)0)->m) + sizeof(uint16) == offsetof(MATRIX, t) ? 1 : -1];

void SetMatrixScaleFlag(MATRIX &matrix, uint16 flag)
{
    memcpy((uint8 *)&matrix + sizeof(matrix.m), &flag, sizeof(flag));
}

uint16 MatrixScaleFlag(const MATRIX &matrix)
{
    uint16 flag;
    memcpy(&flag, (const uint8 *)&matrix + sizeof(matrix.m), sizeof(flag));
    return flag;
}

void ResetUnscaledRotation(MATRIX &matrix)
{
    memcpy(&matrix, psx_identity_rotation_words, sizeof(psx_identity_rotation_words));
}

uint32 SetIdentityRotation(MATRIX &matrix)
{
    FUNCTION_MARKER(0x8002f718, "SLUS_008.06");
    memcpy(matrix.m, psx_identity_matrix.m, sizeof(matrix.m));
    return 0x1000;
}

uint32 EffectOrigin::BuildBillboardMatrix(MATRIX &matrix, const sint16 *target, uint32 roll) const
{
    FUNCTION_MARKER(0x80041ce4, "SLUS_008.06");
    sint32 target_x = target[0];
    sint32 src_x = this->x;
    uint32 delta_x = (uint32)(target_x - src_x);
    sint32 target_y = target[1];
    sint32 src_y = this->y;
    uint32 delta_y = (uint32)(target_y - src_y);
    uint32 yaw = (Atan2(delta_y, delta_x) + 0x400) & 0xfff;
    sint32 target_z = target[2];
    sint32 src_z = this->z;
    uint32 delta_z = (uint32)(target_z - src_z);
    uint32 length = VectorLengthApprox(delta_x, delta_y, 0);
    uint32 pitch = (Atan2(length, delta_z) + 0xc00) & 0xfff;
    SetIdentityRotation(matrix);
    if ((roll << 16) != 0)
        RotateMatrixRowsY(roll & 0xfff, matrix);
    RotateMatrixRowsX(pitch, matrix);
    RotateMatrixRowsZ(yaw, matrix);
    matrix.t[0] = this->x;
    matrix.t[1] = this->y;
    uint32 result = (uint32)this->z;
    matrix.t[2] = (sint32)result;
    return result;
}

uint32 RotateMatrixRowsZ(uint32 angle, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005bb6c, "SLUS_008.06");
    AnglePair pair = FixedCosineAndSine(angle);
    const sint16 *row_x = matrix.m[0];
    const sint16 *row_y = matrix.m[1];
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_x[i]);
    }
    xport_gte_execute(0x198003d);
    uint32 c_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        c_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_y[i]);
    }
    xport_gte_execute(0x198003d);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        difference[i] = xport_gte_read_data(9 + i);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_x[i]);
    }
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
    {
        difference[i] = c_first[i] - difference[i];
    }
    uint32 s_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        s_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_y[i]);
    }
    xport_gte_execute(0x198003d);
    matrix.m[0][0] = ((uint16)difference[0]);
    matrix.m[0][1] = ((uint16)difference[1]);
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        sum[i] = s_first[i] + xport_gte_read_data(9 + i);
    }
    matrix.m[0][2] = ((uint16)difference[2]);
    matrix.m[1][0] = ((uint16)sum[0]);
    matrix.m[1][1] = ((uint16)sum[1]);
    matrix.m[1][2] = ((uint16)sum[2]);
    return pair.cosine;
}

uint32 RotateMatrixRowsX(uint32 angle, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005b94c, "SLUS_008.06");
    AnglePair pair = FixedCosineAndSine(angle);
    const sint16 *row_y = matrix.m[1];
    const sint16 *row_z = matrix.m[2];
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_y[i]);
    }
    xport_gte_execute(0x198003d);
    uint32 c_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        c_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_z[i]);
    }
    xport_gte_execute(0x198003d);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        difference[i] = xport_gte_read_data(9 + i);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_y[i]);
    }
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
    {
        difference[i] = c_first[i] - difference[i];
    }
    uint32 s_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        s_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_z[i]);
    }
    xport_gte_execute(0x198003d);
    matrix.m[1][0] = ((uint16)difference[0]);
    matrix.m[1][1] = ((uint16)difference[1]);
    matrix.m[1][2] = ((uint16)difference[2]);
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        sum[i] = s_first[i] + xport_gte_read_data(9 + i);
    }
    matrix.m[2][0] = ((uint16)sum[0]);
    matrix.m[2][1] = ((uint16)sum[1]);
    matrix.m[2][2] = ((uint16)sum[2]);
    return pair.cosine;
}

uint32 RotateMatrixRowsY(uint32 angle, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005ba5c, "SLUS_008.06");
    AnglePair pair = FixedCosineAndSine(angle);
    const sint16 *row_x = matrix.m[0];
    const sint16 *row_z = matrix.m[2];
    xport_gte_write_data(8, pair.cosine);
    xport_gte_write_data(11, (uint32)row_x[2]);
    xport_gte_write_data(9, (uint32)row_x[0]);
    xport_gte_write_data(10, (uint32)row_x[1]);
    xport_gte_execute(0x198003d);
    uint32 c_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        c_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_z[i]);
    }
    xport_gte_execute(0x198003d);
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        sum[i] = xport_gte_read_data(9 + i);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_x[i]);
    }
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
    {
        sum[i] += c_first[i];
    }
    uint32 s_first[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        s_first[i] = xport_gte_read_data(9 + i);
    }
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (uint32)row_z[i]);
    }
    xport_gte_execute(0x198003d);
    matrix.m[0][0] = ((uint16)sum[0]);
    matrix.m[0][1] = ((uint16)sum[1]);
    matrix.m[0][2] = ((uint16)sum[2]);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        difference[i] = xport_gte_read_data(9 + i) - s_first[i];
    }
    matrix.m[2][0] = ((uint16)difference[0]);
    matrix.m[2][1] = ((uint16)difference[1]);
    matrix.m[2][2] = ((uint16)difference[2]);
    return pair.cosine;
}

void BuildDirectionMatrix(MATRIX &matrix, const sint16 *direction)
{
    FUNCTION_MARKER(0x8002ff58, "SLUS_008.06");
    sint32 x = direction[0];
    sint32 absolute_x = x < 0 ? -x : x;
    if (absolute_x < 5)
    {
        sint32 y = direction[1];
        sint32 absolute_y = y < 0 ? -y : y;
        if (absolute_y < 5)
        {
            if (direction[2] >= 0)
                SetIdentityRotation(matrix);
            else
            {
                matrix.m[0][0] = 0x1000;
                matrix.m[0][1] = 0;
                matrix.m[0][2] = 0;
                matrix.m[1][0] = 0;
                matrix.m[1][1] = -0x1000;
                matrix.m[1][2] = 0;
                matrix.m[2][0] = 0;
                matrix.m[2][1] = 0;
                matrix.m[2][2] = -0x1000;
            }
            return;
        }
    }
    sint16 basis[3];
    sint16 normal[3];
    sint16 angles[4];
    uint32 negated_y = -direction[1];
    basis[0] = (sint16)negated_y;
    sint32 signed_y = (sint32)(negated_y << 16) >> 16;
    sint32 mag_y = signed_y < 0 ? -signed_y : signed_y;
    x = direction[0];
    basis[2] = (sint16)0;
    absolute_x = x < 0 ? -x : x;
    basis[1] = (sint16)x;
    sint32 mags[3];
    mags[0] = (sint32)((uint32)mag_y << 16) >> 16;
    mags[1] = (sint32)((uint32)absolute_x << 16) >> 16;
    mags[2] = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = i + 1; j < 3; ++j)
        {
            if (mags[i] < mags[j])
            {
                sint32 temporary = mags[i];
                mags[i] = mags[j];
                mags[j] = temporary;
            }
        }
    }
    sint32 weighted = mags[0] * 30 + mags[1] * 12 + mags[2] * 9;
    sint32 divisor = (weighted < 0 ? weighted + 7 : weighted) >> 3;
    if (divisor != 0)
    {
        uint32 normalized[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = (uint32)basis[axis] << 14;
            normalized[axis] = (uint32)((sint64)(sint32)value / (sint64)divisor);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            basis[axis] = (sint16)normalized[axis];
        }
    }
    uint32 y = direction[1];
    uint32 basis_z = basis[2];
    uint32 product = y * basis_z;
    uint32 basis_y = basis[1];
    uint32 z = direction[2];
    uint32 normal_x = ((sint32)(product - z * basis_y) >> 12);
    normal[0] = (sint16)normal_x;
    uint32 src_x = direction[0];
    product = src_x * basis_z;
    uint32 basis_x = basis[0];
    z = direction[2];
    uint32 normal_y = -((sint32)(product - z * basis_x) >> 12);
    normal[1] = (sint16)normal_y;
    src_x = direction[0];
    product = src_x * basis_y;
    y = direction[1];
    uint32 normal_z = ((sint32)(product - y * basis_x) >> 12);
    sint32 signed_n_x = (sint32)(normal_x << 16) >> 16;
    sint32 signed_n_y = (sint32)(normal_y << 16) >> 16;
    sint32 signed_n_z = (sint32)(normal_z << 16) >> 16;
    uint32 abs_n_x = (uint32)(signed_n_x < 0 ? -signed_n_x : signed_n_x);
    uint32 abs_n_y = (uint32)(signed_n_y < 0 ? -signed_n_y : signed_n_y);
    uint32 abs_n_z = (uint32)(signed_n_z < 0 ? -signed_n_z : signed_n_z);
    normal[2] = (sint16)normal_z;
    mags[0] = (sint32)(abs_n_x << 16) >> 16;
    mags[1] = (sint32)(abs_n_y << 16) >> 16;
    mags[2] = (sint32)(abs_n_z << 16) >> 16;
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = i + 1; j < 3; ++j)
        {
            if (mags[i] < mags[j])
            {
                sint32 temporary = mags[i];
                mags[i] = mags[j];
                mags[j] = temporary;
            }
        }
    }
    weighted = mags[0] * 30 + mags[1] * 12 + mags[2] * 9;
    divisor = (weighted < 0 ? weighted + 7 : weighted) >> 3;
    if (divisor != 0)
    {
        uint32 normalized[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = (uint32)normal[axis] << 14;
            normalized[axis] = (uint32)((sint64)(sint32)value / (sint64)divisor);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            normal[axis] = (sint16)normalized[axis];
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint16)basis[axis];
        matrix.m[0][axis] = (sint16)component;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint16)normal[axis];
        matrix.m[1][axis] = (sint16)component;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint16)direction[axis];
        matrix.m[2][axis] = (sint16)component;
    }
    MatrixToEulerAngles(matrix, angles, 0x15);
    BuildRotationMatrix((uint16)angles[0], (uint16)angles[1], (uint16)angles[2], matrix);
}

uint32 BuildSurfaceViewMatrix(MATRIX &matrix, const sint16 *direction, const sint16 *position)
{
    FUNCTION_MARKER(0x8003465c, "SLUS_008.06");
    BuildDirectionMatrix(matrix, direction);
    sint16 inverse_pos[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = (uint16)position[axis];
        inverse_pos[axis] = (sint16)(0 - value);
    }
    uint32 packed_pair0 = (uint16)matrix.m[0][0] | (uint32)(uint16)matrix.m[0][1] << 16;
    uint32 packed_pair1 = (uint16)matrix.m[0][2] | (uint32)(uint16)matrix.m[1][0] << 16;
    xport_gte_write_control(0, packed_pair0);
    xport_gte_write_control(1, packed_pair1);
    packed_pair0 = (uint16)matrix.m[1][1] | (uint32)(uint16)matrix.m[1][2] << 16;
    packed_pair1 = (uint16)matrix.m[2][0] | (uint32)(uint16)matrix.m[2][1] << 16;
    uint32 packed_tail = (uint16)matrix.m[2][2];
    xport_gte_write_control(2, packed_pair0);
    xport_gte_write_control(3, packed_pair1);
    xport_gte_write_control(4, packed_tail);
    xport_gte_write_data(0, ((uint16)inverse_pos[0] | (uint32)(uint16)inverse_pos[1] << 16));
    xport_gte_write_data(1, (uint16)inverse_pos[2]);
    xport_gte_execute(0x486012);
    uint32 transformed[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        transformed[axis] = xport_gte_read_data(25 + axis);
    }
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = transformed[axis];
        matrix.t[axis] = result;
    }
    return result;
}

uint32 EulerAnglesToMatrix(const sint16 (&angles)[4], MATRIX &output)
{
    FUNCTION_MARKER(0x8001fe14, "SLUS_008.06");
    uint16 local_angles[4];
    for (uint32 i = 0; i < 4; ++i)
    {
        local_angles[i] = angles[i];
    }
    uint32 order = ((sint16)local_angles[3]);
    uint32 swap_axes = order & 1;
    uint32 repeated_axis = order >> 1 & 1;
    uint32 parity = order >> 2 & 1;
    uint32 axis0 = EulerFirstAxis(order >> 3 & 3);
    uint32 axis1 = EulerNextAxis(axis0 + parity);
    uint32 axis2 = EulerNextAxis(axis0 - (parity - 1));
    if (swap_axes == 1)
    {
        uint16 saved_x = local_angles[0];
        local_angles[0] = local_angles[2];
        local_angles[2] = saved_x;
    }
    if (parity == 1)
    {
        local_angles[0] = (uint16)-local_angles[0];
        local_angles[2] = (uint16)-local_angles[2];
        local_angles[1] = (uint16)-local_angles[1];
    }
    uint32 x = ((sint16)local_angles[0]);
    uint32 y = ((sint16)local_angles[1]);
    uint32 z = ((sint16)local_angles[2]);
    uint32 c_x = FixedCosine(x);
    uint32 c_y = FixedCosine(y);
    uint32 c_z = FixedCosine(z);
    uint32 s_x = FixedSine(x);
    uint32 s_y = FixedSine(y);
    uint32 s_z = FixedSine(z);
    uint32 c_x_c_z = ((sint32)(c_x * c_z) >> 12);
    uint32 c_x_s_z = ((sint32)(c_x * s_z) >> 12);
    uint32 s_x_c_z = ((sint32)(s_x * c_z) >> 12);
    uint32 s_x_s_z = ((sint32)(s_x * s_z) >> 12);
    uint32 result;
    if (repeated_axis == 1)
    {
        uint32 basis01 = ((sint32)(s_y * s_x) >> 12);
        uint32 basis02 = ((sint32)(s_y * c_x) >> 12);
        uint32 basis10 = ((sint32)(s_y * s_z) >> 12);
        uint32 basis11 = ((sint32)((0 - c_y) * s_x_s_z) >> 12) + c_x_c_z;
        uint32 basis12 = ((sint32)((0 - c_y) * c_x_s_z) >> 12) - s_x_c_z;
        output.m[axis0][axis0] = ((uint16)c_y);
        output.m[axis0][axis1] = ((uint16)basis01);
        output.m[axis0][axis2] = ((uint16)basis02);
        output.m[axis1][axis0] = ((uint16)basis10);
        output.m[axis1][axis1] = ((uint16)basis11);
        output.m[axis1][axis2] = ((uint16)basis12);
        uint32 basis20 = ((sint32)((0 - s_y) * c_z) >> 12);
        uint32 basis21 = ((sint32)(c_y * s_x_c_z) >> 12) + c_x_s_z;
        output.m[axis2][axis0] = ((uint16)basis20);
        output.m[axis2][axis1] = ((uint16)basis21);
        result = ((sint32)(c_y * c_x_c_z) >> 12) - s_x_s_z;
        output.m[axis2][axis2] = ((uint16)result);
    }
    else
    {
        uint32 basis00 = ((sint32)(c_y * c_z) >> 12);
        uint32 basis01 = ((sint32)(s_y * s_x_c_z) >> 12) - c_x_s_z;
        uint32 basis02 = ((sint32)(s_y * c_x_c_z) >> 12) + s_x_s_z;
        uint32 basis10 = ((sint32)(c_y * s_z) >> 12);
        output.m[axis0][axis0] = ((uint16)basis00);
        output.m[axis0][axis1] = ((uint16)basis01);
        output.m[axis0][axis2] = ((uint16)basis02);
        output.m[axis1][axis0] = ((uint16)basis10);
        uint32 basis11 = ((sint32)(s_y * s_x_s_z) >> 12) + c_x_c_z;
        uint32 basis12 = ((sint32)(s_y * c_x_s_z) >> 12) - s_x_c_z;
        output.m[axis1][axis1] = ((uint16)basis11);
        output.m[axis1][axis2] = ((uint16)basis12);
        output.m[axis2][axis0] = ((uint16)(0 - s_y));
        uint32 basis21 = ((sint32)(c_y * s_x) >> 12);
        output.m[axis2][axis1] = ((uint16)basis21);
        result = ((sint32)(c_y * c_x) >> 12);
        output.m[axis2][axis2] = ((uint16)result);
    }
    return result;
}

uint32 MatrixToEulerAngles(const MATRIX &matrix, sint16 (&output)[4], uint32 order)
{
    FUNCTION_MARKER(0x800202a4, "SLUS_008.06");
    uint32 repeated_axis = order >> 1 & 1;
    uint32 parity = order >> 2 & 1;
    uint32 swap_axes = order & 1;
    uint32 axis0 = EulerFirstAxis(order >> 3 & 3);
    uint32 axis1 = EulerNextAxis(axis0 + parity);
    uint32 axis2 = EulerNextAxis(axis0 - (parity - 1));
    uint32 result;
    if (repeated_axis == 1)
    {
        sint32 proj0 = matrix.m[axis0][axis1];
        sint32 proj1 = matrix.m[axis0][axis2];
        uint32 proj_sq = proj0 * proj0 + (uint32)(proj1 * proj1);
        uint32 proj_len = FixedSquareRoot12((uint32)((sint32)proj_sq >> 12));
        if ((sint32)proj_len >= 17)
        {
            uint32 atan_x = matrix.m[axis0][axis2];
            uint32 atan_y = matrix.m[axis0][axis1];
            result = AngleFromXY(atan_y, atan_x);
            output[0] = ((uint16)result);
            atan_x = matrix.m[axis0][axis0];
            result = AngleFromXY(proj_len, atan_x);
            output[1] = ((uint16)result);
            atan_x = matrix.m[axis2][axis0];
            atan_y = matrix.m[axis1][axis0];
            result = AngleFromXY(atan_y, 0 - atan_x);
            output[2] = ((uint16)result);
        }
        else
        {
            uint32 atan_y = matrix.m[axis1][axis2];
            uint32 atan_x = matrix.m[axis1][axis1];
            result = AngleFromXY(0 - atan_y, atan_x);
            output[0] = ((uint16)result);
            atan_x = matrix.m[axis0][axis0];
            result = AngleFromXY(proj_len, atan_x);
            output[1] = ((uint16)result);
            output[2] = ((uint16)0);
        }
    }
    else
    {
        sint32 proj0 = matrix.m[axis0][axis0];
        sint32 proj1 = matrix.m[axis1][axis0];
        uint32 proj_sq = proj0 * proj0 + (uint32)(proj1 * proj1);
        uint32 proj_len = FixedSquareRoot12((uint32)((sint32)proj_sq >> 12));
        if ((sint32)proj_len >= 17)
        {
            uint32 atan_y = matrix.m[axis2][axis1];
            uint32 atan_x = matrix.m[axis2][axis2];
            result = AngleFromXY(atan_y, atan_x);
            output[0] = ((uint16)result);
            atan_y = matrix.m[axis2][axis0];
            result = AngleFromXY(0 - atan_y, proj_len);
            output[1] = ((uint16)result);
            atan_y = matrix.m[axis1][axis0];
            atan_x = matrix.m[axis0][axis0];
            result = AngleFromXY(atan_y, atan_x);
            output[2] = ((uint16)result);
        }
        else
        {
            uint32 atan_y = matrix.m[axis1][axis2];
            uint32 atan_x = matrix.m[axis1][axis1];
            result = AngleFromXY(0 - atan_y, atan_x);
            output[0] = ((uint16)result);
            atan_y = matrix.m[axis2][axis0];
            result = AngleFromXY(0 - atan_y, proj_len);
            output[1] = ((uint16)result);
            output[2] = ((uint16)0);
        }
    }
    if (parity == 1)
    {
        uint32 x = (uint16)output[0];
        uint32 z = (uint16)output[2];
        output[0] = ((uint16)(0 - x));
        uint32 y = (uint16)output[1];
        output[2] = ((uint16)(0 - z));
        result = 0 - y;
        output[1] = ((uint16)result);
    }
    if (swap_axes == 1)
    {
        result = (uint16)output[2];
        uint32 x = (uint16)output[0];
        output[0] = ((uint16)result);
        output[2] = ((uint16)x);
    }
    uint32 saved_order = (uint16)order;
    output[3] = ((uint16)saved_order);
    return result;
}

void RotateMatrixAboutAxis(const sint16 axis[3], MATRIX &matrix, uint32 angle)
{
    FUNCTION_MARKER(0x8002f630, "SLUS_008.06");
    angle = ((sint32)(angle << 16) >> 16);
    if (angle == 0)
        return;
    uint32 y = axis[1];
    uint32 y_square = y * y;
    uint32 z = axis[2];
    uint32 sqs = y_square + z * z + 0x800;
    uint32 length = FixedSquareRoot12((uint32)((sint32)sqs >> 12));
    y = axis[1];
    z = axis[2];
    uint32 angle_yz = AngleFromXY(y, z);
    MATRIX basis;
    MATRIX inverse_basis;
    uint32 x = axis[0];
    uint32 angle_x_to_yz = AngleFromXY(x, length);
    SetMatrixScaleFlag(basis, 0);
    BuildRotationMatrix((uint16)(0 - angle_yz), (uint16)angle_x_to_yz, 0, basis);
    TransposeMatrix(&basis, &inverse_basis);
    SetMatrixScaleFlag(inverse_basis, 0);
    MulMatrix2(&inverse_basis, &matrix);
    RotateMatrixRowsZ(angle, matrix);
    MulMatrix2(&basis, &matrix);
}

static void RotateSlopeNormal(const sint16 *axis, const sint16 *direction, uint32 angle, sint16 (&result)[3])
{
    // left multiplication rotates each column independently
    MATRIX matrix;
    memset(&matrix, 0, sizeof(matrix));
    for (uint32 row = 0; row < 3; ++row)
    {
        matrix.m[row][2] = direction[row];
    }
    RotateMatrixAboutAxis(axis, matrix, angle);
    for (uint32 row = 0; row < 3; ++row)
    {
        result[row] = matrix.m[row][2];
    }
}

uint32 ComputeSlopeMovement(const sint16 *direction, sint16 *output, uint32 scale)
{
    FUNCTION_MARKER(0x80036278, "SLUS_008.06");
    uint32 angle = Atan2((uint32)direction[1], (uint32)direction[0]) - 0x400;
    angle = ((sint32)(angle << 16) >> 16);
    sint16 axis[3];
    axis[0] = (sint16)FixedCosine(angle);
    axis[1] = (sint16)FixedSine(angle);
    axis[2] = 0;
    sint16 rotated[3];
    RotateSlopeNormal(axis, direction, 0xfffffc00, rotated);
    uint32 result = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 product = scale * rotated[i];
        uint32 factor = 0x1000 - direction[2];
        uint32 scaled_n = ((sint32)product >> 12);
        product = scaled_n * factor;
        result = ((sint32)product >> 12);
        output[i] = (sint16)result;
    }
    return result;
}

static void SetSlopeAngles(const sint16 *surface, sint16 (&angles)[4])
{
    angles[0] = (sint16)(0 - Atan2((uint32)surface[1], (uint32)surface[2]));
    uint32 x = surface[0];
    uint32 root = FixedSquareRoot12((uint32)((sint32)(0x1000000 - x * x) >> 12));
    angles[1] = (sint16)Atan2(x, root);
}

void RideSlope::Align(const sint16 *surface, sint16 (&angles)[4], uint16 step)
{
    if (progress == 0)
    {
        if (normal.xyz.x == surface[0] && normal.xyz.y == surface[1] && normal.xyz.z == surface[2])
        {
            SetSlopeAngles(surface, angles);
            return;
        }
        progress = 1;
        previous = normal;
        memmove(normal.component, surface, sizeof(normal.component));
        uint32 angle = AngleBetweenDirections(normal.component, previous.component);
        uint32 yz = (uint32)normal.xyz.y * (uint32)previous.xyz.z;
        uint32 zy = (uint32)normal.xyz.z * (uint32)previous.xyz.y;
        uint32 xz = (uint32)normal.xyz.x * (uint32)previous.xyz.z;
        uint32 zx = (uint32)normal.xyz.z * (uint32)previous.xyz.x;
        uint32 xy = (uint32)normal.xyz.x * (uint32)previous.xyz.y;
        uint32 yx = (uint32)normal.xyz.y * (uint32)previous.xyz.x;
        limit = (sint16)angle;
        axis.xyz.x = (sint16)(0u - (uint32)((sint32)(yz - zy) >> 12));
        axis.xyz.y = (sint16)((sint32)(xz - zx) >> 12);
        axis.xyz.z = (sint16)(0u - (uint32)((sint32)(xy - yx) >> 12));
    }
    progress = (sint16)((uint32)(uint16)progress + step);
    if (progress >= limit)
        progress = limit;
    sint16 rotated[3];
    RotateSlopeNormal(axis.component, previous.component, (uint32)progress, rotated);
    SetSlopeAngles(rotated, angles);
    if (progress == limit)
        progress = 0;
}

static uint32 MatrixColumnLength(const MATRIX &matrix, uint32 column)
{
    FUNCTION_MARKER(0x80031474, "SLUS_008.06");
    uint32 squared = 0;
    for (uint32 row = 0; row < 3; ++row)
    {
        sint32 component = matrix.m[row][column];
        squared += (component * component);
    }
    return (sint32)FixedSquareRoot12(squared) >> 6;
}

static MATRIX *NormalizeTransform(MATRIX &output, const MATRIX &matrix)
{
    FUNCTION_MARKER(0x800314D0, "SLUS_008.06");
    uint32 scale0 = MatrixColumnLength(matrix, 0);
    uint32 scale1 = MatrixColumnLength(matrix, 1);
    uint32 scale2 = MatrixColumnLength(matrix, 2);
    VECTOR factors;
    factors.vx = scale0 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale0) : 0;
    factors.vy = scale1 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale1) : 0;
    factors.vz = scale2 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale2) : 0;
    // include the scale flag between rotation and translation
    memcpy(&output, &matrix, sizeof(output));
    ScaleMatrixL(&output, &factors);
    return &output;
}

sint32 *InvertTransform(MATRIX &output, const MATRIX &matrix)
{
    FUNCTION_MARKER(0x800313e0, "SLUS_008.06");
    MATRIX normalized;
    const MATRIX *source = &matrix;
    if (MatrixScaleFlag(matrix) == 1)
        source = NormalizeTransform(normalized, matrix);
    TransposeMatrix(const_cast<MATRIX *>(source), &output);
    VECTOR inverse_translation;
    inverse_translation.vx = (0u - matrix.t[0]);
    inverse_translation.vy = (0u - matrix.t[1]);
    inverse_translation.vz = (0u - matrix.t[2]);
    VECTOR translation;
    ApplyMatrixLV(&output, &inverse_translation, &translation);
    output.t[0] = translation.vx;
    output.t[1] = translation.vy;
    output.t[2] = translation.vz;
    return output.t;
}

uint32 LaunchVelocity::Calculate(const sint16 (&source)[3], const sint16 (&target)[3], uint32 speed, uint32 gravity, uint32 minimum, uint32 maximum)
{
    FUNCTION_MARKER(0x80036b80, "SLUS_008.06");
    uint32 target_x = (uint32)target[0];
    uint32 src_x = (uint32)source[0];
    uint32 dx = target_x - src_x;
    uint32 x_sq = dx * dx;
    uint32 target_y = (uint32)target[1];
    uint32 src_y = (uint32)source[1];
    uint32 dy = target_y - src_y;
    uint32 sqs = x_sq + dy * dy;
    uint32 length = FixedSquareRoot(sqs, 0);
    sint32 signed_maximum = (sint32)(maximum << 16) >> 16;
    if (signed_maximum < (sint32)length)
        length = (uint32)signed_maximum;
    else
    {
        sint32 signed_minimum = (sint32)(minimum << 16) >> 16;
        if ((sint32)length < signed_minimum)
            length = (uint32)signed_minimum;
    }
    sint32 signed_speed = (sint32)(speed << 16) >> 16;
    if ((sint32)length <= 0 || signed_speed == 0)
        return 0;
    if (signed_speed < 0)
    {
        uint32 product = length * (0 - (uint32)signed_speed);
        speed = product >> 12;
    }
    horizontal = (uint16)speed;
    uint32 target_z = (uint32)target[2];
    uint32 src_z = (uint32)source[2];
    uint32 velocity = (uint32)((sint32)(speed << 16) >> 16);
    uint32 product = (target_z - src_z) * velocity;
    product *= velocity;
    uint32 signed_gravity = (uint32)((sint32)(gravity << 16) >> 16);
    uint32 gravity_term = sqs * signed_gravity;
    uint32 numerator = (product << 1) - gravity_term;
    uint32 denominator = (velocity * length) << 1;
    uint32 quotient;
    if (denominator == 0)
        quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
    else
        quotient = (uint32)((sint64)(sint32)numerator / (sint64)(sint32)denominator);
    vertical = (uint16)quotient;
    return 1;
}

uint32 RoundedPlanarLength(uint32 dx, uint32 dy)
{
    FUNCTION_MARKER(0x8002fde4, "SLUS_008.06");
    uint32 square = dx * dx;
    uint32 value = (square + dy * dy) << 4;
    uint32 result = FixedSquareRoot(value, 4);
    return (sint32)(result + 8) >> 4;
}

uint32 ApproximatePointDistance(const sint16 left[3], const sint16 right[3])
{
    FUNCTION_MARKER(0x8002fe30, "SLUS_008.06");
    uint32 displacement[3];
    for (uint32 component = 0; component < 3; ++component)
    {
        displacement[component] = left[component] - right[component];
    }
    return ApproximateDisplacementLength(displacement);
}

uint32 ApproximatePlanarLength(uint32 dx, uint32 dy)
{
    FUNCTION_MARKER(0x8002FD3C, "SLUS_008.06");
    if ((sint32)dx < 0)
        dx = 0 - dx;
    if ((sint32)dy < 0)
        dy = 0 - dy;
    if ((sint32)dy < (sint32)dx)
    {
        uint32 tmp = dx;
        dx = dy;
        dy = tmp;
    }
    uint32 weighted = dy * 30 + dx * 12;
    return (sint32)weighted >> 5;
}

uint32 ApproximatePlanarDistance(const sint16 left[3], const sint16 right[3])
{
    FUNCTION_MARKER(0x8002fe88, "SLUS_008.06");
    uint32 displacement[3];
    for (uint32 component = 0; component < 3; ++component)
    {
        displacement[component] = left[component] - right[component];
    }
    return ApproximatePlanarLength(displacement[0], displacement[1]);
}
