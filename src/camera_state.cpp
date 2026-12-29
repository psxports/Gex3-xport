#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

void RelativeOrbitCameraState::Reset()
{
    FUNCTION_MARKER(0x8004E790, "SLUS_008.06");
    this->Clear();
}

uint32 RelativeOrbitCameraState::Initialize(uint32 initial_mode)
{
    FUNCTION_MARKER(0x8004E7BC, "SLUS_008.06");
    this->Clear();
    this->mode = initial_mode;
    for (uint32 index = 0; index < 4; ++index)
    {
        rotation[index] = (uint16)game_progress.camera_aim.target_angles.component[index];
    }
    uint32 result = 0;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coord = (uint16)game_progress.camera_aim.position.component[index];
        uint32 previous = (uint16)player_lifecycle.default_slot.state.render.pose.pos.component[index];
        result = coord - previous;
        this->offset[index] = (uint16)result;
    }
    return result;
}

uint32 RelativeOrbitCameraState::Update()
{
    FUNCTION_MARKER(0x8004E860, "SLUS_008.06");
    uint32 positive = game_progress.camera_input_positive;
    uint32 delta = 0;
    if (positive != 0)
        delta = 32;
    else if (game_progress.camera_input_negative != 0)
        delta = 0xffffffe0;
    if (delta != 0)
    {
        rotation[2] = (uint16)(rotation[2] + delta);
        RotateVectorXY(this->offset, delta);
    }
    CameraPose camera_pose;
    uint16 difference[3];
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 offset = this->offset[0];
    uint32 coord = (uint16)player->state.render.pose.pos.xyz.x;
    camera_pose.position[0] = (uint16)(coord + offset);
    coord = (uint16)player->state.render.pose.pos.xyz.y;
    offset = this->offset[1];
    camera_pose.position[1] = (uint16)(coord + offset);
    coord = (uint16)player->state.render.pose.pos.xyz.z;
    offset = this->offset[2];
    player = &player_lifecycle.default_slot;
    camera_pose.position[2] = (uint16)(coord + offset);
    for (uint32 index = 0; index < 4; ++index)
    {
        camera_pose.angles[index] = rotation[index];
    }
    for (uint32 index = 0; index < 3; ++index)
    {
        coord = camera_pose.position[index];
        uint32 previous = (uint16)player->state.render.pose.pos.component[index];
        difference[index] = (uint16)(coord - previous);
    }
    FixedVectorLength(difference[0], difference[1], difference[2]);
    return game_progress.ApplyCameraPose(camera_pose, true);
}

uint32 RelativeOrbitCameraState::HandleEvent(uint32 event, uint32 payload)
{
    FUNCTION_MARKER(0x8004E994, "SLUS_008.06");
    if (event == 1)
    {
        this->Update();
        return 1;
    }
    if (event == 0)
    {
        this->Initialize(payload);
        return 1;
    }
    if (event == 6)
    {
        this->Reset();
        return 1;
    }
    return event == 9;
}

uint32 CameraSearch::Advance()
{
    FUNCTION_MARKER(0x80052bac, "SLUS_008.06");
    uint32 step = this->step;
    uint32 current = this->angle;
    uint32 next = current + step;
    this->angle = next;
    if ((sint32)step > 0)
    {
        sint32 limit = (sint32)this->limit;
        if ((sint32)next < limit)
            return 1;
    }
    else
    {
        if ((sint32)step == 0)
            return 0;
        sint32 limit = (sint32)this->limit;
        if (limit < (sint32)next)
            return 1;
    }
    uint32 flags = game_progress.follow_camera.motion_flags;
    if ((flags & 0x80) == 0)
    {
        game_progress.follow_camera.motion_flags = flags | 0x80;
        uint32 reversed = 0 - this->step;
        this->step = reversed;
        uint32 increment = (sint32)reversed > 0 ? 0x155 : 0xfffffeab;
        uint32 limit = (sint32)reversed > 0 ? 0x400 : 0xfffffc00;
        this->increment = increment;
        this->limit = limit;
        uint32 result = this->increment;
        this->angle = result;
        return result;
    }
    if ((flags & 0x100) == 0)
    {
        game_progress.follow_camera.motion_flags = flags | 0x100;
        uint32 reversed = 0 - this->step;
        this->step = reversed;
        uint32 increment = (sint32)reversed > 0 ? 0x400 : 0xfffffc00;
        uint32 limit = (sint32)reversed > 0 ? 0x0c00 : 0xfffff400;
        this->increment = increment;
        this->limit = limit;
        uint32 result = this->increment;
        this->angle = result;
        return result;
    }
    if ((flags & 0x2000) != 0)
        return 0x2000;
    uint32 diagnostic = game_progress.camera_options;
    game_progress.follow_camera.motion_flags = flags | 0x2000;
    uint32 result = diagnostic & 0x80;
    if (result != 0)
    {
#ifndef NDEBUG
        fputs("CamRice, LOS vantage point search failed\n", stdout);
#endif
        result = 0;
    }
    return result;
}

uint32 CameraSearch::Begin(uint32 direction)
{
    FUNCTION_MARKER(0x80052ce8, "SLUS_008.06");
    sint32 signed_dir = (sint32)(direction << 16) >> 16;
    uint32 increment = signed_dir == 1 ? 0x155 : 0xfffffeab;
    uint32 limit = signed_dir == 1 ? 0x400 : 0xfffffc00;
    this->increment = increment;
    this->limit = limit;
    this->step = increment;
    uint32 value = this->increment;
    this->angle = value;
    uint32 result = game_progress.follow_camera.motion_flags | 0x60;
    game_progress.follow_camera.motion_flags = result;
    return result;
}

uint32 CameraSearch::SetTarget(const uint16 *origin, const uint16 *target, const uint16 *pivot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052d44, "SLUS_008.06");
    uint32 flags = game_progress.follow_camera.motion_flags;
    uint32 frame = guest_stack - 0x38;
    game_progress.follow_camera.motion_flags = flags | 0x1000;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 position = this->visible_point[axis];
        uint32 base = origin[axis];
        this->offset[axis] = (uint16)(position - base);
    }
    uint32 pos_z = this->visible_point[2];
    uint32 oz = origin[2];
    uint32 x = this->offset[0];
    this->offset[2] = (uint16)(pos_z - oz);
    uint32 y = this->offset[1];
    uint32 signed_x = (uint32)((sint32)(x << 16) >> 16);
    uint32 signed_y = (uint32)((sint32)(y << 16) >> 16);
    uint32 angle = AngleFromXY(signed_y, signed_x) & 0xfff;
    this->desired = angle;
    if (angle >= 0x800)
        this->desired = angle - 0x1000;
    uint32 start = (uint16)game_progress.follow_camera.motion_yaw;
    sint32 finish = (sint16)this->desired;
    sint32 radius = (sint16)game_progress.follow_camera.motion_radius;
    uint32 start_angle = (uint32)((sint32)((start - 0x400) << 16) >> 16);
    uint32 target_z = target[2];
    oz = origin[2];
    uint32 height = (uint32)((sint32)((target_z - oz) << 16) >> 16);
    uint32 result = col_state.IsCameraArcClear(pivot, start_angle, (uint32)finish, (uint32)radius, (uint32)radius, height, frame);
    if (result == 0)
    {
        flags = game_progress.follow_camera.motion_flags;
        result = flags | 0x400;
        game_progress.follow_camera.motion_flags = result;
    }
    return result;
}

uint32 CameraTrackingInput::CheckOverride(const uint16 *pivot, const uint16 *point, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052e74, "SLUS_008.06");
    uint32 frame = guest_stack - 0x80;
    uint32 options = game_progress.camera_options;
    if ((options & 0x100000) != 0)
        return 0;
    if (this->turn_speed == 0)
        return 0;
    CameraContact contact;
    if (!contact.Query(frame))
        return 0;
    const uint16 *event_point = contact.position;
    uint16 projection[3];
    uint16 proj_radius;
    uint16 difference[3];
    uint16 near_offset[3];
    uint16 far_offset[3];
    uint16 ray_start[3];
    uint16 ray_end[4];
    uint32 radius = contact.radius;
    ComputeCameraProjection(projection, proj_radius, pivot, point);
    uint32 x = event_point[0];
    uint32 point_x = point[0];
    difference[0] = (uint16)(x - point_x);
    uint32 y = event_point[1];
    uint32 point_y = point[1];
    difference[2] = 0;
    difference[1] = (uint16)(y - point_y);
    uint32 signed_radius = (uint32)((sint32)(radius << 16) >> 16);
    ScaleVectorToLength(near_offset, signed_radius, difference[0], difference[1], difference[2]);
    uint32 length = proj_radius + 50;
    length = (uint32)((sint32)(length << 16) >> 16);
    ScaleVectorToLength(far_offset, length, difference[0], difference[1], difference[2]);
    sint32 direction = (sint32)this->turn_speed;
    uint32 angle = direction > 0 ? 0xfffffc00 : 0x400;
    RotateVectorXY(near_offset, angle);
    RotateVectorXY(far_offset, angle);
    x = near_offset[0];
    uint32 base_x = event_point[0];
    uint32 base_y = event_point[1];
    uint32 base_z = event_point[2];
    ray_start[0] = (uint16)(x + base_x);
    y = near_offset[1];
    uint32 z = near_offset[2];
    ray_start[1] = (uint16)(y + base_y);
    x = far_offset[0];
    base_x = projection[0];
    ray_start[2] = (uint16)(z + base_z);
    y = far_offset[1];
    base_y = projection[1];
    ray_end[0] = (uint16)(x + base_x);
    z = far_offset[2];
    ray_end[1] = (uint16)(y + base_y);
    base_z = projection[2];
    ray_end[2] = (uint16)(z + base_z);
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    uint32 result = col_state.TraceTerrain(world, ray_end, ray_start, 1, 0, 0x1d529e8, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = ray_end[axis];
        this->target[axis] = (uint16)coord;
    }
    return result != 0 ? 1 : 0;
}

