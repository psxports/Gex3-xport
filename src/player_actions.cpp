#include <stdio.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "costume_state.h"
#include "controller_input.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "level_selection.h"

uint32 PlayerLifecycle::BeginJump(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80078740, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot::Checked(event_slot).state.behavior.player.action = 8;
    actor.pose.animation = 0x0a;
    uint32 flags = actor.event_flags;
    actor.pose.frame = 0;
    actor.event_flags = flags & 0xffffffef;
    this->asset.runtime.movement.phase = (sint16)(0);
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    this->asset.runtime.jump.origin.xyz.x = (sint16)(position);
    position = (uint16)actor.pose.pos.xyz.y;
    this->asset.runtime.jump.origin.xyz.y = (sint16)(position);
    position = (uint16)actor.pose.pos.xyz.z;
    this->asset.runtime.jump.peak_height = (sint16)(0);
    this->asset.runtime.jump.origin.xyz.z = (sint16)(position);
    return position;
}

uint32 ObjectSlot::SpawnPlayerSmoke()
{
    FUNCTION_MARKER(0x80072e6c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    SVECTOR effect_size = game_progress.default_puff_size;
    uint32 result = game_progress.pacing.render_frames;
    uint32 resource = named_res.Get(ResourceSmokeb);
    result &= 1;
    if (result != 0)
        return result;
    result = game_random.Next();
    if (resource == 0)
        return result;
    uint32 random = result;
    uint32 jitter_x = random & 0x1f;
    sint32 shifted_random = (sint32)(random << 16);
    uint32 scale_delta = random & 0xfff;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 size_z = (uint16)effect_size.vz;
    uint32 jitter_y = (shifted_random >> 21) & 0x1f;
    size_z += scale_delta;
    uint32 jitter_z = (shifted_random >> 26) & 0xf;
    SVECTOR effect_pos;
    effect_pos.vx = (sint16)(x + jitter_x - 0xf);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    effect_pos.vy = (sint16)(y + jitter_y - 0xf);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 size_x = (uint16)effect_size.vx;
    effect_size.vz = (sint16)size_z;
    size_x += scale_delta;
    effect_pos.vz = (sint16)(z + jitter_z + 0x80 - 7);
    effect_pos.pad = 0;
    effect_size.vx = (sint16)size_x;
    if ((random & 4) != 0)
        effect_size.vx = (sint16)(0 - size_x);
    if ((random & 8) != 0)
        effect_size.vz = (sint16)(0 - size_z);
    const LevelResource &effect_src = *level_res.Resource(resource);
    uint32 model = effect_src.ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, model, 0x1e);
    if (effect == 0)
        return 0;
    result = EffectPool::SetPairVelocity(effect, 0, 0, 0x10, effect->links.address);
    EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, &result);
    return result;
}

uint32 ObjectSlot::SpawnStars(uint32 height, uint32 scale, uint32 seg, uint32 vertical_scale, uint32 duration, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800836f0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 resource = named_res.Get(ResourceStarz);
    if (resource == 0)
        return 0x800a0000;
    ObjectSlot *created = ObjectPool::SpawnResourceObject(&player_lifecycle.default_slot, resource, frame);
    if (created == 0)
        return 0;
    StarsState &stars = created->state.behavior.stars;
    ObjectRenderState &actor = created->state.render;
    stars.owner = this;
    LevelPlacement *intro = this->state.render.placement;
    stars.height = (uint16)height;
    stars.scale = (uint16)scale;
    stars.seg = (sint16)seg;
    stars.remaining = (sint16)duration;
    stars.placement = intro;
    uint32 flags = actor.flags;
    actor.pose.scale.xyz.y = (sint16)scale;
    actor.pose.scale.xyz.x = (sint16)scale;
    actor.pose.scale.xyz.z = (sint16)vertical_scale;
    uint32 result = flags | 0x800;
    actor.flags = result;
    return result;
}

