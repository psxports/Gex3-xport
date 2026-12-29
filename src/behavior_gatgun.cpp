#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

struct GatgunProfile
{
    Vector3s camera;
    Vector3s angles;
    uint16 reserved[2];
    Vector3s seat;
    sint16 min_pitch;
    sint16 max_pitch;
    sint16 yaw_limit;
    Vector3s muzzle;
    uint16 range;
    sint16 interval;
    sint16 camera_limit;
};

typedef char GatgunProfileSize[sizeof(GatgunProfile) == 40 ? 1 : -1];

uint32 GatgunState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_02");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 resource = ObjectSlot::Checked(event_slot).state.render.resource;
    uint32 address = level_res.Resource(resource)->custom_data;
    if (address == 0)
        return 1;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = address - file.address;
    if (!file.data || (offset & 1) || offset > file.bytes || file.bytes - offset < sizeof(GatgunProfile))
        abort();
    const GatgunProfile &controls = *(const GatgunProfile *)(file.data + offset);
    GatgunState &state = ObjectSlot::Checked(event_slot).state.behavior.gatgun;
    switch (message)
    {
        case 1:
            state.Initialize(ObjectSlot::Checked(event_slot).state.render);
            return 1;
        case 2:
            state.Update(event_slot, game, controls, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).GatgunCollide();
            return 1;
        default:
            return 0;
    }
}

void GatgunState::Initialize(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000000a4, "G3L_02");
    this->mode = 0;
    this->cooldown = 0;
    uint32 flags = actor.event_flags;
    actor.event_flags = flags | 8;
}

uint32 GatgunMoveToward(sint16 (&output)[3], const sint16 (&pos0)[3], const sint16 (&pos1)[3], uint32 step)
{
    FUNCTION_MARKER(0x000000c0, "G3L_02");
    step = ((sint16)step);
    uint32 total = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 pos_component0 = (uint16)pos0[axis];
        uint32 pos_component1 = (uint16)pos1[axis];
        total += StepToward(output[axis], (uint32)(sint32)(sint16)(pos_component0 + pos_component1), step);
    }
    return total == 3 ? 1 : 0;
}

uint32 GatgunTurnToward(sint16 (&output)[3], const sint16 (&angle0)[3], const sint16 (&angle1)[3], uint32 step)
{
    FUNCTION_MARKER(0x00000180, "G3L_02");
    step = ((sint16)step);
    uint32 total = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 angle_component0 = (uint16)angle0[axis];
        uint32 angle_component1 = (uint16)angle1[axis];
        total += StepTowardAngle(output[axis], (uint32)(sint32)(sint16)(angle_component0 + angle_component1), step);
    }
    return total == 3 ? 1 : 0;
}

void GatgunState::UpdateRotation(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000240, "G3L_02");
    MATRIX local_matrix;
    ResetUnscaledRotation(local_matrix);
    uint32 pitch_val = (uint32)this->pitch;
    RotateMatrixRowsX(pitch_val, local_matrix);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    LevelPlacement *owner = actor.placement;
    uint32 yaw_val = (uint32)this->yaw;
    uint32 base_yaw = (uint32)(sint16)LevelPlacement::Checked(owner).rotation[2];
    RotateMatrixRowsZ(yaw_val + base_yaw, local_matrix);
    MatrixToEulerAngles(local_matrix, actor.pose.angles.component, 0x15);
}

void GatgunState::ReadControls(const GatgunProfile &controls)
{
    FUNCTION_MARKER(0x000002b8, "G3L_02");
    sint32 pitch_delta = (sint32)game_progress.mapped_controls[0].axis_y;
    sint32 yaw_delta = (sint32)game_progress.mapped_controls[0].axis_x;
    this->pitch = (sint16)(this->pitch - pitch_delta / 8);
    this->yaw = (sint16)(this->yaw - yaw_delta / 6);
    if (this->pitch < controls.min_pitch)
        this->pitch = controls.min_pitch;
    if (this->pitch > controls.max_pitch)
        this->pitch = controls.max_pitch;
    sint32 yaw_val = this->yaw;
    if (yaw_val < -controls.yaw_limit)
        yaw_val = -controls.yaw_limit;
    if (yaw_val > controls.yaw_limit)
        yaw_val = controls.yaw_limit;
    this->yaw = (sint16)yaw_val;
}

