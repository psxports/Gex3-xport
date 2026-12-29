#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 TransformerState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_81");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).TransformerInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).TransformerUpdate(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).TransformerCollide(game, frame);
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).TransformerHit(frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::TransformerInitialize()
{
    FUNCTION_MARKER(0x000000a0, "G3L_81");
    TransformerState &actor_state = this->state.behavior.transformer;
    ObjectRenderState &actor = this->state.render;
    uint32 custom = actor.custom_data;
    actor_state.reserved_22 = 0;
    memcpy(actor_state.initial_pos, LevelPlacement::Checked(actor.placement).position, sizeof(actor_state.initial_pos));
    actor_state.projectile_res = level_res.FindByName((const uint8 *)"aniplsm_");
    if (custom != 0)
        actor_state.bounds = TransformerBounds::FromLevel(custom);
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            actor_state.bounds.outer.lower.component[axis] = (sint16)(actor.pose.pos.component[axis] - 2500);
            actor_state.bounds.outer.upper.component[axis] = (sint16)(actor.pose.pos.component[axis] + 2500);
        }
        actor_state.bounds.inner = actor_state.bounds.outer;
    }
    actor_state.bounds.inner.lower.xyz.z = (sint16)(actor_state.bounds.inner.lower.xyz.z - 2500);
    actor_state.mode = 1;
    this->TransformerSetAnimation(0, 0);
}

void ObjectSlot::TransformerUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002dc, "G3L_81");
    uint32 frame = guest_stack - 0x18;
    if (this->state.behavior.transformer.mode == 1)
        this->TransformerMove(frame);
    this->TransformerClamp();
}

uint32 ObjectSlot::TransformerAnimate(uint32 turn_hint, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000031c, "G3L_81");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = this->state.render;
    sint32 cur_frame = actor.pose.frame;
    uint32 resource = actor.resource;
    uint32 initial_anim = actor.pose.animation;
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 frame_count = level_res.Resource(resource)->AnimationAt(initial_anim).frame_count;
    bool finished = cur_frame == frame_count - 1;
    uint32 outer = this->TransformerContains(player->state.render.pose.pos.component, 1);
    player = &player_lifecycle.default_slot;
    uint32 inner = this->TransformerContains(player->state.render.pose.pos.component, 0);
    uint32 anim_id = actor.pose.animation;
    uint32 changed = 0;
    if (anim_id < 14)
    {
        switch (anim_id)
        {
            case 0:
                if (finished)
                    changed = this->TransformerSetAnimation(inner == 0 ? 7 : 8, 0);
                break;
            case 7:
                if (inner != 0)
                    changed = this->TransformerSetAnimation(8, 0);
                else if (finished && outer == 0)
                    changed = this->TransformerSetAnimation(0, 0);
                break;
            case 8:
                if (finished)
                    changed = this->TransformerSetAnimation(9, 0);
                break;
            case 9:
                if (finished)
                    changed = this->TransformerSetAnimation(10, 0);
                break;
            case 10:
                if (finished && inner == 0)
                {
                    LevelPlacement *intro = actor.placement;
                    if (this->TransformerNearXY(LevelPlacement::Checked(intro).position, 0x100) != 0)
                        changed = this->TransformerSetAnimation(13, 0);
                }
                break;
            case 12:
                if (finished)
                    changed = this->TransformerSetAnimation(outer == 0 ? 0 : 7, 0);
                break;
            case 13:
                if (finished)
                    changed = this->TransformerSetAnimation(12, 0);
                break;
            case 11:
                if (finished)
                {
                    this->StartDestruction(0, 0, frame);
                    return 0;
                }
                break;
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                break;
            default:
                break;
        }
    }
    if (changed == 0)
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    return 1;
}

void ObjectSlot::TransformerReturnHome()
{
    FUNCTION_MARKER(0x000004e8, "G3L_81");
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *intro = actor.placement;
    uint32 heading = this->TransformerHeadingTo(player_lifecycle.default_slot.state.render.pose.pos.component);
    this->TransformerTurnToward((uint32)(sint32)(sint16)heading, 0x80);
    if (this->TransformerNearXY(LevelPlacement::Checked(intro).position, 0x100) != 0)
        return;
    uint32 object_x = (uint32)actor.pose.pos.xyz.x;
    uint32 object_y = (uint32)actor.pose.pos.xyz.y;
    uint32 home_y = (uint32)(sint16)LevelPlacement::Checked(intro).position[1];
    uint32 home_x = (uint32)(sint16)LevelPlacement::Checked(intro).position[0];
    heading = AngleFromXY(object_y - home_y, object_x - home_x);
    sint32 first_angle = (sint16)(heading + 0xc00);
    sint32 normalized = (first_angle + 0xc00) % 4096;
    uint32 angle = (uint32)(sint32)(sint16)normalized;
    uint32 cosine = FixedCosine(angle);
    sint32 x_product = (sint32)(cosine * 60);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.x = (sint16)(x + (uint32)(x_product / 4096));
    uint32 sine = FixedSine(angle);
    sint32 y_product = (sint32)(sine * 60);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.y = (sint16)(y + (uint32)(y_product / 4096));
}