uint32 PlayerLifecycle::UpdatePtbugGrab(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800789c0, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x60;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x100;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    flags = actor.event_flags;
    if ((flags & 0x10) != 0)
    {
        actor.pose.frame = 0;
        ObjectSlot *linked = this->objects.ptbug;
        if (linked != 0 && actor.pose.animation != 0x23)
        {
            linked->ConsumePtbug(&game_progress, frame);
            this->objects.ptbug = 0;
            actor.pose.animation = 0x23;
        }
        else
        {
            actor.pose.animation = 0;
            ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
            actor.rot_commands.Bind(asset.rots.commands);
        }
    }
    else
    {
        ObjectSweep sweep;
        sweep.projection.sphere.radius = 10;
        sweep.handler = PlayerLifecycle::CollectSweepContact;
        sweep.source = event_slot;
        sweep.src_prim = 0;
        const MATRIX &joint = *game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance(19));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sweep.projection.sphere.center.component[axis] = (sint16)joint.t[axis];
            sweep.previous.component[axis] = sweep.projection.sphere.center.component[axis];
        }
        sweep.projection.trailing[0] = frame + 0x18;
        sweep.projection.trailing[1] = frame + 0x40;
        sweep.projection.trailing[2] = 0x8006f2bc;
        col_state.SweepObjectAndTerrain(sweep, frame);
    }
    ObjectSlot *linked = this->objects.ptbug;
    uint32 animation = actor.pose.animation;
    if (linked != 0 && animation == 0x22 && actor.pose.frame >= 6)
    {
        uint32 heading = (uint16)actor.pose.angles.euler.z;
        uint32 linked_heading = linked->state.behavior.ptbug.heading;
        uint32 turn = (linked_heading - (heading - 0x400)) & 0xfff;
        if (turn >= 0x800)
            turn |= 0xf000;
        player_lifecycle.UpdatePlayerLook(event_slot, (uint32)(sint16)turn, 0, 0x80, 0x20);
        animation = actor.pose.animation;
    }
    if (animation == 0x23)
    {
        player_lifecycle.UpdatePlayerLook(event_slot, 0, 0, 0x80, 0x20);
    }
    linked = this->objects.ptbug;
    if (linked == 0)
        return 0x22;
    animation = actor.pose.animation;
    if (animation != 0x22)
        return 0x22;
    uint32 result = ObjectSlot::Checked(event_slot).state.behavior.player.flags & 0x8000;
    if (result == 0)
        return voice_stream.RequestRandom(0, 0x50);
    return result;
}

uint32 PlayerLifecycle::UpdateAttack(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x80078c04, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if (player_motion.mode == 0 && (actor.event_flags & 0x10) != 0)
    {
        player_motion.action = 2;
        actor.pose.animation = 8;
        uint32 flags = player_motion.flags;
        actor.pose.frame = 0;
        player_motion.flags = flags & 0xfffffff7;
        this->TryStopMoving(event_slot, controls);
        this->TryBeginFall(event_slot);
    }
    else
    {
        uint32 mode = player_motion.mode;
        uint32 animation = 0;
        if (mode == 1 && (actor.event_flags & 0x10) != 0)
            animation = 0x0c;
        else if (mode == 3 && (actor.event_flags & 0x10) != 0)
            animation = 0x3b;
        if (animation != 0)
        {
            player_motion.action = 2;
            actor.pose.animation = (uint16)animation;
            uint32 flags = player_motion.flags;
            actor.pose.frame = 0;
            player_motion.flags = flags & 0xfffffff7;
        }
        else
        {
            costume_state.RestoreFirstModelPart();
        }
    }
    if (actor.pose.frame >= 0x0a || player_motion.action != 0x10)
        this->TryAttack(event_slot, controls);
    if ((player_motion.flags & 0x10000) != 0)
    {
        const LevelDescriptor *level = LevelDescriptor::Find((uint8)game_progress.cur_level);
        if (level && level->voice_key != -1)
            voice_stream.RequestRandom(1, 0x19);
    }
    if (player_motion.mode == 3)
        return 3;
    return this->TryEnterWater(event_slot, 3);
}

uint32 PlayerLifecycle::UpdateAerialAttack(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80078e40, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 selector = player_motion.action;
    if (selector == 0x80)
    {
        if ((motion_state.flags & 1) != 0 && (actor.pose.frame != 1 || actor.pose.animation != 0x12))
        {
            this->TryLand(event_slot, controls);
            this->TryStartDustSlide(event_slot);
        }
        else if ((sint32)player_motion.velocity[2] < 0x20 && (controls->pressed & 0x80) != 0)
        {
            player_motion.action = 0x20;
            actor.pose.animation = 0x19;
            uint32 flags = player_motion.flags;
            actor.pose.frame = 0;
            player_motion.flags = flags & 0xfffffff7;
        }
        else if ((actor.event_flags & 0x10) != 0)
        {
            actor.pose.animation = 0x13;
            actor.pose.frame = 0;
            this->TryBeginFall(event_slot);
        }
        else if (actor.pose.frame == 1 && actor.pose.animation == 0x12)
        {
            uint32 flags = player_motion.flags;
            sint32 index = motion_state.speed_idx;
            const PlayerSpeedCurve &table = this->asset.active_speeds->jump;
            sint32 speed = table[index];
            if ((flags & 0x600) != 0)
                player_motion.velocity[2] = (uint32)speed;
            else
            {
                sint32 scale = this->asset.runtime.tuning.physics.coefficient;
                uint32 product = (uint32)speed * (uint32)scale;
                player_motion.velocity[2] = (uint32)((sint32)product >> 12);
            }
        }
    }
    else if (selector == 0x20)
    {
        if ((actor.event_flags & 0x10) != 0)
        {
            uint32 model = actor.resource;
            uint32 animation = actor.pose.animation;
            uint32 frames = (uint16)level_res.Resource(model)->AnimationAt(animation).frame_count;
            actor.pose.frame = (sint16)(frames - 1);
        }
        if ((motion_state.flags & 1) != 0)
        {
            if ((controls->held & 0x80) != 0)
            {
                player_motion.action = 0x80;
                actor.pose.animation = 0x12;
                actor.pose.frame = 0;
                player_motion.velocity[2] = 0;
                actor.SpawnPlayerRadialEffects();
            }
            else
                this->TryLand(event_slot, controls);
            this->TryStartDustSlide(event_slot);
            pad_vibration.StartEffect(0, 1, 0xffffffff, 0x333, 6, false);
        }
        costume_state.RestoreFirstModelPart();
        this->TryGrabLedge(event_slot, frame);
    }
    this->TryReboundFromContact(event_slot);
    uint32 result = this->TryAttack(event_slot, controls);
    this->TryEnterWater(event_slot, result);
    this->TryApproachTv(event_slot, frame);
    sint32 z = actor.pose.pos.xyz.z;
    sint32 origin = this->asset.runtime.jump.origin.xyz.z;
    sint32 maximum = this->asset.runtime.jump.peak_height;
    sint32 delta = z - origin;
    result = maximum < delta ? 1 : 0;
    if (result != 0)
        this->asset.runtime.jump.peak_height = (sint16)((uint32)delta);
    return result;
}

