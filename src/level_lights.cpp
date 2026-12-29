#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"

void LightLinks::Reset(uint32 original, LevelLight *light)
{
    previous = 0;
    next = 0;
    source = light;
    identity = original;
}

uint32 LightLinks::Prepend(LightLinks &inserted)
{
    FUNCTION_MARKER(0x80045b74, "SLUS_008.06");
    inserted.previous = this;
    inserted.next = next;
    LightLinks *former_head = next;
    if (former_head)
        former_head->previous = &inserted;
    next = &inserted;
    return former_head ? former_head->identity : 0;
}

uint32 LightLinks::Unlink()
{
    FUNCTION_MARKER(0x80045ba0, "SLUS_008.06");
    LightLinks *neighbor = previous ? previous : next;
    if (previous)
        previous->next = next;
    if (next)
        next->previous = previous;
    next = 0;
    previous = 0;
    return neighbor ? neighbor->identity : 0;
}

LightLists &LightLists::ForLevel()
{
    LightLists &lights = game_progress.level_allocations.lights;
    if (!lights.address)
        abort();
    return lights;
}

LightLinks &LightLists::BindLight(uint32 resource, LevelLight &source)
{
    // several leaves can reference the same light
    for (uint32 i = 0; i < level_count; ++i)
    {
        if (level_nodes[i].source == &source)
            return level_nodes[i];
    }
    if (level_count >= level_capacity)
        abort();
    LightLinks &node = level_nodes[level_count++];
    node.Reset(resource, &source);
    return node;
}

void LightLists::Initialize(uint32 allocation, uint32 allocation_depth)
{
    FUNCTION_MARKER(0x8002BCA8, "SLUS_008.06");
    address = allocation;
    depth = allocation_depth;
    level_count = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        point_heads[i].Reset(address + point_inactive + i * 8, 0);
    }
    for (uint32 i = 0; i < 32; ++i)
    {
        points[i].Reset(address + 4 + i * 20, 0);
        point_heads[Free].Prepend(points[i]);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        spot_heads[i].Reset(address + spot_inactive + i * 8, 0);
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        spots[i].Reset(address + 0x2a0 + i * 36, 0);
        spot_heads[Free].Prepend(spots[i]);
    }
    frame_word = 0;
}

uint32 GameProgress::SetLevelAmbientColor(const LevelHeader &level)
{
    FUNCTION_MARKER(0x8002B428, "SLUS_008.06");
    uint32 packed = level.Lighting().ambient;
    SetBackColor((packed & 0xff) >> 1, ((packed >> 8) & 0xff) >> 1, ((packed >> 16) & 0xff) >> 1);
    ambient_color = packed;
    return packed;
}

void LightLinks::PrependInactiveLights(LightLinks *pending)
{
    FUNCTION_MARKER(0x80045C44, "SLUS_008.06");
    while (pending)
    {
        LightLinks *node = pending;
        pending = node->next;
        Prepend(*node);
    }
}

void LightLists::UpdateLightList(LightLinks (&heads)[3])
{
    FUNCTION_MARKER(0x8002BD74, "SLUS_008.06");
    LightLinks *pending = 0;
    LightLinks *node = heads[Active].next;
    while (node != 0)
    {
        LevelLight &light = *node->source;
        LightLinks *next = node->next;
        if (game_progress.frustum.ContainsSphere(light.PackedXY(), light.PackedZRadius()) == 0)
        {
            node->Unlink();
            uint32 flags = light.flags;
            light.flags = (uint8)(flags & 0xef);
            if ((flags & 0x20) != 0)
            {
                // detached lights are prepended twice to preserve their order
                node->next = pending;
                pending = node;
            }
        }
        node = next;
    }
    node = heads[Inactive].next;
    while (node != 0)
    {
        LevelLight &light = *node->source;
        LightLinks *next = node->next;
        uint32 flags = light.flags;
        if ((flags & 0x20) != 0 && game_progress.frustum.ContainsSphere(light.PackedXY(), light.PackedZRadius()) != 0)
        {
            node->Unlink();
            heads[Active].Prepend(*node);
            light.flags |= 0x10;
        }
        node = next;
    }
    heads[Inactive].PrependInactiveLights(pending);
}

void LightLists::UpdateVisible()
{
    FUNCTION_MARKER(0x8002BE94, "SLUS_008.06");
    UpdateLightList(spot_heads);
    UpdateLightList(point_heads);
}

