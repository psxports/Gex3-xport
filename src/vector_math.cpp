#include <stdio.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"

const sint16 g3_normal_vectors[244][4] = {
#include "normal_vectors.inc"
};

uint32 G3VectorDirection(uint8 *output, const uint8 *first, const uint8 *second)
{
    FUNCTION_MARKER(0x800144cc, "SLUS_008.06");
    sint32 second_x = (sint16)((uint32)second[0] | ((uint32)second[1] << 8));
    sint32 first_x = (sint16)((uint32)first[0] | ((uint32)first[1] << 8));
    uint32 delta_x = (uint32)(second_x - first_x);
    uint32 square_x = delta_x * delta_x;
    sint32 second_y = (sint16)((uint32)second[2] | ((uint32)second[3] << 8));
    sint32 first_y = (sint16)((uint32)first[2] | ((uint32)first[3] << 8));
    uint32 delta_y = (uint32)(second_y - first_y);
    uint32 square_y = delta_y * delta_y;
    sint32 second_z = (sint16)((uint32)second[4] | ((uint32)second[5] << 8));
    sint32 first_z = (sint16)((uint32)first[4] | ((uint32)first[5] << 8));
    uint32 delta_z = (uint32)(second_z - first_z);
    uint32 square_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)square_sum > 0x08000000)
    {
        uint32 root = G3SquareRoot12(square_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)square_sum > 0x00080000)
    {
        uint32 root = G3FixedSquareRoot(square_sum << 4, 4);
        horizontal = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = G3SquareRoot12(square_sum << 12);
        horizontal = (uint32)((sint32)root >> 12);
    }
    uint32 pitch = G3AngleFromXY(delta_z, horizontal);
    uint32 output_pitch = uint32(0) - pitch;
    output[0] = (uint8)output_pitch;
    output[1] = (uint8)(output_pitch >> 8);
    output[2] = 0;
    output[3] = 0;
    uint32 yaw = G3AngleFromXY(delta_y, delta_x);
    uint32 result = yaw + 1024;
    output[4] = (uint8)result;
    output[5] = (uint8)(result >> 8);
    return result;
}

uint32 G3VectorDirectionAndDistance(uint8 *output, const uint8 *first, const uint8 *second)
{
    FUNCTION_MARKER(0x8005a1d8, "SLUS_008.06");
    uint8 difference[6];
    G3VectorDirection(output, first, second);
    uint32 a = ((uint32)first[0] | ((uint32)first[1] << 8));
    uint32 b = ((uint32)second[0] | ((uint32)second[1] << 8));
    WriteLe16(difference, a - b);
    a = ((uint32)first[2] | ((uint32)first[3] << 8));
    b = ((uint32)second[2] | ((uint32)second[3] << 8));
    WriteLe16(difference + 2, a - b);
    a = ((uint32)first[4] | ((uint32)first[5] << 8));
    b = ((uint32)second[4] | ((uint32)second[5] << 8));
    WriteLe16(difference + 4, a - b);
    return G3VectorLength(difference);
}

