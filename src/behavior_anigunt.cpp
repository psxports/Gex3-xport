#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 AnimatedGunState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).AnimatedGunInitialize();
            return 1;
        case 2:
        {
            uint32 kind = ObjectSlot::Checked(event_slot).state.behavior.animated_gun.reversible;
            if (kind == 0)
                ObjectSlot::Checked(event_slot).AnimatedGunUpdate(frame);
            else if (kind == 1)
                ObjectSlot::Checked(event_slot).AnimatedGunUpdateReversible(frame);
            return 1;
        }
        case 3:
            if (ObjectSlot::Checked(event_slot).state.behavior.animated_gun.reversible == 1)
                ObjectSlot::Checked(event_slot).AnimatedGunCollide(frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::AnimatedGunSetAnimation(uint32 anim_id)
{
    FUNCTION_MARKER(0x000000c4, "G3L_06");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.event_flags;
    actor.pose.animation = (uint16)anim_id;
    actor.pose.frame = 0;
    actor.event_flags = flags & 0xffffffef;
}

void ObjectSlot::AnimatedGunInitialize()
{
    FUNCTION_MARKER(0x000000e0, "G3L_06");
    AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    ObjectRenderState &actor = this->state.render;
    const MovementBounds *custom = MovementBounds::FromCommand(actor.custom_data);
    actor_state.mode = 0;
    this->AnimatedGunSetAnimation(0);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        for (uint32 side = 0; side != 2; ++side)
        {
            uint32 value;
            if (custom != 0)
                value = (uint16)(side == 0 ? custom->lower.component[axis] : custom->upper.component[axis]);
            else
            {
                value = (uint16)actor.pose.pos.component[axis];
                if (axis != 2)
                    value += side == 0 ? 0xfffff510 : 0xaf0;
                else if (side != 0)
                    value += 0x578;
            }
            (side == 0 ? actor_state.bounds.lower.component[axis] : actor_state.bounds.upper.component[axis]) = (sint16)value;
        }
    }
    uint32 burst_res = level_res.FindByName((const uint8 *)"anibrst_");
    actor_state.burst_res = burst_res;
    uint32 bomb_res = level_res.FindByName((const uint8 *)"anibomb_");
    actor_state.bomb_res = bomb_res;
    actor_state.counter = 0;
    actor_state.reversible = 0;
    uint32 resource = actor.resource;
    uint32 name = level_res.Resource(resource)->name;
    uint32 letter = level_res.Name(name)[6];
    if (letter != 't' && letter == 'f')
        actor_state.reversible = 1;
}

void ObjectSlot::AnimatedGunUpdateIdle(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000024c, "G3L_06");
    uint32 frame = guest_stack - 0x20;
    AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    uint32 inside = this->AnimatedGunContainsXY(player_lifecycle.default_slot.state.render.pose.pos.component);
    uint32 below = this->AnimatedGunPlayerBelow();
    sint32 timer = (sint32)actor_state.counter;
    if (timer > 0)
        actor_state.counter = (uint32)timer - 1;
    if (below != 0 && inside != 0)
    {
        actor_state.mode = 1;
        this->AnimatedGunSetAnimation(3);
        actor_state.counter = 0;
        return;
    }
    ObjectRenderState &actor = this->state.render;
    uint32 anim_id = actor.pose.animation;
    switch (anim_id)
    {
        case 0:
            if (inside == 0 && actor.pose.frame == 0)
                return;
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
            {
                this->AnimatedGunSetAnimation(1);
                actor_state.counter = 0;
            }
            return;
        case 1:
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
            {
                this->AnimatedGunSetAnimation(inside == 0 ? 2 : 1);
                return;
            }
            if (actor_state.counter == 0)
            {
                uint32 resource = actor.resource;
                uint32 cur_anim = actor.pose.animation;
                uint32 numerator = (uint32)actor.pose.frame << 12;
                sint32 divisor = level_res.Resource(resource)->LevelAnimationFrames((sint32)cur_anim);
                uint32 phase = divisor == 0 ? ((sint32)numerator < 0 ? 1 : 0xffffffff) : (uint32)((sint64)(sint32)numerator / divisor);
                this->AnimatedGunShootSpread((uint32)(sint32)(sint16)phase, frame);
                actor_state.counter = 2;
            }
            return;
        case 2:
        case 7:
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
                this->AnimatedGunSetAnimation(0);
            return;
        default:
            return;
    }
}

