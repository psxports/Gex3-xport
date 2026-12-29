#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ChickenState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_30");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.chicken.Initialize(slot);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.chicken.Update(slot);
            return 1;
        }
        case 8:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.chicken.Hit(slot, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void ChickenState::SetMode(ObjectRenderState &actor, uint32 requested_mode)
{
    FUNCTION_MARKER(0x00000088, "G3L_30");
    switch (requested_mode)
    {
        case 0:
            mode = 0;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            arrived = 1;
            break;
        case 1:
        case 2:
            mode = requested_mode;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            break;
    }
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    sint32 count = level_res.Resource(resource)->anim_count;
    if ((sint32)animation >= count)
        actor.pose.animation = 0;
}

void ChickenState::Initialize(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00000110, "G3L_30");
    ObjectRenderState &actor = slot.state.render;
    uint32 custom = actor.custom_data;
    arrived = 0;
    LevelPlacement &intro = LevelPlacement::Checked(actor.placement);
    const PlacementGroup *entries = intro.grp;
    uint32 index = entries == 0 ? 0xffffffff : slot.FindAttachmentIndex();
    attachment_index = (sint16)(index);
    attached = (sint16)((sint16)index != -1 ? 1 : 0);
    reserved_04 = 0x1e;
    reserved_14 = 0x78;
    speed = 0x3c;
    flee_radius_sq = 0x0009c400;
    player_near = 0;
    ascent = 0;
    descent = 0;
    rise_speed = 0x3c;
    fall_speed = -30;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        for (uint32 side = 0; side < 2; ++side)
        {
            sint16 configured = 0;
            if (custom != 0)
            {
                const MovementBounds &configured_bounds = ChickenSettings::FromLevel(custom).bounds;
                configured = side == 0 ? configured_bounds.lower.component[axis] : configured_bounds.upper.component[axis];
            }
            if (configured == 0)
            {
                uint32 origin = LevelPlacement::Checked(actor.placement).position[axis];
                configured = (sint16)(side == 0 ? origin - 0x300 : origin + 0x300);
            }
            bounds[axis][side] = configured;
        }
    }
    uint32 count = collectibles.Remaining(slot);
    remaining = (sint16)(count);
    drops_per_hit = 1;
    SetMode(actor, 0);
}

void ChickenState::ClampToBounds(ObjectPose &pose) const
{
    FUNCTION_MARKER(0x000002b8, "G3L_30");
    for (uint32 axis = 0; axis != 2; ++axis)
    {
        sint16 &coord = pose.pos.component[axis];
        if (coord < bounds[axis][0])
            coord = bounds[axis][0];
        if (coord > bounds[axis][1])
            coord = bounds[axis][1];
    }
}

uint32 ChickenState::CanMove(const ObjectPose &pose, uint32 x, uint32 y) const
{
    FUNCTION_MARKER(0x00000344, "G3L_30");
    uint32 cur_x = (uint16)pose.pos.xyz.x;
    uint32 cur_y = (uint16)pose.pos.xyz.y;
    sint32 next_x = (sint16)(cur_x + x);
    uint32 next_y = cur_y + y;
    sint32 lower_x = bounds[0][0];
    if (next_x < lower_x)
        return 0;
    sint32 upper_x = bounds[0][1];
    if (upper_x < next_x)
        return 0;
    sint32 lower_y = bounds[1][0];
    if ((sint16)next_y < lower_y)
        return 0;
    sint32 upper_y = bounds[1][1];
    return upper_y < (sint16)next_y ? 0 : 1;
}

