#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 GatorState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_73");
    uint32 frame = guest_stack - 0x20;
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    MountProfile settings;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address || !settings.Load(address, true))
        return 1;
    GatorState &state = event_slot->state.behavior.gator;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot, frame);
            return 1;
        case 0x7ea:
            state.Update(event_slot, settings, frame);
            return 1;
        case 3:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 0x11:
            state.ReverseCollision(event_slot, *event_data.translation);
            return 1;
        case 0x7f1:
        case 0x7f2:
        {
            if (state.motion.action != 0)
                return 0;
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 z = event_slot->state.render.pose.pos.xyz.z;
            sint32 floor = player->state.render.ground_pos.xyz.z;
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
            sint32 floor = player->state.render.ground_pos.xyz.z;
            sint32 difference = z - floor;
            if (difference < 0)
                difference = -difference;
            if (difference < 5)
                return 1;
            return state.airborne != 0 ? 1 : 0;
        }
        default:
            return 0;
    }
}

void GatorState::Initialize(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000194, "G3L_73");
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.flags = actor.flags | 0x120000;
    ObjectSlot::Checked(event_slot).ResetPath(0);
    this->motion.mode = 0;
    this->motion.vertical_speed = 0;
    this->motion.slope.normal.xyz.x = 0;
    this->motion.slope.normal.xyz.y = 0;
    this->motion.slope.normal.xyz.z = 0;
    uint32 component = (uint16)actor.pose.pos.xyz.x;
    uint16 ray_end[4];
    uint16 ray_start[3];
    ray_start[0] = (uint16)(component);
    ray_end[0] = (uint16)(component);
    component = (uint16)actor.pose.pos.xyz.y;
    ray_start[1] = (uint16)(component);
    ray_end[1] = (uint16)(component);
    ray_end[2] = (uint16)((uint16)actor.pose.pos.xyz.z - 0x100);
    component = (uint16)actor.pose.pos.xyz.z;
    ray_start[2] = (uint16)(component + 0x100);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    col_state.TraceObjectTerrain(terrain, ray_end, ray_start, event_slot, frame);
    this->motion.bank = 0;
    this->knockback = 0;
    this->attacking = 0;
}

uint32 GatorState::Steer(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x0000025c, "G3L_73");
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

void GatorState::UpdateSpeed(uint32 direction, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000003ac, "G3L_73");
    if (this->motion.action != 0)
        return;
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

void GatorState::Animate(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000438, "G3L_73");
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
                actor.pose.animation = (uint16)(settings.anims[2]);
                sint32 phase = this->motion.action;
                ObjectSlot::Checked(player).state.render.pose.animation = (uint16)(phase == 0 || phase == 4 || phase == 5 ? 0x31 : 0x33);
                this->attacking = 0;
            }
        }
        ObjectSlot::Checked(player).state.render.pose.frame = (sint16)((uint16)actor.pose.frame);
        if ((uint16)this->motion.action - (uint32)4 >= 2 && this->attacking == 0)
        {
            uint32 anim_offset = 7;
            if (actor.surface.Present())
            {
                sint32 floor = actor.terrain_pos.xyz.z;
                sint32 z = actor.pose.pos.xyz.z;
                if (floor + 0x20 >= z)
                    anim_offset = 2;
            }
            actor.pose.animation = (uint16)(settings.anims[anim_offset]);
        }
        sint32 phase = this->motion.action;
        if (phase != 0 && phase != 4 && phase != 5)
        {
            actor.pose.animation = (uint16)(settings.anims[3]);
            ObjectSlot::Checked(player).state.render.pose.animation = 0x33;
        }
        if (this->airborne != 0)
        {
            if (game_progress.pacing.render_frames % 5 == 0)
                game_progress.effect_pool.SpawnWaterRipple(actor.pose.pos.component, named_res.Get(ResourceWaterfx));
            uint16 velocity[3];
            sint32 random = (sint32)game_random.Next();
            velocity[0] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[1] = (uint16)(random % 20 - 10);
            random = (sint32)game_random.Next();
            velocity[2] = (uint16)(random % 10 + 20);
            uint32 z = (uint32)actor.pose.pos.xyz.z;
            uint16 particle_pos[3];
            particle_pos[0] = (uint16)actor.pose.pos.xyz.x;
            particle_pos[1] = (uint16)actor.pose.pos.xyz.y;
            particle_pos[2] = (uint16)z;
            game_progress.effect_pool.SpawnWaterDroplet(particle_pos, velocity, z);
        }
    }
    else if (settings.data->alternate_anim != 0)
    {
        uint32 animation = settings.anims[0];
        actor.pose.frame = 0;
        actor.pose.animation = (uint16)animation;
        ObjectSlot::Checked(player).state.render.pose.frame = 0;
    }
    else if (settings.data->animate_idle != 0)
    {
        uint32 current = actor.pose.animation;
        uint32 idle = settings.anims[7];
        if (current != idle)
        {
            uint32 desc = actor.resource;
            if (level_res.Resource(desc)->anims != 0)
            {
                actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                {
                    actor.pose.animation = (uint16)(settings.anims[0]);
                    ObjectSlot::Checked(player).state.render.pose.animation = 0x29;
                    this->attacking = 0;
                }
            }
            ObjectSlot::Checked(player).state.render.pose.frame = (sint16)((uint16)actor.pose.frame);
        }
    }
}

