#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 PlankState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_26");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).PlankInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).PlankUpdate();
            ObjectSlot::Checked(event_slot).UpdatePlatformContact(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).NotifyPlayerPlatformContact(game, frame);
            return 1;
        case 4:
            ObjectSlot::Checked(event_slot).state.behavior.plank.sound.StopPlayback(0);
            return 1;
        case 9:
            ObjectSlot::Checked(event_slot).PlankPush();
            return 1;
        case 2028:
            event_data.plank->velocity = ObjectSlot::Checked(event_slot).state.behavior.plank.velocity;
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::PlankConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x00000110, "G3L_26");
    PlankState &actor_state = this->state.behavior.plank;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        uint32 kind = command.kind;
        uint32 index = (uint32)((sint32)((kind - 0x11) << 16) >> 16);
        if (index >= 47)
            continue;
        switch (index)
        {
            case 8:
                actor_state.push_limit = command.parameters[0];
                break;
            case 9:
                actor_state.return_limit = command.parameters[0];
                break;
            case 12:
                actor_state.axis = command.parameters[0];
                break;
            case 0:
                actor_state.endpoint = command.parameters[0];
                break;
            case 45:
                actor_state.impulse = command.parameters[0];
                break;
            case 46:
                actor_state.acceleration = command.parameters[0];
                break;
        }
    }
}

void ObjectSlot::PlankInitialize()
{
    FUNCTION_MARKER(0x00000214, "G3L_26");
    PlankState &actor_state = this->state.behavior.plank;
    actor_state.endpoint = 1800;
    actor_state.push_limit = 40;
    actor_state.return_limit = 40;
    actor_state.impulse = 60;
    actor_state.axis = 0;
    actor_state.acceleration = 2;
    actor_state.velocity = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->PlankConfigure(commands);
    commands = actor.custom_data;
    this->PlankConfigure(commands);
    uint32 axis = (uint32)actor_state.axis;
    if (axis >= 3)
        abort();
    uint32 extent = (uint16)actor_state.endpoint;
    uint32 origin = (uint16)actor.pose.pos.component[axis];
    uint32 direction = (extent >> 15) ^ 1;
    actor_state.positive = (sint16)direction;
    actor_state.origin = (sint16)origin;
    if (direction != 0)
        actor_state.return_limit = (sint16)(0 - (uint16)actor_state.return_limit);
    else
        actor_state.push_limit = (sint16)(0 - (uint16)actor_state.push_limit);
    extent = (uint16)actor_state.endpoint;
    origin = (uint16)actor_state.origin;
    actor_state.velocity = 0;
    actor_state.endpoint = (sint16)(extent + origin);
    actor.flags = actor.flags | 0x40000000;
    actor_state.sound.sound = 0x907;
    actor_state.sound.volume = 120;
    actor_state.sound.handle = 0;
    actor_state.sound.pitch = 0;
    actor_state.sound.radius = 32000;
    actor_state.sound.flags = 0;
}

void ObjectSlot::PlankUpdate()
{
    FUNCTION_MARKER(0x00000320, "G3L_26");
    PlankState &actor_state = this->state.behavior.plank;
    uint32 moving = actor_state.velocity != 0 ? 1 : 0;
    ObjectRenderState &actor = this->state.render;
    actor_state.sound.UpdatePlayback(&actor, moving);
    sint32 direction = actor_state.positive;
    uint32 axis = (uint32)actor_state.axis;
    if (axis >= 3)
        abort();
    uint32 position = (uint16)actor.pose.pos.component[axis];
    uint32 velocity = (uint16)actor_state.velocity;
    sint32 origin = actor_state.origin;
    position += velocity;
    sint32 signed_pos = (sint32)(position << 16) >> 16;
    uint32 origin_bits = (uint16)actor_state.origin;
    if ((direction != 0 && origin >= signed_pos) || (direction == 0 && signed_pos >= origin))
    {
        position = origin_bits;
        actor_state.velocity = 0;
    }
    else if (direction != 0)
    {
        sint32 end = actor_state.endpoint;
        uint32 end_bits = (uint16)actor_state.endpoint;
        if (end < signed_pos)
        {
            uint32 acceleration = (uint16)actor_state.acceleration;
            position = end_bits;
            actor_state.velocity = (sint16)acceleration;
        }
        velocity = (uint16)actor_state.velocity;
        uint32 acceleration = (uint16)actor_state.acceleration;
        velocity -= acceleration;
        actor_state.velocity = (sint16)velocity;
        sint32 limit = actor_state.return_limit;
        uint32 limit_bits = (uint16)actor_state.return_limit;
        if (((sint32)(velocity << 16) >> 16) < limit)
            actor_state.velocity = (sint16)limit_bits;
    }
    else
    {
        sint32 end = actor_state.endpoint;
        uint32 end_bits = (uint16)actor_state.endpoint;
        if (signed_pos < end)
        {
            uint32 acceleration = (uint16)actor_state.acceleration;
            position = end_bits;
            actor_state.velocity = (sint16)(0 - acceleration);
        }
        velocity = (uint16)actor_state.velocity;
        uint32 acceleration = (uint16)actor_state.acceleration;
        velocity += acceleration;
        actor_state.velocity = (sint16)velocity;
        sint32 limit = actor_state.return_limit;
        uint32 limit_bits = (uint16)actor_state.return_limit;
        if (limit < ((sint32)(velocity << 16) >> 16))
            actor_state.velocity = (sint16)limit_bits;
    }
    actor.pose.pos.component[axis] = (sint16)position;
}

void ObjectSlot::PlankPush()
{
    FUNCTION_MARKER(0x000004b4, "G3L_26");
    PlankState &actor_state = this->state.behavior.plank;
    sint32 direction = actor_state.positive;
    uint32 velocity = (uint16)actor_state.velocity;
    uint32 impulse = (uint16)actor_state.impulse;
    velocity = direction != 0 ? velocity + impulse : velocity - impulse;
    actor_state.velocity = (sint16)velocity;
    sint32 limit = actor_state.push_limit;
    uint32 limit_bits = (uint16)actor_state.push_limit;
    sint32 signed_vel = (sint32)(velocity << 16) >> 16;
    if ((direction != 0 && limit < signed_vel) || (direction == 0 && signed_vel < limit))
        actor_state.velocity = (sint16)limit_bits;
}