uint32 G3VectorLength(const uint8 *vector)
{
    FUNCTION_MARKER(0x8002fa50, "SLUS_008.06");
    sint32 x = (sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 xx = (uint32)(x * x);
    sint32 y = (sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 yy = (uint32)(y * y);
    sint32 z = (sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    uint32 zz = (uint32)(z * z);
    uint32 result = G3FixedSquareRoot((xx + yy + zz) << 4, 4);
    return (uint32)((sint32)(result + 8) >> 4);
}

uint32 G3VectorScaleToLength(uint8 *output, uint32 length, const uint8 *vector)
{
    FUNCTION_MARKER(0x8002f9a8, "SLUS_008.06");
    uint32 magnitude = G3VectorLength(vector);
    sint32 numerator = (sint32)(length << 16) >> 4;
    uint32 factor = magnitude == 0 ? 0 : (uint32)(numerator / (sint32)magnitude);
    uint32 x = (uint32)(sint32)(sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 scaled_x = (uint32)((sint32)(factor * x) >> 12);
    output[0] = (uint8)scaled_x;
    output[1] = (uint8)(scaled_x >> 8);
    uint32 y = (uint32)(sint32)(sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 scaled_y = (uint32)((sint32)(factor * y) >> 12);
    output[2] = (uint8)scaled_y;
    output[3] = (uint8)(scaled_y >> 8);
    uint32 z = (uint32)(sint32)(sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    uint32 result = (uint32)((sint32)(factor * z) >> 12);
    output[4] = (uint8)result;
    output[5] = (uint8)(result >> 8);
    return result;
}

uint32 G3VectorRotateXY(uint8 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f8e4, "SLUS_008.06");
    uint32 signed_angle = (uint32)(sint32)(sint16)(angle & 0xffff);
    uint32 x_bits = ((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 y_bits = ((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 first = G3Function8005B590(signed_angle);
    uint32 second = G3Function8005B470(signed_angle);
    sint32 x = (sint16)(x_bits & 0xffff);
    sint32 y = (sint16)(y_bits & 0xffff);
    sint32 a = (sint16)(first & 0xffff);
    sint32 b = (sint16)(second & 0xffff);
    uint32 bx = (uint32)(b * x);
    uint32 ay = (uint32)(a * y);
    uint32 ax = (uint32)(a * x);
    uint32 by = (uint32)(b * y);
    uint32 output_x = (uint32)((sint32)(bx - ay) >> 12);
    vector[0] = (uint8)output_x;
    vector[1] = (uint8)(output_x >> 8);
    uint32 result = (uint32)((sint32)(ax + by) >> 12);
    vector[2] = (uint8)result;
    vector[3] = (uint8)(result >> 8);
    return result;
}

uint32 G3NormalizeVector(uint8 *vector)
{
    FUNCTION_MARKER(0x8002fee0, "SLUS_008.06");
    uint32 magnitude = G3VectorLength((const uint8 *)vector);
    if (magnitude == 0)
        return 0;
    uint32 x = (uint32)(sint32)(sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 scaled_x = (uint32)((sint32)(x << 12) / (sint32)magnitude);
    uint32 y = (uint32)(sint32)(sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 scaled_y = (uint32)((sint32)(y << 12) / (sint32)magnitude);
    uint32 z = (uint32)(sint32)(sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    uint32 result = (uint32)((sint32)(z << 12) / (sint32)magnitude);
    vector[0] = (uint8)scaled_x;
    vector[1] = (uint8)(scaled_x >> 8);
    vector[2] = (uint8)scaled_y;
    vector[3] = (uint8)(scaled_y >> 8);
    vector[4] = (uint8)result;
    vector[5] = (uint8)(result >> 8);
    return result;
}


static const uint32 g3_angle_samples[513] = {
    0x10000000, 0x10000006, 0x1000000d, 0x10000013, 0x10000019, 0x1000001f,
    0x10000026, 0x1000002c, 0x10000032, 0x10000039, 0x1000003f, 0x0fff0045,
    0x0fff004b, 0x0fff0052, 0x0fff0058, 0x0fff005e, 0x0fff0065, 0x0fff006b,
    0x0ffe0071, 0x0ffe0077, 0x0ffe007e, 0x0ffe0084, 0x0ffe008a, 0x0ffd0090,
    0x0ffd0097, 0x0ffd009d, 0x0ffd00a3, 0x0ffc00aa, 0x0ffc00b0, 0x0ffc00b6,
    0x0ffc00bc, 0x0ffb00c3, 0x0ffb00c9, 0x0ffb00cf, 0x0ffa00d6, 0x0ffa00dc,
    0x0ffa00e2, 0x0ff900e8, 0x0ff900ef, 0x0ff900f5, 0x0ff800fb, 0x0ff80101,
    0x0ff80108, 0x0ff7010e, 0x0ff70114, 0x0ff6011b, 0x0ff60121, 0x0ff50127,
    0x0ff5012d, 0x0ff40134, 0x0ff4013a, 0x0ff30140, 0x0ff30146, 0x0ff2014d,
    0x0ff20153, 0x0ff10159, 0x0ff1015f, 0x0ff00166, 0x0ff0016c, 0x0fef0172,
    0x0fef0178, 0x0fee017f, 0x0fed0185, 0x0fed018b, 0x0fec0191, 0x0fec0198,
    0x0feb019e, 0x0fea01a4, 0x0fea01aa, 0x0fe901b1, 0x0fe801b7, 0x0fe801bd,
    0x0fe701c3, 0x0fe601ca, 0x0fe601d0, 0x0fe501d6, 0x0fe401dc, 0x0fe301e3,
    0x0fe301e9, 0x0fe201ef, 0x0fe101f5, 0x0fe001fc, 0x0fe00202, 0x0fdf0208,
    0x0fde020e, 0x0fdd0215, 0x0fdc021b, 0x0fdc0221, 0x0fdb0227, 0x0fda022d,
    0x0fd90234, 0x0fd8023a, 0x0fd70240, 0x0fd60246, 0x0fd5024d, 0x0fd50253,
    0x0fd40259, 0x0fd3025f, 0x0fd20265, 0x0fd1026c, 0x0fd00272, 0x0fcf0278,
    0x0fce027e, 0x0fcd0284, 0x0fcc028b, 0x0fcb0291, 0x0fca0297, 0x0fc9029d,
    0x0fc802a3, 0x0fc702aa, 0x0fc602b0, 0x0fc502b6, 0x0fc402bc, 0x0fc302c2,
    0x0fc202c9, 0x0fc002cf, 0x0fbf02d5, 0x0fbe02db, 0x0fbd02e1, 0x0fbc02e8,
    0x0fbb02ee, 0x0fba02f4, 0x0fb802fa, 0x0fb70300, 0x0fb60306, 0x0fb5030d,
    0x0fb40313, 0x0fb30319, 0x0fb1031f, 0x0fb00325, 0x0faf032b, 0x0fae0332,
    0x0fac0338, 0x0fab033e, 0x0faa0344, 0x0fa8034a, 0x0fa70350, 0x0fa60356,
    0x0fa5035d, 0x0fa30363, 0x0fa20369, 0x0fa1036f, 0x0f9f0375, 0x0f9e037b,
    0x0f9c0381, 0x0f9b0388, 0x0f9a038e, 0x0f980394, 0x0f97039a, 0x0f9503a0,
    0x0f9403a6, 0x0f9303ac, 0x0f9103b2, 0x0f9003b9, 0x0f8e03bf, 0x0f8d03c5,
    0x0f8b03cb, 0x0f8a03d1, 0x0f8803d7, 0x0f8703dd, 0x0f8503e3, 0x0f8403e9,
    0x0f8203ef, 0x0f8103f6, 0x0f7f03fc, 0x0f7d0402, 0x0f7c0408, 0x0f7a040e,
    0x0f790414, 0x0f77041a, 0x0f760420, 0x0f740426, 0x0f72042c, 0x0f710432,
    0x0f6f0438, 0x0f6d043e, 0x0f6c0444, 0x0f6a044b, 0x0f680451, 0x0f670457,
    0x0f65045d, 0x0f630463, 0x0f610469, 0x0f60046f, 0x0f5e0475, 0x0f5c047b,
    0x0f5a0481, 0x0f590487, 0x0f57048d, 0x0f550493, 0x0f530499, 0x0f51049f,
    0x0f5004a5, 0x0f4e04ab, 0x0f4c04b1, 0x0f4a04b7, 0x0f4804bd, 0x0f4604c3,
    0x0f4504c9, 0x0f4304cf, 0x0f4104d5, 0x0f3f04db, 0x0f3d04e1, 0x0f3b04e7,
    0x0f3904ed, 0x0f3704f3, 0x0f3504f9, 0x0f3304ff, 0x0f310505, 0x0f2f050b,
    0x0f2d0511, 0x0f2b0517, 0x0f29051d, 0x0f270523, 0x0f250529, 0x0f23052f,
    0x0f210534, 0x0f1f053a, 0x0f1d0540, 0x0f1b0546, 0x0f19054c, 0x0f170552,
    0x0f150558, 0x0f13055e, 0x0f110564, 0x0f0e056a, 0x0f0c0570, 0x0f0a0576,
    0x0f08057c, 0x0f060581, 0x0f040587, 0x0f02058d, 0x0eff0593, 0x0efd0599,
    0x0efb059f, 0x0ef905a5, 0x0ef705ab, 0x0ef405b1, 0x0ef205b6, 0x0ef005bc,
    0x0eee05c2, 0x0eeb05c8, 0x0ee905ce, 0x0ee705d4, 0x0ee405da, 0x0ee205df,
    0x0ee005e5, 0x0edd05eb, 0x0edb05f1, 0x0ed905f7, 0x0ed605fd, 0x0ed40602,
    0x0ed20608, 0x0ecf060e, 0x0ecd0614, 0x0ecb061a, 0x0ec8061f, 0x0ec60625,
    0x0ec3062b, 0x0ec10631, 0x0ebf0637, 0x0ebc063c, 0x0eba0642, 0x0eb70648,
    0x0eb5064e, 0x0eb20654, 0x0eb00659, 0x0ead065f, 0x0eab0665, 0x0ea8066b,
    0x0ea60670, 0x0ea30676, 0x0ea1067c, 0x0e9e0682, 0x0e9b0687, 0x0e99068d,
    0x0e960693, 0x0e940699, 0x0e91069e, 0x0e8f06a4, 0x0e8c06aa, 0x0e8906af,
    0x0e8706b5, 0x0e8406bb, 0x0e8106c1, 0x0e7f06c6, 0x0e7c06cc, 0x0e7906d2,
    0x0e7706d7, 0x0e7406dd, 0x0e7106e3, 0x0e6f06e8, 0x0e6c06ee, 0x0e6906f4,
    0x0e6606f9, 0x0e6406ff, 0x0e610705, 0x0e5e070a, 0x0e5b0710, 0x0e590715,
    0x0e56071b, 0x0e530721, 0x0e500726, 0x0e4d072c, 0x0e4b0732, 0x0e480737,
    0x0e45073d, 0x0e420742, 0x0e3f0748, 0x0e3c074e, 0x0e3a0753, 0x0e370759,
    0x0e34075e, 0x0e310764, 0x0e2e076a, 0x0e2b076f, 0x0e280775, 0x0e25077a,
    0x0e220780, 0x0e1f0785, 0x0e1c078b, 0x0e190790, 0x0e160796, 0x0e13079b,
    0x0e1007a1, 0x0e0d07a6, 0x0e0a07ac, 0x0e0707b2, 0x0e0407b7, 0x0e0107bd,
    0x0dfe07c2, 0x0dfb07c8, 0x0df807cd, 0x0df507d2, 0x0df207d8, 0x0def07dd,
    0x0dec07e3, 0x0de907e8, 0x0de607ee, 0x0de307f3, 0x0ddf07f9, 0x0ddc07fe,
    0x0dd90804, 0x0dd60809, 0x0dd3080e, 0x0dd00814, 0x0dcc0819, 0x0dc9081f,
    0x0dc60824, 0x0dc3082a, 0x0dc0082f, 0x0dbc0834, 0x0db9083a, 0x0db6083f,
    0x0db30845, 0x0db0084a, 0x0dac084f, 0x0da90855, 0x0da6085a, 0x0da2085f,
    0x0d9f0865, 0x0d9c086a, 0x0d99086f, 0x0d950875, 0x0d92087a, 0x0d8f087f,
    0x0d8b0885, 0x0d88088a, 0x0d85088f, 0x0d810895, 0x0d7e089a, 0x0d7a089f,
    0x0d7708a5, 0x0d7408aa, 0x0d7008af, 0x0d6d08b4, 0x0d6908ba, 0x0d6608bf,
    0x0d6208c4, 0x0d5f08c9, 0x0d5c08cf, 0x0d5808d4, 0x0d5508d9, 0x0d5108de,
    0x0d4e08e4, 0x0d4a08e9, 0x0d4708ee, 0x0d4308f3, 0x0d4008f8, 0x0d3c08fe,
    0x0d390903, 0x0d350908, 0x0d32090d, 0x0d2e0912, 0x0d2a0918, 0x0d27091d,
    0x0d230922, 0x0d200927, 0x0d1c092c, 0x0d180931, 0x0d150937, 0x0d11093c,
    0x0d0e0941, 0x0d0a0946, 0x0d06094b, 0x0d030950, 0x0cff0955, 0x0cfb095a,
    0x0cf8095f, 0x0cf40965, 0x0cf0096a, 0x0ced096f, 0x0ce90974, 0x0ce50979,
    0x0ce1097e, 0x0cde0983, 0x0cda0988, 0x0cd6098d, 0x0cd20992, 0x0ccf0997,
    0x0ccb099c, 0x0cc709a1, 0x0cc309a6, 0x0cc009ab, 0x0cbc09b0, 0x0cb809b5,
    0x0cb409ba, 0x0cb009bf, 0x0cac09c4, 0x0ca909c9, 0x0ca509ce, 0x0ca109d3,
    0x0c9d09d8, 0x0c9909dd, 0x0c9509e2, 0x0c9109e7, 0x0c8e09ec, 0x0c8a09f1,
    0x0c8609f6, 0x0c8209fb, 0x0c7e09ff, 0x0c7a0a04, 0x0c760a09, 0x0c720a0e,
    0x0c6e0a13, 0x0c6a0a18, 0x0c660a1d, 0x0c620a22, 0x0c5e0a26, 0x0c5a0a2b,
    0x0c560a30, 0x0c520a35, 0x0c4e0a3a, 0x0c4a0a3f, 0x0c460a44, 0x0c420a48,
    0x0c3e0a4d, 0x0c3a0a52, 0x0c360a57, 0x0c320a5c, 0x0c2e0a60, 0x0c2a0a65,
    0x0c260a6a, 0x0c220a6f, 0x0c1e0a73, 0x0c190a78, 0x0c150a7d, 0x0c110a82,
    0x0c0d0a86, 0x0c090a8b, 0x0c050a90, 0x0c010a95, 0x0bfc0a99, 0x0bf80a9e,
    0x0bf40aa3, 0x0bf00aa7, 0x0bec0aac, 0x0be80ab1, 0x0be30ab5, 0x0bdf0aba,
    0x0bdb0abf, 0x0bd70ac3, 0x0bd20ac8, 0x0bce0acd, 0x0bca0ad1, 0x0bc60ad6,
    0x0bc10adb, 0x0bbd0adf, 0x0bb90ae4, 0x0bb50ae8, 0x0bb00aed, 0x0bac0af2,
    0x0ba80af6, 0x0ba30afb, 0x0b9f0aff, 0x0b9b0b04, 0x0b970b08, 0x0b920b0d,
    0x0b8e0b11, 0x0b890b16, 0x0b850b1b, 0x0b810b1f, 0x0b7c0b24, 0x0b780b28,
    0x0b740b2d, 0x0b6f0b31, 0x0b6b0b36, 0x0b660b3a, 0x0b620b3e, 0x0b5e0b43,
    0x0b590b47, 0x0b550b4c, 0x0b500b50,
};

uint32 G3Function8005B470(uint32 angle)
{
    FUNCTION_MARKER(0x8005b470, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    uint32 component;
    bool negative;
    switch (angle >> 9)
    {
    case 0: return G3Function8005B494(angle);
    case 1: index = 0x400 - angle; component = 0; negative = false; break;
    case 2: index = angle - 0x400; component = 0; negative = true; break;
    case 3: index = 0x800 - angle; component = 2; negative = true; break;
    case 4: index = angle - 0x800; component = 2; negative = true; break;
    case 5: index = 0x0c00 - angle; component = 0; negative = true; break;
    case 6: index = angle - 0x0c00; component = 0; negative = false; break;
    default: index = 0x1000 - angle; component = 2; negative = false; break;
    }
    sint32 value = (sint16)(g3_angle_samples[index] >> (component * 8));
    return (uint32)(negative ? -value : value);
}

uint32 G3Function8005B590(uint32 angle)
{
    FUNCTION_MARKER(0x8005b590, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    uint32 component;
    bool negative;
    switch (angle >> 9)
    {
    case 0: return G3Function8005B5B4(angle);
    case 1: index = 0x400 - angle; component = 2; negative = false; break;
    case 2: index = angle - 0x400; component = 2; negative = false; break;
    case 3: index = 0x800 - angle; component = 0; negative = false; break;
    case 4: index = angle - 0x800; component = 0; negative = true; break;
    case 5: index = 0x0c00 - angle; component = 2; negative = true; break;
    case 6: index = angle - 0x0c00; component = 2; negative = true; break;
    default: index = 0x1000 - angle; component = 0; negative = true; break;
    }
    sint32 value = (sint16)(g3_angle_samples[index] >> (component * 8));
    return (uint32)(negative ? -value : value);
}

uint32 G3Function8005B494(uint32 angle)
{
    FUNCTION_MARKER(0x8005b494, "SLUS_008.06");
    return (uint32)(sint32)(sint16)(g3_angle_samples[angle] >> 16);
}

uint32 G3Function8005B5B4(uint32 angle)
{
    FUNCTION_MARKER(0x8005b5b4, "SLUS_008.06");
    return (uint32)(sint32)(sint16)g3_angle_samples[angle];
}

G3AnglePair G3Function8005B6B0(uint32 angle)
{
    FUNCTION_MARKER(0x8005b6b0, "SLUS_008.06");
    angle &= 0x0fff;
    uint32 index;
    bool swap;
    bool negate_cosine;
    bool negate_sine;
    switch (angle >> 9)
    {
    case 0: return G3Function8005B6D4(angle);
    case 1: index = 0x400 - angle; swap = true; negate_cosine = false; negate_sine = false; break;
    case 2: index = angle - 0x400; swap = true; negate_cosine = true; negate_sine = false; break;
    case 3: index = 0x800 - angle; swap = false; negate_cosine = true; negate_sine = false; break;
    case 4: index = angle - 0x800; swap = false; negate_cosine = true; negate_sine = true; break;
    case 5: index = 0x0c00 - angle; swap = true; negate_cosine = true; negate_sine = true; break;
    case 6: index = angle - 0x0c00; swap = true; negate_cosine = false; negate_sine = true; break;
    default: index = 0x1000 - angle; swap = false; negate_cosine = false; negate_sine = true; break;
    }
    uint32 sample = g3_angle_samples[index];
    G3AnglePair result;
    result.cosine = swap ? sample & 0xffff : sample >> 16;
    result.sine = swap ? sample >> 16 : sample & 0xffff;
    if (negate_cosine)
        result.cosine = 0 - result.cosine;
    if (negate_sine)
        result.sine = 0 - result.sine;
    return result;
}

G3AnglePair G3Function8005B6D4(uint32 angle)
{
    FUNCTION_MARKER(0x8005b6d4, "SLUS_008.06");
    uint32 sample = g3_angle_samples[angle];
    G3AnglePair result;
    result.cosine = sample >> 16;
    result.sine = sample & 0xffff;
    return result;
}


uint32 G3FixedSquareRoot(uint32 value, uint32 scale)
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
            mask = (uint32)((sint32)mask >> 1);
            --leading;
        } while ((mask & value) == 0);
    }
    uint32 exponent = leading >> 1;
    uint32 half_scale = (uint32)((sint32)(scale + (scale >> 31)) >> 1);
    uint32 root = uint32(1) << ((exponent + half_scale) & 31);
    uint32 place = root;
    uint32 trial = uint32(1) << ((exponent << 1) & 31);
    uint32 increment = trial;
    uint32 remaining = exponent - 1;
    uint32 remainder = value - trial;
    if (remaining != 0xffffffff)
    {
        increment = (uint32)((sint32)increment >> 2);
        do
        {
            uint32 candidate = remainder - (trial + increment);
            place = (uint32)((sint32)place >> 1);
            trial = (uint32)((sint32)trial >> 1);
            if ((sint32)candidate >= 0)
            {
                remainder = candidate;
                trial += increment;
                root |= place;
            }
            --remaining;
            increment = (uint32)((sint32)increment >> 2);
        } while (remaining != 0xffffffff);
    }
    remainder <<= scale & 31;
    trial <<= scale & 31;
    place = (uint32)((sint32)place >> 1);
    increment = uint32(1) << (scale & 31);
    if (place == 0)
        return root;
    increment = (uint32)((sint32)increment >> 2);
    do
    {
        uint32 candidate = remainder - (trial + increment);
        trial = (uint32)((sint32)trial >> 1);
        if ((sint32)candidate >= 0)
        {
            remainder = candidate;
            trial += increment;
            root |= place;
        }
        place = (uint32)((sint32)place >> 1);
        increment = (uint32)((sint32)increment >> 2);
    } while (place != 0);
    return root;
}


uint32 G3SquareRoot12(uint32 value)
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
            mask = (uint32)((sint32)mask >> 1);
            --leading;
        } while ((mask & value) == 0);
    }
    uint32 exponent = leading >> 1;
    uint32 root = uint32(1) << ((exponent + 6) & 31);
    uint32 place = root;
    uint32 trial = uint32(1) << ((exponent << 1) & 31);
    uint32 increment = trial;
    uint32 remaining = exponent - 1;
    uint32 remainder = value - trial;
    if (remaining != 0xffffffff)
    {
        increment = (uint32)((sint32)increment >> 2);
        do
        {
            uint32 candidate = remainder - (trial + increment);
            place = (uint32)((sint32)place >> 1);
            trial = (uint32)((sint32)trial >> 1);
            if ((sint32)candidate >= 0)
            {
                remainder = candidate;
                trial += increment;
                root |= place;
            }
            --remaining;
            increment = (uint32)((sint32)increment >> 2);
        } while (remaining != 0xffffffff);
    }
    remainder <<= 12;
    trial <<= 12;
    increment = 4096;
    for (;;)
    {
        place = (uint32)((sint32)place >> 1);
        increment = (uint32)((sint32)increment >> 2);
        if (place == 0)
            break;
        uint32 candidate = remainder - (trial + increment);
        trial = (uint32)((sint32)trial >> 1);
        if ((sint32)candidate >= 0)
        {
            remainder = candidate;
            trial += increment;
            root |= place;
        }
    }
    return root;
}


uint32 G3AngleFromXY(uint32 y, uint32 x)
{
    FUNCTION_MARKER(0x8002f240, "SLUS_008.06");
    if (x == 0)
        return (sint32)y < 0 ? uint32(0xfffffc00) : uint32(1024);
    if (y == 0)
        return (sint32)x < 1 ? uint32(2048) : uint32(0);
    uint32 result = (uint32)ratan2((sint32)y, (sint32)x);
    return (uint32)(sint32)(sint16)(result & 0xffff);
}


uint32 G3Atan2(uint32 y, uint32 x)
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
    return (uint32)((sint32)(result << 16) >> 16);
}


uint32 G3VectorLengthXY(const uint8 *vector)
{
    FUNCTION_MARKER(0x8002FD98, "SLUS_008.06");
    uint32 x = (uint32)(sint16)ReadLe16(vector);
    uint32 xx = x * x;
    uint32 y = (uint32)(sint16)ReadLe16(vector + 2);
    uint32 yy = y * y;
    uint32 root = G3FixedSquareRoot((xx + yy) << 4, 4);
    return (uint32)((sint32)(root + 8) >> 4);
}


uint32 G3VectorRotateYZ(uint8 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f75c, "SLUS_008.06");
    uint32 signed_angle = (uint32)(sint32)(sint16)(angle & 0xffff);
    uint32 stored_y = ReadLe16(vector + 2);
    uint32 stored_z = ReadLe16(vector + 4);
    uint32 sine_word = G3Function8005B590(signed_angle);
    uint32 cosine_word = G3Function8005B470(signed_angle);
    sint32 sine = (sint16)(sine_word & 0xffff);
    sint32 cosine = (sint16)(cosine_word & 0xffff);
    sint32 y = (sint16)(stored_y & 0xffff);
    sint32 z = (sint16)(stored_z & 0xffff);
    uint32 rotated_y = (uint32)(cosine * y) - (uint32)(sine * z);
    uint32 rotated_z = (uint32)(sine * y) + (uint32)(cosine * z);
    WriteLe16(vector + 2, (uint32)((sint32)rotated_y >> 12));
    uint32 result = (uint32)((sint32)rotated_z >> 12);
    WriteLe16(vector + 4, result);
    return result;
}


uint32 G3VectorRotateXZ(uint8 *vector, uint32 angle)
{
    FUNCTION_MARKER(0x8002f820, "SLUS_008.06");
    uint32 x = ReadLe16(vector);
    uint32 z = ReadLe16(vector + 4);
    uint32 signed_angle = (uint32)(sint32)(sint16)angle;
    uint32 sine = G3Function8005B590(signed_angle);
    uint32 cosine = G3Function8005B470(signed_angle);
    x = (uint32)(sint32)(sint16)x;
    z = (uint32)(sint32)(sint16)z;
    sine = (uint32)(sint32)(sint16)sine;
    cosine = (uint32)(sint32)(sint16)cosine;
    uint32 first = cosine * x + sine * z;
    uint32 second = cosine * z - sine * x;
    WriteLe16(vector, (uint32)((sint32)first >> 12));
    uint32 result = (uint32)((sint32)second >> 12);
    WriteLe16(vector + 4, result);
    return result;
}

VECTOR RotatePackedVector(const uint8 *matrix, uint32 xy, uint32 z_pad)
{
    FUNCTION_MARKER(0x8005ada0, "SLUS_008.06");
    uint32 first = ReadLe32(matrix);
    uint32 second = ReadLe32(matrix + 4);
    uint32 third = ReadLe32(matrix + 8);
    uint32 fourth = ReadLe32(matrix + 0x0c);
    uint32 fifth = ReadLe16(matrix + 0x10);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    xport_gte_write_control(2, third);
    xport_gte_write_control(3, fourth);
    xport_gte_write_control(4, fifth);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z_pad);
    xport_gte_execute(0x486012);
    VECTOR result;
    result.vx = (sint32)xport_gte_read_data(25);
    result.vy = (sint32)xport_gte_read_data(26);
    result.vz = (sint32)xport_gte_read_data(27);
    result.pad = 0;
    return result;
}

uint32 SetIdentityRotation(uint8 *matrix)
{
    FUNCTION_MARKER(0x8002f718, "SLUS_008.06");
    WriteLe16(matrix, (uint16)(0x1000));
    WriteLe16(matrix + 2, (uint16)(0));
    WriteLe16(matrix + 4, (uint16)(0));
    WriteLe16(matrix + 6, (uint16)(0));
    WriteLe16(matrix + 8, (uint16)(0x1000));
    WriteLe16(matrix + 0x0a, (uint16)(0));
    WriteLe16(matrix + 0x0c, (uint16)(0));
    WriteLe16(matrix + 0x0e, (uint16)(0));
    WriteLe16(matrix + 0x10, (uint16)(0x1000));
    return 0x1000;
}

uint32 BuildBillboardMatrix(uint8 *output, const uint8 *target, const uint8 *position, uint32 roll)
{
    FUNCTION_MARKER(0x80041ce4, "SLUS_008.06");
    sint32 target_x = (sint16)ReadLe16(target);
    sint32 source_x = (sint16)ReadLe16(position);
    uint32 x = (uint32)(target_x - source_x);
    sint32 target_y = (sint16)ReadLe16(target + 2);
    sint32 source_y = (sint16)ReadLe16(position + 2);
    uint32 y = (uint32)(target_y - source_y);
    uint32 yaw = (G3Atan2(y, x) + 0x400) & 0xfff;
    sint32 target_z = (sint16)ReadLe16(target + 4);
    sint32 source_z = (sint16)ReadLe16(position + 4);
    uint32 z = (uint32)(target_z - source_z);
    uint32 length = VectorLengthApprox(x, y, 0);
    uint32 pitch = (G3Atan2(length, z) + 0xc00) & 0xfff;
    SetIdentityRotation(output);
    if ((roll << 16) != 0)
        RotateMatrixRowsY(roll & 0xfff, output);
    RotateMatrixRowsX(pitch, output);
    RotateMatrixRowsZ(yaw, output);
    WriteLe32(output + 0x14, (uint32)(sint16)ReadLe16(position));
    WriteLe32(output + 0x18, (uint32)(sint16)ReadLe16(position + 2));
    uint32 result = (uint32)(sint16)ReadLe16(position + 4);
    WriteLe32(output + 0x1c, result);
    return result;
}

uint32 RotateMatrixRowsZ(uint32 angle, uint8 *matrix)
{
    FUNCTION_MARKER(0x8005bb6c, "SLUS_008.06");
    G3AnglePair pair = G3Function8005B6B0(angle);
    uint32 first_word = ReadLe32(matrix);
    uint32 second_word = ReadLe32(matrix + 4);
    uint32 first[3];
    first[0] = (uint32)((sint32)(first_word << 16) >> 16);
    first[1] = (uint32)((sint32)first_word >> 16);
    first[2] = (uint32)((sint32)(second_word << 16) >> 16);
    uint32 second[3];
    second[0] = (uint32)((sint32)second_word >> 16);
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, first[i]);
    uint32 third_word = ReadLe32(matrix + 8);
    xport_gte_execute(0x198003d);
    second[1] = (uint32)((sint32)(third_word << 16) >> 16);
    second[2] = (uint32)((sint32)third_word >> 16);
    uint32 cosine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        cosine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
        difference[i] = xport_gte_read_data(9 + i);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, first[i]);
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
        difference[i] = cosine_first[i] - difference[i];
    uint32 sine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        sine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    WriteLe32(matrix, (difference[0] & 0xffff) | (difference[1] << 16));
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
        sum[i] = sine_first[i] + xport_gte_read_data(9 + i);
    WriteLe32(matrix + 4, (difference[2] & 0xffff) | (sum[0] << 16));
    WriteLe32(matrix + 8, (sum[1] & 0xffff) | (sum[2] << 16));
    return pair.cosine;
}

uint32 RotateMatrixRowsX(uint32 angle, uint8 *matrix)
{
    FUNCTION_MARKER(0x8005b94c, "SLUS_008.06");
    G3AnglePair pair = G3Function8005B6B0(angle);
    uint32 first[3];
    first[0] = (uint32)(sint16)ReadLe16(matrix + 6);
    uint32 packed = ReadLe32(matrix + 8);
    first[1] = (uint32)((sint32)(packed << 16) >> 16);
    first[2] = (uint32)((sint32)packed >> 16);
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, first[i]);
    packed = ReadLe32(matrix + 0x0c);
    xport_gte_execute(0x198003d);
    uint32 second[3];
    second[2] = (uint32)(sint16)ReadLe16(matrix + 0x10);
    second[0] = (uint32)((sint32)(packed << 16) >> 16);
    second[1] = (uint32)((sint32)packed >> 16);
    uint32 cosine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        cosine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
        difference[i] = xport_gte_read_data(9 + i);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, first[i]);
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
        difference[i] = cosine_first[i] - difference[i];
    uint32 sine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        sine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    WriteLe16(matrix + 6, difference[0]);
    WriteLe32(matrix + 8, (difference[1] & 0xffff) | (difference[2] << 16));
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
        sum[i] = sine_first[i] + xport_gte_read_data(9 + i);
    WriteLe32(matrix + 0x0c, (sum[0] & 0xffff) | (sum[1] << 16));
    WriteLe16(matrix + 0x10, sum[2]);
    return pair.cosine;
}

uint32 RotateMatrixRowsY(uint32 angle, uint8 *matrix)
{
    FUNCTION_MARKER(0x8005ba5c, "SLUS_008.06");
    G3AnglePair pair = G3Function8005B6B0(angle);
    uint32 first[3];
    first[2] = (uint32)(sint16)ReadLe16(matrix + 4);
    uint32 packed = ReadLe32(matrix);
    first[0] = (uint32)((sint32)(packed << 16) >> 16);
    first[1] = (uint32)((sint32)packed >> 16);
    xport_gte_write_data(8, pair.cosine);
    xport_gte_write_data(11, first[2]);
    xport_gte_write_data(9, first[0]);
    xport_gte_write_data(10, first[1]);
    packed = ReadLe32(matrix + 0x0c);
    xport_gte_execute(0x198003d);
    uint32 second[3];
    second[2] = (uint32)(sint16)ReadLe16(matrix + 0x10);
    second[0] = (uint32)((sint32)(packed << 16) >> 16);
    second[1] = (uint32)((sint32)packed >> 16);
    uint32 cosine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        cosine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.sine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
        sum[i] = xport_gte_read_data(9 + i);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, first[i]);
    xport_gte_execute(0x198003d);
    for (uint32 i = 0; i < 3; ++i)
        sum[i] += cosine_first[i];
    uint32 sine_first[3];
    for (uint32 i = 0; i < 3; ++i)
        sine_first[i] = xport_gte_read_data(9 + i);
    xport_gte_write_data(8, pair.cosine);
    for (uint32 i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, second[i]);
    xport_gte_execute(0x198003d);
    WriteLe32(matrix, (sum[0] & 0xffff) | (sum[1] << 16));
    WriteLe16(matrix + 4, sum[2]);
    uint32 difference[3];
    for (uint32 i = 0; i < 3; ++i)
        difference[i] = xport_gte_read_data(9 + i) - sine_first[i];
    WriteLe32(matrix + 0x0c, (difference[0] & 0xffff) | (difference[1] << 16));
    WriteLe16(matrix + 0x10, difference[2]);
    return pair.cosine;
}