void ObjectSlot::GatgunShoot(GameProgress *game, const GatgunProfile &controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000370, "G3L_02");
    uint32 frame = guest_stack - 0x80;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    SVECTOR direction = {0, (sint16)-controls.range, 0, 0};
    SVECTOR muzzle = {controls.muzzle.xyz.x, controls.muzzle.xyz.y, controls.muzzle.xyz.z, 0};
    ObjectRenderState &actor = this->state.render;
    SegmentMatrixSlot matrix = actor.matrices;
    if (!matrix.Empty())
    {
        SVECTOR transformed;
        ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &muzzle, &transformed);
        ray_origin[0] = (sint16)(transformed.vx + actor.pose.pos.xyz.x);
        ray_origin[1] = (sint16)(transformed.vy + actor.pose.pos.xyz.y);
        ray_origin[2] = (sint16)(transformed.vz + actor.pose.pos.xyz.z);
        matrix = actor.matrices;
        ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &direction, &transformed);
        ray_end[0] = (sint16)(transformed.vx + ray_origin[0]);
        ray_end[1] = (sint16)(transformed.vy + ray_origin[1]);
        ray_end[2] = (sint16)(transformed.vz + ray_origin[2]);
    }
    query.flags = 0x89;
    query.point = ray_end;
    query.source = this;
    query.origin = ray_origin;
    col_state.QueryObjectBuckets(query, game, frame);
    uint32 hit = query.kind;
    if (hit - 1 < 2 || hit == 5)
    {
        ObjectSlot *target_object = query.target;
        if (target_object != 0)
        {
            ObjectEventHandler callback = target_object->state.render.event_handler;
            if (!callback.Empty())
                callback.Invoke(target_object, game, 0x7e4, 0, frame);
        }
    }
    if (query.kind != 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"mobpoof_");
        uint32 impact_res = named_res.Get(ResourceGathole);
        if (resource == 0)
            resource = named_res.Get(ResourceGatpoof);
        if (impact_res != 0 && resource != 0)
        {
            uint32 effect = level_res.Resource(impact_res)->ModelEntry(0);
            game_progress.effect_pool.SpawnPair(ray_end, effect, 0x1e);
            effect = level_res.Resource(resource)->ModelEntry(0);
            EffectState *created = game_progress.effect_pool.SpawnPair(ray_end, effect, 0xffffffff);
            if (created != 0)
            {
                uint32 flags = created->flags;
                EffectState *linked = created->links.NextEffect();
                created->flags = flags | 0x8000;
                if (linked != 0)
                {
                    flags = linked->flags;
                    linked->flags = flags | 0x8000;
                }
            }
        }
    }
}

void ObjectSlot::GatgunCollide()
{
    FUNCTION_MARKER(0x00000ba8, "G3L_02");
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    GatgunState &actor_state = this->state.behavior.gatgun;
    if (other.Matches(player) && actor_state.mode == 0)
        actor_state.mode = 1;
}

