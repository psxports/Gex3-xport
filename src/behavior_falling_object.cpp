#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 FallingObjectState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_50");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.falling.Initialize(slot, game, frame);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.falling.Update(slot);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.falling.Collide(slot, game, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void FallingObjectState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x00000088, "G3L_50");
    uint32 shadow_radius;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"radius__", &shadow_radius))
        radius = (sint16)shadow_radius;
    uint32 fall_acceleration;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"accl____", &fall_acceleration))
        initial_acceleration = (sint16)fall_acceleration;
    uint32 fall_vel;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"velocity", &fall_vel))
        initial_vel = (sint16)fall_vel;
    const uint8 *res_name;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"typename", 0, &res_name))
        spray_res = level_res.FindByName(res_name);
}

void FallingObjectState::Initialize(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000138, "G3L_50");
    uint32 frame = guest_stack - 0x28;
    radius = 500;
    initial_acceleration = -5;
    repeat_mode = 0;
    initial_vel = -30;
    ObjectRenderState &actor = slot.state.render;
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(commands);
    uint32 resource = actor.resource;
    level_res.Resource(resource)->flags |= 0x400;
    uint32 flags = actor.flags;
    uint32 initial_radius = (uint16)radius;
    actor.flags = flags | 0x40;
    slot.state.behavior.shadow_scale.radius = (sint16)initial_radius;
    velocity = (uint32)initial_vel;
    uint32 fall_acceleration = (uint32)initial_acceleration;
    acceleration = fall_acceleration;
    uint32 impact_res = level_res.FindByName((const uint8 *)"elmpuff_");
    effect_res = impact_res;
    repeats = 3;
    ObjectSlot *owner = actor.parent;
    slot.state.render.ground_pos.xyz.z = (sint16)(0x8000);
    if (owner != 0)
    {
        ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(owner, game, 2014, 30, frame);
    }
}

void FallingObjectState::EmitImpact(const sint16 (&position)[3], uint32 resource)
{
    FUNCTION_MARKER(0x0000022c, "G3L_50");
    if (resource == 0)
        return;
    uint32 desc = level_res.ModelTable(*level_res.Resource(resource), 1)[0];
    static const uint16 vectors[6][3] = {
        {16,    32,    10},
        {32,    0,     10},
        {16,    65504, 10},
        {65520, 32,    10},
        {65504, 0,     10},
        {65520, 65504, 10},
    };
    for (uint32 index = 0; index < 6; ++index)
    {
        uint16 particle_vel[3];
        particle_vel[0] = (uint16)(vectors[index][0] << 1);
        particle_vel[1] = (uint16)(vectors[index][1] << 1);
        uint32 z = vectors[index][2];
        particle_vel[2] = (uint16)(z << 1);
        uint32 data = level_res.Model(desc).faces;
        EffectSpawnArguments impact_particle = {0, EffectState::InitializeQuadParticle, EffectState::UpdateTransformedEffect, 0, 15};
        uint16 particle_pos[3];
        particle_pos[0] = (uint16)position[0];
        particle_pos[1] = (uint16)position[1];
        particle_pos[2] = (uint16)position[2];
        EffectState *effect = game_progress.effect_pool.SpawnParticle(desc, data, particle_pos, particle_vel, impact_particle);
        uint32 animation = level_res.Model(desc).tex_anim;
        if (animation != 0 && effect != 0)
        {
            EffectState &effect_state = *effect;
            effect_state.StartTextureAnimation(desc);
        }
    }
}

