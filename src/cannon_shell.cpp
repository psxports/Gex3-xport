#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "controller_input.h"

uint32 CannonShell::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, LevelEventState &shared, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_79");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.shell.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.shell.Update(event_slot, game, shared.shell_proj_word, frame);
            return 1;
        case 3:
            CannonShell::Collide(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void CannonShell::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000088, "G3L_79");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    this->trail_timer = 0;
    this->exploded = 0;
    this->owner_grace = 5;
    memcpy(actor.prev_pose.pos.component, actor.pose.pos.component, sizeof(actor.pose.pos.component));
}

void CannonShell::EmitTrail(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000000b8, "G3L_79");
    uint32 previous = this->trail_timer;
    this->trail_timer = previous + 1;
    uint32 interval = this->trail_interval;
    uint32 resource = this->trail_res;
    if (previous != interval)
        return;
    if (resource != 0)
    {
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        game_progress.effect_pool.SpawnPair(ObjectSlot::Checked(event_slot).state.render.prev_pose.pos.component, model, 0xffffffff);
    }
    this->trail_timer = 0;
}

void CannonShell::Update(ObjectSlot *event_slot, GameProgress *game, uint32 proj_word, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000120, "G3L_79");
    uint32 frame = guest_stack - 0x20;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 age = (uint16)actor.tex_time;
    uint32 dx = (uint16)this->velocity[0];
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 dy = (uint16)this->velocity[1];
    actor.tex_time = (sint16)(age + 1);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.y = (sint16)(y + dy);
    uint32 gravity = this->acceleration;
    actor.pose.pos.xyz.x = (sint16)(x + dx);
    uint32 vertical_speed = this->velocity[2];
    uint32 limit = this->minimum_vel;
    vertical_speed += gravity;
    this->velocity[2] = vertical_speed;
    if ((sint32)vertical_speed < (sint32)limit)
        this->velocity[2] = limit;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    vertical_speed = (uint16)this->velocity[2];
    uint32 grace = this->owner_grace;
    actor.pose.pos.xyz.z = (sint16)(z + vertical_speed);
    if (grace != 0)
        this->owner_grace = grace - 1;
    uint32 remaining_life = this->lifetime;
    if (remaining_life != 0)
    {
        this->lifetime = remaining_life - 1;
        this->EmitTrail(event_slot);
        CannonShell::Scan(event_slot, game, proj_word, frame);
    }
    else
        ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}

void CannonShell::Explode(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000001fc, "G3L_79");
    uint32 resource = level_res.FindByName((const uint8 *)"sexp____");
    if (resource != 0)
    {
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(model).FirstTextureTrack();
        uint32 tex_frame_count = track.frames;
        uint32 frame_duration = track.duration;
        uint32 track_duration = tex_frame_count * frame_duration;
        uint32 count = (uint32)((sint32)(track_duration << 16) >> 16);
        game_progress.effect_pool.SpawnPair(ObjectSlot::Checked(event_slot).state.render.pose.pos.component, model, count);
    }
    this->exploded = 1;
    this->lifetime = 0;
}

uint32 CannonShell::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000027c, "G3L_79");
    CannonShell &shell = ObjectSlot::Checked(event_slot).state.behavior.shell;
    uint32 frame = guest_stack - 0x28;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    uint32 exploded = shell.exploded;
    ContactParticipant other = event_packet.other;
    if (exploded != 0)
        return exploded;
    if (!other.Empty())
    {
        ObjectSlot *owner = ObjectSlot::Checked(event_slot).state.render.parent;
        if (other.Matches(owner))
        {
            uint32 grace = shell.owner_grace;
            if (grace != 0)
                return grace;
        }
        uint32 type = ContactPacket::PrimitiveClass(event_packet.other_kind, event_packet.other_prim, 0xff);
        if (type == 9 || type - 3 < 3)
        {
            other = event_packet.other;
            ObjectSlot &other_recipient = other.RequireSlot();
            ObjectEventHandler target = other_recipient.state.render.event_handler;
            if (!target.Empty())
                target.Invoke(&other_recipient, game, 2020, 0, frame);
        }
    }
    ObjectSlot::Checked(event_slot).state.behavior.shell.Explode(event_slot);
    return 1;
}

