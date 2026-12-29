#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"

uint32 PlayerLifecycle::CanJump(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800786f0, "SLUS_008.06");
    uint32 flags = ObjectSlot::Checked(event_slot).state.render.flags;
    if ((flags & 0x40000) != 0)
        return 0;
    uint32 mode = ObjectSlot::Checked(event_slot).state.behavior.player.action;
    return (mode & 0x01881607) != 0 ? 1 : 0;
}

uint32 PlayerLifecycle::UpdateWalk(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80079178, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    sint32 maximum = this->asset.runtime.tuning.speed.maximum_idx;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    sint32 current = motion_state.speed_idx;
    this->asset.runtime.interactions.movement_timer = (sint16)(0);
    if (current < maximum - 1)
        actor.pose.animation = 8;
    else
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 4;
        actor.pose.animation = 9;
        motion_state.phase = (sint16)(0);
    }
    this->TryStopMoving(event_slot, controls);
    this->TryStartContactWalk(event_slot);
    this->TryBeginFall(event_slot);
    this->TryJump(event_slot, controls);
    this->TryAttack(event_slot, controls);
    this->TryStartPtbugGrab(event_slot, controls);
    this->TryCrouch(event_slot, controls);
    uint32 result = this->TryStartDustSlide(event_slot);
    this->TryEnterWater(event_slot, result);
    return this->TryApproachTv(event_slot, frame);
}

uint32 PlayerLifecycle::UpdateFall(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800796e0, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 counter = (uint16)motion_state.phase + 1;
    motion_state.phase = (sint16)(counter);
    uint32 flags = player_motion.ability_flags;
    uint32 animation = actor.pose.animation;
    if ((flags & 8) != 0)
    {
        if (animation == 0x3d)
        {
            uint32 anim_flags = actor.event_flags;
            if ((anim_flags & 0x10) != 0)
            {
                actor.event_flags = anim_flags & 0xffffffef;
                actor.pose.animation = 0x3e;
                actor.pose.frame = 0;
            }
        }
    }
    else if (animation == 0x43)
    {
        uint32 anim_flags = actor.event_flags;
        if ((anim_flags & 0x10) != 0)
        {
            actor.event_flags = anim_flags & 0xffffffef;
            actor.pose.animation = 0x13;
            actor.pose.frame = 0;
        }
    }
    else
    {
        bool reset = false;
        if ((flags & 0x200) != 0)
        {
            if (animation != 0x46)
            {
                actor.pose.animation = 0x46;
                reset = true;
            }
        }
        else if (animation == 0x46 || (animation == 0x3f && (actor.event_flags & 0x10) != 0))
        {
            actor.pose.animation = 0x13;
            reset = true;
        }
        if (reset)
        {
            uint32 anim_flags = actor.event_flags;
            actor.pose.frame = 0;
            actor.model_idx = 0;
            actor.event_flags = anim_flags & 0xffffffef;
        }
    }
    this->TryReboundFromContact(event_slot);
    this->TryLand(event_slot, controls);
    this->TryStartDustSlide(event_slot);
    this->TryAttack(event_slot, controls);
    if ((player_motion.ability_flags & 0x200) == 0)
        this->TryAerialAttack(event_slot, controls);
    this->TryGrabLedge(event_slot, frame);
    this->UpdateAirborneModelSwitch(event_slot, controls);
    sint32 duration = this->asset.runtime.jump.delay;
    sint32 minimum = this->asset.runtime.tuning.physics.jump_delay;
    if (duration < minimum || player_motion.action == 0x200)
        this->TryJump(event_slot, controls);
    counter = (uint16)this->asset.runtime.jump.delay + 1;
    this->asset.runtime.jump.delay = (sint16)(counter);
    this->TryEnterWater(event_slot, counter);
    if (player_motion.mode == 0 && player_motion.action == 0x40)
        return 0x40;
    uint32 result = player_motion.ability_flags & 0xfffffff7;
    player_motion.ability_flags = result;
    this->asset.runtime.interactions.movement_timer = (sint16)(0);
    actor.model_idx = 0;
    return result;
}