uint32 PlayerLifecycle::UpdateRun(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800792bc, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 timer = (uint16)this->asset.runtime.interactions.movement_timer;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 previous = (uint16)motion_state.phase;
    this->asset.runtime.interactions.movement_timer = (sint16)(timer + 1);
    motion_state.phase = (sint16)(previous + 1);
    if (((sint32)(previous << 16) >> 16) < 3)
    {
        ObjectSlot::Checked(event_slot).SpawnPlayerDust(0);
    }
    sint32 maximum = this->asset.runtime.tuning.speed.maximum_idx;
    sint32 current = motion_state.speed_idx;
    if (current < maximum - 1)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 2;
        actor.pose.animation = 8;
        actor.pose.frame = 0;
    }
    else if (actor.pose.animation == 0x10 && actor.pose.frame >= 0x0f)
    {
        actor.pose.animation = 9;
        actor.pose.frame = 0;
    }
    if ((actor.event_flags & 0x10) != 0)
    {
        actor.pose.animation = 9;
        uint32 angle = (uint16)motion_state.heading.requested;
        motion_state.heading.current = (sint16)(angle);
    }
    this->TryBeginFall(event_slot);
    this->TryBrakeOrTurn(event_slot, controls);
    this->TryAttack(event_slot, controls);
    this->TryJump(event_slot, controls);
    uint32 result = this->TryStartDustSlide(event_slot);
    this->TryEnterWater(event_slot, result);
    return this->TryApproachTv(event_slot, frame);
}

uint32 PlayerLifecycle::UpdateJump(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x80079430, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 counter = (uint16)motion_state.phase;
    motion_state.phase = (sint16)(counter + 1);
    if ((actor.event_flags & 0x10) != 0 || (sint32)player_motion.velocity[2] < 0 || (player_motion.ability_flags & 0x200) != 0 || (controls->held & 0x800) != 0)
    {
        uint32 model = actor.resource;
        uint32 animation = actor.pose.animation;
        uint32 frames = (uint16)level_res.Resource(model)->AnimationAt(animation).frame_count;
        actor.pose.frame = (sint16)(frames - 1);
        this->TryBeginFall(event_slot);
    }
    this->TryReboundFromContact(event_slot);
    if (motion_state.phase >= 2)
    {
        this->TryLand(event_slot, controls);
        this->TryStartDustSlide(event_slot);
    }
    uint32 result = player_motion.ability_flags & 0x200;
    if (result != 0)
        return result;
    this->TryAttack(event_slot, controls);
    result = (sint32)player_motion.velocity[2] < 0x20 ? 1 : 0;
    if (result != 0)
        return this->TryAerialAttack(event_slot, controls);
    return result;
}

