#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"

uint32 CamelState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_25");
    uint32 frame = guest_stack - 0x28;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    MountProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address, false))
        return 1;
    CamelState &state = event_slot->state.behavior.camel;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot);
            return 1;
        case 2:
            if (state.motion.mode == 3)
                state.Update(event_slot, game, settings, frame);
            return 1;
        case 3:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 8:
            if (event_data.damage)
                state.Damage(event_slot, event_data.contact);
            return 1;
        case 0x3f2:
        {
            ObjectSlot *player = game_progress.level_bindings.player;
            event_slot->state.render.pose.pos.xyz.z = (sint16)((uint16)ObjectSlot::Checked(player).state.render.terrain_pos.xyz.z - 40);
            state.airborne = 1;
            return 1;
        }
        case 0x7ea:
            state.Update(event_slot, game, settings, frame);
            state.airborne = 0;
            return 1;
        case 0x7eb:
            state.exit_requested = 1;
            return 1;
        case 0x7ed:
            game_progress.camera_tracking.CopyObjectPosition(event_slot->state.render.pose, 550);
            return 1;
        case 0x7f1:
        case 0x7f2:
            if (state.motion.action != 0)
                return 0;
            return state.motion.speed == 0 ? 1 : 0;
        case 0x7f3:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 z = event_slot->state.render.pose.pos.xyz.z;
            sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            return difference < 5 ? 1 : 0;
        }
        default:
            return 0;
    }
}

void CamelState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000208, "G3L_25");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.flags = actor.flags | 0x100000;
    ObjectSlot::Checked(event_slot).ResetPath(0);
    this->motion.mode = 0;
    this->motion.vertical_speed = 0;
    this->motion.slope.normal.xyz.x = 0;
    this->motion.slope.normal.xyz.y = 0;
    this->motion.slope.normal.xyz.z = 0;
    this->motion.bank = 0;
    this->knockback = 0;
    this->exit_requested = 0;
}

void ObjectPose::EmitCamelDust(uint32 heading, uint32 speed) const
{
    FUNCTION_MARKER(0x00000268, "G3L_25");
    SVECTOR effect_size = {0x3000, 0x3000, 0x3000, 0};
    uint32 resource = named_res.Get(ResourcePuffa);
    if (resource == 0)
        return;
    heading = (uint32)(sint32)(sint16)heading;
    uint32 cosine = FixedCosine(heading);
    uint32 x = (uint32)((sint32)(cosine * speed) >> 12);
    uint32 sine = FixedSine(heading);
    uint32 y = (uint32)((sint32)(sine * speed) >> 12);
    uint32 random = game_random.Next();
    uint32 origin = (uint16)this->pos.xyz.x;
    SVECTOR effect_pos;
    effect_pos.vx = (sint16)(origin + x * 8 + (random & 31) - 7);
    random = game_random.Next();
    origin = (uint16)this->pos.xyz.y;
    effect_pos.vy = (sint16)(origin + y * 8 + (random & 31) - 7);
    random = game_random.Next();
    origin = (uint16)this->pos.xyz.z;
    effect_pos.vz = (sint16)(origin + (random & 15) + 5);
    effect_pos.pad = 0;
    const LevelResource &effect_src = *level_res.Resource(resource);
    uint32 model = effect_src.ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, model, 20);
    if (effect != 0)
    {
        EffectPool::SetPairVelocity(effect, x, y, 8, effect->links.address);
        EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, 0);
    }
}

uint32 CamelState::Steer(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000003b4, "G3L_25");
    uint32 target = 0;
    uint32 corrected = 0;
    uint32 y = game_progress.raw_controls[0].axis_y;
    bool input = y != 0;
    if (!input)
        input = game_progress.raw_controls[0].axis_x != 0;
    if (input)
    {
        uint32 x = game_progress.raw_controls[0].axis_x;
        target = AngleFromXY(0u - y, x) + 0x400;
        if ((target & 0xffff) == 0)
            target = 0x1000;
        y = game_progress.raw_controls[0].axis_y;
        uint32 yy = y * y;
        x = game_progress.raw_controls[0].axis_x;
        if ((sint32)(yy + x * x) < 0x2400)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            player->state.behavior.player.flags = player->state.behavior.player.flags | 0x20;
        }
    }
    uint32 input_heading = (uint32)(sint32)(sint16)target;
    if (input_heading != 0)
        corrected = target + game_progress.InputCameraHeading();
    if (this->motion.action == 5)
        corrected = 0;
    uint32 heading = (uint32)(sint32)(sint16)corrected;
    if (heading != 0)
    {
        uint32 step = (uint32)settings.data->turn_step;
        StepTowardAngle(this->motion.heading, heading, step);
        heading = (uint32)this->motion.heading;
        step = (uint32)settings.data->body_turn_step;
        StepTowardAngle(actor.pose.angles.euler.z, heading, step);
    }
    this->motion.desired_heading = (sint16)(corrected);
    return input_heading;
}

