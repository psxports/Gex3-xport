#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

struct ShadowCorner
{
    sint16 x;
    sint16 y;
};

static const ShadowCorner shadow_corners[4] = {
    {-50, -50},
    {50,  -50},
    {50,  50 },
    {-50, 50 },
};

uint32 ObjectSlot::CreateObjectShadow(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a748, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = state.render;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x40;
    ProjectObjectShadow(frame);
    uint32 result = actor.flags & 0xffffffbf;
    actor.flags = result;
    return result;
}

uint32 ObjectSlot::ProjectObjectShadow(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80043720, "SLUS_008.06");
    uint32 frame = guest_stack - 0x80;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    ObjectRenderState &actor = this->state.render;
    EffectState *&first_output = actor.shadow_effects[0];
    EffectState *&second_output = actor.shadow_effects[1];
    ray_end[0] = (sint16)((uint16)actor.pose.pos.xyz.x);
    ray_end[1] = (sint16)((uint16)actor.pose.pos.xyz.y);
    ray_end[2] = (sint16)((uint16)actor.pose.pos.xyz.z - 0x1000);
    ray_end[3] = (sint16)(0);
    query.point = ray_end;
    query.origin = actor.pose.pos.component;
    query.source = this;
    query.flags = 9;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x40;
    col_state.QueryObjectBuckets(query, &game_progress, frame);
    flags = actor.flags;
    actor.flags = flags & 0xffffffbf;
    uint32 kind = query.kind;
    if (kind != 3)
        return 3;
    sint32 normal_z = query.normal.xyz.z;
    if (normal_z < 0x100)
        return 1;
    sint32 normal_x = query.normal.xyz.x;
    sint32 normal_y = query.normal.xyz.y;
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
    EffectTransform *transform = game_progress.effect_pool.AllocateTransform();
    if (transform == 0)
        return 0;
    SetIdentityRotation(transform->matrix);
    transform->matrix.t[0] = 0;
    transform->matrix.t[1] = 0;
    transform->matrix.t[2] = 0;
    first_output = game_progress.effect_pool.AllocateEffect();
    second_output = game_progress.effect_pool.AllocateEffect();
    if (first_output == 0 || second_output == 0)
    {
        uint32 result = 0;
        if (first_output != 0)
            result = game_progress.effect_pool.ReturnUnused(*first_output);
        if (second_output == 0)
            return result;
        return game_progress.effect_pool.ReturnUnused(*second_output);
    }
    for (uint32 grp = 0; grp < 2; ++grp)
    {
        EffectState &output = *actor.shadow_effects[grp];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output.position[axis] = (uint16)ray_end[axis];
        }
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            uint32 corner = vertex == 2 ? 0 : grp + vertex + 1;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                output.vertices[vertex].coord[axis] = (uint16)corners[corner][axis];
            }
        }
        output.transform = transform;
        output.update = EffectState::UpdateObjectShadow;
        output.lifetime_or_height = 1;
    }
    uint32 resource = named_res.Get(ResourceShadow2);
    if (resource != 0)
    {
        flags = first_output->flags;
        first_output->flags = flags | 1;
        flags = second_output->flags;
        second_output->flags = flags | 1;
        resource = named_res.Get(ResourceShadow2);
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        const ModelFace *faces = level_res.Faces(level_res.Model(model).faces, 2);
        uint32 value = faces[0].material;
        first_output->base_tex = level_res.FindModelTexture(value);
        value = faces[1].material;
        second_output->base_tex = level_res.FindModelTexture(value);
        first_output->color_command = 0x26808080;
        second_output->color_command = 0x26808080;
    }
    game_progress.effect_pool.Activate(*first_output);
    return game_progress.effect_pool.Activate(*second_output);
}

uint32 EffectState::UpdateObjectShadow(EffectState &effect, uint32)
{
    FUNCTION_MARKER(0x800436f0, "SLUS_008.06");
    uint32 result = (uint32)(sint16)effect.lifetime_or_height;
    if (result != 0)
        return result;
    return game_progress.effect_pool.ReleaseEffect(effect);
}
