#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

struct AnimatedBombCallbacks
{
    void (ObjectSlot::*update_bomb)(uint32);
    void (ObjectSlot::*update_debris)();
    void (ObjectSlot::*collide)(GameProgress *, uint32);
    void (ObjectSlot::*damage)(uint32);
};

static const AnimatedBombCallbacks bomb_callbacks[] = {
    {0,                               0,                                       0,                                        0                              },
    {&ObjectSlot::AnimatedBombUpdate, 0,                                       &ObjectSlot::AnimatedBombCollide,         &ObjectSlot::AnimatedBombDamage},
    {0,                               &ObjectSlot::AnimatedBombParticleUpdate, &ObjectSlot::AnimatedBombParticleCollide, 0                              },
    {0,                               &ObjectSlot::AnimatedBombFragmentUpdate, &ObjectSlot::AnimatedBombFragmentCollide, 0                              },
};

uint32 AnimatedBombState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_75");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).AnimatedBombInitialize();
        return 1;
    }
    if (message != 2 && message != 3 && message != 8)
        return 0;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    MaskedBehavior &behavior = slot.state.behavior.masked;
    AnimatedBombState &state = behavior.bomb;
    if (state.variant >= sizeof(bomb_callbacks) / sizeof(bomb_callbacks[0]))
        abort();
    const AnimatedBombCallbacks &callbacks = bomb_callbacks[state.variant];
    if (message == 2 && callbacks.update_bomb)
        (slot.*callbacks.update_bomb)(frame);
    else if (message == 2 && callbacks.update_debris)
        (slot.*callbacks.update_debris)();
    else if (message == 3 && callbacks.collide)
        (slot.*callbacks.collide)(game, frame);
    else if (message == 8 && callbacks.damage)
        (slot.*callbacks.damage)(frame);
    return 1;
}

void ObjectSlot::AnimatedBombInitialize()
{
    FUNCTION_MARKER(0x000000ac, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AnimatedBombState &actor_state = behavior.bomb;
    uint32 resource = this->state.render.resource;
    uint32 data = level_res.Resource(resource)->custom_data;
    uint32 type = 0;
    if (data != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = data - file.address;
        if (!file.data || offset > file.bytes || file.bytes - offset < 4)
            abort();
        memcpy(&type, file.data + offset, sizeof(type));
    }
    actor_state.type = type;
    if (type == 0)
    {
        behavior.mode = 0;
        behavior.lifetime = 72;
        uint32 random = game_random.AnimatedBombOffset(256);
        actor_state.acceleration[0] = (uint32)(sint32)(sint16)random;
        random = game_random.AnimatedBombOffset(256);
        actor_state.acceleration[1] = (uint32)(sint32)(sint16)random;
        actor_state.acceleration[2] = 0xfffffff6;
        actor_state.variant = AnimatedBombState::Bomb;
    }
    else if (type == 1)
    {
        behavior.mode = 7;
        behavior.lifetime = 1;
        actor_state.variant = AnimatedBombState::Particle;
    }
    else if (type == 2)
    {
        behavior.mode = 72;
        behavior.lifetime = 8;
        actor_state.variant = AnimatedBombState::Fragment;
    }
}

uint32 GameRandom::AnimatedBombOffset(uint32 bound)
{
    FUNCTION_MARKER(0x000001e4, "G3L_75");
    sint32 range = (sint16)bound;
    if (range <= 0)
        return 0;
    sint32 random = (sint32)Next();
    uint32 value = (uint32)(random % (range * 2)) - bound;
    return (uint32)(sint32)(sint16)value;
}

void ObjectSlot::AnimatedBombBurst(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000244, "G3L_75");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = level_res.FindByName((const uint8 *)"anibrst_");
    ObjectRenderState &actor = this->state.render;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + 120);
    if (resource != 0)
    {
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(model).FirstTextureTrack();
        uint32 tex_frame_count = track.frames;
        uint32 frame_duration = track.duration;
        uint32 track_duration = tex_frame_count * frame_duration;
        uint32 count = (uint32)(sint32)(sint16)track_duration;
        game_progress.effect_pool.SpawnPair(actor.pose.pos.component, model, count);
    }
    z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z - 120);
    this->StartDestruction(0, 0, frame);
}