uint32 CameraTrackingInput::ApplyRotation(const uint16 *position, const uint16 *pivot, uint16 *output)
{
    FUNCTION_MARKER(0x8005309c, "SLUS_008.06");
    uint16 relative[3];
    uint16 rotated[3];
    bool left = false;
    bool right = false;
    bool left_tap = false;
    bool right_tap = false;
    uint32 flags = this->flags;
    if ((flags & 0xc0) != 0)
    {
        uint32 camera_flags = game_progress.follow_camera.motion_flags;
        if ((camera_flags & 2) != 0)
            this->flags = flags & 0xffffff3f;
    }
    uint32 camera_flags = game_progress.follow_camera.motion_flags;
    bool reset = (camera_flags & 0x18) != 0;
    if (!reset)
    {
        uint32 override_input = game_progress.camera_input_override;
        if (override_input == 0)
        {
            flags = this->flags;
            reset = (flags & 0x30) != 0 && (flags & 2) != 0;
        }
    }
    if (reset)
    {
        flags = this->flags;
        this->positive_timer = 0;
        this->negative_timer = 0;
        this->flags = (flags & 0xffffffc3) | 1;
    }
    if (game_progress.camera_input_positive == 0 && game_progress.camera_input_negative == 0)
    {
        camera_flags = game_progress.follow_camera.motion_flags;
        game_progress.follow_camera.motion_flags = camera_flags & 0xffffffe7;
        flags = this->flags;
        this->flags = flags & 0xfffffffe;
    }
    uint32 timer = this->positive_timer;
    if (timer != 0)
        this->positive_timer = timer - 1;
    timer = this->negative_timer;
    if (timer != 0)
        this->negative_timer = timer - 1;
    if (game_progress.camera_input_positive != 0)
    {
        uint32 held = this->positive_hold;
        this->positive_hold = held + 1;
        flags = this->flags;
        this->flags = flags & 0xffffffc3;
    }
    else
    {
        uint32 held = this->positive_hold;
        if (held != 0 && (sint32)held < 5)
        {
            uint32 options = game_progress.camera_options;
            if ((options & 0x10000) != 0 || this->positive_timer != 0)
                left_tap = true;
            else
            {
                uint32 delay = game_progress.camera_tuning.double_tap_delay;
                this->negative_timer = 0;
                this->positive_timer = delay;
            }
        }
        this->positive_hold = 0;
    }
    if (game_progress.camera_input_negative != 0)
    {
        uint32 held = this->negative_hold;
        this->negative_hold = held + 1;
        flags = this->flags;
        this->flags = flags & 0xffffffc3;
    }
    else
    {
        uint32 held = this->negative_hold;
        if (held != 0 && (sint32)held < 5)
        {
            uint32 options = game_progress.camera_options;
            if ((options & 0x10000) != 0 || this->negative_timer != 0)
                right_tap = true;
            else
            {
                uint32 delay = game_progress.camera_tuning.double_tap_delay;
                this->positive_timer = 0;
                this->negative_timer = delay;
            }
        }
        this->negative_hold = 0;
    }
    uint32 options = game_progress.camera_options;
    camera_flags = game_progress.follow_camera.motion_flags;
    bool allowed = (options & 0x20000) == 0 && (camera_flags & 0x440) == 0;
    flags = this->flags;
    if ((flags & 1) != 0)
        allowed = false;
    uint32 result = flags & 0x54;
    if (!allowed)
        return result;
    if ((flags & 0x54) != 0)
        left = true;
    else if ((flags & 0xa8) != 0)
        right = true;
    else if (game_progress.camera_input_positive == 0)
        right = game_progress.camera_input_negative != 0;
    else if (game_progress.camera_input_negative == 0)
        left = true;
    else
    {
        uint32 left_count = this->positive_hold;
        uint32 right_count = this->negative_hold;
        if ((sint32)right_count < (sint32)left_count)
            left = true;
        else
            right = true;
    }
    if (left_tap || right_tap)
    {
        flags = this->flags;
        uint32 cleared = flags & 0xffffff03;
        this->flags = cleared;
        uint32 sel;
        if (right_tap)
        {
            this->flags = cleared | 8;
            sel = game_progress.follow_camera.motion_yaw - 1;
        }
        else
        {
            this->flags = cleared | 4;
            sel = game_progress.follow_camera.motion_yaw + 0x400;
        }
        this->turn_angle = sel & 0xfffffc00;
        sel = this->turn_angle;
        uint32 speed = game_progress.camera_tuning.tap_turn_duration;
        sel = (sel - 0x400) & 0xfff;
        this->turn_duration = speed;
        this->turn_angle = sel;
    }
    uint32 rotation = 0;
    if (right || left)
    {
        uint32 difference[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 current = position[axis];
            uint32 center = pivot[axis];
            difference[axis] = current - center;
            relative[axis] = (uint16)difference[axis];
        }
        uint32 x = (uint32)((sint32)(difference[0] << 16) >> 16);
        uint32 y = (uint32)((sint32)(difference[1] << 16) >> 16);
        uint32 angle = AngleFromXY(y, x);
        flags = this->flags;
        if ((flags & 0xfc) != 0)
        {
            sint32 desired = (sint16)this->turn_angle;
            uint32 current = (uint32)((sint32)(angle << 16) >> 16);
            uint32 delta_bits = AngleDifference(current, (uint32)desired);
            sint32 delta = (sint32)(delta_bits << 16) >> 16;
            uint32 speed = this->turn_duration;
            sint32 mag = delta < 0 ? -delta : delta;
            if ((sint32)speed >= mag)
            {
                flags = this->flags;
                this->turn_speed = 0;
                this->flags = (flags & 0xffffff03) | 1;
            }
            speed = this->turn_duration;
            uint32 lower = 0 - speed;
            if ((sint32)lower < delta)
                lower = (uint32)delta;
            rotation = (sint32)lower < (sint32)speed ? lower : speed;
        }
        else
        {
            uint32 speed = this->turn_speed;
            uint32 acceleration = game_progress.camera_tuning.turn_acceleration;
            this->turn_speed = left ? speed + acceleration : speed - acceleration;
            uint32 limit = game_progress.camera_tuning.turn_speed_limit;
            speed = this->turn_speed;
            uint32 lower = 0 - limit;
            if ((sint32)lower < (sint32)speed)
                lower = speed;
            uint32 clamped = (sint32)lower < (sint32)limit ? lower : limit;
            this->turn_speed = clamped;
            rotation = (uint16)this->turn_speed;
        }
    }
    else
    {
        uint32 speed = this->turn_speed;
        if (speed != 0)
        {
            uint32 reduced = (uint32)((sint32)speed >> 1);
            this->turn_speed = reduced;
            uint32 mag = (sint32)reduced < 0 ? 0 - reduced : reduced;
            if ((sint32)mag < 4)
                this->turn_speed = 0;
            rotation = (uint16)this->turn_speed;
        }
    }
    result = rotation << 16;
    sint32 signed_rot = (sint32)result >> 16;
    if (signed_rot == 0)
        return result;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 current = position[axis];
        uint32 center = pivot[axis];
        relative[axis] = (uint16)(current - center);
    }
    RotateVectorXY(relative, (uint32)signed_rot);
    uint32 x = relative[0];
    uint32 center_x = pivot[0];
    uint32 rotated_x = x + center_x;
    uint32 y = relative[1];
    rotated[0] = (uint16)(rotated_x);
    uint32 center_y = pivot[1];
    rotated[1] = (uint16)(y + center_y);
    uint32 z = relative[2];
    uint32 center_z = pivot[2];
    rotated[2] = (uint16)(z + center_z);
    uint32 old_x = position[0];
    output[0] = (uint16)(rotated_x - old_x);
    y = rotated[1];
    uint32 old_y = position[1];
    output[1] = (uint16)(y - old_y);
    z = rotated[2];
    uint32 old_z = position[2];
    result = z - old_z;
    output[2] = (uint16)result;
    return result;
}

static uint32 CameraAnglesToRotation(const sint16 (&angles)[4], uint16 *output)
{
    FUNCTION_MARKER(0x8001FA7C, "SLUS_008.06");
    uint16 local_angles[4];
    for (uint32 index = 0; index < 4; ++index)
    {
        local_angles[index] = angles[index];
    }
    uint32 controls = ((sint16)local_angles[3]);
    uint32 swap = controls & 1;
    uint32 repetition = controls >> 1 & 1;
    uint32 parity = controls >> 2 & 1;
    uint32 axis = EulerFirstAxis(controls >> 3 & 3);
    uint32 next_axis = EulerNextAxis(axis + parity);
    uint32 last_axis = EulerNextAxis(axis - (parity - 1));
    if (swap == 1)
    {
        uint16 saved_x = local_angles[0];
        local_angles[0] = local_angles[2];
        local_angles[2] = saved_x;
    }
    if (parity == 1)
    {
        local_angles[1] = (uint16)-local_angles[1];
    }
    uint32 x = local_angles[0];
    uint32 y = local_angles[1];
    uint32 z = local_angles[2];
    x = ((sint32)(x << 16) >> 17);
    y = ((sint32)(y << 16) >> 17);
    z = ((sint32)(z << 16) >> 17);
    uint32 cx = FixedCosine(x);
    uint32 cy = FixedCosine(y);
    uint32 cz = FixedCosine(z);
    uint32 sx = FixedSine(x);
    uint32 sy = FixedSine(y);
    uint32 sz = FixedSine(z);
    uint32 product_cc = cx * cz;
    uint32 product_cs = cx * sz;
    uint32 product_sc = sx * cz;
    uint32 product_ss = sx * sz;
    uint32 cc = ((sint32)product_cc >> 12);
    uint32 cs = ((sint32)product_cs >> 12);
    uint32 sc = ((sint32)product_sc >> 12);
    uint32 ss = ((sint32)product_ss >> 12);
    uint32 quat_axis;
    uint32 quat_next;
    uint32 quat_last;
    uint32 quat_w;
    if (repetition == 1)
    {
        quat_axis = cy * (cs + sc);
        quat_next = sy * (cc + ss);
        quat_last = sy * (cs - sc);
        quat_w = cy * (cc - ss);
    }
    else
    {
        quat_axis = cy * sc - sy * cs;
        quat_next = cy * ss + sy * cc;
        quat_last = cy * cs - sy * sc;
        quat_w = cy * cc + sy * ss;
    }
    uint16 components[3];
    components[axis] = (uint16)((sint32)quat_axis >> 12);
    components[next_axis] = (uint16)((sint32)quat_next >> 12);
    components[last_axis] = (uint16)((sint32)quat_last >> 12);
    output[3] = (uint16)((sint32)quat_w >> 12);
    if (parity == 1)
    {
        components[next_axis] = (uint16)-components[next_axis];
    }
    uint32 component = components[0];
    output[0] = (uint16)component;
    component = components[1];
    output[1] = (uint16)component;
    component = components[2];
    output[2] = (uint16)component;
    return component;
}

static uint32 InitializeCameraRotation(uint16 (&vector)[4])
{
    FUNCTION_MARKER(0x8002f744, "SLUS_008.06");
    vector[2] = 0;
    vector[1] = 0;
    vector[0] = 0;
    vector[3] = 0x1000;
    return 0x1000;
}

void GameProgress::ClearCameraBaseParameters()
{
    camera_base_distance = 0;
    camera_base_pitch = 0;
    camera_bypass = 0;
    camera_modes.effect_timer = 0;
}

void GameProgress::ClearCameraClipBounds()
{
    for (uint32 index = 0; index < 6; ++index)
    {
        camera_clip_bounds[index] = 0;
    }
}

void GameProgress::ClearCameraCoefficients()
{
    camera_gate = 0;
    camera_coefficient_padding = 0;
    for (uint32 index = 0; index < 4; ++index)
    {
        camera_coefficients[index] = 0;
    }
}

void GameProgress::ClearCameraHistory()
{
    camera_idle_counter = 0;
    camera_modes.history_count = 0;
    camera_control_flags = 0;
    for (uint32 index = 0; index < 4; ++index)
    {
        camera_modes.history[index] = 0;
    }
}

void GameProgress::ClearCameraInputTimers()
{
    camera_modes.recovery_timer = 0;
    camera_input_positive = 0;
    camera_input_negative = 0;
    camera_input_override = 0;
    camera_input_timeout = 0;
}

void CameraViewMatrices::ClearRotationParameters()
{
    rot_scale = 0;
    rot_parameter = 0;
    for (uint32 vector = 0; vector < 2; ++vector)
    {
        for (uint32 component = 0; component < 4; ++component)
        {
            rots[vector][component] = 0;
        }
    }
    rot_setting = 0;
    rot_factor = 0;
}

void GameProgress::ClearCameraOptions()
{
    camera_tracking_mode = 0;
    camera_heading_override = 0;
    camera_saved_tracking_mode = 0;
    camera_horizontal_lock = 0;
    camera_vertical_lock = 0;
    camera_turn_scale = 0;
}

void GameProgress::ClearCameraOverride()
{
    camera_override_active = 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        camera_override_pos[component] = 0;
    }
}

void GameProgress::ClearCameraParameters()
{
    look_rots.Clear();
    for (uint32 index = 0; index < 12; ++index)
    {
        camera_parameters[index] = 0;
    }
}

void GameProgress::ClearCameraPresets()
{
    for (uint32 index = 0; index < 9; ++index)
    {
        camera_distance_presets[index] = 0;
        camera_pitch_presets[index] = 0;
    }
}

void GameProgress::ClearCameraShakeAndCycle()
{
    camera_modes.shake_frames = 0;
    camera_modes.shake_amplitude = 0;
    camera_cycle_hold = 0;
}

void GameProgress::ClearCameraVectors()
{
    for (uint32 vector = 0; vector < 3; ++vector)
    {
        for (uint32 component = 0; component < 4; ++component)
        {
            camera_vectors[vector][component] = 0;
        }
    }
}

void GameProgress::CopyCameraOverridePosition(uint16 *destination) const
{
    for (uint32 component = 0; component < 3; ++component)
    {
        destination[component] = camera_override_pos[component];
    }
}

void GameProgress::SetCameraClipWord(uint32 index, uint32 value)
{
    camera_clip_bounds[index * 2] = (uint16)value;
    camera_clip_bounds[index * 2 + 1] = (uint16)(value >> 16);
}

void GameProgress::SetCameraOverridePosition(const uint16 *source)
{
    for (uint32 component = 0; component < 3; ++component)
    {
        camera_override_pos[component] = source[component];
    }
}

