#include <string.h>

#include "game_functions.h"

static uint32 PreserveCameraEventResult(uint32 event_result)
{
    FUNCTION_MARKER(0x8006479C, "SLUS_008.06");
    return event_result;
}

static uint32 IgnoreCameraEndpointHeight(uint32 preserved_result)
{
    FUNCTION_MARKER(0x800126E4, "SLUS_008.06");
    return preserved_result;
}

static uint32 FinishTimedCameraEvent(uint32 event_result)
{
    FUNCTION_MARKER(0x80055150, "SLUS_008.06");
    return PreserveCameraEventResult(event_result);
}

uint32 TimedCamera::SetEndpoints(const CameraAim &aim, const uint16 *position, const sint16 *owner_rot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005437c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 angle = (uint16)aim.target_angles.euler.x;
    target_angles[0] = (uint16)(angle);
    target_angles[1] = (uint16)(0);
    uint32 owner_angle = (uint16)owner_rot[2];
    angle = target_angles[0] & 0xfff;
    target_angles[2] = (uint16)(owner_angle + 0x800);
    target_angles[0] = (uint16)(angle);
    if (angle >= 0x800)
        target_angles[0] = (uint16)(angle - 0x1000);
    sint32 signed_angle = (sint16)target_angles[0];
    angle = target_angles[0];
    if (signed_angle < -950)
        angle = (uint32)-950;
    else if (signed_angle >= -100)
        angle = (uint32)-100;
    target_angles[0] = (uint16)(angle);
    uint32 camera_coord = (uint16)aim.position.xyz.x;
    uint32 pivot_coord = position[0];
    uint32 difference = camera_coord - pivot_coord;
    sint32 x = (sint16)(difference & 0xffff);
    uint32 dx_sq = (uint32)(x * x);
    camera_coord = (uint16)aim.position.xyz.y;
    pivot_coord = position[1];
    difference = camera_coord - pivot_coord;
    sint32 y = (sint16)(difference & 0xffff);
    uint32 dy_sq = (uint32)(y * y);
    uint32 radius_sq = dx_sq + dy_sq;
    uint32 distance;
    if ((sint32)radius_sq > 0x08000000)
    {
        distance = FixedSquareRoot12(radius_sq);
        if ((sint32)distance < 0)
            distance += 63;
        distance = (uint32)((sint32)distance >> 6);
    }
    else if ((sint32)radius_sq > 0x00080000)
    {
        distance = FixedSquareRoot(radius_sq << 4, 4);
        distance = (uint32)((sint32)(distance + 8) >> 4);
    }
    else
    {
        distance = FixedSquareRoot12(radius_sq << 12);
        distance = (uint32)((sint32)distance >> 12);
    }
    start_orbit.radius = (uint16)(distance);
    uint32 height = (uint16)aim.position.xyz.z;
    start_orbit.height = (uint16)(height);
    uint32 cur_angle = (uint32)aim.target_angles.euler.z;
    start_orbit.angle = cur_angle;
    uint16 camera_pos[3];
    aim.CopyPosition(camera_pos);
    game_progress.ResolveCameraEndpoint(target_pos, target_angles, camera_pos, position, owner_rot, 1, frame);
    pivot_coord = position[0];
    camera_coord = target_pos[0];
    difference = camera_coord - pivot_coord;
    x = (sint16)(difference & 0xffff);
    dx_sq = (uint32)(x * x);
    camera_coord = target_pos[1];
    pivot_coord = position[1];
    difference = camera_coord - pivot_coord;
    y = (sint16)(difference & 0xffff);
    dy_sq = (uint32)(y * y);
    radius_sq = dx_sq + dy_sq;
    if ((sint32)radius_sq > 0x08000000)
    {
        distance = FixedSquareRoot12(radius_sq);
        if ((sint32)distance < 0)
            distance += 63;
        distance = (uint32)((sint32)distance >> 6);
    }
    else if ((sint32)radius_sq > 0x00080000)
    {
        distance = FixedSquareRoot(radius_sq << 4, 4);
        distance = (uint32)((sint32)(distance + 8) >> 4);
    }
    else
    {
        distance = FixedSquareRoot12(radius_sq << 12);
        distance = (uint32)((sint32)distance >> 12);
    }
    height = target_pos[2];
    uint32 target_angle = (uint32)(sint16)target_angles[2];
    cur_angle = start_orbit.angle;
    end_orbit.radius = (uint16)(distance);
    cur_angle &= 0xfff;
    end_orbit.height = (uint16)(height);
    end_orbit.angle = target_angle;
    start_orbit.angle = cur_angle;
    if (cur_angle >= 0x800)
        start_orbit.angle = cur_angle - 0x1000;
    target_angle = end_orbit.angle & 0xfff;
    end_orbit.angle = target_angle;
    if (target_angle >= 0x800)
        end_orbit.angle = target_angle - 0x1000;
    turn_dir = 1;
    ChooseDirection();
    angle = target_angles[2] & 0xfff;
    target_angles[2] = (uint16)(angle);
    return angle;
}