void CamelState::UpdateSpeed(uint32 input, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000504, "G3L_25");
    if (this->motion.action == 5)
        return;
    bool accelerate = (input & 0xffff) != 0;
    if (accelerate)
        accelerate = this->can_move != 0;
    if (accelerate)
    {
        sint32 count = settings.data->speed_count;
        sint32 maximum = settings.speeds.thresholds[count - 1];
        sint32 speed = this->motion.speed;
        --maximum;
        uint32 bits = (uint16)this->motion.speed;
        if (speed < maximum)
            this->motion.speed = (sint16)(bits + 1);
    }
    else
    {
        sint32 speed = this->motion.speed;
        sint32 step = settings.data->drag;
        uint32 step_bits = (uint16)settings.data->drag;
        uint32 speed_bits = (uint16)this->motion.speed;
        this->motion.speed = (sint16)(step < speed ? speed_bits - step_bits : 0);
    }
}

void CamelState::Animate(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000590, "G3L_25");
    sint32 speed = this->motion.speed;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (speed != 0)
    {
        actor.AdvanceAnimationWithWrapEvent(0xffffffff);
        if (actor.pose.animation == 0)
        {
            actor.pose.animation = 5;
            actor.pose.frame = 0;
            ObjectSlot::Checked(player).state.render.pose.animation = 0x32;
        }
        else if ((actor.event_flags & 0x10) != 0)
        {
            actor.pose.animation = 1;
            ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
        }
        uint32 mode = (uint16)this->motion.action;
        if (mode - 1u < 2)
        {
            actor.pose.animation = 4;
            ObjectSlot::Checked(player).state.render.pose.animation = 0x33;
        }
        else
        {
            uint32 animation = actor.pose.animation;
            if (animation == 4 || animation == 2)
            {
                actor.pose.animation = 1;
                ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
            }
        }
        uint32 phase = (uint16)ObjectSlot::Checked(player).state.render.pose.frame & 7;
        uint32 random = game_random.Next();
        if (phase == (random & 7) && this->motion.action == 0)
        {
            uint32 heading = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x400);
            actor.pose.EmitCamelDust(heading, 4);
        }
    }
    else
    {
        actor.AdvanceAnimationWithWrapEvent(0xffffffff);
        uint32 mode = (uint16)this->motion.action;
        if (mode - 1u < 2)
        {
            uint32 animation = actor.pose.animation;
            if (animation != 2 && animation != 4)
            {
                actor.pose.animation = 2;
                actor.pose.frame = 0;
                ObjectSlot::Checked(player).state.render.pose.animation = 0x33;
            }
        }
        else
        {
            uint32 animation = actor.pose.animation;
            if (animation != 0 && animation != 3)
            {
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                ObjectSlot::Checked(player).state.render.pose.animation = 0x2a;
            }
        }
    }
    ObjectSlot::Checked(player).state.render.pose.frame = (sint16)((uint16)actor.pose.frame);
}

void CamelState::UpdateBank(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000728, "G3L_25");
    uint32 desired = (uint32)this->motion.desired_heading;
    uint32 target = 0;
    if (desired != 0)
    {
        uint32 heading = (uint32)actor.pose.angles.euler.z;
        uint32 turn = AngleDifference(heading, desired);
        sint32 speed = this->motion.speed;
        sint32 scale = settings.data->bank_scale;
        sint32 numerator = speed * scale;
        sint32 denominator = settings.data->bank_divisor;
        sint32 quotient = denominator == 0 ? (numerator < 0 ? 1 : -1) : numerator / denominator;
        target = 0u - turn;
        if ((sint16)quotient < (sint16)target)
            target = (uint32)quotient;
        if ((sint16)target < -(sint32)(sint16)quotient)
            target = 0u - (uint32)quotient;
    }
    StepTowardAngle(this->motion.bank, (uint32)(sint32)(sint16)target, 32);
    MATRIX orientation_matrix;
    MATRIX bank_matrix;
    SVECTOR bank_rot;
    SetMatrixScaleFlag(orientation_matrix, 0);
    BuildRotationMatrix(actor.pose.angles.euler.x, actor.pose.angles.euler.y, actor.pose.angles.euler.z, orientation_matrix);
    bank_rot.vx = (sint16)(0);
    uint32 bank = (uint16)this->motion.bank;
    bank_rot.vz = (sint16)(0);
    bank_rot.vy = (sint16)((uint16)(0u - bank));
    SetMatrixScaleFlag(bank_matrix, 0);
    BuildRotationMatrix(bank_rot.vx, bank_rot.vy, bank_rot.vz, bank_matrix);
    MulMatrix0(&orientation_matrix, &bank_matrix, &bank_matrix);
    MatrixToEulerAngles(bank_matrix, actor.pose.angles.component, 0x15);
}

