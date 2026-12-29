#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 TeeterState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_31");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.teeter.Initialize();
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.teeter.Update(slot, game, frame);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.teeter.Collide(slot, game, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void TeeterState::Initialize()
{
    FUNCTION_MARKER(0x00000088, "G3L_31");
    idle = 0;
    cooldown = 0;
}

void TeeterState::Update(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000000ac, "G3L_31");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = slot.state.render;
    uint32 angle = (uint32)actor.pose.angles.euler.z;
    ObjectSlot *player = game_progress.level_bindings.player;
    const TeeterSettings &settings = TeeterSettings::FromLevel(actor.custom_data);
    ObjectSlot::Checked(player);
    uint32 sine = FixedSine(0 - angle);
    angle = (uint32)actor.pose.angles.euler.z;
    uint32 cosine = FixedCosine(0 - angle);
    uint32 y = (uint32)actor.pose.angles.euler.y * cosine;
    uint32 x = (uint32)actor.pose.angles.euler.x * sine;
    uint32 sum = x + y;
    if ((sint32)sum < 0)
        sum += 0xfff;
    sint32 cur_tilt = (sint32)sum >> 12;
    uint32 restoring = (0 - (uint32)cur_tilt) << 5;
    uint32 angular_speed = velocity;
    sint32 mode = settings.mode;
    uint32 response = restoring - (uint32)((sint32)angular_speed >> 5);
    response = (uint32)((sint32)response >> (mode == 0 ? 2 : 1));
    if (player_contact)
        slot.UpdatePlatformContact(game, frame);
    uint32 contact_force = force;
    uint32 old_vel = velocity;
    angular_speed = old_vel + response + contact_force;
    velocity = angular_speed;
    uint32 limit = (uint32)settings.vel_limit;
    uint32 upper = limit << 12;
    if ((sint32)upper < (sint32)angular_speed)
        velocity = upper;
    else
    {
        uint32 lower = (0 - limit) << 12;
        if ((sint32)angular_speed < (sint32)lower)
            velocity = lower;
    }
    uint32 position = tilt;
    angular_speed = velocity;
    position += angular_speed;
    tilt = position;
    limit = (uint32)settings.tilt_limit;
    upper = limit << 12;
    if ((sint32)upper < (sint32)position)
        tilt = upper;
    else
    {
        uint32 lower = (0 - limit) << 12;
        if ((sint32)position < (sint32)lower)
            tilt = lower;
    }
    uint32 component = (uint32)((sint32)(tilt << 4) >> 16);
    x = component * sine;
    if ((sint32)x < 0)
        x += 0xfff;
    component = (uint32)((sint32)(tilt << 4) >> 16);
    y = component * cosine;
    actor.pose.angles.euler.x = (sint16)((uint32)((sint32)x >> 12));
    if ((sint32)y < 0)
        y += 0xfff;
    uint32 ticks_left = cooldown;
    actor.pose.angles.euler.y = (sint16)((uint32)((sint32)y >> 12));
    if (ticks_left == 0)
    {
        uint32 idle_ticks = idle;
        if (idle_ticks != 0)
        {
            --idle_ticks;
            idle = idle_ticks;
            if (idle_ticks == 0)
            {
                uint32 flags = actor.event_flags;
                idle = 0;
                cooldown = 10;
                actor.event_flags = flags | 0x1000;
            }
        }
        if (old_vel != velocity)
            idle = 5;
    }
    else
        cooldown = ticks_left - 1;
    sint32 threshold = settings.slide_threshold;
    if (threshold < cur_tilt)
        player_lifecycle.asset.runtime.jump.local_contact.vx = (sint16)((uint16)player_lifecycle.asset.runtime.jump.local_contact.vx + 0x20);
    else if (cur_tilt < -threshold)
        player_lifecycle.asset.runtime.jump.local_contact.vx = (sint16)((uint16)player_lifecycle.asset.runtime.jump.local_contact.vx - 0x20);
    player_contact = 0;
    force = 0;
}

void TeeterState::Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000318, "G3L_31");
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = slot.contact.Current();
    if ((sint32)event_packet.other_kind != 4)
        return;
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!other.Matches(player))
        return;
    SegmentMatrixSlot matrix = slot.state.render.matrices;
    if (matrix.Empty())
        return;
    MATRIX inverse;
    SetMatrixScaleFlag(inverse, 0);
    InvertTransform(inverse, *game_progress.frame_buffers.MatrixSpan(matrix));
    LoadRotationRows(inverse.m);
    SetTransMatrix(&inverse);
    VECTOR transformed;
    sint32 transform_flags;
    RotTrans(&event_packet.point, &transformed, &transform_flags);
    uint32 contact_force = (uint32)transformed.vx;
    force = contact_force << 2;
    contact_x = (uint32)transformed.vx;
    player_contact = !event_packet.other.Empty();
    slot.NotifyPlayerPlatformContact(game, frame);
}
