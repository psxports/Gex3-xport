#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 BouncerState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_08");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 9)
        return 0;
    switch (index)
    {
        case 0:
            ObjectSlot::Checked(event_slot).BouncerInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).BouncerUpdate();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).BouncerCollide(game, frame);
            return 1;
        case 7:
            if (event_data.damage && event_data.contact)
                ObjectSlot::Checked(event_slot).BouncerDamage(*event_data.damage, *event_data.contact, frame);
            return 1;
        case 8:
        {
            if (!event_data.value)
                return 1;
            ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
            uint32 flags = actor.flags;
            uint32 value = (uint16)ScriptCommand<LevelValueProperty>(event_data.value).value;
            actor.tex_time = (sint16)value;
            actor.flags = flags | 0x80;
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectSlot::BouncerInitialize()
{
    FUNCTION_MARKER(0x000000ac, "G3L_08");
    ObjectRenderState &actor = this->state.render;
    uint32 data = actor.custom_data;
    BouncerState &actor_state = this->state.behavior.bouncer;
    if (data != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = data - file.address;
        if (!file.data || offset > file.bytes || file.bytes - offset < 4)
            abort();
        memcpy(&actor_state.settings_or_speed, file.data + offset, sizeof(actor_state.settings_or_speed));
    }
    else
        actor_state.settings_or_speed = 0;
    actor_state.home_angles = actor.pose.angles;
    actor_state.motion[0] = (uint32)actor.initial_pos.xyz.x;
    actor_state.timer = 6;
    actor_state.home_angles.euler.z &= 0xfff;
    actor_state.phase = 1;
    actor_state.motion[1] = (uint32)actor.initial_pos.xyz.y;
}

void BouncerSpring::Advance(uint32 mode, uint32 &position, uint32 target, sint32 limit)
{
    FUNCTION_MARKER(0x00000134, "G3L_08");
    if (limit == 0)
    {
        position = target;
        return;
    }
    if (limit < 0)
        limit = -4096 / limit;
    if (mode != 0 && mode != 1)
        return;
    uint32 current = position;
    uint32 speed = this->velocity;
    uint32 force = (uint32)((sint32)(target - current) >> 2) - speed;
    this->acceleration = force;
    speed = this->velocity + force;
    this->velocity = speed;
    if (mode == 0)
    {
        current = position;
        position = current + speed;
    }
    else
    {
        if (limit < (sint32)speed)
            this->velocity = (uint32)limit;
        else if ((sint32)speed < (sint32)(0 - (uint32)limit))
            this->velocity = 0 - (uint32)limit;
        current = position;
        speed = this->velocity;
        position = current + speed;
    }
}

void ObjectSlot::BouncerUpdate()
{
    FUNCTION_MARKER(0x00000210, "G3L_08");
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = this->state.render;
    uint32 object_x = (uint32)actor.pose.pos.xyz.x;
    uint32 delta_x = (uint32)player->state.render.pose.pos.xyz.x - object_x;
    uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
    uint32 delta_y = player_y - (uint32)actor.pose.pos.xyz.y;
    uint32 distance = delta_x * delta_x + delta_y * delta_y;
    BouncerState &actor_state = this->state.behavior.bouncer;
    uint32 heading = AngleFromXY(delta_y, delta_x);
    uint32 home_yaw = (uint16)actor_state.home_angles.euler.z;
    sint32 mode = actor_state.Mode();
    uint32 relative = (((heading + 0x400) & 0xfff) - home_yaw) & 0xfff;
    bool tracking = false;
    if (mode == 0)
    {
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        tracking = true;
    }
    else if (mode == 1)
    {
        if (actor_state.bouncing != 1)
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        tracking = true;
    }
    else if (mode == 2)
    {
        if (actor.pose.frame == 0x2c)
            actor.pose.frame = 0;
        else
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        tracking = true;
    }
    else if (mode == 3)
    {
        uint32 phase = actor_state.phase;
        if (phase == 1)
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((sint32)distance <= 0x017d783f && actor.pose.frame == 0x12 && relative - 0x401 < 0x7ff)
            {
                actor_state.timer = 0;
                actor_state.reserved_18 = 0;
                actor_state.phase = 4;
            }
            else
                tracking = true;
        }
        else if (phase == 4)
        {
            uint32 yaw = (uint16)actor.pose.angles.euler.z;
            actor.pose.angles.euler.z = (sint16)((yaw + 0x200) & 0xfff);
            uint32 timer = (uint16)actor_state.timer + 1;
            actor_state.timer = (sint16)(timer);
            if ((sint16)timer == 0x10)
            {
                if (relative - 0x401 < 0x7ff && (sint32)distance <= 0x017d783f)
                {
                    uint32 target_x;
                    uint32 target_y;
                    if ((sint32)distance <= 0x000f4240)
                    {
                        player = &player_lifecycle.default_slot;
                        target_x = (uint16)player->state.render.pose.pos.xyz.x;
                        target_y = (uint16)player->state.render.pose.pos.xyz.y;
                    }
                    else
                    {
                        uint32 angle = (uint32)(sint32)(sint16)heading;
                        uint32 cosine = FixedCosine(angle);
                        uint32 offset_x = (uint32)((sint32)(cosine * 1000) >> 12);
                        target_x = (uint16)actor.pose.pos.xyz.x + offset_x;
                        uint32 sine = FixedSine(angle);
                        uint32 offset_y = (uint32)((sint32)(sine * 1000) >> 12);
                        target_y = (uint16)actor.pose.pos.xyz.y + offset_y;
                    }
                    uint32 travel_x = ((uint32)(sint32)(sint16)target_x - (uint32)actor.pose.pos.xyz.x) << 12;
                    actor.pose.frame = 0x1c;
                    uint32 old_z = (uint16)actor.pose.pos.xyz.z;
                    actor.pose.pos.xyz.z = (sint16)(old_z + 0x190);
                    actor_state.motion[0] = (uint32)((sint32)travel_x / 10);
                    uint32 travel_y = ((uint32)(sint32)(sint16)target_y - (uint32)actor.pose.pos.xyz.y) << 12;
                    actor_state.motion[1] = (uint32)((sint32)travel_y / 10);
                    uint32 travel_z = ((uint32)(sint32)(sint16)old_z - (uint32)actor.pose.pos.xyz.z) << 12;
                    actor_state.motion[2] = (uint32)((sint32)travel_z / 10);
                    uint32 x = (uint16)actor.pose.pos.xyz.x;
                    actor_state.origin.xyz.x = (sint16)(x);
                    uint32 y = (uint16)actor.pose.pos.xyz.y;
                    actor_state.origin.xyz.y = (sint16)(y);
                    uint32 z = (uint16)actor.pose.pos.xyz.z;
                    actor_state.timer = 0;
                    actor_state.phase = 2;
                    actor_state.origin.xyz.z = (sint16)(z);
                }
                else
                    actor_state.phase = 1;
            }
        }
        else if (phase == 2 || phase == 3)
        {
            uint32 timer = (uint16)actor_state.timer;
            uint32 velocity = actor_state.motion[0];
            timer += phase == 2 ? 1 : 0xffffffff;
            uint32 product = (uint32)(sint32)(sint16)timer * velocity;
            actor_state.timer = (sint16)(timer);
            uint32 origin = (uint16)actor_state.origin.xyz.x;
            actor.pose.pos.xyz.x = (sint16)(origin + (uint32)((sint32)product >> 12));
            timer = (uint32)actor_state.timer;
            velocity = actor_state.motion[1];
            product = timer * velocity;
            origin = (uint16)actor_state.origin.xyz.y;
            actor.pose.pos.xyz.y = (sint16)(origin + (uint32)((sint32)product >> 12));
            timer = (uint32)actor_state.timer;
            velocity = actor_state.motion[2];
            product = timer * velocity;
            uint32 yaw = (uint16)actor.pose.angles.euler.z;
            origin = (uint16)actor_state.origin.xyz.z;
            actor.pose.angles.euler.z = (sint16)((yaw + 0x200) & 0xfff);
            actor.pose.pos.xyz.z = (sint16)(origin + (uint32)((sint32)product >> 12));
            sint32 cur_timer = actor_state.timer;
            if (phase == 2)
            {
                if (cur_timer == 10)
                    actor_state.phase = 3;
            }
            else if (cur_timer == 0)
            {
                uint32 x = (uint32)actor.pose.pos.xyz.x;
                actor_state.motion[0] = x;
                uint32 y = (uint32)actor.pose.pos.xyz.y;
                actor_state.motion[1] = y;
                actor.pose.frame = 0x12;
                uint32 z = (uint16)actor.pose.pos.xyz.z;
                yaw = (uint16)actor.pose.angles.euler.z;
                actor.pose.pos.xyz.z = (sint16)(z - 0x190);
                actor.pose.angles.euler.z = (sint16)(yaw & 0xfff);
                actor_state.phase = 1;
            }
        }
    }
    if (tracking)
    {
        StepTowardAngle(this->state.render.pose.angles.euler.z, relative, 0x100);
        uint32 angle = (uint32)actor_state.home_angles.euler.z + 0x400;
        uint32 cosine = FixedCosine(angle);
        angle = (uint32)actor_state.home_angles.euler.z + 0x400;
        uint32 sine = FixedSine(angle);
        player = &player_lifecycle.default_slot;
        uint32 home = (uint32)actor.initial_pos.xyz.x;
        uint32 coord = (uint32)player->state.render.pose.pos.xyz.x;
        uint32 dot = cosine * (home - coord);
        home = (uint32)actor.initial_pos.xyz.y;
        coord = (uint32)player->state.render.pose.pos.xyz.y;
        dot += sine * (home - coord);
        dot = (uint32)((sint32)dot >> 12);
        uint32 proj_x = (uint32)((sint32)(cosine * dot) >> 12);
        uint32 proj_y = (uint32)((sint32)(sine * dot) >> 12);
        angle = (uint32)actor_state.home_angles.euler.z;
        uint32 player_x = (uint16)player->state.render.pose.pos.xyz.x;
        player_y = (uint16)player->state.render.pose.pos.xyz.y;
        uint32 targets[2];
        targets[0] = player_x + proj_x;
        targets[1] = player_y + proj_y;
        sint32 proj_signed[2];
        proj_signed[0] = (sint16)targets[0];
        proj_signed[1] = (sint16)targets[1];
        for (uint32 axis = 0; axis != 2; ++axis)
        {
            if (axis != 0)
                angle = (uint32)actor_state.home_angles.euler.z;
            uint32 trigonometric = axis == 0 ? FixedCosine(angle) : FixedSine(angle);
            uint32 extent = (uint32)actor_state.Extent();
            uint32 span = extent * trigonometric;
            home = (uint32)actor.initial_pos.component[axis];
            span = (uint32)((sint32)span >> 12);
            if ((sint32)span < 0)
                span = 0 - span;
            if (proj_signed[axis] < (sint32)(home - span))
            {
                angle = (uint32)actor_state.home_angles.euler.z;
                trigonometric = axis == 0 ? FixedCosine(angle) : FixedSine(angle);
                extent = (uint32)actor_state.Extent();
                span = extent * trigonometric;
                home = (uint16)actor.initial_pos.component[axis];
                span = (uint32)((sint32)span >> 12);
                if ((sint32)span < 0)
                    span = 0 - span;
                targets[axis] = home - span;
            }
            else
            {
                angle = (uint32)actor_state.home_angles.euler.z;
                trigonometric = axis == 0 ? FixedCosine(angle) : FixedSine(angle);
                extent = (uint32)actor_state.Extent();
                span = extent * trigonometric;
                home = (uint32)actor.initial_pos.component[axis];
                span = (uint32)((sint32)span >> 12);
                if ((sint32)span < 0)
                    span = 0 - span;
                if ((sint32)(home + span) < proj_signed[axis])
                {
                    angle = (uint32)actor_state.home_angles.euler.z;
                    trigonometric = axis == 0 ? FixedCosine(angle) : FixedSine(angle);
                    extent = (uint32)actor_state.Extent();
                    span = extent * trigonometric;
                    home = (uint16)actor.initial_pos.component[axis];
                    span = (uint32)((sint32)span >> 12);
                    if ((sint32)span < 0)
                        span = 0 - span;
                    targets[axis] = home + span;
                }
            }
        }
        actor_state.springs[0].Advance(1, actor_state.motion[0], (uint32)(sint16)targets[0], -64);
        actor_state.springs[1].Advance(1, actor_state.motion[1], (uint32)(sint16)targets[1], -64);
        uint32 x = (uint16)actor_state.motion[0];
        actor.pose.pos.xyz.x = (sint16)x;
        uint32 y = (uint16)actor_state.motion[1];
        actor.pose.pos.xyz.y = (sint16)y;
    }
    player = &player_lifecycle.default_slot;
    uint32 player_mode = player->state.behavior.player.action;
    bool bounce_active = false;
    if ((player_mode == 8 || player_mode == 0x80) && player->state.behavior.player.mode == 0 && actor_state.Mode() > 0)
    {
        if (actor_state.bouncing == 1)
            bounce_active = true;
        else
        {
            uint32 timer = (uint16)actor_state.timer - 1;
            actor_state.timer = (sint16)(timer);
            if ((timer & 0xffff) == 0)
            {
                actor_state.bouncing = 1;
                actor_state.settings_or_speed = 0x80;
                actor_state.timer = 6;
            }
        }
    }
    if (!bounce_active)
        bounce_active = actor_state.bouncing == 1;
    if (bounce_active)
    {
        uint32 velocity = actor_state.settings_or_speed - 0xc;
        if ((sint32)velocity < -0x60)
            velocity = 0xffffffa0;
        actor_state.settings_or_speed = velocity;
        uint32 z = (uint32)actor.pose.pos.xyz.z;
        velocity = actor_state.settings_or_speed;
        uint32 home_z = (uint32)actor.initial_pos.xyz.z;
        bool below_home = (sint32)(z + velocity) < (sint32)home_z;
        z = (uint16)actor.pose.pos.xyz.z;
        home_z = (uint16)actor.initial_pos.xyz.z;
        if (below_home)
        {
            actor.pose.pos.xyz.z = (sint16)home_z;
            actor_state.bouncing = 0;
        }
        else
        {
            velocity = (uint16)actor_state.settings_or_speed;
            actor.pose.pos.xyz.z = (sint16)(z + velocity);
        }
    }
}

void ObjectSlot::BouncerDamage(const DamagePacket &packet, const ContactPacket &col, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ae0, "G3L_08");
    uint32 frame = guest_stack - 0x18;
    BouncerState &actor_state = this->state.behavior.bouncer;
    sint32 mode = actor_state.Mode();
    bool check_damage = mode != 3;
    if (!check_damage)
    {
        uint32 phase = actor_state.phase;
        check_damage = phase == 2 || phase == 3 || phase == 4;
    }
    if (check_damage && this->state.render.ApplyDamage(0, packet, col) != 0)
        this->StartDestruction(1, 0, frame);
}

uint32 ObjectSlot::BouncerCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000b54, "G3L_08");
    uint32 frame = guest_stack - 0x18;
    return this->DispatchContactDamage(game, frame);
}