uint32 FollowCamera::CalculateCameraCeilingCorrection(const uint16 *position, uint16 *delta) const
{
    FUNCTION_MARKER(0x80059d94, "SLUS_008.06");
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 blocked = game_progress.camera_horizontal_lock;
    if (blocked != 0)
        return blocked;
    uint32 enabled = game_progress.camera_saved_tracking_mode;
    if (enabled == 0)
        return 0;
    uint32 ceiling_height = (uint16)this->ceiling;
    uint32 clearance = (uint16)game_progress.camera_tuning.ceiling_clearance;
    sint32 signed_pos = (sint16)position[2];
    uint32 pos_z = position[2];
    uint32 threshold = ceiling_height - clearance;
    sint32 signed_threshold = (sint16)(threshold & 0xffff);
    if (signed_threshold >= signed_pos)
        return 0;
    sint32 signed_object = game_progress.camera_aim.position.xyz.z;
    uint32 object_z = (uint16)game_progress.camera_aim.position.xyz.z;
    uint32 result;
    if (signed_threshold >= signed_object)
        result = threshold - pos_z;
    else
    {
        if (signed_pos < signed_object)
            object_z = pos_z;
        uint32 limit = game_progress.camera_tuning.ceiling_step;
        sint32 difference = (sint16)((threshold - object_z) & 0xffff);
        uint32 sel = uint32(0) - limit;
        if ((sint32)sel < difference)
            sel = (uint32)difference;
        if ((sint32)sel >= (sint32)limit)
            sel = limit;
        result = object_z + sel - pos_z;
    }
    delta[2] = (uint16)result;
    return result;
}

uint32 CameraSmoothing::WritePosition(uint16 *vector) const
{
    FUNCTION_MARKER(0x80050b94, "SLUS_008.06");
    uint32 raw_x = this->position[0];
    sint32 x = (sint32)raw_x >> 16;
    uint32 raw_y = this->position[1];
    uint32 raw_z = this->position[2];
    sint32 y = (sint32)raw_y >> 16;
    sint32 z = (sint32)raw_z >> 16;
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    vector[0] = (uint16)x;
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    vector[1] = (uint16)y;
    if (z < -32767)
        z = -32767;
    uint32 result = z > 32767 ? 1 : 0;
    if (result != 0)
        z = 32767;
    vector[2] = (uint16)z;
    return result;
}

void CameraSmoothing::Initialize(const uint16 *vector)
{
    FUNCTION_MARKER(0x80050c5c, "SLUS_008.06");
    uint32 x = (uint32)(sint32)(sint16)vector[0];
    uint32 y = (uint32)(sint32)(sint16)vector[1];
    uint32 z = (uint32)(sint32)(sint16)vector[2];
    y <<= 16;
    x <<= 16;
    z <<= 16;
    this->target[0] = x;
    this->target[1] = y;
    this->target[2] = z;
    this->position[0] = x;
    this->position[1] = y;
    this->position[2] = z;
    this->velocity[0] = 0;
    this->velocity[1] = 0;
    this->velocity[2] = 0;
}

uint32 CameraSmoothing::Update(const uint16 *vector)
{
    FUNCTION_MARKER(0x80050ce4, "SLUS_008.06");
    uint32 x = (uint32)(sint32)(sint16)vector[0];
    uint32 y = (uint32)(sint32)(sint16)vector[1];
    uint32 z = (uint32)(sint32)(sint16)vector[2];
    x <<= 16;
    y <<= 16;
    z <<= 16;
    this->target[0] = x;
    this->target[1] = y;
    this->target[2] = z;
    uint32 current = this->target[0];
    uint32 previous = this->position[0];
    uint32 dx = current - previous;
    uint32 doubled_x = dx << 1;
    current = this->target[1];
    previous = this->position[1];
    uint32 dy = current - previous;
    uint32 doubled_y = dy << 1;
    current = this->target[2];
    previous = this->position[2];
    uint32 dz = current - previous;
    uint32 doubled_z = dz << 1;
    uint32 correction_x = (uint32)((sint32)doubled_x / 5);
    uint32 correction_y = (uint32)((sint32)doubled_y / 5);
    uint32 correction_z = (uint32)((sint32)doubled_z / 5);
    uint32 value = this->velocity[0];
    uint32 saved_x = value;
    value = this->velocity[1];
    uint32 saved_y = value;
    value = this->velocity[2];
    uint32 saved_z = value;
    value = this->velocity[0];
    this->velocity[0] = value + correction_x;
    value = this->velocity[1];
    uint32 correction = correction_y;
    this->velocity[1] = value + correction;
    value = this->velocity[2];
    correction = correction_z;
    this->velocity[2] = value + correction;
    value = this->velocity[0];
    previous = saved_x;
    this->velocity[0] = value - previous;
    value = this->velocity[1];
    previous = saved_y;
    uint32 inc_x = this->velocity[0];
    this->velocity[1] = value - previous;
    value = this->velocity[2];
    previous = saved_z;
    uint32 base_x = this->position[0];
    uint32 prospective_x = base_x + inc_x;
    this->velocity[2] = value - previous;
    uint32 base_y = this->position[1];
    value = this->velocity[1];
    uint32 prospective_y = base_y + value;
    uint32 base_z = this->position[2];
    value = this->velocity[2];
    uint32 prospective_z = base_z + value;
    current = this->target[0];
    uint32 offset_x = prospective_x - current;
    current = this->target[1];
    uint32 offset_y = prospective_y - current;
    current = this->target[2];
    uint32 offset_z = prospective_z - current;
    if ((sint32)offset_x < -13107200)
        offset_x = 0xff380000;
    if ((sint32)offset_x > 13107200)
        offset_x = 0x00c80000;
    if ((sint32)offset_y < -13107200)
        offset_y = 0xff380000;
    if ((sint32)offset_y > 13107200)
        offset_y = 0x00c80000;
    if ((sint32)offset_z < -13107200)
        offset_z = 0xff380000;
    if ((sint32)offset_z > 13107200)
        offset_z = 0x00c80000;
    current = this->target[0];
    this->position[0] = current + offset_x;
    current = this->target[1];
    this->position[1] = current + offset_y;
    current = this->target[2];
    uint32 result = current + offset_z;
    this->position[2] = result;
    return result;
}

void OrbitCameraState::Reset(void)
{
    FUNCTION_MARKER(0x80050F64, "SLUS_008.06");
    this->Clear();
}

uint32 OrbitCameraState::Initialize()
{
    FUNCTION_MARKER(0x80050f90, "SLUS_008.06");
    this->Clear();
    uint32 base_distance = game_progress.camera_base_distance;
    this->tilt = (uint16)((uint32)-1024);
    this->target_tilt = (uint16)((uint32)-1024);
    this->distance = (uint16)(base_distance);
    this->target_distance = (uint16)(base_distance);
    uint32 angle = (uint16)game_progress.camera_aim.saved_angles.euler.z;
    this->yaw = (uint16)(angle);
    return angle;
}

uint32 OrbitCameraState::BuildPose(uint16 *position, uint16 *angles)
{
    FUNCTION_MARKER(0x80050fe8, "SLUS_008.06");
    sint32 tilt = (sint16)this->tilt;
    const uint16 *origin = game_progress.camera_tracking.position;
    if (tilt == -1024)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = origin[axis];
        }
    }
    else
    {
        uint32 distance = this->distance;
        uint16 rotated[3] = {0};
        rotated[1] = (uint16)(uint32(0) - distance);
        RotateVectorYZ(rotated, (uint32)tilt);
        uint32 angle = (uint32)(sint16)this->yaw;
        RotateVectorXY(rotated, angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 offset = rotated[axis];
            uint32 coord = origin[axis];
            position[axis] = (uint16)(offset + coord);
        }
    }
    if (((sint16)this->lower[0] != 0 || (sint16)this->lower[1] != 0 || (sint16)this->lower[2] != 0) && ((sint16)this->upper[0] != 0 || (sint16)this->upper[1] != 0 || (sint16)this->upper[2] != 0))
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 lower = (sint16)this->lower[axis];
            sint32 current = (sint16)position[axis];
            uint32 sel = this->lower[axis];
            uint32 cur_bits = position[axis];
            if (lower < current)
                sel = cur_bits;
            sint32 upper = (sint16)this->upper[axis];
            uint32 result = (uint32)upper;
            if ((sint16)(sel & 0xffff) < upper)
                result = sel;
            position[axis] = (uint16)result;
        }
    }
    uint32 target_bits = this->target_distance;
    sint32 target = (sint16)this->target_distance;
    sint32 current = (sint16)this->distance;
    uint32 cur_bits = this->distance;
    if (target != current)
    {
        sint32 difference = (sint16)((target_bits - cur_bits) & 0xffff);
        sint32 mag = difference < 0 ? -difference : difference;
        if (mag < 41)
            this->distance = (uint16)(target_bits);
        else if (difference > 0)
        {
            uint32 distance = this->distance;
            this->distance = (uint16)(distance + 40);
        }
        else
            this->distance = (uint16)(cur_bits - 40);
    }
    target_bits = this->target_tilt;
    target = (sint16)this->target_tilt;
    current = (sint16)this->tilt;
    cur_bits = this->tilt;
    if (target != current)
    {
        sint32 difference = (sint16)((target_bits - cur_bits) & 0xffff);
        sint32 mag = difference < 0 ? -difference : difference;
        if (mag < 41)
            this->tilt = (uint16)(target_bits);
        else
            this->tilt = (uint16)(difference > 0 ? cur_bits + 40 : cur_bits - 40);
    }
    uint32 angle = this->tilt;
    angles[1] = 0;
    angles[0] = (uint16)angle;
    angle = this->yaw;
    angles[2] = (uint16)angle;
    return angle;
}

uint32 OrbitCameraState::ApplyPose()
{
    FUNCTION_MARKER(0x800512c0, "SLUS_008.06");
    CameraPose pose;
    BuildPose(pose.position, pose.angles);
    return game_progress.ApplyCameraPose(pose);
}

uint32 OrbitCameraState::AdjustYaw(uint16 change)
{
    FUNCTION_MARKER(0x800512f4, "SLUS_008.06");
    uint32 angle = this->yaw;
    uint32 result = (angle + change) & 0xfff;
    this->yaw = (uint16)(result);
    return result;
}

uint32 OrbitCameraState::Configure(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051314, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    bool has_tilt = false;
    bool has_distance = false;
    bool has_angle = false;
    bool has_bounds = false;
    ScriptBounds bounds;
    uint32 tilt = 0;
    uint32 distance = 0;
    uint32 angle = 0;
    while (fields.HasField())
    {
        uint32 word = fields.Header().prefix;
        uint32 expected = 0x746c6974u;
        if (word == expected)
        {
            uint32 shifted = fields.Value() << 12;
            sint64 product = (sint64)(sint32)shifted * (sint32)0xb60b60b7;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + shifted;
            tilt = (uint32)((sint32)sum >> 8) - (uint32)((sint32)shifted >> 31);
            has_tilt = true;
            goto next_rec;
        }
        expected = 0x74736964u;
        if (word == expected)
        {
            distance = (uint16)fields.Value();
            has_distance = true;
            goto next_rec;
        }
        expected = 0x61746f72u;
        if (word == expected)
        {
            angle = (uint16)fields.Value();
            has_angle = true;
            goto next_rec;
        }
        expected = 0x65657073u;
        if (word == expected)
        {
            uint32 mode = fields.Value();
            expected = 0x74736166u;
            if (mode == expected)
                game_progress.camera_modes.transition_mode = 0;
            else
            {
                expected = 0x776f6c73u;
                if (mode == expected)
                    game_progress.camera_modes.transition_mode = 8;
            }
            goto next_rec;
        }
        expected = 0x6c6c6f63u;
        if (word == expected)
        {
            has_bounds = true;
            bounds = fields.Bounds();
        }
    next_rec:
        fields.Next();
    }
    uint32 result = game_progress.camera_modes.Select(21, frame);
    if (has_bounds)
    {
        for (uint32 index = 0; index < 3; ++index)
        {
            this->SetBoundsWord(index, bounds.words[index]);
        }
    }
    if (has_tilt)
    {
        this->tilt = (uint16)(tilt);
        this->target_tilt = (uint16)(tilt);
    }
    if (has_distance)
    {
        this->distance = (uint16)(distance);
        this->target_distance = (uint16)(distance);
    }
    if (has_angle)
        this->yaw = (uint16)(angle);
    return result;
}