void ObjectSlot::AnimatedGunUpdateActive(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003f4, "G3L_06");
    uint32 frame = guest_stack - 0x20;
    AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    uint32 inside = this->AnimatedGunContainsXY(player_lifecycle.default_slot.state.render.pose.pos.component);
    uint32 below = this->AnimatedGunPlayerBelow();
    if (below == 0 && inside != 0)
    {
        actor_state.mode = 0;
        this->AnimatedGunSetAnimation(7);
        actor_state.counter = 0;
        return;
    }
    ObjectRenderState &actor = this->state.render;
    uint32 anim_id = actor.pose.animation;
    switch (anim_id)
    {
        case 3:
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
                this->AnimatedGunSetAnimation(4);
            return;
        case 4:
        {
            uint32 timer = actor_state.counter;
            if (timer != 0)
            {
                actor_state.counter = timer - 1;
                return;
            }
            if (inside == 0 && actor.pose.frame == 0)
                return;
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
            {
                this->AnimatedGunSetAnimation(5);
                actor_state.counter = 3;
            }
            return;
        }
        case 5:
        {
            if (actor.pose.frame == 1)
            {
                uint32 offset = (uint32)(sint16)actor_state.counter;
                this->AnimatedGunShootBomb(offset, frame);
            }
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) == 0)
                return;
            uint32 timer = actor_state.counter - 1;
            actor_state.counter = timer;
            this->AnimatedGunSetAnimation(inside != 0 && timer != 0 ? 5 : 6);
            return;
        }
        case 6:
            if (actor.AdvanceAnimationByDistanceOrTime(0xffffffff) != 0)
            {
                this->AnimatedGunSetAnimation(4);
                actor_state.counter = 0x30;
            }
            return;
        default:
            return;
    }
}

void ObjectSlot::AnimatedGunUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000598, "G3L_06");
    uint32 frame = guest_stack - 0x18;
    const AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    if (actor_state.mode == 0)
        this->AnimatedGunUpdateIdle(frame);
    if (actor_state.mode == 1)
        this->AnimatedGunUpdateActive(frame);
}

uint32 ObjectSlot::AnimatedGunPlayerBelow()
{
    FUNCTION_MARKER(0x000005e8, "G3L_06");
    sint32 object_z = this->state.render.pose.pos.xyz.z;
    sint32 player_z = player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    return player_z < object_z - 200 ? 1 : 0;
}

uint32 ObjectSlot::AnimatedGunContainsXY(const sint16 (&point)[3])
{
    FUNCTION_MARKER(0x00000604, "G3L_06");
    AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    sint32 x = point[0];
    sint32 lower_x = actor_state.bounds.lower.xyz.x;
    if (x <= lower_x)
        return 0;
    sint32 upper_x = actor_state.bounds.upper.xyz.x;
    if (x >= upper_x)
        return 0;
    sint32 y = point[1];
    sint32 lower_y = actor_state.bounds.lower.xyz.y;
    if (y <= lower_y)
        return 0;
    sint32 upper_y = actor_state.bounds.upper.xyz.y;
    return y < upper_y ? 1 : 0;
}