uint32 PlayerLifecycle::UpdateIdle(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007a2fc, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 mode = game_progress.transition_remaining;
    if (mode != 0)
    {
        if (mode - 6 < 0x22)
        {
            return this->LookTowardCamera(game_progress.level_bindings.player);
        }
        ObjectSlot *player = game_progress.level_bindings.player;
        return player_lifecycle.UpdatePlayerLook(player, 0, 0, 500, 0x40);
    }
    if (this->asset.runtime.movement.input_heading != 0 && (sint32)(sint16)game_progress.play_mode == 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 2;
        actor.pose.animation = 8;
        actor.pose.frame = 0;
    }
    else if ((actor.event_flags & 0x10) != 0)
    {
        uint32 animation = (uint8)this->asset.runtime.equipment.prev_anim;
        actor.pose.animation = (uint16)animation;
        uint32 previous = (uint32)(sint32)this->asset.runtime.equipment.prev_anim;
        uint32 attempts = 4;
        if (animation == previous)
        {
            while (attempts != 0)
            {
                sint32 roll = (sint32)game_random.Next() % 100;
                animation = this->asset.SelectIdleAnimation(roll);
                actor.pose.animation = (uint16)animation;
                previous = (uint32)(sint32)this->asset.runtime.equipment.prev_anim;
                --attempts;
                if (animation != previous)
                    break;
            }
        }
        if (attempts == 0)
        {
            animation = (uint8)this->asset.runtime.equipment.prev_anim;
            actor.pose.animation = (uint16)animation;
        }
        if ((actor.flags & 0x200) == 0 && actor.pose.animation == 6)
            actor.pose.animation = 0;
        if (voice_stream.phase == 3)
            actor.pose.animation = 0;
        animation = actor.pose.animation;
        this->asset.runtime.equipment.prev_anim = (sint16)(animation);
    }
    this->TryBeginFall(event_slot);
    this->TryJump(event_slot, controls);
    this->TryAttack(event_slot, controls);
    this->TryStartPtbugGrab(event_slot, controls);
    this->TryCrouch(event_slot, controls);
    this->TryStartDustSlide(event_slot);
    uint32 result = actor.flags & 0x100;
    if (result == 0)
        result = this->TryIdleWithoutSupportFlag(event_slot);
    this->TryEnterWater(event_slot, result);
    return this->TryApproachTv(event_slot, frame);
}

uint32 PlayerLifecycle::TryJump(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007cd24, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    uint32 result = this->CanJump(event_slot);
    if (result == 0)
        return result;
    if ((controls->pressed & 0x80) != 0)
    {
        if ((player_motion.flags & 0x200) != 0)
        {
            uint32 count = (uint16)this->asset.runtime.tuning.speed.count;
            motion_state.speed_idx = (sint16)(count - 1);
        }
        else
        {
            sint32 current = motion_state.speed_idx;
            sint32 minimum = this->asset.runtime.tuning.speed.jump_minimum;
            uint32 raw_minimum = (uint16)this->asset.runtime.tuning.speed.jump_minimum;
            if (current < minimum)
                motion_state.speed_idx = (sint16)(raw_minimum);
        }
        uint32 index = (uint32)(sint32)motion_state.speed_idx;
        const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
        uint32 value = (uint16)table[(sint32)index];
        motion_state.speed_counter = (sint16)(value - 1);
        index = (uint32)(sint32)motion_state.speed_idx;
        const PlayerSpeedCurve &jump = this->asset.active_speeds->jump;
        value = (uint32)(sint32)jump[(sint32)index];
        player_motion.velocity[2] = value;
        if ((controls->held & 0x800) != 0 && player_motion.action == 4)
            this->BeginLowJump(event_slot);
        else
            this->BeginJump(event_slot);
    }
    uint32 flags = this->asset.runtime.events.flags;
    result = flags & 1;
    if (result != 0)
    {
        this->asset.runtime.events.flags = flags & 0xfffffffe;
        this->BeginJump(event_slot);
        uint32 speed = this->asset.runtime.events.jump_speed;
        result = (sint32)speed < 0x100 ? 1 : 0;
        if (result != 0)
            speed = 0x100;
        player_motion.velocity[2] = speed;
    }
    return result;
}

uint32 PlayerLifecycle::TryBeginFall(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007ce9c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if ((motion_state.flags & 1) != 0)
        return 0x40;
    player_motion.action = 0x40;
    actor.pose.animation = 0x13;
    actor.pose.frame = 0;
    uint32 flags = motion_state.flags;
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    this->asset.runtime.body.jump_height = (sint16)(position);
    if ((flags & 0x100) != 0)
        this->asset.runtime.jump.delay = (sint16)(0);
    else
    {
        uint32 value = (uint16)this->asset.runtime.tuning.physics.jump_delay;
        this->asset.runtime.jump.delay = (sint16)(value);
    }
    motion_state.phase = (sint16)(0);
    uint32 result = player_motion.ability_flags & 0xfffffff7;
    player_motion.ability_flags = result;
    return result;
}

uint32 PlayerLifecycle::TryStopMoving(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007cf04, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    bool stop = false;
    if ((controls->pressed & 0x8e0) == 0)
        stop = (controls->held & 0x8000000f) == 0;
    if (!stop)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        stop = (player->state.render.flags & 0x100) != 0;
        if (!stop)
            stop = (sint32)(sint16)game_progress.play_mode == 4;
    }
    if (stop)
    {
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
    }
    return 1;
}

uint32 PlayerLifecycle::TryAttack(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d0d0, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((controls->pressed & 0x20) == 0)
        return 0;
    uint32 kind = player_motion.mode;
    if (kind == 0)
    {
        uint32 animation = (player_motion.action & 6) != 0 ? 0x1a : 0xb;
        actor.pose.animation = (uint16)animation;
    }
    else if (kind == 1)
        actor.pose.animation = 0xf;
    else if (kind == 3)
        actor.pose.animation = 0x40;
    costume_state.RestoreFirstModelPart();
    player_motion.action = 0x10;
    uint32 result = player_motion.flags;
    actor.pose.frame = 0;
    result &= 0xfffffff7;
    uint32 count = player_motion.attack_count;
    result &= 0xfffeffff;
    player_motion.flags = result;
    player_motion.attack_count = count + 1;
    return result;
}