uint32 OrbitCameraState::HandleEvent(uint32 event, const CameraEventPayload &data)
{
    FUNCTION_MARKER(0x8005153C, "SLUS_008.06");
    uint32 payload = data.value;
    switch (event)
    {
        case 0:
            this->Initialize();
            return 1;
        case 1:
            ApplyPose();
            return 1;
        case 4:
        {
            BuildPose(data.pose->position, data.pose->angles);
            return 1;
        }
        case 6:
            this->Reset();
            return 1;
        case 7:
            return game_progress.CameraTransitionActive();
        case 8:
        case 22:
            return 1;
        case 11:
            AdjustYaw((uint16)payload);
            return 1;
        case 12:
        case 13:
        {
            uint32 value = game_progress.camera_base_distance;
            this->target_distance = (uint16)(value);
            return 1;
        }
        case 17:
        {
            if ((game_progress.camera_modes.mode_flags & 1) != 0)
                return 1;
            uint32 mode = game_progress.camera_modes.transition_mode;
            this->target_distance = (uint16)(payload);
            if (mode == 0)
                this->distance = (uint16)(payload);
            return 1;
        }
        case 18:
        {
            if ((game_progress.camera_modes.mode_flags & 2) != 0)
                return 1;
            uint32 mode = game_progress.camera_modes.transition_mode;
            this->target_tilt = (uint16)(payload);
            if (mode == 0)
                this->tilt = (uint16)(payload);
            return 1;
        }
        case 19:
            this->yaw = (uint16)(payload & 0xfff);
            return 1;
        case 24:
            return payload == 19;
        default:
            return 0;
    }
}

struct CameraTargetRecord
{
    uint16 origin[3];
    uint16 origin_pad;
    uint16 endpoint[3];
    uint16 endpoint_pad;
    uint16 focus[3];
};

typedef char CameraTargetLayout[sizeof(CameraTargetRecord) == 22 && offsetof(CameraTargetRecord, endpoint) == 8 && offsetof(CameraTargetRecord, focus) == 16 ? 1 : -1];

void CameraTracking::CopyObjectPosition(const ObjectPose &pose, uint32 height)
{
    position[0] = (uint16)pose.pos.xyz.x;
    position[1] = (uint16)pose.pos.xyz.y;
    position[2] = (uint16)((uint16)pose.pos.xyz.z + height);
}

void CameraFrustum::ClearProjectionVectors()
{
    for (uint32 index = 0; index < 5; ++index)
    {
        proj_vectors[index].vx = 0;
        proj_vectors[index].vy = 0;
        proj_vectors[index].vz = 0;
        proj_vectors[index].pad = 0;
    }
}

uint32 CameraFrustum::BuildPlaneNormals()
{
    FUNCTION_MARKER(0x80012fa4, "SLUS_008.06");
    uint16 width = (uint16)scr_distance;
    SVECTOR corners[4] = {
        {-160, -120, (sint16)width, 0},
        {160,  -120, (sint16)width, 0},
        {-160, 120,  (sint16)width, 0},
        {160,  120,  (sint16)width, 0},
    };
    uint32 product = 240 * (uint32)(sint32)(sint16)width;
    proj_vectors[0].vx = (sint16)(0);
    proj_vectors[0].vy = (sint16)(0);
    proj_vectors[1].vy = (sint16)(0);
    proj_vectors[1].vz = (sint16)(9);
    proj_vectors[0].vz = (sint16)(0x1000);
    sint32 component = (sint32)product >> 12;
    sint32 mag = component < 0 ? -component : component;
    proj_vectors[1].vx = (sint16)((uint32)component);
    sint32 maximum = mag > 9 ? mag : 9;
    sint32 middle = mag > 9 ? 9 : mag;
    sint32 divisor = (30 * maximum + 12 * middle) / 8;
    if (divisor != 0)
    {
        sint32 x = proj_vectors[1].vx;
        uint32 normalized_x = (uint32)(x * 0x4000 / divisor);
        sint32 y = proj_vectors[1].vy;
        uint32 normalized_y = (uint32)(y * 0x4000 / divisor);
        sint32 z = proj_vectors[1].vz;
        uint32 normalized_z = (uint32)(z * 0x4000 / divisor);
        proj_vectors[1].vx = (sint16)(normalized_x);
        proj_vectors[1].vy = (sint16)(normalized_y);
        proj_vectors[1].vz = (sint16)(normalized_z);
    }
    uint32 result = 0;
    for (uint32 plane = 0; plane < 3; ++plane)
    {
        const SVECTOR &corner0 = corners[plane == 0 ? 1 : plane == 1 ? 0 : 3];
        const SVECTOR &corner1 = corners[plane == 0 ? 3 : plane == 1 ? 1 : 2];
        SVECTOR &output = proj_vectors[plane + 2];
        uint32 corner0_y_bits = plane == 1 ? (uint16)corner0.vy : (uint32)(sint32)corner0.vy;
        sint32 corner1_z = corner1.vz;
        sint32 corner0_y = (sint16)(corner0_y_bits & 0xffff);
        uint32 product_yz = (uint32)corner0_y * (uint32)corner1_z;
        uint32 corner0_z_bits = plane == 1 ? (uint16)corner0.vz : (uint32)(sint32)corner0.vz;
        sint32 corner0_z = (sint16)(corner0_z_bits & 0xffff);
        sint32 corner1_y = corner1.vy;
        uint32 product_zy = (uint32)corner0_z * (uint32)corner1_y;
        sint32 corner0_x = corner0.vx;
        uint32 product_xz = (uint32)corner0_x * (uint32)corner1_z;
        sint32 corner1_x = corner1.vx;
        uint32 product_zx = (uint32)corner0_z * (uint32)corner1_x;
        uint32 product_xy = (uint32)corner0_x * (uint32)corner1_y;
        uint32 x_bits = (uint32)((sint32)(product_yz - product_zy) >> 12);
        uint32 product_yx = (uint32)corner0_y * (uint32)corner1_x;
        sint32 absolute_x = (sint16)(x_bits & 0xffff);
        if (absolute_x < 0)
            absolute_x = -absolute_x;
        uint32 y_bits = 0 - (uint32)((sint32)(product_xz - product_zx) >> 12);
        sint32 absolute_y = (sint16)(y_bits & 0xffff);
        if (absolute_y < 0)
            absolute_y = -absolute_y;
        output.vx = (sint16)(x_bits);
        output.vy = (sint16)(y_bits);
        uint32 z_bits = (uint32)((sint32)(product_xy - product_yx) >> 12);
        sint32 absolute_z = (sint16)(z_bits & 0xffff);
        if (absolute_z < 0)
            absolute_z = -absolute_z;
        sint32 minimum = (sint16)absolute_x;
        middle = (sint16)absolute_y;
        maximum = (sint16)absolute_z;
        output.vz = (sint16)(z_bits);
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        if (middle > maximum)
        {
            sint32 temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        result = (uint32)(9 * minimum);
        divisor = (30 * maximum + 12 * middle + (sint32)result) / 8;
        if (divisor != 0)
        {
            sint32 x = output.vx;
            uint32 normalized_x = (uint32)(x * 0x4000 / divisor);
            sint32 y = output.vy;
            uint32 normalized_y = (uint32)(y * 0x4000 / divisor);
            sint32 z = output.vz;
            result = (uint32)(z * 0x4000 / divisor);
            output.vx = (sint16)(normalized_x);
            output.vy = (sint16)(normalized_y);
            output.vz = (sint16)(result);
        }
    }
    return result;
}

void CameraPlaneSet::LoadGte(uint32 first_register) const
{
    // the fifth control word also carries the high half after the normals
    uint32 words[5];
    memcpy(words, this, sizeof(words));
    for (uint32 i = 0; i < 5; ++i)
    {
        xport_gte_write_control(first_register + i, words[i]);
    }
}

void CameraFrustum::UpdateProjectionVectors(MATRIX &inverse, const sint16 (&position)[4])
{
    FUNCTION_MARKER(0x80014164, "SLUS_008.06");
    SVECTOR transformed;
    ApplyMatrixSV(&inverse, &proj_vectors[0], &transformed);
    memcpy(planes[0].normal[0], &transformed, sizeof(planes[0].normal[0]));
    ApplyMatrixSV(&inverse, &proj_vectors[1], &transformed);
    memcpy(planes[0].normal[1], &transformed, sizeof(planes[0].normal[1]));
    ApplyMatrixSV(&inverse, &proj_vectors[2], &transformed);
    memcpy(planes[0].normal[2], &transformed, sizeof(planes[0].normal[2]));
    ApplyMatrixSV(&inverse, &proj_vectors[3], &transformed);
    memcpy(planes[1].normal[0], &transformed, sizeof(planes[1].normal[0]));
    ApplyMatrixSV(&inverse, &proj_vectors[4], &transformed);
    memcpy(planes[1].normal[1], &transformed, sizeof(planes[1].normal[1]));
    for (uint32 plane = 0; plane < 2; ++plane)
    {
        uint32 xy = (uint16)position[0] | ((uint32)(uint16)position[1] << 16);
        uint32 z_pad = (uint16)position[2] | ((uint32)(uint16)position[3] << 16);
        VECTOR origin = RotatePackedVector(planes[plane].normal, xy, z_pad);
        planes[plane].origin[0] = (uint32)origin.vx;
        planes[plane].origin[1] = (uint32)origin.vy;
        planes[plane].origin[2] = (uint32)origin.vz;
    }
}

uint32 CameraFrustum::ContainsSphere(uint32 xy, uint32 z_radius) const
{
    FUNCTION_MARKER(0x8003A4B8, "SLUS_008.06");
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        planes[pass].LoadGte(0);
        xport_gte_write_data(0, xy);
        xport_gte_write_data(1, z_radius);
        xport_gte_execute(0x486012);
        uint32 x = xport_gte_read_data(25);
        uint32 y = xport_gte_read_data(26);
        uint32 z = xport_gte_read_data(27);
        if (pass == 0)
        {
            uint32 origin = planes[0].origin[0];
            x -= origin;
            uint32 radius = z_radius >> 16;
            uint32 lower = 0u - radius;
            if ((sint32)lower >= (sint32)x)
                return 0;
            uint32 upper = far_distance;
            upper += radius;
            if ((sint32)x >= (sint32)upper)
                return 0;
            origin = planes[0].origin[1];
            if ((sint32)lower >= (sint32)(y - origin))
                return 0;
            origin = planes[0].origin[2];
            if ((sint32)lower >= (sint32)(z - origin))
                return 0;
        }
        else
        {
            uint32 origin = planes[1].origin[0];
            uint32 radius = z_radius >> 16;
            uint32 lower = 0u - radius;
            if ((sint32)lower >= (sint32)(x - origin))
                return 0;
            origin = planes[1].origin[1];
            return (sint32)lower < (sint32)(y - origin) ? 1 : 0;
        }
    }
    return 0;
}

void CameraFrustum::SetFarDistance(uint32 value)
{
    FUNCTION_MARKER(0x8004d8b0, "SLUS_008.06");
    far_distance = value;
}