void GatorState::UpdateBank(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000794, "G3L_73");
    uint32 direction = (uint32)this->motion.desired_heading;
    uint32 target = 0;
    if (direction != 0)
    {
        target = 0 - AngleDifference((uint32)actor.pose.angles.euler.z, direction);
        uint32 current = actor.pose.animation;
        uint32 idle = settings.anims[7];
        if (current == idle)
            target = 0;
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

void GatorState::AlignToSlope(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x000008cc, "G3L_73");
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
        if (normal[2] < 0xd99)
            normal = default_n;
    }
    this->motion.slope.Align(normal, actor.pose.angles.component, settings.data->slope_step);
}

void GatorState::Move(ObjectSlot *event_slot, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000bf4, "G3L_73");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 direction = this->Steer(actor, settings);
    this->UpdateSpeed((uint32)(sint16)direction, settings);
    if (this->can_move != 0)
    {
        SVECTOR input_vector;
        SVECTOR output_vector;
        memset(&input_vector, 0, sizeof(input_vector));
        this->motion.speed_idx = settings.speeds.Index(this->motion.speed);
        uint32 velocity = settings.speeds.strides[this->motion.speed_idx];
        input_vector.vy = (sint16)(0u - velocity);
        MATRIX local_matrix;
        SetIdentityRotation(local_matrix);
        RotateMatrixRowsZ((uint32)this->motion.heading, local_matrix);
        RotateMatrixRowsY((uint32)actor.pose.angles.euler.y, local_matrix);
        RotateMatrixRowsX((uint32)actor.pose.angles.euler.x, local_matrix);
        SetMatrixScaleFlag(local_matrix, 0);
        ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = (uint16)output_vector.vx;
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = (uint16)output_vector.vy;
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.z;
        delta = (uint16)output_vector.vz;
        actor.pose.pos.xyz.z = (sint16)(position + delta);
    }
    else if (this->motion.action == 5)
    {
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = (uint16)this->reaction_x;
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = (uint16)this->reaction_y;
        actor.pose.pos.xyz.y = (sint16)(position + delta);
    }
    this->AlignToSlope(actor, settings);
    this->Animate(actor, settings);
}

void GatorState::FollowPath(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000dbc, "G3L_73");
    uint32 frame = guest_stack - 0x28;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    ObjectPathSource source;
    uint32 path_reference = slot.FindPaths(&source);
    PathTracks *tracks = slot.FindPlacementPathState(source) ? &PathTracks::FromLevel(path_reference) : 0;
    uint32 fraction = source == PathFromLinkedObject;
    if ((sint32)slot.MoveAlongPath(tracks, 0x10, fraction, frame) > 0)
        this->motion.mode = 3;
}

void GatorState::UpdateMovementFlags(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000e38, "G3L_73");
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
    uint32 grounded = 0;
    if (actor.surface.Present())
    {
        sint32 floor = actor.terrain_pos.xyz.z;
        sint32 z = actor.pose.pos.xyz.z;
        if (floor + 0x20 >= z)
            grounded = 1;
    }
    this->footing = (uint8)(grounded);
    if (this->motion.action == 5)
        this->can_move = 0;
}