void ObjectSlot::AnimatedGunShootSpread(uint32 offset, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000660, "G3L_06");
    uint32 frame = guest_stack - 0x28;
    sint32 signed_offset = (sint16)offset;
    sint32 yaw = this->state.render.pose.angles.euler.z;
    sint32 direction = (yaw + signed_offset + 0xc00) % 4096;
    sint32 perpendicular = (direction + 0x400) % 4096;
    uint32 resource = this->state.behavior.animated_gun.burst_res;
    if (resource == 0)
        return;
    ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (projectile == 0)
        return;
    uint32 angle = (uint32)direction;
    ObjectRenderState &shot = projectile->state.render;
    AnimatedBombState &bomb = projectile->state.behavior.masked.bomb;
    shot.placement = 0;
    shot.SetUnitScale();
    uint32 cosine = FixedCosine(angle);
    sint32 product = (sint32)(cosine * 525);
    uint32 x = (uint16)shot.pose.pos.xyz.x;
    shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
    uint32 sine = FixedSine(angle);
    product = (sint32)(sine * 525);
    uint32 y = (uint16)shot.pose.pos.xyz.y;
    uint32 z = (uint16)shot.pose.pos.xyz.z;
    shot.pose.pos.xyz.y = (sint16)(y + (uint32)(product / 4096));
    shot.pose.pos.xyz.z = (sint16)(z + 220);
    cosine = FixedCosine(angle);
    product = (sint32)(cosine * 40);
    bomb.velocity[0] = (uint32)(product / 4096);
    sine = FixedSine(angle);
    product = (sint32)(sine * 40);
    bomb.velocity[1] = (uint32)(product / 4096);
    angle = (uint32)(sint32)(sint16)perpendicular;
    cosine = FixedCosine(angle);
    product = (sint32)(cosine * 40);
    uint32 vel_x = bomb.velocity[0];
    bomb.velocity[0] = vel_x + (uint32)(product / 4096);
    sine = FixedSine(angle);
    product = (sint32)(sine * 40);
    bomb.velocity[2] = 3;
    uint32 vel_y = bomb.velocity[1];
    bomb.velocity[1] = vel_y + (uint32)(product / 4096);
}

void ObjectSlot::AnimatedGunShootBomb(uint32 offset, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000824, "G3L_06");
    uint32 frame = guest_stack - 0x28;
    sint32 signed_offset = (sint16)offset;
    sint32 yaw = this->state.render.pose.angles.euler.z;
    sint32 direction = (yaw + signed_offset + 0xc00) % 4096;
    uint32 resource = this->state.behavior.animated_gun.bomb_res;
    uint32 speed_word = ((uint32)signed_offset << 4) + 20;
    if (resource == 0)
        return;
    ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (projectile == 0)
        return;
    uint32 angle = (uint32)(sint32)(sint16)direction;
    ObjectRenderState &shot = projectile->state.render;
    AnimatedBombState &bomb = projectile->state.behavior.masked.bomb;
    shot.placement = 0;
    uint32 cosine = FixedCosine(angle);
    sint32 product = (sint32)(cosine * 425);
    uint32 x = (uint16)shot.pose.pos.xyz.x;
    shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
    uint32 sine = FixedSine(angle);
    product = (sint32)(sine * 425);
    uint32 y = (uint16)shot.pose.pos.xyz.y;
    uint32 z = (uint16)shot.pose.pos.xyz.z;
    shot.pose.pos.xyz.y = (sint16)(y + (uint32)(product / 4096));
    shot.pose.pos.xyz.z = (sint16)(z - 200);
    sint32 random = (sint32)game_random.Next();
    uint32 pitch = (uint16)shot.pose.angles.euler.x;
    shot.pose.angles.euler.x = (sint16)(pitch + (uint32)(random % 4096));
    random = (sint32)game_random.Next();
    uint32 projectile_yaw = (uint16)shot.pose.angles.euler.z;
    shot.pose.angles.euler.z = (sint16)(projectile_yaw + (uint32)(random % 4096));
    cosine = FixedCosine(angle);
    uint32 speed = (uint32)(sint32)(sint16)speed_word;
    product = (sint32)(speed * cosine);
    bomb.velocity[0] = (uint32)(product / 4096);
    sine = FixedSine(angle);
    product = (sint32)(speed * sine);
    bomb.velocity[1] = (uint32)(product / 4096);
    bomb.velocity[2] = 0;
    bomb.mag = speed;
}

void ObjectSlot::AnimatedGunUpdateReversible(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000009c8, "G3L_06");
    uint32 frame = guest_stack - 0x18;
    if (this->AnimatedGunContainsXY(player_lifecycle.default_slot.state.render.pose.pos.component) != 0)
        this->AnimatedGunAnimateInside(frame);
    else
        this->AnimatedGunAnimateOutside();
}

void ObjectSlot::AnimatedGunAnimateInside(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a18, "G3L_06");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 anim_id = actor.pose.animation;
    sint32 count = level_res.Resource(resource)->LevelAnimationFrames((sint32)anim_id);
    sint32 last = count - 1;
    if (anim_id == 0)
    {
        sint32 current = actor.pose.frame;
        uint32 cur_half = (uint16)actor.pose.frame;
        if (current < last)
            actor.pose.frame = (sint16)(cur_half + 1);
        resource = actor.resource;
        if ((level_res.Resource(resource)->event_flags & 0x2000) != 0)
            this->state.render.PlayAnimationSounds();
    }
    else if (anim_id == 1)
    {
        uint32 cur_half = (uint16)actor.pose.frame;
        actor.pose.animation = 0;
        actor.pose.frame = (sint16)((uint32)last - cur_half);
        return;
    }
    if (actor.pose.frame >= 26)
        this->AnimatedGunShootAlternating(frame);
}