void CameraViewMatrices::BuildView()
{
    FUNCTION_MARKER(0x80030FF0, "SLUS_008.06");
    MATRIX rotation = {0};
    MATRIX basis = {0};
    uint16 origin[3];
    if ((game_progress.main_flags & 8) == 0)
    {
        if (game_progress.camera_modes.ViewMode() == 0)
        {
            MATRIX *source = ActiveRotation();
            TransposeMatrix(source, &rotation);
        }
        else
            SetIdentityRotation(rotation);
        RotateMatrixRowsZ(0u - (uint32)game_progress.camera_aim.angles.euler.z, rotation);
        RotateMatrixRowsY(0u - (uint32)game_progress.camera_aim.angles.euler.y, rotation);
        RotateMatrixRowsX(0u - (uint32)game_progress.camera_aim.angles.euler.x, rotation);
        origin[0] = (uint16)game_progress.camera_aim.position.xyz.x;
        origin[1] = (uint16)game_progress.camera_aim.position.xyz.y;
        origin[2] = (uint16)game_progress.camera_aim.position.xyz.z;
    }
    else
    {
        uint16 angles[4];
        game_progress.CopyCameraVector(origin);
        game_progress.CopyCameraVectorWithPadding(angles);
        SetIdentityRotation(rotation);
        RotateMatrixRowsZ(0u - (uint32)(sint16)angles[2], rotation);
        RotateMatrixRowsY(0u - (uint32)(sint16)angles[1], rotation);
        RotateMatrixRowsX(0u - (uint32)(sint16)angles[0], rotation);
        game_progress.SetCameraVector();
        game_progress.camera_aim.position.xyz.x = (sint16)(origin[0]);
        game_progress.camera_aim.position.xyz.y = (sint16)(origin[1]);
        game_progress.camera_aim.position.xyz.z = (sint16)(origin[2]);
    }
    uint32 xy = (uint16)(0u - origin[0]) | ((uint32)(uint16)(0u - origin[1]) << 16);
    uint32 z_pad = (uint16)(0u - origin[2]);
    basis.m[0][0] = 4096;
    basis.m[0][1] = 0;
    basis.m[0][2] = 0;
    basis.m[1][0] = 0;
    basis.m[1][1] = 0;
    basis.m[1][2] = -4096;
    basis.m[2][0] = 0;
    basis.m[2][1] = 4096;
    basis.m[2][2] = 0;
    MulMatrix0(&basis, &rotation, &projection);
    MulMatrix0(&basis, &rotation, &view);
    sint32 row_x = projection.m[0][0] * 512;
    sint32 row_y = projection.m[0][1] * 512;
    sint32 row_z = projection.m[0][2] * 512;
    projection.m[0][0] = (sint16)(row_x / 320);
    projection.m[0][1] = (sint16)(row_y / 320);
    projection.m[0][2] = (sint16)(row_z / 320);
    uint16 scale[4];
    game_progress.GetCameraScale(scale);
    sint32 element = projection.m[0][0];
    for (uint32 index = 0; index != 9; ++index)
    {
        sint32 row_scale = (sint16)scale[index / 3];
        uint32 product = (uint32)element * (uint32)row_scale;
        sint32 next = 0;
        if (index != 8)
            next = projection.m[(index + 1) / 3][(index + 1) % 3];
        projection.m[index / 3][index % 3] = (sint16)((sint32)product >> 12);
        element = next;
    }
    VECTOR translation = RotatePackedVector(projection.m, xy, z_pad);
    TransMatrix(&projection, &translation);
    translation = RotatePackedVector(view.m, xy, z_pad);
    TransMatrix(&view, &translation);
}

void CameraViewMatrices::UpdateProjection()
{
    FUNCTION_MARKER(0x8004D968, "SLUS_008.06");
    BuildView();
    SetMatrixScaleFlag(view, 0);
    InvertTransform(inverse, view);
    game_progress.frustum.UpdateProjectionVectors(inverse, game_progress.camera_aim.position.component);
}

MATRIX *CameraViewMatrices::PrimaryRotation()
{
    FUNCTION_MARKER(0x8004d9b0, "SLUS_008.06");
    return primary_rot;
}

void CameraViewMatrices::SetRotationScale(uint32 value)
{
    FUNCTION_MARKER(0x8004d9d0, "SLUS_008.06");
    rot_scale = (uint16)(value);
}

uint32 CameraViewMatrices::SurfaceActive() const
{
    FUNCTION_MARKER(0x8004d9e0, "SLUS_008.06");
    return surface_active != 0 ? 1 : 0;
}

MATRIX *CameraViewMatrices::ActiveRotation()
{
    FUNCTION_MARKER(0x8004D9F0, "SLUS_008.06");
    return active_rot;
}

uint32 CameraViewMatrices::ResetSurfaceRotation(const sint16 *vector)
{
    FUNCTION_MARKER(0x800509E0, "SLUS_008.06");
    MATRIX *saved = primary_rot;
    static const sint16 up[3] = {0, 0, 4096};
    surface_active = 0;
    uint32 angle = AngleBetweenDirections(up, vector);
    UpdateRotationScale((uint32)(sint32)(sint16)angle);
    InitializeCameraRotation(rots[1]);
    return SetIdentityRotation(*saved);
}

uint32 CameraViewMatrices::UpdateRotationScale(uint32 angle)
{
    FUNCTION_MARKER(0x80050A78, "SLUS_008.06");
    sint32 scale = (sint16)rot_scale;
    if (scale == 4096)
    {
        for (uint32 index = 0; index < 4; ++index)
        {
            rots[0][index] = rots[1][index];
        }
    }
    else
    {
        sint16 camera_angles[4];
        MatrixToEulerAngles(*active_rot, camera_angles, 0x15);
        CameraAnglesToRotation(camera_angles, rots[0]);
    }
    if ((sint32)(angle << 16) < 0)
        angle = 0u - angle;
    uint32 signed_angle = (uint32)(sint32)(sint16)angle;
    uint32 scaled = ((signed_angle << 4) - signed_angle) << 4;
    if ((sint32)scaled < 0)
        scaled += 4095;
    uint32 divisor = (uint32)((sint32)scaled >> 12) + 16;
    if (divisor == 0)
        divisor = 1;
    uint32 quotient = (uint32)((sint64)(sint32)signed_angle / (sint32)divisor);
    rot_factor = (uint16)(quotient);
    sint32 narrowed = (sint32)(sint16)quotient;
    uint32 result = narrowed == 0 ? 4096u : (uint32)((sint64)4096 / narrowed);
    rot_factor = (uint16)(result);
    result = rot_factor;
    rot_scale = (uint16)(result);
    return result;
}

uint32 GameProgress::SetCameraProjection(uint32 width)
{
    FUNCTION_MARKER(0x8001380c, "SLUS_008.06");
    SetGeomScreen((sint32)width);
    this->frustum.scr_distance = width;
    this->frustum.BuildPlaneNormals();
    return this->level_allocations.fog.UpdateDepthTable(this->level_bindings.Level());
}

uint32 GameProgress::ResetCameraState(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013d38, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 sum_x = 0;
    uint32 sum_y = 0;
    uint32 sum_z = 0;
    XASSERT(this->level_bindings.camera_bound);
    CameraAim empty_aim = {0};
    this->camera_aim = empty_aim;
    CameraFrustum empty_frustum = {0};
    this->frustum = empty_frustum;
    this->camera_tracking.Clear();
    this->camera_modes.transition_mode = 0;
    this->camera_modes.mode_flags = 0;
    this->camera_modes.hold_frames = 0;
    this->camera_zoom_idx = 0;
    this->camera_modes.active_mode = 0;
    this->movement_camera_yaw = 0;
    this->ClearCameraHistory();
    this->ClearCameraInputTimers();
    this->ClearCameraBaseParameters();
    this->ClearCameraClipBounds();
    this->ClearCameraShakeAndCycle();
    this->ClearCameraCoefficients();
    this->camera_modes.view_mode = 0;
    this->camera_matrices.surface_active = 0;
    this->camera_distance_target = 0;
    this->path_camera.reference = 0;
    this->camera_target_res = 0;
    this->camera_matrices.primary_rot = 0;
    this->camera_matrices.active_rot = 0;
    this->camera_secondary_reference = 0;
    this->ClearCameraPresets();
    this->ClearCameraParameters();
    this->camera_modes.ClearPreviousPosition();
    this->ClearCameraVectors();
    this->camera_matrices.ClearRotationParameters();
    CameraModes::Broadcast(6, 0, frame);
    uint32 index = 0;
    do
    {
        sint16 *point = this->camera_modes.shake_offsets[index];
        uint32 random = game_random.Next();
        uint32 x = (uint32)((sint32)random % 256) - 0x80;
        point[0] = (sint16)x;
        random = game_random.Next();
        uint32 y = (uint32)((sint32)random % 256) - 0x80;
        point[1] = (sint16)y;
        random = game_random.Next();
        uint32 z = (uint32)((sint32)random % 256) - 0x80;
        sum_z += (uint32)(sint32)(sint16)(z & 0xffff);
        x = (uint32)(sint32)point[0];
        point[2] = (sint16)z;
        y = (uint32)(sint32)point[1];
        sum_x += x;
        sum_y += y;
        ++index;
    } while (index < 0x0f);
    this->camera_modes.shake_offsets[15][0] = (sint16)(uint32(0) - sum_x);
    this->camera_modes.shake_offsets[15][1] = (sint16)(uint32(0) - sum_y);
    this->camera_modes.shake_offsets[15][2] = (sint16)(uint32(0) - sum_z);
    MATRIX *matrix = &this->camera_matrices.surface;
    this->camera_distance_presets[0] = 0x44c;
    this->camera_distance_presets[1] = 0x640;
    this->camera_distance_presets[2] = 0x8ca;
    this->camera_pitch_presets[0] = 0xfd2;
    this->camera_pitch_presets[1] = 0xf7d;
    this->camera_pitch_presets[2] = 0xf55;
    this->frustum.reset_parameter = 0x32;
    this->frustum.far_distance = 0x2fa8;
    MATRIX *other_matrix = &this->camera_matrices.initial;
    this->camera_matrices.active_rot = other_matrix;
    this->camera_matrices.primary_rot = matrix;
    this->camera_matrices.rot_scale = (uint16)(0x1000);
    this->camera_matrices.rot_factor = (uint16)(0x1000);
    SetIdentityRotation(*matrix);
    other_matrix = this->camera_matrices.active_rot;
    SetIdentityRotation(*other_matrix);
    InitializeCameraRotation(this->camera_matrices.rots[0]);
    InitializeCameraRotation(this->camera_matrices.rots[1]);
    this->camera_modes.transition_mode = 0x10;
    this->camera_parameters[0] = 0x200;
    this->camera_parameters[1] = 0x1000;
    uint32 first_limit = (uint16)this->camera_distance_presets[1];
    uint32 second_limit = (uint16)this->camera_pitch_presets[1];
    this->camera_zoom_idx = 1;
    this->camera_base_distance = (uint16)(first_limit);
    this->camera_base_pitch = (uint16)(second_limit);
    this->camera_aim.saved_angles.euler.x = (sint16)(second_limit);
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        this->camera_aim.target_angles.component[axis] = this->camera_aim.saved_angles.component[axis];
    }
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        this->camera_aim.angles.component[axis] = this->camera_aim.saved_angles.component[axis];
    }
    this->camera_modes.view_mode = 0;
    this->camera_parameters[8] = 0x0bb8;
    this->camera_coefficients[2] = (uint16)(0x1000);
    this->camera_coefficients[1] = (uint16)(0x1000);
    this->camera_coefficients[0] = (uint16)(0x1000);
    SetCameraProjection(0x140);
    this->camera_tracking.subject = &player_lifecycle.default_slot;
    this->UpdateTrackedCameraPosition(1, frame);
    this->camera_modes.Change(0x10, 0, frame);
    uint32 enabled = this->HasSavedPosition();
    if (enabled != 0)
    {
        uint32 scale = (uint32)(sint32)(sint16)this->level_bindings.Level().start_heading;
        SetCameraYaw(scale, frame);
    }
    uint32 state = this->camera_modes.active_mode;
    CameraHandler target = CameraModes::HandlerFor(state);
    if (target != 0)
    {
        CameraModes::Invoke(target, 0x10, 0, frame);
    }
    this->camera_modes.view_mode = 1;
    this->camera_modes.effect_timer = 0x64;
    return 0x64;
}

uint32 GameProgress::SetCameraParameter(uint32 index, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800140e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 slot = index & 0x3fffffff;
    if (slot < 12)
        camera_parameters[slot] = value;
    else if (slot < 21)
        camera_distance_presets[slot - 12] = value;
    else if (slot < 30)
        camera_pitch_presets[slot - 21] = value;
    else if (slot == 30)
        camera_script_tail = value;
    else
        abort();
    ApplyZoomPreset();
    uint32 state = camera_modes.active_mode;
    CameraHandler target = CameraModes::HandlerFor(state);
    if (target == 0)
        return 0;
    return CameraModes::Invoke(target, 0x0d, index, frame);
}

uint32 GameProgress::ApplyCameraTarget(uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800142f4, "SLUS_008.06");
    uint32 source = this->camera_target_res;
    uint32 frame = guest_stack - 0x28;
    if (source == 0)
        return 0;
    const CameraTargetRecord &target = ScriptCommand<CameraTargetRecord>(source);
    if ((flags & 1) != 0 && (this->camera_modes.mode_flags & 1) == 0)
    {
        uint16 difference[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 origin_coord = target.origin[axis];
            uint32 focus_coord = target.focus[axis];
            difference[axis] = (uint16)(origin_coord - focus_coord);
        }
        uint32 distance = FixedVectorLength(difference[0], difference[1], difference[2]);
        uint32 upper = this->camera_parameters[1];
        if ((sint32)upper < (sint32)distance)
            distance = upper;
        else
        {
            uint32 lower = this->camera_parameters[0];
            if ((sint32)distance < (sint32)lower)
                distance = lower;
        }
        this->camera_base_distance = (uint16)(distance);
        CameraModes::Broadcast(0x11, distance, frame);
    }
    if ((flags & 2) != 0 && (this->camera_modes.mode_flags & 2) == 0)
    {
        uint32 angle = (uint32)(sint16)target.endpoint[0];
        angle &= 0xfff;
        this->camera_base_pitch = (uint16)(angle);
        CameraModes::Broadcast(0x12, angle, frame);
    }
    if ((flags & 4) != 0)
    {
        uint32 value = (uint32)(sint16)target.endpoint[2];
        return SetCameraYaw(value, frame);
    }
    return 0;
}