void CannonShell::Scan(ObjectSlot *event_slot, GameProgress *game, uint32 proj_word, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000340, "G3L_79");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x58;
    ObjectSweep sweep;
    sweep.handler = CannonShell::Collide;
    sweep.source = event_slot;
    // preserve the packet token, only the other shape is classified
    sweep.src_prim = frame + 0x40;
    sweep.projection.sphere.radius = 100;
    sweep.projection.sphere.center = actor.pose.pos;
    sweep.previous = actor.prev_pose.pos;
    sweep.projection.trailing[0] = frame + 0x10;
    sweep.projection.trailing[1] = frame + 0x38;
    // retain the fifth GTE input word independently of the native handler
    sweep.projection.trailing[2] = proj_word;
    uint32 mask = ObjectSlot::ObjectCollisionMask(event_slot);
    col_state.QueryObjectsAndLevel(sweep, game, mask | 0xa2a, frame);
}

uint32 StationaryCannon::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_13");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 resource = ObjectSlot::Checked(event_slot).state.render.resource;
    uint32 address = level_res.Resource(resource)->custom_data;
    const CannonSettings *controls = address ? CannonSettings::FromResource(address) : 0;
    if (!controls)
        return 1;
    StationaryCannon &state = ObjectSlot::Checked(event_slot).state.behavior.cannon;
    switch (message)
    {
        case 1:
            state.Initialize(event_slot);
            return 1;
        case 2:
            state.Update(event_slot, game, *controls, frame);
            return 1;
        case 3:
            state.Collide(event_slot);
            return 1;
        default:
            return 0;
    }
}

void StationaryCannon::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000000a4, "G3L_13");
    this->mode = 0;
    ObjectSlot::Checked(event_slot).state.render.pose.frame = 0;
    this->turn_sound.sound = 0x904;
    this->turn_sound.volume = 0x46;
    this->turn_sound.radius = 0x157c;
    this->cooldown = 0;
    this->turn_sound.handle = 0;
    this->turn_sound.pitch = 0;
    this->turn_sound.flags = 1;
}

uint32 StationaryCannon::MoveToward(sint16 (&output)[3], const sint16 (&pos0)[3], const sint16 (&pos1)[3], uint32 step)
{
    FUNCTION_MARKER(0x000000dc, "G3L_13");
    step = (uint32)(sint32)(sint16)step;
    uint32 total = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 pos_component0 = (uint16)pos0[axis];
        uint32 pos_component1 = (uint16)pos1[axis];
        total += StepToward(output[axis], (uint32)(sint32)(sint16)(pos_component0 + pos_component1), step);
    }
    return total == 3 ? 1 : 0;
}

uint32 StationaryCannon::TurnToward(sint16 (&output)[3], const sint16 (&angle0)[3], const sint16 (&angle1)[3], uint32 step)
{
    FUNCTION_MARKER(0x0000019c, "G3L_13");
    step = (uint32)(sint32)(sint16)step;
    uint32 total = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 angle_component0 = (uint16)angle0[axis];
        uint32 angle_component1 = (uint16)angle1[axis];
        total += StepTowardAngle(output[axis], (uint32)(sint32)(sint16)(angle_component0 + angle_component1), step);
    }
    return total == 3 ? 1 : 0;
}

void StationaryCannon::UpdateRotation(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000025c, "G3L_13");
    MATRIX local_matrix;
    ResetUnscaledRotation(local_matrix);
    uint32 pitch = (uint32)this->pitch;
    RotateMatrixRowsX(0 - pitch, local_matrix);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    LevelPlacement *owner = actor.placement;
    uint32 yaw = (uint32)this->yaw;
    uint32 base_yaw = (uint32)(sint16)LevelPlacement::Checked(owner).rotation[2];
    RotateMatrixRowsZ(yaw + base_yaw, local_matrix);
    MatrixToEulerAngles(local_matrix, actor.pose.angles.component, 0x15);
}