void GatorState::ApplyKnockback(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000efc, "G3L_73");
    if (this->knockback != 0)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        ObjectSlot::Checked(player).state.render.pose.animation = 0x2a;
        uint32 animation = settings.anims[9];
        actor.pose.frame = 0;
        actor.pose.animation = (uint16)animation;
        this->motion.action = 5;
        this->knockback = 0;
    }
}

void GatorState::UpdateAttack(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000f40, "G3L_73");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ControllerButtons *input = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    if (this->motion.action == 0 && (input->pressed & 0x20) != 0)
    {
        player = game_progress.level_bindings.player;
        ObjectSlot::Checked(player).state.render.pose.animation = 0x32;
        uint32 animation = settings.anims[8];
        actor.pose.frame = 0;
        actor.pose.animation = (uint16)animation;
        this->motion.action = 4;
    }
}

void GatorState::UpdateVerticalMotion(ObjectRenderState &actor, const MountProfile &settings)
{
    FUNCTION_MARKER(0x00000fc0, "G3L_73");
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 velocity = (uint16)this->motion.vertical_speed;
    actor.pose.pos.xyz.z = (sint16)(z + velocity);
    uint32 gravity = settings.data->gravity;
    velocity = (uint16)this->motion.vertical_speed;
    uint32 phase = (uint32)this->motion.action;
    this->airborne = 0;
    this->motion.vertical_speed = (sint16)(velocity + gravity);
    switch (phase)
    {
        case 0:
        case 4:
        case 5:
        {
            if (phase != 0 && (actor.event_flags & 0x10) != 0)
                this->motion.action = 0;
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 player_z = player->state.render.pose.pos.xyz.z;
            sint32 player_floor = player->state.render.ground_pos.xyz.z;
            if (player_z - 0x40 < player_floor && player_floor < player_z + 0x100)
            {
                sint32 object_z = actor.pose.pos.xyz.z;
                sint32 difference = object_z - player_floor;
                if (difference < 0)
                    difference = -difference;
                if (difference >= 5)
                {
                    player = &player_lifecycle.default_slot;
                    uint32 floor_bits = (uint16)player->state.render.ground_pos.xyz.z;
                    actor.pose.pos.xyz.z = (sint16)floor_bits;
                    player->state.render.pose.pos.xyz.z = (sint16)floor_bits;
                }
                this->motion.vertical_speed = 0;
            }
            else
            {
                if (!actor.surface.Present())
                    goto water_tail;
                sint32 object_z = actor.pose.pos.xyz.z;
                sint32 floor = actor.terrain_pos.xyz.z;
                uint32 floor_bits = (uint16)actor.terrain_pos.xyz.z;
                if (floor < object_z)
                {
                    player = &player_lifecycle.default_slot;
                    actor.pose.pos.xyz.z = (sint16)floor_bits;
                    player->state.render.pose.pos.xyz.z = (sint16)floor_bits;
                    this->motion.vertical_speed = 0;
                }
                this->airborne = 1;
            }
            if (actor.surface.Present())
            {
                sint32 object_z = actor.pose.pos.xyz.z;
                sint32 floor = actor.terrain_pos.xyz.z;
                if (object_z < floor)
                {
                    this->motion.vertical_speed = 0;
                    uint32 floor_bits = (uint16)actor.terrain_pos.xyz.z;
                    player = &player_lifecycle.default_slot;
                    actor.pose.pos.xyz.z = (sint16)floor_bits;
                    player->state.render.pose.pos.xyz.z = (sint16)floor_bits;
                    this->airborne = 1;
                }
            }
            break;
        }
        case 1:
            this->motion.action = 2;
            goto gravity_tail;
        case 2:
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            sint32 player_z = player->state.render.pose.pos.xyz.z;
            sint32 player_floor = player->state.render.ground_pos.xyz.z;
            if (player_z - 0x40 < player_floor && player_floor < player_z + 0x100)
            {
                this->motion.vertical_speed = 0;
                this->motion.action = 3;
            }
        }
        case 3:
        {
            sint32 object_z = actor.pose.pos.xyz.z;
            sint32 floor = actor.terrain_pos.xyz.z;
            uint32 floor_bits = (uint16)actor.terrain_pos.xyz.z;
            if (floor < object_z)
            {
                ObjectSlot *player = &player_lifecycle.default_slot;
                actor.pose.pos.xyz.z = (sint16)(floor_bits + 8);
                player->state.render.pose.pos.xyz.z = (sint16)(floor_bits + 8);
                this->motion.vertical_speed = 0;
                this->motion.action = 0;
            }
            goto gravity_tail;
        }
        default:
            break;
    }
    goto water_tail;