uint32 TimedCamera::Step(uint16 position[3], uint16 rotation[4])
{
    FUNCTION_MARKER(0x80054660, "SLUS_008.06");
    uint32 completed = 0;
    if (arc_len == 0)
    {
        const CameraAim &aim = game_progress.camera_aim;
        aim.CopyPosition(position);
        for (uint32 component = 0; component < 4; ++component)
        {
            rotation[component] = (uint16)aim.saved_angles.component[component];
        }
        return 1;
    }
    uint32 angle = (uint32)(sint16)active_orbit.angle;
    uint32 distance = MeasureArc(angle);
    if ((sint32)distance < 128)
    {
        uint32 velocity = orbit_speed;
        if ((sint32)velocity < 0)
            velocity = uint32(0) - velocity;
        if ((sint32)velocity < 65)
        {
            active_orbit = end_orbit;
            completed = 1;
        }
    }
    if (completed == 0)
    {
        uint32 velocity = orbit_speed;
        uint32 change = VelocityChange(distance, velocity);
        velocity = orbit_speed + change;
        orbit_speed = velocity;
        if ((sint32)velocity < -700)
            velocity = (uint32)-700;
        if ((sint32)velocity > 700)
            velocity = 700;
        orbit_speed = velocity;
        AdvanceOrbit(velocity);
    }
    ProjectOrbit(active_orbit, position);
    ComputeDirectionAngles(rotation, (sint16)position[0] - (sint16)pivot[0], (sint16)position[1] - (sint16)pivot[1], (sint16)position[2] - (sint16)pivot[2]);
    return completed;
}

uint32 TimedCamera::ProjectOrbit(const CameraOrbitPoint &polar, uint16 output[3]) const
{
    FUNCTION_MARKER(0x800547F0, "SLUS_008.06");
    uint32 wave = FixedCosine(polar.angle - 0x400);
    uint32 product = (uint32)(sint16)polar.radius * wave;
    output[0] = (uint16)((uint32)((sint32)product >> 12));
    wave = FixedSine(polar.angle - 0x400);
    product = (uint32)(sint16)polar.radius * wave;
    output[1] = (uint16)((uint32)((sint32)product >> 12));
    output[2] = (uint16)polar.height;
    output[0] = (uint16)(output[0] + pivot[0]);
    uint32 result = (uint32)output[1] + pivot[1];
    output[1] = (uint16)result;
    return result;
}

uint32 TimedCamera::ChooseDirection()
{
    FUNCTION_MARKER(0x8005489C, "SLUS_008.06");
    uint32 mag = turn_dir;
    if ((sint32)mag < 0)
        mag = 0u - mag;
    turn_dir = mag;
    uint32 target_angle = end_orbit.angle;
    uint32 cur_angle = start_orbit.angle;
    if ((sint32)cur_angle < (sint32)target_angle)
    {
        uint32 result = 0u - mag;
        if ((sint32)(target_angle - cur_angle) >= 0x801)
        {
            turn_dir = result;
            result = start_orbit.angle;
            result += 0x1000;
            start_orbit.angle = result;
        }
        return result;
    }
    if ((sint32)(cur_angle - target_angle) < 0x800)
    {
        uint32 result = 0u - mag;
        turn_dir = result;
        return result;
    }
    uint32 result = target_angle + 0x1000;
    end_orbit.angle = result;
    return result;
}

