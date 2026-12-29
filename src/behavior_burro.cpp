#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 BurroState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_05");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    MountProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address, false))
        return 1;
    BurroState &state = event_slot->state.behavior.burro;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot);
            return 1;
        case 2:
            if ((sint32)(sint16)game_progress.game_mode == 1 && state.motion.mode == 2)
            {
                ObjectSlot *player = game_progress.level_bindings.player;
                memmove(event_slot->state.render.pose.pos.component, ObjectSlot::Checked(player).state.render.pose.pos.component, 6);
            }
            {
                sint32 mode = state.motion.mode;
                if (mode == 0 || mode == 3)
                    state.Update(event_slot, settings, frame);
            }
            return 1;
        case 0x7ea:
            state.Update(event_slot, settings, frame);
            return 1;
        case 3:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 0x7e2:
            event_slot->state.render.pose.Translate(*event_data.translation);
            return 1;
        case 0x7eb:
            state.motion.mode = 3;
            ObjectSlot::Checked(event_slot).BurroDismount();
            return 1;
        case 0x7f1:
        case 0x7f2:
        {
            if (state.motion.action != 0)
                return 0;
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 z = event_slot->state.render.pose.pos.xyz.z;
            sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            if (difference >= 5)
                return 0;
            return state.motion.speed == 0 ? 1 : 0;
        }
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

void BurroState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000240, "G3L_05");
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
    this->attacking = 0;
    this->sliding = 0;
    this->slide_timer = 0;
    this->sound_active = 0;
    uint32 flags = actor.flags;
    actor.pose.animation = 0x11;
    actor.pose.frame = 0;
    actor.flags = flags | 0x400;
}

void ObjectPose::EmitBurroDust(uint32 angle, uint32 speed) const
{
    FUNCTION_MARKER(0x000002d0, "G3L_05");
    SVECTOR effect_size = {0x3000, 0x3000, 0x3000, 0};
    uint32 resource = named_res.Get(ResourcePuffa);
    if (resource == 0)
        return;
    angle = (uint32)(sint16)angle;
    uint32 product = FixedCosine(angle) * speed;
    uint32 x = (uint32)((sint32)product >> 12);
    product = FixedSine(angle) * speed;
    uint32 y = (uint32)((sint32)product >> 12);
    uint32 random = game_random.Next();
    SVECTOR effect_pos;
    effect_pos.vx = (sint16)((uint16)this->pos.xyz.x + (x << 3) + (random & 0x1f) - 7);
    random = game_random.Next();
    effect_pos.vy = (sint16)((uint16)this->pos.xyz.y + (y << 3) + (random & 0x1f) - 7);
    random = game_random.Next();
    uint32 z = (uint16)this->pos.xyz.z;
    effect_pos.vz = (sint16)(z + (random & 0xf) + 5);
    effect_pos.pad = 0;
    const LevelResource &effect_src = *level_res.Resource(resource);
    uint32 mesh = effect_src.ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, mesh, 0x14);
    if (effect != 0)
    {
        uint32 result = EffectPool::SetPairVelocity(effect, x, y, 8, effect->links.address);
        EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, &result);
    }
}