bool LevelLight::IntersectsObject(const ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8002BEEC, "SLUS_008.06");
    uint32 distance = 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 delta = (uint32)(sint16)((uint32)this->center[component] - (uint16)actor.pose.pos.component[component]);
        distance += delta * delta;
    }
    uint32 desc = actor.resource;
    uint32 index = (uint32)actor.model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry(index);
    uint32 radius = this->radius + (uint32)level_res.Model(model).radius;
    return (sint32)distance < (sint32)(radius * radius);
}

void LightLists::ApplyToObjects(const ObjectPool &pool) const
{
    FUNCTION_MARKER(0x8002BFF0, "SLUS_008.06");
    ActiveObjects active_objects(pool);
    while (active_objects.current)
    {
        ObjectRenderState &actor = active_objects.current->state.render;
        actor.light_src = 0;
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            const LightLinks *light = pass == 0 ? spot_heads[Active].next : point_heads[Active].next;
            while (light != 0)
            {
                const LevelLight &source = *light->source;
                if (source.IntersectsObject(actor))
                {
                    const SpotlightParameters *spot = pass == 0 ? &level_res.Spotlight(source) : 0;
                    const uint16 *origin = spot ? spot->position : source.center;
                    sint16 direction[3];
                    sint32 mags[3];
                    for (uint32 component = 0; component < 3; ++component)
                    {
                        direction[component] = (sint16)((uint32)(uint16)actor.pose.pos.component[component] - origin[component]);
                        sint32 narrowed = direction[component];
                        uint32 mag = narrowed < 0 ? 0u - (uint32)narrowed : (uint32)narrowed;
                        mags[component] = (sint16)mag;
                    }
                    for (uint32 i = 1; i < 3; ++i)
                    {
                        for (uint32 j = i; j != 0 && mags[j] < mags[j - 1]; --j)
                        {
                            sint32 temporary = mags[j];
                            mags[j] = mags[j - 1];
                            mags[j - 1] = temporary;
                        }
                    }
                    uint32 weighted = (uint32)mags[2] * 30u + (uint32)mags[1] * 12u + (uint32)mags[0] * 9u;
                    if ((sint32)weighted < 0)
                    {
                        weighted += 7;
                    }
                    sint32 length = (sint32)weighted >> 3;
                    if (length != 0)
                    {
                        for (uint32 component = 0; component < 3; ++component)
                        {
                            uint32 numerator = (uint32)direction[component] << 14;
                            direction[component] = (sint16)((sint64)(sint32)numerator / length);
                        }
                    }
                    uint32 dot = 0;
                    bool accepted = true;
                    if (spot)
                    {
                        uint32 products = 0;
                        for (uint32 component = 0; component < 3; ++component)
                        {
                            products += (uint32)direction[component] * (uint32)spot->axis.component[component];
                        }
                        uint32 threshold = (uint32)spot->threshold;
                        dot = (uint32)((sint32)products >> 12);
                        accepted = (sint32)dot >= (sint32)threshold;
                    }
                    if (accepted)
                    {
                        actor.light_src = &source;
                        actor.light_dir.xyz.x = (sint16)(0u - (uint16)direction[0]);
                        actor.light_dir.xyz.y = (sint16)(0u - (uint16)direction[1]);
                        if (spot)
                        {
                            actor.light_dir.xyz.z = (sint16)(0u - (uint16)direction[2]);
                            uint32 threshold = (uint32)spot->threshold;
                            uint32 scale = (uint32)spot->scale;
                            uint32 intensity = (dot - threshold) * scale;
                            actor.light_intensity = (sint16)((sint32)intensity < 0x1001 ? intensity : 0x1000);
                        }
                        else
                        {
                            actor.light_intensity = (sint16)(0x1000);
                            actor.light_dir.xyz.z = (sint16)(0u - (uint16)direction[2]);
                        }
                    }
                }
                light = light->next;
            }
        }
        active_objects.Advance();
    }
}

