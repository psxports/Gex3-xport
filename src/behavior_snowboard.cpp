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

uint32 SnowboardState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_17");
    uint32 frame = guest_stack - 0x20;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    SnowboardProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address))
        return 1;
    SnowboardState &state = event_slot->state.behavior.snowboard;
    switch (message)
    {
        case 1:
            state.Initialize(shared.snowboard_sound);
            return 1;
        case 2:
            if ((sint32)(sint16)game_progress.game_mode != 1)
            {
                state.Update(event_slot, game, settings, shared.snowboard_sound, frame);
                return 1;
            }
            if (state.motion.mode != 2)
                return 1;
            {
                ObjectSlot *player = game_progress.level_bindings.player;
                memmove(event_slot->state.render.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component, 6);
            }
            return 1;
        case 3:
        case 0x12:
            if ((sint32)(sint16)game_progress.game_mode != 1)
                state.Collide(event_slot, game, settings, frame);
            return 1;
        case 4:
            shared.snowboard_sound.StopPlayback(4);
            return 1;
        case 8:
            if (event_data.damage)
                state.Damage(event_slot, event_data.contact);
            return 1;
        case 0x7eb:
            state.exit_requested = 1;
            return 1;
        case 0x7f1:
            return 0;
        case 0x7f2:
            return state.motion.action == 0 ? 1 : 0;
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

void SnowboardState::Initialize(SoundEffectState &sound)
{
    FUNCTION_MARKER(0x000001ec, "G3L_17");
    this->motion.mode = 0;
    this->motion.vertical_speed = 0;
    this->motion.slope.normal.xyz.x = 0;
    this->motion.slope.normal.xyz.y = 0;
    this->motion.slope.normal.xyz.z = 0;
    this->motion.bank = 0;
    this->cycle = 0;
    this->exit_requested = 0;
    sound.Clear();
    sound.sound = 0x90e;
    sound.volume = 40;
    sound.radius = 0x157c;
}

void ObjectPose::EmitSnowboardDust(uint32 heading, uint32 speed) const
{
    FUNCTION_MARKER(0x0000023c, "G3L_17");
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
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, model, 20);
    if (effect != 0)
    {
        EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, 0);
    }
}

uint32 SnowboardState::Steer(ObjectRenderState &actor, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00000368, "G3L_17");
    uint32 input_heading = 0;
    uint32 desired = 0;
    uint32 y = game_progress.raw_controls[0].axis_y;
    bool input = y != 0;
    if (!input)
        input = game_progress.raw_controls[0].axis_x != 0;
    if (input)
    {
        uint32 x = game_progress.raw_controls[0].axis_x;
        input_heading = AngleFromXY(0u - y, x) + 0x400;
        if ((input_heading & 0xffff) == 0)
            input_heading = 0x1000;
        y = game_progress.raw_controls[0].axis_y;
        uint32 yy = y * y;
        x = game_progress.raw_controls[0].axis_x;
        if ((sint32)(yy + x * x) < 0x2400)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            ObjectSlot::Checked(player).state.behavior.player.flags = ObjectSlot::Checked(player).state.behavior.player.flags | 0x20;
        }
    }
    if ((input_heading & 0xffff) != 0)
        desired = input_heading + game_progress.InputCameraHeading();
    if (this->motion.action == 3)
        desired = 0;
    else
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        SupportFace face = ObjectSlot::Checked(player).state.render.floor_face;
        if (!face.Empty() && (face.Material() & 15) == 2)
            desired = 0;
    }
    ObjectSlot *player = game_progress.level_bindings.player;
    if (ObjectSlot::Checked(player).state.render.surface_n.xyz.z < 4000)
    {
        uint32 normal_y = (uint32)ObjectSlot::Checked(player).state.render.surface_n.xyz.y;
        uint32 normal_x = (uint32)ObjectSlot::Checked(player).state.render.surface_n.xyz.x;
        uint32 downhill = Atan2(normal_y, normal_x);
        downhill = (uint32)(sint32)(sint16)(downhill + 0x400);
        StepTowardAngle(this->motion.heading, downhill, 16);
        if ((desired & 0xffff) == 0)
            desired = (uint16)this->motion.heading;
    }
    if ((desired & 0xffff) != 0)
    {
        uint32 mode = (uint16)this->motion.action;
        if (mode - 1u >= 2)
        {
            uint32 step = (uint32)settings.data->turn_step;
            StepTowardAngle(this->motion.heading, (uint32)(sint32)(sint16)desired, step);
        }
        uint32 step = (uint32)settings.data->body_turn_step;
        StepTowardAngle(actor.pose.angles.euler.z, (uint32)(sint32)(sint16)desired, step);
    }
    sint32 speed = this->motion.speed;
    this->motion.desired_heading = (sint16)(desired);
    if (speed == 0)
        this->motion.heading = (sint16)((uint16)actor.pose.angles.euler.z);
    return (uint32)(sint32)(sint16)input_heading;
}