uint32 BurroState::Steer(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000041c, "G3L_05");
    uint32 direction = 0;
    uint32 adjusted = 0;
    uint32 vertical = game_progress.raw_controls[0].axis_y;
    if (vertical != 0 || game_progress.raw_controls[0].axis_x != 0)
    {
        uint32 horizontal = game_progress.raw_controls[0].axis_x;
        direction = AngleFromXY(0 - vertical, horizontal) + 0x400;
        if ((sint16)direction == 0)
            direction = 0x1000;
        uint32 y = game_progress.raw_controls[0].axis_y;
        uint32 square_y = y * y;
        uint32 x = game_progress.raw_controls[0].axis_x;
        if ((sint32)(square_y + x * x) < 0x2400)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            player->state.behavior.player.flags = player->state.behavior.player.flags | 0x20;
        }
    }
    sint32 signed_dir = (sint16)direction;
    if (signed_dir != 0)
        adjusted = direction + game_progress.InputCameraHeading();
    if (this->motion.action == 5)
        adjusted = 0;
    if ((sint16)adjusted != 0)
    {
        uint32 step = (uint32)settings.data->turn_step;
        StepTowardAngle(this->motion.heading, (uint32)(sint16)adjusted, step);
        uint32 target = (uint32)this->motion.heading;
        step = (uint32)settings.data->body_turn_step;
        StepTowardAngle(actor.pose.angles.euler.z, target, step);
    }
    this->motion.desired_heading = (sint16)(adjusted);
    return (uint32)signed_dir;
}

void BurroState::UpdateSpeed(uint32 direction, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000056c, "G3L_05");
    if ((sint16)direction != 0 && this->can_move != 0)
    {
        uint32 count = (uint32)settings.data->speed_count;
        sint32 limit = settings.speeds.thresholds[count - 1] - 1;
        sint32 speed = this->motion.speed;
        uint32 bits = (uint16)this->motion.speed;
        if (speed < limit)
            this->motion.speed = (sint16)(bits + 1);
    }
    else
    {
        sint32 speed = this->motion.speed;
        sint32 drag = settings.data->drag;
        uint32 drag_bits = (uint16)settings.data->drag;
        uint32 speed_bits = (uint16)this->motion.speed;
        this->motion.speed = (sint16)(drag < speed ? speed_bits - drag_bits : 0);
    }
}

void BurroState::Animate(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000005ec, "G3L_05");
    sint32 phase = this->motion.action;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (phase == 0)
    {
        if (this->motion.speed != 0)
        {
            if (actor.pose.animation == 2)
            {
                uint32 desc = actor.resource;
                actor.pose.animation = 3;
                const LevelResource &resource = *level_res.Resource(desc);
                sint32 cur_frame = actor.pose.frame;
                sint32 moving_len = resource.AnimationAt(3).frame_count;
                sint32 product = cur_frame * moving_len;
                sint32 idle_len = resource.AnimationAt(2).frame_count;
                sint32 quotient = idle_len != 0 ? product / idle_len : product < 0 ? 1 : -1;
                actor.pose.frame = (sint16)((uint32)quotient);
                ObjectPose &rider = player_lifecycle.default_slot.state.render.pose;
                rider.animation = 0x31;
                rider.frame = actor.pose.frame;
            }
            ObjectSlot::Checked(player).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            bool restart = (actor.event_flags & 0x10) != 0;
            if (!restart)
            {
                uint32 animation = actor.pose.animation;
                restart = animation - (uint32)10 < 6 || animation == 0x12;
            }
            if (restart)
            {
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
                ObjectSlot::Checked(player).state.render.pose.frame = 0;
                this->attacking = 0;
            }
            uint32 player_frame = (uint16)ObjectSlot::Checked(player).state.render.pose.frame & 7;
            uint32 random = game_random.Next();
            if (player_frame == (random & 7))
            {
                uint32 angle = (uint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x400);
                actor.pose.EmitBurroDust(angle, 4);
            }
            if (this->sound_active == 0)
            {
                pad_vibration.StartEffect(0, 1, 0x3ca2, 0x2b8, 0xffffffff, true);
                this->sound_active = 1;
            }
        }
        else
        {
            if (actor.pose.animation == 3)
            {
                uint32 desc = actor.resource;
                actor.pose.animation = 2;
                const LevelResource &resource = *level_res.Resource(desc);
                sint32 cur_frame = actor.pose.frame;
                sint32 idle_len = resource.AnimationAt(2).frame_count;
                sint32 product = cur_frame * idle_len;
                sint32 moving_len = resource.AnimationAt(3).frame_count;
                sint32 quotient = moving_len != 0 ? product / moving_len : product < 0 ? 1 : -1;
                actor.pose.frame = (sint16)((uint32)quotient);
                ObjectPose &rider = player_lifecycle.default_slot.state.render.pose;
                rider.animation = 0x50;
                rider.frame = actor.pose.frame;
            }
            ObjectSlot::Checked(player).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
            actor.event_flags = actor.event_flags & 0xffffffef;
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0 || actor.pose.animation == 0)
            {
                uint32 random = game_random.Next() & 0xfff;
                uint32 animation;
                if (random < 0x199)
                    animation = 0xb;
                else if (random < 0x332)
                    animation = 0xc;
                else if (random < 0x4cb)
                    animation = 0xd;
                else if (random < 0x664)
                    animation = 0xe;
                else if (random < 0x7fd)
                    animation = 0xf;
                else
                    animation = 0xa;
                actor.pose.animation = (uint16)animation;
                actor.pose.frame = 0;
                random = game_random.Next() & 0xfff;
                animation = random < 0x333 ? 0x4e : random < 0xfff ? 0x4f : 0x45;
                ObjectSlot::Checked(player).state.render.pose.animation = (uint16)animation;
                ObjectSlot::Checked(player).state.render.pose.frame = 0;
                this->attacking = 0;
            }
            if (this->sound_active != 0)
            {
                pad_vibration.StopEffect(0, 0x3ca2);
                this->sound_active = 0;
            }
        }
    }
    else if (phase > 0 && phase < 3)
    {
        if (this->sound_active != 0)
        {
            pad_vibration.StopEffect(0, 0x3ca2);
            this->sound_active = 0;
        }
        ObjectSlot::Checked(player).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
        actor.event_flags = actor.event_flags & 0xffffffef;
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        if ((actor.event_flags & 0x10) != 0)
        {
            actor.pose.animation = (uint16)(this->motion.speed != 0 ? 5 : 8);
            actor.pose.frame = 0;
            ObjectSlot::Checked(player).state.render.pose.animation = 0x47;
            ObjectSlot::Checked(player).state.render.pose.frame = 0;
            this->attacking = 0;
        }
    }
}