void ObjectSlot::AnimatedGunAnimateOutside()
{
    FUNCTION_MARKER(0x00000ae4, "G3L_06");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 anim_id = actor.pose.animation;
    sint32 count = level_res.Resource(resource)->LevelAnimationFrames((sint32)anim_id);
    sint32 last = count - 1;
    if (anim_id == 1)
    {
        sint32 current = actor.pose.frame;
        uint32 cur_half = (uint16)actor.pose.frame;
        if (current < last)
            actor.pose.frame = (sint16)(cur_half + 1);
        resource = actor.resource;
        if ((level_res.Resource(resource)->event_flags & 0x2000) != 0)
            this->state.render.PlayAnimationSounds();
    }
    else if (anim_id == 0)
    {
        uint32 cur_half = (uint16)actor.pose.frame;
        actor.pose.animation = 1;
        actor.pose.frame = (sint16)((uint32)last - cur_half);
    }
}

void ObjectSlot::AnimatedGunCollide(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000b88, "G3L_06");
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
    ObjectEventHandler callback = other_recipient.state.render.event_handler;
    if (!callback.Empty())
    {
        callback.Invoke(&other_recipient, &game_progress, 8, StateEventPayload(packet, event_packet), frame);
    }
}

void ObjectSlot::AnimatedGunShootAlternating(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000bf0, "G3L_06");
    uint32 frame = guest_stack - 0x28;
    sint32 yaw = this->state.render.pose.angles.euler.z;
    sint32 direction = (yaw + 0xe00) % 4096;
    AnimatedGunState &actor_state = this->state.behavior.animated_gun;
    uint32 previous = actor_state.counter;
    actor_state.counter = previous == 0 ? 1 : 0;
    uint32 resource = actor_state.burst_res;
    if (resource == 0)
        return;
    ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (projectile == 0)
        return;
    uint32 angle = (uint32)(sint32)(sint16)direction;
    ObjectRenderState &shot = projectile->state.render;
    AnimatedBombState &bomb = projectile->state.behavior.masked.bomb;
    shot.placement = 0;
    shot.pose.scale.xyz.x = 3000;
    shot.pose.scale.xyz.y = 3000;
    shot.pose.scale.xyz.z = 3000;
    uint32 cosine = FixedCosine(angle);
    sint32 product = (sint32)(cosine * 300);
    uint32 x = (uint16)shot.pose.pos.xyz.x;
    shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
    uint32 sine = FixedSine(angle);
    product = (sint32)(sine * 300);
    uint32 y = (uint16)shot.pose.pos.xyz.y;
    uint32 z = (uint16)shot.pose.pos.xyz.z;
    shot.pose.pos.xyz.y = (sint16)(y + (uint32)(product / 4096));
    shot.pose.pos.xyz.z = (sint16)(z + 320);
    cosine = FixedCosine(angle);
    product = (sint32)(cosine * 60);
    bomb.velocity[0] = (uint32)(product / 4096);
    sine = FixedSine(angle);
    product = (sint32)(sine * 60);
    bomb.velocity[1] = (uint32)(product / 4096);
    bomb.velocity[2] = 3;
    projectile->state.behavior.masked.mode = 20;
    if (actor_state.counter != 0)
    {
        sine = FixedSine(angle);
        product = (sint32)(sine * 100);
        x = (uint16)shot.pose.pos.xyz.x;
        shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
        cosine = FixedCosine(angle);
        product = (sint32)(0 - cosine * 100);
    }
    else
    {
        sine = FixedSine(angle);
        product = (sint32)(0 - sine * 100);
        x = (uint16)shot.pose.pos.xyz.x;
        shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
        cosine = FixedCosine(angle);
        product = (sint32)(cosine * 100);
    }
    y = (uint16)shot.pose.pos.xyz.y;
    shot.pose.pos.xyz.y = (sint16)(y + (uint32)(product / 4096));
}