gravity_tail:
    z = (uint16)actor.pose.pos.xyz.z;
    velocity = (uint16)this->motion.vertical_speed;
    actor.pose.pos.xyz.z = (sint16)(z + velocity);
    velocity = (uint16)this->motion.vertical_speed;
    gravity = settings.data->gravity;
    this->motion.vertical_speed = (sint16)(velocity + gravity);
water_tail:
    if (this->airborne != 0)
    {
        uint32 clock = game_progress.pacing.render_frames;
        uint32 wave = FixedSine(clock * 0x33);
        z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(z + (uint32)((sint32)wave >> 9));
        clock = game_progress.pacing.render_frames;
        wave = FixedSine(clock * 0x4f);
        z = (uint16)actor.pose.pos.xyz.z;
        ObjectSlot *player = &player_lifecycle.default_slot;
        z += (uint32)((sint32)wave >> 8);
        actor.pose.pos.xyz.z = (sint16)z;
        player->state.render.pose.pos.xyz.z = (sint16)z;
    }
}

void GatorState::UpdateRide(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001280, "G3L_73");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 paths = ObjectSlot::Checked(event_slot).FindPaths(0);
    const ControllerButtons *input = (ObjectSlot::Checked(player).state.render.flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
    ObjectSlot::Checked(player);
    if (paths != 0)
    {
        uint32 desc = actor.resource;
        if (level_res.Resource(desc)->anims != 0)
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            if ((actor.event_flags & 0x10) != 0)
            {
                actor.pose.animation = (uint16)(settings.anims[2]);
                ObjectSlot::Checked(player).state.render.pose.animation = 0x31;
                ObjectSlot::Checked(player).state.render.pose.frame = 0;
            }
        }
        this->FollowPath(event_slot, frame);
    }
    else
    {
        this->UpdateMovementFlags(actor);
        this->Move(event_slot, settings);
    }
    ObjectRenderState &mount = ObjectSlot::Checked(event_slot).state.render;
    this->UpdateVerticalMotion(mount, settings);
    this->UpdateAttack(mount, settings);
    this->ApplyKnockback(mount, settings);
    if (settings.data->allow_dismount != 0)
    {
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor = ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
        sint32 difference = z - floor;
        if (difference < 0)
            difference = -difference;
        if (difference < 5 && (input->pressed & 0x20) != 0)
            this->motion.mode = 3;
    }
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x);
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y);
    ObjectSlot::Checked(player).state.render.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z);
    if (this->motion.mode == 3)
    {
        uint32 angle = (uint32)(ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400);
        uint32 velocity = FixedCosine(angle);
        angle = (uint32)(ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400);
        ObjectSlot::Checked(player).state.behavior.player.velocity[0] = (uint32)((sint32)velocity >> 5);
        velocity = FixedSine(angle);
        ObjectSlot::Checked(player).state.behavior.player.velocity[1] = (uint32)((sint32)velocity >> 5);
        ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 0x96;
        player_lifecycle.objects.mount = 0;
        uint32 animation = settings.anims[6];
        actor.pose.frame = 0;
        actor.pose.animation = (uint16)animation;
    }
}

