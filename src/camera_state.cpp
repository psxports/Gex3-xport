#include <stdio.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"

void G3RelativeOrbitCameraState::Reset()
{
    FUNCTION_MARKER(0x8004E790, "SLUS_008.06");
    this->Clear();
}

uint32 G3RelativeOrbitCameraState::Initialize(uint32 object, uint32 initial_mode)
{
    FUNCTION_MARKER(0x8004E7BC, "SLUS_008.06");
    this->Clear();
    uint32 player = player_lifecycle.object_address;
    this->mode = initial_mode;
    uint32 words[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 source = object + 0x10 + index * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
        words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        this->rotation[index] = words[index];
    }
    uint32 result = 0;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coordinate = r_u16(object + index * 2);
        uint32 previous = r_u16(player + 0x58 + index * 2);
        result = coordinate - previous;
        this->offset[index] = (uint16)result;
    }
    return result;
}

uint32 G3RelativeOrbitCameraState::Update(uint32 object)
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
        uint32 angle = (uint16)this->rotation[1];
        this->rotation[1] = (this->rotation[1] & 0xffff0000u) | (uint16)(angle + delta);
        G3VectorRotateXY((uint8 *)this->offset, delta);
    }
    uint8 camera_pose[20];
    uint16 difference[3];
    uint32 player = player_lifecycle.object_address;
    uint32 offset = this->offset[0];
    uint32 coordinate = r_u16(player + 0x58);
    WriteLe16(camera_pose, (uint16)(coordinate + offset));
    coordinate = r_u16(player + 0x5a);
    offset = this->offset[1];
    WriteLe16(camera_pose + 2, (uint16)(coordinate + offset));
    coordinate = r_u16(player + 0x5c);
    offset = this->offset[2];
    player = player_lifecycle.object_address;
    WriteLe16(camera_pose + 4, (uint16)(coordinate + offset));
    uint32 words[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        words[index] = this->rotation[index];
    }
    for (uint32 index = 0; index < 2; ++index)
        WriteLe32(camera_pose + 12 + index * 4, words[index]);
    for (uint32 index = 0; index < 3; ++index)
    {
        coordinate = ReadLe16(camera_pose + index * 2);
        uint32 previous = r_u16(player + 0x58 + index * 2);
        difference[index] = (uint16)(coordinate - previous);
    }
    G3VectorLength((const uint8 *)difference);
    return game_progress.ApplyCameraPose(object, camera_pose);
}

uint32 G3RelativeOrbitCameraState::HandleEvent(uint32 object, uint32 event, uint32 payload)
{
    FUNCTION_MARKER(0x8004E994, "SLUS_008.06");
    if (event == 1)
    {
        this->Update(object);
        return 1;
    }
    if (event == 0)
    {
        this->Initialize(object, payload);
        return 1;
    }
    if (event == 6)
    {
        this->Reset();
        return 1;
    }
    return event == 9;
}

uint32 G3CameraSearch::Advance()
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
    uint32 flags = game_progress.camera_motion_flags;
    if ((flags & 0x80) == 0)
    {
        game_progress.camera_motion_flags = flags | 0x80;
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
        game_progress.camera_motion_flags = flags | 0x100;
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
    game_progress.camera_motion_flags = flags | 0x2000;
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

uint32 G3CameraSearch::Begin(uint32 direction)
{
    FUNCTION_MARKER(0x80052ce8, "SLUS_008.06");
    sint32 signed_direction = (sint32)(direction << 16) >> 16;
    uint32 increment = signed_direction == 1 ? 0x155 : 0xfffffeab;
    uint32 limit = signed_direction == 1 ? 0x400 : 0xfffffc00;
    this->increment = increment;
    this->limit = limit;
    this->step = increment;
    uint32 value = this->increment;
    this->angle = value;
    uint32 result = game_progress.camera_motion_flags | 0x60;
    game_progress.camera_motion_flags = result;
    return result;
}

uint32 G3CameraSearch::SetTarget(const uint8 *origin, const uint8 *target, const uint8 *pivot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052d44, "SLUS_008.06");
    uint32 flags = game_progress.camera_motion_flags;
    uint32 frame = guest_stack - 0x38;
    game_progress.camera_motion_flags = flags | 0x1000;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 position = this->visible_point[axis];
        uint32 base = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
        this->offset[axis] = (uint16)(position - base);
    }
    uint32 position_z = this->visible_point[2];
    uint32 origin_z = ((uint32)origin[4] | ((uint32)origin[5] << 8));
    uint32 x = this->offset[0];
    this->offset[2] = (uint16)(position_z - origin_z);
    uint32 y = this->offset[1];
    uint32 signed_x = (uint32)((sint32)(x << 16) >> 16);
    uint32 signed_y = (uint32)((sint32)(y << 16) >> 16);
    uint32 angle = G3AngleFromXY(signed_y, signed_x) & 0xfff;
    this->desired = angle;
    if (angle >= 0x800)
        this->desired = angle - 0x1000;
    uint32 start = (uint16)game_progress.camera_motion_tilt;
    sint32 finish = (sint16)this->desired;
    sint32 radius = (sint16)game_progress.camera_motion_radius;
    uint32 start_angle = (uint32)((sint32)((start - 0x400) << 16) >> 16);
    uint32 target_z = ((uint32)target[4] | ((uint32)target[5] << 8));
    origin_z = ((uint32)origin[4] | ((uint32)origin[5] << 8));
    uint32 height = (uint32)((sint32)((target_z - origin_z) << 16) >> 16);
    uint32 result = G3Function800528F4(pivot, start_angle, (uint32)finish, (uint32)radius, (uint32)radius, height, frame);
    if (result == 0)
    {
        flags = game_progress.camera_motion_flags;
        result = flags | 0x400;
        game_progress.camera_motion_flags = result;
    }
    return result;
}