void GameProgress::SetCameraTargetResource(uint32 source)
{
    FUNCTION_MARKER(0x80014450, "SLUS_008.06");
    this->camera_target_res = source;
}

uint32 GameProgress::UpdateTrackedCameraPosition(uint32 reset, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800145d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_tracking.prev_pos[axis] = camera_tracking.position[axis];
    }
    ObjectSlot &object_recipient = ObjectSlot::Checked(camera_tracking.subject);
    ObjectEventHandler target = object_recipient.state.render.event_handler;
    uint32 accepted = 0;
    if (!target.Empty())
    {
        // retain the event payload bits across the level module boundary
        accepted = target.Invoke(&object_recipient, &game_progress, 0x7ed, 0x80096b38, frame);
    }
    if (accepted == 0)
        camera_tracking.CopyObjectPosition(ObjectSlot::Checked(camera_tracking.subject).state.render.pose, 0);
    camera_tracking.moved = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint16 current = camera_tracking.position[axis];
        if (reset != 0)
            camera_tracking.prev_pos[axis] = current;
        sint32 delta = (sint16)(current - camera_tracking.prev_pos[axis]);
        if (delta <= -3 || delta >= 3)
            camera_tracking.moved = 1;
    }
    return 1;
}

uint32 GameProgress::ApplyZoomPreset()
{
    FUNCTION_MARKER(0x80014900, "SLUS_008.06");
    uint32 flags = camera_modes.mode_flags;
    if ((flags & 1) == 0)
    {
        uint32 index = camera_zoom_idx;
        uint32 value = (uint16)camera_distance_presets[(index & 0x3fffffff) < 9 ? (index & 0x3fffffff) : 1];
        camera_base_distance = (uint16)(value);
    }
    if ((flags & 2) == 0)
    {
        uint32 index = camera_zoom_idx;
        uint32 value = (uint16)camera_pitch_presets[(index & 0x3fffffff) < 9 ? (index & 0x3fffffff) : 1];
        camera_base_pitch = (uint16)(value);
        return value;
    }
    return flags & 2;
}

uint32 GameProgress::InputCameraHeading() const
{
    FUNCTION_MARKER(0x80014F00, "SLUS_008.06");
    uint32 flags = main_flags;
    if ((flags & 8) != 0)
        return (uint32)(sint16)camera_vectors[1][2];
    return (uint32)camera_aim.saved_angles.euler.z;
}

uint32 GameProgress::CalculateCameraBoundsCorrection(const uint16 *position, uint16 *delta) const
{
    FUNCTION_MARKER(0x80014f38, "SLUS_008.06");
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 flags = this->camera_control_flags;
    if ((flags & 0x200) == 0)
        return 0;
    sint32 lower_x = (sint16)this->camera_clip_bounds[0];
    uint16 clipped[3];
    clipped[0] = (uint16)position[0];
    clipped[1] = (uint16)position[1];
    clipped[2] = (uint16)position[2];
    sint32 signed_x = (sint16)clipped[0];
    uint32 sel_x = this->camera_clip_bounds[0];
    uint32 x_bits = clipped[0];
    if (lower_x < signed_x)
        sel_x = x_bits;
    sint32 upper_x = (sint16)this->camera_clip_bounds[3];
    uint32 clamped_x = (uint32)upper_x;
    if ((sint16)(sel_x & 0xffff) < upper_x)
        clamped_x = sel_x;
    uint32 sel_y = this->camera_clip_bounds[1];
    uint32 y_bits = clipped[1];
    sint32 lower_y = (sint16)this->camera_clip_bounds[1];
    clipped[0] = (uint16)clamped_x;
    if (lower_y < (sint16)(y_bits & 0xffff))
        sel_y = y_bits;
    sint32 upper_y = (sint16)this->camera_clip_bounds[4];
    uint32 clamped_y = (uint32)upper_y;
    if ((sint16)(sel_y & 0xffff) < upper_y)
        clamped_y = sel_y;
    uint32 sel_z = this->camera_clip_bounds[2];
    uint32 z_bits = clipped[2];
    sint32 lower_z = (sint16)this->camera_clip_bounds[2];
    clipped[1] = (uint16)clamped_y;
    if (lower_z < (sint16)(z_bits & 0xffff))
        sel_z = z_bits;
    sint32 upper_z = (sint16)this->camera_clip_bounds[5];
    uint32 clamped_z = (uint32)upper_z;
    if ((sint16)(sel_z & 0xffff) < upper_z)
        clamped_z = sel_z;
    clipped[2] = (uint16)clamped_z;
    uint32 pos_x = position[0];
    delta[0] = (uint16)(clamped_x - pos_x);
    uint32 local_y = clipped[1];
    uint32 pos_y = position[1];
    delta[1] = (uint16)(local_y - pos_y);
    uint32 local_z = clipped[2];
    uint32 pos_z = position[2];
    uint32 result = local_z - pos_z;
    delta[2] = (uint16)result;
    return result;
}

void GameProgress::UpdateCameraMatrices(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026E80, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->camera_stage = 1;
    camera_modes.UpdateFrame(frame);
    camera_matrices.UpdateProjection();
    this->camera_stage = 1;
}

void GameProgress::SetCameraGate(uint32 mode)
{
    FUNCTION_MARKER(0x8004d8a0, "SLUS_008.06");
    this->camera_gate = (uint16)(mode);
}

uint32 GameProgress::InitializeLevelCamera(const LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004d8b8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ResetCameraState(frame);
    frustum.BuildPlaneNormals();
    uint32 value = level.start_position[2];
    this->camera_matrices.rot_parameter = (uint16)(value);
    value = level.start_position[2];
    this->camera_matrices.rot_setting = (uint16)(value);
    return value;
}

void GameProgress::GetCameraScale(uint16 *scale) const
{
    FUNCTION_MARKER(0x8004D908, "SLUS_008.06");
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        scale[axis] = this->camera_coefficients[axis];
    }
}

void GameProgress::SetCameraScale(const uint16 *scale)
{
    FUNCTION_MARKER(0x8004D938, "SLUS_008.06");
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        this->camera_coefficients[axis] = scale[axis];
    }
}

void GameProgress::CopyCameraVector(uint16 *destination) const
{
    FUNCTION_MARKER(0x8004DA00, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        destination[axis] = this->camera_vectors[0][axis];
    }
}

void GameProgress::CopyCameraVectorWithPadding(uint16 *destination) const
{
    FUNCTION_MARKER(0x8004DA30, "SLUS_008.06");
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        destination[axis] = this->camera_vectors[1][axis];
    }
}

uint32 GameProgress::SetCameraVector()
{
    FUNCTION_MARKER(0x8004DA68, "SLUS_008.06");
    this->camera_vectors[2][0] = (uint16)((uint16)game_progress.camera_aim.position.xyz.x);
    this->camera_vectors[2][1] = (uint16)((uint16)game_progress.camera_aim.position.xyz.y);
    uint32 z = (uint16)game_progress.camera_aim.position.xyz.z;
    this->camera_vectors[2][2] = (uint16)(z);
    return z;
}

uint32 GameProgress::MovementCameraYaw() const
{
    FUNCTION_MARKER(0x8004db1c, "SLUS_008.06");
    return this->movement_camera_yaw;
}

uint32 GameProgress::SetCameraTrackingPreference(uint32 enabled, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004df00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    this->camera_tracking_preference = enabled;
    return CameraModes::Broadcast(0x1a, enabled, frame);
}

uint32 GameProgress::CameraTrackingEnabled(void)
{
    FUNCTION_MARKER(0x8004df3c, "SLUS_008.06");
    return this->camera_tracking_preference != 0 ? 1 : 0;
}

uint32 GameProgress::SetCameraBypass(uint32 enabled, uint32 preserved_result)
{
    FUNCTION_MARKER(0x8004df4c, "SLUS_008.06");
    this->camera_bypass = enabled;
    return preserved_result;
}