void ChickenState::Flee(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x000003b0, "G3L_30");
    LevelPlacement *intro = actor.placement;
    sint16 goal[3];
    memcpy(goal, LevelPlacement::Checked(intro).position, sizeof(goal));
    if (CanMove(actor.pose, 0, 0) != 0)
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
        ScaleVectorToLength(scaled, 0x1e0, direction[0], direction[1], direction[2]);
        uint32 signed_x = (uint32)(sint16)scaled[0];
        uint32 signed_y = (uint32)(sint16)scaled[1];
        uint32 raw_x = scaled[0];
        uint32 raw_y = scaled[1];
        if (CanMove(actor.pose, signed_x, signed_y) == 0)
        {
            uint32 negative_y = 0 - raw_y;
            if (CanMove(actor.pose, (uint32)(sint32)(sint16)negative_y, signed_x) != 0)
            {
                scaled[0] = (uint16)negative_y;
                scaled[1] = (uint16)raw_x;
            }
            else
            {
                uint32 negative_x = 0 - raw_x;
                if (CanMove(actor.pose, signed_y, (uint32)(sint32)(sint16)negative_x) != 0)
                {
                    scaled[0] = (uint16)raw_y;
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
        uint32 step_x = scaled[0];
        goal[0] = (sint16)(x + step_x);
        y = (uint16)actor.pose.pos.xyz.y;
        uint32 step_y = scaled[1];
        goal[1] = (sint16)(y + step_y);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        goal[2] = (sint16)(z);
    }
    actor.pose.SteerToward(0x80, (uint16)speed, goal, 0x100);
}

uint32 ChickenState::NearXY(const ObjectPose &pose, const sint16 (&point)[3], uint32 radius)
{
    FUNCTION_MARKER(0x00000558, "G3L_30");
    uint32 target_x = (uint32)point[0];
    sint32 x = pose.pos.xyz.x;
    if ((sint32)(target_x - radius) >= x || x >= (sint32)(target_x + radius))
        return 0;
    uint32 target_y = (uint32)point[1];
    sint32 y = pose.pos.xyz.y;
    return (sint32)(target_y - radius) < y && y < (sint32)(target_y + radius) ? 1 : 0;
}

void ChickenState::Wander(ObjectPose &pose)
{
    FUNCTION_MARKER(0x000005a4, "G3L_30");
    sint32 max_x = bounds[0][1];
    sint32 min_x = bounds[0][0];
    sint32 min_y = bounds[1][0];
    sint32 width = (sint16)((max_x - min_x) / 2);
    sint32 max_y = bounds[1][1];
    sint32 height = (sint16)((max_y - min_y) / 2);
    if (width == 0 || height == 0)
        return;
    if (arrived != 0)
    {
        arrived = 0;
        sint32 random_x = (sint32)game_random.Next();
        uint32 lower_x = (uint16)bounds[0][0];
        target.xyz.x = (sint16)(lower_x + (uint32)(width / 2) + (uint32)((sint64)random_x % width));
        sint32 random_y = (sint32)game_random.Next();
        uint32 lower_y = (uint16)bounds[1][0];
        target.xyz.y = (sint16)(lower_y + (uint32)(height / 2) + (uint32)((sint64)random_y % height));
        uint32 z = (uint16)pose.pos.xyz.z;
        target.xyz.z = (sint16)(z);
    }
    pose.SteerToward(0x80, (uint32)(speed / 4), target.component, 0x100);
    uint32 reached_target = NearXY(pose, target.component, 0x100);
    arrived = reached_target;
}

uint32 ChickenState::UpdateIdle(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000730, "G3L_30");
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (attached != 0)
        return 0;
    if (player_near != 0)
        return 1;
    Wander(actor.pose);
    return 0;
}

uint32 ChickenState::UpdateFlee(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000790, "G3L_30");
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (player_near == 0)
        return 0;
    Flee(actor);
    return 1;
}

uint32 ChickenState::UpdateHit(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000007f8, "G3L_30");
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    sint32 rise_ticks = ascent;
    uint32 ascent_half = (uint16)ascent;
    uint32 z;
    uint32 velocity;
    if (rise_ticks > 0)
    {
        ascent = (sint16)(ascent_half - 1);
        z = (uint16)actor.pose.pos.xyz.z;
        velocity = (uint16)rise_speed;
    }
    else
    {
        sint32 fall_ticks = descent;
        uint32 descent_half = (uint16)descent;
        if (fall_ticks <= 0)
            return 1;
        descent = (sint16)(descent_half - 1);
        z = (uint16)actor.pose.pos.xyz.z;
        velocity = (uint16)fall_speed;
    }
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    actor.pose.pos.xyz.z = (sint16)(z + velocity);
    actor.pose.angles.euler.z = (sint16)(yaw + 0x180);
    return 2;
}