void BuildDirectionMatrix(uint8 *matrix, const uint8 *direction)
{
    FUNCTION_MARKER(0x8002ff58, "SLUS_008.06");
    sint32 x = (sint16)ReadLe16(direction);
    sint32 absolute_x = x < 0 ? -x : x;
    if (absolute_x < 5)
    {
        sint32 y = (sint16)ReadLe16(direction + 2);
        sint32 absolute_y = y < 0 ? -y : y;
        if (absolute_y < 5)
        {
            if ((sint16)ReadLe16(direction + 4) >= 0)
                SetIdentityRotation(matrix);
            else
            {
                WriteLe16(matrix, 0x1000);
                WriteLe16(matrix + 2, 0);
                WriteLe16(matrix + 4, 0);
                WriteLe16(matrix + 6, 0);
                WriteLe16(matrix + 8, 0xf000);
                WriteLe16(matrix + 0xa, 0);
                WriteLe16(matrix + 0xc, 0);
                WriteLe16(matrix + 0xe, 0);
                WriteLe16(matrix + 0x10, 0xf000);
            }
            return;
        }
    }
    uint8 basis[6];
    uint8 normal[6];
    uint8 angles[8];
    uint32 negated_y = 0 - (uint32)(sint16)ReadLe16(direction + 2);
    WriteLe16(basis, negated_y);
    sint32 signed_y = (sint32)(negated_y << 16) >> 16;
    sint32 magnitude_y = signed_y < 0 ? -signed_y : signed_y;
    x = (sint16)ReadLe16(direction);
    WriteLe16(basis + 4, 0);
    absolute_x = x < 0 ? -x : x;
    WriteLe16(basis + 2, (uint32)x);
    sint32 magnitudes[3];
    magnitudes[0] = (sint32)((uint32)magnitude_y << 16) >> 16;
    magnitudes[1] = (sint32)((uint32)absolute_x << 16) >> 16;
    magnitudes[2] = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = i + 1; j < 3; ++j)
        {
            if (magnitudes[i] < magnitudes[j])
            {
                sint32 temporary = magnitudes[i];
                magnitudes[i] = magnitudes[j];
                magnitudes[j] = temporary;
            }
        }
    }
    sint32 weighted = magnitudes[0] * 30 + magnitudes[1] * 12 + magnitudes[2] * 9;
    sint32 divisor = (weighted < 0 ? weighted + 7 : weighted) >> 3;
    if (divisor != 0)
    {
        uint32 normalized[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = (uint32)(sint16)ReadLe16(basis + axis * 2) << 14;
            normalized[axis] = (uint32)((sint64)(sint32)value / (sint64)divisor);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            WriteLe16(basis + axis * 2, normalized[axis]);
        }
    }
    uint32 y = (uint32)(sint16)ReadLe16(direction + 2);
    uint32 basis_z = (uint32)(sint16)ReadLe16(basis + 4);
    uint32 product = y * basis_z;
    uint32 basis_y = (uint32)(sint16)ReadLe16(basis + 2);
    uint32 z = (uint32)(sint16)ReadLe16(direction + 4);
    uint32 first = (uint32)((sint32)(product - z * basis_y) >> 12);
    WriteLe16(normal, first);
    uint32 source_x = (uint32)(sint16)ReadLe16(direction);
    product = source_x * basis_z;
    uint32 basis_x = (uint32)(sint16)ReadLe16(basis);
    z = (uint32)(sint16)ReadLe16(direction + 4);
    uint32 second = 0 - (uint32)((sint32)(product - z * basis_x) >> 12);
    WriteLe16(normal + 2, second);
    source_x = (uint32)(sint16)ReadLe16(direction);
    product = source_x * basis_y;
    y = (uint32)(sint16)ReadLe16(direction + 2);
    uint32 third = (uint32)((sint32)(product - y * basis_x) >> 12);
    sint32 first_half = (sint32)(first << 16) >> 16;
    sint32 second_half = (sint32)(second << 16) >> 16;
    sint32 third_half = (sint32)(third << 16) >> 16;
    uint32 absolute_first = (uint32)(first_half < 0 ? -first_half : first_half);
    uint32 absolute_second = (uint32)(second_half < 0 ? -second_half : second_half);
    uint32 absolute_third = (uint32)(third_half < 0 ? -third_half : third_half);
    WriteLe16(normal + 4, third);
    magnitudes[0] = (sint32)(absolute_first << 16) >> 16;
    magnitudes[1] = (sint32)(absolute_second << 16) >> 16;
    magnitudes[2] = (sint32)(absolute_third << 16) >> 16;
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 j = i + 1; j < 3; ++j)
        {
            if (magnitudes[i] < magnitudes[j])
            {
                sint32 temporary = magnitudes[i];
                magnitudes[i] = magnitudes[j];
                magnitudes[j] = temporary;
            }
        }
    }
    weighted = magnitudes[0] * 30 + magnitudes[1] * 12 + magnitudes[2] * 9;
    divisor = (weighted < 0 ? weighted + 7 : weighted) >> 3;
    if (divisor != 0)
    {
        uint32 normalized[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = (uint32)(sint16)ReadLe16(normal + axis * 2) << 14;
            normalized[axis] = (uint32)((sint64)(sint32)value / (sint64)divisor);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            WriteLe16(normal + axis * 2, normalized[axis]);
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ReadLe16(basis + axis * 2);
        WriteLe16(matrix + axis * 2, component);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ReadLe16(normal + axis * 2);
        WriteLe16(matrix + 6 + axis * 2, component);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ReadLe16(direction + axis * 2);
        WriteLe16(matrix + 0xc + axis * 2, component);
    }
    G3MatrixToAngles(matrix, angles, 0x15);
    BuildRotationMatrix(angles, matrix);
}