void FallingObjectState::Update(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000035c, "G3L_50");
    ObjectRenderState &actor = slot.state.render;
    uint32 cur_mode = mode;
    if (cur_mode == 0)
    {
        uint32 prev_vel = velocity;
        uint32 fall_acceleration = acceleration;
        velocity = prev_vel + fall_acceleration;
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 delta = (uint16)velocity;
        actor.pose.pos.xyz.z = (sint16)(z + delta);
        PackedObjectIdentity linked_object = linked;
        if (!linked_object.Empty())
        {
            ObjectPose &pose = linked_object.RequireSlot().state.render.pose;
            pose.pos.xyz.z = (sint16)((uint16)pose.pos.xyz.z + delta);
        }
        sint32 height = actor.pose.pos.xyz.z;
        sint32 floor = actor.ground_pos.xyz.z;
        if (height < floor)
        {
            uint32 parameters = spray_res;
            game_progress.effect_pool.EmitWaterSpray(actor.ground_pos.component, 32, 30, parameters);
            uint32 impact_res = effect_res;
            EmitImpact(actor.pose.pos.component, impact_res);
            impact_timer = 30;
            height = actor.pose.pos.xyz.z;
            floor = actor.ground_pos.xyz.z;
            mode = 1;
            sint32 sum = height + floor;
            actor.pose.pos.xyz.z = (sint16)((uint32)((sum + (sum < 0 ? 1 : 0)) >> 1));
            linked_object = linked;
            if (!linked_object.Empty())
            {
                ObjectPose &pose = linked_object.RequireSlot().state.render.pose;
                pose.pos.xyz.x = actor.ground_pos.xyz.x;
                pose.pos.xyz.y = actor.ground_pos.xyz.y;
                pose.pos.xyz.z = actor.ground_pos.xyz.z;
            }
        }
    }
    else if (cur_mode == 1)
    {
        bool finished = false;
        uint32 resource = actor.resource;
        if (level_res.Resource(resource)->anim_count != 0)
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            resource = actor.resource;
            uint32 sel = actor.pose.animation;
            sint32 last = level_res.Resource(resource)->LevelAnimationFrames((sint32)sel) - 1;
            finished = actor.pose.frame == last;
        }
        else
            finished = true;
        if (finished)
        {
            if (repeat_mode == 2)
            {
                actor.pose.animation = 1;
                uint32 remaining = repeats - 1;
                repeats = remaining;
                if ((sint32)remaining > 0)
                    return;
            }
            mode = 2;
        }
    }
    else if (cur_mode == 2)
    {
        PackedObjectIdentity linked_object = linked;
        if (!linked_object.Empty())
        {
            ObjectPose &pose = linked_object.RequireSlot().state.render.pose;
            pose.pos.xyz.x = actor.ground_pos.xyz.x;
            pose.pos.xyz.y = actor.ground_pos.xyz.y;
            pose.pos.xyz.z = actor.ground_pos.xyz.z;
        }
        uint32 x = (uint16)actor.pose.scale.xyz.x;
        uint32 y = (uint16)actor.pose.scale.xyz.y;
        actor.pose.scale.xyz.x = (sint16)(x - 800);
        uint32 z = (uint16)actor.pose.scale.xyz.z;
        actor.pose.scale.xyz.y = (sint16)(y - 800);
        uint32 initial_radius = (uint16)radius;
        sint32 new_x = actor.pose.scale.xyz.x;
        actor.pose.scale.xyz.z = (sint16)(z - 800);
        uint32 old_radius = (uint16)slot.state.behavior.shadow_scale.radius;
        uint32 next_radius = old_radius - (uint32)((sint32)(initial_radius << 16) >> 19);
        slot.state.behavior.shadow_scale.radius = (sint16)next_radius;
        if (new_x < 0 || (sint16)next_radius < 0)
        {
            actor.pose.scale.xyz.x = 0;
            actor.pose.scale.xyz.y = 0;
            actor.pose.scale.xyz.z = 0;
            slot.state.behavior.shadow_scale.radius = 1;
            slot.RequestRemoval();
        }
    }
}

void FallingObjectState::Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000604, "G3L_50");
    uint32 frame = guest_stack - 0x20;
    ContactPacket &event_packet = slot.contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!other.Matches(player) || mode != 0)
        return;
    if (ObjectSlot::Checked(player).state.render.pose.scale.xyz.z != 0x1000)
        return;
    ObjectSlot *owner = slot.state.render.parent;
    if (owner != 0)
    {
        ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(owner, game, 2014, 60, frame);
    }
    player_lifecycle.FlattenFromHit(&slot, game, 60, frame);
}