uint32 PlayerLifecycle::TryStartPtbugGrab(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d190, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((controls->pressed & 0x40) == 0 && (player_motion.flags & 0x800) == 0)
        return 0x22;
    actor.pose.animation = 0x22;
    player_motion.action = 0x100000;
    uint32 result = player_motion.flags;
    actor.pose.frame = 0;
    result &= 0xfffff7ff;
    player_motion.flags = result;
    this->asset.runtime.models.look_yaw = (sint16)(0);
    this->asset.runtime.water.look_pitch = (sint16)(0);
    return result;
}

uint32 PlayerLifecycle::TryAerialAttack(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d1e8, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 result = controls->pressed & 0x80;
    if (result == 0)
        return result;
    if ((player_motion.flags & 0x8000) != 0)
        return 0x20;
    uint32 count = player_motion.attack_count;
    player_motion.action = 0x20;
    actor.pose.animation = 0x19;
    uint32 flags = player_motion.flags;
    actor.pose.frame = 0;
    player_motion.attack_count = count + 1;
    result = flags & 0xfffffff7;
    player_motion.flags = result;
    return result;
}

uint32 PlayerLifecycle::TryCrouch(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d244, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((controls->pressed & 0x800) == 0)
        return 0;
    if ((player_motion.flags & 0x8000) != 0)
        return 0x1000;
    player_motion.action = 0x1000;
    actor.pose.animation = 0x1b;
    actor.pose.frame = 0;
    return 0x1b;
}

uint32 PlayerLifecycle::TryApproachTv(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007d7a8, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x18;
    uint32 result = this->asset.runtime.movement.flags & 1;
    if (result == 0)
        return result;
    result = player_motion.flags & 0x2000000;
    if (result == 0)
        return result;
    player_motion.action = 0x10000000;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    this->asset.runtime.models.look_yaw = (sint16)(0);
    voice_stream.Request(0x118, 0);
    return game_progress.camera_modes.Request(8, frame);
}

uint32 PlayerLifecycle::TryLand(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d818, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if ((motion_state.flags & 1) != 0)
    {
        actor.pose.frame = 0;
        bool active = (controls->pressed & 0x8e0) != 0;
        if (!active)
            active = (controls->held & 0x8000000f) != 0;
        if (active)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            active = (player->state.render.flags & 0x100) == 0;
        }
        if (active || motion_state.input_heading != 0)
        {
            player_motion.action = 2;
            actor.pose.animation = 8;
        }
        else
        {
            player_motion.action = 0x200;
            sint32 origin = this->asset.runtime.body.jump_height;
            sint32 z = actor.pose.pos.xyz.z;
            if (origin - z < 0x401)
                actor.pose.animation = 0x14;
            else
            {
                actor.pose.animation = 0x25;
                pad_vibration.StartEffect(0, 1, 0xffffffff, 0x1000, 8, false);
            }
        }
        actor.SpawnPlayerRadialEffects();
        uint32 result = motion_state.flags & 0x100;
        if (result != 0)
            return result;
        sint32 x = actor.pose.pos.xyz.x;
        sint32 old_x = this->asset.runtime.jump.origin.xyz.x;
        uint32 delta_x = (uint32)(x - old_x);
        uint32 square_x = delta_x * delta_x;
        sint32 y = actor.pose.pos.xyz.y;
        sint32 old_y = this->asset.runtime.jump.origin.xyz.y;
        uint32 delta_y = (uint32)(y - old_y);
        uint32 square_y = delta_y * delta_y;
        uint32 root = FixedSquareRoot12(square_x + square_y);
        result = (uint32)((sint32)root >> 6);
        this->asset.runtime.equipment.jump_distance = (sint16)(result);
        return result;
    }
    sint32 z = actor.pose.pos.xyz.z;
    sint32 origin = this->asset.runtime.jump.origin.xyz.z;
    sint32 maximum = this->asset.runtime.jump.peak_height;
    sint32 delta = z - origin;
    uint32 result = maximum < delta ? 1 : 0;
    if (result != 0)
        this->asset.runtime.jump.peak_height = (sint16)((uint32)delta);
    return result;
}

uint32 PlayerLifecycle::TryStartContactWalk(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007d99c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    if ((this->asset.runtime.movement.flags & 2) == 0 && (this->asset.runtime.events.flags & 8) == 0)
        return 0;
    if ((player_motion.flags & 0x8000) != 0)
        return 0x400;
    player_motion.action = 0x400;
    ObjectSlot::Checked(event_slot).state.render.pose.animation = 0x18;
    return 0x18;
}