void SnowboardState::UpdateSpeed(uint32 input, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00000570, "G3L_17");
    if (this->motion.action != 0)
        return;
    if (this->reset_speed != 0)
    {
        this->motion.speed = 2;
        this->reset_speed = 0;
    }
    bool slippery = false;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (ObjectSlot::Checked(player).state.render.surface_n.xyz.z < 4000)
    {
        uint32 normal_y = (uint32)ObjectSlot::Checked(player).state.render.surface_n.xyz.y;
        uint32 normal_x = (uint32)ObjectSlot::Checked(player).state.render.surface_n.xyz.x;
        uint32 downhill = Atan2(normal_y, normal_x);
        downhill = (uint32)(sint32)(sint16)(downhill + 0x400);
        uint32 heading = (uint32)this->motion.heading;
        uint32 turn = AngleDifference(heading, downhill);
        bool negative = (sint16)turn < 0;
        heading = (uint32)this->motion.heading;
        turn = AngleDifference(heading, downhill);
        if (negative)
            turn = 0u - turn;
        if ((sint16)turn < 0x200)
            input = 1;
    }
    else
    {
        SupportFace face = ObjectSlot::Checked(player).state.render.floor_face;
        if (!face.Empty() && (face.Material() & 15) == 2)
        {
            sint32 speed = this->motion.speed;
            slippery = true;
            if (speed == 0)
                this->motion.speed = 2;
        }
    }
    if (slippery)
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
        this->motion.speed = (sint16)(step < speed ? speed_bits - step_bits : 2);
    }
}

void SnowboardState::Animate(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000734, "G3L_17");
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
    uint32 original_desc = ObjectSlot::Checked(player).state.render.resource;
    uint32 desc = level_res.FindByName((const uint8 *)"gexsnwb_");
    uint32 original_anim = ObjectSlot::Checked(player).state.render.pose.animation;
    if (desc != 0)
    {
        ObjectSlot::Checked(player).state.render.resource = desc;
        bool remap = true;
        uint32 animation = 0;
        if (original_anim == 0x31)
            animation = 0;
        else if (original_anim == 0x32)
            animation = 1;
        else if (original_anim == 0x33)
            animation = 2;
        else if (original_anim == 0x29)
            animation = 3;
        else
            remap = false;
        if (remap)
        {
            ObjectSlot::Checked(player).state.render.pose.animation = (uint16)animation;
            ObjectSlot::Checked(player).state.render.PlayAnimationSounds();
        }
        ObjectSlot::Checked(player).state.render.resource = original_desc;
        ObjectSlot::Checked(player).state.render.pose.animation = (uint16)original_anim;
    }
    uint32 animation = ObjectSlot::Checked(player).state.render.pose.animation;
    if (animation == 0x29 || animation == 0x33)
    {
        if ((ObjectSlot::Checked(player).state.render.event_flags & 0x10) == 0)
            return;
        ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
        ObjectSlot::Checked(player).state.render.pose.frame = 0;
    }
    else if (this->motion.speed > 2)
    {
        if (this->motion.action == 0)
        {
            uint32 heading = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x400);
            actor.pose.EmitSnowboardDust(heading, 4);
        }
        if ((ObjectSlot::Checked(player).state.render.event_flags & 0x10) == 0)
            return;
        uint32 cycle_val = this->cycle + 1;
        this->cycle = (uint8)(cycle_val);
        ObjectSlot::Checked(player).state.render.pose.animation = (uint16)((cycle_val & 255) == 3 ? 0x32 : 0x31);
        return;
    }
    else
        ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
    this->cycle = 0;
}

void SnowboardState::UpdateBank(ObjectRenderState &actor, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x000008d8, "G3L_17");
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

