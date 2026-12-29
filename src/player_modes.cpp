#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "costume_state.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "script_suspension.h"

uint32 PlayerLifecycle::ApplyPlayerImpulse(const ObjectTranslation &impulse, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006f55c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    PlayerMovement &motion_state = this->asset.runtime.movement;
    ObjectSlot *owner = this->objects.mount;
    if (owner == 0)
    {
        this->BeginKnockback();
        motion_state.velocity.xyz.x = (sint16)(0);
        motion_state.velocity.xyz.y = (sint16)(0);
        motion_state.velocity.xyz.z = (sint16)(0);
        motion_state.acceleration.xyz.x = (sint16)(0);
        motion_state.acceleration.xyz.y = (sint16)(0);
        motion_state.acceleration.xyz.z = (sint16)(0);
        uint32 value = (uint32)(sint16)impulse.axis[0];
        player = game_progress.level_bindings.player;
        ObjectSlot::Checked(player).state.behavior.player.velocity[0] = value;
        player = game_progress.level_bindings.player;
        value = (uint32)(sint16)impulse.axis[1];
        ObjectSlot::Checked(player).state.behavior.player.velocity[1] = value;
        player = game_progress.level_bindings.player;
        value = (uint32)(sint16)impulse.axis[2];
        ObjectSlot::Checked(player).state.behavior.player.velocity[2] = value;
    }
    else
    {
        ObjectEventHandler target = ObjectSlot::Checked(player).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(player, &game_progress, 0x7e2, impulse, frame);
    }
    return 1;
}

uint32 PlayerLifecycle::UpdateSurfaceHeading(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80072a4c, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 angle = this->ReadStickHeading(game_progress.raw_controls[0], ObjectSlot::Checked(event_slot));
    uint32 combined = 0;
    if ((angle << 16) != 0)
        combined = angle + game_progress.InputCameraHeading();
    uint32 result = combined << 16;
    if (result != 0)
    {
        uint32 mode = game_progress.camera_modes.ViewMode();
        uint32 next = combined + 0x1000;
        if (mode == 1)
        {
            if (game_progress.camera_matrices.SurfaceActive() != 0)
                next = angle + 0x1000;
        }
        motion_state.heading.requested = (sint16)(next);
        result = (uint16)motion_state.heading.requested;
        motion_state.heading.current = (sint16)(result);
    }
    motion_state.input_heading = (sint16)(angle);
    motion_state.movement_heading = (sint16)(combined);
    return result;
}

uint32 PlayerLifecycle::UpdateSurfaceMovement(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80072b0c, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    this->ApplySurfaceRotation(event_slot);
    if (player_motion.mode == 1)
    {
        if (player_motion.action == 0x01000000)
            this->ResumeMovementAfterAnimation(event_slot, controls);
        if ((player_motion.flags & 0x20000) == 0 && player_motion.action != 0x01000000)
        {
            this->UpdateSurfaceHeading(event_slot);
            this->UpdateSpeedIndex(event_slot);
            this->MovePlayerRelativeToCamera(event_slot);
            bool alternate = player_motion.action == 0x10;
            if (!alternate)
            {
                this->TryAttack(event_slot, controls);
                alternate = player_motion.action == 0x10;
            }
            if (alternate)
                this->UpdateAttack(event_slot, controls);
            else
            {
                uint32 animation = 0xe;
                if (motion_state.input_heading != 0 && (motion_state.flags & 0x400) == 0)
                    animation = 0xc;
                actor.pose.animation = (uint16)animation;
            }
        }
        uint32 flags = motion_state.flags;
        motion_state.flags = (uint16)(flags & 0xfbff);
        PlayerContactProbe *steering = &this->ActiveProbe();
        steering->prev_face = steering->face;
        steering->RememberNormal();
        this->ValidatePlayerContacts(event_slot, frame);
        player_lifecycle.TryLeaveSurface(event_slot, controls);
    }
    bool clear = this->ActiveProbe().normal.xyz.z < 0x200;
    uint32 flags = actor.event_flags;
    uint32 result = clear ? flags & 0xffffffbf : flags | 0x40;
    actor.event_flags = result;
    return result;
}