uint32 BuildSurfaceViewMatrix(uint8 *matrix, const uint8 *direction, const uint8 *position)
{
    FUNCTION_MARKER(0x8003465c, "SLUS_008.06");
    BuildDirectionMatrix(matrix, direction);
    uint8 inverse_position[6];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = ReadLe16(position + axis * 2);
        WriteLe16(inverse_position + axis * 2, 0 - value);
    }
    uint32 first = ReadLe32(matrix);
    uint32 second = ReadLe32(matrix + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = ReadLe32(matrix + 8);
    second = ReadLe32(matrix + 0xc);
    uint32 third = ReadLe16(matrix + 0x10);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    xport_gte_write_data(0, ReadLe32(inverse_position));
    xport_gte_write_data(1, ReadLe16(inverse_position + 4));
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
        WriteLe32(matrix + 0x14 + axis * 4, result);
    }
    return result;
}

uint32 QuaternionToMatrix(uint8 *matrix, const uint8 *quaternion)
{
    FUNCTION_MARKER(0x80020608, "SLUS_008.06");
    sint32 w = (sint16)ReadLe16(quaternion + 6);
    sint32 x = (sint16)ReadLe16(quaternion);
    sint32 y = (sint16)ReadLe16(quaternion + 2);
    sint32 z = (sint16)ReadLe16(quaternion + 4);
    sint32 wx = (w * x) >> 11;
    sint32 wy = (w * y) >> 11;
    sint32 wz = (w * z) >> 11;
    sint32 xx = (x * x) >> 11;
    sint32 xy = (x * y) >> 11;
    sint32 yy = (y * y) >> 11;
    sint32 zz = (z * z) >> 11;
    sint32 xz = (x * z) >> 11;
    sint32 yz = (y * z) >> 11;
    WriteLe16(matrix, (uint16)((uint32)(4096 - (yy + zz))));
    WriteLe16(matrix + 2, (uint16)((uint32)(xy - wz)));
    WriteLe16(matrix + 6, (uint16)((uint32)(xy + wz)));
    WriteLe16(matrix + 8, (uint16)((uint32)(4096 - (xx + zz))));
    WriteLe16(matrix + 4, (uint16)((uint32)(xz + wy)));
    WriteLe16(matrix + 0xc, (uint16)((uint32)(xz - wy)));
    WriteLe16(matrix + 0x10, (uint16)((uint32)(4096 - (xx + yy))));
    uint32 result = (uint32)(yz - wx);
    WriteLe16(matrix + 0xa, (uint16)(result));
    WriteLe16(matrix + 0xe, (uint16)((uint32)(yz + wx)));
    return result;
}