uint32 PlayerLifecycle::ApplyDecayingVelocity(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007993c, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = (uint16)actor.pose.pos.component[axis];
        uint32 velocity = (uint16)motion_state.velocity.component[axis];
        actor.pose.pos.component[axis] = (sint16)(position + velocity);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if (motion_state.acceleration.component[axis] == 0)
            motion_state.velocity.component[axis] = (sint16)(0);
    }
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 velocity = motion_state.velocity.component[axis];
        sint32 acceleration = motion_state.acceleration.component[axis];
        uint32 raw_acceleration = (uint16)motion_state.acceleration.component[axis];
        sint32 mag = velocity + acceleration;
        if (mag < 0)
            mag = -mag;
        if (acceleration < 0)
            acceleration = -acceleration;
        bool advancing = acceleration < mag;
        uint32 raw_vel = (uint16)motion_state.velocity.component[axis];
        result = raw_vel + raw_acceleration;
        if (advancing)
            motion_state.velocity.component[axis] = (sint16)(result);
        else
        {
            motion_state.velocity.component[axis] = (sint16)(0);
            motion_state.acceleration.component[axis] = (sint16)(0);
        }
    }
    return result;
}

uint32 PlayerLifecycle::UpdateRebound(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80079a90, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    if ((player_motion.ability_flags & 1) != 0)
    {
        player_motion.action = 0x40;
        actor.pose.animation = 0x13;
        actor.pose.frame = 0;
        return this->TryApproachTv(event_slot, frame);
    }
    if ((actor.event_flags & 0x10) == 0)
        return this->ApplyDecayingVelocity(event_slot);
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    uint32 length = (uint16)level_res.Resource(resource)->AnimationAt(animation).frame_count;
    actor.pose.frame = (sint16)(length - 1);
    this->TryStartDustSlide(event_slot);
    uint32 result = this->asset.runtime.movement.flags & 1;
    if (result == 0)
        return result;
    player_motion.action = 1;
    actor.pose.animation = 0x28;
    actor.pose.frame = 0;
    this->TryApproachTv(event_slot, frame);
    return ObjectSlot::Checked(event_slot).SpawnStars(0x14, 0x2000, 0xd, 0x2000, 0x28, frame);
}

uint32 PlayerLifecycle::ApproachTvScreen(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80079bc0, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *linked = this->objects.sequence_tv;
    uint32 sequence = game_progress.level_bindings.Level().tv_script;
    ObjectSlot &screen = ObjectSlot::Checked(linked);
    SegmentMatrixSlot matrix = screen.state.render.matrices;
    player_lifecycle.RemoveActiveSpitPower(event_slot);
    if (!matrix.Empty())
    {
        const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrix);
        sint32 component = transform.m[0][1];
        uint32 position = (uint16)screen.state.render.pose.pos.xyz.x;
        uint32 product = (uint32)component * 575;
        uint32 target = position - (uint32)((sint32)product >> 12);
        target = (uint32)((sint32)(target << 16) >> 16);
        ApproachCoordinate(actor.pose.pos.xyz.x, target, 0x10);
        component = transform.m[1][1];
        position = (uint16)screen.state.render.pose.pos.xyz.y;
        product = (uint32)component * 575;
        target = position - (uint32)((sint32)product >> 12);
        target = (uint32)((sint32)(target << 16) >> 16);
        ApproachCoordinate(actor.pose.pos.xyz.y, target, 0x10);
        position = (uint16)screen.state.render.pose.pos.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(position + 0x1e);
    }
    ObjectSlot *cur_linked = this->objects.sequence_tv;
    LevelPlacement &placement = LevelPlacement::Checked(ObjectSlot::Checked(cur_linked).state.render.placement);
    uint32 angle = placement.rotation[2] - 0x800;
    angle = (uint32)((sint32)(angle << 16) >> 16);
    StepTowardAngle(ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z, angle, 0x40);
    bool use_camera = voice_stream.phase != 0;
    if (!use_camera && voice_stream.CanPlay() != 0)
        use_camera = (sint16)voice_stream.sel_key != 0x118;
    uint32 result;
    if (use_camera)
        result = this->LookTowardCamera(event_slot);
    else
    {
        voice_stream.ResetPlayback();
        voice_stream.RequestPause();
        actor.rot_commands.Bind(asset.rots.commands);
        result = actor.pose.animation;
        if (result != 0x27)
        {
            actor.pose.animation = 0x27;
            actor.pose.frame = 0;
        }
        else
        {
            result = actor.event_flags & 0x10;
            if (result != 0)
            {
                uint32 flags = actor.flags;
                actor.flags = flags | 0x800;
                result = player_motion.flags & 0x02000000;
                if (result != 0)
                {
                    bool transition = sequence == 0;
                    if (sequence != 0)
                    {
                        flags = player_motion.ability_flags;
                        if ((flags & 0x40) == 0)
                        {
                            player_motion.ability_flags = flags | 0x40;
                            uint32 linked_flags = screen.state.render.flags;
                            screen.state.render.flags = linked_flags | 0x400;
                            result = script_suspension.RunObjectScript(&screen, sequence + 4, frame);
                        }
                        else
                        {
                            result = 0x20000000;
                            transition = (flags & 0x80) != 0;
                        }
                    }
                    if (transition)
                    {
                        player_motion.action = 0x20000000;
                        this->asset.runtime.movement.phase = (sint16)(0);
                        this->asset.runtime.interactions.sequence_offset.xyz.x = (sint16)(0);
                        this->asset.runtime.interactions.sequence_offset.xyz.y = (sint16)(0);
                        this->asset.runtime.interactions.sequence_offset.xyz.z = (sint16)(0);
                        result = player_motion.ability_flags & 0xffffff3f;
                        player_motion.ability_flags = result;
                        if (linked != 0)
                        {
                            result = screen.state.render.flags & 0xfffffbff;
                            screen.state.render.flags = result;
                        }
                    }
                }
            }
        }
    }
    if (sequence == 0)
    {
        result = LevelBindings::root;
        uint32 flags = game_progress.main_flags;
        game_progress.main_flags = flags | 0x08000000;
        cur_linked = this->objects.sequence_tv;
        if (cur_linked != 0)
        {
            ObjectSlot &cur_linked_recipient = ObjectSlot::Checked(cur_linked);
            ObjectEventHandler handler = cur_linked_recipient.state.render.event_handler;
            result = handler.Empty() ? 0 : handler.Invoke(&cur_linked_recipient, &game_progress, 2, 0, frame);
        }
    }
    return result;
}