void CamelState::AlignToSlope(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000084c, "G3L_25");
    const sint16 default_n[4] = {0, 0, 4096, 0};
    ObjectSlot *player = game_progress.level_bindings.player;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    const sint16 *normal = default_n;
    if (difference < 65 && this->airborne == 0)
    {
        player = game_progress.level_bindings.player;
        normal = ObjectSlot::Checked(player).state.render.surface_n.component;
    }
    if (normal[2] < 0xb50)
        normal = default_n;
    this->motion.slope.Align(normal, actor.pose.angles.component, settings.data->slope_step);
}

void CamelState::Move(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000b84, "G3L_25");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 input = this->Steer(actor, settings);
    this->UpdateSpeed((uint32)(sint32)(sint16)input, settings);
    if (this->can_move != 0)
    {
        this->motion.speed_idx = settings.speeds.Index(this->motion.speed);
        uint32 stride = settings.speeds.strides[this->motion.speed_idx];
        actor.pose.MoveOnSlope(this->motion.heading, (sint16)(0u - stride));
    }
    this->AlignToSlope(actor, settings);
    this->Animate(actor);
}

void CamelState::CheckFooting()
{
    FUNCTION_MARKER(0x00000d10, "G3L_25");
    this->can_move = 1;
    this->footing = 1;
}

void CamelState::FollowPlatform(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000d20, "G3L_25");
    if (this->footing != 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = player->state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    if (difference >= 5 || this->airborne != 0)
        return;
    player = &player_lifecycle.default_slot;
    uint32 scale = settings.data->platform_scale;
    sint16 movement[3];
    ComputeSlopeMovement(player->state.render.surface_n.component, movement, scale);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 position = (uint16)actor.pose.pos.component[axis];
        uint32 delta = (uint16)movement[axis];
        actor.pose.pos.component[axis] = (sint16)(position + delta);
    }
}

void CamelState::ReactToImpact(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000dec, "G3L_25");
    if (this->knockback == 0)
        return;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.pose.animation = 0x29;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.pose.animation = 3;
    actor.pose.frame = 0;
    this->motion.action = 5;
    this->motion.speed = 0;
    this->knockback = 0;
}

void CamelState::RequestJump(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000e2c, "G3L_25");
    const ControllerButtons *controls = (player_lifecycle.default_slot.state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    if ((controls->pressed & 0x80) == 0)
        return;
    if (this->footing == 0 || this->motion.action != 0)
        return;
    sint32 speed = this->motion.speed;
    sint32 threshold = settings.speeds.thresholds[this->motion.speed_idx >> 1];
    if (speed < threshold)
    {
        uint32 index = settings.data->jump_idx;
        this->motion.speed_idx = (sint16)(index);
        this->motion.speed = (sint16)((uint16)settings.speeds.thresholds[index] - 1);
    }
    this->motion.action = 1;
    actor.pose.frame = 0;
}

