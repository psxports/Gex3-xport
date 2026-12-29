#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 LitballState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_36");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.litball.Initialize(slot.state.render, frame);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.litball.Update(slot, frame);
            return 1;
        }
        case 3:
            Collide(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void LitballState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x00000088, "G3L_36");
    uint32 configured_lifetime;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"time____", &configured_lifetime))
        lifetime = (uint16)configured_lifetime;
    uint32 configured_speed;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"velocity", &configured_speed))
        speed = (uint16)configured_speed;
}

void LitballState::Initialize(ObjectRenderState &actor, uint32)
{
    FUNCTION_MARKER(0x000000f8, "G3L_36");
    lifetime = 90;
    radius = 0x40;
    gravity = -6;
    speed = 0x20;
    grounded = 0;
    reserved_0c = 0x20;
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(commands);
    actor.flags = actor.flags | 0x400;
}

void LitballState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000170, "G3L_36");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 ticks_left = (uint32)lifetime - 1;
    lifetime = (uint16)ticks_left;
    if ((sint32)(ticks_left << 16) <= 0)
    {
        actor.flags = actor.flags & 0xfffffbff;
        slot.StartDestruction(0, 0, frame);
        return;
    }
    if (grounded == 0)
    {
        uint32 probe_radius = (uint32)radius;
        uint16 floor_point[4];
        if (slot.ProbeObjectFloor(probe_radius, floor_point, frame) == 0)
        {
            uint32 height = (uint16)actor.pose.pos.xyz.z;
            uint32 velocity = (uint16)vertical_vel;
            actor.pose.pos.xyz.z = (sint16)(height + velocity);
            velocity = (uint16)vertical_vel;
            uint32 gravity_step = (uint16)gravity;
            vertical_vel = (sint16)(velocity + gravity_step);
        }
        else
        {
            actor.flags = actor.flags & 0xfffffbff;
            grounded = 1;
            vertical_vel = 0;
        }
        return;
    }
    sint16 previous[3];
    memcpy(previous, actor.pose.pos.component, sizeof(previous));
    ObjectSlot *player = game_progress.level_bindings.player;
    actor.pose.SteerToward(0x80, speed, ObjectSlot::Checked(player).state.render.pose.pos.component, 0x100);
    uint32 probe_radius = (uint32)radius;
    if (slot.ProbeObjectFloor(probe_radius, 0, frame) == 0)
    {
        memcpy(actor.pose.pos.component, previous, sizeof(previous));
    }
}

void LitballState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002cc, "G3L_36");
    uint32 frame = guest_stack - 0x48;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactParticipant other = event_packet.other;
    ContactClasses classes;
    event_packet.Classify(classes);
    uint32 recipient_class = classes.recipient;
    if (recipient_class - 6 >= 4)
        return;
    uint32 other_class = classes.other;
    if (other_class != 9 && other_class - 3 >= 3)
        return;
    const DamagePacket damage_packet = {
        1, {0, 0, 0},
         0, 0
    };
    ObjectSlot &other_recipient = other.RequireSlot();
    ObjectEventHandler target = other_recipient.state.render.event_handler;
    if (!target.Empty())
        target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
    ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}