void ChickenState::Update(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000088c, "G3L_30");
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = slot.state.render;
    uint32 object_x = (uint32)actor.pose.pos.xyz.x;
    uint32 player_x = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
    uint32 delta_x = player_x - object_x;
    uint32 player_y = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
    uint32 object_y = (uint32)actor.pose.pos.xyz.y;
    uint32 delta_y = player_y - object_y;
    uint32 object_z = (uint32)actor.pose.pos.xyz.z;
    uint32 player_z = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    uint32 delta_z = player_z - object_z;
    uint32 starting_mode = mode;
    sint32 was_attached = attached;
    uint32 distance = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;
    if (was_attached != 0)
    {
        sint32 index = attachment_index;
        sint32 other_idx = (index + 1) % 2;
        ObjectSlot *other = slot.FindAttachedObject(other_idx);
        bool detach = other == 0;
        if (!detach)
        {
            uint32 flags = other->state.render.event_flags;
            detach = (flags & 1) != 0 || (flags & 2) != 0;
        }
        if (detach)
            attached = 0;
    }
    uint32 radius = flee_radius_sq;
    player_near = (sint32)distance < (sint32)radius ? 1 : 0;
    uint32 next;
    if (starting_mode == 1)
        next = UpdateFlee(actor);
    else if (starting_mode == 2)
        next = UpdateHit(actor);
    else
        next = UpdateIdle(actor);
    uint32 cur_mode = mode;
    if (next != cur_mode)
        SetMode(actor, next);
    ClampToBounds(actor.pose);
}

void ChickenState::SpawnFeathers(const ObjectPose &pose)
{
    FUNCTION_MARKER(0x00000a0c, "G3L_30");
    uint32 resource = level_res.FindByName((const uint8 *)"feather_");
    SVECTOR effect_pos = {pose.pos.xyz.x, pose.pos.xyz.y, pose.pos.xyz.z, 0};
    SVECTOR effect_size = {0x800, 0x800, 0x800, 0};
    if (resource == 0)
        return;
    effect_pos.vz = (sint16)((uint16)effect_pos.vz + 0xb4);
    for (uint32 count = 0; count != 8; ++count)
    {
        sint32 random_x = (sint32)game_random.Next();
        uint32 x = (uint32)(random_x % 48) - 24;
        sint32 random_y = (sint32)game_random.Next();
        uint32 y = (uint32)(random_y % 48) - 24;
        sint32 random_z = (sint32)game_random.Next();
        uint32 speed_z = (uint32)(random_z % 20) + 10;
        sint32 random_lifetime = (sint32)game_random.Next();
        uint32 lifetime = (uint32)(sint32)(sint16)(random_lifetime % 8 + 8);
        uint32 effect_data = level_res.Resource(resource)->ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, effect_data, lifetime);
        if (effect != 0)
        {
            EffectPool::SetPairVelocity(effect, (uint32)(sint32)(sint16)x, (uint32)(sint32)(sint16)y, (uint32)(sint32)(sint16)speed_z, effect->links.address);
            EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, 0);
            effect->RandomizeRotation();
        }
    }
}

void ChickenState::Hit(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000be8, "G3L_30");
    uint32 frame = guest_stack - 0x48;
    sint32 was_attached = attached;
    if (was_attached != 0)
        return;
    if (mode != 2)
        SetMode(slot.state.render, 2);
    sint32 rise_ticks = ascent;
    uint32 ascent_half = (uint16)ascent;
    if (rise_ticks != 0)
        return;
    uint32 fall_ticks = (uint16)descent;
    ascent = (sint16)(ascent_half + 5);
    descent = (sint16)(fall_ticks + 10);
    sint32 drops_left = remaining;
    uint32 remaining_half = (uint16)remaining;
    if (drops_left > 0)
    {
        remaining = (sint16)(remaining_half - 1);
        sint32 particles = drops_per_hit;
        if (particles > 0)
        {
            uint32 count = 0;
            do
            {
                sint32 random_x = (sint32)game_random.Next();
                uint32 x = (uint32)(random_x % 8) + 4;
                sint32 random_y = (sint32)game_random.Next();
                uint32 y = (uint32)(random_y % 8) + 4;
                if ((game_random.Next() & 1) == 0)
                    x = 0 - x;
                if ((game_random.Next() & 1) == 0)
                    y = 0 - y;
                collectibles.Spawn(slot, x, y, 0x40, 0xfffffffb, frame);
                particles = drops_per_hit;
                ++count;
            } while ((sint32)count < particles);
        }
    }
    SpawnFeathers(slot.state.render.pose);
}