uint32 PlayerLifecycle::UpdateLookMode(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800760f4, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x20;
    uint32 motion = ObjectSlot::Checked(event_slot).state.behavior.player.action;
    if (motion == 1)
    {
        this->TryStartPtbugGrab(event_slot, controls);
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffeff;
    }
    else if (motion == 0x100000)
    {
        this->UpdatePtbugGrab(event_slot, frame);
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffeff;
    }
    if (game_progress.camera_modes.LookModeReady() != 0)
    {
        uint32 flags = actor.flags;
        uint32 result = flags | 0x800;
        actor.flags = result;
        ObjectSlot *mount = this->objects.mount;
        if (mount != 0)
        {
            flags = mount->state.render.flags;
            result = flags | 0x800;
            mount->state.render.flags = result;
        }
        return result;
    }
    if (game_progress.camera_modes.InLookMode() == 0)
    {
        uint32 result = this->LeaveLookMode(event_slot);
        script_suspension.saved_player_mode = 0;
        return result;
    }
    return this->TrackLookTarget(event_slot);
}

uint32 PlayerLifecycle::CanEnterLookMode(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007620C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 state = player->state.behavior.player.mode;
    if (state != 0)
        return 0;
    if ((this->asset.runtime.contact.flags & 2) != 0)
        return 0;
    if ((this->asset.runtime.movement.flags & 4) != 0)
        return 0;
    uint32 flags = player->state.behavior.player.action;
    if (flags == 1)
        return 1;
    if (flags != 0x80000000)
        return 0;
    ObjectSlot *mount = this->objects.mount;
    if (mount == 0)
        return 0;
    ObjectEventHandler target = mount->state.render.event_handler;
    if (target.Empty())
        return 0;
    return target.Invoke(mount, &game_progress, 2033, 0, frame) != 0 ? 1 : 0;
}

uint32 PlayerLifecycle::EnterLookMode(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800762C0, "SLUS_008.06");
    ObjectSlot::Checked(event_slot).state.behavior.player.mode = 6;
    ObjectSlot *linked = this->objects.mount;
    if (linked == 0)
        ObjectSlot::Checked(event_slot).state.render.pose.animation = 0;
    return PackedObjectIdentity::From(linked).identity;
}

uint32 PlayerLifecycle::LeaveLookMode(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800762f4, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = actor.flags;
    ObjectSlot::Checked(event_slot).state.behavior.player.mode = 0;
    uint32 result = flags & 0xfffff7ff;
    actor.flags = result;
    actor.rot_commands.Bind(asset.rots.commands);
    ObjectSlot *mount = this->objects.mount;
    if (mount != 0)
    {
        flags = mount->state.render.flags;
        result = flags & 0xfffff7ff;
        mount->state.render.flags = result;
    }
    return result;
}

