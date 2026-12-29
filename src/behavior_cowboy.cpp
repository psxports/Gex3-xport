#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 DualShotCowboyState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_10");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).CowboyInitialize(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).CowboyUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).CowboyCollide(game, frame);
            return 1;
        case 5:
        {
            LevelPlacement &entry = LevelPlacement::Checked(event_data.placement);
            if (entry.custom_data != 0)
                entry.DualShot().health = 0;
            return 1;
        }
        case 8:
        case 0x7e4:
        {
            DualShotCowboyState &state = ObjectSlot::Checked(event_slot).state.behavior.dual_shot;
            uint32 cur_mode = state.mode;
            if (cur_mode == 0 || cur_mode == 7 || cur_mode == 6)
                return 1;
            uint32 remaining_health = (uint16)state.health - 1;
            ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
            uint32 resource = actor.resource;
            const DualShotSettings &config = level_res.DualShotProfile(*level_res.Resource(resource));
            if ((sint16)remaining_health > 0)
            {
                state.mode = 7;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                sint16 *persisted = state.saved_health;
                state.health = (sint16)remaining_health;
                if (persisted != 0)
                    *persisted = (sint16)remaining_health;
                uint32 cooldown = (uint16)config.hit_delay;
                state.timer = (sint16)cooldown;
            }
            else
            {
                uint32 selector = (uint32)config.drop_selector;
                uint32 range = (uint32)config.drop_range;
                ObjectSlot::Checked(event_slot).StartDestruction(selector, range, frame);
            }
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectSlot::CowboyInitialize(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000014c, "G3L_10");
    uint32 frame = guest_stack - 0x20;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 custom = actor.custom_data;
    DualShotSettings &config = level_res.DualShotProfile(*level_res.Resource(resource));
    DualShotCowboyState &actor_state = this->state.behavior.dual_shot;
    actor_state.origin = actor.pose.pos;
    DualShotPlacement *placement = custom ? &LevelPlacement::Checked(actor.placement).DualShot() : 0;
    const CowboyPositions &parameters = placement ? placement->poss : config.defaults;
    uint32 radius = (uint32)parameters.radius[0];
    actor_state.activation_squared = radius * radius;
    radius = (uint32)parameters.radius[1];
    actor_state.retreat_sq = radius * radius;
    for (uint32 index = 0; index != 3; ++index)
    {
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            actor_state.spawn_points[index].component[axis] = (sint16)((uint16)actor_state.origin.component[axis] + (uint16)parameters.offset[index][axis]);
        }
    }
    if (placement)
    {
        actor_state.health = placement->health != 0 ? placement->health : config.health;
        actor_state.saved_health = &placement->health;
    }
    else
    {
        actor_state.saved_health = 0;
        actor_state.health = config.health;
    }
    if (config.converted == 0)
    {
        sint32 turn = (sint32)((uint32)config.turn_step << 12);
        sint32 threshold = (sint32)((uint32)config.aim_threshold << 12);
        sint32 projectile_angle = (sint32)((uint32)config.pitch << 12);
        sint32 rotation = (sint32)((uint32)config.rotation << 12);
        config.converted = 1;
        config.turn_step = (sint16)(turn / 21600);
        sint32 scale = (sint32)((uint32)config.scale_step << 12);
        config.aim_threshold = (sint16)(threshold / 21600);
        config.pitch = (sint16)(projectile_angle / 360);
        config.rotation = (sint16)(rotation / 21600);
        config.scale_step = (sint16)(scale / 1000);
    }
    uint32 flags = actor.flags;
    uint32 yaw = (uint32)actor.pose.angles.euler.z;
    actor_state.mode = 0;
    actor.flags = flags | 0x800;
    actor_state.home_yaw = yaw;
    uint32 random = game_random.Next();
    actor_state.armed = 0;
    actor_state.timer = 0;
    actor_state.sel = (sint16)((sint32)random % 3);
    uint32 projectile_res = level_res.FindByName((const uint8 *)"cowball_");
    actor_state.projectile = projectile_res;
    if (projectile_res == 0)
        this->StartDestruction(0, 0, frame);
}