uint32 G3MatrixToAngles(const uint8 *matrix, uint8 *output, uint32 order)
{
    FUNCTION_MARKER(0x800202a4, "SLUS_008.06");
    uint32 repeated_axis = (order >> 1) & 1;
    uint32 parity = (order >> 2) & 1;
    uint32 swap_axes = order & 1;
    uint32 i = G3EulerFirstAxis((order >> 3) & 3);
    uint32 j = G3EulerNextAxis(i + parity);
    uint32 k = G3EulerNextAxis(i - (parity - 1));
    uint32 result;
    uint32 i2 = i << 1;
    uint32 j2 = j << 1;
    if (repeated_axis == 1)
    {
        uint32 i6 = (i2 + i) << 1;
        uint32 first_address = j2 + i6;
        sint32 first = (sint16)ReadLe16(matrix + first_address);
        uint32 k2 = k << 1;
        uint32 second_address = k2 + i6;
        sint32 second = (sint16)ReadLe16(matrix + second_address);
        uint32 squares = (uint32)(first * first) + (uint32)(second * second);
        uint32 length = G3SquareRoot12((uint32)((sint32)squares >> 12));
        if ((sint32)length >= 17)
        {
            uint32 arg1 = (uint32)(sint16)ReadLe16(matrix + second_address);
            uint32 arg0 = (uint32)(sint16)ReadLe16(matrix + first_address);
            result = G3AngleFromXY(arg0, arg1);
            WriteLe16(output, (uint16)(result));
            arg1 = (uint32)(sint16)ReadLe16(matrix + i2 + i6);
            result = G3AngleFromXY(length, arg1);
            WriteLe16(output + 2, (uint16)(result));
            arg1 = (uint32)(sint16)ReadLe16(matrix + i2 + ((k2 + k) << 1));
            arg0 = (uint32)(sint16)ReadLe16(matrix + i2 + ((j2 + j) << 1));
            result = G3AngleFromXY(arg0, 0 - arg1);
            WriteLe16(output + 4, (uint16)(result));
        }
        else
        {
            uint32 j6 = (j2 + j) << 1;
            uint32 arg0 = (uint32)(sint16)ReadLe16(matrix + k2 + j6);
            uint32 arg1 = (uint32)(sint16)ReadLe16(matrix + j2 + j6);
            result = G3AngleFromXY(0 - arg0, arg1);
            WriteLe16(output, (uint16)(result));
            arg1 = (uint32)(sint16)ReadLe16(matrix + i2 + i6);
            result = G3AngleFromXY(length, arg1);
            WriteLe16(output + 2, (uint16)(result));
            WriteLe16(output + 4, (uint16)(0));
        }
    }
    else
    {
        uint32 diagonal_address = i2 + ((i2 + i) << 1);
        sint32 first = (sint16)ReadLe16(matrix + diagonal_address);
        uint32 j6 = (j2 + j) << 1;
        uint32 second_address = i2 + j6;
        sint32 second = (sint16)ReadLe16(matrix + second_address);
        uint32 squares = (uint32)(first * first) + (uint32)(second * second);
        uint32 length = G3SquareRoot12((uint32)((sint32)squares >> 12));
        if ((sint32)length >= 17)
        {
            uint32 k2 = k << 1;
            uint32 k6 = (k2 + k) << 1;
            uint32 next_address = i2 + k6;
            uint32 arg0 = (uint32)(sint16)ReadLe16(matrix + j2 + k6);
            uint32 arg1 = (uint32)(sint16)ReadLe16(matrix + k2 + k6);
            result = G3AngleFromXY(arg0, arg1);
            WriteLe16(output, (uint16)(result));
            arg0 = (uint32)(sint16)ReadLe16(matrix + next_address);
            result = G3AngleFromXY(0 - arg0, length);
            WriteLe16(output + 2, (uint16)(result));
            arg0 = (uint32)(sint16)ReadLe16(matrix + second_address);
            arg1 = (uint32)(sint16)ReadLe16(matrix + diagonal_address);
            result = G3AngleFromXY(arg0, arg1);
            WriteLe16(output + 4, (uint16)(result));
        }
        else
        {
            uint32 k2 = k << 1;
            uint32 arg0 = (uint32)(sint16)ReadLe16(matrix + k2 + j6);
            uint32 arg1 = (uint32)(sint16)ReadLe16(matrix + j2 + j6);
            result = G3AngleFromXY(0 - arg0, arg1);
            WriteLe16(output, (uint16)(result));
            arg0 = (uint32)(sint16)ReadLe16(matrix + i2 + ((k2 + k) << 1));
            result = G3AngleFromXY(0 - arg0, length);
            WriteLe16(output + 2, (uint16)(result));
            WriteLe16(output + 4, (uint16)(0));
        }
    }
    if (parity == 1)
    {
        uint32 x = ReadLe16(output);
        uint32 z = ReadLe16(output + 4);
        WriteLe16(output, (uint16)(0 - x));
        uint32 y = ReadLe16(output + 2);
        WriteLe16(output + 4, (uint16)(0 - z));
        result = 0 - y;
        WriteLe16(output + 2, (uint16)(result));
    }
    if (swap_axes == 1)
    {
        result = ReadLe16(output + 4);
        uint32 x = ReadLe16(output);
        WriteLe16(output, (uint16)(result));
        WriteLe16(output + 4, (uint16)(x));
    }
    uint32 saved_order = (uint16)order;
    WriteLe16(output + 6, (uint16)(saved_order));
    return result;
}

uint32 QuaternionToAngles(const uint8 *input, uint8 *output, uint32 order)
{
    FUNCTION_MARKER(0x80020258, "SLUS_008.06");
    uint8 matrix[18];
    QuaternionToMatrix(matrix, input);
    return G3MatrixToAngles(matrix, output, order);
}
