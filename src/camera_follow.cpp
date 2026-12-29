#include "game_functions.h"

static uint32 ComputeCameraCorrection(const uint16 (&point)[4], const uint16 *origin, const uint16 (&projected)[3], const uint16 (&normal)[3], uint16 (&delta)[3])
{
    FUNCTION_MARKER(0x80056d30, "SLUS_008.06");
    uint16 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference[axis] = (uint16)(origin[axis] - point[axis]);
    }
    uint32 length = FixedVectorLength(difference[0], difference[1], difference[2]);
    uint16 scaled[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = normal[axis] + projected[axis];
        scaled[axis] = (uint16)(sum - origin[axis]);
    }
    ScaleVectorToLength(scaled, (uint32)(sint16)length, scaled[0], scaled[1], scaled[2]);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint16 corrected = (uint16)(scaled[axis] + origin[axis]);
        result = corrected - point[axis];
        delta[axis] = (uint16)result;
    }
    return result;
}

static void ApplyCameraDelta(uint16 *position, const uint16 *delta)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        position[axis] = (uint16)(position[axis] + delta[axis]);
    }
}

void CameraTuning::Initialize()
{
    // defaults from SLUS_008.06 at 0x8009eacc
    blocked_search_delay = 15;
    search_delay = 60;
    turn_acceleration = 5;
    turn_speed_limit = 40;
    tap_turn_duration = 80;
    double_tap_delay = 10;

    // defaults from SLUS_008.06 at 0x8009ec50
    tilt_limit = 4060;
    tilt_margin = 8;
    pitch_step = 16;
    radius_correction_limit = 64;
    tracking_ramp_start = 10;
    tracking_ramp_end = 40;
    proj_percent = 100;
    script_only[0] = 64;
    facing_turn_duration = 20;
    minimum_input_timeout = 15;
    script_only[1] = 13;
    script_only[2] = 3950;
    height_bound_angle = 3174;
    pitch_offset_degrees = 5;
    ceiling_clearance = 350;
    ceiling_step = 32;
    tracking_delay = 15;

    // defaults from SLUS_008.06 at 0x8009edc4
    idle_vertical_limit = 16;
    moving_vertical_limit = 32;
    pitch_difference_threshold = 64;
    default_radius_limit = 120;
    target_offset_limit = 8;
    movement_threshold = 30;
    vertical_motion_limit = 4;
    vertical_acceleration = 4;
    upper_pitch_width = 220;
    lower_pitch_width = 130;
    upper_pitch_radius = 60;
    lower_pitch_radius = 60;
}

void FollowCamera::ClearMotion()
{
    motion_flags = 0;
    trace_dir = 0;
    trace_turn = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        trace_delta[axis] = 0;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        current[axis] = 0;
        previous[axis] = 0;
        target[axis] = 0;
        prev_target[axis] = 0;
    }
    target_moving = 0;
    for (uint32 component = 0; component < 4; ++component)
    {
        target_offset[component] = 0;
    }
    for (uint32 component = 0; component < 3; ++component)
    {
        prev_pos[component] = 0;
    }
    search.count = 0;
    search.angle = 0;
    search.increment = 0;
    search.limit = 0;
    search.step = 0;
    search.desired = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        search.offset[axis] = 0;
    }
    search.padding = 0;
    vertical_speed = 0;
    prev_movement = 0;
    height_offset = 0;
    prev_z = 0;
    movement_timer = 0;
    input_hold_timer = 0;
    tracking_timer = 0;
    tracking_input.turn_angle = 0;
    tracking_input.turn_duration = 0;
    tracking_input.flags = 0;
    tracking_input.positive_hold = 0;
    tracking_input.negative_hold = 0;
    tracking_input.positive_timer = 0;
    tracking_input.negative_timer = 0;
    tracking_input.turn_speed = 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        tracking_input.target[component] = 0;
    }
    tracking_delay = 0;
    ceiling = 0;
    ceiling_target = 0;
    radius_limit = 0;
    motion_radius = 0;
    motion_radius_prev = 0;
    motion_height = 0;
    motion_pitch = 0;
    motion_target_pitch = 0;
    motion_distance = 0;
    motion_speed = 0;
    motion_yaw = 0;
}

bool CameraContact::Query(uint32 guest_stack)
{
    received = false;
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    ObjectSlot &object_recipient = ObjectSlot::Checked(subject);
    ObjectEventHandler handler = object_recipient.state.render.event_handler;
    if (handler.Empty())
        return false;
    uint32 accepted = handler.Invoke(&object_recipient, &game_progress, 2024, *this, guest_stack);
    return accepted != 0 && received;
}

uint32 FollowCamera::CheckSightline(uint32 angle, const uint16 *candidate, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052b10, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    CameraContact contact;
    if (!contact.Query(frame))
        return 0;
    return contact.TraceSides((uint32)(sint16)angle, candidate, frame);
}

static uint32 OffsetCameraRay(uint16 *destination, uint32 angle, const uint16 *source, const uint16 *offset)
{
    FUNCTION_MARKER(0x80052454, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        destination[axis] = source[axis];
    }
    RotateVectorXY(destination, (uint32)(sint16)angle);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = destination[axis] + offset[axis];
        destination[axis] = (uint16)result;
    }
    return result;
}

uint32 CameraContact::TraceSides(uint32 angle, const uint16 *candidate, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80052514, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    uint16 direction[3];
    uint16 visible_point[3];
    uint16 near_offset[3];
    uint16 far_offset[3];
    sint32 signed_angle = (sint32)(angle << 16) >> 16;
    if (signed_angle != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 target = candidate[axis];
            uint32 start = position[axis];
            direction[axis] = (uint16)(target - start);
        }
        RotateVectorXY(direction, (uint32)signed_angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 rotated = direction[axis];
            uint32 start = position[axis];
            visible_point[axis] = (uint16)(rotated + start);
        }
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            visible_point[axis] = candidate[axis];
        }
    }
    uint32 first_hit = 0;
    uint32 second_hit = 0;
    uint32 disabled = game_progress.follow_camera.height_offset;
    if (disabled == 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 target = visible_point[axis];
            uint32 start = position[axis];
            direction[axis] = (uint16)(target - start);
        }
        uint32 signed_radius = (uint32)(sint16)radius;
        ScaleVectorToLength(near_offset, signed_radius, direction[0], direction[1], direction[2]);
        ScaleVectorToLength(far_offset, 250, direction[0], direction[1], direction[2]);
        uint16 starts[2][4];
        uint16 ends[2][4];
        OffsetCameraRay(starts[0], 0xfffffc00, near_offset, position);
        OffsetCameraRay(starts[1], 0x400, near_offset, position);
        OffsetCameraRay(ends[0], 0xfffffc00, far_offset, visible_point);
        OffsetCameraRay(ends[1], 0x400, far_offset, visible_point);
        uint16 original_points[2][3];
        for (uint32 side = 0; side < 2; ++side)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                original_points[side][axis] = ends[side][axis];
            }
        }
        const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
        first_hit = col_state.TraceTerrain(world, ends[0], starts[0], 1, 0, 0x1d529e8, frame);
        const TerrainHeader &second_world = level_res.Terrain(game_progress.level_bindings.Level().root);
        second_hit = col_state.TraceTerrain(second_world, ends[1], starts[1], 1, 0, 0x1d529e8, frame);
        uint32 hits[2] = {first_hit, second_hit};
        for (uint32 side = 0; side < 2; ++side)
        {
            if (hits[side] != 0)
            {
                uint32 difference[3];
                uint32 squared = 0;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 current = ends[side][axis];
                    uint32 previous = original_points[side][axis];
                    difference[axis] = current - previous;
                    sint32 delta = (sint32)(difference[axis] << 16) >> 16;
                    squared += (uint32)(delta * delta);
                }
                if ((sint32)squared <= 0xf423)
                    hits[side] = 0;
            }
        }
        first_hit = hits[0];
        second_hit = hits[1];
    }
    if (first_hit == 0 && second_hit == 0)
    {
        uint32 x = visible_point[0];
        uint32 y = visible_point[1];
        uint32 z = visible_point[2];
        game_progress.follow_camera.search.visible_point[0] = (uint16)x;
        game_progress.follow_camera.search.visible_point[1] = (uint16)y;
        game_progress.follow_camera.search.visible_point[2] = (uint16)z;
        return 0;
    }
    if (first_hit != 0)
        return second_hit != 0 ? 3 : 1;
    return 2;
}

uint32 CollisionState::IsCameraArcClear(const uint16 *origin, uint32 start_angle, uint32 target_angle, uint32 start_radius, uint32 target_radius, uint32 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800528f4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint16 point[4] = {0, 0, 0, 0};
    uint16 previous[4] = {0, 0, 0, 0};
    uint16 radial[3];
    uint32 difference = (target_angle - start_angle) & 0xfff;
    uint16 cur_height = (uint16)height;
    sint32 signed_difference = difference < 0x800 ? (sint32)difference : (sint32)difference - 0x1000;
    if (signed_difference == 0)
        return 1;
    sint32 angle_step = signed_difference < 0 ? -128 : 128;
    sint32 distance = signed_difference < 0 ? -signed_difference : signed_difference;
    sint32 steps = distance / 128 + 1;
    sint32 radius_delta = ((sint32)(target_radius << 16) >> 16) - ((sint32)(start_radius << 16) >> 16);
    uint16 radius_step = (uint16)(radius_delta / steps);
    uint32 count = 0;
    uint32 cur_angle = start_angle;
    uint32 cur_radius = start_radius;
    sint32 initial_angle = (sint32)(start_angle << 16) >> 16;
    do
    {
        sint32 angle = (sint32)(cur_angle << 16) >> 16;
        radial[0] = (uint16)cur_radius;
        radial[1] = 0;
        radial[2] = cur_height;
        RotateVectorXY(radial, (uint32)angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = radial[axis];
            uint32 base = origin[axis];
            point[axis] = (uint16)(component + base);
        }
        if (angle != initial_angle)
        {
            const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
            if (this->TraceCameraTerrain(world, point, previous, 0, frame) != 0)
                return 0;
        }
        else
        {
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                previous[axis] = point[axis];
            }
        }
        ++count;
        cur_angle += (uint32)angle_step;
        {
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                previous[axis] = point[axis];
            }
        }
        cur_radius += radius_step;
    } while (((sint32)(count << 16) >> 16) <= steps);
    return 1;
}