void SnowboardState::AlignToSlope(ObjectRenderState &actor, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x000009fc, "G3L_17");
    const sint16 default_n[4] = {0, 0, 4096, 0};
    ObjectSlot *player = game_progress.level_bindings.player;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    const sint16 *normal = default_n;
    if (difference < 65)
    {
        player = game_progress.level_bindings.player;
        normal = ObjectSlot::Checked(player).state.render.surface_n.component;
    }
    if (normal[2] < 0xb50)
        normal = default_n;
    this->motion.slope.Align(normal, actor.pose.angles.component, settings.data->slope_step);
}

void SnowboardState::Move(ObjectSlot *event_slot, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00000d40, "G3L_17");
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

void SnowboardState::CheckFooting()
{
    FUNCTION_MARKER(0x00000ecc, "G3L_17");
    this->footing = 1;
    this->can_move = 1;
}

void SnowboardState::FollowPlatform(ObjectSlot *event_slot, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00000edc, "G3L_17");
    if (this->footing != 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = player->state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    if (difference >= 5)
        return;
    player = &player_lifecycle.default_slot;
    uint32 scale = (uint32)settings.data->platform_scale;
    sint16 movement[3];
    ComputeSlopeMovement(player->state.render.surface_n.component, movement, scale);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 position = (uint16)actor.pose.pos.component[axis];
        uint32 delta = (uint16)movement[axis];
        actor.pose.pos.component[axis] = (sint16)(position + delta);
    }
}

void SnowboardState::RequestJump(ObjectRenderState &actor, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00000f98, "G3L_17");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ControllerButtons *controls = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    if ((controls->pressed & 0x80) == 0)
    {
        player = game_progress.level_bindings.player;
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        sint32 difference = z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference < 129)
            return;
    }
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
    sint32 jump_idx = this->motion.speed_idx;
    uint32 velocity = settings.jumps[jump_idx];
    this->motion.action = 1;
    this->motion.vertical_speed = (sint16)(velocity);
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.pose.animation = 0x29;
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player).state.render.pose.frame = 0;
}

void PlayerLifecycle::UpdateSnowboardTrick()
{
    FUNCTION_MARKER(0x000010d0, "G3L_17");
    ObjectSlot *player = &this->default_slot;
    const ControllerButtons *controls = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    uint32 buttons = controls->pressed;
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    bool active = false;
    if ((buttons & 0x20) != 0)
    {
        active = ObjectSlot::Checked(player).state.render.pose.animation == 0x33;
        if (!active)
        {
            uint32 flags = ObjectSlot::Checked(player).state.behavior.player.flags;
            ObjectSlot::Checked(player).state.render.pose.animation = 0x33;
            ObjectSlot::Checked(player).state.render.pose.frame = 0;
            uint32 count = ObjectSlot::Checked(player).state.behavior.player.attack_count;
            ObjectSlot::Checked(player).state.behavior.player.flags = flags & 0xfffefff7;
            ObjectSlot::Checked(player).state.behavior.player.attack_count = count + 1;
        }
    }
    if (!active)
        active = ObjectSlot::Checked(player).state.render.pose.animation == 0x33;
    if (!active)
        return;
    costume_state.RestoreFirstModelPart();
}

void SnowboardState::UpdateGroundMotion(ObjectRenderState &actor, const SnowboardProfile &settings)
{
    FUNCTION_MARKER(0x00001198, "G3L_17");
    sint32 mode = this->motion.action;
    if (mode == 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        sint32 player_z = ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        if (player_z - 64 < floor && floor < player_z + 256)
        {
            sint32 z = actor.pose.pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            if (difference >= 5)
            {
                player = &player_lifecycle.default_slot;
                actor.pose.pos.xyz.z = (sint16)((uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.z);
            }
            this->motion.vertical_speed = 0;
            return;
        }
    }
    else if (mode == 1)
        this->motion.action = 2;
    else if (mode == 2)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        sint32 player_z = ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        uint32 floor_bits = (uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        if (player_z - 64 < floor && floor < player_z + 256)
        {
            actor.pose.pos.xyz.z = (sint16)floor_bits;
            this->motion.vertical_speed = 0;
            this->motion.action = 0;
        }
    }
    else if (mode == 3)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        if ((ObjectSlot::Checked(player).state.render.event_flags & 0x10) != 0)
            this->motion.action = 0;
        return;
    }
    else
        return;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 velocity = (uint16)this->motion.vertical_speed;
    actor.pose.pos.xyz.z = (sint16)(z + velocity);
    velocity = (uint16)this->motion.vertical_speed;
    uint32 gravity = settings.data->gravity;
    this->motion.vertical_speed = (sint16)(velocity + gravity);
}

