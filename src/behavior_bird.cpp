#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "script_suspension.h"

uint32 BirdState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_38");
    uint32 frame = guest_stack - 0x18;
    if (event_slot && event_slot->state.render.custom_data == 0)
        return 1;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).BirdInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).BirdUpdate(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).BirdCollide(game, frame);
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).BirdDamage(frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::BirdInitialize()
{
    FUNCTION_MARKER(0x000000b8, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    BirdSettings *commands = actor.custom_data != 0 ? &BirdSettings::FromLevel(actor.custom_data) : 0;
    uint32 flags = actor.flags;
    LevelPlacement *attachment = actor.placement;
    actor.pose.angles.euler.x = 0;
    actor.flags = flags | 0x100000;
    LevelPlacement::Checked(attachment).rotation[0] = 0;
    attachment = actor.placement;
    BirdState &actor_state = this->state.behavior.bird;
    actor.pose.angles.euler.y = 0;
    LevelPlacement::Checked(attachment).rotation[1] = 0;
    actor_state.speed = 0;
    actor_state.arrived = 0;
    actor_state.cooldown = 0;
    actor_state.cycles = -1;
    actor_state.next_mode = -1;
    actor_state.queued_mode = -1;
    actor_state.descent_ticks = 0;
    actor_state.phase = 0;
    actor_state.variant = commands != 0 ? commands->variant : 0;
    actor_state.bounded = commands != 0 ? commands->bounded : 0;
    actor_state.health = commands != 0 ? commands->health : 1;
    actor_state.descent_duration = commands != 0 ? commands->descent_duration : 8;
    actor_state.home_radius = commands != 0 ? commands->home_radius : 5000;
    actor_state.cruise_speed = commands != 0 ? commands->cruise_speed : 0x30;
    actor_state.attack_radius = commands != 0 ? commands->attack_radius : 1600;
    actor_state.attack_speed = commands != 0 ? commands->attack_speed : 90;
    actor_state.attack_delay = commands != 0 ? commands->attack_delay : 0;
    actor_state.death_selector = commands != 0 ? commands->death_selector : 2;
    actor_state.minimum.xyz.x = (sint16)(commands != 0 ? (uint16)commands->minimum.xyz.x : (uint16)actor.pose.pos.xyz.x - 3600);
    actor_state.maximum.xyz.x = (sint16)(commands != 0 ? (uint16)commands->maximum.xyz.x : (uint16)actor.pose.pos.xyz.x + 3600);
    actor_state.minimum.xyz.y = (sint16)(commands != 0 ? (uint16)commands->minimum.xyz.y : (uint16)actor.pose.pos.xyz.y - 3600);
    actor_state.maximum.xyz.y = (sint16)(commands != 0 ? (uint16)commands->maximum.xyz.y : (uint16)actor.pose.pos.xyz.y + 3600);
    actor_state.minimum.xyz.z = (sint16)(commands != 0 ? (uint16)commands->minimum.xyz.z : (uint16)actor.pose.pos.xyz.z);
    actor_state.maximum.xyz.z = (sint16)(commands != 0 ? (uint16)commands->maximum.xyz.z : (uint16)actor.pose.pos.xyz.z + 1800);
    actor_state.fragment_count = commands != 0 ? commands->fragment_count : 16;
    actor_state.fragment_range = commands != 0 ? commands->fragment_range : 0x30;
    actor_state.fragment_res = 0;
    actor_state.emitter_slot = 0;
    if (commands != 0)
    {
        uint32 resource = level_res.FindByName(commands->fragment_name);
        uint32 size_bits = (uint16)actor_state.fragment_range;
        sint32 size = actor_state.fragment_range;
        actor_state.fragment_res = resource;
        if (size <= 0)
            size_bits = 0x30;
        uint32 health_bits = (uint16)actor_state.health;
        sint32 health = actor_state.health;
        actor_state.fragment_range = (sint16)(size_bits);
        if (health <= 0)
            health_bits = 1;
        actor_state.health = (sint16)(health_bits);
        if (commands->home.xyz.x != 0)
        {
            actor_state.bounded = 1;
            uint32 component = (uint16)commands->home.xyz.x;
            attachment = actor.placement;
            actor.pose.pos.xyz.x = (sint16)component;
            LevelPlacement::Checked(attachment).position[0] = (uint16)component;
            component = (uint16)commands->home.xyz.y;
            attachment = actor.placement;
            actor.pose.pos.xyz.y = (sint16)component;
            LevelPlacement::Checked(attachment).position[1] = (uint16)component;
            component = (uint16)commands->home.xyz.z;
            attachment = actor.placement;
            actor.pose.pos.xyz.z = (sint16)component;
            LevelPlacement::Checked(attachment).position[2] = (uint16)component;
        }
    }
    uint32 mode = actor_state.bounded != 0 ? 0 : 2;
    this->BirdSetMode(mode, 1);
}

static const BirdAnimation bird_anims[6][5][4] = {
    {
     {{0, 0, 0, 0}, {1, 0, 0, 0}, {8, 0, 0, 0}, {2, 0, 0, 0}},
     {{3, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{4, 7, 0, 0}, {-1, 0, 0, 0}, {4, 0, 6, 0}, {5, 0, 0, 0}},
     {{6, 10, 39, 0}, {-1, 0, 0, 0}, {6, 0, 9, 0}, {6, 40, 0, 0}},
     {{7, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
    {
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {4, 0, 0, 0}, {1, 0, 0, 0}},
     {{2, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{2, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{3, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
    {
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {4, 0, 0, 0}, {1, 0, 0, 0}},
     {{2, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{2, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{2, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{3, 23, 0, 0}, {-1, 0, 0, 0}, {3, 0, 22, 0}, {-1, 0, 0, 0}},
     },
    {
     {{0, 0, 0, 0}, {1, 0, 0, 0}, {9, 0, 0, 0}, {2, 0, 0, 0}},
     {{3, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{5, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{7, 0, 0, 0}, {-1, 0, 0, 0}, {6, 0, 0, 0}, {8, 0, 0, 0}},
     {{4, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
    {
     {{0, 0, 0, 0}, {1, 0, 0, 0}, {4, 0, 0, 0}, {2, 0, 0, 0}},
     {{6, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{3, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{5, 16, 39, 0}, {-1, 0, 0, 0}, {5, 0, 15, 0}, {5, 40, 0, 0}},
     {{7, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
    {
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     {{0, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
     },
};

BirdAnimation BirdAnimation::Lookup(uint32 variant, uint32 mode, uint32 phase)
{
    FUNCTION_MARKER(0x00000408, "G3L_38");
    if (variant >= 6 || mode >= 5 || phase >= 4)
        abort();
    return bird_anims[variant][mode][phase];
}

void ObjectSlot::BirdSetMode(uint32 mode, uint32 force)
{
    FUNCTION_MARKER(0x00000430, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    BirdAnimation entering = BirdAnimation::Lookup((uint32)actor_state.variant, mode, 2);
    BirdAnimation row = BirdAnimation::Lookup((uint32)actor_state.variant, mode, 0);
    if (entering.animation >= 0 && force == 0)
        row = entering;
    uint32 phase = entering.animation >= 0 && force == 0 ? 2 : 0;
    actor_state.phase = (sint16)(phase);
    uint32 previous = (uint16)actor_state.queued_mode;
    actor_state.queued_mode = -1;
    actor_state.cycles = -1;
    actor_state.next_mode = (sint16)(previous);
    actor_state.mode = mode;
    ObjectRenderState &actor = this->state.render;
    actor.pose.animation = (uint16)row.animation;
    actor.pose.frame = row.first_frame;
    switch (mode)
    {
        case 0:
            actor_state.arrived = 1;
            break;
        case 1:
            actor_state.cycles = 2;
            break;
        case 3:
        {
            uint32 duration = (uint16)actor_state.descent_duration;
            uint32 cooldown = (uint16)actor_state.attack_delay;
            sint32 variant = actor_state.variant;
            actor_state.arrived = 0;
            actor_state.descent_ticks = (sint16)(duration);
            actor_state.cooldown = (sint16)(cooldown);
            if (variant == 1)
                actor_state.cycles = 1;
            break;
        }
        case 4:
            actor_state.cycles = (sint16)(actor_state.variant == 2 ? 4 : 1);
            break;
    }
}

void ObjectSlot::BirdAnimate()
{
    FUNCTION_MARKER(0x00000590, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    uint32 variant = (uint32)actor_state.variant;
    uint32 mode = actor_state.mode;
    uint32 phase = (uint32)actor_state.phase;
    BirdAnimation row = BirdAnimation::Lookup(variant, mode, phase);
    sint32 limit = row.limit;
    if (limit <= 0)
    {
        uint32 desc = this->state.render.resource;
        sint32 index = row.animation;
        limit = level_res.Resource(desc)->LevelAnimationFrames(index) - 1;
    }
    uint32 next_frame = (uint16)this->state.render.pose.frame + 1;
    bool finished = (sint16)next_frame >= limit;
    this->state.render.pose.frame = (sint16)next_frame;
    uint32 desc = this->state.render.resource;
    if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
        this->state.render.PlayAnimationSounds();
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
                variant = (uint32)actor_state.variant;
                mode = actor_state.mode;
                row = BirdAnimation::Lookup(variant, mode, 3);
                if (row.animation < 0)
                    goto change_state;
                actor_state.phase = 3;
            }
            else
            {
                if (!finished)
                    return;
                if ((game_random.Next() & 7) == 0)
                {
                    variant = (uint32)actor_state.variant;
                    mode = actor_state.mode;
                    row = BirdAnimation::Lookup(variant, mode, 1);
                    if (row.animation >= 0)
                        actor_state.phase = 1;
                    else
                    {
                        variant = (uint32)actor_state.variant;
                        mode = actor_state.mode;
                        row = BirdAnimation::Lookup(variant, mode, 0);
                    }
                }
            }
            goto apply_row;
        case 1:
        case 2:
            if (!finished)
                return;
            variant = (uint32)actor_state.variant;
            mode = actor_state.mode;
            row = BirdAnimation::Lookup(variant, mode, 0);
            actor_state.phase = 0;
            goto apply_row;
        case 3:
            if (finished)
                goto change_state;
            return;
        default:
            return;
    }
apply_row:
    this->state.render.pose.animation = (uint16)row.animation;
    this->state.render.pose.frame = row.first_frame;
    return;
change_state:
    this->BirdSetMode((uint32)actor_state.next_mode, 0);
}

uint32 ApproachBirdHeight(uint32 speed, uint32 target, ObjectSlot &slot)
{
    sint32 current = slot.state.render.pose.pos.xyz.z;
    sint32 target_height = (sint16)target;
    sint32 difference = target_height - current;
    uint32 cur_bits = (uint16)slot.state.render.pose.pos.xyz.z;
    uint32 distance_bits = difference >= 0 ? target - cur_bits : cur_bits - target;
    sint32 distance = (sint16)distance_bits;
    sint32 signed_speed = (sint16)speed;
    uint32 step;
    if (signed_speed * 4 < distance)
        step = (uint32)(signed_speed + (signed_speed < 0 ? 1 : 0)) >> 1;
    else if (signed_speed * 2 < distance)
        step = (uint32)(signed_speed + (signed_speed < 0 ? 3 : 0)) >> 2;
    else if (signed_speed < distance)
        step = (uint32)(signed_speed + (signed_speed < 0 ? 7 : 0)) >> 3;
    else
    {
        sint32 half = (signed_speed + (signed_speed < 0 ? 1 : 0)) >> 1;
        if (half < distance)
            step = (uint32)(signed_speed + (signed_speed < 0 ? 15 : 0)) >> 4;
        else
        {
            sint32 quarter = (signed_speed + (signed_speed < 0 ? 3 : 0)) >> 2;
            if (quarter < distance)
                step = (uint32)(signed_speed + (signed_speed < 0 ? 15 : 0)) >> 4;
            else
                step = distance > 0 ? 1 : 0;
        }
    }
    current = slot.state.render.pose.pos.xyz.z;
    cur_bits = (uint16)slot.state.render.pose.pos.xyz.z;
    uint32 result = current < target_height ? cur_bits + step : cur_bits - step;
    slot.state.render.pose.pos.xyz.z = (sint16)result;
    return result;
}

void ObjectSlot::BirdWander()
{
    FUNCTION_MARKER(0x000007c0, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    sint32 maximum_x = actor_state.maximum.xyz.x;
    sint32 minimum_x = actor_state.minimum.xyz.x;
    sint32 minimum_y = actor_state.minimum.xyz.y;
    sint32 half_x = (sint16)((maximum_x - minimum_x) / 2);
    sint32 maximum_y = actor_state.maximum.xyz.y;
    sint32 half_y = (sint16)((maximum_y - minimum_y) / 2);
    if (half_x == 0 || half_y == 0)
        return;
    if (actor_state.arrived != 0)
    {
        actor_state.arrived = 0;
        sint32 random = (sint32)game_random.Next();
        sint32 remainder = random == (sint32)0x80000000 && half_x == -1 ? 0 : random % half_x;
        uint32 minimum = (uint16)actor_state.minimum.xyz.x;
        actor_state.target.xyz.x = (sint16)(minimum + (uint32)(half_x / 2) + (uint32)remainder);
        random = (sint32)game_random.Next();
        remainder = random == (sint32)0x80000000 && half_y == -1 ? 0 : random % half_y;
        minimum = (uint16)actor_state.minimum.xyz.y;
        actor_state.target.xyz.y = (sint16)(minimum + (uint32)(half_y / 2) + (uint32)remainder);
        actor_state.target.xyz.z = (sint16)((uint16)this->state.render.pose.pos.xyz.z);
    }
    uint32 speed = (uint32)actor_state.cruise_speed;
    this->BirdMoveTo(speed, 0xc0, actor_state.target.component, 0x100);
    actor_state.arrived = (sint16)(this->BirdNear(actor_state.target.component, 0x100));
}

void ObjectSlot::BirdIdle()
{
    FUNCTION_MARKER(0x000008fc, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    if (this->BirdHomeRange() != 0)
    {
        actor_state.next_mode = 1;
        actor_state.queued_mode = 2;
    }
    else if (actor_state.variant == 2)
        this->BirdWander();
}

void ObjectSlot::BirdRetreat()
{
    FUNCTION_MARKER(0x0000095c, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    ObjectRenderState &actor = this->state.render;
    sint32 heading = actor.pose.angles.euler.z;
    sint32 sum = heading + 0xc00;
    sint32 adjusted = sum >= 0 ? sum : heading + 0x1bff;
    uint32 angle = (uint32)sum - ((uint32)(adjusted >> 12) << 12);
    uint32 direction = actor_state.variant == 2 ? 1 : 0xffffffff;
    if (this->BirdAttackRange() != 0 && actor_state.cooldown == 0)
    {
        actor_state.next_mode = 3;
        {
            const ObjectPose &pose = player_lifecycle.default_slot.state.render.pose;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                actor_state.target.component[axis] = pose.pos.component[axis];
            }
        }
        actor_state.target.xyz.z = actor_state.minimum.xyz.z;
    }
    sint32 next = actor_state.next_mode;
    if (next == 0)
    {
        uint32 variant = (uint32)actor_state.variant;
        uint32 phase = (uint32)actor_state.phase;
        BirdAnimation row = BirdAnimation::Lookup(variant, 1, phase);
        uint32 desc = actor.resource;
        sint32 index = row.animation;
        sint32 length = level_res.Resource(desc)->LevelAnimationFrames(index);
        sint32 cur_frame = actor.pose.frame;
        sint32 remaining = length - cur_frame;
        if (remaining > 0)
        {
            LevelPlacement *attachment = actor.placement;
            sint32 destination = (sint16)LevelPlacement::Checked(attachment).position[0];
            sint32 current = actor.pose.pos.xyz.x;
            sint32 delta = (destination - current) / remaining;
            uint32 bits = (uint16)actor.pose.pos.xyz.x;
            attachment = actor.placement;
            actor.pose.pos.xyz.x = (sint16)(bits + (uint32)delta);
            destination = (sint16)LevelPlacement::Checked(attachment).position[1];
            current = actor.pose.pos.xyz.y;
            delta = (destination - current) / remaining;
            bits = (uint16)actor.pose.pos.xyz.y;
            actor.pose.pos.xyz.y = (sint16)(bits + (uint32)delta);
            destination = (sint16)LevelPlacement::Checked(attachment).position[2];
            current = actor.pose.pos.xyz.z;
            delta = (destination - current) / remaining;
            bits = (uint16)actor.pose.pos.xyz.z;
            actor.pose.pos.xyz.z = (sint16)(bits + (uint32)delta);
            destination = (sint16)LevelPlacement::Checked(attachment).rotation[2];
            current = actor.pose.angles.euler.z;
            delta = (destination - current) / remaining;
            bits = (uint16)actor.pose.angles.euler.z;
            actor.pose.angles.euler.z = (sint16)(bits + (uint32)delta);
        }
    }
    else if (next == 2 || next == 3)
    {
        uint32 product = FixedCosine(angle) * 30;
        product *= direction;
        sint32 delta = (sint32)product / 4096;
        actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + (uint32)delta);
        product = FixedSine(angle) * 30;
        product *= direction;
        delta = (sint32)product / 4096;
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(y + (uint32)delta);
        actor.pose.pos.xyz.z = (sint16)(z + 15);
        if (next == 3)
            this->BirdTurnTo(player_lifecycle.default_slot.state.render.pose.pos.component);
    }
    else
        actor_state.next_mode = 2;
}

void ObjectSlot::BirdPursue()
{
    FUNCTION_MARKER(0x00000c58, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    BirdState &actor_state = this->state.behavior.bird;
    uint32 path = this->FindPositionTrack();
    sint32 prev_arrived = actor_state.arrived;
    sint32 old_speed = actor_state.speed;
    sint32 desired_speed = actor_state.cruise_speed;
    actor_state.arrived = 0;
    uint32 old_bits = (uint16)actor_state.speed;
    uint32 desired_bits = (uint16)actor_state.cruise_speed;
    uint32 next_speed = desired_speed < old_speed ? old_bits - 2 : desired_bits;
    sint32 bounded = actor_state.bounded;
    actor_state.speed = (sint16)(next_speed);
    if (bounded != 0 && this->BirdHomeRange() == 0)
    {
        LevelPlacement *attachment = actor.placement;
        sint16 home[3];
        LevelPlacement::Checked(attachment).CopyPosition(home);
        if (this->BirdNear(home, 0x100) != 0)
        {
            actor_state.next_mode = 1;
            actor_state.queued_mode = 0;
        }
        else
        {
            uint32 speed = (uint32)actor_state.speed;
            attachment = actor.placement;
            LevelPlacement::Checked(attachment).CopyPosition(home);
            this->BirdMoveTo(speed, 0x100, home, 0);
        }
        return;
    }
    if (this->BirdAttackRange() != 0 && actor_state.cooldown == 0)
    {
        if (actor_state.variant == 5)
            actor_state.next_mode = 3;
        else
        {
            actor_state.next_mode = 1;
            actor_state.queued_mode = 3;
        }
        {
            const ObjectPose &pose = player_lifecycle.default_slot.state.render.pose;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                actor_state.target.component[axis] = pose.pos.component[axis];
            }
        }
        actor_state.target.xyz.z = actor_state.minimum.xyz.z;
    }
    if (path != 0)
    {
        PathCursor cursor = actor_state.cursor;
        const PathChannel *track = &PathChannel::FromLevel(path);
        if (prev_arrived != 0)
            cursor.Advance(track);
        sint16 target_sample[4];
        uint32 sampled = cursor.Interpolate(track, target_sample);
        actor_state.cursor = cursor;
        if (!sampled)
            return;
        uint32 speed = (uint32)actor_state.speed;
        this->BirdMoveTo(speed, 0x80, target_sample, 0);
        actor_state.arrived = (sint16)(this->BirdNear(target_sample, 0x100));
    }
}

void ObjectSlot::BirdAttack()
{
    FUNCTION_MARKER(0x00000e34, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    BirdState &actor_state = this->state.behavior.bird;
    uint32 speed = (uint16)actor_state.attack_speed;
    sint32 arrived = actor_state.arrived;
    actor_state.speed = (sint16)(speed);
    if (arrived != 0)
    {
        actor_state.next_mode = 1;
        actor_state.queued_mode = 2;
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = (uint16)actor_state.target.xyz.x;
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = (uint16)actor_state.target.xyz.y;
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.z;
        delta = (uint16)actor_state.target.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(position + delta);
        return;
    }
    uint32 old_x = (uint16)actor.pose.pos.xyz.x;
    uint32 old_y = (uint16)actor.pose.pos.xyz.y;
    this->BirdMoveTo((uint32)(sint16)speed, 0xc0, actor_state.target.component, 0x100);
    uint32 new_x = (uint16)actor.pose.pos.xyz.x;
    uint32 new_y = (uint16)actor.pose.pos.xyz.y;
    uint32 delta_x = new_x - old_x;
    uint32 delta_y = new_y - old_y;
    if (actor_state.variant == 2)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        actor_state.target.xyz.x = (sint16)((uint16)player->state.render.pose.pos.xyz.x);
        actor_state.target.xyz.y = (sint16)((uint16)player->state.render.pose.pos.xyz.y);
    }
    sint32 remaining = actor_state.descent_ticks;
    if (remaining > 0)
    {
        sint32 floor = actor_state.minimum.xyz.z;
        sint32 z = actor.pose.pos.xyz.z;
        sint32 delta = (floor - z) / remaining;
        actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + (uint32)delta);
        actor_state.descent_ticks = (sint16)((uint16)actor_state.descent_ticks - 1);
    }
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 contains = this->BirdContainsXY(player->state.render.pose.pos.component);
    sint32 variant = actor_state.variant;
    actor_state.arrived = (sint16)(contains == 0 ? 1 : 0);
    if (variant != 2)
    {
        uint32 near = this->BirdNear(actor_state.target.component, 0x100);
        uint32 bits = (uint16)actor_state.arrived;
        actor_state.arrived = (sint16)(bits | near);
    }
    if (actor_state.arrived != 0)
    {
        actor_state.target.xyz.x = (sint16)(delta_x);
        actor_state.target.xyz.y = (sint16)(delta_y);
        actor_state.target.xyz.z = 30;
    }
}

void ObjectSlot::BirdHurt(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001000, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    BirdState &actor_state = this->state.behavior.bird;
    if (actor_state.variant == 2)
    {
        actor.pose.pos.xyz.z = (sint16)((uint16)actor_state.minimum.xyz.z + 40);
        if (actor_state.cycles == 0)
            this->StartDestruction((uint32)actor_state.death_selector, 0, frame);
    }
    else
    {
        sint32 heading = actor.pose.angles.euler.z;
        sint32 sum = heading + 0xc00;
        sint32 adjusted = sum >= 0 ? sum : heading + 0x1bff;
        uint32 angle = (uint32)sum - ((uint32)(adjusted >> 12) << 12);
        sint32 product = (sint32)(FixedCosine(angle) * 30);
        actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x - (uint32)(product / 4096));
        product = (sint32)(FixedSine(angle) * 30);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(y - (uint32)(product / 4096));
        actor.pose.pos.xyz.z = (sint16)(z + 20);
    }
}

void ObjectSlot::BirdUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000010fc, "G3L_38");
    uint32 frame = guest_stack - 0x20;
    BirdState &actor_state = this->state.behavior.bird;
    sint32 cooldown = actor_state.cooldown;
    uint32 bits = (uint16)actor_state.cooldown;
    if (cooldown != 0)
        actor_state.cooldown = (sint16)(bits - 1);
    this->BirdAnimate();
    uint32 effect = actor_state.emitter_slot;
    if (effect != 0)
        particle_trails.SetBirdLifetime(effect, 2);
    switch (actor_state.mode)
    {
        case 0:
            this->BirdIdle();
            break;
        case 1:
            this->BirdRetreat();
            break;
        case 2:
            this->BirdPursue();
            break;
        case 3:
            this->BirdAttack();
            break;
        case 4:
            this->BirdHurt(frame);
            break;
    }
    this->BirdClampBounds();
}

uint32 ObjectSlot::BirdMoveTo(uint32 speed, uint32 turn, const sint16 *target, uint32 flags)
{
    FUNCTION_MARKER(0x000011f8, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    uint32 result = this->state.render.pose.SteerToward(turn, speed, target, flags);
    if ((result & 1) != 0)
    {
        actor.flags = actor.flags & 0xf7ffffff;
        memmove(actor.pose.pos.component, target, sizeof(actor.pose.pos.component));
    }
    if (target != 0 && (flags & 0x100) == 0)
        ApproachBirdHeight((uint32)(sint16)speed, (uint32)target[2], *this);
    return result;
}

uint32 ObjectSlot::BirdTurnTo(const sint16 *point)
{
    FUNCTION_MARKER(0x000012c0, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    sint32 x = actor.pose.pos.xyz.x;
    sint32 y = actor.pose.pos.xyz.y;
    sint32 point_y = point[1];
    sint32 point_x = point[0];
    uint32 angle = AngleFromXY((uint32)(y - point_y), (uint32)(x - point_x));
    uint32 target = ((uint32)(sint16)angle + 0x2c00) & 0xfff;
    StepTowardAngle(this->state.render.pose.angles.euler.z, target, 0x80);
    uint32 current = ((uint32)actor.pose.angles.euler.z + 0x2000) & 0xfff;
    sint32 difference = (sint32)(target - current);
    if (difference < 0)
        difference = -difference;
    return difference < 0x41 ? 1 : 0;
}

uint32 ObjectSlot::BirdHomeRange()
{
    FUNCTION_MARKER(0x00001344, "G3L_38");
    LevelPlacement *attachment = this->state.render.placement;
    sint32 player_x = player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    sint32 home_x = (sint16)LevelPlacement::Checked(attachment).position[0];
    uint32 x = (uint32)(player_x - home_x);
    uint32 square_x = x * x;
    sint32 player_y = player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    sint32 home_y = (sint16)LevelPlacement::Checked(attachment).position[1];
    uint32 y = (uint32)(player_y - home_y);
    uint32 square_y = y * y;
    uint32 radius = (uint32)this->state.behavior.bird.home_radius;
    return (sint32)(square_x + square_y) < (sint32)(radius * radius) ? 1 : 0;
}

uint32 ObjectSlot::BirdAttackRange()
{
    FUNCTION_MARKER(0x0000139c, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    sint32 object_x = actor.pose.pos.xyz.x;
    sint32 player_x = player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 x = (uint32)(player_x - object_x);
    uint32 square_x = x * x;
    sint32 player_y = player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    sint32 object_y = actor.pose.pos.xyz.y;
    uint32 y = (uint32)(player_y - object_y);
    uint32 distance = square_x + y * y;
    if (this->BirdContainsXY(player_lifecycle.default_slot.state.render.pose.pos.component) == 0)
        return 0;
    uint32 radius = (uint32)this->state.behavior.bird.attack_radius;
    return (sint32)distance < (sint32)(radius * radius) ? 1 : 0;
}

uint32 ObjectSlot::BirdNear(const sint16 *point, uint32 radius)
{
    FUNCTION_MARKER(0x00001434, "G3L_38");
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
    if (object_y >= (sint32)(y + radius))
        return 0;
    uint32 z = (uint32)point[2];
    sint32 object_z = actor.pose.pos.xyz.z;
    if ((sint32)(z - radius) >= object_z)
        return 0;
    return object_z < (sint32)(z + radius) ? 1 : 0;
}

uint32 ObjectSlot::BirdContainsXY(const sint16 *point)
{
    FUNCTION_MARKER(0x000014a4, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    sint32 x = point[0];
    sint32 minimum = actor_state.minimum.xyz.x;
    if (minimum >= x)
        return 0;
    sint32 maximum = actor_state.maximum.xyz.x;
    if (x >= maximum)
        return 0;
    sint32 y = point[1];
    minimum = actor_state.minimum.xyz.y;
    if (minimum >= y)
        return 0;
    maximum = actor_state.maximum.xyz.y;
    return y < maximum ? 1 : 0;
}

void ObjectSlot::BirdClampBounds()
{
    FUNCTION_MARKER(0x00001500, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    ObjectRenderState &actor = this->state.render;
    sint32 position = actor.pose.pos.xyz.x;
    sint32 boundary = actor_state.minimum.xyz.x;
    uint32 bits = (uint16)actor_state.minimum.xyz.x;
    if (position < boundary)
        actor.pose.pos.xyz.x = (sint16)bits;
    position = actor.pose.pos.xyz.x;
    boundary = actor_state.maximum.xyz.x;
    bits = (uint16)actor_state.maximum.xyz.x;
    if (boundary < position)
        actor.pose.pos.xyz.x = (sint16)bits;
    position = actor.pose.pos.xyz.y;
    boundary = actor_state.minimum.xyz.y;
    bits = (uint16)actor_state.minimum.xyz.y;
    if (position < boundary)
        actor.pose.pos.xyz.y = (sint16)bits;
    position = actor.pose.pos.xyz.y;
    boundary = actor_state.maximum.xyz.y;
    bits = (uint16)actor_state.maximum.xyz.y;
    if (boundary < position)
        actor.pose.pos.xyz.y = (sint16)bits;
    position = actor.pose.pos.xyz.z;
    boundary = actor_state.minimum.xyz.z;
    bits = (uint16)actor_state.minimum.xyz.z;
    if (position < boundary)
        actor.pose.pos.xyz.z = (sint16)bits;
    position = actor.pose.pos.xyz.z;
    boundary = actor_state.maximum.xyz.z;
    bits = (uint16)actor_state.maximum.xyz.z;
    if (boundary < position)
        actor.pose.pos.xyz.z = (sint16)bits;
}

void ObjectSlot::BirdCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000015cc, "G3L_38");
    uint32 frame = guest_stack - 0x18;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    BirdState &actor_state = this->state.behavior.bird;
    if (actor_state.mode != 3)
        return;
    if (actor_state.phase != 0)
        return;
    player_lifecycle.ReceiveHit(this, game, frame);
    if (actor_state.variant == 2)
    {
        actor_state.arrived = 1;
        actor_state.target.xyz.x = 0;
        actor_state.target.xyz.y = 0;
        actor_state.target.xyz.z = 30;
    }
}

void ObjectSlot::BirdFragments()
{
    FUNCTION_MARKER(0x00001654, "G3L_38");
    ObjectRenderState &actor = this->state.render;
    BirdState &actor_state = this->state.behavior.bird;
    if (actor_state.fragment_res == 0)
        return;
    sint32 remaining = actor_state.fragment_count;
    while (remaining > 0)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 range_bits = (uint16)actor_state.fragment_range;
        sint32 range = (sint16)range_bits;
        sint32 remainder = range == 0 ? random : random == (sint32)0x80000000 && range == -1 ? 0 : random % range;
        uint32 raw_x = (uint32)remainder - (uint32)(range / 2);
        random = (sint32)game_random.Next();
        range_bits = (uint16)actor_state.fragment_range;
        range = (sint16)range_bits;
        remainder = range == 0 ? random : random == (sint32)0x80000000 && range == -1 ? 0 : random % range;
        uint32 raw_y = (uint32)remainder - (uint32)(range / 2);
        random = (sint32)game_random.Next();
        range_bits = (uint16)actor_state.fragment_range;
        range = (sint16)range_bits;
        sint32 half = range / 2;
        remainder = half == 0 ? random : random == (sint32)0x80000000 && half == -1 ? 0 : random % half;
        uint32 raw_z = (uint32)remainder + (uint32)(range / 4);
        random = (sint32)game_random.Next();
        range = actor_state.fragment_range;
        sint32 z = (sint16)raw_z;
        remainder = z == 0 ? random : random == (sint32)0x80000000 && z == -1 ? 0 : random % z;
        uint32 scalar = (uint32)remainder * (uint32)(range / 16) + (uint32)(range / 4);
        sint32 x = (sint16)raw_x;
        sint32 y = (sint16)raw_y;
        SVECTOR effect_pos;
        effect_pos.vx = (sint16)((uint16)actor.pose.pos.xyz.x + (uint32)x * 2);
        effect_pos.vy = (sint16)((uint16)actor.pose.pos.xyz.y + (uint32)y * 2);
        effect_pos.vz = (sint16)((uint16)actor.pose.pos.xyz.z + (uint32)z * 2 + 300);
        uint32 resource = actor_state.fragment_res;
        uint32 mesh = level_res.Resource(resource)->ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, mesh, (uint32)(sint16)scalar);
        if (effect != 0)
        {
            uint32 result = EffectPool::SetPairVelocity(effect, (uint32)x, (uint32)y, (uint32)z, effect->links.address);
            result = EffectPool::SetPairAcceleration(effect, 0, 0, 0xffffffff, result);
            sint16 scale_x = actor.pose.scale.xyz.x;
            sint16 scale_z = actor.pose.scale.xyz.z;
            EffectPool::ScalePair(effect, scale_x, scale_z, &result);
            effect->RandomizeRotation();
        }
        --remaining;
    }
}

void ObjectSlot::BirdDamage(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000185c, "G3L_38");
    uint32 frame = guest_stack - 0x28;
    BirdState &actor_state = this->state.behavior.bird;
    uint32 mode = actor_state.mode;
    uint32 commands = this->state.render.custom_data;
    if (mode == 4)
        return;
    uint32 health = (uint16)actor_state.health - 1;
    actor_state.health = (sint16)(health);
    bool destroy = (sint16)health <= 0;
    if (!destroy)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        destroy = (player->state.behavior.player.ability_flags & 2) != 0;
    }
    if (destroy)
    {
        uint32 selector = (uint32)actor_state.death_selector;
        actor_state.health = 0;
        this->StartDestruction(selector, 0, frame);
        uint32 effect = actor_state.emitter_slot;
        if (effect != 0)
        {
            particle_trails.SetBirdLifetime(effect, 0);
            actor_state.emitter_slot = 0;
        }
    }
    else
    {
        actor_state.next_mode = 4;
        sint32 variant = actor_state.variant;
        uint32 previous = variant == 2 ? 0xffffffff : 1;
        uint32 next = (uint32)actor_state.next_mode;
        actor_state.queued_mode = (sint16)(previous);
        this->BirdSetMode(next, 0);
        if (commands != 0)
        {
            BirdSettings &settings = BirdSettings::FromLevel(commands);
            settings.health = (sint16)((uint16)settings.health - 1);
        }
    }
    this->BirdFragments();
}

void ObjectSlot::BirdPersistentEffect()
{
    FUNCTION_MARKER(0x00001960, "G3L_38");
    BirdState &actor_state = this->state.behavior.bird;
    if (actor_state.variant != 5)
        return;
    if (actor_state.emitter_slot != 0)
        return;
    particle_trails.AttachBirdEmitter(*this, actor_state.emitter_slot);
}