void GatgunState::Update(ObjectSlot *event_slot, GameProgress *game, const GatgunProfile &controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000058c, "G3L_02");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x80;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 mode_val = this->mode;
    if (mode_val == 1)
    {
        player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(3);
        game_progress.camera_modes.Request(8, frame);
        this->mode = 2;
        uint32 flags = actor.flags;
        player = &player_lifecycle.default_slot;
        actor.flags = flags | 0x400;
        memcpy(this->saved_pos.component, game_progress.camera_aim.position.component, sizeof(this->saved_pos.component));
        this->saved_camera_angles = game_progress.camera_aim.saved_angles;
        this->saved_gun_angles = actor.pose.angles;
        this->pitch = 0;
        this->yaw = 0;
        this->camera_yaw = 0;
        flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        uint32 yaw_val = (uint16)actor.pose.angles.euler.z;
        player_lifecycle.asset.runtime.movement.heading.current = (sint16)(yaw_val);
        player->state.render.pose.angles.euler.z = (sint16)yaw_val;
        SegmentMatrixSlot matrix = actor.matrices;
        if (!matrix.Empty())
        {
            SVECTOR transformed;
            SVECTOR seat = {controls.seat.xyz.x, controls.seat.xyz.y, controls.seat.xyz.z, 0};
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &seat, &transformed);
            player = &player_lifecycle.default_slot;
            const ObjectPose &pose = player->state.render.pose;
            ObjectTranslation displacement;
            displacement.axis[0] = (uint16)(transformed.vx + actor.pose.pos.xyz.x - pose.pos.xyz.x);
            displacement.axis[1] = (uint16)(transformed.vy + actor.pose.pos.xyz.y - pose.pos.xyz.y);
            displacement.axis[2] = (uint16)(transformed.vz + actor.pose.pos.xyz.z - pose.pos.xyz.z);
            ObjectEventHandler callback = player->state.render.event_handler;
            if (!callback.Empty())
                callback.Invoke(player, game, 0x7e2, displacement, frame);
            matrix = actor.matrices;
            SVECTOR offset = {controls.camera.xyz.x, controls.camera.xyz.y, controls.camera.xyz.z, 0};
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &offset, &transformed);
            this->camera_pos.xyz.x = (sint16)(transformed.vx + actor.pose.pos.xyz.x);
            this->camera_pos.xyz.y = (sint16)(transformed.vy + actor.pose.pos.xyz.y);
            this->camera_pos.xyz.z = (sint16)(transformed.vz + actor.pose.pos.xyz.z);
            player = &player_lifecycle.default_slot;
            player->state.behavior.player.velocity[2] = 0;
        }
    }
    else if (mode_val == 2)
    {
        player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(3);
        uint32 flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        memcpy(game_progress.camera_aim.position.component, this->camera_pos.component, sizeof(this->camera_pos.component));
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 rotation = (uint16)actor.pose.angles.component[axis];
            uint32 offset = (uint16)controls.angles.component[axis];
            game_progress.camera_aim.angles.component[axis] = (sint16)(rotation + offset);
        }
        this->mode = 3;
        this->vibrating = 0;
    }
    else if (mode_val == 3)
    {
        uint32 flags = player->state.render.flags;
        const ControllerButtons *buttons = (flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
        player = &player_lifecycle.default_slot;
        player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(3);
        flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        this->ReadControls(controls);
        this->UpdateRotation(event_slot);
        if ((buttons->pressed & 0x80) != 0)
        {
            this->mode = 4;
            actor.pose.angles = this->saved_gun_angles;
        }
        if ((buttons->held & 0x20) != 0)
        {
            if (this->cooldown > 0)
                --this->cooldown;
            else
            {
                this->cooldown = controls.interval;
                event_slot->GatgunShoot(game, controls, frame);
                ObjectSlot::Checked(event_slot).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
                if ((actor.event_flags & 0x10) != 0)
                    actor.pose.animation = 1;
            }
            if (this->vibrating == 0)
            {
                pad_vibration.StartEffect(0, 1, 0x26a1, 0x999, 0xffffffff, true);
                this->vibrating = 1;
            }
        }
        else
        {
            actor.pose.frame = 0;
            actor.pose.animation = 0;
            if (this->vibrating != 0)
            {
                pad_vibration.StopEffect(0, 0x26a1);
                this->vibrating = 0;
            }
        }
        SVECTOR rotation = {};
        SVECTOR input_vector = {controls.camera.xyz.x, (sint16)-controls.camera.xyz.y, controls.camera.xyz.z, 0};
        SVECTOR output_vector;
        MATRIX local_matrix = {};
        uint32 camera_yaw_val = (uint32)this->camera_yaw;
        uint32 target_yaw = (uint32)this->yaw;
        sint32 difference = (sint16)AngleDifference(camera_yaw_val, target_yaw);
        if (difference < 0)
            difference = -difference;
        sint32 speed = controls.camera_limit;
        if (speed < difference)
        {
            if (this->yaw < this->camera_yaw)
                this->camera_yaw = (sint16)(this->yaw + speed);
            if (this->camera_yaw < this->yaw)
                this->camera_yaw = (sint16)(this->yaw - speed);
        }
        uint16 base_yaw = LevelPlacement::Checked(actor.placement).rotation[2];
        rotation.vz = (sint16)(base_yaw + this->camera_yaw + controls.angles.xyz.z);
        BuildRotationMatrix(rotation.vx, rotation.vy, rotation.vz, local_matrix);
        ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
        game_progress.camera_aim.position.xyz.x = (sint16)(output_vector.vx + actor.pose.pos.xyz.x);
        game_progress.camera_aim.position.xyz.y = (sint16)(output_vector.vy + actor.pose.pos.xyz.y);
        game_progress.camera_aim.position.xyz.z = (sint16)(output_vector.vz + actor.pose.pos.xyz.z);
        game_progress.camera_aim.angles.euler.y = 0;
        game_progress.camera_aim.angles.euler.x = controls.angles.xyz.x;
        base_yaw = LevelPlacement::Checked(actor.placement).rotation[2];
        game_progress.camera_aim.angles.euler.z = (sint16)(base_yaw + this->camera_yaw + controls.angles.xyz.z);
    }
    else if (mode_val == 4)
    {
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        memcpy(game_progress.camera_aim.angles.component, this->saved_camera_angles.component, 3 * sizeof(sint16));
        memcpy(game_progress.camera_aim.position.component, this->saved_pos.component, sizeof(this->saved_pos.component));
        this->mode = 0;
        game_progress.camera_modes.Pop(frame);
        uint32 flags = actor.flags;
        player = &player_lifecycle.default_slot;
        actor.flags = flags & 0xfffffbff;
        flags = player->state.render.flags;
        player->state.render.flags = flags & 0xfffffeff;
        pad_vibration.StopEffect(0, 0x26a1);
    }
}