uint32 GameProgress::AlignCameraToSurface(const sint16 *direction, const sint16 *reference)
{
    FUNCTION_MARKER(0x800500c0, "SLUS_008.06");
    sint16 camera_angles[4];
    MATRIX &matrix = *camera_matrices.primary_rot;
    ObjectSlot *view = game_progress.level_bindings.player;
    uint32 mode = this->camera_modes.view_mode;
    uint32 camera_angle = (uint16)game_progress.camera_aim.saved_angles.euler.z;
    if (mode == 0)
    {
        uint32 angle = AngleBetweenDirections(direction, reference);
        angle = (uint32)((sint32)(angle << 16) >> 16);
        this->camera_matrices.UpdateRotationScale(angle);
        sint16 rot_axis[3];
        uint32 dir_coord = (uint32)direction[1];
        uint32 reference_coord = (uint32)reference[2];
        uint32 product = dir_coord * reference_coord;
        dir_coord = (uint32)direction[2];
        reference_coord = (uint32)reference[1];
        uint32 difference = product - dir_coord * reference_coord;
        rot_axis[0] = (sint16)(0 - (uint32)((sint32)difference >> 12));
        dir_coord = (uint32)direction[0];
        reference_coord = (uint32)reference[2];
        product = dir_coord * reference_coord;
        dir_coord = (uint32)direction[2];
        reference_coord = (uint32)reference[0];
        difference = product - dir_coord * reference_coord;
        rot_axis[1] = (sint16)((uint32)((sint32)difference >> 12));
        dir_coord = (uint32)direction[0];
        reference_coord = (uint32)reference[1];
        product = dir_coord * reference_coord;
        dir_coord = (uint32)direction[1];
        reference_coord = (uint32)reference[0];
        difference = product - dir_coord * reference_coord;
        rot_axis[2] = (sint16)(0 - (uint32)((sint32)difference >> 12));
        RotateMatrixAboutAxis(rot_axis, matrix, angle);
        uint32 projected[2][3];
        uint32 column_x = (uint32)matrix.m[0][0];
        uint32 column_y = (uint32)matrix.m[1][0];
        uint32 column_z = (uint32)matrix.m[2][0];
        uint32 dir_x = (uint32)direction[0];
        uint32 dot = column_x * dir_x;
        dir_coord = (uint32)direction[1];
        dot += column_y * dir_coord;
        dir_coord = (uint32)direction[2];
        dot += column_z * dir_coord;
        dot = (uint32)((sint32)dot >> 12);
        product = dot * dir_x;
        uint32 x = column_x - (uint32)((sint32)product >> 12);
        projected[0][0] = x;
        dir_coord = (uint32)direction[1];
        product = dot * dir_coord;
        uint32 y = column_y - (uint32)((sint32)product >> 12);
        projected[0][1] = y;
        dir_coord = (uint32)direction[2];
        product = dot * dir_coord;
        uint32 z = column_z - (uint32)((sint32)product >> 12);
        projected[0][2] = z;
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            uint32 *local = projected[0];
            if (pass == 1)
            {
                dir_coord = (uint32)direction[1];
                uint32 proj_z = projected[0][2];
                product = dir_coord * proj_z;
                uint32 proj_y = projected[0][1];
                dir_coord = (uint32)direction[2];
                difference = product - dir_coord * proj_y;
                x = (uint32)((sint32)(difference << 4) >> 16);
                projected[1][0] = x;
                dir_coord = (uint32)direction[0];
                product = dir_coord * proj_z;
                uint32 proj_x = projected[0][0];
                dir_coord = (uint32)direction[2];
                difference = product - dir_coord * proj_x;
                y = 0 - (uint32)((sint32)difference >> 12);
                y = (uint32)((sint32)(y << 16) >> 16);
                projected[1][1] = y;
                dir_coord = (uint32)direction[0];
                product = dir_coord * proj_y;
                dir_coord = (uint32)direction[1];
                difference = product - dir_coord * proj_x;
                z = (uint32)((sint32)(difference << 4) >> 16);
                projected[1][2] = z;
                local = projected[1];
            }
            uint32 absolute_x = (sint32)x < 0 ? 0 - x : x;
            uint32 absolute_y = (sint32)y < 0 ? 0 - y : y;
            uint32 absolute_z = (sint32)z < 0 ? 0 - z : z;
            sint32 minimum = (sint16)absolute_x;
            sint32 middle = (sint16)absolute_y;
            sint32 maximum = (sint16)absolute_z;
            if (minimum > middle)
            {
                sint32 temporary = minimum;
                minimum = middle;
                middle = temporary;
            }
            if (middle > maximum)
            {
                sint32 temporary = middle;
                middle = maximum;
                maximum = temporary;
            }
            if (minimum > middle)
            {
                sint32 temporary = minimum;
                minimum = middle;
                middle = temporary;
            }
            sint32 length = (30 * maximum + 12 * middle + 9 * minimum) / 8;
            if (length != 0)
            {
                uint32 numerator = local[0] << 14;
                uint32 normalized_x = (uint32)((sint64)(sint32)numerator / length);
                numerator = local[1] << 14;
                uint32 normalized_y = (uint32)((sint64)(sint32)numerator / length);
                numerator = local[2] << 14;
                uint32 normalized_z = (uint32)((sint64)(sint32)numerator / length);
                local[0] = (uint32)(sint32)(sint16)normalized_x;
                local[1] = (uint32)(sint32)(sint16)normalized_y;
                local[2] = (uint32)(sint32)(sint16)normalized_z;
            }
        }
        uint32 component = (uint16)projected[0][0];
        matrix.m[0][0] = (sint16)component;
        component = (uint16)projected[1][0];
        matrix.m[0][1] = (sint16)component;
        component = (uint16)direction[0];
        matrix.m[0][2] = (sint16)component;
        component = (uint16)projected[0][1];
        matrix.m[1][0] = (sint16)component;
        component = (uint16)projected[1][1];
        matrix.m[1][1] = (sint16)component;
        component = (uint16)direction[1];
        matrix.m[1][2] = (sint16)component;
        component = (uint16)projected[0][2];
        matrix.m[2][0] = (sint16)component;
        component = (uint16)projected[1][2];
        matrix.m[2][1] = (sint16)component;
        component = (uint16)direction[2];
        matrix.m[2][2] = (sint16)component;
        MatrixToEulerAngles(matrix, camera_angles, 0x15);
        CameraAnglesToRotation(camera_angles, this->camera_matrices.rots[1]);
        BuildRotationMatrix((uint16)camera_angles[0], (uint16)camera_angles[1], (uint16)camera_angles[2], matrix);
        this->camera_matrices.surface_active = 1;
        return 1;
    }
    uint32 dir_y = (uint32)direction[1];
    uint32 dir_x = (uint32)direction[0];
    uint32 angle = AngleFromXY(dir_y, dir_x) + 0x400;
    uint32 signed_camera_angle = (uint32)((sint32)(camera_angle << 16) >> 16);
    uint32 signed_angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 difference = AngleDifference(signed_camera_angle, signed_angle);
    sint32 turn = (sint16)difference;
    if (turn != 0 && (this->follow_camera.motion_flags & 0x800) == 0)
    {
        this->CancelCameraSearch();
        uint32 flags = this->follow_camera.tracking_input.flags & 0xffffff3f;
        this->follow_camera.tracking_input.flags = (uint32)(flags);
        this->follow_camera.tracking_input.flags = (uint32)(flags | (turn > 0 ? 0x40 : 0x80));
        this->follow_camera.tracking_input.turn_duration = (uint32)(0x20);
        this->follow_camera.tracking_input.turn_angle = (uint32)(signed_angle - 0x400);
    }
    sint32 horizontal = direction[0];
    if (horizontal < 0)
        horizontal = -horizontal;
    bool vertical = horizontal < 5;
    if (vertical)
    {
        horizontal = direction[1];
        if (horizontal < 0)
            horizontal = -horizontal;
        vertical = horizontal < 5;
    }
    if (vertical)
    {
        if (direction[2] >= 0)
        {
            SetIdentityRotation(matrix);
            uint32 heading = (uint16)game_progress.camera_aim.saved_angles.euler.z;
            ObjectSlot::Checked(view).state.render.pose.angles.euler.z = (sint16)(heading - 0x400);
        }
        else
        {
            matrix.m[0][0] = (sint16)0x1000;
            matrix.m[0][1] = (sint16)0;
            matrix.m[0][2] = (sint16)0;
            matrix.m[1][0] = (sint16)0;
            matrix.m[1][1] = (sint16)0xfffff000;
            matrix.m[1][2] = (sint16)0;
            matrix.m[2][0] = (sint16)0;
            matrix.m[2][1] = (sint16)0;
            matrix.m[2][2] = (sint16)0xfffff000;
        }
        MatrixToEulerAngles(matrix, camera_angles, 0x15);
        CameraAnglesToRotation(camera_angles, this->camera_matrices.rots[1]);
        BuildRotationMatrix((uint16)camera_angles[0], (uint16)camera_angles[1], (uint16)camera_angles[2], matrix);
        MATRIX *result = camera_matrices.primary_rot;
        this->camera_matrices.surface_active = 0;
        camera_matrices.active_rot = result;
        return result == &camera_matrices.surface ? CameraViewMatrices::surface_token : CameraViewMatrices::initial_token;
    }
    sint16 tangent[3];
    sint16 binormal[3];
    dir_y = 0 - (uint32)direction[1];
    tangent[0] = (sint16)dir_y;
    dir_x = (uint32)direction[0];
    tangent[2] = (sint16)0;
    tangent[1] = (sint16)dir_x;
    uint32 dir_z = (uint32)direction[2];
    uint32 product = 0 - dir_z * dir_x;
    binormal[0] = (sint16)((uint32)((sint32)product >> 12));
    dir_z = (uint32)direction[2];
    uint32 signed_y = (uint32)((sint32)(dir_y << 16) >> 16);
    product = 0 - dir_z * signed_y;
    binormal[1] = (sint16)(0 - (uint32)((sint32)product >> 12));
    uint32 dir_coord = (uint32)direction[0];
    product = dir_coord * dir_x;
    dir_coord = (uint32)direction[1];
    difference = product - dir_coord * signed_y;
    binormal[2] = (sint16)((uint32)((sint32)difference >> 12));
    matrix.m[0][0] = (sint16)dir_y;
    uint32 component = (uint16)binormal[0];
    matrix.m[0][1] = (sint16)component;
    component = (uint16)direction[0];
    matrix.m[0][2] = (sint16)component;
    component = (uint16)tangent[1];
    matrix.m[1][0] = (sint16)component;
    component = (uint16)binormal[1];
    matrix.m[1][1] = (sint16)component;
    component = (uint16)direction[1];
    matrix.m[1][2] = (sint16)component;
    component = (uint16)tangent[2];
    matrix.m[2][0] = (sint16)component;
    component = (uint16)binormal[2];
    matrix.m[2][1] = (sint16)component;
    component = (uint16)direction[2];
    matrix.m[2][2] = (sint16)component;
    MatrixToEulerAngles(matrix, camera_angles, 0x15);
    CameraAnglesToRotation(camera_angles, this->camera_matrices.rots[1]);
    BuildRotationMatrix((uint16)camera_angles[0], (uint16)camera_angles[1], (uint16)camera_angles[2], matrix);
    MATRIX *cur_matrix = camera_matrices.primary_rot;
    this->camera_matrices.surface_active = 1;
    camera_matrices.active_rot = cur_matrix;
    return 1;
}

uint32 GameProgress::CancelCameraSearch(void)
{
    FUNCTION_MARKER(0x800524e4, "SLUS_008.06");
    uint32 flags = this->follow_camera.motion_flags;
    this->follow_camera.search.count = 0;
    this->follow_camera.motion_speed = (uint32)(0);
    uint32 result = flags & 0xffffca1f;
    this->follow_camera.motion_flags = result;
    return result;
}

void GameProgress::ResetCameraTransition(void)
{
    FUNCTION_MARKER(0x80055580, "SLUS_008.06");
    this->camera_target_yaw = 0;
    this->camera_target_pitch = 0;
    this->camera_cur_yaw = 0;
    this->camera_cur_pitch = 0;
    this->camera_cur_distance = 0;
    this->camera_radius_max = 0;
    this->camera_radius_min = 0;
    this->camera_height_max = 0;
    this->camera_height_min = 0;
    this->camera_ox = 0;
    this->camera_oy = 0;
    this->camera_oz = 0;
    this->camera_endpoint_x = 0;
    this->camera_endpoint_y = 0;
    this->camera_endpoint_z = 0;
    this->camera_reverse = 0;
}

uint32 GameProgress::InitializeCameraTransition(void)
{
    FUNCTION_MARKER(0x800555AC, "SLUS_008.06");
    uint32 source = this->camera_target_res;
    if (source != 0)
    {
        const CameraTargetRecord &target = ScriptCommand<CameraTargetRecord>(source);
        camera_ox = target.origin[0];
        camera_oy = target.origin[1];
        camera_oz = target.origin[2];
        camera_endpoint_x = target.endpoint[0];
        camera_endpoint_y = target.endpoint[1];
        camera_endpoint_z = target.endpoint[2];
        sint16 oz = (sint16)target.origin[2];
        sint16 focus_z = (sint16)target.focus[2];
        camera_height_min = (uint16)(oz < focus_z ? oz : focus_z);
        camera_height_max = (uint16)(oz > focus_z ? oz : focus_z);
    }
    uint32 target_yaw = this->camera_target_yaw;
    uint32 target_pitch = this->camera_target_pitch;
    uint32 distance = this->camera_distance_target;
    this->camera_cur_yaw = (uint16)(target_yaw);
    this->camera_cur_pitch = (uint16)(target_pitch);
    this->camera_cur_distance = distance;
    return target_yaw;
}

uint32 GameProgress::ComputeCameraPosition(uint16 *output, const uint16 *position)
{
    FUNCTION_MARKER(0x80055674, "SLUS_008.06");
    uint32 pitch = 0u - (uint32)(sint16)this->camera_cur_pitch;
    uint32 flags = this->camera_modes.mode_flags;
    if ((flags & 1) != 0)
    {
        output[0] = this->camera_ox;
        output[1] = this->camera_oy;
        output[2] = this->camera_oz;
        return 1;
    }
    uint32 yaw = this->camera_cur_yaw;
    sint32 reverse = (sint16)this->camera_reverse;
    if (reverse == 1)
        yaw = 0u - (uint32)(sint32)(sint16)yaw;
    uint16 difference[3];
    uint32 coord = position[0];
    uint32 origin = this->camera_ox;
    difference[0] = (uint16)(coord - origin);
    coord = position[1];
    origin = this->camera_oy;
    difference[2] = 0;
    difference[1] = (uint16)(coord - origin);
    uint32 length = (uint32)(sint32)(sint16)FixedPlanarLength(difference);
    uint32 requested = length - (uint32)(sint32)(sint16)yaw;
    uint32 lower = (uint32)(sint16)this->camera_radius_min;
    if ((sint32)lower < (sint32)requested)
        lower = requested;
    uint32 limited = (uint32)(sint16)this->camera_radius_max;
    if ((sint32)lower < (sint32)limited)
        limited = lower;
    uint32 adjustment = limited - length;
    if ((sint32)adjustment < 0)
        adjustment = 0u - adjustment;
    uint32 signed_pitch = (uint32)(sint32)(sint16)pitch;
    uint32 sine = FixedSine(signed_pitch);
    uint32 cosine = FixedCosine(signed_pitch);
    uint32 product = (uint32)(sint32)(sint16)adjustment * sine;
    uint32 height;
    if (cosine == 0)
        height = (sint32)product < 0 ? 1u : 0xffffffff;
    else if (product == 0x80000000 && cosine == 0xffffffff)
        height = 0x80000000;
    else
        height = (uint32)((sint32)product / (sint32)cosine);
    uint32 lower_z = (uint32)(sint16)this->camera_height_min;
    uint32 target_z = position[2];
    uint32 candidate = target_z + height;
    if ((sint32)lower_z < (sint16)candidate)
        lower_z = candidate;
    uint32 final_z = (uint32)(sint16)this->camera_height_max;
    if ((sint16)lower_z < (sint32)final_z)
        final_z = lower_z;
    uint32 ratio = 0;
    if (length != 0)
        ratio = (uint32)((sint32)(limited << 12) / (sint32)length);
    uint32 delta_x = (uint32)(sint16)difference[0];
    uint32 product_x = ratio * delta_x;
    uint32 delta_y = (uint32)(sint16)difference[1];
    uint32 product_y = ratio * delta_y;
    uint32 delta_z = (uint32)(sint16)difference[2];
    uint32 product_z = ratio * delta_z;
    uint32 base_x = this->camera_ox;
    uint32 proj_x = (uint32)((sint32)product_x >> 12);
    uint32 result_x = base_x + proj_x;
    output[0] = (uint16)result_x;
    uint32 base_y = this->camera_oy;
    uint32 proj_y = (uint16)((sint32)product_y >> 12);
    output[2] = (uint16)final_z;
    uint32 result = base_y + proj_y;
    output[1] = (uint16)result;
    return result;
}