void ObjectSlot::AnimatedBombUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002e4, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AnimatedBombState &state = behavior.bomb;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x18;
    uint32 mode = behavior.mode;
    if (mode == 0)
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 vx = (uint16)state.velocity[0];
        uint32 vel_z = state.velocity[2];
        uint32 vy = (uint16)state.velocity[1];
        uint32 vz = (uint16)state.velocity[2];
        actor.pose.pos.xyz.x = (sint16)(x + vx);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(y + vy);
        uint32 rx = (uint16)actor.pose.angles.euler.x;
        uint32 vrx = (uint16)state.acceleration[0];
        actor.pose.pos.xyz.z = (sint16)(z + vz);
        uint32 ry = (uint16)actor.pose.angles.euler.y;
        uint32 vry = (uint16)state.acceleration[1];
        actor.pose.angles.euler.x = (sint16)(rx + vrx);
        actor.pose.angles.euler.y = (sint16)(ry + vry);
        if ((sint32)vel_z >= -399)
            vel_z += state.acceleration[2];
        uint32 lifetime = behavior.lifetime;
        state.velocity[2] = vel_z;
        if ((sint32)lifetime > 0)
            behavior.lifetime = lifetime - 1;
        else
            AnimatedBombBurst(frame);
    }
    else if (mode == 1)
    {
        uint32 lifetime = behavior.lifetime;
        if ((sint32)lifetime > 0)
            behavior.lifetime = lifetime - 1;
        else
        {
            behavior.mode = 2;
            behavior.lifetime = 20;
        }
    }
    else if (mode == 2)
    {
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 low_lifetime = (uint16)behavior.lifetime;
        uint32 lifetime = behavior.lifetime;
        z += 20 - low_lifetime;
        uint32 cur_lifetime = behavior.lifetime;
        actor.pose.pos.xyz.z = (sint16)z;
        uint32 rotation = (20 - cur_lifetime) * 40;
        actor.pose.angles.euler.z = (sint16)((uint16)actor.pose.angles.euler.z + rotation);
        if ((sint32)lifetime > 0)
            behavior.lifetime = lifetime - 1;
        else
            AnimatedBombBurst(frame);
    }
}

void ObjectSlot::AnimatedBombCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000440, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AnimatedBombState &state = behavior.bomb;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    ContactParticipant other = event_packet.other;
    if (other.Matches(player))
    {
        AnimatedBombBurst(frame);
        player = &player_lifecycle.default_slot;
        const DamagePacket packet = {
            1, {0, 0, 0},
             0, 0
        };
        ObjectEventHandler target = player->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(player, game, 8, StateEventPayload(packet, event_packet), frame);
        return;
    }
    if ((sint32)event_packet.other_kind != 3 || behavior.mode != 0)
        return;
    uint32 vel_z = state.velocity[2];
    if (vel_z + 24 < 49)
    {
        sint32 rx = actor.pose.angles.euler.x;
        behavior.mode = 1;
        state.velocity[0] = 0;
        state.velocity[1] = 0;
        state.velocity[2] = 0;
        state.acceleration[0] = 0;
        state.acceleration[1] = 0;
        state.acceleration[2] = 0;
        state.mag = 0;
        behavior.lifetime = 12;
        sint32 ry = actor.pose.angles.euler.y;
        actor.pose.angles.euler.x = (sint16)((uint32)(rx % 4096));
        actor.pose.angles.euler.y = (sint16)((uint32)(ry % 4096));
        return;
    }
    uint32 mag = state.mag;
    uint32 half = (uint32)((sint32)(mag + (mag >> 31)) >> 1);
    sint32 random = (sint32)game_random.Next();
    uint32 angle = (uint32)(random % 4096);
    uint32 product = half * FixedCosine(angle);
    if ((sint32)product < 0)
        product += 0xfff;
    state.velocity[0] = (uint32)((sint32)product >> 12);
    product = half * FixedSine(angle);
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 bound = (uint32)((sint32)(half << 19) >> 16);
    vel_z = state.velocity[2];
    state.velocity[1] = (uint32)((sint32)product >> 12);
    uint32 vertical_half = (uint32)((sint32)(vel_z + (vel_z >> 31)) >> 1);
    state.velocity[2] = 0 - vertical_half;
    uint32 spin = game_random.AnimatedBombOffset(bound);
    state.acceleration[0] = (uint32)(sint32)(sint16)spin;
    spin = game_random.AnimatedBombOffset(bound);
    state.acceleration[1] = (uint32)(sint32)(sint16)spin;
    state.mag = half;
}

void ObjectSlot::AnimatedBombDamage(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000640, "G3L_75");
    uint32 frame = guest_stack - 0x18;
    AnimatedBombBurst(frame);
}