uint32 FollowCamera::ComputeCameraInputDelta(const uint16 *position, const uint16 *pivot, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800536ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint16 target_point[3];
    uint16 override_delta[3];
    uint16 relative[3];
    uint16 correction[3];
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    override_delta[0] = 0;
    override_delta[1] = 0;
    override_delta[2] = 0;
    const ControllerButtons *controls = &game_progress.mapped_controls[0].buttons;
    this->tracking_input.ApplyRotation(position, pivot, delta);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = position[axis];
        uint32 change = delta[axis];
        target_point[axis] = (uint16)(coord + change);
    }
    if (game_progress.camera_input_override != 0 && this->tracking_input.CheckOverride(pivot, target_point, frame) != 0)
    {
        this->tracking_input.ApproachCameraOverride(position, pivot, override_delta);
        uint32 x = position[0];
        uint32 change_x = override_delta[0];
        uint32 change_y = override_delta[1];
        target_point[0] = (uint16)(x + change_x);
        uint32 y = position[1];
        target_point[1] = (uint16)(y + change_y);
        uint32 z = position[2];
        uint32 change_z = override_delta[2];
        target_point[2] = (uint16)(z + change_z);
        delta[0] = (uint16)change_x;
        change_y = override_delta[1];
        delta[1] = (uint16)change_y;
        change_z = override_delta[2];
        delta[2] = (uint16)change_z;
    }
    uint32 options = game_progress.camera_options;
    uint32 result = options & 0x100;
    if ((options & 1) != 0)
        return result;
    if (result != 0)
    {
        result = controls->held & 2;
        if (result != 0)
            return result;
    }
    uint32 flags = this->motion_flags;
    bool active = (flags & 0x40) != 0;
    if (!active)
        active = this->motion_speed != 0;
    if (!active)
    {
        this->motion_flags = flags & 0xffffca1f;
        uint32 query = this->CheckSightline(0, target_point, frame);
        sint32 side = (sint32)(query << 16) >> 16;
        if (side == 0)
            return game_progress.CancelCameraSearch();
        if (side == 3)
        {
            flags = this->motion_flags;
            this->motion_flags = flags | 0x800;
        }
        if ((sint16)delta[0] == 0 && (sint16)delta[1] == 0 && (sint16)delta[2] == 0)
            return this->search.Begin((uint32)side);
        uint32 x = delta[0];
        uint32 y = delta[1];
        delta[0] = (uint16)((uint32)((sint32)(x << 16) >> 17));
        uint32 z = delta[2];
        delta[1] = (uint16)((uint32)((sint32)(y << 16) >> 17));
        delta[2] = (uint16)((uint32)((sint32)(z << 16) >> 17));
        result = this->tracking_input.flags & 0xffffffc3;
        this->tracking_input.flags = result;
        return result;
    }
    if ((options & 0x400) != 0)
    {
        result = this->target_moving;
        if (result == 0)
            return result;
    }
    uint32 query = this->CheckSightline(0, target_point, frame);
    sint32 side = (sint32)(query << 16) >> 16;
    if (side == 3)
    {
        flags = this->motion_flags;
        this->motion_flags = flags | 0x800;
    }
    if (side == 0)
    {
        this->motion_speed = (uint32)(0);
        return game_progress.CancelCameraSearch();
    }
    uint32 count = this->search.count;
    flags = this->motion_flags;
    this->search.count = count + 1;
    if ((flags & 0x40) != 0)
    {
        this->search.Advance();
        sint32 search_angle = (sint16)this->search.angle;
        query = this->CheckSightline((uint32)search_angle, target_point, frame);
        if ((query << 16) == 0)
        {
            CameraContact contact;
            if (contact.Query(frame))
                this->search.SetTarget(pivot, position, contact.position, frame);
            flags = this->motion_flags;
            this->motion_flags = flags & 0xffffffbf;
        }
    }
    uint32 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = position[axis];
        uint32 center = pivot[axis];
        difference[axis] = coord - center;
        relative[axis] = (uint16)(difference[axis]);
    }
    uint32 x_bits = (uint32)((sint32)(difference[0] << 16) >> 16);
    uint32 y_bits = (uint32)((sint32)(difference[1] << 16) >> 16);
    uint32 cur_angle = AngleFromXY(y_bits, x_bits);
    uint32 desired = (uint16)this->search.desired;
    uint32 difference_angle = (desired - cur_angle) & 0xfff;
    sint32 turn = difference_angle < 0x800 ? (sint32)difference_angle : (sint32)difference_angle - 0x1000;
    sint32 mag = turn < 0 ? -turn : turn;
    sint32 old_speed = (sint16)this->motion_speed;
    uint32 step_bits = ChooseCameraAcceleration((uint32)mag, (uint32)old_speed, 2);
    sint32 step = (sint32)(step_bits << 16) >> 16;
    uint32 speed = this->motion_speed + (uint32)step;
    this->motion_speed = (uint32)(speed);
    if ((sint32)speed < -20)
        speed = (uint32)-20;
    if ((sint32)speed >= 21)
        speed = 20;
    this->motion_speed = (uint32)(speed);
    if (step == 0)
    {
        uint32 absolute = (sint32)speed < 0 ? 0 - speed : speed;
        result = (sint32)absolute < 10 ? 1 : 0;
        if (result != 0)
            return result;
    }
    flags = this->motion_flags;
    result = flags & 0x2000;
    if ((flags & 0xc00) == 0xc00 || result != 0)
        return result;
    uint32 rotation = (uint16)this->motion_speed;
    if (turn > 0)
    {
        this->motion_flags = flags | 0x10;
        rotation = 0 - rotation;
    }
    else
        this->motion_flags = flags | 8;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 point = target_point[axis];
        uint32 center = pivot[axis];
        relative[axis] = (uint16)(point - center);
    }
    uint32 signed_rot = (uint32)((sint32)(rotation << 16) >> 16);
    RotateVectorXY(relative, signed_rot);
    uint32 x = relative[0];
    uint32 center_x = pivot[0];
    uint32 y = relative[1];
    uint32 rotated_x = x + center_x;
    target_point[0] = (uint16)rotated_x;
    uint32 center_y = pivot[1];
    uint32 z = relative[2];
    uint32 rotated_y = y + center_y;
    target_point[1] = (uint16)rotated_y;
    uint32 center_z = pivot[2];
    uint32 rotated_z = z + center_z;
    target_point[2] = (uint16)rotated_z;
    uint32 old_x = position[0];
    uint32 change_x = rotated_x - old_x;
    correction[0] = (uint16)change_x;
    uint32 old_y = position[1];
    uint32 change_y = rotated_y - old_y;
    correction[1] = (uint16)change_y;
    uint32 old_z = position[2];
    uint32 change_z = rotated_z - old_z;
    correction[2] = (uint16)change_z;
    uint32 prev_delta = delta[0];
    delta[0] = (uint16)(prev_delta + change_x);
    prev_delta = delta[1];
    change_y = correction[1];
    delta[1] = (uint16)(prev_delta + change_y);
    prev_delta = delta[2];
    change_z = correction[2];
    result = prev_delta + change_z;
    delta[2] = (uint16)result;
    return result;
}

uint32 CameraTrackingInput::ApproachCameraOverride(const uint16 *position, const uint16 *pivot, uint16 *output)
{
    FUNCTION_MARKER(0x80053e00, "SLUS_008.06");
    uint16 relative[3];
    output[0] = 0;
    output[1] = 0;
    output[2] = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 target_coord = pivot[axis];
        uint32 current = position[axis];
        relative[axis] = (uint16)(target_coord - current);
    }
    uint32 length = FixedVectorLength(relative[0], relative[1], relative[2]);
    if ((sint32)length < 801)
    {
        uint32 result = this->flags | 1;
        this->flags = (uint32)(result);
        return result;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 target_coord = this->target[axis];
        uint32 current = position[axis];
        relative[axis] = (uint16)(target_coord - current);
    }
    length = FixedVectorLength(relative[0], relative[1], relative[2]);
    if ((sint32)length < 0)
        length = 0;
    uint32 result = (sint32)length < 61 ? 1 : 0;
    if (result == 0)
        length = 60;
    if (length == 0)
        return result;
    ScaleVectorToLength(relative, length, relative[0], relative[1], relative[2]);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = relative[axis];
        output[axis] = (uint16)result;
    }
    return result;
}

uint32 ComputeCameraProjection(uint16 *projected, uint16 &length, const uint16 *origin, const uint16 *target)
{
    FUNCTION_MARKER(0x80056c10, "SLUS_008.06");
    uint16 difference[3] = {0, 0, 0};
    uint32 root = FixedSquareRoot12(0x16400000);
    uint32 mag = ((sint32)root >> 12);
    uint32 angle = AngleFromXY(256, 320);
    uint32 doubled_angle = ((sint32)(angle << 17) >> 16);
    uint32 sine = FixedSine(doubled_angle);
    uint32 normalized = mag;
    if (sine != 0)
    {
        uint32 numerator = mag << 12;
        normalized = (uint32)((sint64)(sint32)numerator / (sint32)sine);
    }
    length = (uint16)normalized;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference[axis] = (uint16)(origin[axis] - target[axis]);
    }
    sint32 signed_len = (sint16)length;
    ScaleVectorToLength(difference, (uint32)signed_len, difference[0], difference[1], difference[2]);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = difference[axis] + target[axis];
        projected[axis] = (uint16)result;
    }
    return result;
}

uint32 FollowCamera::ComputeCameraSearchDelta(const uint16 *position, const uint16 *pivot, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80053c78, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 result = game_progress.camera_options & 0x4000;
    bool enabled = false;
    if (result == 0)
    {
        uint32 count = this->search.count;
        sint32 threshold = (sint32)game_progress.camera_tuning.search_delay;
        if ((sint32)count >= threshold)
            enabled = true;
        else
        {
            uint32 flags = this->motion_flags;
            if ((flags & 0x400) != 0)
            {
                threshold = (sint32)game_progress.camera_tuning.blocked_search_delay;
                if ((sint32)count >= threshold && (flags & 1) == 0)
                    enabled = true;
            }
        }
        result = this->motion_flags & 0x1000;
        if (result == 0)
            enabled = false;
    }
    if (!enabled)
        return result;
    uint16 target_point[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 base = pivot[axis];
        uint32 offset = this->search.offset[axis];
        target_point[axis] = (uint16)(base + offset);
    }
    uint32 query = this->CheckSightline(0, target_point, frame);
    if (query != 0)
    {
        ObjectSlot *subject = game_progress.camera_tracking.subject;
        uint16 target_rot[4];
        game_progress.ResolveCameraEndpoint(target_point, target_rot, target_point, pivot, ObjectSlot::Checked(subject).state.render.pose.angles.component, 0, frame);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 desired_coord = target_point[axis];
        uint32 coord = position[axis];
        result = desired_coord - coord;
        delta[axis] = (uint16)result;
    }
    return result;
}

uint32 FollowCamera::SetTracking(uint32 enabled)
{
    FUNCTION_MARKER(0x80056044, "SLUS_008.06");
    game_progress.camera_tracking_mode = (uint32)(enabled != 0 ? 1 : 0);
    return 1;
}

uint32 FollowCamera::Reset()
{
    FUNCTION_MARKER(0x80056064, "SLUS_008.06");
    this->ClearMotion();
    game_progress.ClearCameraOverride();
    game_progress.ClearCameraOptions();
    uint32 enabled = game_progress.camera_tracking_preference;
    this->SetTracking(enabled);
    game_progress.camera_turn_scale = (uint32)(2340);
    return 2340;
}

uint32 FollowCamera::CalculateTargetPosition(uint16 *vector)
{
    FUNCTION_MARKER(0x800560fc, "SLUS_008.06");
    uint32 distance = (uint16)this->motion_distance;
    uint32 height = (uint16)this->motion_height;
    uint32 angle = (uint32)(sint32)(sint16)this->motion_yaw;
    uint32 negative_distance = uint32(0) - distance;
    uint16 offset[3] = {0, (uint16)negative_distance, (uint16)height};
    RotateVectorXY(offset, angle);
    uint32 value = offset[0];
    uint32 origin = this->current[0];
    vector[0] = (uint16)(value + origin);
    value = offset[1];
    origin = this->current[1];
    vector[1] = (uint16)(value + origin);
    value = offset[2];
    origin = this->current[2];
    uint32 result = value + origin;
    vector[2] = (uint16)result;
    return result;
}