void PlayerLifecycle::ReleaseSnowboardAttachment(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000012fc, "G3L_17");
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

void SnowboardState::UpdateRide(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001374, "G3L_17");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    this->CheckFooting();
    this->Move(event_slot, settings);
    this->RequestJump(actor, settings);
    player_lifecycle.UpdateSnowboardTrick();
    player_lifecycle.ReleaseSnowboardAttachment(game, frame);
    this->UpdateGroundMotion(ObjectSlot::Checked(event_slot).state.render, settings);
    this->FollowPlatform(event_slot, settings);
    if (this->exit_requested != 0)
        this->motion.mode = 3;
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x);
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y);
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
    }
}

void SnowboardState::Update(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, SoundEffectState &sound, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000014c0, "G3L_17");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    sint32 mode = this->motion.mode;
    switch (mode)
    {
        case 0:
        case 4:
            break;
        case 1:
        {
            ObjectSlot *player = game_progress.level_bindings.player;
            ObjectSlot::Checked(player).state.render.pose.frame = 0;
            player = &player_lifecycle.default_slot;
            this->motion.mode = 2;
            this->motion.action = 0;
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                this->motion.slope.normal.component[axis] = ObjectSlot::Checked(player).state.render.surface_n.component[axis];
            }
            costume_state.Apply(player, (const uint8 *)"gexsnwb_", frame);
            actor.flags = actor.flags | 0x800;
            break;
        }
        case 2:
        {
            this->UpdateRide(event_slot, game, settings, frame);
            if ((uint16)settings.data->reserved_04 != 0)
                this->UpdateBank(ObjectSlot::Checked(event_slot).state.render, settings);
            ObjectSlot *player = game_progress.level_bindings.player;
            SupportFace face = ObjectSlot::Checked(player).state.render.floor_face;
            bool slippery = !face.Empty();
            if (slippery)
                slippery = (face.Material() & 15) == 2;
            uint32 flags = actor.flags;
            actor.flags = slippery ? flags | 0x20000000 : flags & 0xdfffffff;
            player = game_progress.level_bindings.player;
            flags = ObjectSlot::Checked(player).state.render.flags;
            ObjectSlot::Checked(player).state.render.flags = slippery ? flags | 0x20000000 : flags & 0xdfffffff;
            voice_stream.RequestRandom(0x6a, 600);
            break;
        }
        case 3:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            this->motion.mode = 0;
            costume_state.Apply(player, (const uint8 *)"gexsnow_", frame);
            uint32 flags = actor.flags;
            player = &player_lifecycle.default_slot;
            actor.pose.angles.euler.x = 0;
            actor.pose.angles.euler.y = 0;
            actor.flags = flags & 0xfffff7ff;
            ObjectSlot::Checked(player).state.render.pose.angles.euler.x = 0;
            ObjectSlot::Checked(player).state.render.pose.angles.euler.y = 0;
            break;
        }
        default:
            break;
    }
    if ((uint32)mode < 5)
        mode = this->motion.mode;
    uint32 request = 0;
    if (mode == 2 && this->motion.action == 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        if (ObjectSlot::Checked(player).state.render.pose.animation != 0x33)
        {
            uint32 x = (uint16)actor.pose.pos.xyz.x;
            uint32 previous = (uint16)actor.prev_pose.pos.xyz.x;
            x -= previous;
            uint32 signed_x = (uint32)(sint32)(sint16)x;
            uint32 xx = signed_x * signed_x;
            sint32 count = settings.data->speed_count;
            uint32 maximum = (uint32)(sint16)settings.speeds.strides[count - 1];
            uint32 y = (uint16)actor.pose.pos.xyz.y;
            previous = (uint16)actor.prev_pose.pos.xyz.y;
            y -= previous;
            uint32 signed_y = (uint32)(sint32)(sint16)y;
            uint32 yy = signed_y * signed_y;
            uint32 z = (uint16)actor.pose.pos.xyz.z;
            previous = (uint16)actor.prev_pose.pos.xyz.z;
            z -= previous;
            uint32 signed_z = (uint32)(sint32)(sint16)z;
            uint32 zz = signed_z * signed_z;
            uint32 denominator = maximum * maximum;
            uint32 distance = xx + yy + zz;
            sint32 numerator = (sint32)(distance * 400);
            sint32 quotient = denominator == 0 ? (numerator < 0 ? 1 : -1) : numerator / (sint32)denominator;
            request = ((sint32)denominator >> 5) < (sint32)distance ? 1 : 0;
            sound.pitch = (uint16)((uint32)quotient - 200);
        }
    }
    sound.UpdatePlayback(0, request);
}