void CamelState::UpdateGroundMotion(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000ef8, "G3L_25");
    sint32 mode = this->motion.action;
    switch (mode)
    {
        case 0:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 player_z = player->state.render.pose.pos.xyz.z;
            sint32 floor = player->state.render.ground_pos.xyz.z;
            bool in_range = player_z - 64 < floor && floor < player_z + 256;
            if (!in_range && this->airborne == 0)
            {
                uint32 z = (uint16)actor.pose.pos.xyz.z;
                uint32 velocity = (uint16)this->motion.vertical_speed;
                actor.pose.pos.xyz.z = (sint16)(z + velocity);
                velocity = (uint16)this->motion.vertical_speed;
                uint32 gravity = settings.data->gravity;
                this->motion.vertical_speed = (sint16)(velocity + gravity);
                return;
            }
            player = &player_lifecycle.default_slot;
            sint32 z = actor.pose.pos.xyz.z;
            floor = player->state.render.ground_pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            if (difference >= 5 && this->airborne == 0)
            {
                player = &player_lifecycle.default_slot;
                actor.pose.pos.xyz.z = (sint16)((uint16)player->state.render.ground_pos.xyz.z);
            }
            this->motion.vertical_speed = 0;
            return;
        }
        case 1:
            this->motion.action = 2;
            return;
        case 2:
            if ((actor.event_flags & 0x10) != 0)
            {
                sint32 speed = this->motion.speed;
                this->motion.action = 0;
                if (speed != 0)
                {
                    actor.pose.animation = 1;
                    ObjectSlot *player = &player_lifecycle.default_slot;
                    player->state.render.pose.animation = 0x31;
                }
            }
            return;
        case 4:
        case 5:
            if ((actor.event_flags & 0x10) != 0)
            {
                ObjectSlot *player = &player_lifecycle.default_slot;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                player->state.render.pose.animation = 0x2a;
                this->motion.action = 0;
            }
            return;
        default:
            return;
    }
}

void PlayerLifecycle::ReleaseCamelAttachment(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000107c, "G3L_25");
    ObjectSlot *player = &this->default_slot;
    uint32 frame = guest_stack - 0x18;
    const ControllerButtons *controls = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    uint32 buttons = controls->pressed;
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    if ((buttons & 0x40) == 0)
        return;
    ObjectSlot *attachment = this->objects.ptbug;
    if (attachment != 0)
    {
        attachment->ConsumePtbug(game, frame);
        this->objects.ptbug = 0;
    }
}

void CamelState::UpdateRide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000010f4, "G3L_25");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x60;
    ObjectSlot *player = game_progress.level_bindings.player;
    const ControllerButtons *controls = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    ObjectSlot::Checked(player);
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    this->CheckFooting();
    this->Move(event_slot, settings);
    this->UpdateGroundMotion(actor, settings);
    this->RequestJump(actor, settings);
    player_lifecycle.ReleaseCamelAttachment(game, frame);
    this->ReactToImpact(event_slot);
    this->FollowPlatform(event_slot, settings);
    if (settings.data->allow_dismount != 0)
    {
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        sint32 difference = z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference < 5 && this->airborne == 0 && (controls->pressed & 0x40) != 0)
            this->motion.mode = 3;
    }
    if (this->exit_requested != 0)
    {
        this->motion.mode = 3;
        SVECTOR input_vector;
        SVECTOR output_vector;
        input_vector.vx = 0;
        input_vector.vy = 400;
        input_vector.vz = 0;
        MATRIX local_matrix;
        SetIdentityRotation(local_matrix);
        RotateMatrixRowsZ((uint32)actor.pose.angles.euler.z, local_matrix);
        SetMatrixScaleFlag(local_matrix, 0);
        input_vector.pad = 0;
        ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
        actor.pose.Translate(ObjectTranslation::FromVector(output_vector));
        this->exit_requested = 0;
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        ObjectSlot::Checked(player).state.render.pose.pos.component[axis] = actor.pose.pos.component[axis];
    }
    if (this->motion.mode == 3)
    {
        uint32 heading = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400;
        uint32 cosine = FixedCosine(heading);
        heading = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400;
        ObjectSlot::Checked(player).state.behavior.player.velocity[0] = (uint32)((sint32)cosine >> 5);
        uint32 sine = FixedSine(heading);
        ObjectSlot::Checked(player).state.behavior.player.velocity[1] = (uint32)((sint32)sine >> 5);
        ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 150;
        player_lifecycle.objects.mount = 0;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        motion_state.flags = (uint16)(motion_state.flags & 0xfffe);
        this->motion.speed = 0;
    }
}