uint32 PlayerLifecycle::UpdateLanding(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80079e70, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    if ((actor.event_flags & 0x10) != 0 || controls->held != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 2;
        actor.pose.animation = 8;
        actor.pose.frame = 0;
        this->TryStopMoving(event_slot, controls);
    }
    uint32 result = this->TryJump(event_slot, controls);
    this->TryEnterWater(event_slot, result);
    return this->TryApproachTv(event_slot, frame);
}

uint32 PlayerLifecycle::UpdateBraking(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x80079f40, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    bool active = (actor.event_flags & 0x10) != 0;
    if (!active)
        active = this->asset.runtime.events.flags != 0;
    if (!active)
    {
        active = (controls->pressed & 0x8e0) != 0;
        if (!active)
            active = (controls->held & 0x8000000f) != 0;
        if (active)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            active = (player->state.render.flags & 0x100) == 0;
        }
    }
    if (active)
    {
        uint32 y = game_progress.raw_controls[0].axis_y;
        uint32 x = game_progress.raw_controls[0].axis_x;
        uint32 heading = AngleFromXY(0 - y, x) + 0x400;
        sint32 target = motion_state.prev_input_heading;
        sint32 angle = (sint32)(heading << 16) >> 16;
        bool turn = false;
        if (target != 0 && angle != 0)
        {
            uint32 difference = AngleDifference((uint32)angle, (uint32)target);
            bool negative = (sint32)(difference << 16) < 0;
            target = motion_state.prev_input_heading;
            difference = AngleDifference((uint32)angle, (uint32)target);
            sint32 distance = (sint32)(difference << 16) >> 16;
            if (negative)
                distance = -distance;
            if (distance >= 0x58e)
            {
                turn = (game_progress.game_flags & 0x10) == 0;
            }
        }
        if (turn)
        {
            uint32 adjustment = game_progress.MovementCameraYaw();
            motion_state.movement_heading = (sint16)((heading + adjustment) & 0xfff);
            motion_state.input_heading = (sint16)(heading);
            player_motion.action = 0x800000;
            actor.pose.animation = 0x24;
        }
        else
        {
            player_motion.action = 2;
            actor.pose.animation = 8;
            motion_state.speed_idx = (sint16)(0);
            motion_state.speed_counter = (sint16)(0);
        }
        this->TryStopMoving(event_slot, controls);
        this->TryJump(event_slot, controls);
        this->TryAttack(event_slot, controls);
        this->TryCrouch(event_slot, controls);
    }
    if (((uint16)actor.pose.frame & 1) != 0)
    {
        ObjectSlot::Checked(event_slot).SpawnPlayerDust(0x0a);
    }
    uint32 result = this->TryStartDustSlide(event_slot);
    return this->TryEnterWater(event_slot, result);
}

uint32 PlayerLifecycle::UpdateRunningTurn(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007a19c, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = actor.event_flags;
    if ((flags & 0x10) != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 4;
        actor.pose.animation = 9;
        this->TryStopMoving(event_slot, controls);
        this->TryJump(event_slot, controls);
        this->TryAttack(event_slot, controls);
        this->TryCrouch(event_slot, controls);
        uint32 heading = (uint16)motion_state.heading.requested + 0x800;
        motion_state.heading.requested = (sint16)(heading);
        motion_state.heading.current = (sint16)(heading);
        motion_state.movement_heading = (sint16)(heading);
        uint32 camera_heading = game_progress.InputCameraHeading();
        heading = (uint16)motion_state.movement_heading;
        uint32 count = (uint16)this->asset.runtime.tuning.speed.count;
        uint32 relative = heading - camera_heading;
        uint32 index = count - 1;
        motion_state.speed_idx = (sint16)(index);
        const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
        motion_state.input_heading = (sint16)(relative);
        uint32 limit = (uint16)table[(sint16)index];
        this->asset.runtime.interactions.movement_timer = (sint16)(0);
        motion_state.speed_counter = (sint16)(limit - 1);
    }
    uint32 anim_frame = (uint16)actor.pose.frame;
    if ((anim_frame & 1) != 0)
    {
        ObjectSlot::Checked(event_slot).SpawnPlayerDust(10);
    }
    uint32 prev_result = this->TryStartDustSlide(event_slot);
    this->TryEnterWater(event_slot, prev_result);
    return this->TryJump(event_slot, controls);
}