void ObjectSlot::CowboyShoot(GameProgress *game, const sint16 (&offset)[3], uint32 bone, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004a0, "G3L_10");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 projectile_res = this->state.behavior.dual_shot.projectile;
    const DualShotSettings &config = level_res.DualShotProfile(*level_res.Resource(resource));
    ObjectSlot *projectile = ObjectPool::SpawnResourceObject(this, projectile_res, frame);
    if (projectile == 0)
        return;
    uint32 heading = (uint32)actor.pose.angles.euler.z - 0x400;
    uint32 heading_s = FixedSine(heading);
    uint32 heading_c = FixedCosine(heading);
    const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance((sint16)bone));
    ObjectPose &shot = projectile->state.render.pose;
    shot.RotateSegmentOffset(seg.m, offset);
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        shot.pos.component[axis] = (sint16)((uint16)shot.pos.component[axis] + (uint16)seg.t[axis]);
    }
    uint32 shot_height = (uint16)shot.pos.xyz.z + (uint16)seg.t[2];
    shot.angles.euler.y = 0;
    shot.angles.euler.x = 0;
    shot.pos.xyz.z = (sint16)shot_height;
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    shot.angles.euler.z = (sint16)(yaw);
    uint32 speed = (uint32)config.speed;
    uint32 product = speed * heading_c;
    sint16 horizontal_x = (sint16)((sint32)product >> 12);
    speed = (uint32)config.speed;
    product = speed * heading_s;
    sint16 horizontal_y = (sint16)((sint32)product >> 12);
    uint32 pitch = (uint32)config.pitch;
    uint32 pitch_c = FixedCosine(pitch);
    pitch = (uint32)config.pitch;
    uint32 pitch_s = FixedSine(pitch);
    uint32 vx = (uint32)horizontal_x;
    uint32 product_x = vx * pitch_c;
    uint32 vy = (uint32)horizontal_y;
    uint32 product_y = vy * pitch_c;
    ProjectileVector velocity;
    velocity.vx = (sint16)((sint32)product_x >> 12);
    velocity.vy = (sint16)((sint32)product_y >> 12);
    speed = (uint32)config.speed;
    product = speed * pitch_s;
    velocity.vz = (sint16)(0u - (uint32)((sint32)product >> 12));
    ObjectSlot &projectile_recipient = *projectile;
    ObjectEventHandler callback = projectile_recipient.state.render.event_handler;
    if (!callback.Empty())
        callback.Invoke(&projectile_recipient, game, 0x7d9, velocity, frame);
}

