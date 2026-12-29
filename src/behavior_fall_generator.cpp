#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 FallGeneratorState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_64");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.fall_generator.Initialize(slot.state.render, frame);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.fall_generator.Update(slot, frame);
        return 1;
    }
    return 0;
}

void FallGeneratorState::Initialize(ObjectRenderState &actor, uint32)
{
    FUNCTION_MARKER(0x0000005c, "G3L_64");
    uint32 settings_reference = actor.custom_data;
    uint32 total = 0;
    if (settings_reference != 0)
    {
        const FallGeneratorSettings &settings = FallGeneratorSettings::FromLevel(settings_reference);
        for (sint32 index = 0; index < settings.count; ++index)
        {
            FallGeneratorRow &row = settings.Row(index);
            total += (uint32)row.weight;
            row.cumulative = (sint16)total;
        }
        total_weight = total;
        sint32 upper = settings.maximum_delay;
        sint32 lower = settings.minimum_delay;
        if (upper != lower)
        {
            sint32 random = (sint32)game_random.Next();
            lower = settings.minimum_delay;
            upper = settings.maximum_delay;
            sint32 range = upper - lower;
            sint32 remainder = range == 0 ? random : random % range;
            delay = (uint32)lower + (uint32)remainder;
        }
        else
            delay = (uint32)upper;
    }
    actor.flags = actor.flags | 0x800;
}

uint32 FallGeneratorState::Spawn(ObjectSlot &slot, uint32 resource, ObjectSlot *player, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000140, "G3L_64");
    uint32 frame = guest_stack - 0x28;
    uint32 settings_reference = slot.state.render.custom_data;
    const FallGeneratorSettings &settings = FallGeneratorSettings::FromLevel(settings_reference);
    ObjectSlot *child;
    if (settings.fixed_pos != 0)
    {
        child = ObjectPool::SpawnResourceObject(&slot, resource, frame);
        if (child == 0)
            return 0;
        uint32 height = (uint16)child->state.render.pose.pos.xyz.z;
        uint32 offset = (uint16)settings.height;
        child->state.render.pose.pos.xyz.z = (sint16)(height + offset);
    }
    else
    {
        uint32 x = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
        uint32 old_x = (uint32)ObjectSlot::Checked(player).state.render.prev_pose.pos.xyz.x;
        uint32 dx = x - old_x;
        uint32 y = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
        uint32 old_y = (uint32)ObjectSlot::Checked(player).state.render.prev_pose.pos.xyz.y;
        uint32 dy = y - old_y;
        uint32 gain = (uint32)settings.prediction;
        dx *= gain;
        gain = (uint32)settings.prediction;
        dy *= gain;
        dx += (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
        dy += (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
        uint32 z = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
        uint32 offset = (uint32)settings.height;
        z += offset;
        child = ObjectPool::SpawnResourceObject(&slot, resource, frame);
        if (child == 0)
            return 0;
        child->state.render.pose.pos.xyz.x = (sint16)dx;
        child->state.render.pose.pos.xyz.y = (sint16)dy;
        child->state.render.pose.pos.xyz.z = (sint16)z;
    }
    child->state.behavior.shadow_scale.height = settings.height;
    return PackedObjectIdentity::From(child).identity;
}

void FallGeneratorState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000288, "G3L_64");
    uint32 frame = guest_stack - 0x48;
    ObjectRenderState &actor = slot.state.render;
    uint32 settings_reference = actor.custom_data;
    if (settings_reference == 0)
        return;
    const FallGeneratorSettings &settings = FallGeneratorSettings::FromLevel(settings_reference);
    if ((sint32)cooldown < 0)
        --delay;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 px = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
    uint32 dx = x - px;
    uint32 xx = dx * dx;
    player = game_progress.level_bindings.player;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 py = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
    uint32 dy = y - py;
    uint32 yy = dy * dy;
    player = game_progress.level_bindings.player;
    uint32 pz = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    uint32 z = (uint32)actor.pose.pos.xyz.z;
    uint32 dz = z - pz;
    uint32 zz = dz * dz;
    sint32 radius_squared = (sint32)settings.radius_squared;
    if ((sint32)(xx + yy + zz) < radius_squared && (sint32)delay < 0)
    {
        uint32 remaining_cooldown = cooldown;
        if ((sint32)remaining_cooldown >= 0)
        {
            cooldown = remaining_cooldown - 1;
            return;
        }
        player = game_progress.level_bindings.player;
        if (ObjectSlot::Checked(player).state.behavior.player.action != 0x40000000)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 total = (sint32)total_weight;
            sint32 count = settings.count;
            sint32 choice = total == 0 ? random : random % total;
            if (count > 0)
            {
                for (sint32 index = 0;; ++index)
                {
                    bool sel = choice < settings.Row(index).cumulative;
                    if (sel)
                    {
                        random = (sint32)game_random.Next();
                        sint32 lower = settings.minimum_delay;
                        sint32 upper = settings.maximum_delay;
                        sint32 range = upper - lower;
                        sint32 remainder = range == 0 ? random : random % range;
                        delay = (uint32)lower + (uint32)remainder;
                        player = game_progress.level_bindings.player;
                        uint32 resource = settings.Row(index).resource;
                        Spawn(slot, resource, player, frame);
                        audio_state.SetVariable(4, 1);
                    }
                    count = settings.count;
                    if (index + 1 >= count || sel)
                        break;
                }
            }
        }
    }
    cooldown = cooldown - 1;
}