uint32 PlayerLifecycle::FollowPlatformHeading(uint32 angle)
{
    FUNCTION_MARKER(0x80076cf8, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 result = (uint32)motion_state.input_heading;
    if (result != 0)
        return result;
    uint32 previous = (uint16)motion_state.platform_heading;
    uint32 base = (uint16)motion_state.contact_heading;
    result = angle - previous;
    uint32 adjusted = base + result;
    motion_state.heading.current = (sint16)(adjusted);
    player_lifecycle.default_slot.state.render.pose.angles.euler.z = (sint16)adjusted;
    return result;
}

uint32 PlayerLifecycle::SetCurrentAndRequestedHeading(ObjectSlot *event_slot, uint32 angle)
{
    FUNCTION_MARKER(0x800772d8, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 state = actor.private_data;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.heading.current = (sint16)(angle);
    motion_state.heading.requested = (sint16)(angle);
    actor.pose.angles.euler.z = (sint16)angle;
    return state;
}

uint32 PlayerLifecycle::BeginLowJump(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80078790, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    this->BeginJump(event_slot);
    player_motion.action = 0x40000;
    sint32 value = (sint32)player_motion.velocity[2];
    ObjectSlot::Checked(event_slot).state.render.pose.animation = 0x20;
    player_motion.velocity[2] = (uint32)(value >> 1);
    uint32 flags = player_motion.flags;
    uint32 result = flags & 0xfffffff7;
    player_motion.flags = result;
    return result;
}

uint32 PlayerLifecycle::QueryCameraMovement(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80078834, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    uint32 frame = guest_stack - 0x18;
    uint32 movement = player_motion.mode;
    uint32 state = ObjectSlot::Checked(event_slot).state.render.private_data;
    if (movement == 1)
        return 1;
    uint32 mode = player_motion.action;
    if (mode == 0x8000)
        return 1;
    ObjectSlot *mount = this->objects.mount;
    if (mount != 0)
    {
        ObjectEventHandler target = mount->state.render.event_handler;
        if (target.Empty())
            return 0;
        return target.Invoke(mount, &game_progress, 2035, 0, frame);
    }
    if (state == 0)
        return 0;
    uint32 flags = this->asset.runtime.movement.flags;
    return (flags & 0x80) != 0 ? 1 : 0;
}

uint32 PlayerLifecycle::UpdateCrouchAttack(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80078de8, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((actor.event_flags & 0x10) != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 0x1000;
        actor.pose.animation = 0x1d;
        actor.pose.frame = 0;
        return 0x1d;
    }
    uint32 value = costume_state.RestoreFirstModelPart();
    return value;
}

uint32 PlayerLifecycle::UpdateLowJump(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x80079594, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((actor.event_flags & 0x10) != 0)
    {
        actor.HoldLastAnimationFrame();
    }
    if ((this->asset.runtime.movement.flags & 4) != 0 || ((controls->pressed & 0x800) != 0 && (player_motion.ability_flags & 4) != 0))
    {
        uint32 height = (uint16)actor.pose.pos.xyz.z;
        player_motion.action = 0x40;
        actor.pose.animation = 0x13;
        actor.pose.frame = 0;
        this->asset.runtime.body.jump_height = (sint16)(height);
    }
    costume_state.RestoreFirstModelPart();
    this->TryReboundFromContact(event_slot);
    this->TryLand(event_slot, controls);
    uint32 result = this->TryStartDustSlide(event_slot);
    return this->TryEnterWater(event_slot, result);
}

uint32 PlayerLifecycle::UpdateCrouch(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007a5e8, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    if ((actor.event_flags & 0x10) != 0)
    {
        actor.pose.animation = 0x1d;
        actor.pose.frame = 0;
    }
    bool fallback = false;
    if ((controls->held & 0x800) == 0)
    {
        fallback = (game_progress.game_flags & 0x10) == 0;
    }
    if (!fallback)
        fallback = (player_motion.flags & 0x20000) != 0;
    if (fallback)
    {
        player_motion.action = 0x4000;
        actor.pose.animation = 0x1c;
        actor.pose.frame = 0;
    }
    this->TryCrouchAttack(event_slot, controls);
    this->TryBeginFall(event_slot);
    this->TryJump(event_slot, controls);
    uint32 motion = player_motion.action;
    if (motion != 0x1000)
        return 0x1000;
    uint32 result = this->asset.runtime.channels.col[2];
    uint32 key = (uint32)this->asset.runtime.body.sphere_height;
    CollisionSphere &sphere = *level_res.CollisionSpheres(level_res.Collision(result).spheres);
    sphere.SetPlayerBodySphere(key - 0x3a, 0x46);
    return result;
}

uint32 PlayerLifecycle::UpdateStandUp(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007a708, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((actor.event_flags & 0x10) != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        motion_state.speed_idx = (sint16)(0);
        motion_state.speed_counter = (sint16)(0);
    }
    return 1;
}

uint32 PlayerLifecycle::WaitForSupportFlag(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007ac3c, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((this->asset.runtime.movement.flags & 0x10) != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
        actor.pose.frame = 0;
        actor.pose.animation = 0;
    }
    this->TryJump(event_slot, controls);
    this->TryBeginFall(event_slot);
    uint32 result = this->TryStartPtbugGrab(event_slot, controls);
    return this->TryEnterWater(event_slot, result);
}

uint32 PlayerLifecycle::ResumeMovementAfterAnimation(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007acf0, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 result = actor.event_flags & 0x10;
    if (result == 0)
    {
        motion_state.speed_counter = (sint16)(0);
        motion_state.speed_idx = (sint16)(0);
        return result;
    }
    if (player_motion.mode == 1)
    {
        player_motion.action = 2;
        actor.pose.animation = 0xc;
        actor.pose.frame = 0;
        return 0xc;
    }
    player_motion.action = 2;
    player_motion.mode = 0;
    actor.pose.animation = 8;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    motion_state.input_heading = (sint16)(0);
    this->TryStopMoving(event_slot, controls);
    this->TryJump(event_slot, controls);
    this->TryAttack(event_slot, controls);
    this->TryCrouch(event_slot, controls);
    result = this->TryStartDustSlide(event_slot);
    return this->TryEnterWater(event_slot, result);
}

uint32 PlayerLifecycle::UpdateSpinningRecovery(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007afbc, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 angle = (uint16)actor.pose.angles.euler.z + 0x4b0;
    actor.pose.angles.euler.z = (sint16)angle;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 counter = (uint16)motion_state.phase;
    motion_state.heading.current = (sint16)(angle);
    sint32 limit = this->asset.runtime.interactions.scale_delay;
    counter += 1;
    motion_state.phase = (sint16)(counter);
    if ((sint16)counter != limit + 0x17)
        return 1;
    ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
    actor.pose.scale.xyz.z = (sint16)0x1000;
    motion_state.speed_idx = (sint16)(0);
    motion_state.speed_counter = (sint16)(0);
    return 0x1000;
}

uint32 PlayerLifecycle::FollowLinkedTransform(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007b010, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *mount = objects.mount;
    if (mount == 0)
    {
        actor.pose.animation = 0xa;
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 0x04000000;
        actor.pose.frame = 0;
        uint32 flags = this->asset.runtime.contact.flags;
        uint32 result = flags | 8;
        this->asset.runtime.contact.flags = result;
        return result;
    }
    SegmentMatrixSlot matrices = mount->state.render.matrices;
    if (matrices.Empty())
        return PackedObjectIdentity::From(mount).identity;
    uint32 index = this->asset.runtime.interactions.mount_seg;
    const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrices.Advance((sint32)index));
    actor.pose.SetPositionFromTranslation(transform.t);
    MatrixToEulerAngles(transform, actor.pose.angles.component, 0x15);
    uint32 value = (uint16)actor.pose.angles.euler.z;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.heading.current = (sint16)(value);
    motion_state.heading.requested = (sint16)(value);
    ObjectEventHandler target = mount->state.render.event_handler;
    if (target.Empty())
        return target.Token();
    return target.Invoke(mount, &game_progress, 0x7ea, 0, frame);
}

uint32 PlayerLifecycle::TryCrouchAttack(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007d284, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if ((controls->pressed & 0x20) == 0)
        return 0x2000;
    player_motion.action = 0x2000;
    actor.pose.animation = 0x1e;
    actor.pose.frame = 0;
    costume_state.RestoreFirstModelPart();
    uint32 flags = player_motion.flags;
    uint32 result = flags & 0xfffffff7;
    player_motion.flags = result;
    return result;
}

uint32 PlayerLifecycle::UpdateVoiceAndLaunchRotations(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007E548, "SLUS_008.06");
    uint32 phase = voice_stream.phase;
    if (phase == 3 && voice_stream.mode == 0)
    {
        uint32 count = voice_stream.buffer[4];
        if (count != 0)
        {
            uint32 current = game_progress.pacing.elapsed_fields;
            uint32 start = voice_stream.started_field;
            uint32 index = ((current - start) >> 1) + 1;
            if ((sint32)index < 0)
                index = 0;
            if ((sint32)index >= (sint32)count)
                index = count - 1;
            uint32 value = voice_stream.buffer[5 + index];
            this->asset.rots.commands[2].x = (sint16)(value << 2);
        }
    }
    else
    {
        this->asset.rots.commands[2].x = (sint16)(0);
        this->asset.rots.commands[3].x = (sint16)(0);
    }
    sint32 current = this->asset.runtime.travel.launch_phase;
    uint32 raw_cur = (uint16)this->asset.runtime.travel.launch_phase;
    if (current == 0)
    {
        sint32 target = this->asset.runtime.travel.launch_target;
        if (target == 0)
            return 0;
    }
    uint32 animation = ObjectSlot::Checked(event_slot).state.render.pose.animation;
    if (animation == 34)
        return 34;
    sint32 target = this->asset.runtime.travel.launch_target;
    if (current != target)
    {
        uint32 next = current < target ? raw_cur + 1 : raw_cur - 1;
        this->asset.runtime.travel.launch_phase = (sint16)(next);
        uint32 value = this->asset.runtime.travel.launch_phase;
        this->asset.rots.commands[2].x = (sint16)(value * 125);
    }
    else if (current != 0)
        this->asset.runtime.travel.launch_target = (sint16)(0);
    uint32 value = this->asset.runtime.travel.launch_phase;
    this->asset.rots.commands[2].x = (sint16)(value * 125);
    value = this->asset.runtime.travel.launch_phase;
    uint32 result = 0 - value * 125;
    this->asset.rots.commands[3].x = (sint16)(result);
    this->asset.runtime.models.look_yaw = (sint16)(0);
    this->asset.runtime.water.look_pitch = (sint16)(0);
    return result;
}

uint32 PlayerLifecycle::TickDamageFlash(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80080134, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    sint32 timer = this->asset.runtime.jump.damage_timer;
    uint32 raw_timer = (uint16)this->asset.runtime.jump.damage_timer;
    uint32 next = raw_timer - 1;
    if (timer == 0)
        return 0;
    this->asset.runtime.jump.damage_timer = (sint16)(next);
    uint32 state = player_motion.action;
    uint32 result = next & 2;
    if (state == 0x04000000)
        return result;
    uint32 flags = actor.flags;
    result = result != 0 ? flags | 0x800 : flags & 0xfffff7ff;
    actor.flags = result;
    return result;
}