uint32 TimedCamera::InterpolateOrbit(uint32 angle, CameraOrbitPoint &sample) const
{
    FUNCTION_MARKER(0x80054918, "SLUS_008.06");
    uint32 target = end_orbit.angle;
    if (angle == target)
    {
        uint32 value = end_orbit.radius;
        sample.radius = (uint16)value;
        value = end_orbit.height;
        sample.height = (uint16)value;
        return value;
    }
    uint32 current = start_orbit.angle;
    uint32 span = target - current;
    if (angle == current)
    {
        uint32 value = start_orbit.radius;
        sample.radius = (uint16)value;
    }
    else
    {
        uint32 target_radius = (uint32)(sint16)end_orbit.radius;
        uint32 cur_radius = (uint32)(sint16)start_orbit.radius;
        uint32 target_height = (uint32)(sint16)end_orbit.height;
        uint32 cur_height = (uint32)(sint16)start_orbit.height;
        uint32 radius_origin = start_orbit.radius;
        uint32 radius_delta = target_radius - cur_radius;
        uint32 height_delta = target_height - cur_height;
        if (span != 0)
        {
            uint32 radius_slope = (uint32)((sint32)(radius_delta << 12) / (sint32)span);
            uint32 height_slope = (uint32)((sint32)(height_delta << 12) / (sint32)span);
            uint32 product = radius_slope * (angle - current);
            uint32 value = radius_origin + (uint32)((sint32)product >> 12);
            sample.radius = (uint16)value;
            uint32 reloaded_angle = start_orbit.angle;
            product = height_slope * (angle - reloaded_angle);
            uint32 height_origin = start_orbit.height;
            value = height_origin + (uint32)((sint32)product >> 12);
            sample.height = (uint16)value;
            return value;
        }
        uint32 value = (uint16)start_orbit.angle;
        sample.radius = (uint16)value;
    }
    uint32 value = start_orbit.height;
    sample.height = (uint16)value;
    return value;
}

uint32 TimedCamera::MeasureArc(uint32 angle) const
{
    FUNCTION_MARKER(0x80054A14, "SLUS_008.06");
    CameraOrbitPoint polar = end_orbit;
    uint16 prev_vector[3];
    uint16 next_vector[3];
    const uint32 stride = (sint32)turn_dir < 0 ? 0u - 102 : 102;
    uint32 total = 0;
    ProjectOrbit(polar, prev_vector);
    uint32 target = (uint32)(sint16)angle;
    uint32 current = end_orbit.angle;
    for (;;)
    {
        if (!((sint32)stride > 0 && (sint32)target < (sint32)current) && !((sint32)stride < 0 && (sint32)current < (sint32)target))
            break;
        uint32 mag = (sint32)stride < 0 ? 0u - stride : stride;
        uint32 difference = current - target;
        if ((sint32)difference < 0)
            difference = target - current;
        polar.angle = (sint32)difference < (sint32)mag ? target : polar.angle - stride;
        InterpolateOrbit(polar.angle, polar);
        ProjectOrbit(polar, next_vector);
        uint32 squared = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 delta = (sint16)((uint32)prev_vector[axis] - next_vector[axis]);
            squared += (uint32)(delta * delta);
        }
        uint32 length;
        if ((sint32)squared > 0x08000000)
        {
            uint32 root = FixedSquareRoot12(squared);
            if ((sint32)root < 0)
                root += 63;
            length = (uint32)((sint32)root >> 6);
        }
        else if ((sint32)squared > 0x00080000)
        {
            uint32 root = FixedSquareRoot(squared << 4, 4);
            length = (uint32)((sint32)(root + 8) >> 4);
        }
        else
        {
            uint32 root = FixedSquareRoot12(squared << 12);
            length = (uint32)((sint32)root >> 12);
        }
        memcpy(prev_vector, next_vector, sizeof(prev_vector));
        total += length;
        current -= stride;
    }
    return total;
}