void BurroState::UpdateBank(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000098c, "G3L_05");
    uint32 direction = (uint32)this->motion.desired_heading;
    uint32 target = 0;
    if (direction != 0)
    {
        target = 0 - AngleDifference((uint32)actor.pose.angles.euler.z, direction);
        sint32 speed = this->motion.speed;
        sint32 factor = settings.data->bank_scale;
        sint32 product = speed * factor;
        sint32 divisor = settings.data->bank_divisor;
        sint32 quotient = divisor != 0 ? product / divisor : product < 0 ? 1 : -1;
        sint32 limit = (sint16)quotient;
        if ((sint32)((uint32)quotient << 16) < (sint32)(target << 16))
            target = (uint32)quotient;
        if ((sint16)target < -limit)
            target = 0 - (uint32)quotient;
    }
    StepTowardAngle(this->motion.bank, (uint32)(sint16)target, 0x20);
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

void BurroState::AlignToSlope(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000ab0, "G3L_05");
    const sint16 default_n[4] = {0, 0, 4096, 0};
    ObjectSlot *player = game_progress.level_bindings.player;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    const sint16 *normal = default_n;
    if (difference <= 0x40)
    {
        player = game_progress.level_bindings.player;
        normal = ObjectSlot::Checked(player).state.render.surface_n.component;
    }
    if (normal[2] < 0x200)
        normal = default_n;
    this->motion.slope.Align(normal, actor.pose.angles.component, settings.data->slope_step);
}