uint32 FollowCamera::ApplyPosition(uint32 payload)
{
    FUNCTION_MARKER(0x8005617c, "SLUS_008.06");
    uint32 enabled = game_progress.camera_override_active;
    if (enabled != 0)
    {
        game_progress.camera_override_active = 0;
        for (uint32 copy = 0; copy < 3; ++copy)
        {
            if (copy == 0)
            {
                game_progress.camera_aim.SetPosition(game_progress.camera_override_pos);
                continue;
            }
            if (copy == 1)
            {
                uint32 x = game_progress.camera_tracking.position[0];
                uint32 y = game_progress.camera_tracking.position[1];
                uint32 z = game_progress.camera_tracking.position[2];
                this->current[0] = (uint16)x;
                this->current[1] = (uint16)y;
                this->current[2] = (uint16)z;
            }
            else
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    this->previous[axis] = this->current[axis];
                }
            }
        }
    }
    else if (payload == 0)
    {
        uint16 point[3];
        CalculateTargetPosition(point);
        game_progress.camera_aim.SetPosition(point);
    }
    game_progress.camera_aim.CopyPosition(game_progress.camera_modes.prev_pos);
    return game_progress.camera_modes.prev_pos[2];
}

uint32 FollowCamera::InitializeMotion()
{
    FUNCTION_MARKER(0x8005624c, "SLUS_008.06");
    this->ClearMotion();
    uint32 x = game_progress.camera_tracking.position[0];
    uint32 y = game_progress.camera_tracking.position[1];
    uint32 z = game_progress.camera_tracking.position[2];
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    uint16 src_pos[3];
    src_pos[0] = (uint16)x;
    src_pos[1] = (uint16)y;
    src_pos[2] = (uint16)z;
    for (uint32 copy = 0; copy < 2; ++copy)
    {
        uint16 *destination = copy == 0 ? this->current : this->previous;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            destination[axis] = src_pos[axis];
        }
    }
    const ObjectRenderState &tracked = ObjectSlot::Checked(subject).state.render;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->prev_pos[axis] = (uint16)tracked.ground_pos.component[axis];
    }
    game_progress.camera_smoothing.Initialize(src_pos);
    game_progress.camera_smoothing.WritePosition(this->current);
    uint32 distance_bits = game_progress.camera_base_distance;
    uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_base_pitch;
    uint32 value = (uint32)(sint32)game_progress.camera_aim.target_angles.euler.z;
    this->motion_distance = (uint16)(distance_bits);
    uint32 distance = (uint32)(sint32)(sint16)(distance_bits & 0xffff);
    this->motion_yaw = (uint32)(value);
    this->motion_radius = (uint32)(distance);
    this->motion_radius_prev = (uint32)(distance);
    value = (uint16)game_progress.camera_aim.saved_angles.euler.x;
    this->motion_pitch = (uint16)(value);
    value = (uint16)game_progress.camera_aim.saved_angles.euler.x;
    this->motion_target_pitch = (uint16)(value);
    uint32 projected = FollowCamera::HeightFromPitch(angle, distance);
    this->motion_height = (uint16)(projected);
    uint32 height = (uint32)(sint32)(sint16)this->current[2];
    uint32 origin = (uint32)(sint32)game_progress.camera_aim.position.xyz.z;
    uint32 offset = origin - ((uint32)(sint32)(sint16)(projected & 0xffff) + height);
    this->height_offset = (uint32)(offset);
    if ((sint32)offset < -200)
        this->height_offset = (uint32)(0xffffff38);
    return 0xffffff38;
}

uint32 FollowCamera::TrackingInputActive() const
{
    FUNCTION_MARKER(0x80056464, "SLUS_008.06");
    uint32 flags = game_progress.mapped_controls[0].buttons.held;
    if ((flags & 14) != 0)
        return 1;
    uint32 blocked = game_progress.camera_tracking.moved;
    return blocked != 0 ? 1 : 0;
}

uint32 FollowCamera::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800564a4, "SLUS_008.06");
    uint32 mode = game_progress.camera_tracking_mode;
    uint32 frame = guest_stack - 0x38;
    bool eligible = mode == 0 || mode == 3;
    if (eligible)
    {
        uint32 delay = game_progress.camera_tuning.tracking_delay;
        eligible = (sint32)delay >= 2;
    }
    if (eligible)
    {
        uint32 blocked = game_progress.camera_modes.effect_timer;
        eligible = blocked == 0;
    }
    if (!eligible)
        this->tracking_timer = (uint32)(0);
    else
    {
        uint32 flags = this->tracking_input.flags;
        this->tracking_input.flags = (uint32)(flags & 0xfffffffd);
        if (TrackingInputActive() != 0)
        {
            uint32 timer = this->tracking_timer;
            uint32 delay = game_progress.camera_tuning.tracking_delay;
            if ((sint32)timer < (sint32)delay)
                timer = delay;
            this->tracking_timer = (uint32)(timer);
        }
        uint32 blocked = game_progress.camera_input_timeout;
        if (blocked != 0)
            this->tracking_timer = (uint32)(0);
        uint32 timer = this->tracking_timer;
        if ((sint32)timer > 0)
        {
            --timer;
            this->tracking_timer = (uint32)(timer);
            if (timer == 0)
            {
                mode = game_progress.camera_tracking_mode;
                if (mode == 3)
                {
                    game_progress.camera_modes.Select(19, frame);
                    game_progress.ActivateTimedCameraFlags();
                    uint32 index = game_progress.camera_modes.active_mode;
                    CameraHandler handler = CameraModes::HandlerFor(index);
                    if (handler == 0)
                        return 0;
                    return CameraModes::Invoke(handler, 1, 0, frame);
                }
                flags = this->tracking_input.flags;
                this->tracking_input.flags = (uint32)(flags | 2);
            }
        }
    }
    CameraPose pose;
    BuildPose(pose, frame);
    game_progress.ApplyCameraPose(pose);
    uint32 flags = game_progress.camera_options;
    uint32 result = flags & 0x80;
    if (result != 0)
        return game_progress.PrintCameraDiagnostic();
    return result;
}

uint32 FollowCamera::BuildPose(CameraPose &pose, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005664c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = this->motion_flags;
    this->motion_flags = flags & 0xfff3f7ff;
    UpdateTarget();
    ResolvePosition(pose, frame);
    uint32 distance = ComputeDirectionAndDistance(pose.angles, target, pose.position);
    uint32 pitch = pose.angles[0];
    pose.distance = distance;
    this->motion_target_pitch = (uint16)(pitch);
    uint32 angle = (uint32)(sint32)(sint16)pose.angles[0];
    ApproachPitch(angle);
    flags = game_progress.camera_options;
    if ((flags & 0x800) == 0)
    {
        distance = ComputeDirectionAndDistance(pose.angles, target, pose.position);
        pose.distance = distance;
        uint32 control = this->motion_flags;
        pitch = (control & 0x200) != 0 ? pose.angles[0] : game_progress.camera_base_pitch;
        flags = game_progress.camera_options;
        if ((flags & 0x1000) != 0)
        {
            uint32 degrees = game_progress.camera_tuning.pitch_offset_degrees;
            uint32 scaled = degrees << 12;
            pitch += (uint32)((sint32)scaled / 360);
        }
        pitch &= 0xfff;
        if (pitch >= 0x800)
            pitch |= 0xfffff000;
        uint32 yaw = (uint32)(sint32)(sint16)pose.angles[2];
        uint32 value = LimitPitch(pose, pitch, yaw);
        pose.angles[0] = (uint16)value;
    }
    uint32 yaw = (uint32)(sint32)(sint16)pose.angles[2];
    this->motion_yaw = (uint32)(yaw);
    uint32 dx = (uint32)pose.position[0] - current[0];
    uint32 dy = (uint32)pose.position[1] - current[1];
    sint32 signed_x = (sint16)dx;
    sint32 signed_y = (sint16)dy;
    uint32 xx = (uint32)(signed_x * signed_x);
    uint32 yy = (uint32)(signed_y * signed_y);
    uint32 squared = xx + yy;
    uint32 result;
    if ((sint32)squared > 0x08000000)
    {
        result = FixedSquareRoot12(squared);
        if ((sint32)result < 0)
            result += 63;
        result = (uint32)((sint32)result >> 6);
    }
    else if ((sint32)squared > 0x00080000)
    {
        result = FixedSquareRoot(squared << 4, 4);
        result = (uint32)((sint32)(result + 8) >> 4);
    }
    else
    {
        result = FixedSquareRoot12(squared << 12);
        result = (uint32)((sint32)result >> 12);
    }
    this->motion_radius = (uint32)(result);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.pivot[axis] = current[axis];
    }
    return result;
}

uint32 FollowCamera::QueryPose(CameraPose &pose, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056894, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (game_progress.camera_override_active == 0)
        return BuildPose(pose, frame);
    UpdateTarget();
    game_progress.CopyCameraOverridePosition(pose.position);
    uint32 distance = ComputeDirectionAndDistance(pose.angles, current, pose.position);
    pose.distance = distance;
    return distance;
}

uint32 FollowCamera::HandleModeChange(uint32 mode, uint32 kind, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056934, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (kind != 16)
    {
        game_progress.camera_override_active = 0;
        return 16;
    }
    if (mode != 6)
    {
        uint32 result = 20;
        if (mode == 5)
            result = 7;
        else if (mode == 7)
            result = 8;
        else if (mode == 8)
            result = 15;
        if (mode == 5 || mode == 7 || mode == 8 || mode == 15 || mode == 20)
        {
            this->target_offset[0] = (uint16)(0);
            this->target_offset[1] = (uint16)(0);
            this->target_offset[2] = (uint16)(0);
        }
        else
            game_progress.camera_override_active = 0;
        return result;
    }
    uint32 index = game_progress.camera_modes.active_mode;
    CameraHandler target = CameraModes::HandlerFor(index);
    uint32 angle = 0;
    if (target != 0)
    {
        angle = CameraModes::Invoke(target, 25, 0, frame);
    }
    uint32 opposite = (uint32)(sint32)(sint16)((angle + 2048) & 0xffff);
    this->motion_yaw = (uint32)((uint32)(sint32)(sint16)(angle & 0xffff));
    player_lifecycle.SetCurrentAndRequestedHeading(&player_lifecycle.default_slot, opposite);
    uint16 target_pos[3];
    CalculateTargetPosition(target_pos);
    uint32 blocked = this->CheckSightline(0, target_pos, frame);
    if (blocked != 0)
        return 1;
    game_progress.camera_override_active = 1;
    game_progress.SetCameraOverridePosition(target_pos);
    return 1;
}

uint32 FollowCamera::UpdateTarget()
{
    FUNCTION_MARKER(0x80056a74, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = current[axis];
        prev_target[axis] = target[axis];
    }
    const uint16 *source = game_progress.camera_tracking.position;
    game_progress.camera_smoothing.Update(source);
    uint16 smoothed[3];
    if ((game_progress.camera_options & 0x8000) == 0)
        game_progress.camera_smoothing.WritePosition(smoothed);
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            smoothed[axis] = source[axis];
        }
    }
    if (UseDirectMotion() != 0)
        smoothed[2] = source[2];
    uint32 movement = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        target[axis] = (uint16)(source[axis] + this->target_offset[axis]);
        current[axis] = smoothed[axis];
        movement |= (uint32)current[axis] - previous[axis];
    }
    uint32 moved = (movement & 0xffff) != 0 ? 1 : 0;
    this->target_moving = moved;
    return moved;
}