void GatorState::Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000014c0, "G3L_73");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.event_flags = actor.event_flags & 0xffffffef;
    switch ((uint32)this->motion.mode)
    {
        case 1:
        {
            uint32 desc = actor.resource;
            if (level_res.Resource(desc)->anims != 0)
            {
                actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                {
                    uint32 animation = settings.anims[2];
                    actor.pose.frame = 0;
                    actor.pose.animation = (uint16)animation;
                    ObjectSlot *player = game_progress.level_bindings.player;
                    ObjectSlot::Checked(player).state.render.pose.frame = 0;
                    player = &player_lifecycle.default_slot;
                    this->motion.mode = 2;
                    this->motion.action = 0;
                    this->motion.slope.normal.xyz.x = (sint16)((uint16)ObjectSlot::Checked(player).state.render.surface_n.xyz.x);
                    this->motion.slope.normal.xyz.y = (sint16)((uint16)ObjectSlot::Checked(player).state.render.surface_n.xyz.y);
                    this->motion.slope.normal.xyz.z = (sint16)((uint16)ObjectSlot::Checked(player).state.render.surface_n.xyz.z);
                }
            }
            break;
        }
        case 2:
        {
            this->UpdateRide(event_slot, settings, frame);
            uint32 component = (uint16)actor.pose.pos.xyz.x;
            actor.surface.SetFace(0);
            uint16 ray_end[4];
            uint16 ray_start[3];
            ray_start[0] = (uint16)(component);
            ray_end[0] = (uint16)(component);
            component = (uint16)actor.pose.pos.xyz.y;
            ray_start[1] = (uint16)(component);
            ray_end[1] = (uint16)(component);
            ray_end[2] = (uint16)((uint16)actor.pose.pos.xyz.z - 0x100);
            ray_start[2] = (uint16)((uint16)actor.pose.pos.xyz.z + 0x100);
            const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
            col_state.TraceObjectTerrain(terrain, ray_end, ray_start, event_slot, frame);
            break;
        }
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
                    ObjectSlot *player = &player_lifecycle.default_slot;
                    uint32 animation = settings.anims[0];
                    actor.pose.frame = 0;
                    actor.pose.animation = (uint16)animation;
                    this->motion.mode = 0;
                    uint32 flags = ObjectSlot::Checked(player).state.render.flags;
                    ObjectSlot::Checked(player).state.render.pose.angles.euler.x = 0;
                    ObjectSlot::Checked(player).state.render.pose.angles.euler.y = 0;
                    ObjectSlot::Checked(player).state.render.flags = flags & 0xfffff7ff;
                }
            }
            break;
        }
    }
    if (settings.data->reserved_09 != 0)
        this->UpdateBank(ObjectSlot::Checked(event_slot).state.render, settings);
}

void GatorState::Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000016c8, "G3L_73");
    uint32 frame = guest_stack - 0x58;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 mode = this->motion.mode;
    ContactParticipant other = event_packet.other;
    if (mode == 0 && !other.Matches(player))
        goto classify;
    if (mode == 0)
    {
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind == 1)
        {
            uint32 desc = event_packet.other_prim;
            if (level_res.ContactSphere(desc).id == 0 && player_lifecycle.objects.mount == 0)
            {
                this->motion.mode = (sint16)(settings.data->mount_transition != 0 ? 1 : 2);
                this->motion.heading = (sint16)((uint16)ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z);
                uint32 animation = settings.anims[1];
                ObjectSlot::Checked(event_slot).state.render.pose.frame = 0;
                ObjectSlot::Checked(event_slot).state.render.pose.animation = (uint16)animation;
                player_lifecycle.LinkObject(event_slot);
                player_lifecycle.asset.runtime.interactions.mount_seg = (uint8)(settings.data->player_mode);
                return;
            }
        }
    }
    player = &player_lifecycle.default_slot;
    if (other.Matches(player))
        return;
classify:
    ContactClasses classes;
    event_packet.Classify(classes);
    if ((sint8)classes.recipient == 5)
    {
        uint32 other_class = classes.other;
        if ((other_class == 9 || other_class - (uint32)3 < 3) && !other.Empty())
        {
            ObjectSlot &other_recipient = other.RequireSlot();
            uint32 resource = other_recipient.state.render.resource;
            const uint8 *name = level_res.Name(level_res.Resource(resource)->name);
            bool match = memcmp(name, "mineb___", 8) == 0 || memcmp(name, "duckjob_", 8) == 0;
            if (match)
            {
                if (this->motion.action != 4)
                    return;
                const DamagePacket damage_packet = {
                    1, {0, 0, 0},
                     0, 0
                };
                ObjectEventHandler target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
                return;
            }
        }
        if ((sint8)classes.recipient == 5)
            goto check_projectile;
    }
    {
        if (event_packet.RequiresSeparation(ContactPacket::CheckMaterial))
        {
            uint32 position = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.x;
            uint32 component = (uint32)(uint16)event_packet.delta.vx;
            ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.x = (sint16)(position + component);
            position = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.y;
            component = (uint32)(uint16)event_packet.delta.vy;
            ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.y = (sint16)(position + component);
            position = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z;
            component = (uint32)(uint16)event_packet.delta.vz;
            ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z = (sint16)(position + component);
            ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
            player = &player_lifecycle.default_slot;
            component = (uint32)(uint16)event_packet.delta.vx;
            position = (uint16)player->state.render.pose.pos.xyz.x;
            player->state.render.pose.pos.xyz.x = (sint16)(position + component);
            position = (uint16)player->state.render.pose.pos.xyz.y;
            component = (uint32)(uint16)event_packet.delta.vy;
            player->state.render.pose.pos.xyz.y = (sint16)(position + component);
            position = (uint16)player->state.render.pose.pos.xyz.z;
            component = (uint32)(uint16)event_packet.delta.vz;
            player->state.render.pose.pos.xyz.z = (sint16)(position + component);
            player->state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
        }
    }
