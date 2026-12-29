#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"
#include "level_code_registry.h"

uint32 SpinningPlatformState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_32");
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.spinning_platform.Initialize(slot.state.render);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.spinning_platform.Update(slot);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.spinning_platform.Collide(slot);
            return 1;
        }
        case 9:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.spinning_platform.Configure(slot.state.render, event_data.value);
            return 1;
        }
        default:
            return 0;
    }
}

void SpinningPlatformState::Initialize(const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000000a0, "G3L_32");
    direction = 1;
    radius = 1300;
    angle_step = 24;
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(actor, commands);
    commands = actor.custom_data;
    if (commands != 0)
        Configure(actor, commands);
    mode = 0;
}

void SpinningPlatformState::Update(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00000118, "G3L_32");
    uint32 orbit_radius = (uint32)radius;
    ObjectRenderState &actor = slot.state.render;
    LevelPlacement *intro = actor.placement;
    uint32 step = (uint32)angle_step;
    if (intro == 0)
    {
        slot.RequestRemoval();
        return;
    }
    if (!buddy_placement)
    {
        slot.RequestRemoval();
        return;
    }
    if (buddy == 0)
    {
        // the partner may spawn after this platform
        ObjectSlot *partner_slot = buddy_placement->object;
        buddy = partner_slot;
        if (partner_slot == 0)
            return;
    }
    uint32 cur_mode = mode;
    ObjectSlot *partner_slot = buddy;
    if (cur_mode == 1 || cur_mode == 2)
    {
        ObjectPose &partner = partner_slot->state.render.pose;
        uint32 bx = (uint32)partner.pos.xyz.x;
        uint32 by = (uint32)partner.pos.xyz.y;
        uint32 y = (uint32)actor.pose.pos.xyz.y;
        uint32 x = (uint32)actor.pose.pos.xyz.x;
        uint32 heading = AngleFromXY(by - y, bx - x);
        uint32 angle = (uint32)((sint32)(heading << 16) >> 16);
        angle = cur_mode == 1 ? angle + step : angle - step;
        uint32 cosine = FixedCosine(angle);
        uint32 product = orbit_radius * cosine;
        x = (uint16)actor.pose.pos.xyz.x;
        partner.pos.xyz.x = (sint16)(x + (uint32)((sint32)product >> 12));
        uint32 sine = FixedSine(angle);
        product = orbit_radius * sine;
        y = (uint16)actor.pose.pos.xyz.y;
        partner.pos.xyz.y = (sint16)(y + (uint32)((sint32)product >> 12));
        mode = 0;
    }
    else if (cur_mode == 3)
    {
        sint32 scale = actor.pose.scale.xyz.x;
        uint32 scale_bits = (uint16)actor.pose.scale.xyz.x;
        if (scale - 0x80 < 2)
        {
            intro = actor.placement;
            actor.pose.scale.xyz.x = 0;
            actor.pose.scale.xyz.y = 0;
            actor.pose.scale.xyz.z = 0;
            const LevelPlacement &placement = LevelPlacement::Checked(intro);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                actor.pose.pos.component[axis] = (sint16)placement.position[axis];
            }
            mode = 4;
        }
        else
        {
            actor.pose.scale.xyz.x = (sint16)(scale_bits - 0x80);
            uint32 y = (uint16)actor.pose.scale.xyz.y;
            uint32 z = (uint16)actor.pose.scale.xyz.z;
            actor.pose.scale.xyz.y = (sint16)(y - 0x80);
            actor.pose.scale.xyz.z = (sint16)(z - 0x80);
        }
    }
    else if (cur_mode == 4)
    {
        sint32 scale = actor.pose.scale.xyz.x;
        uint32 scale_bits = (uint16)actor.pose.scale.xyz.x;
        if (scale + 0x80 < 0x1000)
        {
            actor.pose.scale.xyz.x = (sint16)(scale_bits + 0x80);
            uint32 y = (uint16)actor.pose.scale.xyz.y;
            uint32 z = (uint16)actor.pose.scale.xyz.z;
            actor.pose.scale.xyz.y = (sint16)(y + 0x80);
            actor.pose.scale.xyz.z = (sint16)(z + 0x80);
        }
        else
        {
            actor.pose.scale.xyz.x = (sint16)0x1000;
            actor.pose.scale.xyz.y = (sint16)0x1000;
            actor.pose.scale.xyz.z = (sint16)0x1000;
            mode = 0;
        }
    }
    uint32 contact_flag = touched;
    prev_touch = contact_flag == 1 ? contact_flag : 0;
    if (amplitude != 0)
    {
        sint32 velocity = vertical_vel;
        uint32 vel_bits = (uint16)vertical_vel;
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        intro = actor.placement;
        uint32 position = z + vel_bits;
        actor.pose.pos.xyz.z = (sint16)position;
        sint32 base = (sint16)LevelPlacement::Checked(intro).position[2];
        sint32 bob_range = amplitude;
        sint32 boundary = velocity < 0 ? base - bob_range : base + bob_range;
        uint32 base_bits = LevelPlacement::Checked(intro).position[2];
        uint32 amplitude_bits = (uint16)amplitude;
        uint32 clamp = velocity < 0 ? base_bits - amplitude_bits : base_bits + amplitude_bits;
        sint32 signed_pos = (sint32)(position << 16) >> 16;
        if ((velocity < 0 && signed_pos <= boundary) || (velocity >= 0 && signed_pos >= boundary))
        {
            actor.pose.pos.xyz.z = (sint16)clamp;
            vertical_vel = (sint16)(0 - (uint16)vertical_vel);
        }
    }
    col_handled = 0;
    touched = 0;
}