void ObjectSlot::CowboyUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000744, "G3L_10");
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    const DualShotSettings &config = level_res.DualShotProfile(*level_res.Resource(resource));
    DualShotCowboyState &actor_state = this->state.behavior.dual_shot;
    uint32 mode = actor_state.mode;
    if (mode >= 8)
        return;
    switch (mode)
    {
        case 0:
        {
            actor.pose.pos = actor_state.origin;
            uint32 hidden_z = (uint16)actor.pose.pos.xyz.z;
            actor.pose.pos.xyz.z = (sint16)(hidden_z - 1000);
            sint32 timer = actor_state.timer;
            uint32 timer_half = (uint16)actor_state.timer;
            if (timer > 0)
            {
                --timer_half;
                actor_state.timer = (sint16)timer_half;
                if ((timer_half & 0xffff) != 0)
                    return;
            }
            uint32 distance = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 origin = (uint16)actor_state.origin.component[axis];
                uint32 coord = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[axis];
                uint32 delta = origin - coord;
                uint32 signed_delta = (uint32)(sint32)(sint16)delta;
                distance += signed_delta * signed_delta;
            }
            uint32 radius = actor_state.activation_squared;
            if ((sint32)radius < (sint32)distance)
                return;
            actor_state.mode = 1;
            uint32 flags = actor.flags;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            actor.flags = flags & 0xfffff7ff;
            uint32 sel = (uint32)actor_state.sel;
            actor.pose.pos = actor_state.spawn_points[sel];
            actor.pose.scale.xyz.z = 0;
            actor.pose.scale.xyz.y = 0;
            actor.pose.scale.xyz.x = 0;
            return;
        }
        case 1:
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 scale = (uint16)actor.pose.scale.xyz.x;
            uint32 speed = (uint16)config.scale_step;
            scale += speed;
            actor.pose.scale.xyz.x = (sint16)scale;
            if ((sint16)scale >= 0x1000)
            {
                actor.pose.scale.xyz.z = (sint16)0x1000;
                actor.pose.scale.xyz.y = (sint16)0x1000;
                actor.pose.scale.xyz.x = (sint16)0x1000;
                actor_state.armed = 0;
                actor_state.mode = 2;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                return;
            }
            scale = (uint16)actor.pose.scale.xyz.y;
            speed = (uint16)config.scale_step;
            actor.pose.scale.xyz.y = (sint16)(scale + speed);
            scale = (uint16)actor.pose.scale.xyz.z;
            speed = (uint16)config.scale_step;
            actor.pose.scale.xyz.z = (sint16)(scale + speed);
            uint32 yaw = (uint16)actor.pose.angles.euler.z;
            uint32 rotation = (uint16)config.rotation;
            actor.pose.angles.euler.z = (sint16)(yaw + rotation);
            return;
        }
        case 2:
        {
            uint32 distance = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 coord = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[axis];
                uint32 origin = (uint16)actor_state.origin.component[axis];
                uint32 delta = coord - origin;
                uint32 signed_delta = (uint32)(sint32)(sint16)delta;
                distance += signed_delta * signed_delta;
            }
            uint32 radius = actor_state.retreat_sq;
            if ((sint32)distance >= (sint32)radius)
            {
                actor_state.mode = 5;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
                return;
            }
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 player_x = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
            uint32 object_x = (uint16)actor.pose.pos.xyz.x;
            uint32 delta_x = player_x - object_x;
            uint32 player_y = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
            uint32 object_y = (uint16)actor.pose.pos.xyz.y;
            uint32 delta_y = player_y - object_y;
            uint32 angle = AngleFromXY((uint32)(sint32)(sint16)delta_y, (uint32)(sint32)(sint16)delta_x);
            uint32 yaw = (uint32)actor.pose.angles.euler.z;
            sint32 difference = (sint16)AngleDifference(yaw, (uint32)(sint32)(sint16)(angle + 0x400));
            if (difference < 0)
            {
                sint32 threshold = config.aim_threshold;
                if (difference < -threshold)
                {
                    yaw = (uint16)actor.pose.angles.euler.z;
                    uint32 speed = (uint16)config.turn_step;
                    actor.pose.angles.euler.z = (sint16)(yaw - speed);
                    return;
                }
            }
            else
            {
                sint32 threshold = config.aim_threshold;
                if (threshold < difference)
                {
                    yaw = (uint16)actor.pose.angles.euler.z;
                    uint32 speed = (uint16)config.turn_step;
                    actor.pose.angles.euler.z = (sint16)(yaw + speed);
                    return;
                }
            }
            sint32 timer = actor_state.timer;
            uint32 timer_half = (uint16)actor_state.timer;
            bool attack = timer <= 0;
            if (!attack)
            {
                --timer_half;
                actor_state.timer = (sint16)timer_half;
                attack = (timer_half & 0xffff) == 0;
            }
            if (attack)
            {
                if (actor_state.armed == 0)
                {
                    actor_state.mode = 3;
                    actor.pose.animation = 1;
                    actor.pose.frame = 0;
                }
                else
                {
                    actor_state.mode = 4;
                    actor.pose.animation = 2;
                    actor.pose.frame = 0;
                    actor_state.fired = 0;
                }
            }
            yaw = (uint16)actor.pose.angles.euler.z;
            actor.pose.angles.euler.z = (sint16)(yaw + (uint32)difference);
            return;
        }
        case 3:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                actor_state.mode = 4;
                actor.pose.animation = 2;
                actor.pose.frame = 0;
                actor_state.fired = 0;
                actor_state.armed = 1;
            }
            return;
        }
        case 4:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 fired = (uint16)actor_state.fired;
            bool first_shot = false;
            if ((fired & 1) == 0)
            {
                sint32 anim_frame = actor.pose.frame;
                sint32 fire_frame = config.shots[0].fire_frame;
                if (anim_frame == fire_frame)
                {
                    uint32 bone = (uint32)config.shots[0].bone;
                    this->CowboyShoot(game, config.shots[0].offset.component, bone, frame);
                    fired = (uint16)actor_state.fired;
                    actor_state.fired = (uint16)(fired | 1);
                    first_shot = true;
                }
            }
            if (!first_shot)
            {
                fired = (uint16)actor_state.fired;
                if ((fired & 2) == 0)
                {
                    sint32 anim_frame = actor.pose.frame;
                    sint32 fire_frame = config.shots[1].fire_frame;
                    if (anim_frame == fire_frame)
                    {
                        uint32 bone = (uint32)config.shots[1].bone;
                        this->CowboyShoot(game, config.shots[1].offset.component, bone, frame);
                        fired = (uint16)actor_state.fired;
                        actor_state.fired = (uint16)(fired | 2);
                    }
                }
            }
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 timer = (uint16)config.attack_delay;
                actor_state.timer = (sint16)timer;
                actor_state.mode = 2;
                actor.pose.animation = 3;
                actor.pose.frame = 0;
            }
            return;
        }
        case 5:
        {
            uint32 flags = actor.event_flags;
            actor.event_flags = flags & ~0x10u;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                actor_state.mode = 6;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                actor_state.armed = 0;
            }
            return;
        }
        case 6:
        {
            uint32 scale = (uint16)actor.pose.scale.xyz.x;
            uint32 speed = (uint16)config.scale_step;
            scale -= speed;
            actor.pose.scale.xyz.x = (sint16)scale;
            if ((sint16)scale <= 0)
            {
                uint32 flags = actor.flags;
                actor_state.mode = 0;
                actor.flags = flags | 0x800;
                uint32 random = game_random.Next();
                uint32 sel = (uint16)actor_state.sel;
                sel += 1 + (random & 1);
                actor_state.sel = (sint16)sel;
                if ((sint16)sel >= 3)
                    actor_state.sel = (sint16)(sel - 3);
                return;
            }
            scale = (uint16)actor.pose.scale.xyz.y;
            speed = (uint16)config.scale_step;
            actor.pose.scale.xyz.y = (sint16)(scale - speed);
            scale = (uint16)actor.pose.scale.xyz.z;
            speed = (uint16)config.scale_step;
            actor.pose.scale.xyz.z = (sint16)(scale - speed);
            uint32 yaw = (uint16)actor.pose.angles.euler.z;
            uint32 rotation = (uint16)config.rotation;
            actor.pose.angles.euler.z = (sint16)(yaw - rotation);
            return;
        }
        case 7:
            actor_state.mode = 6;
            return;
        default:
            return;
    }
}