uint32 GameProgress::ResolveCameraEndpoint(uint16 *position, uint16 *angles, const uint16 *camera, const uint16 *pivot, const sint16 *owner_angles, uint32 align_to_owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054034, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    uint16 camera_point[4];
    uint16 ray_origin[3];
    uint16 difference_vector[3];
    for (uint32 component = 0; component < 4; ++component)
    {
        angles[component] = (uint16)owner_angles[component];
    }
    if (align_to_owner != 0)
    {
        uint32 differences[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 current = camera[axis];
            uint32 base = pivot[axis];
            differences[axis] = current - base;
            difference_vector[axis] = (uint16)differences[axis];
        }
        uint32 x = (uint32)((sint32)(differences[0] << 16) >> 16);
        uint32 y = (uint32)((sint32)(differences[1] << 16) >> 16);
        uint32 heading = AngleFromXY(y, x) + 0x400;
        uint32 orientation = (uint16)owner_angles[2];
        orientation = (orientation + 0x800) & 0xfff;
        uint32 turn = AngleDifference(heading & 0xfff, orientation);
        uint32 signed_turn = (uint32)((sint32)(turn << 16) >> 16);
        RotateVectorXY(difference_vector, signed_turn);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 base = pivot[axis];
            uint32 component = difference_vector[axis];
            camera_point[axis] = (uint16)(base + component);
        }
        angles[2] = (uint16)orientation;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = camera[axis];
            camera_point[axis] = (uint16)component;
        }
        angles[0] = 0;
        angles[1] = 0;
        angles[2] = 0;
    }
    uint32 x = pivot[0];
    ray_origin[0] = (uint16)x;
    uint32 y = pivot[1];
    ray_origin[1] = (uint16)y;
    uint32 z = pivot[2];
    ray_origin[2] = (uint16)z;
    const TerrainHeader &world = level_res.Terrain(this->level_bindings.Level().root);
    uint32 hit = col_state.TraceCameraTerrain(world, camera_point, ray_origin, 0, frame);
    uint16 trace_origin[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        trace_origin[axis] = pivot[axis];
    }
    uint16 trace_correction[3];
    uint16 correction[3];
    this->follow_camera.TraceCameraProjection(trace_origin, pivot, camera_point, trace_correction, frame);
    if (trace_correction[0] != 0 || trace_correction[1] != 0 || trace_correction[2] != 0)
    {
        uint16 projection[3];
        uint16 radius;
        ComputeCameraProjection(projection, radius, pivot, camera_point);
        ComputeCameraCorrection(camera_point, pivot, projection, trace_correction, correction);
        hit = 1;
        uint32 x = camera_point[0];
        uint32 dx = correction[0];
        uint32 dy = correction[1];
        uint32 dz = correction[2];
        camera_point[0] = (uint16)(x + dx);
        uint32 y = camera_point[1];
        uint32 z = camera_point[2];
        camera_point[1] = (uint16)(y + dy);
        camera_point[2] = (uint16)(z + dz);
    }
    CalculateCameraBoundsCorrection(camera_point, correction);
    if (correction[0] != 0 || correction[1] != 0 || correction[2] != 0)
    {
        uint32 x = camera_point[0];
        uint32 dx = correction[0];
        uint32 dy = correction[1];
        uint32 dz = correction[2];
        camera_point[0] = (uint16)(x + dx);
        uint32 y = camera_point[1];
        uint32 z = camera_point[2];
        camera_point[1] = (uint16)(y + dy);
        camera_point[2] = (uint16)(z + dz);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = camera_point[axis];
        position[axis] = (uint16)component;
    }
    if (hit != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = camera_point[axis];
            uint32 base = pivot[axis];
            difference_vector[axis] = (uint16)(component - base);
        }
        uint32 length = FixedVectorLength(difference_vector[0], difference_vector[1], difference_vector[2]);
        if ((sint32)length < 500)
            return 0;
    }
    return 1;
}

uint32 FollowCamera::TraceCameraProjection(const uint16 *eye, const uint16 *start, const uint16 *end, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056ea0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint16 difference[3];
    uint16 correction[3];
    uint16 projection[3];
    uint16 ray_target[3];
    uint16 radius_val;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    ComputeCameraProjection(projection, radius_val, start, end);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 eye_coord = eye[axis];
        uint32 end_coord = end[axis];
        difference[axis] = (uint16)(eye_coord - end_coord);
    }
    uint32 length = FixedVectorLength(difference[0], difference[1], difference[2]);
    if ((sint32)length >= 513)
        ScaleVectorToLength(difference, 512, difference[0], difference[1], difference[2]);
    uint32 x = difference[0];
    uint32 base_x = projection[0];
    uint32 y = difference[1];
    uint32 base_y = projection[1];
    ray_target[0] = (uint16)(x + base_x);
    uint32 z = difference[2];
    uint32 base_z = projection[2];
    ray_target[1] = (uint16)(y + base_y);
    uint32 flags = game_progress.camera_control_flags;
    ray_target[2] = (uint16)(z + base_z);
    uint32 mask = (flags & 0x400) != 0 ? 0x1d52be8 : 0x1d529e8;
    uint32 radius = radius_val;
    this->trace_dir = 0;
    this->trace_turn = 0;
    col_state.QueryCameraTerrain(correction, projection, ray_target, radius, mask, frame);
    uint32 result = 0;
    if (correction[0] != 0 || correction[1] != 0 || correction[2] != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            result = correction[axis];
            delta[axis] = (uint16)result;
        }
    }
    return result;
}

uint32 FollowCamera::UpdateCameraTrace(const uint16 *pivot, const uint16 *position, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057040, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 result = game_progress.camera_options & 2;
    if (result != 0)
        return result;
    uint16 eye[3];
    game_progress.camera_aim.CopyPosition(eye);
    TraceCameraProjection(eye, pivot, position, delta, frame);
    if ((sint16)delta[0] == 0 && (sint16)delta[1] == 0 && (sint16)delta[2] == 0)
        return 0;
    uint32 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = (uint16)game_progress.camera_aim.position.component[axis];
        uint32 base = position[axis];
        difference[axis] = coord - base;
    }
    uint16 contact_delta[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        contact_delta[axis] = delta[axis];
    }
    sint32 x = (sint32)(difference[0] << 16) >> 16;
    sint32 y = (sint32)(difference[1] << 16) >> 16;
    uint32 toward = AngleFromXY((uint32)-y, (uint32)-x);
    sint32 delta_y = (sint16)contact_delta[1];
    sint32 delta_x = (sint16)contact_delta[0];
    uint32 away = AngleFromXY((uint32)delta_y, (uint32)delta_x);
    uint32 signed_toward = (uint32)((sint32)(toward << 16) >> 16);
    uint32 signed_away = (uint32)((sint32)(away << 16) >> 16);
    uint32 angle = AngleDifference(signed_toward, signed_away) & 0xfff;
    this->trace_dir = (uint16)angle;
    if (angle >= 0x800)
        this->trace_dir = (uint16)(angle - 0x1000);
    delta_y = (sint16)delta[1];
    delta_x = (sint16)delta[0];
    away = AngleFromXY((uint32)-delta_y, (uint32)-delta_x);
    signed_away = (uint32)((sint32)(away << 16) >> 16);
    angle = AngleDifference(signed_toward, signed_away) & 0xfff;
    this->trace_turn = (uint16)angle;
    if (angle >= 0x800)
        this->trace_turn = (uint16)(angle - 0x1000);
    uint32 flags = this->motion_flags;
    uint32 extra = col_state.multiple_grps;
    this->motion_flags = flags | 2;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = delta[axis];
        this->trace_delta[axis] = (uint16)component;
    }
    result = flags | 6;
    if (extra != 0)
        this->motion_flags = result;
    return result;
}

uint32 FollowCamera::HeightFromPitch(uint32 angle, uint32 distance)
{
    FUNCTION_MARKER(0x800571f8, "SLUS_008.06");
    uint32 signed_angle = (uint32)(sint32)(sint16)(angle & 0xffff);
    uint32 sine = FixedSine(signed_angle);
    uint32 cosine = FixedCosine(signed_angle);
    sint32 divisor = (sint16)(cosine & 0xffff);
    if (divisor == 0)
        return (uint32)(sint32)(sint16)(distance & 0xffff);
    sint32 scaled_distance = (sint16)(distance & 0xffff);
    sint32 signed_s = (sint16)(sine & 0xffff);
    sint32 numerator = -(scaled_distance * signed_s);
    uint32 quotient = (uint32)(numerator / divisor);
    return (uint32)(sint32)(sint16)(quotient & 0xffff);
}

uint32 FollowCamera::ResolvePosition(CameraPose &pose, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057284, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint16 candidate[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        candidate[axis] = (uint16)game_progress.camera_aim.position.component[axis];
    }
    uint32 bypass = game_progress.camera_bypass;
    if (bypass == 0)
    {
        uint32 flags = game_progress.mapped_controls[0].buttons.held;
        if ((flags & 12) == 0)
            this->tracking_delay = (uint16)(0);
        else
        {
            uint32 old_timer = (uint16)this->tracking_delay;
            uint32 incremented = old_timer + 1;
            this->tracking_delay = (uint16)(incremented);
            sint32 timer = (sint16)(incremented & 0xffff);
            sint32 limit = (sint32)game_progress.camera_tuning.tracking_ramp_end;
            uint32 sel;
            if (timer > 0 ? timer < limit : limit > 0)
            {
                sint32 signed_timer = (sint16)this->tracking_delay;
                uint32 timer_bits = (uint16)this->tracking_delay;
                sel = signed_timer < 0 ? 0 : timer_bits;
            }
            else
                sel = (uint16)game_progress.camera_tuning.tracking_ramp_end;
            this->tracking_delay = (uint16)(sel);
        }
        uint16 tracking_delta[3];
        ComputeRadiusLimitDelta(candidate, tracking_delta);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        uint32 active = this->target_moving;
        if (active != 0)
        {
            uint32 mode = this->motion_flags;
            if ((mode & 6) != 0)
            {
                uint32 diagnostics = game_progress.camera_options;
                if ((diagnostics & 4) == 0)
                {
                    ComputeHeightBoundDelta(tracking_delta);
                    ApplyCameraDelta(candidate, tracking_delta);
                    ComputeTraceSideStep(tracking_delta);
                    ApplyCameraDelta(candidate, tracking_delta);
                }
            }
        }
        ComputeCameraSearchDelta(candidate, current, tracking_delta, frame);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                game_progress.camera_aim.position.component[axis] = (sint16)candidate[axis];
            }
            game_progress.CancelCameraSearch();
        }
        ComputeTargetMotionDelta(candidate, tracking_delta, frame);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        ComputeTrackingDelta(candidate, tracking_delta);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        ComputeCameraInputDelta(candidate, current, tracking_delta, frame);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        ComputeVerticalDelta(candidate, tracking_delta, frame);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        ComputeRadiusDelta(candidate, tracking_delta);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        uint32 previous_flags = this->motion_flags;
        this->trace_delta[0] = 0;
        this->trace_delta[1] = 0;
        this->trace_delta[2] = 0;
        this->motion_flags = previous_flags & 0xfffffff9;
        UpdateCameraTrace(current, candidate, tracking_delta, frame);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            uint32 lock = game_progress.camera_vertical_lock;
            if (lock != 0)
            {
                uint32 enabled = game_progress.camera_saved_tracking_mode;
                if (enabled != 0)
                    tracking_delta[2] = 0;
            }

            ApplyCameraDelta(candidate, tracking_delta);
        }
        CalculateCameraCeilingCorrection(candidate, tracking_delta);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
        game_progress.CalculateCameraBoundsCorrection(candidate, tracking_delta);
        if (tracking_delta[0] != 0 || tracking_delta[1] != 0 || tracking_delta[2] != 0)
        {
            ApplyCameraDelta(candidate, tracking_delta);
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.position[axis] = candidate[axis];
    }
    sint32 height = (sint16)((uint32)candidate[2] - current[2]);
    if (height <= 0)
        return (uint32)height;
    sint32 offset = (sint32)this->height_offset;
    if (offset < 0)
        offset = 0;
    uint32 result = offset < height ? 1 : 0;
    this->height_offset = (uint32)((uint32)(offset < height ? offset : height));
    return result;
}