uint32 GameProgress::ComputeCameraRotation(uint16 *output, const uint16 *state, const uint16 *position)
{
    FUNCTION_MARKER(0x800558B4, "SLUS_008.06");
    ComputeDirectionAndDistance(output, position, state);
    uint32 angle = output[0];
    uint32 offset = (uint16)this->camera_cur_distance;
    output[0] = (uint16)(angle + offset);
    uint32 flags = this->camera_modes.mode_flags;
    if ((flags & 2) != 0)
    {
        angle = this->camera_endpoint_x;
        output[0] = (uint16)angle;
    }
    flags = this->camera_modes.mode_flags;
    uint32 result = flags & 4;
    if (result != 0)
    {
        result = this->camera_endpoint_z;
        output[2] = (uint16)result;
    }
    return result;
}

uint32 GameProgress::UpdateCameraPoseDirection(uint16 *state, uint16 *rotation, const uint16 *position)
{
    FUNCTION_MARKER(0x80055940, "SLUS_008.06");
    this->ComputeCameraPosition(state, position);
    return this->ComputeCameraRotation(rotation, state, position);
}

uint32 GameProgress::UpdateCameraTransitionPose(CameraPose &pose, const uint16 *position)
{
    FUNCTION_MARKER(0x80055990, "SLUS_008.06");
    pose.pivot[0] = position[0];
    pose.pivot[1] = position[1];
    pose.pivot[2] = (uint16)(position[2] + 0x100);
    UpdateCameraPoseDirection(pose.position, pose.angles, pose.pivot);
    uint16 difference_vector[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference_vector[axis] = (uint16)(pose.pivot[axis] - pose.position[axis]);
    }
    uint32 distance = FixedVectorLength(difference_vector[0], difference_vector[1], difference_vector[2]);
    pose.distance = distance;
    return distance;
}

uint32 GameProgress::AdvanceCameraTransition()
{
    FUNCTION_MARKER(0x80055A24, "SLUS_008.06");
    uint32 mode = this->camera_modes.transition_mode;
    if ((sint32)mode < 0)
        mode = 0u - mode;
    sint32 divisor = (sint16)mode;
    if (divisor == 0)
    {
        uint32 distance = this->camera_distance_target;
        this->camera_cur_distance = distance;
        return distance;
    }
    sint32 angle_limit = 1800 / divisor;
    uint32 cur_yaw = this->camera_cur_yaw;
    uint32 cur_pitch = this->camera_cur_pitch;
    uint32 target_pitch = this->camera_target_pitch;
    uint32 distance = this->camera_cur_distance;
    uint32 distance_target = this->camera_distance_target;
    uint32 pitch_delta = cur_pitch - target_pitch;
    uint32 distance_delta = distance - distance_target;
    sint32 distance_limit = 300 / divisor;
    uint32 target_yaw = this->camera_target_yaw;
    sint32 yaw_delta = (sint16)(cur_yaw - target_yaw);
    sint32 yaw_step = -angle_limit;
    if (yaw_step < yaw_delta)
        yaw_step = yaw_delta;
    if (yaw_step < angle_limit)
        angle_limit = yaw_step;
    sint32 pitch_step = -distance_limit;
    if (pitch_step < (sint16)pitch_delta)
        pitch_step = (sint16)pitch_delta;
    sint32 clamped_pitch_step = distance_limit;
    if (pitch_step < clamped_pitch_step)
        clamped_pitch_step = pitch_step;
    sint32 distance_step = -distance_limit;
    if (distance_step < (sint32)distance_delta)
        distance_step = (sint32)distance_delta;
    if (distance_step < distance_limit)
        distance_limit = distance_step;
    this->camera_cur_yaw = (uint16)(cur_yaw - (uint32)angle_limit);
    this->camera_cur_pitch = (uint16)(cur_pitch - (uint32)clamped_pitch_step);
    uint32 result = distance - (uint32)(sint32)(sint16)distance_limit;
    this->camera_cur_distance = result;
    return result;
}

uint32 GameProgress::ApplyCameraTransition()
{
    FUNCTION_MARKER(0x80055B40, "SLUS_008.06");
    uint16 position[3] = {camera_tracking.position[0], camera_tracking.position[1], (uint16)(camera_tracking.position[2] - 0x100)};
    CameraPose pose;
    UpdateCameraTransitionPose(pose, position);
    game_progress.ApplyCameraPose(pose);
    return this->AdvanceCameraTransition();
}

uint32 GameProgress::HasCameraTransition(void)
{
    FUNCTION_MARKER(0x80055BAC, "SLUS_008.06");
    return this->camera_modes.transition_mode != 0;
}

uint32 GameProgress::ConfigureCameraTransition(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055bbc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 inverse = 0;
    uint32 minimum = 0xffffffff;
    uint32 maximum = 0xffffffff;
    uint32 distance = this->camera_base_distance;
    uint32 tilt = this->camera_base_pitch;
    this->camera_distance_target = 0;
    this->camera_target_yaw = (uint16)(distance);
    this->camera_target_pitch = (uint16)(tilt);
    uint32 path = 0;
    if (fields.HasField())
    {
        uint32 maximum_key = 0x7278616du;
        uint32 path_key = 0x74617369u;
        uint32 inverse_key = 0x65766e69u;
        uint32 minimum_key = 0x726e696du;
        uint32 distance_key = 0x74736964u;
        uint32 tilt_key = 0x746c6974u;
        do
        {
            uint32 key_prefix = fields.Header().prefix;
            uint32 key_suffix;
            uint32 expected_key_word;
            uint32 value;
            if (key_prefix == path_key)
            {
                path = fields.Value();
                goto next_rec;
            }
            if (key_prefix == inverse_key)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x5f657372u;
                if (key_suffix == expected_key_word)
                {
                    inverse = 1;
                    goto next_rec;
                }
            }
            key_prefix = fields.Header().prefix;
            if (key_prefix == maximum_key)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x5f5f6461u;
                if (key_suffix == expected_key_word)
                {
                    maximum = fields.Value();
                    if ((sint32)maximum < 0)
                        maximum = uint32(0) - maximum;
                    goto next_rec;
                }
                key_prefix = fields.Header().prefix;
            }
            if (key_prefix == minimum_key)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x5f5f6461u;
                if (key_suffix == expected_key_word)
                {
                    minimum = fields.Value();
                    if ((sint32)minimum < 0)
                        minimum = uint32(0) - minimum;
                    goto next_rec;
                }
            }
            key_prefix = fields.Header().prefix;
            if (key_prefix == distance_key)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x65636e61u;
                if (key_suffix == expected_key_word)
                {
                    value = fields.Value();
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_target_yaw = (uint16)(value);
                    goto next_rec;
                }
                key_prefix = fields.Header().prefix;
            }
            if (key_prefix == tilt_key)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x5f5f5f5fu;
                if (key_suffix == expected_key_word)
                {
                    value = fields.Value();
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_target_pitch = (uint16)(uint32(0) - value);
                    goto next_rec;
                }
            }
            key_prefix = fields.Header().prefix;
            expected_key_word = 0x746c6974u;
            if (key_prefix == expected_key_word)
            {
                key_suffix = fields.Header().suffix;
                expected_key_word = 0x7366666fu;
                if (key_suffix == expected_key_word)
                {
                    value = fields.Value();
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_distance_target = value;
                    goto next_rec;
                }
            }
            key_prefix = fields.Header().prefix;
            expected_key_word = 0x65657073u;
            if (key_prefix == expected_key_word)
            {
                value = fields.Value();
                expected_key_word = 0x74736166u;
                if (value == expected_key_word)
                    this->camera_modes.transition_mode = 0;
                else
                {
                    expected_key_word = 0x776f6c73u;
                    if (value == expected_key_word)
                        this->camera_modes.transition_mode = 8;
                    else
                    {
                        expected_key_word = 0x7265766fu;
                        if (value == expected_key_word)
                            this->camera_modes.transition_mode = (uint32)-8;
                    }
                }
            }
        next_rec:
            fields.Next();
        } while (fields.HasField());
    }
    if (path != 0)
        this->camera_target_res = path;
    uint32 result = this->camera_target_res;
    if (result == 0)
        return 0;
    game_progress.camera_modes.Select(2, frame);
    this->camera_reverse = (uint16)(inverse);
    if ((sint32)minimum >= 0)
        this->camera_radius_min = (uint16)(minimum);
    if ((sint32)maximum >= 0)
        this->camera_radius_max = (uint16)(maximum);
    sint32 signed_maximum = (sint16)this->camera_radius_max;
    sint32 signed_minimum = (sint16)this->camera_radius_min;
    uint32 minimum_bits = this->camera_radius_min;
    result = signed_maximum < signed_minimum;
    if (result != 0)
        this->camera_radius_max = (uint16)(minimum_bits);
    return result;
}

uint32 GameProgress::HandleCameraTransitionEvent(uint32 event, const CameraEventPayload &data)
{
    FUNCTION_MARKER(0x80055F18, "SLUS_008.06");
    uint32 payload = data.value;
    switch (event)
    {
        case 0:
            this->InitializeCameraTransition();
            return 1;
        case 1:
            this->ApplyCameraTransition();
            return 1;
        case 4:
        {
            uint16 position[3] = {camera_tracking.position[0], camera_tracking.position[1], (uint16)(camera_tracking.position[2] - 0x100)};
            UpdateCameraTransitionPose(*data.pose, position);
            return 1;
        }
        case 6:
            this->ResetCameraTransition();
            return 1;
        case 7:
            return this->HasCameraTransition();
        case 17:
        {
            uint32 mode = this->camera_modes.transition_mode;
            this->camera_target_yaw = (uint16)(payload);
            if (mode == 0)
                this->camera_cur_yaw = (uint16)(payload);
            return 1;
        }
        case 18:
        {
            uint32 mode = this->camera_modes.transition_mode;
            this->camera_target_pitch = (uint16)(payload);
            if (mode == 0)
                this->camera_cur_pitch = (uint16)(payload);
            return 1;
        }
        case 21:
        case 22:
            return 1;
        case 24:
            return payload == 0x13;
        default:
            return 0;
    }
}

uint32 GameProgress::ActivateCameraOverride()
{
    FUNCTION_MARKER(0x800560cc, "SLUS_008.06");
    this->camera_override_active = 1;
    camera_aim.CopyPosition(camera_override_pos);
    return 1;
}

uint32 GameProgress::CameraTransitionActive(void)
{
    FUNCTION_MARKER(0x80056924, "SLUS_008.06");
    uint32 mode = this->camera_modes.transition_mode;
    return mode != 0 ? 1 : 0;
}

uint32 GameProgress::ApplyCameraPose(const CameraPose &pose, bool has_angle_padding)
{
    FUNCTION_MARKER(0x8005a248, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_aim.position.component[axis] = (sint16)pose.position[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_aim.target_angles.component[axis] = (sint16)pose.angles[axis];
    }
    // only full rotation copies supply the fourth halfword
    if (has_angle_padding)
        camera_aim.target_angles.euler.aux = (sint16)pose.angles[3];
    uint32 x = (uint16)camera_aim.target_angles.euler.x;
    uint32 y = (uint16)camera_aim.target_angles.euler.y;
    uint32 z = (uint16)camera_aim.target_angles.euler.z;
    camera_aim.saved_angles.euler.z = (sint16)(z);
    uint32 result = (uint32)(sint32)(sint16)(z & 0xffff);
    camera_aim.angles.euler.x = (sint16)(x);
    camera_aim.angles.euler.y = (sint16)(y);
    camera_aim.angles.euler.z = (sint16)(z);
    camera_aim.saved_angles.euler.x = (sint16)(x);
    camera_aim.saved_angles.euler.y = (sint16)(y);
    this->movement_camera_yaw = result;
    return result;
}
