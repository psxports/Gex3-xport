#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 KangaState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_03");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    MountProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address, false))
        return 1;
    KangaState &state = event_slot->state.behavior.kanga;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot);
            return 1;
        case 2:
            return 1;
        case 3:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 0x7ea:
            state.Update(event_slot, settings, frame);
            return 1;
        case 0x7e2:
            event_slot->state.render.pose.Translate(*event_data.translation);
            return 1;
        case 0x7f1:
        case 0x7f2:
            if (state.motion.action != 0)
                return 0;
            break;
        case 0x7f3:
            break;
        default:
            return 0;
    }
    sint32 z = event_slot->state.render.pose.pos.xyz.z;
    sint32 floor = player_lifecycle.default_slot.state.render.ground_pos.xyz.z;
    sint32 distance = z - floor;
    if (distance < 0)
        distance = -distance;
    if (distance >= 5)
        return 0;
    if (message != 0x7f3 && state.motion.speed != 0)
        return 0;
    return 1;
}

void KangaState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000001c4, "G3L_03");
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
}

void ObjectPose::EmitKangaDust(uint32 heading, uint32 speed) const
{
    FUNCTION_MARKER(0x00000224, "G3L_03");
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

uint32 KangaState::Steer(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000370, "G3L_03");
    uint32 heading = 0;
    uint32 target = 0;
    uint32 y = game_progress.raw_controls[0].axis_y;
    bool input = y != 0;
    if (!input)
        input = game_progress.raw_controls[0].axis_x != 0;
    if (input)
    {
        uint32 x = game_progress.raw_controls[0].axis_x;
        heading = AngleFromXY(0 - y, x) + 0x400;
        if ((uint16)heading == 0)
            heading = 0x1000;
        y = game_progress.raw_controls[0].axis_y;
        uint32 y_squared = y * y;
        x = game_progress.raw_controls[0].axis_x;
        if ((sint32)(y_squared + x * x) < 0x2400)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            player->state.behavior.player.flags = player->state.behavior.player.flags | 0x20;
        }
    }
    uint32 result = (uint32)(sint32)(sint16)heading;
    if (result != 0)
        target = heading + game_progress.InputCameraHeading();
    if (this->motion.action == 5)
        target = 0;
    uint32 signed_target = (uint32)(sint32)(sint16)target;
    if (signed_target != 0)
    {
        uint32 step = (uint32)settings.data->turn_step;
        StepTowardAngle(this->motion.heading, signed_target, step);
        uint32 current = (uint32)this->motion.heading;
        step = (uint32)settings.data->body_turn_step;
        StepTowardAngle(actor.pose.angles.euler.z, current, step);
    }
    this->motion.desired_heading = (sint16)(target);
    return result;
}

void KangaState::UpdateSpeed(uint32 heading, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000004c0, "G3L_03");
    bool accelerate = (uint16)heading != 0;
    if (accelerate)
        accelerate = this->can_move != 0;
    if (accelerate)
    {
        sint32 count = settings.data->speed_count;
        sint32 maximum = settings.speeds.thresholds[count - 1] - 1;
        sint32 speed = this->motion.speed;
        uint32 speed_bits = (uint16)this->motion.speed;
        if (speed < maximum)
            this->motion.speed = (sint16)(speed_bits + 1);
    }
    else
    {
        sint32 speed = this->motion.speed;
        sint32 step = settings.data->drag;
        uint32 step_bits = (uint16)settings.data->drag;
        uint32 speed_bits = (uint16)this->motion.speed;
        if (step < speed)
            this->motion.speed = (sint16)(speed_bits - step_bits);
        else
            this->motion.speed = 0;
    }
}

void KangaState::Animate(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000540, "G3L_03");
    sint32 speed = this->motion.speed;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (speed != 0)
    {
        uint32 desc = actor.resource;
        if (level_res.Resource(desc)->anims != 0)
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                actor.pose.animation = 0;
                ObjectSlot::Checked(player).state.render.pose.animation = 49;
                this->attacking = 0;
            }
        }
        ObjectSlot::Checked(player).state.render.pose.frame = (sint16)((uint16)actor.pose.frame);
        uint32 jump_bits = (uint16)this->motion.action;
        if (jump_bits - 4 >= 2 && this->attacking == 0)
            actor.pose.animation = 0;
        sint32 jump = this->motion.action;
        if (jump != 0 && jump != 4 && jump != 5 && this->attacking == 0)
            actor.pose.animation = 1;
        uint32 phase = (uint16)ObjectSlot::Checked(player).state.render.pose.frame & 7;
        uint32 random = game_random.Next();
        if (phase == (random & 7) && this->motion.action == 0)
        {
            uint32 heading = (uint32)(sint32)(sint16)((uint16)actor.pose.angles.euler.z + 0x400);
            actor.pose.EmitKangaDust(heading, 4);
        }
    }
    else
    {
        sint32 jump = this->motion.action;
        if (jump != 0 && jump != 4 && jump != 5 && this->attacking == 0)
            actor.pose.animation = 1;
        uint32 desc = actor.resource;
        if (level_res.Resource(desc)->anims != 0)
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 random = game_random.Next() & 0xfff;
                uint32 animation = random < 0x199 ? 6 : random < 0x332 ? 7 : random < 0x4cb ? 8 : 5;
                actor.pose.animation = (uint16)animation;
                ObjectSlot::Checked(player).state.render.pose.animation = 41;
                this->attacking = 0;
            }
        }
        ObjectSlot::Checked(player).state.render.pose.frame = (sint16)((uint16)actor.pose.frame);
    }
}

