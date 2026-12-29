#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"
#include "level_code_registry.h"

static void SnowWeaponContact(void)
{
    FUNCTION_MARKER(0x00000710, "G3L_15");
}

uint32 SnowWeaponState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_15");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 8)
        return 0;
    switch (index)
    {
        case 4:
            LevelPlacement::Checked(event_data.placement).CommitSnowWeapon();
            return 1;
        case 0:
            ObjectSlot::Checked(event_slot).SnowWeaponInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).SnowWeaponUpdate(frame);
            return 1;
        case 7:
            ObjectSlot::Checked(event_slot).SnowWeaponTrigger();
            return 1;
        case 2:
            SnowWeaponContact();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::SnowWeaponSelect(uint32 mode, uint32 at_end)
{
    FUNCTION_MARKER(0x000000a4, "G3L_15");
    ObjectRenderState &actor = this->state.render;
    SnowWeaponState &actor_state = this->state.behavior.snow_weapon;
    actor_state.mode = (sint32)mode < 2 ? mode : 0;
    mode = actor_state.mode;
    uint32 sel = 0xffffffff;
    if (mode == 0)
    {
        sel = (uint16)actor_state.idle_anim;
        actor.pose.animation = (uint16)sel;
    }
    else if (mode == 1)
    {
        sel = (uint16)actor_state.firing_anim;
        actor.pose.animation = (uint16)sel;
    }
    uint32 enabled = (sint16)sel >= 0 ? 1 : 0;
    actor_state.anim_enabled = enabled;
    uint32 resource = actor.resource;
    if (level_res.Resource(resource)->anim_count > 0)
    {
        uint32 frame = 0;
        if (enabled != 0 && at_end != 0)
        {
            uint32 anim_id = actor.pose.animation;
            frame = (uint16)level_res.Resource(resource)->AnimationAt(anim_id).frame_count - 1;
        }
        actor.pose.frame = (sint16)frame;
    }
}

void ObjectSlot::SnowWeaponInitialize()
{
    FUNCTION_MARKER(0x00000168, "G3L_15");
    ObjectRenderState &actor = this->state.render;
    uint32 custom = actor.custom_data;
    uint32 resource = actor.resource;
    LevelPlacement *intro = actor.placement;
    uint32 defaults = level_res.Resource(resource)->custom_data;
    SnowWeaponState &actor_state = this->state.behavior.snow_weapon;
    if (intro != 0)
    {
        uint32 flags = LevelPlacement::Checked(intro).flags;
        if ((flags & 0x800) != 0)
        {
            LevelPlacement::Checked(intro).flags = flags & 0xfffff7ff;
            if (custom != 0)
                LevelPlacement::Checked(intro).SnowWeapon().remaining = 1;
        }
    }
    actor_state.saved_remaining = 0;
    if (custom != 0)
    {
        SnowWeaponSettings &settings = LevelPlacement::Checked(intro).SnowWeapon();
        actor_state.type = settings.type;
        actor_state.saved_remaining = &settings.remaining;
    }
    else if (defaults != 0)
    {
        const SnowWeaponSettings &settings = SnowWeaponSettings::FromLevel(defaults);
        actor_state.type = settings.type;
        actor_state.local_remaining = settings.remaining;
    }
    else
    {
        actor_state.type = 0;
        actor_state.local_remaining = 0;
    }
    actor_state.firing_anim = 0;
    actor_state.idle_anim = -1;
    actor_state.first_variation = -1;
    actor_state.second_variation = -1;
    if (actor_state.type < 2)
        actor_state.Remaining() = (sint16)collectibles.Remaining(*this);
    if (actor_state.type == 1)
    {
        actor_state.firing_anim = 4;
        actor_state.idle_anim = 0;
        actor_state.first_variation = 1;
        actor_state.second_variation = 3;
    }
    this->SnowWeaponSelect(0, 0);
}

