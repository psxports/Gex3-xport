#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 FishState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_01");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.fish.Initialize(slot);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.fish.Update(slot, frame);
            return 1;
        }
        case 8:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.fish.TakeDamage(slot, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void FishState::SelectMode(ObjectPose &pose, uint32 next_mode)
{
    FUNCTION_MARKER(0x00000088, "G3L_01");
    mode = next_mode;
    pose.animation = (uint16)next_mode;
    pose.frame = 0;
    if (next_mode == 0)
        choose_target = 1;
}

void FishState::Initialize(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x000000ac, "G3L_01");
    ObjectRenderState &actor = slot.state.render;
    FishSettings *settings = FishSettings::FromLevel(actor.custom_data);
    choose_target = 0;
    speed = 0;
    rise = 30;
    alert_distance_sq = 0x9c400;
    alerted = 0;
    if (settings)
    {
        bounds = settings->bounds;
        idle_speed = settings->idle_speed;
        alert_speed = settings->alert_speed;
    }
    else
    {
        const LevelPlacement &placement = LevelPlacement::Checked(actor.placement);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 center = placement.position[axis];
            bounds.lower.component[axis] = (sint16)(center - 0x400);
            bounds.upper.component[axis] = (sint16)(center + 0x400);
        }
        idle_speed = 20;
        alert_speed = 60;
    }
    remaining = (sint16)collectibles.Remaining(slot);
    drops_per_hit = 1;
    if (settings)
        settings->remaining = remaining;
    SelectMode(actor.pose, 0);
}

uint32 FishState::InsideBoundsXY(const ObjectPose &pose, uint32 dx, uint32 dy) const
{
    FUNCTION_MARKER(0x00000268, "G3L_01");
    uint32 x = (uint16)pose.pos.xyz.x;
    uint32 y = (uint16)pose.pos.xyz.y;
    x += dx;
    y += dy;
    sint32 minimum_x = bounds.lower.xyz.x;
    sint32 candidate_x = (sint16)x;
    if (candidate_x < minimum_x)
        return 0;
    if (bounds.upper.xyz.x < candidate_x)
        return 0;
    sint32 minimum_y = bounds.lower.xyz.y;
    sint32 candidate_y = (sint16)y;
    if (candidate_y < minimum_y)
        return 0;
    return bounds.upper.xyz.y < candidate_y ? 0 : 1;
}

void FishState::Evade(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x000002d4, "G3L_01");
    LevelPlacement *intro = actor.placement;
    sint16 goal[3];
    memcpy(goal, LevelPlacement::Checked(intro).position, sizeof(goal));
    if (InsideBoundsXY(actor.pose, 0, 0) != 0)
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 player_x = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
        uint16 direction[3];
        uint16 scaled[3];
        direction[0] = (uint16)(x - player_x);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 player_y = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
        direction[2] = 0;
        direction[1] = (uint16)(y - player_y);
        ScaleVectorToLength(scaled, 400, direction[0], direction[1], direction[2]);
        uint32 dx = (uint32)(sint16)scaled[0];
        uint32 dy = (uint32)(sint16)scaled[1];
        uint32 dx_bits = scaled[0];
        uint32 dy_bits = scaled[1];
        if (InsideBoundsXY(actor.pose, dx, dy) == 0)
        {
            uint32 negative_y = 0 - dy_bits;
            if (InsideBoundsXY(actor.pose, (uint32)(sint32)(sint16)negative_y, dx) != 0)
            {
                scaled[0] = (uint16)negative_y;
                scaled[1] = (uint16)dx_bits;
            }
            else
            {
                uint32 negative_x = 0 - dx_bits;
                if (InsideBoundsXY(actor.pose, dy, (uint32)(sint32)(sint16)negative_x) != 0)
                {
                    scaled[0] = (uint16)dy_bits;
                    scaled[1] = (uint16)negative_x;
                }
                else
                {
                    scaled[0] = (uint16)negative_x;
                    scaled[1] = (uint16)negative_y;
                }
            }
        }
        x = (uint16)actor.pose.pos.xyz.x;
        dx = scaled[0];
        goal[0] = (sint16)(x + dx);
        y = (uint16)actor.pose.pos.xyz.y;
        dy = scaled[1];
        goal[1] = (sint16)(y + dy);
        goal[2] = (sint16)((uint16)actor.pose.pos.xyz.z);
    }
    actor.pose.SteerToward(0x80, (uint16)speed, goal, 0x100);
}

uint32 FishState::UpdateIdle(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x0000047c, "G3L_01");
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (actor.pose.frame == 0 && alerted != 0)
        return 1;
    speed = idle_speed;
    Roam(actor.pose);
    ClampPosition(actor.pose);
    return 0;
}

uint32 FishState::UpdateAlert(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000004ec, "G3L_01");
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (actor.pose.frame == 0 && alerted == 0)
        return 0;
    speed = alert_speed;
    Evade(actor);
    ClampPosition(actor.pose);
    return 1;
}

