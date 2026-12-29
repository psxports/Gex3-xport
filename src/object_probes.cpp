#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

uint32 LevelCollisionFace::RejectFloorFace() const
{
    FUNCTION_MARKER(0x80036168, "SLUS_008.06");
    uint32 flags = material;
    if (((0x1040104 >> (flags & 0x1f)) & 1) != 0)
        return 1;
    if ((flags & 1) == 0)
        return 0;
    return game_progress.level_bindings.Level().SurfaceMaterial(flags).flags & 1;
}

uint32 ObjectSlot::ProbeGroundNormal(uint32 upper, uint32 lower, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80036d1c, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x58;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    uint32 flags = actor.flags;
    if ((flags & 0x08000000) != 0)
        return 0x10000000;
    if ((flags & 0x10000000) == 0)
        actor.flags = flags | 0x08000000;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        ray_end[axis] = actor.pose.pos.component[axis];
        ray_origin[axis] = actor.pose.pos.component[axis];
    }
    query.flags = 0x17;
    query.point = ray_end;
    query.origin = ray_origin;
    uint32 first_z = (uint16)ray_end[2];
    uint32 second_z = (uint16)ray_origin[2];
    query.source = this;
    ray_end[2] = (sint16)(first_z - lower);
    ray_origin[2] = (sint16)(second_z + upper);
    flags = actor.flags;
    actor.flags = flags | 0x40;
    col_state.QueryObjectBuckets(query, &game_progress, frame);
    flags = actor.flags & 0xffffffbf;
    actor.flags = flags;
    uint32 kind = query.kind;
    uint32 result = 1;
    if (kind == 1)
    {
        result = 0x1000;
        actor.surface_n.xyz.x = 0;
        actor.surface_n.xyz.y = 0;
        actor.surface_n.xyz.z = (sint16)result;
    }
    else if (kind != 0)
    {
        if (kind == 3)
        {
            uint32 face = query.primitive;
            uint32 face_flags = level_res.CollisionFace(face).material;
            if ((face_flags & 0x801) == 0x800)
                actor.flags = flags | 0x200000;
            face = query.primitive;
            actor.floor_face = SupportFace::FromFile(face);
        }
        else
            actor.flags = flags & 0xffdfffff;
        uint32 component = (uint16)query.normal.xyz.x;
        actor.surface_n.xyz.x = (sint16)component;
        component = (uint16)query.normal.xyz.y;
        actor.surface_n.xyz.y = (sint16)component;
        result = (uint16)query.normal.xyz.z;
        actor.surface_n.xyz.z = (sint16)result;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor.ground_pos.component[axis] = ray_end[axis];
    }
    return result;
}

uint32 ObjectSlot::ProbeObjectFloor(uint32 radius, uint16 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039c48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint16 end_point[4];
    uint16 start_point[4];
    const ObjectPose &pose = this->state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        end_point[axis] = (uint16)pose.pos.component[axis];
    }
    end_point[3] = (uint16)pose.frame;
    memcpy(start_point, end_point, sizeof(start_point));
    if (output)
        memcpy(output, end_point, sizeof(end_point));
    sint32 signed_radius = (sint16)radius;
    uint32 span = signed_radius < 0x80 ? 0x80 : (uint32)signed_radius;
    start_point[2] = (uint16)((sint16)start_point[2] + span);
    end_point[2] = (uint16)((sint16)end_point[2] - span);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    uint32 polygon = col_state.TraceObjectTerrain(terrain, end_point, start_point, this, frame);
    uint32 end_height = end_point[2];
    uint32 object_height = (uint16)this->state.render.pose.pos.xyz.z;
    sint32 difference = (sint16)(end_height - object_height);
    if (difference < 0)
        difference = -difference;
    if (signed_radius < difference || polygon == 0)
        return 0;
    if (level_res.CollisionFace(polygon).RejectFloorFace() != 0)
        return 0;
    if (output)
        memcpy(output, end_point, sizeof(end_point));
    return 1;
}