uint32 PlayerLifecycle::UpdateContactWalk(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007a738, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = this->asset.runtime.movement.flags;
    if ((flags & 2) == 0 && (this->asset.runtime.events.flags & 8) == 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 2;
        actor.pose.animation = 8;
        actor.pose.frame = 0;
    }
    this->TryStopMoving(event_slot, controls);
    this->TryJump(event_slot, controls);
    return this->TryAttack(event_slot, controls);
}

uint32 PlayerLifecycle::UpdateDustSlide(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007a7f0, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 result = this->asset.runtime.movement.flags & 0x40;
    if (result == 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 0x100;
        result = 0x11;
        actor.pose.animation = (uint16)result;
        actor.pose.frame = 0;
    }
    this->TryEnterWater(event_slot, result);
    result = (uint16)actor.pose.frame & 7;
    if (result != 0)
        return result;
    return ObjectSlot::Checked(event_slot).SpawnPlayerDust(0);
}

uint32 PlayerLifecycle::UpdateKnockback(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007a894, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 timer = (uint16)motion_state.phase;
    motion_state.phase = (sint16)(timer + 1);
    this->ApplyDecayingVelocity(event_slot);
    if (motion_state.phase >= 2 && motion_state.velocity.xyz.x == 0 && motion_state.velocity.xyz.y == 0 && motion_state.velocity.xyz.z == 0)
    {
        this->TryLand(event_slot, controls);
        uint32 result = this->TryStartDustSlide(event_slot);
        this->TryEnterWater(event_slot, result);
        this->TryAttack(event_slot, controls);
        this->TryAerialAttack(event_slot, controls);
    }
    if (ObjectSlot::Checked(event_slot).state.render.pose.animation == 0x2e)
    {
        return ObjectSlot::Checked(event_slot).SpawnPlayerSmoke();
    }
    return 10;
}

