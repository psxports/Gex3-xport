#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 SpitProjectileState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_44");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).GexSpitInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).GexSpitUpdate(frame);
            return 1;
        case 3:
        {
            uint32 resource = ObjectSlot::Checked(event_slot).state.render.resource;
            if (resource == named_res.Get(ResourceGxspiti))
                ObjectSlot::Checked(event_slot).GexSpitIceCollide(game, frame);
            else if (resource == named_res.Get(ResourceGxspitf))
                ObjectSlot::Checked(event_slot).GexSpitFireCollide(game, frame);
            else
                ObjectSlot::Checked(event_slot).GexSpitDefaultCollide(game, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectSlot::GexSpitInitialize()
{
    FUNCTION_MARKER(0x000000d0, "G3L_44");
    this->state.behavior.spit_projectile.impact_timer = 0;
}

void ObjectSlot::GexSpitTrail()
{
    FUNCTION_MARKER(0x000000d8, "G3L_44");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = named_res.Get(ResourcePuffa);
    if (resource == 0)
        return;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    EffectTransform *storage = game_progress.effect_pool.AllocateTransform();
    if (model == 0 || storage == 0)
        return;
    SVECTOR position;
    position.vx = actor.pose.pos.xyz.x;
    position.vy = actor.pose.pos.xyz.y;
    position.vz = actor.pose.pos.xyz.z;
    const uint16 stationary[3] = {0, 0, 0};
    sint32 random = (sint32)game_random.Next();
    uint32 count = (uint32)(sint32)(sint16)(random % 4 + 8);
    EffectState *effect = game_progress.effect_pool.SpawnPairWithTransform(position, model, count, storage);
    if (effect != 0)
    {
        EffectPool::SetPairMotion(effect, stationary, stationary);
        EffectPool::ScalePair(effect, 0x1408, 0x1408, 0);
    }
}

void ObjectSlot::GexSpitUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000230, "G3L_44");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = this->state.render;
    actor.tex_time = (sint16)((uint16)actor.tex_time + 1);
    SpitProjectileState &shot = this->state.behavior.spit_projectile;
    uint32 lifetime = shot.lifetime;
    if (lifetime != 0)
    {
        if ((lifetime & 3) == 0)
            this->GexSpitTrail();
        lifetime = shot.lifetime;
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 vx = (uint16)shot.velocity[0];
        uint32 vz = (uint16)shot.velocity[2];
        shot.lifetime = lifetime - 1;
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 vy = (uint16)shot.velocity[1];
        actor.pose.pos.xyz.x = (sint16)(x + vx);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(y + vy);
        actor.pose.pos.xyz.z = (sint16)(z + vz);
    }
    else
    {
        uint32 counter = shot.impact_timer - 1;
        shot.impact_timer = counter;
        if (counter == 0xffffffff)
            this->StartDestruction(0, 0, frame);
    }
}

void ObjectSlot::GexSpitDefaultCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002ec, "G3L_44");
    uint32 frame = guest_stack - 0x50;
    ContactPacket &event_packet = this->contact.Current();
    SpitProjectileState &shot = this->state.behavior.spit_projectile;
    uint32 lifetime = shot.lifetime;
    ContactParticipant other = event_packet.other;
    if (lifetime == 0)
        return;
    if (!other.Empty())
    {
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 type = classes.other;
        if (type != 9 && type - 3 >= 3)
            return;
        const DamagePacket damage_packet = {
            1, {0, 0, 0},
             0, 0
        };
        ObjectSlot &other_recipient = other.RequireSlot();
        uint32 desc = other_recipient.state.render.resource;
        if ((level_res.ModelResource(desc).render_flags & 0x200) != 0)
            other_recipient.RunEventScript(0x200, frame);
        ObjectEventHandler target = other_recipient.state.render.event_handler;
        if (!target.Empty())
            target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
    }
    shot.impact_timer = 16;
    shot.lifetime = 0;
    ObjectRenderState &actor = this->state.render;
    actor.model_idx = 1;
    actor.tex_time = 0;
}

void ObjectSlot::GexSpitIceCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000400, "G3L_44");
    uint32 frame = guest_stack - 0x50;
    ContactPacket &event_packet = this->contact.Current();
    SpitProjectileState &shot = this->state.behavior.spit_projectile;
    uint32 lifetime = shot.lifetime;
    ContactParticipant other = event_packet.other;
    if (lifetime == 0)
        return;
    if (!other.Empty())
    {
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 type = classes.other;
        if (type != 9 && type - 3 >= 3)
            return;
        const DamagePacket damage_packet = {
            1, {0, 0, 0},
             0, 0
        };
        ObjectSlot &other_recipient = other.RequireSlot();
        uint32 desc = other_recipient.state.render.resource;
        if ((level_res.ModelResource(desc).render_flags & 0x200) != 0)
            other_recipient.RunEventScript(0x200, frame);
        ObjectEventHandler target = other_recipient.state.render.event_handler;
        uint32 result = 0;
        if (!target.Empty())
            result = target.Invoke(&other_recipient, game, 2013, StateEventPayload(damage_packet, event_packet), frame);
        if (target.Empty() || result == 0)
        {
            desc = other_recipient.state.render.resource;
            if ((level_res.ModelResource(desc).render_flags & 1) != 0)
                other_recipient.SpawnIceCube(0, frame);
            else
            {
                target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
            }
        }
    }
    shot.impact_timer = 16;
    shot.lifetime = 0;
    ObjectRenderState &actor = this->state.render;
    actor.model_idx = 1;
    actor.tex_time = 0;
}

void ObjectSlot::GexSpitFireCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000564, "G3L_44");
    uint32 frame = guest_stack - 0x50;
    ContactPacket &event_packet = this->contact.Current();
    SpitProjectileState &shot = this->state.behavior.spit_projectile;
    uint32 lifetime = shot.lifetime;
    ContactParticipant other = event_packet.other;
    if (lifetime == 0)
        return;
    ObjectSlot *recipient = other.Empty() ? 0 : &other.RequireSlot();
    if (recipient && !recipient->state.render.event_handler.Empty())
    {
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 type = classes.other;
        if (type != 9 && type - 3 >= 3)
            return;
        const DamagePacket damage_packet = {
            0x7fff, {0, 0, 0},
             0, 0
        };
        collectibles.Scatter(*recipient, 0x7fff, frame);
        uint32 desc = recipient->state.render.resource;
        if ((level_res.ModelResource(desc).render_flags & 0x200) != 0)
            recipient->RunEventScript(0x200, frame);
        ObjectEventHandler target = recipient->state.render.event_handler;
        uint32 result = 0;
        if (!target.Empty())
            result = target.Invoke(recipient, game, 2012, StateEventPayload(damage_packet, event_packet), frame);
        if (target.Empty() || result == 0)
        {
            desc = recipient->state.render.resource;
            if ((level_res.ModelResource(desc).render_flags & 1) != 0)
                recipient->SpawnFireCover(frame);
            else
            {
                target = recipient->state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
            }
        }
    }
    shot.impact_timer = 16;
    shot.lifetime = 0;
    ObjectRenderState &actor = this->state.render;
    actor.model_idx = 1;
    actor.tex_time = 0;
}