uint32 FollowCamera::ResetAfterDisplacement()
{
    FUNCTION_MARKER(0x8005798c, "SLUS_008.06");
    game_progress.camera_aim.CopyPosition(game_progress.camera_modes.prev_pos);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = current[axis];
    }
    game_progress.CancelCameraSearch();
    game_progress.ClearCameraOverride();
    uint32 angle = game_progress.camera_base_pitch;
    uint32 distance = game_progress.camera_base_distance;
    motion_distance = (uint16)(distance);
    motion_pitch = (uint16)(angle);
    uint32 result = FollowCamera::HeightFromPitch((uint32)(sint32)(sint16)(angle & 0xffff), (uint32)(sint32)(sint16)(distance & 0xffff));
    motion_height = (uint16)(result);
    return result;
}

uint32 FollowCamera::RotateAroundTarget(sint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057a34, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint16 ray_end[4];
    uint16 ray_start[3];
    uint32 object_x = (uint16)game_progress.camera_aim.position.xyz.x;
    uint32 ox = current[0];
    ray_end[0] = (uint16)(object_x - ox);
    uint32 object_y = (uint16)game_progress.camera_aim.position.xyz.y;
    uint32 oy = current[1];
    ray_end[1] = (uint16)(object_y - oy);
    uint32 object_z = (uint16)game_progress.camera_aim.position.xyz.z;
    uint32 oz = current[2];
    ray_end[2] = (uint16)(object_z - oz);
    RotateVectorXY(ray_end, (uint32)angle);
    UpdateTarget();
    ox = current[0];
    uint32 local_x = ray_end[0];
    oy = current[1];
    uint32 local_y = ray_end[1];
    oz = current[2];
    uint32 local_z = ray_end[2];
    uint32 flags = game_progress.camera_control_flags;
    uint32 end_x = ox + local_x;
    uint32 end_y = oy + local_y;
    uint32 end_z = oz + local_z;
    ray_end[0] = (uint16)(end_x);
    ray_end[1] = (uint16)(end_y);
    ray_end[2] = (uint16)(end_z);
    ray_start[0] = (uint16)(ox);
    ray_start[1] = (uint16)(oy);
    ray_start[2] = (uint16)(oz);
    uint32 mask = (flags & 0x400) == 0 ? uint32(0x01d529e8) : uint32(0x01d52be8);
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    col_state.TraceTerrain(world, ray_end, ray_start, 1, 0, mask, frame);
    uint32 x = ray_end[0];
    game_progress.camera_aim.position.xyz.x = (sint16)(x);
    uint32 y = ray_end[1];
    game_progress.camera_aim.position.xyz.y = (sint16)(y);
    uint32 z = ray_end[2];
    game_progress.camera_aim.position.xyz.z = (sint16)(z);
    return ResetAfterDisplacement();
}

uint32 FollowCamera::HandleEvent(uint32 message, const CameraEventPayload &data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058298, "SLUS_008.06");
    uint32 payload = data.value;
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
        case 0:
            this->InitializeMotion();
            return 1;
        case 1:
            this->Update(frame);
            return 1;
        case 4:
            this->QueryPose(*data.pose, frame);
            return 1;
        case 6:
            this->Reset();
            return 1;
        case 7:
        {
            uint32 mode = game_progress.camera_modes.active_mode;
            if (mode == 19)
                return 0;
            return game_progress.CameraTransitionActive();
        }
        case 8:
        case 9:
            return 1;
        case 10:
            this->HandleModeChange(data.prev_mode, data.value, frame);
            return 1;
        case 11:
            this->RotateAroundTarget((sint16)payload, frame);
            return 1;
        case 12:
        case 13:
        {
            sint32 previous = (sint16)this->motion_distance;
            sint32 current = (sint16)game_progress.camera_base_distance;
            uint32 cur_bits = game_progress.camera_base_distance;
            if (previous != current)
            {
                this->motion_distance = (uint16)(cur_bits);
                this->BeginRadiusCorrection(0xffffffff);
            }
            uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_base_pitch;
            uint32 distance = (uint32)(sint32)(sint16)this->motion_distance;
            uint32 value = FollowCamera::HeightFromPitch(angle, distance);
            sint32 saved = (sint16)this->motion_height;
            if (saved == (sint32)(sint16)(value & 0xffff))
                return 1;
            this->motion_height = (uint16)(value);
            this->BeginRadiusCorrection(0xffffffff);
            game_progress.UpdateCameraHeightOffset(this->current);
            return 1;
        }
        case 16:
            this->ApplyPosition(payload);
            return 1;
        case 17:
        {
            uint32 mode = game_progress.camera_modes.transition_mode;
            this->motion_radius = (uint32)(payload);
            this->motion_distance = (uint16)(payload);
            this->motion_radius_prev = (uint32)(payload);
            if (mode == 0)
                this->ApplyPosition(0);
            return 1;
        }
        case 18:
        {
            uint32 distance = (uint32)(sint32)(sint16)this->motion_distance;
            uint32 angle = (uint32)(sint32)(sint16)(payload & 0xffff);
            uint32 value = FollowCamera::HeightFromPitch(angle, distance);
            uint32 mode = game_progress.camera_modes.transition_mode;
            this->motion_height = (uint16)(value);
            if (mode == 0)
                this->ApplyPosition(0);
            else
            {
                this->BeginRadiusCorrection((sint32)mode < 51 ? uint32(0xffffffff) : uint32(32));
                game_progress.UpdateCameraHeightOffset(this->current);
            }
            return 1;
        }
        case 19:
            this->motion_yaw = (uint32)(payload);
            this->ApplyPosition(0);
            return 1;
        case 22:
        case 23:
            game_progress.ActivateCameraOverride();
            return 1;
        case 24:
        {
            if (payload != 19 && payload != 6)
                return 0;
            ObjectSlot *player = &player_lifecycle.default_slot;
            uint32 state = player->state.behavior.player.mode;
            return state == 1 ? 1 : 0;
        }
        case 26:
            this->SetTracking(payload);
            return 1;
        default:
            return 0;
    }
}

uint32 FollowCamera::ComputeHeightBoundDelta(uint16 *delta)
{
    FUNCTION_MARKER(0x8005851c, "SLUS_008.06");
    delta[0] = (uint16)0;
    delta[1] = (uint16)0;
    delta[2] = (uint16)0;
    uint32 flags = this->motion_flags;
    if ((flags & 4) != 0)
        this->motion_flags = flags | 1;
    flags = this->motion_flags;
    if ((flags & 1) == 0)
        return 0;
    uint32 angle = game_progress.camera_tuning.height_bound_angle;
    uint32 sine = FixedSine(angle);
    uint32 distance = (uint32)(sint32)(sint16)this->motion_distance;
    uint32 product = distance * sine;
    uint32 object_z = (uint16)game_progress.camera_aim.position.xyz.z;
    uint32 offset = (uint16)this->height_offset;
    uint32 bound = (uint32)((sint32)(uint32(0) - product) >> 12) + offset;
    uint32 state_z = this->current[2];
    uint32 difference = object_z - (state_z - 32);
    sint32 signed_difference = (sint16)(difference & 0xffff);
    sint32 signed_bound = (sint16)(bound & 0xffff);
    uint32 sel;
    if (signed_difference > 0 ? signed_difference >= signed_bound : signed_bound <= 0)
        sel = bound;
    else
        sel = (sint16)(difference & 0xffff) < 0 ? 0 : difference;
    state_z = this->current[2];
    object_z = (uint16)game_progress.camera_aim.position.xyz.z;
    uint32 correction = state_z + sel - object_z;
    sint32 signed_correction = (sint16)(correction & 0xffff);
    if (signed_correction >= 32)
        correction = 32;
    else if (signed_correction < 0)
        correction = 0;
    uint32 previous = delta[2];
    uint32 result = correction + previous;
    delta[2] = (uint16)result;
    return result;
}

uint32 FollowCamera::ComputeTraceSideStep(uint16 *delta)
{
    FUNCTION_MARKER(0x80058680, "SLUS_008.06");
    delta[0] = (uint16)0;
    delta[1] = (uint16)0;
    delta[2] = (uint16)0;
    uint32 flags = this->motion_flags;
    if ((flags & 1) != 0)
        return 1;
    sint32 turn = (sint16)this->trace_turn;
    if (turn < 0)
        turn = -turn;
    bool active = false;
    if (turn < 100)
    {
        uint32 mode = game_progress.mapped_controls[0].buttons.held;
        active = (mode & 15) == 2;
    }
    if (!active)
    {
        uint32 diagnostics = game_progress.camera_options;
        if ((diagnostics & 16) == 0)
            return 0;
    }
    uint32 direction = this->trace_dir;
    uint32 x = this->trace_delta[0];
    uint32 y = this->trace_delta[1];
    uint32 z = this->trace_delta[2];
    uint16 vector[3] = {(uint16)x, (uint16)y, (uint16)z};
    uint32 angle = (direction & 0x8000) != 0 ? uint32(1024) : uint32(0xfffffc00);
    RotateVectorXY(vector, angle);
    ScaleVectorToLength(vector, 32, vector[0], vector[1], vector[2]);
    x = vector[0];
    delta[0] = (uint16)x;
    y = vector[1];
    delta[1] = (uint16)y;
    z = vector[2];
    delta[2] = (uint16)z;
    return z;
}

uint32 FollowCamera::BeginRadiusCorrection(uint32 limit)
{
    FUNCTION_MARKER(0x80058798, "SLUS_008.06");
    uint32 value = limit;
    if ((sint32)(limit << 16) <= 0)
        value = (uint16)game_progress.camera_tuning.default_radius_limit;
    radius_limit = (uint16)(value);
    uint32 flags = motion_flags;
    uint32 result = flags | 0x200;
    motion_flags = result;
    return result;
}