uint32 TimedCamera::VelocityChange(uint32 distance, uint32 velocity)
{
    FUNCTION_MARKER(0x80054c38, "SLUS_008.06");
    uint32 result = ChooseCameraAcceleration((uint32)(sint32)(sint16)(distance & 0xffff), (uint32)(sint32)(sint16)(velocity & 0xffff), 32);
    return (uint32)(sint32)(sint16)(result & 0xffff);
}

uint32 TimedCamera::AdvanceOrbit(uint32 velocity)
{
    FUNCTION_MARKER(0x80054c6c, "SLUS_008.06");
    sint32 radius = (sint16)active_orbit.radius;
    uint32 step = 0;
    if (radius != 0)
    {
        uint32 numerator = ((velocity << 3) - velocity) << 12;
        sint32 denominator = radius * 44;
        step = (uint32)((sint32)numerator / denominator);
    }
    sint32 direction = (sint32)turn_dir;
    if ((sint32)step < 0)
        step = uint32(0) - step;
    if (direction <= 0)
        step = uint32(0) - step;
    if (step != 0)
    {
        uint32 current = active_orbit.angle;
        uint32 target = end_orbit.angle;
        uint32 mag = (sint32)step < 0 ? uint32(0) - step : step;
        uint32 difference = current - target;
        uint32 distance = (sint32)difference < 0 ? target - current : difference;
        if ((sint32)mag >= (sint32)distance)
        {
            current = active_orbit.angle;
            target = end_orbit.angle;
            orbit_speed = 0;
            step = target - current;
        }
        current = active_orbit.angle;
        target = end_orbit.angle;
        uint32 next = current + step;
        if (((sint32)target >= (sint32)current && (sint32)next >= (sint32)target) || ((sint32)next <= (sint32)target && (sint32)current >= (sint32)target))
        {
            step = target - current;
            orbit_speed = 0;
        }
    }
    active_orbit.angle += step;
    return InterpolateOrbit(active_orbit.angle, active_orbit);
}

uint32 TimedCamera::Begin(const CameraAim &aim, const uint16 *position, const sint16 *owner_rot, const uint16 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054DB8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    TimedCamera transition = {};
    transition.identifier = identifier;
    transition.resume_mode = resume_mode;
    transition.cinematic_flags_active = cinematic_flags_active;
    *this = transition;
    aim.CopyPosition(start_position);
    memcpy(start_angles, aim.target_angles.component, sizeof(start_angles));
    SetEndpoints(aim, position, owner_rot, frame);
    uint32 angle = start_angles[2] & 0xfff;
    start_angles[2] = (uint16)(angle);
    if (angle >= 0x800)
        start_angles[2] = (uint16)(angle - 0x1000);
    angle = target_angles[2] & 0xfff;
    target_angles[2] = (uint16)(angle);
    if (angle >= 0x800)
        target_angles[2] = (uint16)(angle - 0x1000);
    active_orbit = start_orbit;
    memcpy(pivot, position, sizeof(pivot));
    memcpy(pivot_angles, owner_rot, sizeof(pivot_angles));
    angle = (uint32)(sint16)active_orbit.angle;
    uint32 result = MeasureArc(angle);
    arc_len = result;
    sint32 x = (sint16)delta[0];
    if (x == 0)
    {
        if ((sint16)delta[1] == 0 && (sint16)delta[2] == 0)
            return 0;
        x = (sint16)delta[0];
    }
    uint32 squared_x = (uint32)(x * x);
    sint32 y = (sint16)delta[1];
    uint32 squared_y = (uint32)(y * y);
    sint32 signed_z = (sint16)delta[2];
    uint32 squared = squared_x + squared_y + (uint32)(signed_z * signed_z);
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
    result = 0u - result;
    orbit_speed = result;
    return result;
}