void KangaState::Move(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000072c, "G3L_03");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 heading = this->Steer(actor, settings);
    player_lifecycle.asset.runtime.movement.input_heading = (sint16)(heading);
    this->UpdateSpeed((uint32)(sint32)(sint16)heading, settings);
    if (this->can_move != 0)
    {
        this->motion.speed_idx = settings.speeds.Index(this->motion.speed);
        uint32 stride = settings.speeds.strides[this->motion.speed_idx];
        const ObjectTranslation delta = actor.pose.MoveOnSlope(this->motion.heading, (sint16)(0u - stride));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            player_lifecycle.asset.runtime.travel.displacement.component[axis] = (sint16)delta.axis[axis];
        }
    }
    if (this->motion.action == 5)
    {
        uint32 coord = (uint16)actor.pose.pos.xyz.x;
        uint32 change = (uint16)this->reaction_x;
        actor.pose.pos.xyz.x = (sint16)(coord + change);
        coord = (uint16)actor.pose.pos.xyz.y;
        change = (uint16)this->reaction_y;
        actor.pose.pos.xyz.y = (sint16)(coord + change);
    }
    this->Animate(actor);
}

void KangaState::CheckFooting()
{
    FUNCTION_MARKER(0x00000918, "G3L_03");
    this->can_move = 1;
    const SavedGroundQuery &ground = player_lifecycle.ground_query;
    uint32 face = ground.primitive;
    if (face != 0)
    {
        if (ground.normal.xyz.z >= 0xb51)
        {
            this->footing = 1;
            return;
        }
        uint32 material = ground.FootingMaterial();
        uint32 flags = game_progress.level_bindings.Level().SurfaceMaterial(material).flags;
        if ((flags & 8) != 0)
        {
            this->footing = 1;
            return;
        }
    }
    this->footing = 0;
}

void KangaState::FollowPlatform(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000990, "G3L_03");
    if (this->footing != 0)
        return;
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 z = actor.pose.pos.xyz.z;
    sint32 floor = player->state.render.ground_pos.xyz.z;
    sint32 difference = z - floor;
    if (difference < 0)
        difference = -difference;
    if (difference >= 5)
        return;
    player = &player_lifecycle.default_slot;
    uint32 scale = settings.data->platform_scale * 8;
    sint16 movement[3];
    ComputeSlopeMovement(player->state.render.surface_n.component, movement, scale);
    if ((sint32)FixedVectorLength(movement[0], movement[1], movement[2]) < 100)
    {
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 coord = (uint16)actor.pose.pos.component[axis];
            uint32 change = (uint16)movement[axis];
            actor.pose.pos.component[axis] = (sint16)(coord + change);
        }
    }
}

void KangaState::ReactToImpact(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000a64, "G3L_03");
    if (this->knockback == 0)
        return;
    actor.pose.animation = 4;
    actor.pose.frame = 0;
    this->motion.action = 5;
    this->knockback = 0;
}

void KangaState::RequestJump(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000a90, "G3L_03");
    const ControllerButtons *controls = (player_lifecycle.default_slot.state.render.flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    if ((controls->pressed & 0x80) == 0)
        return;
    if (this->footing == 0 || this->motion.action != 0 || this->attacking != 0)
        return;
    sint32 speed = this->motion.speed;
    sint32 threshold = settings.speeds.thresholds[this->motion.speed_idx >> 1];
    if (speed < threshold)
    {
        uint32 index = settings.data->jump_idx;
        this->motion.speed_idx = (sint16)(index);
        this->motion.speed = (sint16)((uint16)settings.speeds.thresholds[index] - 1);
    }
    sint32 index = this->motion.speed_idx;
    uint32 velocity = settings.jumps[index];
    this->motion.action = 1;
    this->motion.vertical_speed = (sint16)(velocity);
    actor.pose.frame = 0;
}