void BurroState::Move(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000df4, "G3L_05");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 direction = this->Steer(actor, settings);
    player_lifecycle.asset.runtime.movement.input_heading = (sint16)(direction);
    this->UpdateSpeed((uint32)(sint16)direction, settings);
    if (this->can_move == 0)
        return;
    this->motion.speed_idx = settings.speeds.Index(this->motion.speed);
    uint32 stride = settings.speeds.strides[this->motion.speed_idx];
    const ObjectTranslation delta = actor.pose.MoveOnSlope(this->motion.heading, (sint16)(0u - stride));
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        player_lifecycle.asset.runtime.travel.displacement.component[axis] = (sint16)delta.axis[axis];
    }
}

void BurroState::UpdateMovementFlags()
{
    FUNCTION_MARKER(0x00000f84, "G3L_05");
    this->can_move = 1;
    const SavedGroundQuery &ground = player_lifecycle.ground_query;
    uint32 surface = ground.primitive;
    uint32 slippery = 0;
    if (surface != 0)
    {
        if (ground.normal.xyz.z >= 0xb51)
            slippery = 1;
        else
        {
            uint32 type = ground.FootingMaterial();
            if ((game_progress.level_bindings.Level().SurfaceMaterial(type).flags & 8) != 0)
                slippery = 1;
        }
    }
    this->footing = (uint8)(slippery);
}

void BurroState::UpdateSlide(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000ffc, "G3L_05");
    uint32 timer = this->slide_timer;
    if (timer != 0)
        this->slide_timer = (uint8)(timer - 1);
    if (this->footing != 0 || this->slide_timer != 0)
        this->sliding = 0;
    else
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor = player->state.render.ground_pos.xyz.z;
        sint32 difference = z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference >= 5)
            this->sliding = 0;
        else
        {
            player = &player_lifecycle.default_slot;
            uint32 scale = settings.data->platform_scale << 3;
            sint16 movement[3];
            ComputeSlopeMovement(player->state.render.surface_n.component, movement, scale);
            sint32 length = (sint32)FixedVectorLength(movement[0], movement[1], movement[2]);
            if (length >= 101)
            {
                sint32 x = movement[0];
                sint32 y = movement[1];
                sint32 nz = movement[2];
                sint32 scaled_x = x * 100 / length;
                sint32 scaled_y = y * 100 / length;
                sint32 scaled_z = nz * 100 / length;
                movement[0] = (sint16)scaled_x;
                movement[1] = (sint16)scaled_y;
                movement[2] = (sint16)scaled_z;
            }
            uint32 position = (uint16)actor.pose.pos.xyz.x;
            uint32 delta = (uint16)movement[0];
            actor.pose.pos.xyz.x = (sint16)(position + delta);
            position = (uint16)actor.pose.pos.xyz.y;
            delta = (uint16)movement[1];
            actor.pose.pos.xyz.y = (sint16)(position + delta);
            position = (uint16)actor.pose.pos.xyz.z;
            delta = (uint16)movement[2];
            actor.pose.pos.xyz.z = (sint16)(position + delta);
            this->sliding = 1;
            this->motion.speed = 0;
        }
    }
    if (this->sliding == 0 && this->was_sliding != 0)
        this->slide_timer = 10;
    this->was_sliding = (uint8)(this->sliding);
}

void BurroState::ClearKnockback()
{
    FUNCTION_MARKER(0x000011c0, "G3L_05");
    if (this->knockback != 0)
        this->knockback = 0;
}

void BurroState::UpdateJump(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000011dc, "G3L_05");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ControllerButtons *input = (player->state.render.flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    if ((input->pressed & 0x80) == 0 || this->footing == 0 || this->motion.action != 0)
        return;
    sint32 speed = this->motion.speed;
    sint32 threshold = settings.speeds.thresholds[this->motion.speed_idx >> 1];
    if (speed < threshold)
    {
        uint32 index = settings.data->jump_idx;
        this->motion.speed_idx = (sint16)(index);
        this->motion.speed = (sint16)((uint16)settings.speeds.thresholds[index] - 1);
    }
    uint32 index = (uint32)this->motion.speed_idx;
    speed = this->motion.speed;
    uint32 velocity = settings.jumps[index];
    this->motion.action = 1;
    this->motion.vertical_speed = (sint16)(velocity);
    actor.pose.animation = (uint16)(speed != 0 ? 4 : 7);
    player = &player_lifecycle.default_slot;
    actor.pose.frame = 0;
    player->state.render.pose.animation = 0x44;
    player->state.render.pose.frame = 0;
}