uint32 FollowCamera::ComputeRadiusLimitDelta(const uint16 *position, uint16 *delta)
{
    FUNCTION_MARKER(0x800587e0, "SLUS_008.06");
    delta[0] = (uint16)0;
    delta[1] = (uint16)0;
    delta[2] = (uint16)0;
    uint32 flags = this->motion_flags;
    uint32 radius_bits = (uint16)this->radius_limit;
    if ((flags & 0x200) == 0)
        return 0;
    this->motion_flags = flags | 0x80000;
    uint16 correction[3];
    uint16 target[3];
    CalculateTargetPosition(target);
    uint32 target_x = target[0];
    uint32 pos_x = position[0];
    uint32 target_y = target[1];
    uint32 difference_x = target_x - pos_x;
    correction[0] = (uint16)difference_x;
    uint32 pos_y = position[1];
    uint32 difference_y = target_y - pos_y;
    uint32 target_z = target[2];
    correction[1] = (uint16)difference_y;
    uint32 pos_z = position[2];
    uint32 difference_z = target_z - pos_z;
    correction[2] = (uint16)difference_z;
    bool pos_finished = false;
    if (((difference_x | difference_y | difference_z) & 0xffff) != 0)
    {
        sint32 x = (sint16)correction[0];
        uint32 square_x = (uint32)(x * x);
        sint32 y = (sint16)correction[1];
        uint32 square_y = (uint32)(y * y);
        sint32 z = (sint16)correction[2];
        uint32 square_z = (uint32)(z * z);
        sint32 radius = (sint16)(radius_bits & 0xffff);
        sint32 sq_radius = radius * radius;
        uint32 sq_sum = square_x + square_y + square_z;
        if (sq_radius < (sint32)sq_sum)
            ScaleVectorToLength(correction, (uint32)radius, correction[0], correction[1], correction[2]);
        else
        {
            uint32 angle = (uint16)game_progress.camera_aim.saved_angles.euler.x;
            pos_finished = true;
            this->motion_pitch = (uint16)angle;
        }
        uint32 x_out = correction[0];
        delta[0] = (uint16)x_out;
        uint32 y_out = correction[1];
        delta[1] = (uint16)y_out;
        uint32 z_out = correction[2];
        delta[2] = (uint16)z_out;
    }
    else
        pos_finished = true;
    uint32 result = ((uint32)this->target_offset[0] | ((uint32)this->target_offset[1] << 16));
    bool offset_active = result != 0;
    if (!offset_active)
    {
        result = (uint32)(sint32)(sint16)this->target_offset[2];
        offset_active = result != 0;
    }
    bool offset_finished = false;
    if (offset_active)
    {
        sint32 x = (sint16)this->target_offset[0];
        uint32 square_x = (uint32)(x * x);
        sint32 y = (sint16)this->target_offset[1];
        uint32 square_y = (uint32)(y * y);
        sint32 z = (sint16)this->target_offset[2];
        uint32 square_z = (uint32)(z * z);
        uint32 limit_bits = (uint16)game_progress.camera_tuning.target_offset_limit;
        uint32 sq_sum = square_x + square_y + square_z;
        uint32 distance;
        if ((sint32)sq_sum > 0x08000000)
        {
            uint32 root = FixedSquareRoot12(sq_sum);
            if ((sint32)root < 0)
                root += 63;
            distance = (uint32)((sint32)root >> 6);
        }
        else if ((sint32)sq_sum > 0x00080000)
        {
            uint32 root = FixedSquareRoot(sq_sum << 4, 4);
            distance = (uint32)((sint32)(root + 8) >> 4);
        }
        else
        {
            uint32 root = FixedSquareRoot12(sq_sum << 12);
            distance = (uint32)((sint32)root >> 12);
        }
        sint32 limit = (sint16)(limit_bits & 0xffff);
        uint32 cur_radius = (uint32)(sint32)(sint16)this->target_offset[3];
        uint32 change = ChooseCameraAcceleration((uint32)(sint32)(sint16)(distance & 0xffff), cur_radius, (uint32)limit);
        uint32 prev_radius = this->target_offset[3];
        sint32 increment = (sint16)(change & 0xffff);
        uint32 updated = prev_radius + (uint32)increment;
        this->target_offset[3] = (uint16)updated;
        sint32 sel = -limit;
        sint32 signed_updated = (sint16)(updated & 0xffff);
        if (sel < signed_updated)
            sel = signed_updated;
        if (sel >= limit)
            sel = limit;
        this->target_offset[3] = (uint16)((uint32)sel);
        sint32 half_limit = (limit + (limit < 0 ? 1 : 0)) >> 1;
        if (increment == 0 && half_limit >= (sint16)((uint32)sel & 0xffff))
        {
            offset_finished = true;
            this->target_offset[0] = (uint16)(0);
            this->target_offset[1] = (uint16)(0);
            this->target_offset[2] = (uint16)(0);
            this->target_offset[3] = 0;
            result = 0;
        }
        else
        {
            sint32 signed_radius = (sint16)this->target_offset[3];
            uint32 unsigned_radius = this->target_offset[3];
            if (signed_radius != 0)
            {
                uint32 negative_radius = uint32(0) - unsigned_radius;
                uint32 length = (uint32)(sint32)(sint16)(negative_radius & 0xffff);
                ScaleVectorToLength(correction, length, this->target_offset[0], this->target_offset[1], this->target_offset[2]);
            }
            uint32 offset_x = this->target_offset[0];
            uint32 correction_x = correction[0];
            this->target_offset[0] = (uint16)(offset_x - correction_x);
            uint32 offset_y = this->target_offset[1];
            uint32 correction_y = correction[1];
            uint32 offset_z = this->target_offset[2];
            uint32 correction_z = correction[2];
            result = offset_y - correction_y;
            this->target_offset[1] = (uint16)result;
            this->target_offset[2] = (uint16)(offset_z - correction_z);
        }
    }
    else
        offset_finished = true;
    if (pos_finished && offset_finished)
    {
        uint32 cur_flags = this->motion_flags;
        result = cur_flags & 0xfffffdff;
        this->motion_flags = result;
    }
    return result;
}

uint32 FollowCamera::UseDirectMotion() const
{
    FUNCTION_MARKER(0x80058b54, "SLUS_008.06");
    uint32 distance = this->motion_radius;
    if ((sint32)distance < 1300)
        return 1;
    uint32 enabled = game_progress.camera_heading_override;
    if (enabled != 0)
        return 1;
    uint32 state = game_progress.camera_bypass;
    return state != 0 ? 1 : 0;
}

uint32 FollowCamera::CheckMovementTilt(const uint16 *vector, const uint16 *position)
{
    FUNCTION_MARKER(0x80058ba4, "SLUS_008.06");
    uint32 saved_z = vector[2];
    sint32 x = (sint16)vector[0];
    uint32 square_x = (uint32)(x * x);
    sint32 y = (sint16)vector[1];
    uint32 square_y = (uint32)(y * y);
    uint32 sq_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)sq_sum > 0x08000000)
    {
        uint32 root = FixedSquareRoot12(sq_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)sq_sum > 0x00080000)
    {
        uint32 root = FixedSquareRoot(sq_sum << 4, 4);
        horizontal = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = FixedSquareRoot12(sq_sum << 12);
        horizontal = (uint32)((sint32)root >> 12);
    }
    uint32 tilt = AngleFromXY((uint32)(sint32)(sint16)(saved_z & 0xffff), horizontal);
    uint32 limit = game_progress.camera_tuning.tilt_limit;
    uint32 angle = tilt & 0xfff;
    if ((sint32)limit < (sint32)angle || angle < 0x404)
    {
        uint32 previous = this->movement_timer;
        sint32 threshold = (sint32)game_progress.camera_tuning.movement_threshold;
        uint32 incremented = previous + 1;
        this->movement_timer = (uint32)(incremented);
        if ((sint32)incremented >= threshold)
        {
            uint32 flags = this->motion_flags;
            this->motion_flags = flags | 0x4000;
        }
    }
    else
    {
        uint32 margin = game_progress.camera_tuning.tilt_margin;
        if ((sint32)angle < (sint32)(limit - margin))
            this->movement_timer = (uint32)(0);
    }
    sint32 pos_z = (sint16)position[2];
    sint32 state_z = (sint16)this->current[2];
    if (state_z >= pos_z + 700 || state_z <= pos_z - 2000)
    {
        uint32 flags = this->motion_flags;
        uint32 result = flags | 0x4000;
        this->motion_flags = result;
        return result;
    }
    return 1;
}

uint32 FollowCamera::CheckPitchDifference(const uint16 *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058d50, "SLUS_008.06");
    sint32 target_angle = (sint16)this->motion_target_pitch;
    sint32 cur_angle = (sint16)this->motion_pitch;
    uint32 frame = guest_stack - 0x28;
    if (target_angle == cur_angle)
        return (uint32)cur_angle;
    uint32 flags = this->motion_flags;
    if ((flags & 1) != 0)
        return 1;
    uint32 movement = player_lifecycle.QueryCameraMovement(&player_lifecycle.default_slot, frame);
    if (movement == 0)
        return 0;
    uint32 state_x = this->current[0];
    uint32 pos_x = position[0];
    uint32 delta_x = state_x - pos_x;
    sint32 x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(x * x);
    uint32 state_y = this->current[1];
    uint32 pos_y = position[1];
    uint32 delta_y = state_y - pos_y;
    sint32 y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(y * y);
    uint32 state_z = this->current[2];
    uint32 pos_z = position[2];
    uint32 saved_angle = (uint16)this->motion_pitch;
    uint32 delta_z = state_z - pos_z;
    uint32 sq_sum = square_x + square_y;
    uint32 horizontal;
    if ((sint32)sq_sum > 0x08000000)
    {
        uint32 root = FixedSquareRoot12(sq_sum);
        if ((sint32)root < 0)
            root += 63;
        horizontal = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)sq_sum > 0x00080000)
    {
        uint32 root = FixedSquareRoot(sq_sum << 4, 4);
        horizontal = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = FixedSquareRoot12(sq_sum << 12);
        horizontal = (uint32)((sint32)root >> 12);
    }
    uint32 angle = AngleFromXY((uint32)(sint32)(sint16)(delta_z & 0xffff), horizontal);
    uint32 difference = AngleDifference(angle & 0xfff, (uint32)(sint32)(sint16)(saved_angle & 0xffff));
    sint32 signed_difference = (sint16)(difference & 0xffff);
    sint32 threshold = (sint32)game_progress.camera_tuning.pitch_difference_threshold;
    uint32 result = uint32(0) - (uint32)signed_difference;
    if (threshold < (sint32)result)
    {
        uint32 cur_flags = this->motion_flags;
        result = cur_flags | 0x4000;
        this->motion_flags = result;
    }
    return result;
}

uint32 FollowCamera::DecayHeightOffset()
{
    FUNCTION_MARKER(0x80058ed0, "SLUS_008.06");
    uint32 active = this->target_moving;
    if (active == 0)
        return 0;
    uint32 offset = this->height_offset;
    if (offset == 0)
        return active;
    uint32 mag = (sint32)offset < 0 ? uint32(0) - offset : offset;
    if ((sint32)mag < 81)
    {
        this->height_offset = (uint32)(0);
        return 1;
    }
    uint32 result = (sint32)offset <= 0 ? offset + 80 : offset - 80;
    this->height_offset = (uint32)(result);
    return result;
}

