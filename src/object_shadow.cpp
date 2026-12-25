#include "xport.h"
#include "psx.h"
#include "game_functions.h"

struct ShadowCorner
{
    sint16 x;
    sint16 y;
};

static const ShadowCorner shadow_corners[4] = {
    {-50, -50}, {50, -50}, {50, 50}, {-50, 50}
};

static uint32 ProjectObjectShadow(uint32 object, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80043720, "SLUS_008.06");
    uint32 frame = guest_stack - 0x80;
    uint32 first_output = object + 0xe4;
    uint32 second_output = object + 0xe8;
    w_u16(frame + 0x40, r_u16(object + 0x58));
    w_u16(frame + 0x42, r_u16(object + 0x5a));
    w_u16(frame + 0x44, r_u16(object + 0x5c) - 0x1000);
    w_u16(frame + 0x46, 0);
    w_u32(frame + 0x24, frame + 0x40);
    w_u32(frame + 0x28, object + 0x58);
    w_u32(frame + 0x38, object);
    w_u32(frame + 0x34, 9);
    uint32 flags = r_u32(object + 0x10);
    uint32 current_game = game_progress.game_root_address;
    w_u32(object + 0x10, flags | 0x40);
    collision_state.QueryObjectBuckets(frame + 0x10, current_game, frame);
    flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags & 0xffffffbf);
    uint32 kind = r_u32(frame + 0x10);
    if (kind != 3)
        return 3;
    sint32 normal_z = r_s16(frame + 0x20);
    if (normal_z < 0x100)
        return 1;
    sint32 normal_x = r_s16(frame + 0x1c);
    sint32 normal_y = r_s16(frame + 0x1e);
    uint16 corners[4][3];
    for (uint32 index = 0; index < 4; ++index)
    {
        sint32 x = shadow_corners[index].x;
        sint32 y = shadow_corners[index].y;
        sint32 numerator = (-x * normal_x) - (y * normal_y);
        corners[index][0] = (uint16)x;
        corners[index][1] = (uint16)y;
        corners[index][2] = (uint16)(numerator / normal_z);
    }
    uint32 result = AllocateEffectTransform(pool);
    uint32 matrix = result;
    if (matrix == 0)
        return result;
    SetIdentityRotation((uint8 *)psx_addr(matrix + 0xc, 18));
    w_u32(matrix + 0x20, 0);
    w_u32(matrix + 0x24, 0);
    w_u32(matrix + 0x28, 0);
    result = AllocateEffect(pool);
    w_u32(first_output, result);
    result = AllocateEffect(pool);
    w_u32(second_output, result);
    uint32 first_node = r_u32(first_output);
    if (first_node == 0 || result == 0)
    {
        if (first_node != 0)
            result = InsertListNodeAfter(pool + 0x11c18, first_node);
        uint32 second_node = r_u32(second_output);
        if (second_node == 0)
            return result;
        return InsertListNodeAfter(pool + 0x11c18, second_node);
    }
    for (uint32 group = 0; group < 2; ++group)
    {
        uint32 output = group == 0 ? first_output : second_output;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 node = group == 0 && axis == 0 ? first_node : r_u32(output);
            w_u16(node + 0x1c + axis * 2, r_u16(frame + 0x40 + axis * 2));
        }
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            uint32 corner = vertex == 2 ? 0 : group + vertex + 1;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 node = r_u32(output);
                w_u16(node + 0x24 + vertex * 8 + axis * 2, corners[corner][axis]);
            }
        }
        uint32 node = r_u32(output);
        w_u32(node + 0x14, matrix);
        node = r_u32(output);
        w_u32(node + 0x10, 0x800436f0);
        node = r_u32(output);
        w_u16(node + 0x22, 1);
    }
    uint32 resource = named_resources.Get(G3ResourceShadow2);
    if (resource != 0)
    {
        uint32 node = r_u32(first_output);
        flags = r_u32(node + 0xc);
        w_u32(node + 0xc, flags | 1);
        node = r_u32(second_output);
        flags = r_u32(node + 0xc);
        w_u32(node + 0xc, flags | 1);
        resource = named_resources.Get(G3ResourceShadow2);
        uint32 models = r_u32(resource + 0xc);
        uint32 model = r_u32(models);
        uint32 texture = r_u32(model + 0x14);
        node = r_u32(first_output);
        uint32 value = r_u32(texture + 8);
        w_u32(node + 8, value);
        node = r_u32(second_output);
        value = r_u32(texture + 0x14);
        w_u32(node + 8, value);
        node = r_u32(first_output);
        w_u32(node + 0x18, 0x26808080);
        node = r_u32(second_output);
        w_u32(node + 0x18, 0x26808080);
    }
    uint32 anchor = pool + 0x11c10;
    uint32 node = r_u32(first_output);
    InsertListNodeAfter(anchor, node);
    node = r_u32(second_output);
    return InsertListNodeAfter(anchor, node);
}

uint32 CreateObjectShadow(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a748, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = r_u32(object + 0x10);
    uint32 pool = game_progress.effect_pool_address;
    w_u32(object + 0x10, flags | 0x40);
    ProjectObjectShadow(object, pool, frame);
    uint32 result = r_u32(object + 0x10) & 0xffffffbf;
    w_u32(object + 0x10, result);
    return result;
}

uint32 UpdateObjectShadow(uint32 node, uint32 pool)
{
    FUNCTION_MARKER(0x800436f0, "SLUS_008.06");
    uint32 result = (uint32)r_s16(node + 0x22);
    if (result != 0)
        return result;
    return ReleaseEffect(node, pool);
}
