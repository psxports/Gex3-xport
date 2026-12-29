#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 ObjectSlot::HandleShittrnEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_34");
    if (!event_slot)
        return 1;
    if (message != 2)
        return 0;
    ObjectSlot::Checked(event_slot).ShittrnUpdate();
    return 1;
}

void ObjectSlot::ShittrnUpdate()
{
    FUNCTION_MARKER(0x00000048, "G3L_34");
    ObjectRenderState &actor = this->state.render;
    uint16 particle_pos[3];
    particle_pos[0] = (uint16)((uint16)actor.pose.pos.xyz.x);
    particle_pos[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    particle_pos[2] = (uint16)((uint16)actor.pose.pos.xyz.z);
    for (uint32 index = 0; index < 2; ++index)
    {
        uint16 velocity[3];
        sint32 random = (sint32)game_random.Next();
        velocity[0] = (uint16)(random % 60 - 30);
        random = (sint32)game_random.Next();
        velocity[1] = (uint16)(random % 60 - 30);
        random = (sint32)game_random.Next();
        uint32 surface_height = (uint32)(sint16)particle_pos[2];
        velocity[2] = (uint16)(random % 30 + 25);
        game_progress.effect_pool.SpawnWaterDroplet(particle_pos, velocity, surface_height);
    }
}
