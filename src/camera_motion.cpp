#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

static uint32 ComputeBrakingAcceleration(uint32 target, uint32 current, uint32 limit)
{
    FUNCTION_MARKER(0x8006459c, "SLUS_008.06");
    if (current == 0)
        return 0;
    bool same_sign = ((sint32)target < 0) == ((sint32)current < 0);
    uint32 denominator = (target << 1) - current;
    if (same_sign || denominator == 0)
    {
        sint32 edge = (sint16)(limit & 0xffff);
        uint32 amount = (edge + 1);
        return (sint32)current < 0 ? amount : uint32(0) - amount;
    }
    uint32 square = current * current;
    return (uint32)((sint32)square / (sint32)denominator);
}

static uint32 CanBrakeAfterStep(uint32 target, uint32 current, uint32 limit, uint32 increment)
{
    FUNCTION_MARKER(0x80064638, "SLUS_008.06");
    uint32 next_cur = current + increment;
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 result = ComputeBrakingAcceleration(target + next_cur, next_cur, (uint32)signed_limit);
    if ((sint32)result < 0)
        result = uint32(0) - result;
    return signed_limit >= (sint32)result ? 1 : 0;
}

uint32 GameProgress::ActivateTimedCameraFlags()
{
    FUNCTION_MARKER(0x80055544, "SLUS_008.06");
    uint32 mode = this->camera_modes.active_mode;
    if (mode != 19)
        return 19;
    this->ScriptSetCinematicFlags();
    timed_camera.cinematic_flags_active = 1;
    return 1;
}

uint32 ChooseCameraAcceleration(uint32 target, uint32 current, uint32 limit)
{
    FUNCTION_MARKER(0x80064680, "SLUS_008.06");
    sint32 signed_target = (sint16)(target & 0xffff);
    sint32 signed_cur = (sint16)(current & 0xffff);
    sint32 signed_limit = (sint16)(limit & 0xffff);
    uint32 can_brake_now = CanBrakeAfterStep((uint32)signed_target, (uint32)signed_cur, (uint32)signed_limit, 0);
    sint32 increment = -signed_limit;
    if ((can_brake_now & 0xff) != 0 ? signed_target < 0 : signed_cur < 0)
        increment = signed_limit;
    uint32 can_brake_after_inc = CanBrakeAfterStep((uint32)signed_target, (uint32)signed_cur, (uint32)signed_limit, (uint32)increment);
    sint32 result = increment;
    if ((can_brake_after_inc & 0xff) == 0)
    {
        sint32 cancellation = -(signed_target + signed_cur);
        if (cancellation < signed_limit && signed_target < signed_limit)
            result = cancellation;
        else
            result = ComputeBrakingAcceleration((uint32)signed_target, (uint32)signed_cur, (uint32)signed_limit);
    }
    if (result < -32767)
        result = -32767;
    if (result > 32767)
        result = 32767;
    return result;
}

uint32 GameProgress::SetCameraCeilingOverride(uint32 enabled, uint32 value)
{
    FUNCTION_MARKER(0x8005820c, "SLUS_008.06");
    if (enabled != 0)
    {
        uint32 flags = this->camera_modes.mode_flags;
        if ((flags & 1) == 0)
        {
            uint32 saved = (uint16)this->camera_distance_presets[0];
            this->follow_camera.motion_distance = (uint16)(saved);
            this->follow_camera.BeginRadiusCorrection(0xffffffff);
        }
        uint32 previous = this->camera_tracking_mode;
        this->follow_camera.ceiling = (uint16)(value);
        this->follow_camera.ceiling_target = (uint16)(value);
        this->camera_tracking_mode = (uint32)(0);
        uint32 result = previous + 1;
        this->camera_saved_tracking_mode = (uint32)(result);
        return result;
    }
    uint32 previous = this->camera_saved_tracking_mode;
    this->camera_saved_tracking_mode = (uint32)(0);
    uint32 result = previous - 1;
    this->camera_tracking_mode = (uint32)(result);
    return result;
}

uint32 GameProgress::UpdateCameraHeightOffset(const uint16 *state)
{
    FUNCTION_MARKER(0x80059e70, "SLUS_008.06");
    uint32 current = (uint32)(sint32)game_progress.camera_aim.saved_angles.euler.x;
    uint32 target = (uint32)(sint32)(sint16)this->follow_camera.motion_target_pitch;
    uint32 difference = AngleDifference(current, target);
    if ((difference << 16) == 0)
        return difference << 16;
    uint32 state_x = state[0];
    uint32 object_x = (uint16)game_progress.camera_aim.position.xyz.x;
    uint32 delta_x = state_x - object_x;
    sint32 signed_x = (sint16)(delta_x & 0xffff);
    uint32 square_x = (uint32)(signed_x * signed_x);
    uint32 state_y = state[1];
    uint32 object_y = (uint16)game_progress.camera_aim.position.xyz.y;
    uint32 delta_y = state_y - object_y;
    sint32 signed_y = (sint16)(delta_y & 0xffff);
    uint32 square_y = (uint32)(signed_y * signed_y);
    uint32 state_z = state[2];
    uint32 object_z = (uint16)game_progress.camera_aim.position.xyz.z;
    uint32 delta_z = state_z - object_z;
    uint32 sq_sum = square_x + square_y;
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
    uint16 rotated_vector[3];
    rotated_vector[0] = 0;
    rotated_vector[1] = (uint16)(uint32(0) - distance);
    rotated_vector[2] = (uint16)delta_z;
    RotateVectorYZ(rotated_vector, (uint32)(sint32)(sint16)(difference & 0xffff));
    uint32 rotated = rotated_vector[2];
    uint32 original = (uint16)delta_z;
    this->follow_camera.target_offset[3] = 0;
    uint32 result = rotated - original;
    this->follow_camera.target_offset[2] = (uint16)result;
    return result;
}