void SnowboardState::Collide(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000017b4, "G3L_17");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x40;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 mode = this->motion.mode;
    ContactParticipant other = event_packet.other;
    ObjectSlot::Checked(player);
    bool skip_player_check = mode == 0 && !other.Matches(player);
    if (mode == 0 && other.Matches(player) && ObjectSlot::Checked(player).state.behavior.player.action != 0x4000000)
    {
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind == 1)
        {
            uint32 desc = event_packet.other_prim;
            if (level_res.ContactSphere(desc).id == 0 && player_lifecycle.objects.mount == 0 && this->exit_requested == 0)
            {
                this->motion.mode = (sint16)(kind);
                this->motion.heading = (sint16)((uint16)actor.pose.angles.euler.z);
                player_lifecycle.LinkObject(event_slot);
                player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(settings.data->player_mode);
                player = game_progress.level_bindings.player;
                ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
                player = game_progress.level_bindings.player;
                ObjectSlot::Checked(player).state.render.pose.frame = 0;
                return;
            }
        }
    }
    if (!skip_player_check && other.Matches(&player_lifecycle.default_slot))
        return;
    sint32 side = (sint32)event_packet.kind;
    sint32 kind = (sint32)event_packet.other_kind;
    uint32 first_desc = event_packet.primitive;
    uint32 desc = event_packet.other_prim;
    bool translate = event_packet.RequiresSeparation(ContactPacket::CheckMaterial);
    if (translate)
    {
        if (this->motion.action == 2)
        {
            translate = side == 1;
            if (translate)
                translate = level_res.ContactSphere(first_desc).id != 2;
        }
    }
    if (translate)
    {
        bool reset_speed_val = true;
        if (kind == 3)
        {
            const TerrainHeader &mesh = level_res.Terrain(game_progress.level_bindings.Level().root);
            uint32 index = (uint32)level_res.CollisionFace(desc).normal;
            const CollisionNormals ns = level_res.Normals(mesh.ns, mesh.n_count);
            sint16 normal[3];
            col_state.DecodeNormal(index, ns, normal);
            if (normal[2] > 1400)
                reset_speed_val = false;
        }
        if (kind == 1 && (level_res.ContactSphere(desc).flags & 0x2000) == 0)
            reset_speed_val = false;
        const ObjectTranslation separation = ObjectTranslation::FromVector(event_packet.delta);
        actor.pose.Translate(separation);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(separation);
        player = &player_lifecycle.default_slot;
        ObjectSlot::Checked(player).state.render.pose.Translate(separation);
        ObjectSlot::Checked(player).state.render.TranslateSegmentMatrices(separation);
        if (reset_speed_val)
            this->reset_speed = 1;
    }
    if (!other.Empty())
    {
        ObjectSlot &other_recipient = other.RequireSlot();
        ObjectEventHandler target = other_recipient.state.render.event_handler;
        if (!target.Empty())
        {
            player = &player_lifecycle.default_slot;
            target.Invoke(&other_recipient, game, 0x7da, PackedObjectIdentity::From(player), frame);
        }
    }
}

void SnowboardState::Damage(ObjectSlot *event_slot, const ContactPacket *contact)
{
    FUNCTION_MARKER(0x00001aac, "G3L_17");
    if ((contact && contact->other.Matches(event_slot)) || this->motion.action == 3)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (ObjectSlot::Checked(player).state.render.pose.animation == 0x33)
        return;
    player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    this->motion.action = 3;
    ObjectSlot::Checked(player).state.render.pose.animation = 16;
    ObjectSlot::Checked(player).state.render.pose.frame = 0;
    player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(60);
    player_lifecycle.LoseHealth();
}