void StationaryCannon::ReadControls(const ObjectRenderState &actor, const CannonSettings &controls)
{
    FUNCTION_MARKER(0x000002d8, "G3L_13");
    sint32 pitch_delta = (sint32)game_progress.mapped_controls[0].axis_y;
    sint32 yaw_delta = (sint32)game_progress.mapped_controls[0].axis_x;
    uint32 original_pitch = (uint16)this->pitch;
    uint32 original_yaw = (uint16)this->yaw;
    this->pitch = (sint16)(original_pitch - (uint32)(pitch_delta / 8));
    uint32 yaw = (uint16)this->yaw;
    this->yaw = (sint16)(yaw - (uint32)(yaw_delta / 6));
    sint32 lower = controls.minimum_pitch;
    sint32 current = this->pitch;
    uint32 sel = (uint16)controls.minimum_pitch;
    uint32 cur_half = (uint16)this->pitch;
    if (lower < current)
        sel = cur_half;
    sint32 upper = controls.maximum_pitch;
    uint32 result = (uint32)upper;
    if ((sint16)sel < upper)
        result = sel;
    this->pitch = (sint16)(result);
    sint32 yaw_limit = controls.yaw_limit;
    sint32 current_yaw = this->yaw;
    sint32 clamped = -yaw_limit;
    if (clamped < current_yaw)
        clamped = current_yaw;
    if (clamped < yaw_limit)
        yaw_limit = clamped;
    sint32 final_pitch = this->pitch;
    this->yaw = (sint16)((uint32)yaw_limit);
    uint32 moved = (sint16)original_pitch != final_pitch || (sint16)original_yaw != (sint16)yaw_limit ? 1 : 0;
    this->turn_sound.UpdatePlayback(&actor, moved);
}

void StationaryCannon::AlignPlayer(ObjectSlot *event_slot, const CannonSettings &controls, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003d8, "G3L_13");
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    SegmentMatrixSlot matrix = actor.matrices;
    if (matrix.Empty())
        return;
    SVECTOR transformed;
    SVECTOR offset_vector;
    memcpy(&offset_vector, controls.seat_offset.component, sizeof(controls.seat_offset.component));
    offset_vector.pad = controls.minimum_pitch;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix.Advance(4)), &offset_vector, &transformed);
    matrix = actor.matrices;
    uint32 x = (uint16)transformed.vx;
    uint32 translation = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(4))->t[0];
    x += translation;
    matrix = actor.matrices;
    uint32 y = (uint16)transformed.vy;
    translation = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(4))->t[1];
    y += translation;
    matrix = actor.matrices;
    uint32 z = (uint16)transformed.vz;
    translation = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(4))->t[2];
    ObjectSlot *player = &player_lifecycle.default_slot;
    z += translation;
    uint32 player_x = (uint16)player->state.render.pose.pos.xyz.x;
    ObjectTranslation displacement;
    displacement.axis[0] = (uint16)(x - player_x);
    uint32 player_y = (uint16)player->state.render.pose.pos.xyz.y;
    displacement.axis[1] = (uint16)(y - player_y);
    uint32 player_z = (uint16)player->state.render.pose.pos.xyz.z;
    displacement.axis[2] = (uint16)(z - player_z);
    ObjectEventHandler callback = player->state.render.event_handler;
    if (!callback.Empty())
        callback.Invoke(player, game, 0x7e2, displacement, frame);
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    player = &player_lifecycle.default_slot;
    player->state.render.pose.angles.euler.z = (sint16)(yaw + 0x800);
}