void SpinningPlatformState::Collide(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000043c, "G3L_32");
    uint32 cur_mode = mode;
    if (cur_mode - 3 < 2)
        return;
    ContactPacket &event_packet = slot.contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (other.Matches(player))
    {
        uint32 turn_dir = direction;
        touched = 1;
        mode = turn_dir;
        return;
    }
    if ((sint32)event_packet.other_kind != 3 || col_handled != 0)
        return;
    col_handled = 1;
    uint32 dz = (uint32)(uint16)event_packet.delta.vz;
    ObjectRenderState &actor = slot.state.render;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + (dz << 1));
    if (event_packet.delta.vx != 0 || event_packet.delta.vy != 0)
    {
        uint32 dx = (uint32)(uint16)event_packet.delta.vx;
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        ObjectSlot *partner_slot = buddy;
        actor.pose.pos.xyz.x = (sint16)(x + (dx << 1));
        uint32 dy = (uint32)(uint16)event_packet.delta.vy;
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        actor.pose.pos.xyz.y = (sint16)(y + (dy << 1));
        SpinningPlatformState &partner = ObjectSlot::Checked(partner_slot).state.behavior.spinning_platform;
        partner.direction = partner.direction == 1 ? 2 : 1;
        partner.mode = partner.direction;
    }
    slot.state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
}

void SpinningPlatformState::Configure(const ObjectRenderState &actor, uint32 commands)
{
    FUNCTION_MARKER(0x00000544, "G3L_32");
    if (commands == 0)
        return;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_die_"))
    {
        LevelPlacement *intro = actor.placement;
        sint32 x = actor.pose.pos.xyz.x;
        sint32 original_x = (sint16)LevelPlacement::Checked(intro).position[0];
        if (x != original_x)
        {
            sint32 y = actor.pose.pos.xyz.y;
            sint32 original_y = (sint16)LevelPlacement::Checked(intro).position[1];
            if (y != original_y && mode != 3)
                mode = 3;
        }
    }
    uint32 orbit_radius;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"radius__", &orbit_radius))
        radius = (sint16)orbit_radius;
    uint32 rot_step;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"velocity", &rot_step))
        angle_step = (sint16)rot_step;
    uint32 bob_amplitude;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"val_bobs", &bob_amplitude))
    {
        sint32 bob_range = (sint16)bob_amplitude;
        sint32 velocity = vertical_vel;
        if (bob_range < 0)
            bob_range = -bob_range;
        amplitude = (sint16)bob_range;
        if (velocity == 0)
        {
            LevelPlacement *intro = actor.placement;
            sint32 z = actor.pose.pos.xyz.z;
            sint32 original_z = (sint16)LevelPlacement::Checked(intro).position[2];
            if (z == original_z)
                vertical_vel = -4;
        }
    }
    uint32 buddy_reference;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"ptr_budy", &buddy_reference))
        buddy_placement = buddy_reference ? &level_res.Placement(buddy_reference) : 0;
}