void BurroState::UpdateAttack(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000012f0, "G3L_05");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ControllerButtons *input = (player->state.render.flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    if (this->attacking != 0 || (input->pressed & 0x20) == 0 || actor.pose.animation - (uint32)4 < 6)
        return;
    if (this->motion.speed != 0)
        actor.pose.animation = 3;
    else
    {
        actor.pose.animation = 2;
        player = &player_lifecycle.default_slot;
        player->state.render.pose.animation = 0x50;
        player->state.render.pose.frame = 0;
    }
    actor.pose.frame = 0;
    this->attacking = 1;
    this->hit_registered = 0;
    player = &player_lifecycle.default_slot;
    player->state.behavior.player.attack_count = player->state.behavior.player.attack_count + 1;
}

void BurroState::UpdateVerticalMotion(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000013c0, "G3L_05");
    sint32 phase = this->motion.action;
    this->airborne = 0;
    if (phase < 0 || phase > 5 || phase == 3)
        return;
    if (phase == 1)
        this->motion.action = 2;
    else if (phase == 2)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        sint32 player_z = player->state.render.pose.pos.xyz.z;
        sint32 floor = player->state.render.ground_pos.xyz.z;
        uint32 floor_bits = (uint16)player->state.render.ground_pos.xyz.z;
        if (player_z - 64 < floor && floor < player_z + 256)
        {
            actor.pose.pos.xyz.z = (sint16)floor_bits;
            sint32 speed = this->motion.speed;
            this->motion.vertical_speed = 0;
            this->motion.action = 0;
            actor.pose.animation = (uint16)(speed != 0 ? 6 : 9);
            player = &player_lifecycle.default_slot;
            actor.pose.frame = 0;
            player->state.render.pose.animation = 0x48;
            player->state.render.pose.frame = 0;
        }
    }
    else
    {
        if ((phase == 4 || phase == 5) && (actor.event_flags & 0x10) != 0)
            this->motion.action = 0;
        ObjectSlot *player = &player_lifecycle.default_slot;
        sint32 player_z = player->state.render.pose.pos.xyz.z;
        sint32 floor = player->state.render.ground_pos.xyz.z;
        if (player_z - 64 < floor && floor < player_z + 256)
        {
            sint32 z = actor.pose.pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            if (difference >= 5)
            {
                player = &player_lifecycle.default_slot;
                actor.pose.pos.xyz.z = (sint16)((uint16)player->state.render.ground_pos.xyz.z);
            }
            this->motion.vertical_speed = 0;
            return;
        }
    }
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 velocity = (uint16)this->motion.vertical_speed;
    actor.pose.pos.xyz.z = (sint16)(z + velocity);
    velocity = (uint16)this->motion.vertical_speed;
    uint32 gravity = settings.data->gravity;
    this->motion.vertical_speed = (sint16)(velocity + gravity);
}

void ObjectSlot::BurroDismount()
{
    FUNCTION_MARKER(0x00001538, "G3L_05");
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 angle = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z;
    ObjectSlot::Checked(player);
    uint32 cosine = FixedCosine(angle - 0x400);
    angle = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z;
    ObjectSlot::Checked(player).state.behavior.player.velocity[0] = (uint32)((sint32)cosine >> 5);
    uint32 sine = FixedSine(angle - 0x400);
    ObjectSlot::Checked(player).state.behavior.player.velocity[1] = (uint32)((sint32)sine >> 5);
    ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 0x96;
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    uint32 flags = motion_state.flags;
    player_lifecycle.objects.mount = 0;
    motion_state.flags = (uint16)(flags & 0xfffe);
    ObjectRenderState &actor = this->state.render;
    actor.pose.animation = 1;
    actor.pose.frame = 0;
}