uint32 PlayerLifecycle::TryReboundFromContact(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007d9ec, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = player_motion.ability_flags;
    uint32 result = flags & 1;
    if (result != 0)
        return result;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    result = motion_state.flags & 2;
    if (result == 0)
        return result;
    sint32 x = actor.pose.pos.xyz.x;
    SegmentMatrixSlot matrix = actor.matrices;
    sint32 old_x = this->asset.runtime.jump.origin.xyz.x;
    sint32 matrix_x = (sint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[0][1];
    uint32 product_x = (uint32)(x - old_x) * (uint32)matrix_x;
    sint32 old_y = this->asset.runtime.jump.origin.xyz.y;
    sint32 y = actor.pose.pos.xyz.y;
    sint32 matrix_y = (sint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[1][1];
    uint32 product_y = (uint32)(y - old_y) * (uint32)matrix_y;
    sint32 projection = (sint32)(product_x + product_y) >> 12;
    sint32 maximum = this->asset.runtime.tuning.speed.maximum_idx;
    sint32 current = motion_state.speed_idx;
    result = projection < -0x100 ? 1 : 0;
    if (current < maximum - 1 || result == 0)
        return result;
    sint32 timer = this->asset.runtime.interactions.movement_timer;
    result = flags & 8;
    if (timer < 0x1f)
        return result;
    if (result != 0)
        return 0x08000000;
    player_motion.action = 0x08000000;
    actor.pose.animation = 0x30;
    actor.pose.frame = 0;
    uint32 raw_x = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[0][1];
    sint32 normal_x = (sint32)(raw_x << 16) >> 22;
    motion_state.velocity.xyz.x = (sint16)((uint32)normal_x);
    matrix = actor.matrices;
    uint32 raw_y = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[1][1];
    raw_x = (uint16)motion_state.velocity.xyz.x;
    motion_state.velocity.xyz.z = (sint16)(0);
    motion_state.acceleration.xyz.z = (sint16)(0);
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    sint32 normal_y = (sint32)(raw_y << 16) >> 22;
    uint32 vel_x = 0 - (uint32)((sint32)(raw_x << 16) >> 20);
    motion_state.velocity.xyz.y = (sint16)((uint32)normal_y);
    uint32 vel_y = 0 - (uint32)((sint32)((uint32)normal_y << 16) >> 20);
    motion_state.acceleration.xyz.x = (sint16)(vel_x);
    result = this->asset.runtime.tuning.rot_commands;
    motion_state.acceleration.xyz.y = (sint16)(vel_y);
    this->asset.rots.commands[0].y = (sint16)(0);
    return result;
}

uint32 PlayerLifecycle::TryIdleWithoutSupportFlag(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007db14, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((this->asset.runtime.movement.flags & 0x10) != 0)
        return 0x80000;
    ObjectSlot::Checked(event_slot).state.behavior.player.action = 0x80000;
    actor.pose.frame = 0;
    actor.pose.animation = 0x21;
    return 0x21;
}

uint32 PlayerLifecycle::TryStartDustSlide(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007db40, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((this->asset.runtime.movement.flags & 0x40) == 0)
        return 0;
    if ((player_motion.flags & 0x8000) != 0)
        return 0x800;
    player_motion.action = 0x800;
    actor.pose.animation = 0x17;
    actor.pose.frame = 0;
    return 0x17;
}

uint32 PlayerLifecycle::TryEnterWater(ObjectSlot *event_slot, uint32 no_surface_result)
{
    FUNCTION_MARKER(0x8007db80, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 face = actor.surface.face;
    if (!actor.surface.Present())
        return no_surface_result;
    uint32 result = actor.render_flags & 1;
    if (result != 0)
        return result;
    result = player_motion.velocity[2];
    if ((sint32)result > 0)
        return result;
    sint32 height = actor.terrain_pos.xyz.z;
    sint32 offset = this->asset.runtime.swimming.entry_depth;
    sint32 previous = actor.ground_pos.xyz.z;
    sint32 threshold = height - offset;
    if (previous >= threshold)
    {
        if (actor.pose.pos.xyz.z >= threshold)
            return 0;
    }
    uint32 material = level_res.CollisionFace(face).material;
    uint32 flags = game_progress.level_bindings.Level().SurfaceMaterial(material).flags;
    if ((flags & 0x40) != 0)
        return 2;
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    player_motion.mode = 2;
    player_motion.action = 1;
    actor.pose.animation = 0x39;
    actor.pose.frame = 0;
    player_motion.velocity[2] = 0xffffffc4;
    this->asset.runtime.travel.water_height = (sint16)(position);
    return 0xffffffc4;
}

uint32 PlayerLifecycle::TrackLookTarget(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007e270, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot *linked = this->objects.look_target;
    uint32 motion = ObjectSlot::Checked(event_slot).state.behavior.player.action;
    if (linked == 0 || motion == 0x100000 || motion == 0x8000)
    {
        if (motion == 0x8000)
        {
            this->asset.runtime.water.look_pitch = (sint16)(0);
            this->asset.runtime.models.look_yaw = (sint16)(0);
        }
        return 0x8000;
    }
    const ObjectPose &target_pose = linked->state.render.pose;
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    uint32 target_pos = (uint16)target_pose.pos.xyz.x;
    uint16 direction[3];
    direction[0] = (uint16)(target_pos - position);
    position = (uint16)actor.pose.pos.xyz.y;
    target_pos = (uint16)target_pose.pos.xyz.y;
    direction[2] = 0;
    direction[1] = (uint16)(target_pos - position);
    uint32 y = (uint32)(sint16)direction[1];
    uint32 x = (uint32)(sint16)direction[0];
    uint32 angle = Atan2(y, x);
    uint32 orientation = (uint16)actor.pose.angles.euler.z;
    uint32 yaw = (angle - (orientation - 0x400)) & 0xfff;
    if (yaw >= 0x800)
        yaw |= 0xf000;
    uint32 length = EstimateVectorLength(direction);
    position = (uint16)actor.pose.pos.xyz.z;
    target_pos = (uint16)target_pose.pos.xyz.z;
    uint32 z = target_pos - position;
    uint32 vertical = (uint32)((sint32)(z << 16) >> 16);
    direction[2] = (uint16)z;
    angle = Atan2(vertical, length);
    uint32 pitch = angle & 0xfff;
    if (pitch >= 0x800)
        pitch |= 0xf000;
    length = EstimateVectorLength(direction);
    if ((sint32)length >= 2501)
    {
        pitch = 0;
        yaw = 0;
    }
    yaw = (uint32)((sint32)(yaw << 16) >> 16);
    pitch = (uint32)((sint32)(pitch << 16) >> 16);
    player_lifecycle.UpdatePlayerLook(event_slot, yaw, pitch, 0x80, 0x20);
    length = EstimateVectorLength(direction);
    uint32 result = (sint32)length < 2501 ? 1 : 0;
    if (result == 0)
    {
        result = (uint32)(sint32)this->asset.runtime.models.look_yaw;
        if (result == 0)
        {
            result = (uint32)(sint32)this->asset.runtime.water.look_pitch;
            if (result == 0)
                this->objects.look_target = 0;
        }
    }
    return result;
}

uint32 PlayerLifecycle::LookTowardCamera(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007e444, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 x = (uint32)(sint32)game_progress.camera_aim.position.xyz.x - (uint32)(sint32)actor.pose.pos.xyz.x;
    uint32 y = (uint32)(sint32)game_progress.camera_aim.position.xyz.y - (uint32)(sint32)actor.pose.pos.xyz.y;
    uint32 angle = Atan2(y, x);
    uint32 orientation = (uint16)actor.pose.angles.euler.z;
    uint32 yaw = (angle - (orientation - 0x400)) & 0xfff;
    if (yaw >= 0x800)
        yaw |= 0xf000;
    yaw = (uint32)((sint32)(yaw << 16) >> 16);
    return player_lifecycle.UpdatePlayerLook(event_slot, yaw, 0, 0x80, 0x800);
}

uint32 PlayerLifecycle::ReadStickHeading(GameControllerRecord &controls, ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007f2d0, "SLUS_008.06");
    PlayerMotion &player_motion = slot.state.behavior.player;
    if ((slot.state.render.flags & 0x100) != 0)
    {
        controls.axis_x = 0;
        controls.axis_y = 0;
    }
    uint32 y = controls.axis_y;
    if (y == 0 && controls.axis_x == 0)
        return 0;
    uint32 x = controls.axis_x;
    uint32 angle = AngleFromXY(0 - y, x) + 0x400;
    if ((angle << 16) == 0)
        angle = 0x1000;
    y = controls.axis_y;
    uint32 squared_y = y * y;
    x = controls.axis_x;
    uint32 squared_x = x * x;
    if ((sint32)(squared_y + squared_x) < 0x2400)
    {
        uint32 flags = player_motion.flags;
        player_motion.flags = flags | 0x20;
    }
    uint32 flags = game_progress.mapped_controls[0].buttons.held;
    game_progress.mapped_controls[0].buttons.held = flags | 0x80000000;
    return (uint32)((sint32)(angle << 16) >> 16);
}

uint32 PlayerLifecycle::UpdateSteering(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007f3c0, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerHeading &facing = motion_state.heading;
    uint32 heading = 0;
    uint32 input_heading = this->ReadStickHeading(game_progress.raw_controls[0], ObjectSlot::Checked(event_slot));
    if ((player_motion.action & 0xfed0b100) != 0)
    {
        uint32 orientation = this->asset.runtime.tuning.rot_commands;
        motion_state.input_heading = (sint16)(0);
        motion_state.movement_heading = (sint16)(0);
        this->asset.rots.commands[0].y = (sint16)(0);
        return orientation;
    }
    if ((input_heading << 16) != 0)
        heading = input_heading + game_progress.InputCameraHeading();
    if (player_motion.action == 0x800)
    {
        PlayerContactProbe *scratch = &this->ActiveProbe();
        uint32 scale = (uint32)(sint32)this->asset.runtime.tuning.physics.steering_scale;
        ComputeSlopeMovement(scratch->normal.component, this->asset.runtime.body.slope_vector.component, scale);
        scratch = &this->ActiveProbe();
        this->asset.runtime.body.slope_vector.xyz.z = (sint16)(0);
        if (scratch->normal.xyz.z < 0xffa)
        {
            uint32 x = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.x;
            uint32 y = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.y;
            uint32 root = FixedSquareRoot12((x * x + y * y) << 12);
            y = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.y;
            x = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.x;
            uint32 length = (uint32)((sint32)root >> 13);
            uint32 direction = AngleFromXY(y, x) + 0x400;
            uint32 short_heading = (uint32)((sint32)(heading << 16) >> 16);
            if (short_heading != 0)
            {
                direction = (uint32)((sint32)(direction << 16) >> 16);
                uint32 difference = AngleDifference(short_heading, direction);
                bool negative = (sint32)(difference << 16) < 0;
                difference = AngleDifference(short_heading, direction);
                if (negative)
                    difference = 0 - difference;
                uint32 angle = short_heading - 0x400;
                this->asset.runtime.body.slope_angle = (sint16)(difference);
                uint32 cosine = FixedCosine(angle);
                uint32 product = cosine * length;
                x = (uint16)this->asset.runtime.body.slope_vector.xyz.x;
                this->asset.runtime.body.slope_vector.xyz.x = (sint16)(x + (uint32)((sint32)product >> 12));
                uint32 sine = FixedSine(angle);
                product = sine * length;
                y = (uint16)this->asset.runtime.body.slope_vector.xyz.y;
                this->asset.runtime.body.slope_vector.xyz.y = (sint16)(y + (uint32)((sint32)product >> 12));
            }
            else
                this->asset.runtime.body.slope_angle = (sint16)(0);
            y = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.y;
            x = (uint32)(sint32)this->asset.runtime.body.slope_vector.xyz.x;
            heading = AngleFromXY(y, x) + 0x400;
        }
        else
            this->asset.runtime.body.slope_angle = (sint16)(0x1000);
    }
    uint32 motion;
    uint32 short_heading = (uint32)((sint32)(heading << 16) >> 16);
    if (short_heading != 0)
    {
        bool camera_heading = player_motion.mode == 1;
        if (!camera_heading)
        {
            camera_heading = (motion_state.flags & 1) == 0;
            if (!camera_heading)
            {
                motion = player_motion.action;
                camera_heading = motion == 0x10;
            }
        }
        if (camera_heading)
        {
            uint32 mode = game_progress.camera_modes.ViewMode();
            bool fixed_heading = mode == 1 && player_motion.mode == 1;
            if (fixed_heading)
            {
                uint32 fixed = game_progress.camera_matrices.SurfaceActive();
                facing.requested = (sint16)((fixed != 0 ? input_heading : heading) + 0x1000);
                motion = player_motion.action;
            }
            else
            {
                motion = player_motion.action;
                if (motion != 0x40000)
                {
                    uint32 target = heading + 0x1000;
                    if ((player_motion.ability_flags & 8) != 0 && player_motion.mode == 0 && motion == 0x40)
                        target = (uint16)facing.current;
                    facing.requested = (sint16)(target);
                    motion = player_motion.action;
                }
            }
        }
        else
        {
            if ((motion & 0xc16) != 0)
            {
                uint32 maximum = (uint32)(sint32)motion_state.speed_limit;
                uint32 minimum = (uint32)(sint32)motion_state.speed_counter;
                uint32 addition = (uint32)(sint32)motion_state.speed_phase;
                uint32 factor = (uint32)(sint32)motion_state.speed_interval;
                uint32 product = (maximum - minimum + addition) * factor;
                uint32 step = (uint32)((sint32)(product << 16) >> 16);
                StepTowardAngle(facing.requested, short_heading, step);
                uint32 target = (uint16)facing.requested;
                facing.requested = (sint16)(target + 0x1000);
            }
            motion = player_motion.action;
            if (motion == 0x80000)
            {
                facing.requested = (sint16)(heading);
                motion = player_motion.action;
            }
        }
    }
    else
        motion = player_motion.action;
    if (motion != 0x40 && (motion_state.flags & 1) != 0)
    {
        uint32 target = (uint16)facing.requested;
        facing.current = (sint16)(target);
    }
    else if ((player_motion.ability_flags & 8) != 0 && player_motion.mode == 0 && player_motion.action == 0x40)
    {
        PlayerSteering &steering = this->asset.runtime.travel.steering;
        short_heading = (uint32)((sint32)(heading << 16) >> 16);
        uint32 target = 0;
        if (short_heading != 0)
        {
            uint32 current = (uint32)(sint32)facing.current;
            uint32 difference = AngleDifference(current, short_heading);
            sint32 numerator = steering.lean_scale;
            sint32 denominator = motion_state.speed_limit;
            sint32 quotient = denominator != 0 ? numerator / denominator : (numerator < 0 ? 1 : -1);
            uint32 factor = (uint32)(sint32)motion_state.speed_counter;
            uint32 product = factor * (uint32)quotient;
            target = 0 - difference;
            sint32 limit = (sint32)(product << 16) >> 16;
            if ((sint32)(product << 16) < (sint32)(target << 16))
                target = product;
            if (((sint32)(target << 16) >> 16) < -limit)
                target = 0 - product;
            target = (uint32)((sint32)((0 - target) << 16) >> 16);
        }
        sint16 &lean = this->asset.rots.commands[0].y;
        StepToward(lean, target, (uint32)steering.lean_step);
        if (short_heading != 0)
            StepTowardAngle(facing.current, short_heading, (uint32)steering.turn_step);
    }
    else
    {
        uint32 target = (uint32)(sint32)facing.requested;
        StepTowardAngle(facing.current, target, 0x80);
    }
    if ((motion_state.flags & 1) != 0 && (player_motion.action & 0x1028613) == 0)
    {
        uint32 current = (uint32)(sint32)facing.current;
        short_heading = (uint32)((sint32)(heading << 16) >> 16);
        uint32 difference = AngleDifference(current, short_heading);
        sint32 denominator = motion_state.speed_limit;
        sint32 quotient = denominator != 0 ? 300 / denominator : -1;
        uint32 factor = (uint32)(sint32)motion_state.speed_counter;
        uint32 product = factor * (uint32)quotient;
        uint32 target = 0 - difference;
        sint32 limit = (sint32)(product << 16) >> 16;
        if ((sint32)(product << 16) < (sint32)(target << 16))
            target = product;
        if (((sint32)(target << 16) >> 16) < -limit)
            target = 0 - product;
        this->asset.rots.commands[0].y = (sint16)(0 - target);
    }
    else if ((player_motion.ability_flags & 8) == 0)
    {
        this->asset.rots.commands[0].y = (sint16)(0);
    }
    uint32 result = motion_state.flags & 1;
    if (result != 0)
    {
        result = (uint32)(sint32)motion_state.input_heading;
        if (result != 0)
        {
            result = (uint16)motion_state.last_input_heading;
            motion_state.prev_input_heading = (sint16)(result);
        }
        motion_state.last_input_heading = (sint16)(input_heading);
    }
    motion_state.input_heading = (sint16)(input_heading);
    motion_state.movement_heading = (sint16)(heading);
    return result;
}

uint32 PlayerLifecycle::MovePlayerRelativeToCamera(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007fa24, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    MATRIX *camera_matrix = game_progress.camera_matrices.ActiveRotation();
    SVECTOR input_vector = {0};
    SVECTOR output_vector = {0};
    uint32 index = 0;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    bool active = motion_state.input_heading != 0;
    if (!active)
    {
        active = (player_motion.ability_flags & 8) != 0 && player_motion.mode == 0 && player_motion.action == 0x40;
        if (!active)
            active = (player_motion.action & 0x40900) != 0;
    }
    if (!active)
        return ObjectSlot::Checked(event_slot).ApplyPlayerHorizontalDrag();
    if ((player_motion.action & 0xcdc0f000) != 0)
        return ObjectSlot::Checked(event_slot).ApplyPlayerHorizontalDrag();
    sint32 maximum = this->asset.runtime.travel.speed_cap;
    uint32 raw_maximum = (uint16)this->asset.runtime.travel.speed_cap;
    if (maximum != 0x1000)
    {
        if (maximum < motion_state.speed_counter)
            motion_state.speed_counter = (sint16)(raw_maximum);
        this->asset.runtime.travel.speed_cap = (sint16)(0x1000);
    }
    uint32 flags = this->asset.runtime.events.flags;
    if ((flags & 2) != 0)
    {
        index = (uint16)this->asset.runtime.events.speed_idx;
        const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
        this->asset.runtime.events.flags = flags & 0xfffffffd;
        motion_state.speed_idx = (sint16)(index);
        uint32 value = (uint16)table[(sint16)index];
        motion_state.speed_counter = (sint16)(value - 1);
    }
    else
    {
        const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
        sint32 speed = motion_state.speed_counter;
        sint32 limit = table[0];
        if (speed >= limit)
        {
            do
            {
                ++index;
                limit = table[(sint16)index];
            } while (speed >= limit);
        }
    }
    if ((player_motion.ability_flags & 8) != 0)
    {
        PlayerSteering &steering = this->asset.runtime.travel.steering;
        uint32 speed = (uint16)steering.speed;
        input_vector.vy = (sint16)(0 - speed);
        uint32 target;
        if (motion_state.input_heading != 0)
        {
            uint32 move_heading = (uint32)(sint32)motion_state.movement_heading;
            uint32 requested_heading = (uint32)(sint32)motion_state.heading.requested;
            uint32 difference = AngleDifference(move_heading, requested_heading);
            bool negative = (sint32)(difference << 16) < 0;
            move_heading = (uint32)(sint32)motion_state.movement_heading;
            requested_heading = (uint32)(sint32)motion_state.heading.requested;
            difference = AngleDifference(move_heading, requested_heading);
            if (negative)
                difference = 0 - difference;
            sint32 mag = (sint32)(difference << 16) >> 16;
            if (mag < 0x200)
                target = (uint32)(sint32)steering.straight_speed;
            else if (mag < 0x601)
                target = (uint32)(sint32)steering.cruising_speed;
            else
                target = (uint32)(sint32)steering.sharp_speed;
        }
        else
            target = (uint32)(sint32)steering.cruising_speed;
        uint32 step = (uint32)(sint32)steering.speed_step;
        StepToward(steering.speed, target, step);
        motion_state.speed_idx = (sint16)(index);
    }
    else
    {
        const PlayerSpeedCurve &table = this->asset.active_speeds->horizontal;
        uint32 value = (uint16)table[(sint16)index];
        input_vector.vy = (sint16)(0 - value);
        motion_state.speed_idx = (sint16)(index);
    }
    if (player_motion.action == 0x40000)
    {
        sint32 speed = input_vector.vy;
        sint32 scale = this->asset.runtime.tuning.physics.speed_scale;
        input_vector.vy = (sint16)((speed * scale) >> 12);
    }
    if ((player_motion.flags & 0x40) != 0)
    {
        sint32 speed = input_vector.vy;
        sint32 scale = this->asset.runtime.body.speed_scale;
        input_vector.vy = (sint16)((speed * scale) >> 12);
    }
    if (this->asset.runtime.interactions.countdown != 0)
    {
        sint32 speed = input_vector.vy;
        input_vector.vy = (sint16)((speed * 5461) >> 12);
    }
    MATRIX local_matrix = {0};
    SetIdentityRotation(local_matrix);
    uint32 angle = (uint32)(sint32)motion_state.heading.requested;
    RotateMatrixRowsZ(angle, local_matrix);
    MulMatrix0(camera_matrix, &local_matrix, &local_matrix);
    ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
    const sint16 displacement[3] = {output_vector.vx, output_vector.vy, output_vector.vz};
    PlayerTravel &travel = this->asset.runtime.travel;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        travel.displacement.component[axis] = displacement[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 position = (sint32)actor.pose.pos.component[axis] + displacement[axis];
        if (position > 30167)
            position = 30167;
        if (position < -30168)
            position = -30168;
        actor.pose.pos.component[axis] = (sint16)position;
    }
    return ObjectSlot::Checked(event_slot).ApplyPlayerHorizontalDrag();
}

uint32 PlayerLifecycle::UpdateSpeedIndex(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007fe80, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    sint32 moving = motion_state.input_heading;
    uint32 motion = player_motion.action;
    if (moving != 0 && (motion & 0xcc400800) == 0 && (sint32)(sint16)game_progress.play_mode == 0)
    {
        if ((motion & 0x402) != 0 && (motion_state.flags & 2) != 0)
        {
            const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
            motion_state.speed_idx = (sint16)(4);
            uint32 value = (uint16)table[4];
            motion_state.speed_counter = (sint16)(value);
        }
        else
        {
            sint32 maximum = motion_state.speed_limit;
            sint32 current = motion_state.speed_counter;
            uint32 next = (uint16)motion_state.speed_counter + 1;
            if (current < maximum - 1)
                motion_state.speed_counter = (sint16)(next);
            if ((player_motion.flags & 0x20) != 0)
            {
                uint32 count = (uint16)this->asset.runtime.tuning.speed.count;
                const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
                sint32 middle = (sint16)count >> 1;
                sint32 cur_speed = motion_state.speed_counter;
                sint32 limit = table[middle];
                uint32 raw_limit = (uint16)table[middle];
                if (cur_speed + 1 >= limit)
                    motion_state.speed_counter = (sint16)(raw_limit - 1);
            }
        }
    }
    else
    {
        if ((motion & 0x17) != 0 && motion != 0x40000)
        {
            motion_state.speed_counter = (sint16)(0);
            motion_state.speed_idx = (sint16)(0);
        }
        else
        {
            motion = player_motion.action;
            if (motion != 0x100)
                goto slope;
            sint32 current = motion_state.speed_counter;
            sint32 deceleration = this->asset.runtime.tuning.speed.deceleration;
            uint32 raw_cur = (uint16)motion_state.speed_counter;
            uint32 raw_deceleration = (uint16)this->asset.runtime.tuning.speed.deceleration;
            if (deceleration < current)
                motion_state.speed_counter = (sint16)(raw_cur - raw_deceleration);
            else
            {
                motion_state.speed_counter = (sint16)(0);
                motion_state.speed_idx = (sint16)(0);
            }
        }
    }
    motion = player_motion.action;
slope:
    if (motion != 0x800)
        return 0x1000;
    sint32 angle = this->asset.runtime.body.slope_angle;
    if (angle == 0x1000)
    {
        uint32 result = motion_state.speed_counter < 3 ? 1 : 0;
        if (result == 0)
            return result;
    }
    sint32 mag = angle < 0 ? -angle : angle;
    if (mag >= 0x439)
    {
        sint32 current = motion_state.speed_counter;
        uint32 raw_cur = (uint16)motion_state.speed_counter;
        if (current >= 3)
        {
            uint32 result = raw_cur - 1;
            if (current >= 4)
                motion_state.speed_counter = (sint16)(result);
            return result;
        }
    }
    sint32 maximum = motion_state.speed_limit;
    sint32 current = motion_state.speed_counter;
    uint32 result = (uint16)motion_state.speed_counter + 1;
    if (current < maximum - 1)
        motion_state.speed_counter = (sint16)(result);
    return result;
}