void StationaryCannon::Shoot(ObjectSlot *event_slot, const CannonSettings &controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004d0, "G3L_13");
    uint32 frame = guest_stack - 0x40;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint16 launch_pos[3];
    const bool projected = !actor.matrices.Empty();
    if (projected)
    {
        SVECTOR muzzle;
        memcpy(&muzzle, controls.muzzle.component, sizeof(controls.muzzle.component));
        actor.ProjectMuzzle(muzzle, launch_pos);
    }
    uint32 resource = level_res.FindByName(controls.projectile_name);
    if (resource != 0)
    {
        ObjectSlot *projectile = ObjectPool::SpawnResourceObject(event_slot, resource, frame);
        if (projectile != 0)
        {
            ObjectRenderState &shot = projectile->state.render;
            if (projected)
            {
                memcpy(shot.pose.pos.component, launch_pos, sizeof(launch_pos));
                memcpy(shot.initial_pos.component, shot.pose.pos.component, sizeof(shot.initial_pos.component));
            }
            const uint8 *name = level_res.Name(level_res.Resource(resource)->behavior_name);
            if (memcmp(name, "canbalb_", 8) == 0)
            {
                CannonShell &shell = projectile->state.behavior.shell;
                uint32 pitch = (uint16)this->pitch;
                LevelPlacement *intro = actor.placement;
                uint32 yaw = (uint16)this->yaw;
                pitch = (uint32)(sint32)(sint16)(0 - pitch);
                uint32 base_yaw = LevelPlacement::Checked(intro).rotation[2];
                yaw += base_yaw + 0x400;
                uint32 c_pitch = FixedCosine(pitch);
                yaw = (uint32)(sint32)(sint16)yaw;
                uint32 c_yaw = FixedCosine(yaw);
                uint32 speed = (uint32)controls.speed;
                uint32 horizontal = (uint32)((sint32)(speed * c_pitch) >> 12);
                shell.velocity[0] = (uint32)((sint32)(horizontal * c_yaw) >> 12);
                c_pitch = FixedCosine(pitch);
                uint32 s_yaw = FixedSine(yaw);
                speed = (uint32)controls.speed;
                horizontal = (uint32)((sint32)(speed * c_pitch) >> 12);
                shell.velocity[1] = (uint32)((sint32)(horizontal * s_yaw) >> 12);
                uint32 s_pitch = FixedSine(pitch);
                speed = (uint32)controls.speed;
                shell.velocity[2] = (uint32)((sint32)(speed * s_pitch) >> 12);
                uint32 acceleration = (uint32)controls.acceleration;
                shell.acceleration = acceleration;
                uint32 value = (uint32)controls.minimum_vel;
                shell.lifetime = 500;
                shell.minimum_vel = value;
                uint32 effect_res = level_res.FindByName(controls.trail_name);
                shell.trail_res = effect_res;
                value = (uint32)controls.trail_interval;
                shell.trail_interval = value;
            }
            else if (memcmp(name, "missile_", 8) == 0)
            {
                uint32 yaw = (uint16)actor.pose.angles.euler.z;
                shot.pose.angles.euler.z = (sint16)(yaw + 0x800);
            }
        }
    }
    if (!projected)
        return;
    uint32 effect_res = level_res.FindByName(controls.flash_name);
    if (effect_res != 0)
    {
        const LevelResource &effect_src = *level_res.Resource(effect_res);
        uint32 effect_data = effect_src.ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(launch_pos, effect_data, 0xffffffff);
        if (effect != 0)
        {
            sint16 scale_x = controls.flash_scale.xyz.x;
            sint16 scale_z = controls.flash_scale.xyz.z;
            EffectPool::ScalePair(effect, scale_x, scale_z, 0);
        }
    }
}