void BurroState::UpdateRide(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000015bc, "G3L_05");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot *player = game_progress.level_bindings.player;
    const ControllerButtons *input = (ObjectSlot::Checked(player).state.render.flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    this->UpdateMovementFlags();
    this->UpdateVerticalMotion(actor, settings);
    this->UpdateSlide(actor, settings);
    if (this->sliding == 0)
        this->Move(event_slot, settings);
    this->AlignToSlope(actor, settings);
    this->Animate(actor);
    if (this->sliding == 0)
    {
        this->UpdateJump(actor, settings);
        this->UpdateAttack(actor);
    }
    this->ClearKnockback();
    if (settings.data->allow_dismount != 0)
    {
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        sint32 difference = z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference < 5 && this->footing != 0 && this->motion.action == 0 && game_progress.cur_level - (uint32)0xb >= 5)
        {
            uint32 buttons = input->pressed;
            if ((buttons & 0x40) != 0 && player_lifecycle.ground_query.kind == 3)
            {
                if (player_lifecycle.default_slot.state.render.surface_n.xyz.z >= 0xfaf && this->sliding == 0)
                {
                    this->motion.mode = 3;
                    this->sound_active = 0;
                }
            }
        }
    }
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x);
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y);
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z);
    if (this->motion.mode == 3)
    {
        ObjectSlot::Checked(event_slot).BurroDismount();
        pad_vibration.StopEffect(0, 0x3ca2);
    }
}

void BurroState::Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001824, "G3L_05");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (player->state.behavior.player.mode - 4 >= 2)
    {
        sint32 z = player->state.render.pose.pos.xyz.z;
        sint32 threshold = game_progress.level_bindings.Level().minimum_height;
        if (z < threshold)
        {
            player_lifecycle.BeginDeathFade(player, frame);
            return;
        }
    }
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    switch (this->motion.mode)
    {
        case 0:
        case 4:
            if (settings.data->animate_idle != 0)
            {
                actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                {
                    actor.pose.animation = 0x11;
                    actor.pose.frame = 0;
                }
            }
            break;
        case 2:
            player = &player_lifecycle.default_slot;
            actor.CopyTerrainContact(player->state.render);
            this->UpdateRide(event_slot, settings);
            voice_stream.RequestRandom(0x7a, 0x258);
            break;
        case 3:
        {
            uint32 desc = actor.resource;
            if (level_res.Resource(desc)->anims == 0)
                this->motion.mode = 0;
            else
            {
                actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                {
                    player = &player_lifecycle.default_slot;
                    actor.pose.animation = 0x10;
                    actor.pose.frame = 0;
                    this->motion.mode = 0;
                    uint32 flags = player->state.render.flags;
                    player->state.render.pose.angles.euler.x = 0;
                    player->state.render.pose.angles.euler.y = 0;
                    player->state.render.flags = flags & 0xfffff7ff;
                }
            }
            break;
        }
    }
    if (settings.data->reserved_09 != 0)
        this->UpdateBank(ObjectSlot::Checked(event_slot).state.render, settings);
}