uint32 FishState::UpdateDeath(ObjectSlot &slot, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x00000574, "G3L_01");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = slot.state.render;
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    uint32 length = (uint32)level_res.Resource(resource)->LevelAnimationFrames((sint32)animation);
    uint32 current = (uint32)actor.pose.frame;
    length -= 1;
    if (current == length)
    {
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 rise_step = (uint16)rise;
        sint32 scale_x = actor.pose.scale.xyz.x;
        actor.pose.pos.xyz.z = (sint16)(z + rise_step);
        uint32 scale_bits = (uint16)actor.pose.scale.xyz.x;
        if (scale_x > 96)
        {
            actor.pose.scale.xyz.x = (sint16)(scale_bits - 48);
            uint32 scale_y = (uint16)actor.pose.scale.xyz.y;
            uint32 scale_z = (uint16)actor.pose.scale.xyz.z;
            actor.pose.scale.xyz.y = (sint16)(scale_y - 48);
            actor.pose.scale.xyz.z = (sint16)(scale_z - 48);
        }
        else
            slot.StartDestruction(0, 0, frame);
    }
    else
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    return 2;
}

void FishState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000624, "G3L_01");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = slot.state.render;
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 player_x = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 dx = player_x - x;
    uint32 player_y = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 dy = player_y - y;
    uint32 z = (uint32)actor.pose.pos.xyz.z;
    uint32 player_z = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    uint32 dz = player_z - z;
    uint32 cur_mode = mode;
    uint32 range = alert_distance_sq;
    uint32 distance = dx * dx + dy * dy + dz * dz;
    alerted = (sint32)distance < (sint32)range ? 1 : 0;
    uint32 next_mode = cur_mode;
    if (cur_mode == 0)
        next_mode = UpdateIdle(actor);
    else if (cur_mode == 1)
        next_mode = UpdateAlert(actor);
    else if (cur_mode == 2)
        next_mode = UpdateDeath(slot, frame);
    if (next_mode != mode)
        SelectMode(actor.pose, next_mode);
}

void FishState::TakeDamage(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000730, "G3L_01");
    uint32 frame = guest_stack - 0x48;
    uint32 cur_mode = mode;
    ObjectRenderState &actor = slot.state.render;
    uint32 settings_reference = actor.custom_data;
    if (cur_mode == 2)
        return;
    sint32 remaining_hits = remaining;
    uint32 remaining_bits = (uint16)remaining;
    if (remaining_hits <= 0)
        return;
    remaining = (sint16)(remaining_bits - 1);
    FishSettings *settings = FishSettings::FromLevel(settings_reference);
    if (settings)
        settings->remaining = (sint16)((uint16)settings->remaining - 1);
    if (remaining == 0)
    {
        SelectMode(actor.pose, 2);
        LevelPlacement *intro = actor.placement;
        if (intro != 0)
            LevelPlacement::Checked(intro).flags |= 0x10;
    }
    if (drops_per_hit <= 0)
        return;
    uint32 index = 0;
    do
    {
        sint32 random_x = (sint32)game_random.Next();
        uint32 dx = (uint32)(random_x % 8 + 4);
        sint32 random_y = (sint32)game_random.Next();
        uint32 dy = (uint32)(random_y % 8 + 4);
        if ((game_random.Next() & 1) == 0)
            dx = 0 - dx;
        if ((game_random.Next() & 1) == 0)
            dy = 0 - dy;
        collectibles.Spawn(slot, dx, dy, 0xffffffe0, 0xfffffffb, frame);
        sint32 count = drops_per_hit;
        ++index;
        if ((sint32)index >= count)
            break;
    } while (true);
}

void FishState::ClampPosition(ObjectPose &pose) const
{
    FUNCTION_MARKER(0x000008b8, "G3L_01");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint16 &coord = pose.pos.component[axis];
        if (coord < bounds.lower.component[axis])
            coord = bounds.lower.component[axis];
        if (coord > bounds.upper.component[axis])
            coord = bounds.upper.component[axis];
    }
}

uint32 FishState::ReachedTarget(const ObjectPose &pose, uint32 radius) const
{
    FUNCTION_MARKER(0x00000984, "G3L_01");
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 center = (uint32)target.component[axis];
        sint32 coord = pose.pos.component[axis];
        if ((sint32)(center - radius) >= coord)
            return 0;
        if (coord >= (sint32)(center + radius))
            return 0;
    }
    return 1;
}

void FishState::Roam(ObjectPose &pose)
{
    FUNCTION_MARKER(0x000009f4, "G3L_01");
    sint32 maximum_x = bounds.upper.xyz.x;
    sint32 minimum_x = bounds.lower.xyz.x;
    sint32 minimum_y = bounds.lower.xyz.y;
    sint32 half_x = (maximum_x - minimum_x) / 2;
    sint32 maximum_y = bounds.upper.xyz.y;
    sint32 width = (sint16)half_x;
    sint32 half_y = (maximum_y - minimum_y) / 2;
    if (width == 0)
        return;
    sint32 height = (sint16)half_y;
    if (height == 0)
        return;
    if (choose_target != 0)
    {
        choose_target = 0;
        sint32 random_x = (sint32)game_random.Next();
        uint32 remainder_x = (uint32)((sint64)random_x % width);
        uint32 x = (uint16)bounds.lower.xyz.x;
        target.xyz.x = (sint16)(x + (uint32)(width / 2) + remainder_x);
        sint32 random_y = (sint32)game_random.Next();
        uint32 remainder_y = (uint32)((sint64)random_y % height);
        uint32 y = (uint16)bounds.lower.xyz.y;
        target.xyz.y = (sint16)(y + (uint32)(height / 2) + remainder_y);
        target.xyz.z = pose.pos.xyz.z;
    }
    pose.SteerToward(0x80, (uint16)speed, target.component, 0x100);
    uint32 arrived = ReachedTarget(pose, 0x100);
    choose_target = arrived;
}