void CamelState::Update(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001384, "G3L_25");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    sint32 mode = this->motion.mode;
    switch (mode)
    {
        case 0:
        case 4:
            if (settings.data->animate_idle != 0)
                actor.AdvanceAnimationWithWrapEvent(0xffffffff);
            break;
        case 1:
        {
            uint32 desc = actor.resource;
            if (level_res.Resource(desc)->anims == 0)
                break;
            actor.AdvanceAnimationWithWrapEvent(0xffffffff);
            if ((actor.event_flags & 0x10) == 0)
                break;
            actor.pose.animation = 0x31;
            actor.pose.frame = 0;
            ObjectSlot *player = game_progress.level_bindings.player;
            ObjectSlot::Checked(player).state.render.pose.frame = 0;
            player = &player_lifecycle.default_slot;
            this->motion.mode = 2;
            this->motion.action = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                this->motion.slope.normal.component[axis] = ObjectSlot::Checked(player).state.render.surface_n.component[axis];
            }
            break;
        }
        case 2:
        {
            this->UpdateRide(event_slot, game, settings, frame);
            ObjectSlot *player = &player_lifecycle.default_slot;
            actor.CopyTerrainContact(ObjectSlot::Checked(player).state.render);
            break;
        }
        case 3:
        {
            uint32 desc = actor.resource;
            if (level_res.Resource(desc)->anims == 0)
                this->motion.mode = 0;
            else
            {
                actor.AdvanceAnimationWithWrapEvent(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                {
                    ObjectSlot *player = &player_lifecycle.default_slot;
                    actor.pose.animation = 0;
                    actor.pose.frame = 0;
                    this->motion.mode = 0;
                    uint32 flags = ObjectSlot::Checked(player).state.render.flags;
                    ObjectSlot::Checked(player).state.render.pose.angles.euler.x = 0;
                    ObjectSlot::Checked(player).state.render.pose.angles.euler.y = 0;
                    ObjectSlot::Checked(player).state.render.flags = flags & 0xfffff7ff;
                }
            }
            break;
        }
        default:
            break;
    }
    if (settings.data->reserved_09 != 0)
        this->UpdateBank(ObjectSlot::Checked(event_slot).state.render, settings);
}

void CamelState::Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000157c, "G3L_25");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x58;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 mode = this->motion.mode;
    ContactParticipant other = event_packet.other;
    bool skip_player_check = mode == 0 && !other.Matches(player);
    if (mode == 0 && other.Matches(player))
    {
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind == 1)
        {
            uint32 desc = event_packet.other_prim;
            if (level_res.ContactSphere(desc).id == 0 && player_lifecycle.objects.mount == 0)
            {
                if (settings.data->mount_transition != 0)
                    this->motion.mode = (sint16)(kind);
                else
                    this->motion.mode = 2;
                this->motion.heading = (sint16)((uint16)actor.pose.angles.euler.z);
                player_lifecycle.LinkObject(event_slot);
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(settings.data->player_mode);
                player = &player_lifecycle.default_slot;
                player->state.render.pose.animation = 0x2a;
                player->state.render.pose.frame = 0;
                return;
            }
        }
    }
    if (!skip_player_check && other.Matches(&player_lifecycle.default_slot))
        return;
    if (!other.Empty())
    {
        if (other.Matches(player_lifecycle.objects.ptbug))
            return;
        ObjectSlot &other_recipient = other.RequireSlot();
        ObjectEventHandler target = other_recipient.state.render.event_handler;
        if (!target.Empty())
            target.Invoke(&other_recipient, game, 0x7e7, 0, frame);
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 recipient_class = classes.recipient;
        if (recipient_class - 6u < 4)
        {
            uint32 other_class = classes.other;
            if ((other_class == 9 || other_class - 3u < 3) && this->attack_enabled != 0)
            {
                const DamagePacket damage_packet = {
                    1, {0, 0, 0},
                     0, 0
                };
                target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
            }
        }
        uint32 other_class = classes.other;
        if (other_class - 6u < 4)
        {
            recipient_class = classes.recipient;
            if (recipient_class == 9 || recipient_class - 3u < 3)
            {
                if (this->knockback == 0 && this->motion.action != 5 && player_lifecycle.asset.runtime.jump.damage_timer == 0)
                {
                    player = &player_lifecycle.default_slot;
                    this->knockback = 1;
                    player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(60);
                    player_lifecycle.LoseHealth();
                }
            }
        }
    }
    const ObjectTranslation separation = ObjectTranslation::FromVector(event_packet.delta);
    actor.pose.Translate(separation);
    ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(separation);
    player = &player_lifecycle.default_slot;
    ObjectSlot::Checked(player).state.render.pose.Translate(separation);
    player->state.render.TranslateSegmentMatrices(separation);
}

void CamelState::Damage(ObjectSlot *event_slot, const ContactPacket *contact)
{
    FUNCTION_MARKER(0x00001880, "G3L_25");
    if ((contact && contact->other.Matches(event_slot)) || this->motion.action == 5 || player_lifecycle.asset.runtime.jump.damage_timer != 0)
        return;
    this->knockback = 1;
    player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(60);
    player_lifecycle.LoseHealth();
}