void KangaState::RequestAttack(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000b84, "G3L_03");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ControllerButtons *controls = (player->state.render.flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    if (this->attacking != 0 || (controls->pressed & 0x20) == 0)
        return;
    sint32 jump = this->motion.action;
    uint32 animation = jump == 0 || jump == 4 || jump == 5 ? 2 : 3;
    actor.pose.animation = (uint16)animation;
    actor.pose.frame = 0;
    this->attacking = 1;
    this->hit_registered = 0;
    player = &player_lifecycle.default_slot;
    this->motion.speed = 0;
    player->state.behavior.player.attack_count = player->state.behavior.player.attack_count + 1;
}

void KangaState::UpdateJump(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000c30, "G3L_03");
    uint32 mode = (uint32)this->motion.action;
    if (mode >= 6)
        return;
    bool integrate = false;
    switch (mode)
    {
        case 4:
        case 5:
            if ((actor.event_flags & 0x10) != 0)
                this->motion.action = 0;
        case 0:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 player_z = player->state.render.pose.pos.xyz.z;
            sint32 floor = player->state.render.ground_pos.xyz.z;
            if (player_z - 0x40 < floor && floor < player_z + 0x100)
            {
                sint32 object_z = actor.pose.pos.xyz.z;
                sint32 difference = object_z - floor;
                if (difference < 0)
                    difference = -difference;
                if (difference >= 5)
                {
                    player = &player_lifecycle.default_slot;
                    actor.pose.pos.xyz.z = (sint16)((uint16)player->state.render.ground_pos.xyz.z);
                }
                this->motion.vertical_speed = 0;
            }
            else
            {
                uint32 z = (uint16)actor.pose.pos.xyz.z;
                uint32 velocity = (uint16)this->motion.vertical_speed;
                actor.pose.pos.xyz.z = (sint16)(z + velocity);
                velocity = (uint16)this->motion.vertical_speed;
                uint32 gravity = settings.data->gravity;
                this->motion.vertical_speed = (sint16)(velocity + gravity);
            }
            if (this->attacking != 0 && this->motion.action == 0)
                this->motion.speed = 0;
            return;
        }
        case 1:
            this->motion.action = 2;
            integrate = true;
            break;
        case 2:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 player_z = player->state.render.pose.pos.xyz.z;
            sint32 floor = player->state.render.ground_pos.xyz.z;
            uint32 floor_bits = (uint16)player->state.render.ground_pos.xyz.z;
            if (player_z - 0x40 < floor && floor < player_z + 0x100)
            {
                actor.pose.pos.xyz.z = (sint16)floor_bits;
                sint32 speed = this->motion.speed;
                this->motion.vertical_speed = 0;
                this->motion.action = 0;
                actor.pose.animation = (uint16)(speed != 0 ? 0 : 5);
                this->attacking = 0;
            }
            integrate = true;
            break;
        }
        case 3:
            return;
    }
    if (integrate)
    {
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 velocity = (uint16)this->motion.vertical_speed;
        actor.pose.pos.xyz.z = (sint16)(z + velocity);
        velocity = (uint16)this->motion.vertical_speed;
        uint32 gravity = settings.data->gravity;
        this->motion.vertical_speed = (sint16)(velocity + gravity);
    }
}

void KangaState::UpdateRide(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000de0, "G3L_03");
    ObjectSlot *player = game_progress.level_bindings.player;
    this->CheckFooting();
    this->Move(event_slot, settings);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    this->UpdateJump(actor, settings);
    this->RequestJump(actor, settings);
    this->RequestAttack(actor);
    this->ReactToImpact(actor);
    this->FollowPlatform(actor, settings);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        ObjectSlot::Checked(player).state.render.pose.pos.component[axis] = actor.pose.pos.component[axis];
    }
}

void KangaState::Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ed0, "G3L_03");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 mode = player->state.behavior.player.mode;
    if (mode - 4 >= 2)
    {
        sint32 z = player->state.render.pose.pos.xyz.z;
        sint32 minimum = game_progress.level_bindings.Level().minimum_height;
        if (z < minimum)
        {
            player_lifecycle.BeginDeathFade(player, frame);
            return;
        }
    }
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    sint32 activity = this->motion.mode;
    if (activity == 0 || activity == 4)
    {
        if (settings.data->animate_idle != 0)
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    }
    else if (activity == 2)
    {
        player = &player_lifecycle.default_slot;
        actor.CopyTerrainContact(player->state.render);
        this->UpdateRide(event_slot, settings);
        player = &player_lifecycle.default_slot;
        player->state.render.flags = player->state.render.flags | 0x800;
    }
}