check_projectile:
    if (!other.Empty())
    {
        ObjectSlot &other_recipient = other.RequireSlot();
        uint32 resource = other_recipient.state.render.resource;
        const uint8 *name = level_res.Name(level_res.Resource(resource)->name);
        bool match = memcmp(name, "mineb___", 8) == 0 || memcmp(name, "canball_", 8) == 0;
        if (!match || (sint8)classes.recipient == 5 || this->knockback != 0)
            return;
        ObjectSlot *parent = other_recipient.state.render.parent;
        if (parent != 0)
        {
            sint32 parent_x = ObjectSlot::Checked(parent).state.render.pose.pos.xyz.x;
            sint32 parent_y = ObjectSlot::Checked(parent).state.render.pose.pos.xyz.y;
            sint32 other_y = other_recipient.state.render.pose.pos.xyz.y;
            sint32 other_x = other_recipient.state.render.pose.pos.xyz.x;
            uint32 angle = AngleFromXY((uint32)(parent_y - other_y), (uint32)(parent_x - other_x));
            if ((game_random.Next() & 1) != 0)
                angle += 0x400;
            else
                angle -= 0x400;
            angle = (uint32)(sint16)angle;
            uint32 product = FixedCosine(angle) * 10;
            this->reaction_x = (sint16)((uint32)((sint32)product >> 12));
            product = FixedSine(angle) * 10;
            this->reaction_y = (sint16)((uint32)((sint32)product >> 12));
        }
        else if ((game_random.Next() & 1) != 0)
        {
            sint32 y = (sint32)event_packet.delta.vy;
            this->reaction_x = (sint16)((uint32)((-y) >> 1));
            uint32 x = (uint32)(uint16)event_packet.delta.vx;
            this->reaction_y = (sint16)((uint32)((sint16)x >> 1));
        }
        else
        {
            uint32 y = (uint32)(uint16)event_packet.delta.vy;
            this->reaction_x = (sint16)((uint32)((sint16)y >> 1));
            sint32 x = (sint32)event_packet.delta.vx;
            this->reaction_y = (sint16)((uint32)((-x) >> 1));
        }
        other_recipient.StartDestruction(0, 0, frame);
        this->motion.speed = 0;
        this->knockback = 1;
    }
}

void GatorState::ReverseCollision(ObjectSlot *event_slot, const ObjectTranslation &correction)
{
    FUNCTION_MARKER(0x00001b7c, "G3L_73");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    if ((sint8)classes.recipient == 5)
    {
        ObjectTranslation displacement;
        uint32 x = 0 - (uint32)correction.axis[0];
        displacement.axis[0] = (uint16)x;
        displacement.axis[1] = (uint16)(0 - (uint32)correction.axis[1]);
        displacement.axis[2] = (uint16)(0 - (uint32)correction.axis[2]);
        actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + x);
        uint32 position = (uint16)actor.pose.pos.xyz.y;
        uint32 component = displacement.axis[1];
        actor.pose.pos.xyz.y = (sint16)(position + component);
        position = (uint16)actor.pose.pos.xyz.z;
        component = displacement.axis[2];
        actor.pose.pos.xyz.z = (sint16)(position + component);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(displacement);
    }
    this->motion.speed = 0;
}