uint32 G3CameraTrackingInput::ApplyRotation(const uint8 *position, const uint8 *pivot, uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005309c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint16 relative[3];
    uint16 rotated[3];
    bool left = false;
    bool right = false;
    bool left_tap = false;
    bool right_tap = false;
    uint32 flags = this->flags;
    if ((flags & 0xc0) != 0)
    {
        uint32 camera_flags = game_progress.camera_motion_flags;
        if ((camera_flags & 2) != 0)
            this->flags = flags & 0xffffff3f;
    }
    uint32 camera_flags = game_progress.camera_motion_flags;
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
        camera_flags = game_progress.camera_motion_flags;
        game_progress.camera_motion_flags = camera_flags & 0xffffffe7;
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
                uint32 delay = r_u32(0x8009eae0);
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
                uint32 delay = r_u32(0x8009eae0);
                this->positive_timer = 0;
                this->negative_timer = delay;
            }
        }
        this->negative_hold = 0;
    }
    uint32 options = game_progress.camera_options;
    camera_flags = game_progress.camera_motion_flags;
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
        uint32 selected;
        if (right_tap)
        {
            this->flags = cleared | 8;
            selected = game_progress.camera_motion_tilt - 1;
        }
        else
        {
            this->flags = cleared | 4;
            selected = game_progress.camera_motion_tilt + 0x400;
        }
        this->turn_angle = selected & 0xfffffc00;
        selected = this->turn_angle;
        uint32 speed = r_u32(0x8009eadc);
        selected = (selected - 0x400) & 0xfff;
        this->turn_duration = speed;
        this->turn_angle = selected;
    }
    uint32 rotation = 0;
    if (right || left)
    {
        uint32 difference[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
            uint32 center = ((uint32)pivot[axis * 2] | ((uint32)pivot[axis * 2 + 1] << 8));
            difference[axis] = current - center;
            relative[axis] = (uint16)difference[axis];
        }
        uint32 x = (uint32)((sint32)(difference[0] << 16) >> 16);
        uint32 y = (uint32)((sint32)(difference[1] << 16) >> 16);
        uint32 angle = G3AngleFromXY(y, x);
        flags = this->flags;
        if ((flags & 0xfc) != 0)
        {
            sint32 desired = (sint16)this->turn_angle;
            uint32 current = (uint32)((sint32)(angle << 16) >> 16);
            uint32 delta_bits = G3Function80038B48(current, (uint32)desired);
            sint32 delta = (sint32)(delta_bits << 16) >> 16;
            uint32 speed = this->turn_duration;
            sint32 magnitude = delta < 0 ? -delta : delta;
            if ((sint32)speed >= magnitude)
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
            uint32 acceleration = r_u32(0x8009ead4);
            this->turn_speed = left ? speed + acceleration : speed - acceleration;
            uint32 limit = r_u32(0x8009ead8);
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
            uint32 magnitude = (sint32)reduced < 0 ? 0 - reduced : reduced;
            if ((sint32)magnitude < 4)
                this->turn_speed = 0;
            rotation = (uint16)this->turn_speed;
        }
    }
    result = rotation << 16;
    sint32 signed_rotation = (sint32)result >> 16;
    if (signed_rotation == 0)
        return result;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        uint32 center = ((uint32)pivot[axis * 2] | ((uint32)pivot[axis * 2 + 1] << 8));
        relative[axis] = (uint16)(current - center);
    }
    G3VectorRotateXY((uint8 *)relative, (uint32)signed_rotation);
    uint32 x = relative[0];
    uint32 center_x = ((uint32)pivot[0] | ((uint32)pivot[1] << 8));
    uint32 rotated_x = x + center_x;
    uint32 y = relative[1];
    rotated[0] = (uint16)(rotated_x);
    uint32 center_y = ((uint32)pivot[2] | ((uint32)pivot[3] << 8));
    rotated[1] = (uint16)(y + center_y);
    uint32 z = relative[2];
    uint32 center_z = ((uint32)pivot[4] | ((uint32)pivot[5] << 8));
    rotated[2] = (uint16)(z + center_z);
    uint32 old_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    output[0] = (uint8)(rotated_x - old_x);
    output[1] = (uint8)((rotated_x - old_x) >> 8);
    y = rotated[1];
    uint32 old_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    output[2] = (uint8)(y - old_y);
    output[3] = (uint8)((y - old_y) >> 8);
    z = rotated[2];
    uint32 old_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    result = z - old_z;
    output[4] = (uint8)(result);
    output[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3CameraTrackingInput::CheckOverride(const uint8 *pivot, const uint8 *point, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052e74, "SLUS_008.06");
    uint32 frame = guest_stack - 0x80;
    uint32 options = game_progress.camera_options;
    if ((options & 0x100000) != 0)
        return 0;
    if (this->turn_speed == 0)
        return 0;
    uint32 object = game_progress.camera_tracking.object_address;
    uint32 handler = r_u32(object + 0xec);
    if (handler == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    if (G3DispatchStateEvent(handler, object, game, 0x7e8, frame + 0x28, frame) == 0)
        return 0;
    uint32 source = frame + 0x28;
    uint32 high_address = source + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
    uint32 low_lane = source & 3;
    uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
    uint32 copied = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    sint32 tail = r_s16(frame + 0x2c);
    uint16 event_point[3];
    event_point[0] = (uint16)copied;
    event_point[1] = (uint16)(copied >> 16);
    event_point[2] = (uint16)tail;
    uint16 projection[3];
    uint16 projection_radius;
    uint16 difference[3];
    uint16 near_offset[3];
    uint16 far_offset[3];
    uint16 ray_start[3];
    uint16 ray_end[4];
    uint32 radius = r_u16(frame + 0x2e);
    G3ComputeCameraProjection((uint8 *)projection, (uint8 *)&projection_radius, pivot, point, frame);
    uint32 x = event_point[0];
    uint32 point_x = ((uint32)point[0] | ((uint32)point[1] << 8));
    difference[0] = (uint16)(x - point_x);
    uint32 y = event_point[1];
    uint32 point_y = ((uint32)point[2] | ((uint32)point[3] << 8));
    difference[2] = 0;
    difference[1] = (uint16)(y - point_y);
    uint32 signed_radius = (uint32)((sint32)(radius << 16) >> 16);
    G3VectorScaleToLength((uint8 *)near_offset, signed_radius, (const uint8 *)difference);
    uint32 length = projection_radius + 50;
    length = (uint32)((sint32)(length << 16) >> 16);
    G3VectorScaleToLength((uint8 *)far_offset, length, (const uint8 *)difference);
    sint32 direction = (sint32)this->turn_speed;
    uint32 angle = direction > 0 ? 0xfffffc00 : 0x400;
    G3VectorRotateXY((uint8 *)near_offset, angle);
    G3VectorRotateXY((uint8 *)far_offset, angle);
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
    game = game_progress.game_root_address;
    ray_end[2] = (uint16)(z + base_z);
    uint32 owner = r_u32(game + 0x48);
    uint32 world = r_u32(owner);
    uint32 result = G3Function8006238C(world, (uint8 *)ray_end, (const uint8 *)ray_start, 1, 0, 0x1d529e8, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coordinate = ray_end[axis];
        this->target[axis] = (uint16)coordinate;
    }
    return result != 0 ? 1 : 0;
}

uint32 GameProgress::ActivateCameraOverride(uint32 source)
{
    FUNCTION_MARKER(0x800560cc, "SLUS_008.06");
    this->camera_override_active = 1;
    this->SetCameraOverridePosition(source);
    return 1;
}

uint32 GameProgress::CameraTransitionActive(void)
{
    FUNCTION_MARKER(0x80056924, "SLUS_008.06");
    uint32 mode = this->camera_transition_mode;
    return mode != 0 ? 1 : 0;
}

uint32 GameProgress::CancelCameraSearch(void)
{
    FUNCTION_MARKER(0x800524e4, "SLUS_008.06");
    uint32 flags = this->camera_motion_flags;
    this->camera_search.count = 0;
    this->camera_motion_speed = (uint32)(0);
    uint32 result = flags & 0xffffca1f;
    this->camera_motion_flags = result;
    return result;
}

uint32 GameProgress::SetCameraVector(uint32 position)
{
    FUNCTION_MARKER(0x8004DA68, "SLUS_008.06");
    this->camera_vectors[2][0] = (uint16)(r_u16(position));
    this->camera_vectors[2][1] = (uint16)(r_u16(position + 2));
    uint32 z = r_u16(position + 4);
    this->camera_vectors[2][2] = (uint16)(z);
    return z;
}

uint32 G3CameraAnglesToRotation(const uint8 *angles, uint16 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001FA7C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint16 local_angles[4];
    for (uint32 index = 0; index < 4; ++index)
        local_angles[index] = (uint16)ReadLe16(angles + (index << 1));
    uint32 controls = (uint32)(sint32)(sint16)local_angles[3];
    uint32 swap = controls & 1;
    uint32 repetition = (controls >> 1) & 1;
    uint32 parity = (controls >> 2) & 1;
    uint32 axis = G3EulerFirstAxis((controls >> 3) & 3);
    uint32 next_axis = G3EulerNextAxis(axis + parity);
    uint32 last_axis = G3EulerNextAxis(axis - (parity - 1));
    if (swap == 1)
    {
        uint32 third = local_angles[2];
        uint32 first = local_angles[0];
        local_angles[0] = (uint16)(third);
        local_angles[2] = (uint16)(first);
    }
    if (parity == 1)
    {
        uint32 second = local_angles[1];
        local_angles[1] = (uint16)(0u - second);
    }
    uint32 x = local_angles[0];
    uint32 y = local_angles[1];
    uint32 z = local_angles[2];
    x = (uint32)((sint32)(x << 16) >> 17);
    y = (uint32)((sint32)(y << 16) >> 17);
    z = (uint32)((sint32)(z << 16) >> 17);
    uint32 cx = G3Function8005B470(x);
    uint32 cy = G3Function8005B470(y);
    uint32 cz = G3Function8005B470(z);
    uint32 sx = G3Function8005B590(x);
    uint32 sy = G3Function8005B590(y);
    uint32 sz = G3Function8005B590(z);
    uint32 product_cc = cx * cz;
    uint32 product_cs = cx * sz;
    uint32 product_sc = sx * cz;
    uint32 product_ss = sx * sz;
    uint32 cc = (uint32)((sint32)product_cc >> 12);
    uint32 cs = (uint32)((sint32)product_cs >> 12);
    uint32 sc = (uint32)((sint32)product_sc >> 12);
    uint32 ss = (uint32)((sint32)product_ss >> 12);
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 scalar;
    if (repetition == 1)
    {
        first = cy * (cs + sc);
        second = sy * (cc + ss);
        third = sy * (cs - sc);
        scalar = cy * (cc - ss);
    }
    else
    {
        first = cy * sc - sy * cs;
        second = cy * ss + sy * cc;
        third = cy * cs - sy * sc;
        scalar = cy * cc + sy * ss;
    }
    uint16 components[3];
    components[axis] = (uint16)((sint32)first >> 12);
    components[next_axis] = (uint16)((sint32)second >> 12);
    components[last_axis] = (uint16)((sint32)third >> 12);
    output[3] = (uint16)((sint32)scalar >> 12);
    if (parity == 1)
    {
        components[next_axis] = (uint16)(0u - components[next_axis]);
    }
    uint32 component = components[0];
    output[0] = (uint16)component;
    component = components[1];
    output[1] = (uint16)component;
    component = components[2];
    output[2] = (uint16)component;
    return component;
}

uint32 G3InitializeCameraRotation(uint16 *vector)
{
    FUNCTION_MARKER(0x8002f744, "SLUS_008.06");
    vector[2] = 0;
    vector[1] = 0;
    vector[0] = 0;
    vector[3] = 0x1000;
    return 0x1000;
}

uint32 GameProgress::UpdateCameraMatrixScale(uint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80050A78, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 scale = (sint16)this->camera_matrix_scale;
    if (scale == 4096)
    {
        for (uint32 index = 0; index < 4; ++index)
            this->camera_matrix_vectors[0][index] = this->camera_matrix_vectors[1][index];
    }
    else
    {
        uint32 matrix = game_progress.camera_active_matrix_address;
        uint8 camera_angles[8];
        G3MatrixToAngles((const uint8 *)psx_addr(matrix, 18), camera_angles, 0x15);
        G3CameraAnglesToRotation(camera_angles, this->camera_matrix_vectors[0], frame);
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
    this->camera_matrix_factor = (uint16)(quotient);
    sint32 narrowed = (sint32)(sint16)quotient;
    uint32 result = narrowed == 0 ? 4096u : (uint32)((sint64)4096 / narrowed);
    this->camera_matrix_factor = (uint16)(result);
    result = this->camera_matrix_factor;
    this->camera_matrix_scale = (uint16)(result);
    return result;
}

void GameProgress::ClearCameraBaseParameters()
{
    camera_base_distance = 0;
    camera_base_pitch = 0;
    camera_bypass = 0;
    camera_effect_timer = 0;
}

void GameProgress::ClearCameraClipBounds()
{
    for (uint32 index = 0; index < 6; ++index)
        camera_clip_bounds[index] = 0;
}

void GameProgress::ClearCameraCoefficients()
{
    camera_gate = 0;
    camera_coefficient_padding = 0;
    for (uint32 index = 0; index < 4; ++index)
        camera_coefficients[index] = 0;
}

void GameProgress::ClearCameraHistory()
{
    camera_idle_counter = 0;
    camera_history_count = 0;
    camera_control_flags = 0;
    for (uint32 index = 0; index < 4; ++index)
        camera_history[index] = 0;
}

void GameProgress::ClearCameraInputTimers()
{
    camera_recovery_timer = 0;
    camera_input_positive = 0;
    camera_input_negative = 0;
    camera_input_override = 0;
    camera_input_timeout = 0;
}

void GameProgress::ClearCameraMatrixParameters()
{
    camera_matrix_scale = 0;
    camera_matrix_parameter = 0;
    for (uint32 vector = 0; vector < 2; ++vector)
        for (uint32 component = 0; component < 4; ++component)
            camera_matrix_vectors[vector][component] = 0;
    camera_matrix_setting = 0;
    camera_matrix_factor = 0;
}

void GameProgress::ClearCameraMotion()
{
    camera_motion_flags = 0;
    camera_trace_direction = 0;
    camera_trace_turn = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
        camera_trace_delta[axis] = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_follow_position.current[axis] = 0;
        camera_follow_position.previous[axis] = 0;
        camera_follow_position.target[axis] = 0;
        camera_follow_position.previous_target[axis] = 0;
    }
    camera_target_moving = 0;
    for (uint32 component = 0; component < 4; ++component)
        camera_target_offset[component] = 0;
    for (uint32 component = 0; component < 3; ++component)
        camera_previous_position[component] = 0;
    camera_search.count = 0;
    camera_search.angle = 0;
    camera_search.increment = 0;
    camera_search.limit = 0;
    camera_search.step = 0;
    camera_search.desired = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
        camera_search.offset[axis] = 0;
    camera_search.padding = 0;
    camera_vertical_speed = 0;
    camera_previous_movement = 0;
    camera_height_offset = 0;
    camera_previous_z = 0;
    camera_movement_timer = 0;
    camera_input_hold_timer = 0;
    camera_tracking_timer = 0;
    camera_tracking_input.turn_angle = 0;
    camera_tracking_input.turn_duration = 0;
    camera_tracking_input.flags = 0;
    camera_tracking_input.positive_hold = 0;
    camera_tracking_input.negative_hold = 0;
    camera_tracking_input.positive_timer = 0;
    camera_tracking_input.negative_timer = 0;
    camera_tracking_input.turn_speed = 0;
    for (uint32 component = 0; component < 3; ++component)
        camera_tracking_input.target[component] = 0;
    camera_tracking_delay = 0;
    camera_ceiling = 0;
    camera_ceiling_target = 0;
    camera_radius_limit = 0;
    camera_motion_radius = 0;
    camera_motion_radius_previous = 0;
    camera_motion_height = 0;
    camera_motion_heading = 0;
    camera_motion_target_heading = 0;
    camera_motion_distance = 0;
    camera_motion_speed = 0;
    camera_motion_tilt = 0;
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
        camera_override_position[component] = 0;
}

void GameProgress::ClearCameraParameters()
{
    look_rotations.Clear();
    for (uint32 index = 0; index < 12; ++index)
    {
        camera_parameters[index] = 0;
    }
}

void GameProgress::ClearCameraPosition()
{
    for (uint32 index = 0; index < 4; ++index)
        camera_position[index] = 0;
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
    camera_shake_frames = 0;
    camera_shake_amplitude = 0;
    camera_cycle_hold = 0;
}

void GameProgress::ClearCameraVectors()
{
    for (uint32 vector = 0; vector < 3; ++vector)
        for (uint32 component = 0; component < 4; ++component)
            camera_vectors[vector][component] = 0;
}

void GameProgress::CopyCameraOverridePosition(uint32 destination) const
{
    for (uint32 component = 0; component < 3; ++component)
        w_u16(destination + component * 2, camera_override_position[component]);
}

void GameProgress::SetCameraClipWord(uint32 index, uint32 value)
{
    camera_clip_bounds[index * 2] = (uint16)value;
    camera_clip_bounds[index * 2 + 1] = (uint16)(value >> 16);
}

void GameProgress::SetCameraOverridePosition(uint32 source)
{
    for (uint32 component = 0; component < 3; ++component)
        camera_override_position[component] = r_u16(source + component * 2);
}

void GameProgress::WriteCameraParameter(uint32 index, uint32 value)
{
    uint32 slot = index & 0x3fffffff;
    if (slot < 12)
        camera_parameters[slot] = value;
    else if (slot >= 12 && slot < 21)
        camera_distance_presets[slot - 12] = value;
    else if (slot >= 21 && slot < 30)
        camera_pitch_presets[slot - 21] = value;
    else if (slot == 31)
        camera_distance_target = value;
    else if (slot == 62)
        camera_transition_mode = value;
    else if (slot == 64)
        camera_flags = value;
    else if (slot == 65)
        camera_hold_frames = value;
    else if (slot == 66)
        camera_zoom_index = value;
    else if (slot >= 67 && slot < 67 + 2 * PlayerLookRotations::count)
    {
        SegmentRotation &rotation = look_rotations.commands[(slot - 67) / 2];
        if (((slot - 67) & 1) == 0)
        {
            rotation.x = (uint16)value;
            rotation.y = (uint16)(value >> 16);
        }
        else
        {
            rotation.z = (uint16)value;
            rotation.selector = (uint16)(value >> 16);
        }
    }
    else if (slot == 61)
        camera_current_state = value;
    else if (slot == 63)
        camera_state_parameter = value;
    else if (slot == 95)
        camera_idle_counter = value;
    else if (slot >= 96 && slot < 100)
        camera_history[slot - 96] = value;
    else if (slot == 100)
        camera_history_count = value;
    else if (slot == 101)
        camera_control_flags = value;
    else if (slot == 104)
        camera_tracking.object_address = value;
    else if (slot == 105)
    {
        camera_tracking.position[0] = (uint16)value;
        camera_tracking.position[1] = (uint16)(value >> 16);
    }
    else if (slot == 106)
    {
        camera_tracking.position[2] = (uint16)value;
        camera_tracking.previous_position[0] = (uint16)(value >> 16);
    }
    else if (slot == 107)
    {
        camera_tracking.previous_position[1] = (uint16)value;
        camera_tracking.previous_position[2] = (uint16)(value >> 16);
    }
    else if (slot == 108)
        camera_tracking.moved = value;
    else if (slot == 109)
        camera_recovery_timer = value;
    else if (slot == 110)
        camera_input_positive = value;
    else if (slot == 111)
        camera_input_negative = value;
    else if (slot == 112)
        camera_input_override = value;
    else if (slot == 113)
        camera_input_timeout = value;
    else if (slot == 117)
    {
        camera_base_distance = (uint16)value;
        camera_base_pitch = (uint16)(value >> 16);
    }
    else if (slot == 118)
        camera_bypass = value;
    else if (slot == 119)
        camera_effect_timer = value;
    else if (slot >= 114 && slot < 117)
        SetCameraClipWord(slot - 114, value);
    else if (slot == 87)
        camera_shake_frames = value;
    else if (slot == 88)
        camera_shake_amplitude = value;
    else if (slot == 89)
        camera_path_reference = value;
    else if (slot == 90)
        camera_secondary_reference = value;
    else if (slot == 94)
        camera_cycle_hold = value;
    else if (slot == 91)
    {
        camera_gate = (uint16)value;
        camera_coefficients[0] = (uint16)(value >> 16);
    }
    else if (slot == 92)
    {
        camera_coefficients[1] = (uint16)value;
        camera_coefficients[2] = (uint16)(value >> 16);
    }
    else if (slot == 93)
    {
        camera_coefficients[3] = (uint16)value;
        camera_coefficient_padding = (uint16)(value >> 16);
    }
    else if (slot >= 42 && slot < 48)
    {
        uint32 vector = (slot - 42) / 2;
        uint32 component = ((slot - 42) & 1) * 2;
        camera_vectors[vector][component] = (uint16)value;
        camera_vectors[vector][component + 1] = (uint16)(value >> 16);
    }
    else if (slot == 48 || slot == 49)
    {
        uint32 component = (slot - 48) * 2;
        camera_position[component] = (uint16)value;
        camera_position[component + 1] = (uint16)(value >> 16);
    }
    else if (slot == 50)
        camera_primary_matrix_address = value;
    else if (slot == 51)
        camera_active_matrix_address = value;
    else if (slot == 52)
    {
        camera_matrix_scale = (uint16)value;
        camera_matrix_parameter = (uint16)(value >> 16);
    }
    else if (slot == 53)
    {
        camera_matrix_setting = (uint16)value;
        camera_matrix_vectors[0][0] = (uint16)(value >> 16);
    }
    else if (slot >= 54 && slot <= 56)
    {
        uint32 component = 1 + (slot - 54) * 2;
        camera_matrix_vectors[component / 4][component % 4] = (uint16)value;
        ++component;
        camera_matrix_vectors[component / 4][component % 4] = (uint16)(value >> 16);
    }
    else if (slot == 57)
    {
        camera_matrix_vectors[1][3] = (uint16)value;
        camera_matrix_factor = (uint16)(value >> 16);
    }
    else if (slot == 58)
        camera_view_mode = value;
    else if (slot == 59)
        camera_matrix_active = value;
    else if (slot == 60)
        camera_target_resource = value;
    else if (slot >= 32 && slot < 42)
    {
        SVECTOR &vector = projection_vectors[(slot - 32) / 2];
        if (((slot - 32) & 1) == 0)
        {
            vector.vx = (sint16)value;
            vector.vy = (sint16)(value >> 16);
        }
        else
        {
            vector.vz = (sint16)value;
            vector.pad = (sint16)(value >> 16);
        }
    }
    // slots 30, 102 and 103 have no readers
    else if (slot >= 120)
        w_u32(0x80096994 + (index << 2), value);
}

uint32 G3CalculateCameraTargetPosition(uint8 *vector)
{
    FUNCTION_MARKER(0x800560fc, "SLUS_008.06");
    uint32 distance = (uint16)game_progress.camera_motion_distance;
    uint32 height = (uint16)game_progress.camera_motion_height;
    uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_motion_tilt;
    uint32 negative_distance = uint32(0) - distance;
    uint8 offset[6];
    offset[0] = 0;
    offset[1] = 0;
    offset[2] = (uint8)negative_distance;
    offset[3] = (uint8)(negative_distance >> 8);
    offset[4] = (uint8)height;
    offset[5] = (uint8)(height >> 8);
    G3VectorRotateXY(offset, angle);
    uint32 value = ((uint32)offset[0] | ((uint32)offset[1] << 8));
    uint32 origin = game_progress.camera_follow_position.current[0];
    vector[0] = (uint8)(value + origin);
    vector[1] = (uint8)((value + origin) >> 8);
    value = ((uint32)offset[2] | ((uint32)offset[3] << 8));
    origin = game_progress.camera_follow_position.current[1];
    vector[2] = (uint8)(value + origin);
    vector[3] = (uint8)((value + origin) >> 8);
    value = ((uint32)offset[4] | ((uint32)offset[5] << 8));
    origin = game_progress.camera_follow_position.current[2];
    uint32 result = value + origin;
    vector[4] = (uint8)(result);
    vector[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3CalculateCameraBoundsCorrection(const uint8 *position, uint8 *delta)
{
    FUNCTION_MARKER(0x80014f38, "SLUS_008.06");
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    uint32 flags = game_progress.camera_control_flags;
    if ((flags & 0x200) == 0)
        return 0;
    sint32 lower_x = (sint16)game_progress.camera_clip_bounds[0];
    uint16 clipped[3];
    clipped[0] = (uint16)((uint32)position[0] | ((uint32)position[1] << 8));
    clipped[1] = (uint16)((uint32)position[2] | ((uint32)position[3] << 8));
    clipped[2] = (uint16)((uint32)position[4] | ((uint32)position[5] << 8));
    sint32 signed_x = (sint16)clipped[0];
    uint32 selected_x = game_progress.camera_clip_bounds[0];
    uint32 x_bits = clipped[0];
    if (lower_x < signed_x)
        selected_x = x_bits;
    sint32 upper_x = (sint16)game_progress.camera_clip_bounds[3];
    uint32 clamped_x = (uint32)upper_x;
    if ((sint16)(selected_x & 0xffff) < upper_x)
        clamped_x = selected_x;
    uint32 selected_y = game_progress.camera_clip_bounds[1];
    uint32 y_bits = clipped[1];
    sint32 lower_y = (sint16)game_progress.camera_clip_bounds[1];
    clipped[0] = (uint16)clamped_x;
    if (lower_y < (sint16)(y_bits & 0xffff))
        selected_y = y_bits;
    sint32 upper_y = (sint16)game_progress.camera_clip_bounds[4];
    uint32 clamped_y = (uint32)upper_y;
    if ((sint16)(selected_y & 0xffff) < upper_y)
        clamped_y = selected_y;
    uint32 selected_z = game_progress.camera_clip_bounds[2];
    uint32 z_bits = clipped[2];
    sint32 lower_z = (sint16)game_progress.camera_clip_bounds[2];
    clipped[1] = (uint16)clamped_y;
    if (lower_z < (sint16)(z_bits & 0xffff))
        selected_z = z_bits;
    sint32 upper_z = (sint16)game_progress.camera_clip_bounds[5];
    uint32 clamped_z = (uint32)upper_z;
    if ((sint16)(selected_z & 0xffff) < upper_z)
        clamped_z = selected_z;
    clipped[2] = (uint16)clamped_z;
    uint32 position_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    delta[0] = (uint8)(clamped_x - position_x);
    delta[1] = (uint8)((clamped_x - position_x) >> 8);
    uint32 local_y = clipped[1];
    uint32 position_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    delta[2] = (uint8)(local_y - position_y);
    delta[3] = (uint8)((local_y - position_y) >> 8);
    uint32 local_z = clipped[2];
    uint32 position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 result = local_z - position_z;
    delta[4] = (uint8)(result);
    delta[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3CalculateCameraCeilingCorrection(const uint8 *position, uint32 object, uint8 *delta)
{
    FUNCTION_MARKER(0x80059d94, "SLUS_008.06");
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    delta[3] = 0;
    delta[4] = 0;
    delta[5] = 0;
    uint32 blocked = game_progress.camera_horizontal_lock;
    if (blocked != 0)
        return blocked;
    uint32 enabled = game_progress.camera_saved_tracking_mode;
    if (enabled == 0)
        return 0;
    uint32 ceiling = (uint16)game_progress.camera_ceiling;
    uint32 clearance = (uint16)game_progress.camera_tuning[14];
    sint32 signed_position = (sint16)((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 position_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 threshold = ceiling - clearance;
    sint32 signed_threshold = (sint16)(threshold & 0xffff);
    if (signed_threshold >= signed_position)
        return 0;
    sint32 signed_object = r_s16(object + 4);
    uint32 object_z = r_u16(object + 4);
    uint32 result;
    if (signed_threshold >= signed_object)
        result = threshold - position_z;
    else
    {
        if (signed_position < signed_object)
            object_z = position_z;
        uint32 limit = game_progress.camera_tuning[15];
        sint32 difference = (sint16)((threshold - object_z) & 0xffff);
        uint32 selected = uint32(0) - limit;
        if ((sint32)selected < difference)
            selected = (uint32)difference;
        if ((sint32)selected >= (sint32)limit)
            selected = limit;
        result = object_z + selected - position_z;
    }
    delta[4] = (uint8)result;
    delta[5] = (uint8)(result >> 8);
    return result;
}

uint32 G3WriteSmoothedCameraPosition(uint8 *vector)
{
    FUNCTION_MARKER(0x80050b94, "SLUS_008.06");
    uint32 raw_x = game_progress.camera_smoothing_position[0];
    sint32 x = (sint32)raw_x >> 16;
    uint32 raw_y = game_progress.camera_smoothing_position[1];
    uint32 raw_z = game_progress.camera_smoothing_position[2];
    sint32 y = (sint32)raw_y >> 16;
    sint32 z = (sint32)raw_z >> 16;
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    vector[0] = (uint8)x;
    vector[1] = (uint8)((uint32)x >> 8);
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    vector[2] = (uint8)y;
    vector[3] = (uint8)((uint32)y >> 8);
    if (z < -32767)
        z = -32767;
    uint32 result = z > 32767 ? 1 : 0;
    if (result != 0)
        z = 32767;
    vector[4] = (uint8)z;
    vector[5] = (uint8)((uint32)z >> 8);
    return result;
}

uint32 G3UpdateCameraSmoothing(const uint8 *vector)
{
    FUNCTION_MARKER(0x80050ce4, "SLUS_008.06");
    uint32 x = (uint32)(sint32)(sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 y = (uint32)(sint32)(sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 z = (uint32)(sint32)(sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    x <<= 16;
    y <<= 16;
    z <<= 16;
    game_progress.camera_smoothing_target[0] = x;
    game_progress.camera_smoothing_target[1] = y;
    game_progress.camera_smoothing_target[2] = z;
    uint32 current = game_progress.camera_smoothing_target[0];
    uint32 previous = game_progress.camera_smoothing_position[0];
    uint32 dx = current - previous;
    uint32 doubled_x = dx << 1;
    current = game_progress.camera_smoothing_target[1];
    previous = game_progress.camera_smoothing_position[1];
    uint32 dy = current - previous;
    uint32 doubled_y = dy << 1;
    current = game_progress.camera_smoothing_target[2];
    previous = game_progress.camera_smoothing_position[2];
    uint32 dz = current - previous;
    uint32 doubled_z = dz << 1;
    uint32 correction_x = (uint32)((sint32)doubled_x / 5);
    uint32 correction_y = (uint32)((sint32)doubled_y / 5);
    uint32 correction_z = (uint32)((sint32)doubled_z / 5);
    uint32 value = game_progress.camera_smoothing_velocity[0];
    uint32 saved_x = value;
    value = game_progress.camera_smoothing_velocity[1];
    uint32 saved_y = value;
    value = game_progress.camera_smoothing_velocity[2];
    uint32 saved_z = value;
    value = game_progress.camera_smoothing_velocity[0];
    game_progress.camera_smoothing_velocity[0] = value + correction_x;
    value = game_progress.camera_smoothing_velocity[1];
    uint32 correction = correction_y;
    game_progress.camera_smoothing_velocity[1] = value + correction;
    value = game_progress.camera_smoothing_velocity[2];
    correction = correction_z;
    game_progress.camera_smoothing_velocity[2] = value + correction;
    value = game_progress.camera_smoothing_velocity[0];
    previous = saved_x;
    game_progress.camera_smoothing_velocity[0] = value - previous;
    value = game_progress.camera_smoothing_velocity[1];
    previous = saved_y;
    uint32 increment_x = game_progress.camera_smoothing_velocity[0];
    game_progress.camera_smoothing_velocity[1] = value - previous;
    value = game_progress.camera_smoothing_velocity[2];
    previous = saved_z;
    uint32 base_x = game_progress.camera_smoothing_position[0];
    uint32 prospective_x = base_x + increment_x;
    game_progress.camera_smoothing_velocity[2] = value - previous;
    uint32 base_y = game_progress.camera_smoothing_position[1];
    value = game_progress.camera_smoothing_velocity[1];
    uint32 prospective_y = base_y + value;
    uint32 base_z = game_progress.camera_smoothing_position[2];
    value = game_progress.camera_smoothing_velocity[2];
    uint32 prospective_z = base_z + value;
    current = game_progress.camera_smoothing_target[0];
    uint32 offset_x = prospective_x - current;
    current = game_progress.camera_smoothing_target[1];
    uint32 offset_y = prospective_y - current;
    current = game_progress.camera_smoothing_target[2];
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
    current = game_progress.camera_smoothing_target[0];
    game_progress.camera_smoothing_position[0] = current + offset_x;
    current = game_progress.camera_smoothing_target[1];
    game_progress.camera_smoothing_position[1] = current + offset_y;
    current = game_progress.camera_smoothing_target[2];
    uint32 result = current + offset_z;
    game_progress.camera_smoothing_position[2] = result;
    return result;
}

void G3InitializeCameraSmoothing(const uint8 *vector)
{
    FUNCTION_MARKER(0x80050c5c, "SLUS_008.06");
    uint32 x = (uint32)(sint32)(sint16)((uint32)vector[0] | ((uint32)vector[1] << 8));
    uint32 y = (uint32)(sint32)(sint16)((uint32)vector[2] | ((uint32)vector[3] << 8));
    uint32 z = (uint32)(sint32)(sint16)((uint32)vector[4] | ((uint32)vector[5] << 8));
    y <<= 16;
    x <<= 16;
    z <<= 16;
    game_progress.camera_smoothing_target[0] = x;
    game_progress.camera_smoothing_target[1] = y;
    game_progress.camera_smoothing_target[2] = z;
    game_progress.camera_smoothing_position[0] = x;
    game_progress.camera_smoothing_position[1] = y;
    game_progress.camera_smoothing_position[2] = z;
    game_progress.camera_smoothing_velocity[0] = 0;
    game_progress.camera_smoothing_velocity[1] = 0;
    game_progress.camera_smoothing_velocity[2] = 0;

}


uint32 G3OrbitCameraState::Configure(uint32 camera, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051314, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    bool has_tilt = false;
    bool has_distance = false;
    bool has_angle = false;
    bool has_bounds = false;
    uint32 tilt = 0;
    uint32 distance = 0;
    uint32 angle = 0;
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    while (record < end)
    {
        uint32 word = r_u32(record);
        uint32 expected = 0x746c6974u;
        if (word == expected)
        {
            uint32 shifted = r_u32(record + 12) << 12;
            sint64 product = (sint64)(sint32)shifted * (sint32)0xb60b60b7;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + shifted;
            tilt = (uint32)((sint32)sum >> 8) - (uint32)((sint32)shifted >> 31);
            has_tilt = true;
            goto next_record;
        }
        expected = 0x74736964u;
        if (word == expected)
        {
            distance = r_u16(record + 12);
            has_distance = true;
            goto next_record;
        }
        expected = 0x61746f72u;
        if (word == expected)
        {
            angle = r_u16(record + 12);
            has_angle = true;
            goto next_record;
        }
        expected = 0x65657073u;
        if (word == expected)
        {
            uint32 mode = r_u32(record + 12);
            expected = 0x74736166u;
            if (mode == expected)
                game_progress.camera_transition_mode = 0;
            else
            {
                expected = 0x776f6c73u;
                if (mode == expected)
                    game_progress.camera_transition_mode = 8;
            }
            goto next_record;
        }
        expected = 0x6c6c6f63u;
        if (word == expected)
        {
            has_bounds = true;
            uint32 words[3];
            for (uint32 index = 0; index < 3; ++index)
            {
                uint32 source = record + 12 + index * 4;
                uint32 high_address = source + 3;
                uint32 high_lane = high_address & 3;
                uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                uint32 low_lane = source & 3;
                uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
                words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            }
            for (uint32 index = 0; index < 3; ++index)
            {
                uint32 destination = frame + 0x10 + index * 4;
                uint32 high_address = destination + 3;
                uint32 high_lane = high_address & 3;
                w_masked_u32(high_address & 0xfffffffc, words[index] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                uint32 low_lane = destination & 3;
                w_masked_u32(destination & 0xfffffffc, words[index] << (low_lane * 8), (15u << low_lane) & 15);
            }
        }
    next_record:
        uint32 step = r_u32(record + 8);
        record += step << 2;
    }
    uint32 result = G3Function80013C94(camera, 21, frame);
    if (has_bounds)
    {
        uint32 words[3];
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 source = frame + 0x10 + index * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low_lane = source & 3;
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 index = 0; index < 3; ++index)
        {
            this->SetBoundsWord(index, words[index]);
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


uint32 G3OrbitCameraState::HandleEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005153C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (event)
    {
    case 0:
        this->Initialize(object, game, payload, payload, frame);
        return 1;
    case 1:
        this->ApplyPose(object, game, payload, payload, frame);
        return 1;
    case 4:
        this->BuildPose(object, game, (uint8 *)psx_addr(payload, 18), payload);
        return 1;
    case 6:
        this->Reset();
        return 1;
    case 7:
        return game_progress.CameraTransitionActive();
    case 8:
    case 22:
        return 1;
    case 11:
        this->AdjustYaw(object, game, payload, payload, frame);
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
        if ((game_progress.camera_flags & 1) != 0)
            return 1;
        uint32 mode = game_progress.camera_transition_mode;
        this->target_distance = (uint16)(payload);
        if (mode == 0)
            this->distance = (uint16)(payload);
        return 1;
    }
    case 18:
    {
        if ((game_progress.camera_flags & 2) != 0)
            return 1;
        uint32 mode = game_progress.camera_transition_mode;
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


void G3OrbitCameraState::Reset(void)
{
    FUNCTION_MARKER(0x80050F64, "SLUS_008.06");
    this->Clear();
}


uint32 G3OrbitCameraState::Initialize(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80050f90, "SLUS_008.06");
    this->Clear();
    uint32 distance = game_progress.camera_base_distance;
    this->tilt = (uint16)((uint32)-1024);
    this->target_tilt = (uint16)((uint32)-1024);
    this->distance = (uint16)(distance);
    this->target_distance = (uint16)(distance);
    uint32 angle = r_u16(object + 0x1c);
    this->yaw = (uint16)(angle);
    return angle;
}


uint32 G3OrbitCameraState::BuildPose(uint32 object, uint32 game, uint8 *argument2, uint32 argument3)
{
    FUNCTION_MARKER(0x80050fe8, "SLUS_008.06");
    sint32 tilt = (sint16)this->tilt;
    const uint8 *origin = (const uint8 *)game_progress.camera_tracking.position;
    uint8 *output = argument2;
    if (tilt == -1024)
    {
        uint32 word = ReadLe32(origin);
        sint32 height = (sint16)ReadLe16(origin + 4);
        WriteLe32(output, word);
        WriteLe16(output + 4, (uint32)height);
    }
    else
    {
        uint32 distance = this->distance;
        uint8 rotated[6] = {0};
        WriteLe16(rotated + 2, uint32(0) - distance);
        G3VectorRotateYZ(rotated, (uint32)tilt);
        uint32 angle = (uint32)(sint16)this->yaw;
        G3VectorRotateXY(rotated, angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 offset = ReadLe16(rotated + axis * 2);
            uint32 coordinate = ReadLe16(origin + axis * 2);
            WriteLe16(output + axis * 2, offset + coordinate);
        }
    }
    if (((sint16)this->lower[0] != 0 || (sint16)this->lower[1] != 0 || (sint16)this->lower[2] != 0) && ((sint16)this->upper[0] != 0 || (sint16)this->upper[1] != 0 || (sint16)this->upper[2] != 0))
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 lower = (sint16)this->lower[axis];
            sint32 current = (sint16)ReadLe16(output + axis * 2);
            uint32 selected = this->lower[axis];
            uint32 current_bits = ReadLe16(output + axis * 2);
            if (lower < current)
                selected = current_bits;
            sint32 upper = (sint16)this->upper[axis];
            uint32 result = (uint32)upper;
            if ((sint16)(selected & 0xffff) < upper)
                result = selected;
            WriteLe16(output + axis * 2, result);
        }
    }
    uint32 target_bits = this->target_distance;
    sint32 target = (sint16)this->target_distance;
    sint32 current = (sint16)this->distance;
    uint32 current_bits = this->distance;
    if (target != current)
    {
        sint32 difference = (sint16)((target_bits - current_bits) & 0xffff);
        sint32 magnitude = difference < 0 ? -difference : difference;
        if (magnitude < 41)
            this->distance = (uint16)(target_bits);
        else if (difference > 0)
        {
            uint32 distance = this->distance;
            this->distance = (uint16)(distance + 40);
        }
        else
            this->distance = (uint16)(current_bits - 40);
    }
    target_bits = this->target_tilt;
    target = (sint16)this->target_tilt;
    current = (sint16)this->tilt;
    current_bits = this->tilt;
    if (target != current)
    {
        sint32 difference = (sint16)((target_bits - current_bits) & 0xffff);
        sint32 magnitude = difference < 0 ? -difference : difference;
        if (magnitude < 41)
            this->tilt = (uint16)(target_bits);
        else
            this->tilt = (uint16)(difference > 0 ? current_bits + 40 : current_bits - 40);
    }
    uint32 angle = this->tilt;
    WriteLe16(output + 0xe, 0);
    WriteLe16(output + 0xc, angle);
    angle = this->yaw;
    WriteLe16(output + 0x10, angle);
    return angle;
}


uint32 G3OrbitCameraState::ApplyPose(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800512c0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint8 pose[20];
    this->BuildPose(object, game, pose, argument3);
    WriteLe16(pose + 18, r_u16(frame + 0x22));
    return game_progress.ApplyCameraPose(object, pose);
}


uint32 G3OrbitCameraState::AdjustYaw(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800512f4, "SLUS_008.06");
    uint32 angle = this->yaw;
    uint32 change = r_u16(argument2 + 6);
    uint32 result = (angle + change) & 0xfff;
    this->yaw = (uint16)(result);
    return result;
}


uint32 GameProgress::AdvanceCameraTransition()
{
    FUNCTION_MARKER(0x80055A24, "SLUS_008.06");
    uint32 mode = this->camera_transition_mode;
    if ((sint32)mode < 0)
        mode = 0u - mode;
    sint32 divisor = (sint16)mode;
    if (divisor == 0)
    {
        uint32 distance = this->camera_distance_target;
        this->camera_current_distance = distance;
        return distance;
    }
    sint32 angle_limit = 1800 / divisor;
    uint32 first = this->camera_current_yaw;
    uint32 second = this->camera_current_pitch;
    uint32 second_target = this->camera_target_pitch;
    uint32 distance = this->camera_current_distance;
    uint32 distance_target = this->camera_distance_target;
    uint32 second_delta = second - second_target;
    uint32 distance_delta = distance - distance_target;
    sint32 distance_limit = 300 / divisor;
    uint32 first_target = this->camera_target_yaw;
    sint32 first_delta = (sint16)(first - first_target);
    sint32 first_step = -angle_limit;
    if (first_step < first_delta)
        first_step = first_delta;
    if (first_step < angle_limit)
        angle_limit = first_step;
    sint32 second_step = -distance_limit;
    if (second_step < (sint16)second_delta)
        second_step = (sint16)second_delta;
    sint32 selected_second = distance_limit;
    if (second_step < selected_second)
        selected_second = second_step;
    sint32 distance_step = -distance_limit;
    if (distance_step < (sint32)distance_delta)
        distance_step = (sint32)distance_delta;
    if (distance_step < distance_limit)
        distance_limit = distance_step;
    this->camera_current_yaw = (uint16)(first - (uint32)angle_limit);
    this->camera_current_pitch = (uint16)(second - (uint32)selected_second);
    uint32 result = distance - (uint32)(sint32)(sint16)distance_limit;
    this->camera_current_distance = result;
    return result;
}


uint32 GameProgress::InitializeCameraTransition(void)
{
    FUNCTION_MARKER(0x800555AC, "SLUS_008.06");
    uint32 source = this->camera_target_resource;
    if (source != 0)
    {
        const uint8 *target = (const uint8 *)psx_addr(source, 22);
        uint32 value = ReadLe16(target);
        this->camera_origin_x = (uint16)(value);
        value = ReadLe16(target + 2);
        this->camera_origin_y = (uint16)(value);
        value = ReadLe16(target + 4);
        this->camera_origin_z = (uint16)(value);
        value = ReadLe16(target + 8);
        this->camera_endpoint_x = (uint16)(value);
        value = ReadLe16(target + 0x0a);
        this->camera_endpoint_y = (uint16)(value);
        value = ReadLe16(target + 0x0c);
        this->camera_endpoint_z = (uint16)(value);
        sint32 first = (sint16)ReadLe16(target + 0x14);
        sint32 second = (sint16)ReadLe16(target + 4);
        uint32 selected = ReadLe16(target + 0x14);
        uint32 candidate = ReadLe16(target + 4);
        if (second < first)
            selected = candidate;
        this->camera_height_min = (uint16)(selected);
        first = (sint16)ReadLe16(target + 0x14);
        second = (sint16)ReadLe16(target + 4);
        selected = ReadLe16(target + 0x14);
        candidate = ReadLe16(target + 4);
        if (first < second)
            selected = candidate;
        this->camera_height_max = (uint16)(selected);
    }
    uint32 first = this->camera_target_yaw;
    uint32 second = this->camera_target_pitch;
    uint32 distance = this->camera_distance_target;
    this->camera_current_yaw = (uint16)(first);
    this->camera_current_pitch = (uint16)(second);
    this->camera_current_distance = distance;
    return first;
}


uint32 GameProgress::ComputeCameraPosition(uint8 *output, const uint8 *position)
{
    FUNCTION_MARKER(0x80055674, "SLUS_008.06");
    uint32 pitch = 0u - (uint32)(sint16)this->camera_current_pitch;
    uint32 flags = this->camera_flags;
    if ((flags & 1) != 0)
    {
        uint32 word = ((uint32)this->camera_origin_x | ((uint32)this->camera_origin_y << 16));
        word = ((uint32)this->camera_origin_x | ((uint32)this->camera_origin_y << 16));
        uint32 z = (uint32)(sint16)this->camera_origin_z;
        WriteLe32(output, word);
        WriteLe16(output + 4, z);
        return 1;
    }
    uint32 yaw = this->camera_current_yaw;
    sint32 reverse = (sint16)this->camera_reverse;
    if (reverse == 1)
        yaw = 0u - (uint32)(sint32)(sint16)yaw;
    uint16 difference[3];
    uint32 coordinate = ReadLe16(position);
    uint32 origin = this->camera_origin_x;
    difference[0] = (uint16)(coordinate - origin);
    coordinate = ReadLe16(position + 2);
    origin = this->camera_origin_y;
    difference[2] = 0;
    difference[1] = (uint16)(coordinate - origin);
    uint32 length = (uint32)(sint32)(sint16)G3VectorLengthXY((const uint8 *)difference);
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
    uint32 sine = G3Function8005B590(signed_pitch);
    uint32 cosine = G3Function8005B470(signed_pitch);
    uint32 product = (uint32)(sint32)(sint16)adjustment * sine;
    uint32 height;
    if (cosine == 0)
        height = (sint32)product < 0 ? 1u : 0xffffffff;
    else if (product == 0x80000000 && cosine == 0xffffffff)
        height = 0x80000000;
    else
        height = (uint32)((sint32)product / (sint32)cosine);
    uint32 lower_z = (uint32)(sint16)this->camera_height_min;
    uint32 target_z = ReadLe16(position + 4);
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
    uint32 base_x = this->camera_origin_x;
    uint32 projected_x = (uint32)((sint32)product_x >> 12);
    uint32 result_x = base_x + projected_x;
    WriteLe16(output, result_x);
    uint32 base_y = this->camera_origin_y;
    uint32 projected_y = (uint16)((sint32)product_y >> 12);
    WriteLe16(output + 4, final_z);
    uint32 result = base_y + projected_y;
    WriteLe16(output + 2, result);
    return result;
}


uint32 GameProgress::ComputeCameraRotation(uint8 *output, const uint8 *state, const uint8 *position)
{
    FUNCTION_MARKER(0x800558B4, "SLUS_008.06");
    G3VectorDirectionAndDistance(output, position, state);
    uint32 angle = ReadLe16(output);
    uint32 offset = (uint16)this->camera_current_distance;
    WriteLe16(output, angle + offset);
    uint32 flags = this->camera_flags;
    if ((flags & 2) != 0)
    {
        angle = this->camera_endpoint_x;
        WriteLe16(output, angle);
    }
    flags = this->camera_flags;
    uint32 result = flags & 4;
    if (result != 0)
    {
        result = this->camera_endpoint_z;
        WriteLe16(output + 4, result);
    }
    return result;
}


uint32 GameProgress::UpdateCameraPoseDirection(uint8 *state, uint8 *rotation, const uint8 *position)
{
    FUNCTION_MARKER(0x80055940, "SLUS_008.06");
    this->ComputeCameraPosition(state, position);
    return this->ComputeCameraRotation(rotation, state, position);
}


uint32 GameProgress::ApplyCameraTransition(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055B40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint16 position[3] = {camera_tracking.position[0], camera_tracking.position[1], (uint16)(camera_tracking.position[2] - 0x100)};
    uint8 pose[24];
    this->UpdateCameraTransitionPose(pose, (const uint8 *)position);
    WriteLe16(pose + 18, r_u16(frame + 0x22));
    game_progress.ApplyCameraPose(object, pose);
    return this->AdvanceCameraTransition();
}


uint32 GameProgress::HasCameraTransition(void)
{
    FUNCTION_MARKER(0x80055BAC, "SLUS_008.06");
    return this->camera_transition_mode != 0;
}


uint32 GameProgress::UpdateCameraTransitionPose(uint8 *state, const uint8 *position)
{
    FUNCTION_MARKER(0x80055990, "SLUS_008.06");
    uint32 word = ReadLe32(position);
    uint32 z = (uint32)(sint16)ReadLe16(position + 4);
    WriteLe32(state + 6, word);
    WriteLe16(state + 0x0a, z);
    z = ReadLe16(state + 0x0a);
    WriteLe16(state + 0x0a, z + 0x100);
    this->UpdateCameraPoseDirection(state, state + 0x0c, state + 6);
    uint16 difference_vector[3];
    uint32 target = ReadLe16(state + 6);
    uint32 origin = ReadLe16(state);
    difference_vector[0] = (uint16)(target - origin);
    target = ReadLe16(state + 8);
    origin = ReadLe16(state + 2);
    difference_vector[1] = (uint16)(target - origin);
    target = ReadLe16(state + 0x0a);
    origin = ReadLe16(state + 4);
    difference_vector[2] = (uint16)(target - origin);
    uint32 distance = G3VectorLength((const uint8 *)difference_vector);
    WriteLe32(state + 0x14, distance);
    return distance;
}


uint32 GameProgress::HandleCameraTransitionEvent(uint32 object, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80055F18, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    switch (event)
    {
    case 0:
        this->InitializeCameraTransition();
        return 1;
    case 1:
        this->ApplyCameraTransition(object, frame);
        return 1;
    case 4:
    {
        uint16 position[3] = {camera_tracking.position[0], camera_tracking.position[1], (uint16)(camera_tracking.position[2] - 0x100)};
        this->UpdateCameraTransitionPose((uint8 *)psx_addr(payload, 24), (const uint8 *)position);
        return 1;
    }
    case 6:
        this->ResetCameraTransition();
        return 1;
    case 7:
        return this->HasCameraTransition();
    case 17:
    {
        uint32 mode = this->camera_transition_mode;
        this->camera_target_yaw = (uint16)(payload);
        if (mode == 0)
            this->camera_current_yaw = (uint16)(payload);
        return 1;
    }
    case 18:
    {
        uint32 mode = this->camera_transition_mode;
        this->camera_target_pitch = (uint16)(payload);
        if (mode == 0)
            this->camera_current_pitch = (uint16)(payload);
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


void GameProgress::ResetCameraTransition(void)
{
    FUNCTION_MARKER(0x80055580, "SLUS_008.06");
    this->camera_target_yaw = 0;
    this->camera_target_pitch = 0;
    this->camera_current_yaw = 0;
    this->camera_current_pitch = 0;
    this->camera_current_distance = 0;
    this->camera_radius_max = 0;
    this->camera_radius_min = 0;
    this->camera_height_max = 0;
    this->camera_height_min = 0;
    this->camera_origin_x = 0;
    this->camera_origin_y = 0;
    this->camera_origin_z = 0;
    this->camera_endpoint_x = 0;
    this->camera_endpoint_y = 0;
    this->camera_endpoint_z = 0;
    this->camera_reverse = 0;
}


uint32 GameProgress::ApplyCameraTarget(uint32 object, uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800142f4, "SLUS_008.06");
    uint32 source = this->camera_target_resource;
    uint32 frame = guest_stack - 0x28;
    if (source == 0)
        return 0;
    const uint8 *target = (const uint8 *)psx_addr(source, 22);
    if ((flags & 1) != 0 && (this->camera_flags & 1) == 0)
    {
        uint16 difference[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 first = ReadLe16(target + axis * 2);
            uint32 second = ReadLe16(target + 0x10 + axis * 2);
            difference[axis] = (uint16)(first - second);
        }
        uint32 distance = G3VectorLength((const uint8 *)difference);
        uint32 upper = this->camera_parameters[1];
        if ((sint32)upper < (sint32)distance)
            distance = upper;
        else
        {
            uint32 lower = this->camera_parameters[0];
            if ((sint32)distance < (sint32)lower)
                distance = lower;
        }
        uint32 game = this->game_root_address;
        this->camera_base_distance = (uint16)(distance);
        G3Function80053F98(object, game, 0x11, distance, frame);
    }
    if ((flags & 2) != 0 && (this->camera_flags & 2) == 0)
    {
        uint32 angle = (uint32)(sint16)ReadLe16(target + 8);
        uint32 game = this->game_root_address;
        angle &= 0xfff;
        this->camera_base_pitch = (uint16)(angle);
        G3Function80053F98(object, game, 0x12, angle, frame);
    }
    if ((flags & 4) != 0)
    {
        uint32 value = (uint32)(sint16)ReadLe16(target + 0xc);
        return G3Function80014298(object, value, frame);
    }
    return 0;
}


void GameProgress::SetCameraTargetResource(uint32 source)
{
    FUNCTION_MARKER(0x80014450, "SLUS_008.06");
    this->camera_target_resource = source;
}


uint32 GameProgress::ConfigureCameraTransition(uint32 camera, uint32 command, uint32 guest_stack)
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
    uint32 count = r_u32(command + 8);
    uint32 record = command + 12;
    uint32 end = command + (count << 2);
    uint32 path = 0;
    if (record < end)
    {
        uint32 maximum_key = 0x7278616du;
        uint32 path_key = 0x74617369u;
        uint32 inverse_key = 0x65766e69u;
        uint32 minimum_key = 0x726e696du;
        uint32 distance_key = 0x74736964u;
        uint32 tilt_key = 0x746c6974u;
        do
        {
            uint32 word = r_u32(record);
            uint32 second;
            uint32 expected;
            uint32 value;
            if (word == path_key)
            {
                path = r_u32(record + 12);
                goto next_record;
            }
            if (word == inverse_key)
            {
                second = r_u32(record + 4);
                expected = 0x5f657372u;
                if (second == expected)
                {
                    inverse = 1;
                    goto next_record;
                }
            }
            word = r_u32(record);
            if (word == maximum_key)
            {
                second = r_u32(record + 4);
                expected = 0x5f5f6461u;
                if (second == expected)
                {
                    maximum = r_u32(record + 12);
                    if ((sint32)maximum < 0)
                        maximum = uint32(0) - maximum;
                    goto next_record;
                }
                word = r_u32(record);
            }
            if (word == minimum_key)
            {
                second = r_u32(record + 4);
                expected = 0x5f5f6461u;
                if (second == expected)
                {
                    minimum = r_u32(record + 12);
                    if ((sint32)minimum < 0)
                        minimum = uint32(0) - minimum;
                    goto next_record;
                }
            }
            word = r_u32(record);
            if (word == distance_key)
            {
                second = r_u32(record + 4);
                expected = 0x65636e61u;
                if (second == expected)
                {
                    value = r_u32(record + 12);
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_target_yaw = (uint16)(value);
                    goto next_record;
                }
                word = r_u32(record);
            }
            if (word == tilt_key)
            {
                second = r_u32(record + 4);
                expected = 0x5f5f5f5fu;
                if (second == expected)
                {
                    value = r_u32(record + 12);
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_target_pitch = (uint16)(uint32(0) - value);
                    goto next_record;
                }
            }
            word = r_u32(record);
            expected = 0x746c6974u;
            if (word == expected)
            {
                second = r_u32(record + 4);
                expected = 0x7366666fu;
                if (second == expected)
                {
                    value = r_u32(record + 12);
                    if ((sint32)value < 0)
                        value = uint32(0) - value;
                    this->camera_distance_target = value;
                    goto next_record;
                }
            }
            word = r_u32(record);
            expected = 0x65657073u;
            if (word == expected)
            {
                value = r_u32(record + 12);
                expected = 0x74736166u;
                if (value == expected)
                    this->camera_transition_mode = 0;
                else
                {
                    expected = 0x776f6c73u;
                    if (value == expected)
                        this->camera_transition_mode = 8;
                    else
                    {
                        expected = 0x7265766fu;
                        if (value == expected)
                            this->camera_transition_mode = (uint32)-8;
                    }
                }
            }
        next_record:
            uint32 step = r_u32(record + 8);
            record += step << 2;
        }
        while (record < end);
    }
    if (path != 0)
        this->camera_target_resource = path;
    uint32 result = this->camera_target_resource;
    if (result == 0)
        return 0;
    G3Function80013C94(camera, 2, frame);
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


uint32 GameProgress::ApplyCameraPose(uint32 object, const uint8 *packed)
{
    FUNCTION_MARKER(0x8005a248, "SLUS_008.06");
    {
        uint32 destination = object;
        uint32 value = ReadLe16(packed) | ((uint32)ReadLe16(packed + 2) << 16);
        uint32 tail = (uint32)(sint32)(sint16)ReadLe16(packed + 4);
        uint32 high_address = destination + 3;
        uint32 high_byte = high_address & 3;
        uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
        uint32 previous = r_u32(high_address & ~uint32(3));
        w_u32(high_address & ~uint32(3), (previous & preserve) | (value >> ((3 - high_byte) << 3)));
        uint32 low_byte = destination & 3;
        preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
        previous = r_u32(destination & ~uint32(3));
        w_u32(destination & ~uint32(3), (previous & preserve) | (value << (low_byte << 3)));
        w_u16(destination + 4, tail);
    }
    uint32 first = ReadLe16(packed + 12) | ((uint32)ReadLe16(packed + 14) << 16);
    uint32 second = ReadLe16(packed + 16) | ((uint32)ReadLe16(packed + 18) << 16);
    for (uint32 field = 0; field < 2; ++field)
    {
        uint32 destination = object + 0x10 + field * 4;
        uint32 value = field == 0 ? first : second;
        uint32 high_address = destination + 3;
        uint32 high_byte = high_address & 3;
        uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
        uint32 previous = r_u32(high_address & ~uint32(3));
        w_u32(high_address & ~uint32(3), (previous & preserve) | (value >> ((3 - high_byte) << 3)));
        uint32 low_byte = destination & 3;
        preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
        previous = r_u32(destination & ~uint32(3));
        w_u32(destination & ~uint32(3), (previous & preserve) | (value << (low_byte << 3)));
    }
    uint32 x = r_u16(object + 0x10);
    uint32 y = r_u16(object + 0x12);
    uint32 z = r_u16(object + 0x14);
    w_u16(object + 0x1c, z);
    uint32 result = (uint32)(sint32)(sint16)(z & 0xffff);
    w_u16(object + 8, x);
    w_u16(object + 10, y);
    w_u16(object + 12, z);
    w_u16(object + 0x18, x);
    w_u16(object + 0x1a, y);
    this->camera_state_parameter = result;
    return result;
}


void G3CameraTracking::CopyObjectPosition(uint32 object, uint32 height)
{
    position[0] = r_u16(object + 0x58);
    position[1] = r_u16(object + 0x5a);
    position[2] = (uint16)(r_u16(object + 0x5c) + height);
}

uint32 GameProgress::UpdateTrackedCameraPosition(uint32 reset, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800145d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_tracking.previous_position[axis] = camera_tracking.position[axis];
    }
    uint32 object = camera_tracking.object_address;
    uint32 target = r_u32(object + 0xec);
    uint32 accepted = 0;
    if (target != 0)
    {
        // retain the event payload bits across the level module boundary
        accepted = G3DispatchStateEvent(target, object, game_root_address, 0x7ed, 0x80096b38, frame);
    }
    if (accepted == 0)
        camera_tracking.CopyObjectPosition(camera_tracking.object_address, 0);
    camera_tracking.moved = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint16 current = camera_tracking.position[axis];
        if (reset != 0)
            camera_tracking.previous_position[axis] = current;
        sint32 delta = (sint16)(current - camera_tracking.previous_position[axis]);
        if (delta <= -3 || delta >= 3)
            camera_tracking.moved = 1;
    }
    return 1;
}


uint32 G3CameraBlendState::HandleEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E5F8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    switch (event)
    {
    case 0:
        this->Initialize(object, payload);
        return 1;
    case 1:
        this->Update(object, game, frame);
        return 1;
    case 2:
    {
        uint32 previous_mode = this->mode;
        this->Finish(object, frame);
        if (payload == previous_mode)
            return 1;
        uint32 mode = game_progress.camera_current_state;
        G3CameraHandler target = G3CameraStateHandler(mode);
        if (target == 0)
            return 0;
        return G3InvokeCameraHandler(target, object, game, 2, payload, frame);
    }
    case 6:
        this->Reset();
        return 1;
    case 11:
        this->ForwardInput(object, payload, frame);
        return 1;
    case 22:
    {
        this->Finish(object, frame);
        uint32 mode = game_progress.camera_current_state;
        G3CameraHandler target = G3CameraStateHandler(mode);
        if (target == 0)
            return 0;
        return G3InvokeCameraHandler(target, object, game, 22, payload, frame);
    }
    case 24:
    {
        uint32 mode = this->mode;
        G3CameraHandler target = G3CameraStateHandler(mode);
        return G3InvokeCameraHandler(target, object, game, 24, payload, frame);
    }
    default:
        return 0;
    }
}


void G3CameraBlendState::Reset(void)
{
    FUNCTION_MARKER(0x8004DF5C, "SLUS_008.06");
    this->Clear();
}


uint32 G3CameraBlendState::Initialize(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x8004DF88, "SLUS_008.06");
    this->Clear();
    uint32 previous_mode = game_progress.camera_current_state;
    this->mode = mode;
    this->rate = 0;
    this->progress = 0x1000;
    this->previous_mode = previous_mode;
    uint32 words[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 source = object + 0x10 + index * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
        words[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        WriteLe32((uint8 *)this->previous_rotation + index * 4, words[index]);
    }
    uint32 high_address = object + 3;
    uint32 high_lane = high_address & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
    uint32 low_lane = object & 3;
    uint32 low = r_masked_u32(object & 0xfffffffc, (15u << low_lane) & 15);
    uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    uint32 z = (uint32)r_s16(object + 4);
    WriteLe32((uint8 *)this->previous_position, word);
    this->previous_position[2] = (uint16)z;
    this->active = 1;
    this->duration = 30;
    return 30;
}


uint32 G3CameraBlendState::Update(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E03C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    uint32 mode = this->mode;
    G3CameraHandler target = G3CameraStateHandler(mode);
    w_u32(frame + 0x58, 0);
    G3InvokeCameraHandler(target, object, game, 4, frame + 0x28, frame);
    uint32 coordinate = r_u16(frame + 0x28);
    uint32 delta_x = coordinate - r_u16(object);
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    w_u16(frame + 0x20, delta_x);
    coordinate = r_u16(frame + 0x2a);
    uint32 delta_y = coordinate - r_u16(object + 2);
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    w_u16(frame + 0x22, delta_y);
    coordinate = r_u16(frame + 0x2c);
    uint32 delta_z = coordinate - r_u16(object + 4);
    sint32 z = (sint16)delta_z;
    uint32 squared_z = (uint32)(z * z);
    uint32 requested_angle = (uint32)r_s16(frame + 0x34);
    w_u16(frame + 0x24, delta_z);
    uint32 current_angle = (uint32)r_s16(object + 0x18);
    uint32 squared_length = squared_x + squared_y + squared_z;
    uint32 difference = G3Function80038B48(current_angle, requested_angle);
    bool close = false;
    if (this->active != 0 && (sint32)squared_length < 64)
    {
        sint32 signed_difference = (sint16)difference;
        uint32 magnitude = signed_difference < 0 ? 0u - (uint32)signed_difference : (uint32)signed_difference;
        if ((sint32)magnitude < 8)
        {
            w_u32(frame + 0x58, 1);
            close = true;
        }
    }
    uint8 pose[24];
    for (uint32 index = 0; index < 24; ++index)
        pose[index] = r_u8(frame + 0x40 + index);
    uint8 completion[4];
    WriteLe32(completion, r_u32(frame + 0x58));
    if (!close)
    {
        uint32 progress = this->gate;
        uint32 result = this->Blend((const uint8 *)psx_addr(frame + 0x28, 6), (const uint8 *)psx_addr(frame + 0x34, 6), (const uint8 *)this->previous_position, (const uint8 *)this->previous_rotation, pose, pose + 12, progress, completion);
        w_u32(frame + 0x58, ReadLe32(completion));
        if (result == 0)
            return result;
    }
    uint32 completed = ReadLe32(completion);
    this->active = 0;
    if (completed != 0)
    {
        uint32 words[4];
        for (uint32 index = 0; index < 4; ++index)
            words[index] = r_u32(frame + 0x28 + index * 4);
        for (uint32 index = 0; index < 4; ++index)
            w_u32(frame + 0x40 + index * 4, words[index]);
        words[0] = r_u32(frame + 0x38);
        words[1] = r_u32(frame + 0x3c);
        w_u32(frame + 0x50, words[0]);
        w_u32(frame + 0x54, words[1]);
        this->Finish(object, frame);
        for (uint32 index = 0; index < 24; ++index)
            pose[index] = r_u8(frame + 0x40 + index);
    }
    return game_progress.ApplyCameraPose(object, pose);
}


uint32 G3CameraBlendState::Finish(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E1F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 state = this->mode;
    G3Function80015098(state);
    uint32 mode = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(mode);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 payload = game_progress.camera_transition_mode;
    return G3InvokeCameraHandler(target, object, game, 16, payload, frame);
}


uint32 G3CameraBlendState::ForwardInput(uint32 object, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E260, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 state = this->mode;
    G3Function80015098(state);
    uint32 mode = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(mode);
    if (target == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    return G3InvokeCameraHandler(target, object, game, 11, payload, frame);
}


uint32 G3CameraBlendState::Blend(const uint8 *position, const uint8 *rotation, const uint8 *previous_position, const uint8 *previous_rotation, uint8 *output_position, uint8 *output_rotation, uint32 gated, uint8 *completed)
{
    FUNCTION_MARKER(0x8004E2F4, "SLUS_008.06");
    WriteLe32(completed, 0);
    if (gated != 0 && game_progress.camera_tracking.moved == 0)
        return 0;
    uint16 difference[3];
    uint16 scaled[3];
    uint16 rotation_difference[3];
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coordinate = ReadLe16(position + index * 2);
        uint32 previous = ReadLe16(previous_position + index * 2);
        difference[index] = (uint16)(coordinate - previous);
    }
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 angle = ReadLe16(rotation + index * 2);
        uint32 previous = ReadLe16(previous_rotation + index * 2);
        rotation_difference[index] = (uint16)(angle - previous);
    }
    uint32 distance = G3VectorLength((const uint8 *)difference);
    uint32 angle = rotation_difference[0] & 0xfff;
    rotation_difference[0] = (uint16)angle;
    if (angle >= 0x800)
        rotation_difference[0] = (uint16)(angle - 0x1000);
    angle = rotation_difference[2] & 0xfff;
    rotation_difference[2] = (uint16)angle;
    if (angle >= 0x800)
        rotation_difference[2] = (uint16)(angle - 0x1000);
    if (distance == 0 && (sint16)rotation_difference[0] == 0 && (sint16)rotation_difference[1] == 0 && (sint16)rotation_difference[2] == 0)
    {
        WriteLe32(completed, 1);
        return 1;
    }
    uint32 duration = this->duration;
    uint32 step = duration == 0 ? 0xffffffff : (uint32)(4096 / (sint32)duration);
    uint32 rate = (uint32)(sint16)this->rate;
    uint32 progress = (uint32)(sint16)this->progress;
    uint32 previous;
    uint32 coordinate;
    uint32 change = G3Function80064680(progress, rate, step);
    change = (uint32)(sint16)change;
    uint32 magnitude = (sint32)change < 0 ? 0u - change : change;
    if ((sint32)magnitude < 9)
    {
        WriteLe32(completed, 1);
        return 1;
    }
    progress = this->progress + change;
    uint32 weight = 0x1000u - progress;
    uint32 product = weight * distance;
    this->progress = progress;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 length = (uint32)((sint32)(product << 4) >> 16);
    G3VectorScaleToLength((uint8 *)scaled, length, (const uint8 *)difference);
    for (uint32 index = 0; index < 3; ++index)
    {
        coordinate = scaled[index];
        previous = ReadLe16(previous_position + index * 2);
        WriteLe16(output_position + index * 2, coordinate + previous);
    }
    uint32 pitch = (uint32)(sint16)rotation_difference[0] * weight;
    if ((sint32)pitch < 0)
        pitch += 0xfff;
    uint32 yaw = (uint32)(sint16)rotation_difference[2] * weight;
    pitch = (uint32)((sint32)pitch >> 12);


    if ((sint32)yaw < 0)
        yaw += 0xfff;
    yaw = (uint32)((sint32)yaw >> 12);

    previous = ReadLe16(previous_rotation);
    WriteLe16(output_rotation, pitch + previous);
    coordinate = 0;
    previous = ReadLe16(previous_rotation + 2);
    WriteLe16(output_rotation + 2, coordinate + previous);
    coordinate = (uint16)yaw;
    previous = ReadLe16(previous_rotation + 4);
    WriteLe16(output_rotation + 4, coordinate + previous);
    return 1;
}


uint32 G3CameraBlendState::SetGate(uint32 transition)
{
    FUNCTION_MARKER(0x8004E2D0, "SLUS_008.06");
    this->gate = transition == 0xffffffff;
    return 1;
}

static uint32 UpdateProjectionVectors(uint32 object)
{
    FUNCTION_MARKER(0x80014164, "SLUS_008.06");
    uint32 matrix = r_u32(object + 0x80);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &game_progress.projection_vectors[0], (SVECTOR *)psx_addr(object + 0x20, 6));
    matrix = r_u32(object + 0x80);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &game_progress.projection_vectors[1], (SVECTOR *)psx_addr(object + 0x26, 6));
    matrix = r_u32(object + 0x80);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &game_progress.projection_vectors[2], (SVECTOR *)psx_addr(object + 0x2c, 6));
    matrix = r_u32(object + 0x80);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &game_progress.projection_vectors[3], (SVECTOR *)psx_addr(object + 0x40, 6));
    matrix = r_u32(object + 0x80);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &game_progress.projection_vectors[4], (SVECTOR *)psx_addr(object + 0x46, 6));
    uint32 xy = r_u32(object);
    uint32 z_pad = r_u32(object + 4);
    VECTOR first = RotatePackedVector((const uint8 *)psx_addr(object + 0x20, 18), xy, z_pad);
    w_u32(object + 0x60, first.vx);
    w_u32(object + 0x64, first.vy);
    w_u32(object + 0x68, first.vz);
    xy = r_u32(object);
    z_pad = r_u32(object + 4);
    VECTOR second = RotatePackedVector((const uint8 *)psx_addr(object + 0x40, 18), xy, z_pad);
    w_u32(object + 0x6c, second.vx);
    w_u32(object + 0x70, second.vy);
    w_u32(object + 0x74, second.vz);
    return object + 0x6c;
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

static void BuildCameraViewMatrices(uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80030FF0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    uint32 matrix = r_u32(camera + 0x78);
    MATRIX rotation;
    MATRIX basis;
    uint16 origin[3];
    if ((game_progress.main_flags & 8) == 0)
    {
        if (G3Function8004D9C0() == 0)
        {
            uint32 source = G3Function8004D9F0();
            TransposeMatrix((MATRIX *)psx_addr(source, 18), &rotation);
        }
        else
            SetIdentityRotation((uint8 *)&rotation);
        RotateMatrixRowsZ(0u - (uint32)r_s16(camera + 0xc), (uint8 *)&rotation);
        RotateMatrixRowsY(0u - (uint32)r_s16(camera + 0xa), (uint8 *)&rotation);
        RotateMatrixRowsX(0u - (uint32)r_s16(camera + 8), (uint8 *)&rotation);
        origin[0] = r_u16(camera);
        origin[1] = r_u16(camera + 2);
        origin[2] = r_u16(camera + 4);
    }
    else
    {
        uint16 angles[4];
        game_progress.CopyCameraVector(origin);
        game_progress.CopyCameraVectorWithPadding(angles);
        SetIdentityRotation((uint8 *)&rotation);
        RotateMatrixRowsZ(0u - (uint32)(sint16)angles[2], (uint8 *)&rotation);
        RotateMatrixRowsY(0u - (uint32)(sint16)angles[1], (uint8 *)&rotation);
        RotateMatrixRowsX(0u - (uint32)(sint16)angles[0], (uint8 *)&rotation);
        game_progress.SetCameraVector(camera);
        w_u16(camera, origin[0]);
        w_u16(camera + 2, origin[1]);
        w_u16(camera + 4, origin[2]);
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
    WriteLe16((uint8 *)&rotation + 18, r_u16(frame + 0x22));
    WriteLe16((uint8 *)&basis + 18, r_u16(frame + 0x42));
    MulMatrix0(&basis, &rotation, (MATRIX *)psx_addr(matrix, 20));
    uint32 second_matrix = r_u32(camera + 0x7c);
    MulMatrix0(&basis, &rotation, (MATRIX *)psx_addr(second_matrix, 20));
    sint32 row_x = r_s16(matrix) * 512;
    sint32 row_y = r_s16(matrix + 2) * 512;
    sint32 row_z = r_s16(matrix + 4) * 512;
    w_u16(matrix, row_x / 320);
    w_u16(matrix + 2, row_y / 320);
    w_u16(matrix + 4, row_z / 320);
    uint16 scale[4];
    game_progress.GetCameraScale(scale);
    sint32 element = r_s16(matrix);
    for (uint32 index = 0; index != 9; ++index)
    {
        sint32 row_scale = (sint16)scale[index / 3];
        uint32 product = (uint32)element * (uint32)row_scale;
        sint32 next = 0;
        if (index != 8)
            next = r_s16(matrix + (index + 1) * 2);
        w_u16(matrix + index * 2, (sint32)product >> 12);
        element = next;
    }
    VECTOR translation = RotatePackedVector((const uint8 *)psx_addr(matrix, 18), xy, z_pad);
    TransMatrix((MATRIX *)psx_addr(matrix, 32), &translation);
    second_matrix = r_u32(camera + 0x7c);
    translation = RotatePackedVector((const uint8 *)psx_addr(second_matrix, 18), xy, z_pad);
    second_matrix = r_u32(camera + 0x7c);
    TransMatrix((MATRIX *)psx_addr(second_matrix, 32), &translation);
}

static uint32 UpdateCameraProjection(uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004D968, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    BuildCameraViewMatrices(camera, frame);
    uint32 matrix = r_u32(camera + 0x7c);
    w_u16(matrix + 0x12, 0);
    uint32 inverse = r_u32(camera + 0x80);
    matrix = r_u32(camera + 0x7c);
    G3Function800313E0((uint8 *)psx_addr(inverse, 32), (const uint8 *)psx_addr(matrix, 32), frame);
    return UpdateProjectionVectors(camera);
}

uint32 GameProgress::UpdateCameraMatrices(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026E80, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->camera_stage = 1;
    G3Function8001471C(game, frame);
    uint32 camera = r_u32(game + 0x4c);
    uint32 result = UpdateCameraProjection(camera, frame);
    this->camera_stage = 1;
    return result;
}

uint32 GameProgress::InitializeLevelCamera(uint32 object, const G3LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004d8b8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3Function80013D38(object, frame);
    G3Function80012FA4(object, frame);
    uint32 value = level.start_position[2];
    this->camera_matrix_parameter = (uint16)(value);
    value = level.start_position[2];
    this->camera_matrix_setting = (uint16)(value);
    return value;
}