void ObjectSlot::TransformerMove(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000604, "G3L_81");
    uint32 frame = guest_stack - 0x40;
    ObjectRenderState &actor = this->state.render;
    uint32 anim_id = actor.pose.animation;
    uint32 original_yaw = (uint16)actor.pose.angles.euler.z;
    uint32 turn = anim_id < 8 ? 0x60 : 0x80;
    uint32 speed = anim_id < 8 ? 0x18 : 0x3c;
    ObjectSlot *player = &player_lifecycle.default_slot;
    this->TransformerContains(player->state.render.pose.pos.component, 1);
    player = &player_lifecycle.default_slot;
    uint32 inner = this->TransformerContains(player->state.render.pose.pos.component, 0);
    anim_id = actor.pose.animation;
    if (anim_id == 7)
    {
        sint32 anim_frame = actor.pose.frame;
        if (anim_frame == 8)
            this->TransformerShoot(1, frame);
        else if (anim_frame == 0)
            this->TransformerShoot(0, frame);
    }
    bool returned_home = false;
    if (inner == 0)
    {
        anim_id = actor.pose.animation;
        if (anim_id == 8 || anim_id == 12 || anim_id == 10 || anim_id == 9 || anim_id == 13)
        {
            this->TransformerReturnHome();
            returned_home = true;
        }
    }
    if (!returned_home)
    {
        anim_id = actor.pose.animation;
        if (anim_id == 10)
        {
            if (player_lifecycle.IsDyingOrRecovering() != 0)
            {
                this->TransformerReturnHome();
                returned_home = true;
            }
            else
                anim_id = actor.pose.animation;
        }
        if (!returned_home && anim_id != 11)
        {
            sint16 home[3];
            const sint16 *destination;
            if (player_lifecycle.IsDyingOrRecovering() != 0)
            {
                LevelPlacement &intro = LevelPlacement::Checked(actor.placement);
                intro.CopyPosition(home);
                destination = home;
            }
            else
            {
                player = &player_lifecycle.default_slot;
                destination = player->state.render.pose.pos.component;
            }
            this->state.render.pose.SteerToward(turn, speed, destination, 0x100);
        }
    }
    uint32 current_yaw = (uint16)actor.pose.angles.euler.z;
    sint32 difference = (sint16)(current_yaw - original_yaw);
    sint32 turn_hint = 0;
    if ((sint32)(turn >> 1) < difference || difference < -0x800)
        turn_hint = -1;
    else if (difference < -(sint32)turn / 2 || difference > 0x800)
        turn_hint = 1;
    this->TransformerAnimate((uint32)turn_hint, frame);
}

uint32 ObjectSlot::TransformerUsesOuterBounds()
{
    FUNCTION_MARKER(0x00000808, "G3L_81");
    uint32 anim_id = this->state.render.pose.animation;
    return anim_id == 0 || anim_id == 7 ? 1 : 0;
}

void ObjectSlot::TransformerTurnToward(uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x00000830, "G3L_81");
    ObjectRenderState &actor = this->state.render;
    sint32 yaw = actor.pose.angles.euler.z;
    sint32 target_half = (sint16)target;
    bool wrapped_up = false;
    if (target_half < yaw && yaw - target_half > 0x800)
    {
        target += 0x1000;
        wrapped_up = true;
    }
    if (!wrapped_up)
    {
        yaw = actor.pose.angles.euler.z;
        target_half = (sint16)target;
        if (yaw < target_half && target_half - yaw > 0x800)
            target -= 0x1000;
    }
    sint32 signed_step = (sint16)step;
    target_half = (sint16)target;
    yaw = actor.pose.angles.euler.z;
    uint32 yaw_half = (uint16)actor.pose.angles.euler.z;
    if ((sint32)((uint32)yaw + (uint32)signed_step) < target_half)
        actor.pose.angles.euler.z = (sint16)(yaw_half + step);
    else if (target_half < (sint32)((uint32)yaw - (uint32)signed_step))
        actor.pose.angles.euler.z = (sint16)(yaw_half - step);
    else
        actor.pose.angles.euler.z = (sint16)target;
    sint32 normalized = actor.pose.angles.euler.z + 0x1000;
    actor.pose.angles.euler.z = (sint16)((uint32)(normalized % 4096));
}

uint32 ObjectSlot::TransformerHeadingTo(const sint16 (&point)[3])
{
    FUNCTION_MARKER(0x00000900, "G3L_81");
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 target_y = (uint32)point[1];
    uint32 target_x = (uint32)point[0];
    uint32 heading = AngleFromXY(y - target_y, x - target_x);
    uint32 shifted = (heading << 16) + 0x0c000000;
    return (uint32)((sint32)shifted >> 16);
}

void ObjectSlot::TransformerClamp()
{
    FUNCTION_MARKER(0x00000940, "G3L_81");
    ObjectRenderState &actor = this->state.render;
    const TransformerBounds &limits = this->state.behavior.transformer.bounds;
    const MovementBounds &bounds = this->TransformerUsesOuterBounds() ? limits.outer : limits.inner;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        sint16 &coord = actor.pose.pos.component[axis];
        if (coord < bounds.lower.component[axis])
            coord = bounds.lower.component[axis];
        if (coord > bounds.upper.component[axis])
            coord = bounds.upper.component[axis];
    }
}