uint32 PlayerLifecycle::UpdateLedgeClimb(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007a9a8, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = actor.event_flags;
    if ((flags & 0x10) != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
        flags = actor.flags;
        SegmentMatrixSlot model = actor.matrices;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        actor.flags = flags & 0xfffffeff;
        uint32 coord = (uint16)game_progress.frame_buffers.MatrixSpan(model.Advance(1))->t[0];
        actor.pose.pos.xyz.x = (sint16)coord;
        coord = (uint16)game_progress.frame_buffers.MatrixSpan(model.Advance(1))->t[1];
        actor.pose.pos.xyz.y = (sint16)coord;
        coord = (uint16)game_progress.frame_buffers.MatrixSpan(model.Advance(1))->t[2];
        actor.pose.pos.xyz.z = (sint16)(coord - 0x72);
        ObjectSlot *linked = this->objects.platform;
        if (linked != 0)
        {
            linked->state.render.flags &= 0xff7fffff;
            flags = this->asset.runtime.contact.flags;
            this->asset.runtime.contact.flags = flags & 0xfffffffe;
        }
    }
    else
    {
        ObjectSlot *linked = this->objects.ledge_owner;
        if (linked != 0)
        {
            const ObjectRenderState &platform = linked->state.render;
            SegmentMatrixSlot platform_matrix = platform.matrices;
            if (!platform_matrix.Empty() && !platform.prev_matrices.Empty())
            {
                sint16 first_angles[4];
                sint16 second_angles[4];
                MATRIX &cur_transform = *game_progress.frame_buffers.MatrixSpan(platform_matrix);
                MatrixToEulerAngles(cur_transform, first_angles, 0x15);
                const MATRIX &prev_transform = *game_progress.frame_buffers.MatrixSpan(platform.prev_matrices);
                MatrixToEulerAngles(prev_transform, second_angles, 0x15);
                SVECTOR motion_vector;
                motion_vector.pad = 0;
                motion_vector.vx = (sint16)((uint16)actor.pose.pos.xyz.x - (uint16)prev_transform.t[0]);
                motion_vector.vy = (sint16)((uint16)actor.pose.pos.xyz.y - (uint16)prev_transform.t[1]);
                motion_vector.vz = (sint16)((uint16)actor.pose.pos.xyz.z - (uint16)prev_transform.t[2]);
                uint32 angle = (uint32)actor.pose.angles.euler.z - 0x400;
                uint32 cosine = FixedCosine(angle);
                uint32 product = cosine * 240;
                uint32 coord = (uint16)motion_vector.vx;
                motion_vector.vx = (sint16)(coord + (uint32)((sint32)product >> 12));
                angle = (uint32)actor.pose.angles.euler.z - 0x400;
                uint32 sine = FixedSine(angle);
                product = sine * 240;
                coord = (uint16)motion_vector.vy;
                motion_vector.vy = (sint16)(coord + (uint32)((sint32)product >> 12));
                MATRIX inverse;
                SetMatrixScaleFlag(inverse, 0);
                InvertTransform(inverse, prev_transform);
                SVECTOR intermediate;
                ApplyMatrixSV(&inverse, &motion_vector, &intermediate);
                intermediate.pad = 0;
                ApplyMatrixSV(&cur_transform, &intermediate, &motion_vector);
                coord = (uint16)motion_vector.vx;
                uint32 origin = (uint16)cur_transform.t[0];
                actor.pose.pos.xyz.x = (sint16)(coord + origin);
                coord = (uint16)motion_vector.vy;
                origin = (uint16)cur_transform.t[1];
                angle = (uint32)actor.pose.angles.euler.z;
                actor.pose.pos.xyz.y = (sint16)(coord + origin);
                coord = (uint16)motion_vector.vz;
                origin = (uint16)cur_transform.t[2];
                angle -= 0x400;
                actor.pose.pos.xyz.z = (sint16)(coord + origin);
                cosine = FixedCosine(angle);
                product = cosine * 240;
                angle = (uint32)actor.pose.angles.euler.z;
                coord = (uint16)actor.pose.pos.xyz.x;
                angle -= 0x400;
                actor.pose.pos.xyz.x = (sint16)(coord - (uint32)((sint32)product >> 12));
                sine = FixedSine(angle);
                product = sine * 240;
                coord = (uint16)actor.pose.pos.xyz.y;
                actor.pose.pos.xyz.y = (sint16)(coord - (uint32)((sint32)product >> 12));
                uint32 old_heading = (uint16)first_angles[2];
                uint32 new_heading = (uint16)second_angles[2];
                uint32 heading = (uint16)actor.pose.angles.euler.z;
                actor.pose.angles.euler.z = (sint16)(heading + old_heading - new_heading);
            }
        }
    }
    uint32 result = actor.event_flags & 0xffffffbf;
    actor.event_flags = result;
    return result;
}

void PlayerLifecycle::NotifyActionObject(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007ae0c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *linked = this->objects.action_object;
    if (linked != 0)
    {
        ObjectSlot &linked_recipient = *linked;
        ObjectEventHandler target = linked_recipient.state.render.event_handler;
        if (!target.Empty())
        {
            target.Invoke(&linked_recipient, &game_progress, 2, 0, frame);
            uint32 flags = game_progress.main_flags;
            game_progress.main_flags = flags | 0x08000000;
        }
    }
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
}

uint32 PlayerLifecycle::UpdateReleaseFromContact(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007ae78, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 result = actor.event_flags & 0x10;
    if (result != 0)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
        actor.pose.animation = 0;
        uint32 flags = this->asset.runtime.contact.flags;
        motion_state.speed_counter = (sint16)(0);
        motion_state.speed_idx = (sint16)(0);
        this->objects.mount = 0;
        if ((flags & 8) == 0)
            this->asset.runtime.jump.damage_timer = (sint16)(0x3c);
        flags = this->asset.runtime.contact.flags;
        this->asset.runtime.contact.flags = flags & 0xfffffff7;
        result = this->TryBeginFall(event_slot);
    }
    return this->TryEnterWater(event_slot, result);
}

uint32 PlayerLifecycle::TryBrakeOrTurn(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007cf70, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    sint32 current = motion_state.speed_idx;
    sint32 minimum = this->asset.runtime.tuning.speed.minimum_idx;
    if (current < minimum)
        return 1;
    uint32 result = player_motion.flags & 0x8000;
    if (result != 0)
        return result;
    bool active = (controls->pressed & 0x8e0) != 0;
    if (!active)
        active = (controls->held & 0x8000000f) != 0;
    if (active)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        active = (player->state.render.flags & 0x100) == 0;
    }
    if (!active)
    {
        player_motion.action = 0x100;
        actor.pose.animation = 0x11;
        actor.pose.frame = 0;
        return 0x11;
    }
    sint32 prev_heading = motion_state.prev_input_heading;
    if (prev_heading == 0)
        return 0x100;
    sint32 cur_heading = motion_state.input_heading;
    if (cur_heading == 0)
        return 0x100;
    uint32 difference = AngleDifference((uint32)cur_heading, (uint32)prev_heading);
    bool negative = (sint32)(difference << 16) < 0;
    cur_heading = motion_state.input_heading;
    prev_heading = motion_state.prev_input_heading;
    difference = AngleDifference((uint32)cur_heading, (uint32)prev_heading);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    if (negative)
        signed_difference = -signed_difference;
    result = signed_difference < 0x58e ? 1 : 0;
    if (result != 0)
        return result;
    if ((game_progress.game_flags & 0x10) != 0)
        return 0x800000;
    player_motion.action = 0x800000;
    actor.pose.animation = 0x24;
    actor.pose.frame = 0;
    return 0x24;
}