uint32 FollowCamera::ComputeTargetMotionDelta(const uint16 *position, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058f48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint16 controlled_pos[3];
    uint16 motion[3];
    uint16 change[3];
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    uint32 movement = player_lifecycle.QueryCameraMovement(&ObjectSlot::Checked(subject), frame);
    uint32 controlled_x = (uint16)player_lifecycle.default_slot.state.render.ground_pos.xyz.x;
    controlled_pos[0] = (uint16)controlled_x;
    uint32 controlled_y = (uint16)player_lifecycle.default_slot.state.render.ground_pos.xyz.y;
    controlled_pos[1] = (uint16)controlled_y;
    uint32 controlled_z = (uint16)player_lifecycle.default_slot.state.render.ground_pos.xyz.z;
    controlled_pos[2] = (uint16)controlled_z;
    if (movement == 0)
    {
        sint32 signed_z = player_lifecycle.default_slot.state.render.ground_pos.xyz.z;
        sint32 prev_z = (sint16)this->prev_pos[2];
        uint32 prev_bits = this->prev_pos[2];
        if (signed_z < prev_z)
            controlled_pos[2] = (uint16)prev_bits;
    }
    uint32 local_x = controlled_pos[0];
    uint32 prev_x = this->prev_pos[0];
    uint32 local_y = controlled_pos[1];
    uint32 prev_y = this->prev_pos[1];
    uint32 local_z = controlled_pos[2];
    change[0] = (uint16)(local_x - prev_x);
    uint32 prev_z = this->prev_pos[2];
    change[1] = (uint16)(local_y - prev_y);
    uint32 height_change = local_z - prev_z;
    change[2] = (uint16)height_change;
    sint32 absolute_change = (sint16)(height_change & 0xffff);
    if (absolute_change < 0)
        absolute_change = -absolute_change;
    if (absolute_change >= 61)
        motion[2] = 0;
    this->prev_pos[0] = (uint16)local_x;
    this->prev_pos[1] = (uint16)local_y;
    this->prev_pos[2] = (uint16)local_z;
    uint32 cur_x = this->current[0];
    uint32 old_x = this->previous[0];
    motion[0] = (uint16)(cur_x - old_x);
    uint32 cur_y = this->current[1];
    uint32 old_y = this->previous[1];
    motion[1] = (uint16)(cur_y - old_y);
    uint32 cur_z = this->current[2];
    uint32 old_z = this->previous[2];
    motion[2] = (uint16)(cur_z - old_z);
    if (movement == 0)
    {
        uint32 prev_movement = this->prev_movement;
        if (prev_movement != 0)
        {
            uint32 saved_z = (uint32)(sint32)game_progress.camera_aim.position.xyz.z;
            this->prev_z = (uint32)(saved_z);
        }
    }
    uint32 motion_x = motion[0];
    delta[0] = (uint16)motion_x;
    uint32 motion_y = motion[1];
    delta[1] = (uint16)motion_y;
    uint32 direct = this->UseDirectMotion();
    if (direct != 0)
    {
        uint32 motion_z = motion[2];
        delta[2] = (uint16)motion_z;
        return motion_z;
    }
    uint32 flags = this->motion_flags;
    uint32 blocked = flags & 0x440;
    if (blocked != 0)
    {
        delta[2] = 0;
        return blocked;
    }
    if (movement != 0)
    {
        sint32 motion_z = (sint16)motion[2];
        sint32 limit = (sint32)game_progress.camera_tuning.vertical_motion_limit;
        if (motion_z < 0)
            motion_z = -motion_z;
        sint32 short_motion = (sint16)((uint32)motion_z & 0xffff);
        if (short_motion < limit)
            limit = short_motion;
        limit = (sint16)((uint32)limit & 0xffff);
        uint32 change_bits = change[2];
        delta[2] = (uint16)change_bits;
        sint32 change = (sint16)(change_bits & 0xffff);
        sint32 sel = -limit;
        if (sel < change)
            sel = change;
        uint32 result = sel < limit ? 1 : 0;
        if (result == 0)
            sel = limit;
        delta[2] = (uint16)((uint32)sel);
        return result;
    }
    if ((flags & 0x4000) != 0)
    {
        uint32 motion_z = motion[2];
        delta[2] = (uint16)motion_z;
        return motion_z;
    }
    sint32 motion_z = (sint16)motion[2];
    if (motion_z >= 0)
        return 0;
    sint32 pos_z = (sint16)position[2];
    uint32 saved_z = this->prev_z;
    uint32 result = (sint32)saved_z < pos_z ? 1 : 0;
    uint32 correction = saved_z - (uint32)pos_z;
    if (result == 0)
        return 0;
    result = (sint32)correction < motion_z ? 1 : 0;
    if (result != 0)
        correction = (uint32)motion_z;
    if ((sint32)correction > 0)
        correction = 0;
    motion[2] = (uint16)correction;
    return result;
}

uint32 FollowCamera::ComputeVerticalDelta(const uint16 *position, uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80059200, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    CheckPitchDifference(position, frame);
    uint16 relative[3];
    uint32 state_x = this->current[0];
    uint32 pos_x = position[0];
    relative[0] = (uint16)(state_x - pos_x);
    uint32 state_y = this->current[1];
    uint32 pos_y = position[1];
    relative[1] = (uint16)(state_y - pos_y);
    uint32 state_z = this->current[2];
    uint32 pos_z = position[2];
    relative[2] = (uint16)(state_z - pos_z);
    CheckMovementTilt(relative, position);
    uint32 movement = player_lifecycle.QueryCameraMovement(&player_lifecycle.default_slot, frame);
    uint32 selection = 0;
    uint32 active = this->target_moving;
    uint32 flags;
    if (active == 0)
        flags = this->motion_flags;
    else
    {
        flags = this->motion_flags;
        if ((flags & 6) == 0 && (movement & 0xffff) != 0)
        {
            selection = (flags & 0x800) == 0 ? 1 : 0;
            flags = this->motion_flags;
        }
    }
    if ((flags & 0x4000) != 0)
        selection = 2;
    if ((flags & 2) == 0)
    {
        uint32 cur_active = this->target_moving;
        if (cur_active != 0 && (flags & 1) != 0)
            this->motion_flags = flags & 0xfffffffe;
    }
    uint32 state_height = this->target[2];
    uint32 tilt_height = (uint16)this->motion_height;
    uint32 offset = (uint16)this->height_offset;
    pos_z = position[2];
    uint32 difference = state_height + tilt_height + offset - pos_z;
    uint32 limit_bits = (uint16)((movement & 0xffff) != 0 ? game_progress.camera_tuning.moving_vertical_limit : game_progress.camera_tuning.idle_vertical_limit);
    if ((difference & 0xffff) != 0 && selection != 0)
    {
        uint32 previous = (uint16)this->vertical_speed;
        uint32 increment = (uint16)game_progress.camera_tuning.vertical_acceleration;
        uint32 updated = previous + increment;
        this->vertical_speed = (uint16)updated;
        sint32 signed_updated = (sint16)(updated & 0xffff);
        sint32 signed_limit = (sint16)(limit_bits & 0xffff);
        uint32 sel = limit_bits;
        if (signed_updated > 0 ? signed_updated < signed_limit : signed_limit > 0)
        {
            sint32 cur_speed = (sint16)this->vertical_speed;
            sel = cur_speed < 0 ? 0 : (uint32)cur_speed;
        }
        this->vertical_speed = (uint16)sel;
    }
    else
    {
        uint32 previous = (uint16)this->vertical_speed;
        sint32 increment = (sint32)game_progress.camera_tuning.vertical_acceleration;
        sint32 reduced = (sint32)(previous << 16) >> 17;
        this->vertical_speed = (uint16)((uint32)reduced);
        if (reduced < increment)
            this->vertical_speed = 0;
    }
    sint32 absolute_difference = (sint16)(difference & 0xffff);
    sint32 speed = (sint16)this->vertical_speed;
    if (absolute_difference < 0)
        absolute_difference = -absolute_difference;
    if (absolute_difference < speed && (movement & 0xffff) != 0)
    {
        uint32 cur_flags = this->motion_flags;
        this->motion_flags = cur_flags & 0xffffbfff;
    }
    if (selection != 0)
    {
        delta[2] = (uint16)difference;
        sint32 cur_speed = (sint16)this->vertical_speed;
        if (cur_speed != 0)
        {
            sint32 sel = -cur_speed;
            sint32 signed_difference = (sint16)(difference & 0xffff);
            if (sel < signed_difference)
                sel = signed_difference;
            if (sel >= cur_speed)
                sel = cur_speed;
            delta[2] = (uint16)((uint32)sel);
        }
        uint32 cur_flags = this->motion_flags;
        this->motion_flags = cur_flags | 0x80000;
    }
    DecayHeightOffset();
    uint32 result = (uint32)(sint32)(sint16)(movement & 0xffff);
    this->prev_movement = (uint32)(result);
    return result;
}

uint32 FollowCamera::ApproachPitch(uint32 angle)
{
    FUNCTION_MARKER(0x800594ec, "SLUS_008.06");
    bool direct = UseDirectMotion() != 0;
    if (!direct)
    {
        uint32 offset = this->height_offset;
        direct = offset != 0;
    }
    uint32 target_pitch;
    uint32 limit;
    if (direct)
    {
        target_pitch = angle;
        limit = 32;
    }
    else
    {
        uint32 flags = this->motion_flags;
        if ((flags & 0x80000) == 0)
            return 0;
        uint32 height = (uint32)(sint32)(sint16)this->motion_height;
        uint32 distance = (uint32)(sint32)(sint16)this->motion_distance;
        target_pitch = AngleFromXY(uint32(0) - height, distance);
        limit = (uint16)game_progress.camera_tuning.pitch_step;
    }
    sint32 step = (sint16)(limit & 0xffff);
    if (step == 0)
        return 0;
    uint32 current_pitch = (uint32)(sint32)(sint16)this->motion_pitch;
    uint32 requested = (uint32)(sint32)(sint16)(target_pitch & 0xffff);
    uint32 difference = AngleDifference(current_pitch, requested);
    sint32 delta = (sint16)(difference & 0xffff);
    if (delta != 0)
    {
        sint32 sel = -step;
        if (sel < delta)
            sel = delta;
        if (sel >= step)
            sel = step;
        uint32 prev_pitch = (uint16)this->motion_pitch;
        this->motion_pitch = (uint16)(prev_pitch + (uint32)sel);
    }
    uint32 value = (uint16)this->motion_pitch;
    uint32 wrapped = value & 0xfff;
    this->motion_pitch = (uint16)(wrapped);
    uint32 result = wrapped - 4096;
    if (wrapped >= 0x800)
        this->motion_pitch = (uint16)(result);
    return result;
}

uint32 FollowCamera::ComputeTrackingDelta(const uint16 *position, uint16 *delta)
{
    FUNCTION_MARKER(0x80059624, "SLUS_008.06");
    uint32 mode = game_progress.camera_tracking_mode;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 flags = this->motion_flags;
    if ((flags & 0x400) != 0)
        return 0x400;
    uint32 movement = player_lifecycle.default_slot.state.behavior.player.mode;
    if (movement == 1)
        return 1;
    uint32 game_flags = game_progress.mapped_controls[0].buttons.held;
    if ((game_flags & 0x400) == 0)
        this->input_hold_timer = (uint32)(0);
    else
    {
        uint32 counter = this->input_hold_timer;
        if (counter == 0)
        {
            uint32 angle = this->motion_radius;
            this->motion_radius_prev = (uint32)(angle);
        }
        uint32 input_flags = game_progress.camera_control_flags;
        uint32 incremented = counter + 1;
        this->input_hold_timer = (uint32)(incremented);
        if ((input_flags & 0x100) == 0 && (sint32)incremented >= 10)
        {
            uint32 cur_mode = game_progress.camera_tracking_mode;
            mode = cur_mode != 1 ? 1 : 0;
        }
    }
    if (mode == 1)
        return ProjectTargetMotion(position, delta, 4096);
    if (mode == 0 || mode == 3)
        return ComputeFacingDelta(position, delta);
    return 3;
}