void BurroState::Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001a00, "G3L_05");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 mode = this->motion.mode;
    ContactParticipant other = event_packet.other;
    if (mode == 0)
    {
        if (!other.Matches(player) || (sint32)event_packet.other_kind != 1)
            return;
        uint32 desc = event_packet.other_prim;
        if (level_res.ContactSphere(desc).id != 0 || player_lifecycle.objects.mount != 0)
            return;
        player_lifecycle.LinkObject(event_slot);
        if (player_lifecycle.objects.mount != event_slot)
            return;
        this->motion.mode = 2;
        uint32 heading = (uint16)actor.pose.angles.euler.z;
        actor.pose.animation = 0x12;
        actor.pose.frame = 0;
        this->motion.speed = 0;
        this->motion.action = 0;
        this->motion.heading = (sint16)(heading);
        player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(settings.data->player_mode);
        player = &player_lifecycle.default_slot;
        player->state.render.pose.animation = 0x45;
        player->state.render.pose.frame = 0;
        return;
    }
    if (mode != 2 || other.Matches(player))
        return;
    if (!other.Empty())
    {
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 recipient_class = classes.recipient;
        if (recipient_class - 6 < 4)
        {
            uint32 other_class = classes.other;
            if ((other_class == 9 || other_class - 3 < 3) && this->attacking != 0)
            {
                player = &player_lifecycle.default_slot;
                const DamagePacket damage_packet = {
                    1, {0, 0, 0},
                     0, 0
                };
                event_packet.recipient = ContactParticipant::From(player);
                ObjectSlot &other_recipient = other.RequireSlot();
                ObjectEventHandler target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
                if (this->hit_registered == 0)
                {
                    audio_state.PlayDefaultEffect(0x810, 0);
                    player = &player_lifecycle.default_slot;
                    const MATRIX *part = game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance(14));
                    uint32 z = (uint32)part->t[2];
                    uint32 x = (uint32)part->t[0];
                    uint32 y = (uint32)part->t[1];
                    game_progress.effect_pool.SpawnWhackBurst(x, y, z);
                    this->hit_registered = 1;
                    pad_vibration.StartEffect(0, 1, 0xffffffff, 0x333, 6, false);
                }
            }
        }
        uint32 other_class = classes.other;
        if (other_class - 6 < 4)
        {
            recipient_class = classes.recipient;
            if ((recipient_class == 9 || recipient_class - 3 < 3) && this->knockback == 0 && this->motion.action != 5 && player_lifecycle.asset.runtime.jump.damage_timer == 0)
            {
                player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(0x3c);
                player_lifecycle.LoseHealth();
                this->motion.speed = 0;
                this->knockback = 1;
                voice_stream.RequestRandom(8, 5);
                pad_vibration.StartEffect(0, 1, 0xffffffff, 0x1000, 0x12, false);
                audio_state.PlayDefaultEffect(0x813, 0);
            }
        }
    }
    if ((sint32)event_packet.kind == 1)
    {
        uint32 desc = event_packet.primitive;
        if (level_res.ContactSphere(desc).type == 8)
            return;
    }
    if (!event_packet.RequiresSeparation(ContactPacket::AlwaysSeparate))
        return;
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    uint32 offset = (uint32)(uint16)event_packet.delta.vx;
    actor.pose.pos.xyz.x = (sint16)(position + offset);
    position = (uint16)actor.pose.pos.xyz.y;
    offset = (uint32)(uint16)event_packet.delta.vy;
    actor.pose.pos.xyz.y = (sint16)(position + offset);
    position = (uint16)actor.pose.pos.xyz.z;
    offset = (uint32)(uint16)event_packet.delta.vz;
    actor.pose.pos.xyz.z = (sint16)(position + offset);
    ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
    player = &player_lifecycle.default_slot;
    offset = (uint32)(uint16)event_packet.delta.vx;
    position = (uint16)player->state.render.pose.pos.xyz.x;
    player->state.render.pose.pos.xyz.x = (sint16)(position + offset);
    position = (uint16)player->state.render.pose.pos.xyz.y;
    offset = (uint32)(uint16)event_packet.delta.vy;
    player->state.render.pose.pos.xyz.y = (sint16)(position + offset);
    position = (uint16)player->state.render.pose.pos.xyz.z;
    offset = (uint32)(uint16)event_packet.delta.vz;
    player->state.render.pose.pos.xyz.z = (sint16)(position + offset);
    player->state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
}