void ObjectSlot::TransformerCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a38, "G3L_81");
    uint32 frame = guest_stack - 0x18;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    ContactParticipant other = event_packet.other;
    if (!other.Matches(player))
        return;
    uint32 anim_id = this->state.render.pose.animation;
    if (anim_id < 8)
        this->TransformerSetAnimation(8, 0);
    else if (anim_id == 10)
    {
        if (event_packet.Kinds() != 0x10001)
            return;
        uint32 entry = event_packet.other_prim;
        if (level_res.ContactSphere(entry).id == 0)
            player_lifecycle.ReceiveHit(this, game, frame);
    }
}

void ObjectSlot::TransformerHit(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000acc, "G3L_81");
    uint32 frame = guest_stack - 0x18;
    if (this->state.render.pose.animation == 10)
        this->TransformerSetAnimation(11, 0);
    else
        this->StartDestruction(0, 0, frame);
}

uint32 ObjectSlot::TransformerContains(const sint16 (&point)[3], uint32 outer)
{
    FUNCTION_MARKER(0x00000b10, "G3L_81");
    const TransformerBounds &limits = this->state.behavior.transformer.bounds;
    const MovementBounds &bounds = outer == 0 ? limits.inner : limits.outer;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        sint32 coord = point[axis];
        sint32 lower = bounds.lower.component[axis];
        if (coord <= lower)
            return 0;
        sint32 upper = bounds.upper.component[axis];
        if (coord >= upper)
            return 0;
    }
    return 1;
}

uint32 ObjectSlot::TransformerNearXY(const uint16 (&point)[3], uint32 radius)
{
    FUNCTION_MARKER(0x00000ba0, "G3L_81");
    uint32 target_x = (uint32)(sint16)point[0];
    ObjectRenderState &actor = this->state.render;
    sint32 x = actor.pose.pos.xyz.x;
    if ((sint32)(target_x - radius) >= x || x >= (sint32)(target_x + radius))
        return 0;
    uint32 target_y = (uint32)(sint16)point[1];
    sint32 y = actor.pose.pos.xyz.y;
    return (sint32)(target_y - radius) < y && y < (sint32)(target_y + radius) ? 1 : 0;
}

uint32 ObjectSlot::TransformerSetAnimation(uint32 anim_id, uint32 frame)
{
    FUNCTION_MARKER(0x00000bec, "G3L_81");
    ObjectRenderState &actor = this->state.render;
    actor.pose.animation = (uint16)anim_id;
    actor.pose.frame = (sint16)frame;
    return 1;
}

void ObjectSlot::TransformerShoot(uint32 side, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000bfc, "G3L_81");
    uint32 frame = guest_stack - 0x28;
    sint32 yaw = this->state.render.pose.angles.euler.z;
    sint32 direction = (yaw + 0xc00) % 4096;
    sint32 pos_angle = (yaw + (side == 0 ? 0xd10 : 0xaf0)) % 4096;
    uint32 resource = this->state.behavior.transformer.projectile_res;
    if (resource == 0)
        return;
    ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (projectile == 0)
        return;
    uint32 angle = (uint32)(sint32)(sint16)pos_angle;
    ObjectRenderState &shot = projectile->state.render;
    AnimatedBombState &bomb = projectile->state.behavior.masked.bomb;
    shot.placement = 0;
    shot.pose.scale.xyz.x = 0x1000;
    shot.pose.scale.xyz.y = 0x1000;
    shot.pose.scale.xyz.z = 0x1000;
    uint32 cosine = FixedCosine(angle);
    sint32 product = (sint32)(cosine * 300);
    uint32 x = (uint16)shot.pose.pos.xyz.x;
    shot.pose.pos.xyz.x = (sint16)(x + (uint32)(product / 4096));
    uint32 sine = FixedSine(angle);
    product = (sint32)(sine * 300);
    angle = (uint32)(sint32)(sint16)direction;
    uint32 y = (uint16)shot.pose.pos.xyz.y;
    uint32 z = (uint16)shot.pose.pos.xyz.z;
    shot.pose.pos.xyz.y = (sint16)(y + (uint32)(product / 4096));
    shot.pose.pos.xyz.z = (sint16)(z + 200);
    cosine = FixedCosine(angle);
    product = (sint32)(cosine * 60);
    bomb.velocity[0] = (uint32)(product / 4096);
    sine = FixedSine(angle);
    product = (sint32)(sine * 60);
    bomb.velocity[1] = (uint32)(product / 4096);
    bomb.velocity[2] = 0xffffffff;
    cosine = FixedCosine(angle);
    bomb.acceleration[0] = (uint32)((sint32)cosine / 1024);
    sine = FixedSine(angle);
    bomb.acceleration[1] = (uint32)((sint32)sine / 1024);
    bomb.acceleration[2] = 0;
}