uint32 PlayerLifecycle::UpdateAirborneModelSwitch(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8007dc44, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = player_motion.ability_flags;
    uint32 result = flags & 4;
    if (result == 0)
        return result;
    uint32 active = player_motion.mode;
    result = flags & 8;
    if (active != 0)
        return result;
    if (result != 0)
    {
        if ((controls->held & 0x800) != 0)
            return 0xfffffff7;
        uint32 selector = player_motion.action;
        player_motion.ability_flags = flags & 0xfffffff7;
        if (selector == 0x40)
            actor.pose.animation = 0x3f;
        actor.pose.frame = 0;
        this->asset.runtime.interactions.movement_timer = (sint16)(0);
        uint32 anim_flags = actor.event_flags;
        actor.model_idx = 0;
        actor.event_flags = anim_flags & 0xffffffef;
        uint32 level = game_progress.cur_level;
        if (level == 0x16)
            return 0x16;
        return audio_state.PlayEffect(0x81f, 0x3c, 0x40, 0xffffffec);
    }
    if ((controls->held & 0x800) != 0)
    {
        player_motion.ability_flags = flags | 8;
        sint32 index = this->asset.runtime.movement.speed_idx;
        const PlayerSpeedCurve &table = this->asset.active_speeds->horizontal;
        uint32 value = (uint16)table[index];
        this->asset.runtime.travel.steering.speed = (sint16)(value);
        player_motion.action = 0x40;
        actor.pose.animation = 0x3d;
        uint32 anim_flags = actor.event_flags;
        uint32 model = actor.resource;
        actor.pose.frame = 0;
        actor.event_flags = anim_flags & 0xffffffef;
        if ((sint16)level_res.Resource(model)->model_count >= 2)
        {
            uint32 linked = this->asset.runtime.equipment.costume;
            if (linked != 0 && (sint16)level_res.Resource(linked)->model_count >= 2)
                actor.model_idx = 1;
        }
        uint32 level = game_progress.cur_level;
        if (level == 0x16)
            return 0x16;
        return audio_state.PlayEffect(0x81f, 0x5a, 0x40, 0);
    }
    result = actor.event_flags & 0x10;
    if (result == 0)
        return result;
    uint32 animation = actor.pose.animation;
    if (animation < 0x3d)
        return 1;
    if (animation < 0x40)
    {
        actor.pose.animation = 0x13;
        actor.pose.frame = 0;
    }
    return 0x13;
}

uint32 PlayerLifecycle::SetActionGravity(ObjectSlot *event_slot, const ControllerButtons *controls)
{
    FUNCTION_MARKER(0x8008004c, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    uint32 result = actor.flags & 0x400000;
    if (result != 0)
        return result;
    result = (uint32)this->asset.runtime.tuning.physics.gravity;
    uint32 motion = player_motion.action;
    player_motion.acceleration[2] = result;
    if (motion == 0x40000)
    {
        result = (uint32)this->asset.runtime.tuning.physics.action_gravity;
        player_motion.acceleration[2] = result;
    }
    if ((player_motion.action & 0xe8) != 0 && (controls->held & 0x80) != 0)
    {
        result = (uint32)this->asset.runtime.tuning.physics.held_gravity;
        player_motion.acceleration[2] = result;
    }
    if ((player_motion.flags & 0x400) != 0)
    {
        result = (uint32)this->asset.runtime.tuning.physics.held_gravity;
        player_motion.acceleration[2] = result;
    }
    if ((player_motion.action & 0x200000) != 0 && actor.pose.animation == 0x2e)
    {
        result = (uint32)this->asset.runtime.tuning.physics.anim_gravity;
        player_motion.acceleration[2] = result;
        return result;
    }
    uint32 flags = this->asset.runtime.events.flags;
    result = 0xfffffffb;
    if ((flags & 4) != 0)
    {
        uint32 value = this->asset.runtime.events.vertical_acceleration;
        result &= flags;
        this->asset.runtime.events.flags = result;
        player_motion.acceleration[2] = value;
    }
    return result;
}