uint32 TimedCamera::NeedsTurn(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055014, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    uint32 target_angle = (uint16)ObjectSlot::Checked(subject).state.render.pose.angles.euler.z;
    target_angle = (target_angle + 2048) & 0xfff;
    uint32 camera_angle = (uint16)game_progress.camera_aim.saved_angles.euler.z & 0xfff;
    uint32 difference = AngleDifference(camera_angle, target_angle);
    if (target_angle == camera_angle)
        return 0;
    subject = game_progress.camera_tracking.subject;
    uint16 camera_pos[3];
    game_progress.camera_aim.CopyPosition(camera_pos);
    if (game_progress.ResolveCameraEndpoint(target_pos, target_angles, camera_pos, game_progress.camera_tracking.position, ObjectSlot::Checked(subject).state.render.pose.angles.component, 1, frame) == 0)
        return 0;
    sint32 angle_distance = (sint32)(difference << 16) >> 16;
    if (angle_distance < 0)
        angle_distance = -angle_distance;
    if (angle_distance >= 256)
        return 1;
    uint16 difference_vector[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        difference_vector[axis] = (uint16)(target_pos[axis] - (uint16)game_progress.camera_aim.position.component[axis]);
    }
    return (sint32)FixedVectorLength(difference_vector[0], difference_vector[1], difference_vector[2]) < 257 ? 1 : 0;
}

uint32 TimedCamera::UpdatePose(CameraPose &pose)
{
    FUNCTION_MARKER(0x80055170, "SLUS_008.06");
    return Step(pose.position, pose.angles) & 0xff;
}

uint32 TimedCamera::Reset()
{
    FUNCTION_MARKER(0x80055194, "SLUS_008.06");
    const TimedCamera empty = {};
    *this = empty;
    return 0x800a23f4;
}

uint32 TimedCamera::HandleEvent(uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800551D0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    if (event == 0)
    {
        resume_mode = payload;
        uint16 delta[3];
        uint32 coord = (uint16)game_progress.camera_aim.position.xyz.x;
        uint32 previous = game_progress.camera_modes.prev_pos[0];
        delta[0] = (uint16)(coord - previous);
        coord = (uint16)game_progress.camera_aim.position.xyz.y;
        previous = game_progress.camera_modes.prev_pos[1];
        ObjectSlot *subject = game_progress.camera_tracking.subject;
        delta[1] = (uint16)(coord - previous);
        coord = (uint16)game_progress.camera_aim.position.xyz.z;
        previous = game_progress.camera_modes.prev_pos[2];
        delta[2] = (uint16)(coord - previous);
        Begin(game_progress.camera_aim, game_progress.camera_tracking.position, ObjectSlot::Checked(subject).state.render.pose.angles.component, delta, frame);
        return 1;
    }
    if (event == 1)
    {
        CameraPose pose;
        uint32 completed = UpdatePose(pose) & 0xff;
        pose.distance = (uint32)(sint16)game_progress.camera_base_distance;
        game_progress.ApplyCameraPose(pose, arc_len == 0);
        if ((game_progress.system_flags & 0x800) != 0)
        {
            for (uint32 point = 0; point < 2; ++point)
            {
                const uint16 *source = point == 0 ? pivot : target_pos;
                uint16 height = source[2];
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 endpoint_z = (uint32)(sint16)(height + (axis == 2 ? 0x100 : 0));
                    IgnoreCameraEndpointHeight(endpoint_z);
                }
            }
        }
        if (completed != 0)
        {
            uint32 mode = resume_mode;
            game_progress.camera_modes.Select(mode, frame);
        }
        return 1;
    }
    if (event == 2)
    {
        uint32 value = cinematic_flags_active;
        if (value != 0)
        {
            cinematic_flags_active = 0;
            value = game_progress.ScriptClearCinematicFlags();
        }
        FinishTimedCameraEvent(value);
        return 1;
    }
    if (event == 6)
    {
        Reset();
        return 1;
    }
    return 0;
}