uint32 FollowCamera::ProjectTargetMotion(const uint16 *position, uint16 *delta, uint32 scale)
{
    FUNCTION_MARKER(0x80059740, "SLUS_008.06");
    uint16 axis[3];
    uint32 active = this->target_moving;
    if (active == 0)
        return 0;
    uint32 state_x = this->current[0];
    uint32 pos_x = position[0];
    axis[0] = (uint16)(state_x - pos_x);
    uint32 state_y = this->current[1];
    uint32 pos_y = position[1];
    axis[2] = 0;
    axis[1] = (uint16)(state_y - pos_y);
    sint32 cur_x = (sint16)this->current[0];
    sint32 prev_x = (sint16)this->previous[0];
    uint32 motion_x = (uint32)(cur_x - prev_x);
    sint32 cur_y = (sint16)this->current[1];
    sint32 prev_y = (sint16)this->previous[1];
    uint32 motion_z = 0;
    uint32 motion_y = (uint32)(cur_y - prev_y);
    RotateVectorXY(axis, uint32(0xfffffc00));
    NormalizeVectorFixed(axis);
    uint32 axis_x = (uint32)(sint32)(sint16)axis[0];
    uint32 product_x = motion_x * axis_x;
    uint32 axis_y_bits = axis[1];
    uint32 axis_y = (uint32)(sint32)(sint16)(axis_y_bits & 0xffff);
    uint32 product_y = motion_y * axis_y;
    uint32 axis_z_bits = axis[2];
    uint32 axis_z = (uint32)(sint32)(sint16)(axis_z_bits & 0xffff);
    uint32 product_z = motion_z * axis_z;
    uint32 sum = product_x + product_y + product_z;
    if ((sint32)sum < 0)
        sum += 4095;
    uint32 projection = (uint32)((sint32)sum >> 12);
    uint32 flags = game_progress.camera_options;
    if ((flags & 0x80000) != 0)
    {
        uint32 timer = (uint16)this->tracking_delay;
        uint32 begin = (uint16)game_progress.camera_tuning.tracking_ramp_start;
        uint32 elapsed = timer - begin;
        if ((elapsed & 0x8000) != 0)
            elapsed = 0;
        uint32 end = (uint16)game_progress.camera_tuning.tracking_ramp_end;
        sint32 duration = (sint16)((end - begin) & 0xffff);
        if (duration > 0)
        {
            uint32 coefficient = game_progress.camera_tuning.proj_percent;
            uint32 scaled = projection * coefficient;
            scaled *= (uint32)(sint32)(sint16)(elapsed & 0xffff);
            projection = (uint32)((sint32)scaled / (duration * 100));
        }
    }
    uint32 negative_proj = uint32(0) - projection;
    uint32 quotients[3];
    for (uint32 index = 0; index != 3; ++index)
    {
        uint32 component;
        if (index == 0)
            component = (uint32)(sint32)(sint16)axis[0];
        else
        {
            uint32 bits = axis[index];
            component = (uint32)(sint32)(sint16)(bits & 0xffff);
        }
        uint32 numerator = component * negative_proj;
        if (scale == 0)
            quotients[index] = (sint32)numerator < 0 ? 1 : uint32(0xffffffff);
        else if (numerator == 0x80000000 && scale == 0xffffffff)
            quotients[index] = uint32(0x80000000);
        else
            quotients[index] = (uint32)((sint32)numerator / (sint32)scale);
    }
    sint32 x = (sint32)quotients[0];
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    delta[0] = (uint16)((uint32)x);
    sint32 y = (sint32)quotients[1];
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    delta[1] = (uint16)((uint32)y);
    sint32 z = (sint32)quotients[2];
    if (z < -32767)
        z = -32767;
    uint32 result = z > 32767 ? 1 : 0;
    if (result != 0)
        z = 32767;
    delta[2] = (uint16)((uint32)z);
    return result;
}

uint32 FollowCamera::ProjectMotionAndTurn(const uint16 *position, uint16 *delta)
{
    FUNCTION_MARKER(0x800599e0, "SLUS_008.06");
    uint32 active = this->target_moving;
    uint32 saved_angle = (uint16)game_progress.camera_aim.saved_angles.euler.z;
    if (active != 0)
    {
        uint32 flags = this->tracking_input.flags;
        this->tracking_input.flags = (uint32)(flags & 0xffffffcf);
    }
    uint32 fixed_scale = game_progress.camera_input_timeout;
    uint32 scale = 4096;
    if (fixed_scale == 0)
        scale = game_progress.camera_turn_scale;
    ProjectTargetMotion(position, delta, scale);
    uint32 flags = this->tracking_input.flags;
    if ((flags & 2) == 0)
        return uint32(0xfffffffd);
    this->tracking_input.flags = (uint32)(flags & 0xfffffffd);
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    uint32 facing = (uint16)ObjectSlot::Checked(subject).state.render.pose.angles.euler.z;
    uint32 opposite = facing + 2048;
    uint32 difference = AngleDifference((uint32)(sint32)(sint16)(opposite & 0xffff), (uint32)(sint32)(sint16)(saved_angle & 0xffff));
    sint32 signed_difference = (sint16)(difference & 0xffff);
    if (signed_difference == 0)
        return uint32(0xffffffcf);
    uint32 cur_flags = this->tracking_input.flags;
    uint32 cleared = cur_flags & 0xffffffcf;
    this->tracking_input.flags = (uint32)(cleared);
    uint32 direction = signed_difference > 0 ? uint32(0x10) : uint32(0x20);
    this->tracking_input.flags = (uint32)(cleared | direction);
    uint32 signed_opposite = (uint32)(sint32)(sint16)(opposite & 0xffff);
    uint32 duration = game_progress.camera_tuning.facing_turn_duration;
    uint32 result = signed_opposite - 1024;
    this->tracking_input.turn_angle = (uint32)(result);
    this->tracking_input.turn_duration = (uint32)(duration);
    return result;
}

uint32 FollowCamera::ComputeFacingDelta(const uint16 *position, uint16 *delta)
{
    FUNCTION_MARKER(0x80059af8, "SLUS_008.06");
    return ProjectMotionAndTurn(position, delta);
}

uint32 FollowCamera::ComputeRadiusDelta(const uint16 *position, uint16 *delta)
{
    FUNCTION_MARKER(0x80059b18, "SLUS_008.06");
    uint16 radial[3];
    uint16 target[3];
    uint16 correction[3];
    sint32 initial_radius = (sint16)this->motion_distance;
    uint32 sq_radius = (uint32)(initial_radius * initial_radius);
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    uint32 flags = this->motion_flags;
    if ((flags & 0x200) != 0)
        return 0x200;
    uint32 active = this->target_moving;
    if (active == 0)
        return 0;
    uint32 pos_x = position[0];
    uint32 state_x = this->current[0];
    uint32 delta_x = pos_x - state_x;
    sint32 x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(x * x);
    radial[0] = (uint16)delta_x;
    uint32 pos_y = position[1];
    uint32 state_y = this->current[1];
    uint32 delta_y = pos_y - state_y;
    sint32 y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(y * y);
    radial[2] = 0;
    uint32 sq_sum = square_x + square_y;
    radial[1] = (uint16)delta_y;
    if (sq_sum == sq_radius)
        return (uint32)y;
    if (x != 0 || y != 0)
    {
        uint32 radius = (uint32)(sint32)(sint16)this->motion_distance;
        ScaleVectorToLength(target, radius, radial[0], radial[1], radial[2]);
        uint32 local_x = target[0];
        state_x = this->current[0];
        target[0] = (uint16)(local_x + state_x);
        uint32 local_y = target[1];
        state_y = this->current[1];
        target[1] = (uint16)(local_y + state_y);
        uint32 local_z = target[2];
        uint32 state_z = this->current[2];
        target[2] = (uint16)(local_z + state_z);
    }
    else
    {
        uint32 angle = (uint32)(sint32)(sint16)this->motion_yaw;
        uint32 radius = (uint16)this->motion_distance;
        target[0] = 0;
        target[2] = 0;
        target[1] = (uint16)(uint32(0) - radius);
        RotateVectorXY(target, angle);
    }
    uint32 local_x = target[0];
    pos_x = position[0];
    correction[0] = (uint16)(local_x - pos_x);
    uint32 local_y = target[1];
    pos_y = position[1];
    correction[2] = 0;
    correction[1] = (uint16)(local_y - pos_y);
    uint32 distance;
    if ((sint32)sq_sum > 0x08000000)
    {
        uint32 root = FixedSquareRoot12(sq_sum);
        if ((sint32)root < 0)
            root += 63;
        distance = (uint32)((sint32)root >> 6);
    }
    else if ((sint32)sq_sum > 0x00080000)
    {
        uint32 root = FixedSquareRoot(sq_sum << 4, 4);
        distance = (uint32)((sint32)(root + 8) >> 4);
    }
    else
    {
        uint32 root = FixedSquareRoot12(sq_sum << 12);
        distance = (uint32)((sint32)root >> 12);
    }
    uint32 radius = (uint16)this->motion_distance;
    sint32 difference = (sint16)((radius - distance) & 0xffff);
    if (difference < 0)
        difference = -difference;
    sint32 limit = (sint32)game_progress.camera_tuning.radius_correction_limit;
    sint32 short_difference = (sint16)((uint32)difference & 0xffff);
    if (short_difference < limit)
        limit = short_difference;
    uint32 length = (uint32)(sint32)(sint16)((uint32)limit & 0xffff);
    ScaleVectorToLength(correction, length, correction[0], correction[1], correction[2]);
    uint32 prev_x = delta[0];
    uint32 correction_x = correction[0];
    delta[0] = (uint16)(prev_x + correction_x);
    uint32 prev_y = delta[1];
    uint32 correction_y = correction[1];
    delta[1] = (uint16)(prev_y + correction_y);
    uint32 prev_z = delta[2];
    uint32 correction_z = correction[2];
    uint32 result = prev_z + correction_z;
    delta[2] = (uint16)result;
    return result;
}

uint32 FollowCamera::ProjectedPitch(const uint16 *vector, uint32 yaw) const
{
    FUNCTION_MARKER(0x80059fd8, "SLUS_008.06");
    uint32 shifted_angle = (uint32)(sint32)(sint16)((yaw + 1024) & 0xffff);
    uint16 axis[3] = {4096, 0, 0};
    RotateVectorXY(axis, shifted_angle);
    sint32 axis_x = (sint16)axis[0];
    sint32 vector_x = (sint16)vector[0];
    uint32 product_x = (uint32)(axis_x * vector_x);
    sint32 axis_y = (sint16)axis[1];
    sint32 vector_y = (sint16)vector[1];
    uint32 product_y = (uint32)(axis_y * vector_y);
    sint32 vector_z = (sint16)vector[2];
    sint32 axis_z = (sint16)axis[2];
    uint32 product_z = (uint32)(axis_z * vector_z);
    uint32 projection = uint32(0) - (product_x + product_y + product_z);
    if ((sint32)projection < 0)
        projection += 4095;
    uint32 horizontal = (uint32)((sint32)projection >> 12);
    uint32 result = AngleFromXY(uint32(0) - (uint32)vector_z, horizontal);
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

uint32 FollowCamera::LimitPitch(const CameraPose &pose, uint32 angle, uint32 yaw) const
{
    FUNCTION_MARKER(0x8005a088, "SLUS_008.06");
    uint16 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference[axis] = (uint16)((uint32)pose.position[axis] - target[axis]);
    }
    uint32 value = ProjectedPitch(difference, (uint32)(sint32)(sint16)yaw);
    uint32 lower_width = (uint16)game_progress.camera_tuning.lower_pitch_width;
    uint32 lower_radius = (uint16)game_progress.camera_tuning.lower_pitch_radius;
    uint32 upper_width = (uint16)game_progress.camera_tuning.upper_pitch_width;
    uint32 lower_center = angle - lower_width;
    uint32 lower_band_start = lower_center - lower_radius;
    uint32 lower_band_end = lower_radius + lower_center;
    uint32 upper_center = angle + upper_width;
    uint32 upper_radius = (uint16)game_progress.camera_tuning.upper_pitch_radius;
    uint32 upper_band_start = upper_center - upper_radius;
    uint32 upper_band_end = upper_radius + upper_center;
    sint32 signed_val = (sint16)(value & 0xffff);
    uint32 result;
    if ((sint16)(lower_band_start & 0xffff) >= signed_val)
        result = value + lower_width;
    else if ((sint16)(lower_band_end & 0xffff) >= signed_val)
    {
        sint32 delta = (sint16)((lower_band_end - value) & 0xffff);
        sint32 square = delta * delta;
        uint32 radius = game_progress.camera_tuning.lower_pitch_radius;
        sint32 denominator = (sint32)(radius << 2);
        uint32 quotient = denominator == 0 ? uint32(0xffffffff) : (uint32)(square / denominator);
        result = angle - quotient;
    }
    else if ((sint16)(upper_band_start & 0xffff) >= signed_val)
        result = angle;
    else if ((sint16)(upper_band_end & 0xffff) < signed_val)
        result = value - upper_width;
    else
    {
        sint32 delta = (sint16)((value - upper_band_start) & 0xffff);
        sint32 square = delta * delta;
        uint32 radius = game_progress.camera_tuning.upper_pitch_radius;
        sint32 denominator = (sint32)(radius << 2);
        uint32 quotient = denominator == 0 ? uint32(0xffffffff) : (uint32)(square / denominator);
        result = angle + quotient;
    }
    return (uint32)(sint32)(sint16)(result & 0xffff);
}
