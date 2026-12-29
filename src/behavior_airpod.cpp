#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "psx.h"

const sint16 *AirpodState::EmissionPoint(sint32 index) const
{
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = points - file.address;
    if (!file.data || (offset & 1) || index < 0 || index >= point_count || offset > file.bytes || (uint32)point_count > (file.bytes - offset) / 6)
        abort();
    return (const sint16 *)(file.data + offset) + index * 3;
}

uint32 AirpodState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_62");
    uint32 index = message - 1;
    if (index >= 22)
        return 0;
    switch (index)
    {
        case 0:
            ObjectSlot::Checked(event_slot).AirpodInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).AirpodUpdate();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).AirpodCollide();
            return 1;
        case 3:
        case 6:
        case 10:
        case 19:
        case 21:
            ObjectSlot::Checked(event_slot).state.behavior.airpod.sound.StopPlayback(0);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::AirpodConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x00000088, "G3L_62");
    AirpodState &actor_state = this->state.behavior.airpod;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        uint32 kind = command.kind;
        uint32 index = (uint32)((sint32)((kind - 10) << 16) >> 16);
        if (index >= 45)
            continue;
        switch (index)
        {
            case 43:
            {
                sint32 bytes = (sint16)command.size;
                uint32 points = command.payload;
                actor_state.points = points;
                actor_state.point_count = (sint16)(bytes / 6);
                break;
            }
            case 0:
            case 4:
            {
                uint32 value = (uint32)command.parameters[0] << 12;
                sint64 product = (sint64)(sint32)value * 0x51eb851f;
                uint32 high = (uint32)((uint64)product >> 32);
                uint32 quotient = (uint32)((sint32)high >> 5) - (uint32)((sint32)value >> 31);
                if (index == 0)
                    actor_state.factor = (sint16)quotient;
                else
                    actor_state.scale = quotient;
                break;
            }
            case 1:
            case 2:
            case 3:
            case 44:
            {
                uint16 value = (uint16)command.parameters[0];
                if (index == 1)
                    actor_state.velocity = value;
                else if (index == 2)
                    actor_state.acceleration = value;
                else if (index == 3)
                    actor_state.lifetime = (sint16)value;
                else
                    actor_state.gain = value;
                break;
            }
            case 5:
            {
                uint32 value = (uint32)command.parameters[0] << 8;
                sint64 product = (sint64)(sint32)value * (sint32)0x88888889;
                uint32 high = (uint32)((uint64)product >> 32);
                uint32 sum = high + value;
                uint32 quotient = (uint32)((sint32)sum >> 5) - (uint32)((sint32)value >> 31);
                actor_state.increment = (uint16)quotient;
                break;
            }
            default:
                continue;
        }
    }
}

void ObjectSlot::AirpodInitialize()
{
    FUNCTION_MARKER(0x0000023c, "G3L_62");
    AirpodState &actor_state = this->state.behavior.airpod;
    actor_state.factor = 0x400;
    actor_state.acceleration = 5;
    actor_state.lifetime = 30;
    actor_state.scale = 0x800;
    actor_state.increment = 0xaa;
    actor_state.point_count = 0;
    actor_state.velocity = 0;
    actor_state.phase = 0;
    actor_state.gain = 10;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->AirpodConfigure(commands);
    commands = actor.custom_data;
    this->AirpodConfigure(commands);
    actor_state.replenished = 0;
    actor_state.sound.handle = 0;
    actor_state.sound.sound = 0x90f;
    actor_state.sound.volume = 100;
    actor_state.sound.pitch = 0;
    actor_state.sound.radius = 0x157c;
    actor_state.sound.flags = 0;
}

void ObjectSlot::AirpodUpdate()
{
    FUNCTION_MARKER(0x000002ec, "G3L_62");
    AirpodState &actor_state = this->state.behavior.airpod;
    if (actor_state.replenished != 0)
    {
        uint32 ratio = actor_state.air_ratio;
        uint32 sound = (uint32)((sint32)(ratio * 400) >> 12) - 200;
        actor_state.sound.pitch = (uint16)sound;
        actor_state.sound.UpdatePlayback(0, (sint32)ratio < 0x1000 ? 1 : 0);
        actor_state.replenished = 0;
    }
    else
        actor_state.sound.UpdatePlayback(0, 0);
    uint32 phase = (uint16)actor_state.phase;
    uint32 increment = (uint16)actor_state.increment;
    uint32 sum = phase + increment;
    sint32 emissions = (sint32)(sum << 16) >> 24;
    sint32 points_count = actor_state.point_count;
    actor_state.phase = (uint16)(sum & 0xff);
    if (points_count == 0 || emissions <= 0)
        return;
    const uint16 velocity[3] = {0, 0, (uint16)actor_state.velocity};
    const uint16 acceleration[3] = {0, 0, (uint16)actor_state.acceleration};
    do
    {
        --emissions;
        uint16 particle_pos[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 count = actor_state.point_count;
            sint32 choice = count == 0 ? random : random % count;
            particle_pos[axis] = (uint16)actor_state.EmissionPoint(choice)[axis];
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            particle_pos[axis] = (uint16)(particle_pos[axis] + (uint16)this->state.render.pose.pos.component[axis]);
        }
        uint32 factor = (uint32)actor_state.factor;
        uint32 lifetime = (uint32)actor_state.lifetime;
        uint32 scale = actor_state.scale;
        game_progress.effect_pool.SpawnAirpodParticle(particle_pos, velocity, acceleration, factor, lifetime, scale);
    } while (emissions != 0);
}

void ObjectSlot::AirpodCollide()
{
    FUNCTION_MARKER(0x000004d0, "G3L_62");
    AirpodState &actor_state = this->state.behavior.airpod;
    ContactPacket &event_packet = this->contact.Current();
    uint32 resource = player_lifecycle.default_slot.state.render.resource;
    sint32 type = (sint32)event_packet.kind;
    level_res.Resource(resource);
    if (type != 1)
        return;
    uint32 air = (uint16)player_lifecycle.asset.runtime.travel.air;
    uint32 gain = (uint16)actor_state.gain;
    air += gain;
    player_lifecycle.asset.runtime.travel.air = (sint16)air;
    sint32 maximum = player_lifecycle.asset.runtime.profiles.air_capacity;
    uint32 maximum_bits = (uint16)player_lifecycle.asset.runtime.profiles.air_capacity;
    if (maximum < ((sint32)(air << 16) >> 16))
        player_lifecycle.asset.runtime.travel.air = (sint16)maximum_bits;
    uint32 current = (uint32)player_lifecycle.asset.runtime.travel.air;
    sint32 denominator = player_lifecycle.asset.runtime.profiles.air_capacity;
    uint32 numerator = current << 12;
    uint32 ratio = denominator == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / denominator);
    actor_state.replenished = (sint16)type;
    actor_state.air_ratio = ratio;
}