void ObjectSlot::SnowWeaponUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002a4, "G3L_15");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    SnowWeaponState &actor_state = this->state.behavior.snow_weapon;
    if (actor_state.anim_enabled != 0)
    {
        uint32 resource = actor.resource;
        uint32 sel = actor.pose.animation;
        uint32 old_frame = (uint16)actor.pose.frame;
        sint32 current = actor.pose.frame;
        sint32 length = level_res.Resource(resource)->AnimationAt(sel).frame_count;
        if (current + 1 < length)
        {
            resource = actor.resource;
            actor.pose.frame = (sint16)(old_frame + 1);
            if ((level_res.Resource(resource)->event_flags & 0x2000) != 0)
                this->state.render.PlayAnimationSounds();
        }
        else
        {
            uint32 mode = actor_state.mode;
            if (mode == 1)
            {
                if (actor_state.type == 1 && sel == 4)
                {
                    actor.pose.animation = 2;
                    actor.pose.frame = 0;
                }
                else
                {
                    this->SnowWeaponSelect(0, 0);
                    return;
                }
            }
            else if (mode == 0)
            {
                sint32 random = (sint32)game_random.Next();
                sint32 choice = random % 128;
                sint32 variation0 = actor_state.first_variation;
                uint32 next = (uint16)actor_state.first_variation;
                bool chosen = false;
                if (variation0 >= 0 && choice < 32 && actor_state.Remaining() > 0)
                    chosen = true;
                if (!chosen)
                {
                    sint32 variation1 = actor_state.second_variation;
                    next = (uint16)actor_state.second_variation;
                    if (variation1 >= 0 && choice < 64 && actor_state.Remaining() > 0)
                        chosen = true;
                }
                if (chosen)
                {
                    actor.pose.animation = (uint16)next;
                    actor.pose.frame = 0;
                }
                else
                {
                    next = (uint16)actor_state.idle_anim;
                    actor.pose.frame = 0;
                    actor.pose.animation = (uint16)next;
                }
            }
        }
    }
    if (actor_state.mode == 1)
    {
        if (actor_state.type == 0 && actor.pose.frame == 7)
            this->SnowWeaponEmitSnow(frame);
        if (actor_state.type == 1 && actor.pose.animation == 2 && actor.pose.frame == 5)
            this->SnowWeaponEmitFire(frame);
    }
}

void ObjectSlot::SnowWeaponEmitSnow(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000494, "G3L_15");
    uint32 frame = guest_stack - 0x40;
    ObjectRenderState &actor = this->state.render;
    uint32 angle = (uint32)actor.pose.angles.euler.z;
    uint32 product = FixedSine(angle) * 100;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 offset_x = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = 0 - FixedCosine(angle) * 100;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 offset_y = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = FixedSine(angle) * 20;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 vel_x = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = FixedCosine(angle) * (uint32)(sint32)-20;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 vel_y = (uint32)((sint32)product >> 12);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(x + offset_x);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(z + 250);
    actor.pose.pos.xyz.y = (sint16)(y + offset_y);
    collectibles.Spawn(*this, vel_x, vel_y, 42, 0xfffffffb, frame);
    z = (uint16)actor.pose.pos.xyz.z;
    y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(z - 250);
    x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.y = (sint16)(y - offset_y);
    actor.pose.pos.xyz.x = (sint16)(x - offset_x);
}

void ObjectSlot::SnowWeaponEmitFire(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000005d4, "G3L_15");
    uint32 frame = guest_stack - 0x40;
    ObjectRenderState &actor = this->state.render;
    uint32 angle = (uint32)actor.pose.angles.euler.z;
    uint32 product = FixedSine(angle) * 120;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 offset_x = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = 0 - FixedCosine(angle) * 120;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 offset_y = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = FixedSine(angle) * 30;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 vel_x = (uint32)((sint32)product >> 12);
    angle = (uint32)actor.pose.angles.euler.z;
    product = FixedCosine(angle) * (uint32)(sint32)-30;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 vel_y = (uint32)((sint32)product >> 12);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(x + offset_x);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(z + 100);
    actor.pose.pos.xyz.y = (sint16)(y + offset_y);
    collectibles.Spawn(*this, vel_x, vel_y, 8, 0xfffffffb, frame);
    z = (uint16)actor.pose.pos.xyz.z;
    y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(z - 100);
    x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.y = (sint16)(y - offset_y);
    actor.pose.pos.xyz.x = (sint16)(x - offset_x);
}

void ObjectSlot::SnowWeaponTrigger()
{
    FUNCTION_MARKER(0x00000718, "G3L_15");
    SnowWeaponState &actor_state = this->state.behavior.snow_weapon;
    if (actor_state.mode != 0 || actor_state.Remaining() <= 0)
        return;
    --actor_state.Remaining();
    this->SnowWeaponSelect(1, 0);
}

void LevelPlacement::CommitSnowWeapon()
{
    FUNCTION_MARKER(0x00000774, "G3L_15");
    uint32 cur_flags = this->flags;
    if ((cur_flags & 0x400) != 0)
        this->flags = (cur_flags & 0xfffffbff) | 0x800;
}