void ObjectSlot::CowboyCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000da4, "G3L_10");
    uint32 frame = guest_stack - 0x38;
    DualShotCowboyState &actor_state = this->state.behavior.dual_shot;
    ContactPacket &event_packet = this->contact.Current();
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    ObjectSlot *player = game_progress.level_bindings.player;
    const DualShotSettings &config = level_res.DualShotProfile(*level_res.Resource(resource));
    ContactClasses classes;
    event_packet.Classify(classes);
    if (!event_packet.other.Matches(player))
        return;
    uint32 kind = classes.other;
    if (kind == 9 || kind - 3 < 3)
    {
        uint32 mode = actor_state.mode;
        if (mode != 0 && mode != 6 && actor_state.armed != 0)
        {
            player_lifecycle.ReceiveHit(this, game, frame);
            return;
        }
    }
    kind = classes.other;
    if (kind - 6 >= 4)
        return;
    uint32 mode = actor_state.mode;
    if (mode == 0 || mode == 7 || mode == 6)
        return;
    if ((ObjectSlot::Checked(player).state.behavior.player.action & 0xa0) != 0)
        return;
    uint32 health = (uint16)actor_state.health - 1;
    if ((sint16)health > 0)
    {
        actor_state.mode = 7;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        sint16 *persisted_health = actor_state.saved_health;
        actor_state.health = (sint16)health;
        if (persisted_health != 0)
            *persisted_health = (sint16)health;
        uint32 cooldown = (uint16)config.hit_delay;
        actor_state.timer = (sint16)cooldown;
    }
    else
    {
        uint32 selector = (uint32)config.drop_selector;
        uint32 random_range = (uint32)config.drop_range;
        this->StartDestruction(selector, random_range, frame);
    }
}