void KangaState::Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ff8, "G3L_03");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 activity = this->motion.mode;
    ContactParticipant other = event_packet.other;
    bool skip_player_check = false;
    if (activity == 0)
    {
        if (other.Matches(player))
        {
            if ((sint32)event_packet.other_kind == 1)
            {
                uint32 desc = event_packet.other_prim;
                if (level_res.ContactSphere(desc).id == 0 && player_lifecycle.objects.mount == 0)
                {
                    this->motion.mode = 2;
                    this->motion.heading = (sint16)((uint16)actor.pose.angles.euler.z);
                    actor.pose.animation = 0;
                    actor.pose.frame = 0;
                    player_lifecycle.LinkObject(event_slot);
                    player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(settings.data->player_mode);
                    return;
                }
            }
        }
        else
            skip_player_check = true;
    }
    if (!skip_player_check && other.Matches(&player_lifecycle.default_slot))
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
                    uint32 animation = actor.pose.animation;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    if (animation == 3)
                    {
                        player = &player_lifecycle.default_slot;
                        SegmentMatrixSlot matrix = actor.matrices;
                        const MATRIX *joint = game_progress.frame_buffers.MatrixSpan(matrix.Advance(29));
                        z = (uint32)joint->t[2];
                        x = (uint32)joint->t[0];
                        y = (uint32)joint->t[1];
                    }
                    else
                    {
                        player = &player_lifecycle.default_slot;
                        SegmentMatrixSlot matrix = actor.matrices;
                        const MATRIX *first_joint = game_progress.frame_buffers.MatrixSpan(matrix.Advance(20));
                        uint32 first_x = (uint32)first_joint->t[0];
                        const MATRIX *second_joint = game_progress.frame_buffers.MatrixSpan(matrix.Advance(24));
                        uint32 second_x = (uint32)second_joint->t[0];
                        uint32 first_y = (uint32)first_joint->t[1];
                        x = (uint32)((sint32)(first_x + second_x) >> 1);
                        uint32 second_y = (uint32)second_joint->t[1];
                        uint32 second_z = (uint32)second_joint->t[2];
                        y = (uint32)((sint32)(first_y + second_y) >> 1);
                        uint32 first_z = (uint32)first_joint->t[2];
                        z = (uint32)((sint32)(first_z + second_z) >> 1);
                    }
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
            if ((recipient_class == 9 || recipient_class - 3 < 3) && this->knockback == 0 && this->motion.action != 5)
            {
                this->motion.speed = 0;
                this->knockback = 1;
                const ObjectRenderState &partner = other.RequireSlot().state.render;
                ObjectSlot *source = partner.parent;
                uint32 reaction_y_val;
                if (source != 0)
                {
                    uint32 src_x = (uint32)ObjectSlot::Checked(source).state.render.pose.pos.xyz.x;
                    uint32 src_y = (uint32)ObjectSlot::Checked(source).state.render.pose.pos.xyz.y;
                    uint32 other_y = (uint32)partner.pose.pos.xyz.y;
                    uint32 other_x = (uint32)partner.pose.pos.xyz.x;
                    uint32 angle = AngleFromXY(src_y - other_y, src_x - other_x);
                    angle = (uint32)(sint32)(sint16)(angle + 0x500);
                    uint32 cosine = FixedCosine(angle);
                    this->reaction_x = (sint16)((uint32)((sint32)(cosine * 10) >> 12));
                    uint32 sine = FixedSine(angle);
                    reaction_y_val = (uint32)((sint32)(sine * 10) >> 12);
                }
                else if ((game_random.Next() & 1) != 0)
                {
                    sint32 y = (sint32)event_packet.delta.vy;
                    this->reaction_x = (sint16)((uint32)((-y) >> 1));
                    reaction_y_val = (uint32)((sint32)(sint16)(uint32)(uint16)event_packet.delta.vx >> 1);
                }
                else
                {
                    sint32 y = (sint16)(uint32)(uint16)event_packet.delta.vy;
                    this->reaction_x = (sint16)((uint32)(y >> 1));
                    sint32 x = (sint32)event_packet.delta.vx;
                    reaction_y_val = (uint32)((-x) >> 1);
                }
                this->reaction_y = (sint16)(reaction_y_val);
                this->motion.speed = 0;
            }
        }
    }
    if (event_packet.RequiresSeparation(ContactPacket::AlwaysSeparate))
    {
        const ObjectTranslation separation = ObjectTranslation::FromVector(event_packet.delta);
        actor.pose.Translate(separation);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(separation);
        if (this->motion.mode != 0)
        {
            player = &player_lifecycle.default_slot;
            ObjectSlot::Checked(player).state.render.pose.Translate(separation);
            player->state.render.TranslateSegmentMatrices(separation);
        }
    }
}
