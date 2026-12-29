#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 ObjectGeneratorState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_16");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.generator.Initialize(slot, frame);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.generator.Update(slot, frame);
            return 1;
        }
        case 9:
            HandleCommand(event_slot, event_data.value, frame);
            return 1;
        case 16:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.generator.ChildReleased();
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectGeneratorState::Configure(ObjectSlot &slot, uint32 commands, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000000a0, "G3L_16");
    uint32 frame = guest_stack - 0x20;
    const uint8 *res_name;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"typename", 0, &res_name))
        resource = level_res.FindByName(res_name);
    uint32 spawn_interval;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"time____", &spawn_interval))
        interval = (sint16)spawn_interval;
    uint32 activation_radius;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"radius__", &activation_radius))
        radius = (sint16)activation_radius;
    uint32 child_limit;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"maxchild", &child_limit))
        maximum = (sint16)child_limit;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_die_"))
        slot.StartDestruction(0, 0, frame);
}

void ObjectGeneratorState::Initialize(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000180, "G3L_16");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x30;
    uint16 ray_start[3];
    uint16 ray_end[4];
    radius = 6000;
    interval = 150;
    maximum = 3;
    ray_start[0] = (uint16)((uint16)actor.pose.pos.xyz.x);
    ray_start[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    ray_start[2] = (uint16)((uint16)actor.pose.pos.xyz.z);
    ray_end[0] = (uint16)((uint16)actor.pose.pos.xyz.x);
    ray_end[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    ray_end[2] = (uint16)((uint16)actor.pose.pos.xyz.z - 2000);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    if (col_state.TraceObjectTerrain(terrain, ray_end, ray_start, 0, frame) != 0)
        lower_z = (sint16)(ray_end[2]);
    else
        lower_z = (sint16)((uint16)actor.initial_pos.xyz.z - 0x200);
    upper_z = actor.initial_pos.xyz.z;
    lower_z = (sint16)((uint16)lower_z - 0x80);
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(slot, commands, frame);
    commands = actor.custom_data;
    if (commands != 0)
        Configure(slot, commands, frame);
    slot.ResetPath(path_cursors);
    if (resource == 0)
        slot.RequestRemoval();
}

void ObjectGeneratorState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002c0, "G3L_16");
    uint32 frame = guest_stack - 0x30;
    slot.UpdatePath(path_cursors, frame);
    ObjectSlot *player = game_progress.level_bindings.player;
    const ObjectPose &pose = ObjectSlot::Checked(player).state.render.pose;
    ObjectRenderState &actor = slot.state.render;
    uint32 x = (uint16)actor.initial_pos.xyz.x;
    uint32 px = (uint16)pose.pos.xyz.x;
    uint32 dx = x - px;
    sint32 signed_dx = (sint32)(dx << 16) >> 16;
    uint32 xx = (uint32)(signed_dx * signed_dx);
    uint32 y = (uint16)actor.initial_pos.xyz.y;
    uint32 py = (uint16)pose.pos.xyz.y;
    uint32 dy = y - py;
    sint32 signed_dy = (sint32)(dy << 16) >> 16;
    uint32 yy = (uint32)(signed_dy * signed_dy);
    uint32 player_z = (uint16)pose.pos.xyz.z;
    sint32 activation_distance = radius;
    sint32 radius_squared = activation_distance * activation_distance;
    sint32 distance_sq = (sint32)(xx + yy);
    sint32 height = (sint32)(player_z << 16) >> 16;
    bool inside = false;
    if (radius_squared >= distance_sq)
    {
        sint32 lower = lower_z;
        if (height >= lower)
        {
            sint32 upper = upper_z;
            if (height <= upper)
                inside = true;
        }
    }
    if (inside)
        active = 1;
    else
    {
        activation_distance = radius + 0x100;
        sint32 expanded_sq = activation_distance * activation_distance;
        bool outside = expanded_sq < distance_sq;
        if (!outside)
        {
            height = pose.pos.xyz.z;
            sint32 lower = lower_z;
            outside = height < lower;
            if (!outside)
                outside = upper_z < height;
        }
        if (outside)
            active = 0;
    }
    bool immediate_tick = false;
    if (active != 0)
    {
        sint32 child_count = children;
        sint32 child_limit = maximum;
        if (child_count < child_limit)
        {
            if (timer > 0)
                immediate_tick = true;
            else
            {
                uint32 child_res = resource;
                uint32 spawn_interval = (uint16)interval;
                timer = (sint16)spawn_interval;
                if (ObjectPool::SpawnResourceObject(&slot, child_res, frame) != 0)
                    children = (sint16)((uint16)children + 1);
            }
        }
    }
    if (immediate_tick || timer > 0)
        timer = (sint16)((uint16)timer - 1);
    sint32 child_count = children;
    uint32 flags = actor.flags;
    actor.flags = child_count != 0 ? flags | 0x400 : flags & 0xfffffbff;
}

void ObjectGeneratorState::ChildReleased()
{
    FUNCTION_MARKER(0x000004cc, "G3L_16");
    children = (sint16)((uint16)children - 1);
}

void ObjectGeneratorState::HandleCommand(ObjectSlot *event_slot, uint32 commands, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004e4, "G3L_16");
    uint32 frame = guest_stack - 0x18;
    if (commands != 0)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.generator.Configure(slot, commands, frame);
    }
}