uint32 LightLists::ActivateVisibleLeaf(const VisibilityNode &leaf, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A618, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    sint16 count = leaf.placement_count;
    const uint32 *placements = level_res.VisibilityEntries(leaf.placements, count);
    for (sint32 i = 0; i < count; ++i)
    {
        LevelPlacement &entry = level_res.Placement(placements[i]);
        uint32 flags = entry.flags;
        if ((flags & 0x98) == 0 && entry.resource != 0)
        {
            uint32 xy = (uint16)entry.position[0] | ((uint32)(uint16)entry.position[1] << 16);
            uint32 model = level_res.Resource(entry.resource)->ModelEntry(0);
            uint32 radius = (uint16)level_res.Model(model).radius;
            uint32 z_radius = (uint16)entry.position[2] | (radius << 16);
            if (game_progress.frustum.ContainsSphere(xy, z_radius) != 0)
            {
                entry.SpawnIfNearby(frame);
            }
        }
    }
    count = leaf.light_count;
    const uint32 *lights = level_res.VisibilityEntries(leaf.lights, count);
    for (sint32 i = 0; i < count; ++i)
    {
        uint32 light = lights[i];
        LevelLight &source = level_res.Light(light);
        uint32 flags = source.flags;
        if ((flags & 0x10) == 0 && (flags & 0xc0) != 0)
        {
            LightLinks &node = BindLight(light, source);
            if ((flags & 0x40) != 0)
                point_heads[Active].Prepend(node);
            else
                spot_heads[Active].Prepend(node);
            source.flags |= 0x10;
        }
    }
    return 0;
}

uint32 LightLists::TraverseVisibilityTree(uint32 root, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A7A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x428;
    geometry_workspace.visibility.camera.xyz.x = (sint16)game_progress.camera_aim.position.xyz.x;
    geometry_workspace.visibility.camera.xyz.y = (sint16)game_progress.camera_aim.position.xyz.y;
    geometry_workspace.visibility.camera.xyz.z = (sint16)game_progress.camera_aim.position.xyz.z;
    // keep the original traversal order and stack limit
    uint32 pending[256];
    uint32 count = 0;
    pending[count++] = root;
    while (count != 0)
    {
        uint32 node_address = pending[--count];
        const VisibilityNode &node = level_res.Visibility(node_address);
        bool visible = true;
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            game_progress.frustum.planes[pass].LoadGte(0);
            xport_gte_write_data(0, node.center_xy);
            xport_gte_write_data(1, node.center_z_radius);
            xport_gte_execute(0x486012);
            uint32 *output = geometry_workspace.visibility.projected[pass];
            uint32 x = xport_gte_read_data(25);
            output[0] = x;
            uint32 y = xport_gte_read_data(26);
            output[1] = y;
            uint32 z = xport_gte_read_data(27);
            output[2] = z;
            uint32 origin = game_progress.frustum.planes[pass].origin[0];
            if (pass == 0)
            {
                x -= origin;
                output[0] = x;
                uint32 radius = node.center_z_radius >> 16;
                uint32 lower = 0u - radius;
                if ((sint32)lower >= (sint32)x)
                {
                    visible = false;
                    break;
                }
                uint32 upper = game_progress.frustum.far_distance;
                upper += radius;
                if ((sint32)x >= (sint32)upper)
                {
                    visible = false;
                    break;
                }
                origin = game_progress.frustum.planes[0].origin[1];
                if ((sint32)lower >= (sint32)(y - origin))
                {
                    visible = false;
                    break;
                }
                origin = game_progress.frustum.planes[0].origin[2];
                if ((sint32)lower >= (sint32)(z - origin))
                {
                    visible = false;
                    break;
                }
            }
            else
            {
                uint32 radius = node.center_z_radius >> 16;
                uint32 lower = 0u - radius;
                if ((sint32)lower >= (sint32)(x - origin))
                {
                    visible = false;
                    break;
                }
                origin = game_progress.frustum.planes[1].origin[1];
                if ((sint32)lower >= (sint32)(y - origin))
                {
                    visible = false;
                    break;
                }
            }
        }
        if (visible)
        {
            if ((node.flags & 1) != 0)
            {
                if (count > sizeof(pending) / sizeof(pending[0]) - 2)
                    abort();
                const VisibilityChildren &children = level_res.Children(node_address);
                pending[count++] = children.child1;
                pending[count++] = children.child0;
            }
            else
                ActivateVisibleLeaf(node, frame);
        }
    }
    return frame + 0x10;
}

uint32 LightLists::ActivateVisibleObjects(const TerrainHeader &terrain, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A9C0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 root = terrain.visibility_root;
    if (root == 0)
        return 0;
    return TraverseVisibilityTree(root, frame);
}