void ObjectSlot::AnimatedBombParticleUpdate()
{
    FUNCTION_MARKER(0x00000660, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AnimatedBombState &state = behavior.bomb;
    ObjectRenderState &actor = this->state.render;
    uint32 mode = behavior.mode;
    uint32 scale_step = (sint32)mode > 0 ? 256 : 1024;
    if ((sint32)mode > 0)
    {
        behavior.mode = mode - 1;
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 vx = (uint16)state.velocity[0];
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 vy = (uint16)state.velocity[1];
        actor.pose.pos.xyz.x = (sint16)(x + vx);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 vz = (uint16)state.velocity[2];
        actor.pose.pos.xyz.y = (sint16)(y + vy);
        uint32 sx = (uint16)actor.pose.scale.xyz.x;
        actor.pose.pos.xyz.z = (sint16)(z + vz);
        uint32 sy = (uint16)actor.pose.scale.xyz.y;
        actor.pose.scale.xyz.x = (sint16)(sx + scale_step);
        uint32 sz = (uint16)actor.pose.scale.xyz.z;
        actor.pose.scale.xyz.y = (sint16)(sy + scale_step);
        actor.pose.scale.xyz.z = (sint16)(sz + scale_step);
    }
    else
    {
        uint32 lifetime = behavior.lifetime;
        if ((sint32)lifetime > 0)
            behavior.lifetime = lifetime - 1;
        else
            this->RequestRemoval();
    }
}

void ObjectSlot::AnimatedBombParticleCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000071c, "G3L_75");
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    ContactParticipant other = event_packet.other;
    if (!other.Matches(player))
        return;
    const DamagePacket packet = {
        1, {0, 0, 0},
         7, 0
    };
    ObjectSlot &other_recipient = player_lifecycle.default_slot;
    ObjectEventHandler target = other_recipient.state.render.event_handler;
    if (!target.Empty())
        target.Invoke(&other_recipient, game, 8, StateEventPayload(packet, event_packet), frame);
}

void ObjectSlot::AnimatedBombFragmentUpdate()
{
    FUNCTION_MARKER(0x0000077c, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AnimatedBombState &state = behavior.bomb;
    ObjectRenderState &actor = this->state.render;
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    uint32 mode = behavior.mode;
    if ((sint32)mode > 0)
    {
        uint32 next = mode - 1;
        behavior.mode = next;
        if (next == 0)
        {
            this->RequestRemoval();
            return;
        }
        uint32 vx = state.velocity[0];
        uint32 ax = state.acceleration[0];
        uint32 vy = state.velocity[1];
        uint32 ay = state.acceleration[1];
        state.velocity[0] = vx + ax;
        uint32 vz = state.velocity[2];
        uint32 az = state.acceleration[2];
        state.velocity[1] = vy + ay;
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        vx = (uint16)state.velocity[0];
        state.velocity[2] = vz + az;
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        vy = (uint16)state.velocity[1];
        actor.pose.pos.xyz.x = (sint16)(x + vx);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        vz = (uint16)state.velocity[2];
        actor.pose.pos.xyz.y = (sint16)(y + vy);
        actor.pose.pos.xyz.z = (sint16)(z + vz);
    }
    else
    {
        uint32 next = behavior.lifetime - 1;
        behavior.lifetime = next;
        if (next == 0)
        {
            this->RequestRemoval();
            return;
        }
        uint32 x = (uint16)actor.pose.scale.xyz.x;
        uint32 z = (uint16)actor.pose.scale.xyz.z;
        actor.pose.scale.xyz.x = (sint16)(x + 1024);
        uint32 y = (uint16)actor.pose.scale.xyz.y;
        actor.pose.scale.xyz.z = (sint16)(z + 1024);
        actor.pose.scale.xyz.y = (sint16)(y + 1024);
    }
}

void ObjectSlot::AnimatedBombFragmentCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000864, "G3L_75");
    MaskedBehavior &behavior = this->state.behavior.masked;
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    ContactParticipant other = event_packet.other;
    if (other.Matches(player))
    {
        const DamagePacket packet = {
            1, {0, 0, 0},
             7, 0
        };
        ObjectSlot &other_recipient = player_lifecycle.default_slot;
        ObjectEventHandler target = other_recipient.state.render.event_handler;
        if (!target.Empty())
            target.Invoke(&other_recipient, game, 8, StateEventPayload(packet, event_packet), frame);
    }
    if ((sint32)behavior.mode > 0)
        behavior.mode = 0;
}