void StationaryCannon::Update(ObjectSlot *event_slot, GameProgress *game, const CannonSettings &controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000774, "G3L_13");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0xa8;
    uint32 mode = this->mode;
    CameraAim *aim = mode >= 1 && mode <= 4 ? &game_progress.camera_aim : 0;
    if (mode == 1)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 camera_enabled = controls.camera_enabled;
        uint32 next;
        if (camera_enabled != 0)
        {
            game_progress.camera_modes.Request(8, frame);
            next = 2;
        }
        else
            next = 3;
        this->mode = next;
        uint32 flags = actor.flags;
        player = &player_lifecycle.default_slot;
        actor.flags = flags | 0x400;
        memcpy(this->saved_pos.component, aim->position.component, sizeof(this->saved_pos.component));
        this->saved_camera_angles = aim->saved_angles;
        this->saved_angles = actor.pose.angles;
        this->pitch = 0;
        this->yaw = 0;
        this->camera_yaw = 0;
        flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        uint32 yaw = (uint16)actor.pose.angles.euler.z - 0x800;
        player_lifecycle.asset.runtime.movement.heading.current = (sint16)(yaw);
        player->state.render.pose.angles.euler.z = (sint16)yaw;
        SegmentMatrixSlot matrix = actor.matrices;
        if (!matrix.Empty())
        {
            AlignPlayer(event_slot, controls, game, frame);
            matrix = actor.matrices;
            SVECTOR transformed;
            SVECTOR offset_vector;
            memcpy(&offset_vector, controls.camera_offset.component, sizeof(controls.camera_offset.component));
            offset_vector.pad = controls.camera_pitch;
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &offset_vector, &transformed);
            const ObjectTranslation offset_delta = ObjectTranslation::FromVector(transformed);
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 local = offset_delta.axis[axis];
                uint32 origin = (uint16)actor.pose.pos.component[axis];
                this->camera_pos.component[axis] = (sint16)(local + origin);
            }
        }
    }
    else if (mode == 2)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        memcpy(aim->position.component, this->camera_pos.component, sizeof(this->camera_pos.component));
        aim->angles = actor.pose.angles;
        this->mode = 3;
    }
    else if (mode == 3)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 flags = player->state.render.flags;
        const ControllerButtons *buttons = (flags & 0x100) == 0 ? &game_progress.mapped_controls[0].buttons : &game_progress.inactive_controls.buttons;
        player = &player_lifecycle.default_slot;
        flags = player->state.render.flags;
        player->state.render.flags = flags | 0x100;
        AlignPlayer(event_slot, controls, game, frame);
        ReadControls(actor, controls);
        UpdateRotation(event_slot);
        if ((buttons->pressed & 0x80) != 0)
        {
            uint32 camera_enabled = controls.camera_enabled;
            this->mode = camera_enabled == 0 ? 5 : 4;
            actor.pose.angles = this->saved_angles;
            SVECTOR exit_offset = {0, -700, 0, 0};
            MATRIX local_matrix;
            SetIdentityRotation(local_matrix);
            uint32 yaw = (uint32)actor.pose.angles.euler.z;
            RotateMatrixRowsZ(yaw, local_matrix);
            SetMatrixScaleFlag(local_matrix, 0);
            SVECTOR transformed;
            ApplyMatrixSV(&local_matrix, &exit_offset, &transformed);
            uint32 x = (uint16)transformed.vx;
            uint32 object_x = (uint16)actor.pose.pos.xyz.x;
            uint32 y = (uint16)transformed.vy;
            x += object_x;
            uint32 object_y = (uint16)actor.pose.pos.xyz.y;
            uint32 z = (uint16)transformed.vz;
            y += object_y;
            uint32 object_z = (uint16)actor.pose.pos.xyz.z;
            player = &player_lifecycle.default_slot;
            z += object_z;
            uint32 player_x = (uint16)player->state.render.pose.pos.xyz.x;
            ObjectTranslation displacement;
            displacement.axis[0] = (uint16)(x - player_x);
            uint32 player_y = (uint16)player->state.render.pose.pos.xyz.y;
            displacement.axis[1] = (uint16)(y - player_y);
            uint32 player_z = (uint16)player->state.render.pose.pos.xyz.z;
            displacement.axis[2] = (uint16)(z - player_z);
            ObjectEventHandler callback = player->state.render.event_handler;
            uint32 result = callback.Token();
            if (!callback.Empty())
                result = callback.Invoke(player, game, 0x7e2, displacement, frame);
            this->turn_sound.StopPlayback(result);
        }
        if (actor.pose.frame != 0)
            ObjectSlot::Checked(event_slot).state.render.AdvanceAnimationWithWrapEvent(0xffffffff);
        if (actor.pose.frame == 10)
            Shoot(event_slot, controls, frame);
        sint32 timer = this->cooldown;
        uint32 timer_half = (uint16)this->cooldown;
        if (timer <= 0)
        {
            if ((buttons->held & 0x20) != 0)
            {
                uint32 interval = (uint16)controls.interval;
                this->cooldown = (sint16)(interval);
                actor.pose.frame = 1;
            }
        }
        else
        {
            --timer_half;
            this->cooldown = (sint16)(timer_half);
            sint32 interval = controls.interval;
            if ((sint16)timer_half == interval - 10)
            {
                pad_vibration.StartEffect(0, 2, 0xffffffff, 0x1000, 4, false);
            }
        }
        if (!actor.matrices.Empty())
        {
            SVECTOR rotation;
            SVECTOR transformed;
            MATRIX local_camera_matrix;
            memset(&rotation, 0, sizeof(rotation));
            uint32 current_yaw = (uint32)this->camera_yaw;
            uint32 target_yaw = (uint32)this->yaw;
            sint32 difference = (sint16)AngleDifference(current_yaw, target_yaw);
            if (difference < 0)
                difference = -difference;
            sint32 speed = controls.camera_step;
            uint32 speed_half = (uint16)controls.camera_step;
            if (speed < difference)
            {
                sint32 current = this->camera_yaw;
                sint32 target = this->yaw;
                uint32 target_half = (uint16)this->yaw;
                if (target < current)
                    this->camera_yaw = (sint16)(target_half + speed_half);
                current = this->camera_yaw;
                target = this->yaw;
                target_half = (uint16)this->yaw;
                if (current < target)
                {
                    speed_half = (uint16)controls.camera_step;
                    this->camera_yaw = (sint16)(target_half - speed_half);
                }
            }
            uint32 yaw = (uint16)this->camera_yaw;
            LevelPlacement *intro = actor.placement;
            uint32 offset = (uint16)controls.camera_yaw;
            uint32 base_yaw = LevelPlacement::Checked(intro).rotation[2];
            rotation.vz = (sint16)(base_yaw + yaw + offset);
            SetMatrixScaleFlag(local_camera_matrix, 0);
            BuildRotationMatrix(rotation.vx, rotation.vy, rotation.vz, local_camera_matrix);
            SVECTOR offset_vector;
            memcpy(&offset_vector, controls.camera_offset.component, sizeof(controls.camera_offset.component));
            offset_vector.pad = controls.camera_pitch;
            ApplyMatrixSV(&local_camera_matrix, &offset_vector, &transformed);
            if (controls.camera_enabled == 0)
                return;
            const ObjectTranslation offset_delta = ObjectTranslation::FromVector(transformed);
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 local = offset_delta.axis[axis];
                uint32 origin = (uint16)actor.pose.pos.component[axis];
                aim->position.component[axis] = (sint16)(local + origin);
            }
        }
        if (controls.camera_enabled != 0)
        {
            uint32 pitch = (uint16)controls.camera_pitch;
            aim->angles.euler.y = 0;
            aim->angles.euler.x = (sint16)pitch;
            uint32 yaw = (uint16)this->camera_yaw;
            LevelPlacement *intro = actor.placement;
            uint32 offset = (uint16)controls.camera_yaw;
            uint32 base_yaw = LevelPlacement::Checked(intro).rotation[2];
            aim->angles.euler.z = (sint16)(base_yaw + yaw + offset);
        }
    }
    else if (mode == 4)
    {
        memcpy(aim->position.component, this->saved_pos.component, sizeof(this->saved_pos.component));
        aim->angles = this->saved_camera_angles;
        this->mode = 5;
        game_progress.camera_modes.Pop(frame);
    }
    else if (mode == 5)
    {
        uint32 flags = actor.flags;
        ObjectSlot *player = &player_lifecycle.default_slot;
        actor.pose.frame = 0;
        actor.flags = flags & 0xfffffbff;
        flags = player->state.render.flags;
        player->state.render.flags = flags & 0xfffffeff;
        this->mode = 0;
    }
}

void StationaryCannon::Collide(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000ddc, "G3L_13");
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (other.Matches(player) && this->mode == 0)
        this->mode = 1;
}
