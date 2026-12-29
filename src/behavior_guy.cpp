#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

uint32 GuyState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_29");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).GuyInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).GuyUpdate(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).GuyCollide(game, frame);
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).GuyDamage(frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::GuyInitialize()
{
    FUNCTION_MARKER(0x000000a0, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectRenderState &actor = this->state.render;
    const GuySettings *commands = GuySettings::FromLevel(actor.custom_data);
    actor_state.flags = (uint16)(0);
    actor_state.timer = (sint16)(0);
    actor_state.cycles = (sint16)(0xffff);
    actor_state.next_mode = (sint16)(0xffff);
    actor_state.queued_mode = (sint16)(0xffff);
    actor_state.phase = (sint16)(0);
    actor_state.variant = (sint16)(commands != 0 ? (uint16)commands->variant : 0);
    actor_state.stationary = (sint16)(commands != 0 ? (uint16)commands->stationary : 0);
    actor_state.health = (sint16)(commands != 0 ? (uint16)commands->health : 3);
    actor_state.selector = (sint16)(commands != 0 ? (uint16)commands->selector : 0);
    actor_state.bounds.lower.xyz.x = (sint16)(commands != 0 ? (uint16)commands->bounds.lower.xyz.x : (uint16)actor.pose.pos.xyz.x - 1600);
    actor_state.bounds.upper.xyz.x = (sint16)(commands != 0 ? (uint16)commands->bounds.upper.xyz.x : (uint16)actor.pose.pos.xyz.x + 1600);
    actor_state.bounds.lower.xyz.y = (sint16)(commands != 0 ? (uint16)commands->bounds.lower.xyz.y : (uint16)actor.pose.pos.xyz.y - 1600);
    actor_state.bounds.upper.xyz.y = (sint16)(commands != 0 ? (uint16)commands->bounds.upper.xyz.y : (uint16)actor.pose.pos.xyz.y + 1600);
    actor_state.bounds.lower.xyz.z = (sint16)(commands != 0 ? (uint16)commands->bounds.lower.xyz.z : (uint16)actor.pose.pos.xyz.z);
    actor_state.bounds.upper.xyz.z = (sint16)(commands != 0 ? (uint16)commands->bounds.upper.xyz.z : (uint16)actor.pose.pos.xyz.z + 800);
    actor_state.effect_res = 0;
    actor_state.tornado = 0;
    LevelPlacement *attachment = actor.placement;
    uint32 index = attachment != 0 && attachment->grp != 0 ? this->FindAttachmentIndex() : 0xffffffff;
    actor_state.attachment_index = (sint32)index;
    if (commands != 0)
    {
        sint32 health = actor_state.health;
        uint32 bits = (uint16)actor_state.health;
        actor_state.health = (sint16)(health <= 0 ? 1 : bits);
    }
    if (actor.parent != 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"tornado_");
        uint32 desc = actor.resource;
        if (resource == desc)
        {
            ObjectSlot *parent = actor.parent;
            actor_state.bounds = ObjectSlot::Checked(parent).state.behavior.masked.guy.bounds;
            actor_state.variant = (sint16)(2);
            actor_state.health = (sint16)(1);
            actor_state.selector = (sint16)(0);
            this->GuySetMode(2, 0);
        }
        else
        {
            actor_state.variant = (sint16)(1);
            actor_state.health = (sint16)(1);
            actor_state.effect_res = resource;
            this->GuySetMode(0, 0);
            uint32 flags = actor.flags;
            uint32 z = (uint16)actor.pose.pos.xyz.z;
            actor.flags = flags | 0x400;
            actor.prev_pose.pos.xyz.z = (sint16)z;
        }
    }
    else
    {
        actor_state.effect_res = level_res.FindByName((const uint8 *)"fxa_____");
        this->GuySetMode(0, 1);
    }
}

static const GuyAnimation guy_anims[3][5][4] = {
    {
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {2, 34, 0, 1}, {2, 0, 0, 0}},
     {{3, 0, 0, 0}, {-1, 0, 0, 0}, {4, 0, 0, 0}, {1, 0, 0, 0}},
     {{5, 0, 0, 2}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{8, 0, 0, 2}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{6, 0, 0, 2}, {7, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
    {
     {{1, 0, 0, 2}, {-1, 0, 0, 0}, {0, 0, 0, 0}, {-1, 0, 0, 0}},
     {{3, 0, 0, 2}, {-1, 0, 0, 0}, {2, 0, 0, 0}, {4, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {6, 0, 0, 0}, {7, 0, 0, 0}},
     {{1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {1, 0, 0, 0}},
     {{6, 6, 0, 0}, {-1, 0, 0, 0}, {6, 0, 5, 0}, {-1, 0, 0, 0}},
     },
    {
     {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {1, 0, 0, 0}},
     {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
};

GuyAnimation GuyAnimation::Lookup(uint32 variant, uint32 mode, uint32 phase)
{
    FUNCTION_MARKER(0x00000344, "G3L_29");
    if (variant >= 3 || mode >= 5 || phase >= 4)
        abort();
    return guy_anims[variant][mode][phase];
}

void ObjectSlot::GuySetMode(uint32 mode, uint32 force)
{
    FUNCTION_MARKER(0x0000036c, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    GuyAnimation entering = GuyAnimation::Lookup((uint32)actor_state.variant, mode, 2);
    GuyAnimation row = GuyAnimation::Lookup((uint32)actor_state.variant, mode, 0);
    if (entering.animation >= 0 && force == 0)
        row = entering;
    uint32 phase = entering.animation >= 0 && force == 0 ? 2 : 0;
    actor_state.phase = (sint16)(phase);
    uint32 previous = (uint16)actor_state.queued_mode;
    uint32 flags = (uint16)actor_state.flags;
    actor_state.queued_mode = (sint16)(0xffff);
    actor_state.cycles = (sint16)(0xffff);
    actor_state.next_mode = (sint16)(previous);
    if ((flags & 1) != 0 && actor_state.phase == 0)
    {
        uint32 variant = (uint32)actor_state.variant;
        actor_state.flags = (uint16)(flags & 0xfffe);
        row = GuyAnimation::Lookup(variant, mode, 1);
        if (row.animation >= 0)
            actor_state.phase = (sint16)(1);
        else
            row = GuyAnimation::Lookup((uint32)actor_state.variant, mode, 0);
    }
    behavior.mode = mode;
    ObjectRenderState &actor = this->state.render;
    actor.pose.animation = (uint16)row.animation;
    actor.pose.frame = row.first_frame;
}

void ObjectSlot::GuyDestroy(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004a0, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    if (actor_state.variant == 0)
    {
        sint32 index = (sint32)actor_state.attachment_index;
        if (index >= 0)
        {
            uint32 sum = (uint32)index + 1;
            uint32 adjusted = sum + (sum >> 31);
            uint32 remainder = sum - ((uint32)((sint32)adjusted >> 1) << 1);
            ObjectSlot *other = this->FindAttachedObject((sint32)remainder);
            ObjectEventHandler target = other ? other->state.render.event_handler : ObjectEventHandler::None();
            if (!target.Empty())
            {
                target.Invoke(other, &game_progress, 8, 0, frame);
            }
        }
    }
    ObjectRenderState &actor = this->state.render;
    actor.flags = actor.flags & 0xfffffbff;
    uint32 selector = (uint32)actor_state.selector;
    this->StartDestruction(selector, 0, frame);
    LevelPlacement *attachment = actor.placement;
    if (attachment != 0)
        LevelPlacement::Checked(attachment).flags |= 0x10;
}

void ObjectSlot::GuyAnimate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000568, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x28;
    uint32 variant = (uint32)actor_state.variant;
    uint32 mode = behavior.mode;
    uint32 phase = (uint32)actor_state.phase;
    GuyAnimation row = GuyAnimation::Lookup(variant, mode, phase);
    sint32 limit = row.limit;
    bool changed = false;
    bool finished;
    if (limit <= 0)
    {
        uint32 desc = this->state.render.resource;
        limit = level_res.Resource(desc)->LevelAnimationFrames(row.animation) - 1;
    }
    uint32 flags = row.flags;
    uint32 bits = (uint16)this->state.render.pose.frame;
    if ((flags & 1) != 0)
    {
        --bits;
        finished = (bits & 0xffff) == 0;
    }
    else
    {
        ++bits;
        finished = (sint16)bits >= limit;
    }
    this->state.render.pose.frame = (sint16)bits;
    uint32 desc = this->state.render.resource;
    if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
        this->state.render.PlayAnimationSounds();
    if (finished && ((uint16)actor_state.flags & 2) != 0)
    {
        this->GuyDestroy(frame);
        return;
    }
    sint32 remaining = actor_state.cycles;
    uint32 remaining_bits = (uint16)actor_state.cycles;
    if (remaining > 0 && finished && actor_state.phase == 0)
        actor_state.cycles = (sint16)(remaining_bits - 1);
    phase = (uint32)actor_state.phase;
    switch (phase)
    {
        case 0:
            if (actor_state.next_mode >= 0 && actor_state.cycles <= 0)
            {
                if ((row.flags & 2) != 0 && !finished)
                    goto finish;
                variant = (uint32)actor_state.variant;
                mode = behavior.mode;
                row = GuyAnimation::Lookup(variant, mode, 3);
                if (row.animation < 0)
                    goto change_state;
                actor_state.phase = (sint16)(3);
                goto apply_row;
            }
            if (!finished)
                goto finish;
            flags = (uint16)actor_state.flags;
            if ((flags & 1) == 0)
                goto apply_row;
            variant = (uint32)actor_state.variant;
            actor_state.flags = (uint16)(flags & 0xfffe);
            mode = behavior.mode;
            row = GuyAnimation::Lookup(variant, mode, 1);
            if (row.animation >= 0)
                actor_state.phase = (sint16)(1);
            else
            {
                variant = (uint32)actor_state.variant;
                mode = behavior.mode;
                row = GuyAnimation::Lookup(variant, mode, 0);
            }
            goto apply_row;
        case 1:
        case 2:
            if (!finished)
                goto finish;
            flags = (uint16)actor_state.flags;
            actor_state.phase = (sint16)(0);
            if ((flags & 1) != 0)
            {
                variant = (uint32)actor_state.variant;
                actor_state.flags = (uint16)(flags & 0xfffe);
                mode = behavior.mode;
                GuyAnimation candidate = GuyAnimation::Lookup(variant, mode, 1);
                if (candidate.animation >= 0)
                    actor_state.phase = (sint16)(1);
            }
            variant = (uint32)actor_state.variant;
            mode = behavior.mode;
            phase = (uint32)actor_state.phase;
            row = GuyAnimation::Lookup(variant, mode, phase);
            goto apply_row;
        case 3:
            if (finished)
                goto change_state;
            goto finish;
        default:
            goto finish;
    }
apply_row:
    this->state.render.pose.animation = (uint16)row.animation;
    this->state.render.pose.frame = row.first_frame;
    goto finish;
change_state:
    changed = true;
    this->GuySetMode((uint32)actor_state.next_mode, 0);
finish:
    if (changed && actor_state.variant == 1 && behavior.mode == 0)
    {
        row = GuyAnimation::Lookup(1, 0, 0);
        this->state.render.pose.animation = (uint16)row.animation;
        this->state.render.pose.frame = row.first_frame;
        actor_state.phase = (sint16)(0);
    }
}

void ObjectSlot::GuyIdle()
{
    FUNCTION_MARKER(0x000008b0, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    if (actor_state.phase == 2)
    {
        LevelPlacement &attachment = LevelPlacement::Checked(this->state.render.placement);
        this->GuyTurn((uint32)(sint16)attachment.rotation[2], 128);
    }
    if (this->GuyContains(player_lifecycle.default_slot.state.render.pose.pos.component) != 0)
    {
        if (actor_state.stationary != 0)
            actor_state.next_mode = (sint16)(2);
        else
        {
            actor_state.next_mode = (sint16)(1);
            actor_state.queued_mode = (sint16)(2);
        }
    }
}

void ObjectSlot::GuyApproach()
{
    FUNCTION_MARKER(0x00000944, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *attachment = actor.placement;
    sint16 goal[3];
    memcpy(goal, LevelPlacement::Checked(attachment).position, sizeof(goal));
    if (actor_state.next_mode == 2)
    {
        memcpy(goal, player_lifecycle.default_slot.state.render.pose.pos.component, sizeof(goal));
    }
    sint32 next = actor_state.next_mode;
    if (next == 0)
    {
        if (actor_state.phase == 3)
        {
            attachment = actor.placement;
            this->GuyTurn((uint32)(sint16)LevelPlacement::Checked(attachment).rotation[2], 96);
        }
    }
    else
    {
        this->state.render.pose.SteerToward(128, 24, goal, 256);
        if (actor_state.next_mode == -1 && this->GuyNear(goal, 256) != 0)
            actor_state.next_mode = (sint16)(0);
    }
}

void ObjectSlot::GuySpawnProjectile(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a58, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    sint32 heading = this->state.render.pose.angles.euler.z;
    sint32 sum = heading + 0xc00;
    sint32 adjusted = sum >= 0 ? sum : heading + 0x1bff;
    uint32 wrapped = (uint32)sum - ((uint32)(adjusted >> 12) << 12);
    uint32 resource = actor_state.effect_res;
    if (resource == 0)
        return;
    ObjectSlot *shot = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (shot == 0)
        return;
    uint32 angle = (uint32)(sint16)wrapped;
    shot->state.render.placement = 0;
    ObjectPose &spawned = shot->state.render.pose;
    spawned.scale.xyz.x = (sint16)(0x1000);
    spawned.scale.xyz.y = (sint16)(0x1000);
    spawned.scale.xyz.z = (sint16)(0x1000);
    sint32 product = (sint32)(FixedCosine(angle) * 900);
    sint32 offset = product / 4096;
    spawned.pos.xyz.x = (sint16)((uint16)spawned.pos.xyz.x + (uint32)offset);
    product = (sint32)(FixedSine(angle) * 900);
    offset = product / 4096;
    uint32 y = (uint16)spawned.pos.xyz.y;
    uint32 z = (uint16)spawned.pos.xyz.z;
    spawned.pos.xyz.y = (sint16)(y + (uint32)offset);
    spawned.pos.xyz.z = (sint16)(z + 200);
    product = (sint32)(FixedCosine(angle) * 80);
    AnimatedBombState &bomb = shot->state.behavior.masked.bomb;
    bomb.velocity[0] = (uint32)(product / 4096);
    product = (sint32)(FixedSine(angle) * 80);
    bomb.velocity[1] = (uint32)(product / 4096);
    bomb.velocity[2] = 5;
    product = (sint32)(FixedCosine(angle) * 5);
    bomb.acceleration[0] = (uint32)(product / 4096);
    product = (sint32)(FixedSine(angle) * 5);
    bomb.acceleration[1] = (uint32)(product / 4096);
    bomb.acceleration[2] = 0;
}

void ObjectSlot::GuyRanged(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000be0, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 angle = this->GuyAngleTo(player->state.render.pose.pos.component);
    this->GuyTurn((uint32)(sint16)angle, 64);
    if (actor_state.phase == 0 && this->state.render.pose.frame == 8)
        this->GuySpawnProjectile(frame);
    player = &player_lifecycle.default_slot;
    if (this->GuyContains(player->state.render.pose.pos.component) == 0)
        actor_state.next_mode = (sint16)(actor_state.stationary != 0 ? 0 : 1);
    else
    {
        player = &player_lifecycle.default_slot;
        actor_state.next_mode = (sint16)((sint32)this->GuyDistance(player->state.render.pose.pos.component) <= 0xc5c10 ? 3 : 2);
    }
}

void ObjectSlot::GuyMelee()
{
    FUNCTION_MARKER(0x00000cbc, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 angle = this->GuyAngleTo(player->state.render.pose.pos.component);
    this->GuyTurn((uint32)(sint16)angle, 128);
    player = &player_lifecycle.default_slot;
    actor_state.next_mode = (sint16)((sint32)this->GuyDistance(player->state.render.pose.pos.component) <= 0xc5c10 ? 3 : 2);
}

void ObjectSlot::GuyPlayerContact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000d40, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    uint32 frame = guest_stack - 0x28;
    uint32 mode = behavior.mode;
    if (mode != 3)
        return;
    ContactClasses classes;
    ContactPacket &event_packet = this->contact.Current();
    event_packet.Classify(classes);
    uint32 recipient_class = classes.recipient;
    if (recipient_class - 6 >= 4)
        return;
    uint32 other_class = classes.other;
    if (other_class == 9 || other_class - 3 < 3)
    {
        ContactParticipant other = event_packet.other;
        ObjectSlot *player = &player_lifecycle.default_slot;
        if (other.Matches(player))
            player_lifecycle.ReceiveHit(this, game, frame);
    }
}

void ObjectSlot::GuyHurt()
{
    FUNCTION_MARKER(0x00000de8, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 mode = behavior.mode;
    ObjectRenderState &actor = this->state.render;
    GuySettings *commands = GuySettings::FromLevel(actor.custom_data);
    if (mode == 4)
        return;
    actor_state.health = (sint16)((uint16)actor_state.health - 1);
    if (commands != 0)
        commands->health = (sint16)((uint16)commands->health - 1);
    if (actor_state.health <= 0)
    {
        actor.flags = actor.flags | 0x400;
        actor_state.flags = (uint16)((uint16)actor_state.flags | 3);
        if (commands != 0)
            commands->health = 0;
    }
    actor_state.next_mode = (sint16)(4);
    actor_state.queued_mode = (sint16)(2);
    this->GuySetMode((uint32)actor_state.next_mode, 0);
}

void ObjectSlot::GuyChase()
{
    FUNCTION_MARKER(0x00000e8c, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectRenderState &actor = this->state.render;
    sint32 angle = (sint16)this->GuyAngleTo(player_lifecycle.default_slot.state.render.pose.pos.component);
    this->GuyTurn((uint32)angle, 128);
    sint32 sum = angle + 0xc00;
    if (actor_state.phase == 0)
    {
        sint32 adjusted = sum >= 0 ? sum : angle + 0x1bff;
        angle = (sint16)((uint32)sum - ((uint32)(adjusted >> 12) << 12));
        sint32 product = (sint32)(FixedCosine((uint32)angle) * 70);
        actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + (uint32)(product / 4096));
        product = (sint32)(FixedSine((uint32)angle) * 70);
        actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y + (uint32)(product / 4096));
    }
}

void ObjectSlot::GuyEndTornado()
{
    FUNCTION_MARKER(0x00000f70, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    GuyAnimation row = GuyAnimation::Lookup(2, 2, 3);
    ObjectRenderState &actor = this->state.render;
    actor.pose.animation = (uint16)row.animation;
    actor.pose.frame = row.first_frame;
    actor_state.phase = (sint16)(3);
    actor.flags = actor.flags | 0x1400;
    actor_state.flags = (uint16)((uint16)actor_state.flags | 2);
}

void ObjectSlot::GuyTornadoContact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000fec, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x30;
    sint32 phase = actor_state.phase;
    if (phase != 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = this->state.render;
    sint32 object_x = actor.pose.pos.xyz.x;
    sint32 player_x = player->state.render.pose.pos.xyz.x;
    sint32 x_offset = (player_x - object_x) / 4;
    uint32 vel_x = player->state.behavior.player.velocity[0];
    sint32 player_y = player->state.render.pose.pos.xyz.y;
    player->state.behavior.player.velocity[0] = vel_x + (uint32)x_offset;
    sint32 object_y = actor.pose.pos.xyz.y;
    uint32 vel_y = player->state.behavior.player.velocity[1];
    player->state.behavior.player.velocity[1] = vel_y + (uint32)((player_y - object_y) / 4);
    const DamagePacket packet = {
        1, {0, 0, 0},
         0, 0
    };
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot &other_recipient = other.RequireSlot();
    ObjectEventHandler target = other_recipient.state.render.event_handler;
    if (!target.Empty())
        target.Invoke(&other_recipient, game, 8, StateEventPayload(packet, event_packet), frame);
}

void ObjectSlot::GuyWanderTornado()
{
    FUNCTION_MARKER(0x000010a8, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectRenderState &actor = this->state.render;
    sint32 timer = actor_state.timer;
    uint32 timer_bits = (uint16)actor_state.timer;
    if (timer != 0)
        actor_state.timer = (sint16)(timer_bits - 1);
    uint32 mode = behavior.mode;
    if (mode == 0 && actor_state.phase == 2)
        return;
    if (actor_state.timer == 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        if ((sint32)this->GuyDistance(player->state.render.pose.pos.component) <= 0x77a0ff)
        {
            this->GuySetMode(2, 0);
            return;
        }
    }
    actor_state.next_mode = (sint16)(behavior.mode == 0 ? 1 : 0);
    if ((uint16)actor.pose.frame - 12u >= 9)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 angle = (sint16)this->GuyAngleTo(player->state.render.pose.pos.component);
    sint32 sum = angle + 0xc00;
    sint32 adjusted = sum >= 0 ? sum : angle + 0x1bff;
    uint32 wrapped = (uint32)sum - ((uint32)(adjusted >> 12) << 12);
    this->GuyTurn((uint32)(sint16)wrapped, 128);
    if (this->GuyNear(actor.initial_pos.component, 128) != 0)
        return;
    angle = (sint16)this->GuyAngleTo(this->state.render.initial_pos.component);
    sum = angle + 0xc00;
    adjusted = sum >= 0 ? sum : angle + 0x1bff;
    wrapped = (uint32)sum - ((uint32)(adjusted >> 12) << 12);
    angle = (sint16)wrapped;
    sint32 product = (sint32)(FixedCosine((uint32)angle) * 80);
    actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + (uint32)(product / 4096));
    product = (sint32)(FixedSine((uint32)angle) * 80);
    actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y + (uint32)(product / 4096));
}

void ObjectSlot::GuyActiveTornado(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000126c, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    if (actor_state.phase == 3)
        this->state.render.flags = this->state.render.flags & 0xffffe7ff;
    ObjectSlot *effect;
    if (actor_state.phase == 0)
    {
        this->state.render.flags = this->state.render.flags | 0x1800;
        effect = actor_state.tornado;
        if (effect != 0)
            goto follow_effect;
        effect = ObjectPool::SpawnResourceObject(this, actor_state.effect_res, frame);
        actor_state.tornado = effect;
        actor_state.timer = (sint16)(90);
    }
    effect = actor_state.tornado;
    if (effect == 0)
        return;
follow_effect:
    ObjectSlot &tornado = *effect;
    {
        ObjectPose &pose = this->state.render.pose;
        const ObjectPose &source = tornado.state.render.pose;
        memmove(pose.pos.component, source.pos.component, sizeof(pose.pos.component));
    }
    uint32 timer = (uint16)actor_state.timer;
    actor_state.timer = (sint16)(timer - 1);
    uint32 distance = this->GuyDistance(player_lifecycle.default_slot.state.render.pose.pos.component);
    if ((sint32)distance > 0x77a0ff || actor_state.timer <= 0)
    {
        tornado.GuyEndTornado();
        actor_state.next_mode = (sint16)(0);
        actor_state.tornado = 0;
        actor_state.timer = (sint16)(120);
    }
}

void ObjectSlot::GuyHurtTornado(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000138c, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    uint32 mode = behavior.mode;
    ObjectRenderState &actor = this->state.render;
    GuySettings *commands = GuySettings::FromLevel(actor.custom_data);
    if (mode == 4 || mode == 2)
        return;
    actor_state.health = (sint16)((uint16)actor_state.health - 1);
    if (commands != 0)
        commands->health = (sint16)((uint16)commands->health - 1);
    if (actor_state.health <= 0)
    {
        uint32 flags = actor.flags;
        ObjectSlot *parent = actor.parent;
        actor.flags = flags | 0x400;
        if (parent != 0)
        {
            LevelPlacement *attachment = ObjectSlot::Checked(parent).state.render.placement;
            if (attachment != 0)
            {
                LevelPlacement::Checked(attachment).flags &= 0xfffffbff;
                parent = actor.parent;
                ObjectSlot::Checked(parent).state.render.flags &= 0xfffffbff;
                parent = actor.parent;
                ObjectSlot::Checked(parent).StartDestruction(0, 0, frame);
            }
        }
        if (commands != 0)
            commands->health = 0;
    }
    actor_state.next_mode = (sint16)(4);
    this->GuySetMode(4, 0);
}

void ObjectSlot::GuyShrink(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001488, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = this->state.render;
    sint32 scale = actor.pose.scale.xyz.z;
    uint32 bits = (uint16)actor.pose.scale.xyz.z;
    if (scale >= 201)
        actor.pose.scale.xyz.z = (sint16)(bits - 200);
    else
    {
        actor.flags = actor.flags & 0xfffffbff;
        this->StartDestruction((uint32)actor_state.selector, 0, frame);
    }
}

void ObjectSlot::GuyUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000014dc, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    this->GuyAnimate(frame);
    switch (behavior.mode)
    {
        case 0:
            if (actor_state.variant == 0)
                this->GuyIdle();
            if (actor_state.variant == 1)
                this->GuyWanderTornado();
            break;
        case 1:
            if (actor_state.variant == 0)
                this->GuyApproach();
            if (actor_state.variant == 1)
                this->GuyWanderTornado();
            break;
        case 2:
        {
            if (actor_state.variant == 0)
                this->GuyRanged(frame);
            sint32 variant = actor_state.variant;
            if (variant == 1)
            {
                this->GuyActiveTornado(frame);
                variant = actor_state.variant;
            }
            if (variant == 2)
                this->GuyChase();
            break;
        }
        case 3:
            this->GuyMelee();
            break;
        case 4:
            if (actor_state.variant == 1)
                this->GuyShrink(frame);
            break;
    }
    this->GuyClampBounds();
}

uint32 ObjectSlot::GuyContains(const sint16 (&point)[3])
{
    FUNCTION_MARKER(0x00001628, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    sint32 x = point[0];
    sint32 minimum = actor_state.bounds.lower.xyz.x;
    if (minimum >= x)
        return 0;
    sint32 maximum = actor_state.bounds.upper.xyz.x;
    if (x >= maximum)
        return 0;
    sint32 y = point[1];
    minimum = actor_state.bounds.lower.xyz.y;
    if (minimum >= y)
        return 0;
    maximum = actor_state.bounds.upper.xyz.y;
    return y < maximum ? 1 : 0;
}

void ObjectSlot::GuyClampBounds()
{
    FUNCTION_MARKER(0x00001684, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    ObjectRenderState &actor = this->state.render;
    sint32 position = actor.pose.pos.xyz.x;
    sint32 boundary = actor_state.bounds.lower.xyz.x;
    uint32 bits = (uint16)actor_state.bounds.lower.xyz.x;
    if (position < boundary)
        actor.pose.pos.xyz.x = (sint16)bits;
    position = actor.pose.pos.xyz.x;
    boundary = actor_state.bounds.upper.xyz.x;
    bits = (uint16)actor_state.bounds.upper.xyz.x;
    if (boundary < position)
        actor.pose.pos.xyz.x = (sint16)bits;
    position = actor.pose.pos.xyz.y;
    boundary = actor_state.bounds.lower.xyz.y;
    bits = (uint16)actor_state.bounds.lower.xyz.y;
    if (position < boundary)
        actor.pose.pos.xyz.y = (sint16)bits;
    position = actor.pose.pos.xyz.y;
    boundary = actor_state.bounds.upper.xyz.y;
    bits = (uint16)actor_state.bounds.upper.xyz.y;
    if (boundary < position)
        actor.pose.pos.xyz.y = (sint16)bits;
    if (actor_state.variant == 1)
        actor.pose.pos.xyz.z = (sint16)((uint16)actor.prev_pose.pos.xyz.z);
}

uint32 ObjectSlot::GuyNear(const sint16 (&point)[3], uint32 radius)
{
    FUNCTION_MARKER(0x00001728, "G3L_29");
    uint32 x = (uint32)point[0];
    ObjectRenderState &actor = this->state.render;
    sint32 object_x = actor.pose.pos.xyz.x;
    if ((sint32)(x - radius) >= object_x)
        return 0;
    if (object_x >= (sint32)(x + radius))
        return 0;
    uint32 y = (uint32)point[1];
    sint32 object_y = actor.pose.pos.xyz.y;
    if ((sint32)(y - radius) >= object_y)
        return 0;
    return object_y < (sint32)(y + radius) ? 1 : 0;
}

void ObjectSlot::GuyTurn(uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x00001774, "G3L_29");
    ObjectRenderState &actor = this->state.render;
    sint32 current = actor.pose.angles.euler.z;
    sint32 destination = (sint16)target;
    if (destination < current && current - destination > 2048)
        target += 0x1000;
    else
    {
        current = actor.pose.angles.euler.z;
        destination = (sint16)target;
        if (current < destination && destination - current > 2048)
            target -= 0x1000;
    }
    sint32 signed_step = (sint16)step;
    destination = (sint16)target;
    current = actor.pose.angles.euler.z;
    uint32 cur_bits = (uint16)actor.pose.angles.euler.z;
    if (current + signed_step < destination)
        actor.pose.angles.euler.z = (sint16)(cur_bits + step);
    else if (destination < current - signed_step)
        actor.pose.angles.euler.z = (sint16)(cur_bits - step);
    else
        actor.pose.angles.euler.z = (sint16)target;
    current = actor.pose.angles.euler.z;
    sint32 sum = current + 0x1000;
    sint32 adjusted = sum >= 0 ? sum : current + 0x1fff;
    actor.pose.angles.euler.z = (sint16)((uint32)sum - ((uint32)(adjusted >> 12) << 12));
}

uint32 ObjectSlot::GuyAngleTo(const sint16 (&point)[3])
{
    FUNCTION_MARKER(0x00001844, "G3L_29");
    ObjectRenderState &actor = this->state.render;
    sint32 object_x = actor.pose.pos.xyz.x;
    sint32 object_y = actor.pose.pos.xyz.y;
    sint32 point_y = point[1];
    sint32 point_x = point[0];
    uint32 angle = AngleFromXY((uint32)(object_y - point_y), (uint32)(object_x - point_x));
    return (uint32)(sint16)(angle + 0xc00);
}

uint32 ObjectSlot::GuyDistance(const sint16 (&point)[3])
{
    FUNCTION_MARKER(0x00001884, "G3L_29");
    sint32 point_x = point[0];
    ObjectRenderState &actor = this->state.render;
    sint32 object_x = actor.pose.pos.xyz.x;
    uint32 x = (uint32)(point_x - object_x);
    uint32 square_x = x * x;
    sint32 point_y = point[1];
    sint32 object_y = actor.pose.pos.xyz.y;
    uint32 y = (uint32)(point_y - object_y);
    return square_x + y * y;
}

void ObjectSlot::GuyDamage(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000018bc, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    if (actor_state.variant == 0)
        this->GuyHurt();
    if (actor_state.variant == 1)
        this->GuyHurtTornado(frame);
}

void ObjectSlot::GuyCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001920, "G3L_29");
    MaskedBehavior &behavior = this->state.behavior.masked;
    GuyState &actor_state = behavior.guy;
    uint32 frame = guest_stack - 0x20;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    if (actor_state.variant == 0)
        this->GuyPlayerContact(game, frame);
    if (actor_state.variant == 2)
        this->GuyTornadoContact(game, frame);
}
