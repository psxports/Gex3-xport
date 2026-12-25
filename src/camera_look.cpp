#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static const uint32 look_position_step = 133;
static const uint32 look_yaw_step = 128;
static const uint32 look_speed_limit = 32;
static const uint32 look_pitch_limit = 32;
static const uint32 look_acceleration = 2;

static uint32 ClampPlayerLook(uint16 &pitch, uint16 &yaw)
{
    FUNCTION_MARKER(0x8007DE0C, "SLUS_008.06");
    if ((sint16)pitch < -0x300)
        pitch = (uint16)-0x300;
    else if ((sint16)pitch >= 0x201)
        pitch = 0x200;
    if ((sint16)yaw >= 0x801)
    {
        yaw = 0x800;
        return 0x800;
    }
    if ((sint16)yaw < -0x800)
        yaw = (uint16)-0x800;
    return 0xfffff800;
}

static uint32 GetLookCommands(SegmentRotation *&commands)
{
    FUNCTION_MARKER(0x8004DA94, "SLUS_008.06");
    commands = game_progress.look_rotations.commands;
    return PlayerLookRotations::count;
}

static uint32 BuildPlayerLookCommands(uint32 object, uint16 pitch, uint16 yaw)
{
    FUNCTION_MARKER(0x8007DEAC, "SLUS_008.06");
    uint32 state = r_u32(object + 0x24);
    SegmentRotation *commands;
    uint32 count = GetLookCommands(commands);
    for (uint32 index = 0; index < count; ++index)
    {
        commands[index].x = commands[index].y = commands[index].z = 0;
    }
    sint32 scaled_pitch = -3 * (sint16)pitch;
    sint32 scaled_yaw = 3 * (sint16)yaw;
    if (scaled_pitch < 0)
        scaled_pitch += 15;
    if (scaled_yaw < 0)
        scaled_yaw += 15;
    for (uint32 index = 0; index < 4; ++index)
    {
        SegmentRotation &local = commands[index * 2];
        SegmentRotation &world = commands[index * 2 + 1];
        local.x = (uint16)(scaled_pitch >> 4);
        local.selector = (uint16)(10 + index);
        world.z = (uint16)(scaled_yaw >> 4);
        world.selector = (uint16)(0x100a + index);
    }
    uint32 tuning = r_u32(state);
    commands[8].x = r_u16(tuning + 0x10);
    commands[8].selector = 14;
    commands[9].selector = 0xffff;
    w_u32(object + 0xa4, PlayerLookRotations::object_reference);
    w_u16(state + 0x22c, pitch);
    w_u16(state + 0x22e, yaw);
    return yaw;
}

static uint32 StepPlayerLook(uint32 state, uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step, uint16 &new_yaw, uint16 &new_pitch)
{
    FUNCTION_MARKER(0x8007e1c8, "SLUS_008.06");
    G3Function80038A4C(state + 0x1b6, yaw, yaw_step);
    uint32 angle = r_u16(state + 0x1b6) & 0xfff;
    new_yaw = (uint16)(angle < 0x800 ? angle : angle - 0x1000);
    G3Function80038A4C(state + 0x22a, pitch, pitch_step);
    angle = r_u16(state + 0x22a) & 0xfff;
    new_pitch = (uint16)(angle < 0x800 ? angle : angle - 0x1000);
    return angle < 0x800 ? 1 : angle - 0x1000;
}

uint32 UpdatePlayerLook(uint32 object, uint32 state, uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step)
{
    uint16 limited_yaw, limited_pitch;
    StepPlayerLook(state, yaw, pitch, yaw_step, pitch_step, limited_yaw, limited_pitch);
    ClampPlayerLook(limited_pitch, limited_yaw);
    w_u16(state + 0x22a, limited_pitch);
    w_u16(state + 0x1b6, limited_yaw);
    return BuildPlayerLookCommands(object, limited_pitch, limited_yaw);
}

static uint32 AdvanceLookValue(uint32 mode, uint32 &value, uint32 target, uint32 &velocity, uint32 &acceleration, uint32 delta_limit, uint32 limit)
{
    FUNCTION_MARKER(0x80052114, "SLUS_008.06");
    if (limit == 0)
    {
        value = target;
        return limit;
    }
    if ((sint32)limit < 0)
        limit = (uint32)(-4096 / (sint32)limit);
    uint32 updated_velocity;
    if (mode == 0)
    {
        uint32 position = value;
        uint32 old_velocity = velocity;
        uint32 delta = target - position;
        uint32 change = (uint32)((sint32)delta >> 2) - old_velocity;
        acceleration = change;
        old_velocity = velocity;
        updated_velocity = old_velocity + change;
    }
    else if (mode == 1)
    {
        uint32 position = value;
        uint32 delta = target - position;
        if (delta_limit != 0)
        {
            uint32 lower = 0u - delta_limit;
            if ((sint32)lower < (sint32)delta)
                lower = delta;
            delta = (sint32)lower < (sint32)delta_limit ? lower : delta_limit;
        }
        uint32 magnitude = (sint32)delta < 0 ? 0u - delta : delta;
        if ((sint32)limit >= (sint32)magnitude)
        {
            value = target;
            acceleration = 0;
            velocity = 0;
            return 0;
        }
        acceleration = delta;
        uint32 old_velocity = velocity;
        uint32 lower = 0u - limit;
        uint32 sum = old_velocity + delta;
        velocity = sum;
        if ((sint32)lower < (sint32)sum)
            lower = sum;
        updated_velocity = (sint32)lower < (sint32)limit ? lower : limit;
    }
    else
        return 1;
    velocity = updated_velocity;
    uint32 position = value;
    uint32 result = position + updated_velocity;
    value = result;
    return result;
}

static uint32 AdvanceLookAngle(uint16 &angle, uint16 target_angle, uint16 &velocity, uint16 &acceleration, uint32 limit)
{
    FUNCTION_MARKER(0x8005222C, "SLUS_008.06");
    uint32 current = angle & 0xfff;
    uint32 target = target_angle & 0xfff;
    uint32 speed = (uint32)(sint16)velocity;
    uint32 change = (uint32)(sint16)acceleration;
    if ((sint32)(target - current) >= 0x800)
        current += 0x1000;
    else if ((sint32)(current - target) >= 0x801)
        target += 0x1000;
    AdvanceLookValue(1, current, target, speed, change, 0, (uint32)(sint16)limit);
    velocity = (uint16)speed;
    acceleration = (uint16)change;
    angle = (uint16)(current & 0xfff);
    return angle;
}

uint32 ResetLookCamera(void)
{
    FUNCTION_MARKER(0x80051864, "SLUS_008.06");
    game_progress.look_camera.Clear();
    return 0x800a23a4;
}

uint32 IsLookCameraReady(void)
{
    FUNCTION_MARKER(0x800520cc, "SLUS_008.06");
    if (!game_progress.look_camera.positioned)
        return 0;
    if (!game_progress.look_camera.aligned)
        return 0;
    return game_progress.camera_recovery_timer == 0;
}

static uint32 InitializeLookCamera(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051890, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    G3LookCamera &camera = game_progress.look_camera;
    camera.Clear();
    camera.position[0] = game_progress.camera_tracking.position[0];
    camera.position[1] = game_progress.camera_tracking.position[1];
    camera.position[2] = (uint16)(game_progress.camera_tracking.position[2] + 50);
    uint16 target[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        target[axis] = r_u16(object + axis * 2);
    }
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 terrain = r_u32(level);
    uint16 correction[3];
    G3Function80061078((uint8 *)correction, (const uint8 *)camera.position, (const uint8 *)target, 408, 0, terrain, 0x01d528e8, 0, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera.position[axis] = (uint16)(camera.position[axis] + correction[axis]);
    }
    uint32 owner = game_progress.camera_tracking.object_address;
    camera.initial_alignment = true;
    for (uint32 index = 0; index < 4; ++index)
    {
        camera.angles[index] = r_u16(object + 0x18 + index * 2);
    }
    camera.target_yaw = (uint16)((r_u16(owner + 0x64) + 0x800) & 0xfff);
    return camera.target_yaw;
}

static void UpdateLookInput(G3LookCamera &camera)
{
    sint32 horizontal = (sint32)game_progress.raw_controls[0].axis_x;
    sint32 vertical = (sint32)game_progress.raw_controls[0].axis_y;
    if (horizontal != 0 || vertical != 0)
    {
        uint32 speed = camera.speed;
        if ((sint32)look_speed_limit >= (sint32)speed)
            speed += look_acceleration;
        if ((sint32)speed < 0)
            speed = 0;
        camera.speed = speed < look_speed_limit ? speed : look_speed_limit;
        uint16 direction[3] = {0, 0, 0};
        if (horizontal < 0)
            direction[2] = (uint16)(look_speed_limit << 1);
        else if (horizontal > 0)
            direction[2] = (uint16)(0u - (look_speed_limit << 1));
        if (vertical < 0)
            direction[0] = (uint16)(0u - (look_pitch_limit << 1));
        else if (vertical > 0)
            direction[0] = (uint16)(look_pitch_limit << 1);
        uint32 length = G3VectorLength((const uint8 *)direction);
        if ((sint32)camera.speed < (sint32)length)
            G3VectorScaleToLength((uint8 *)camera.velocity, (uint32)(sint16)camera.speed, (const uint8 *)direction);
        uint32 player = player_lifecycle.object_address;
        camera.relative[0] = (uint16)(camera.relative[0] + camera.velocity[0]);
        camera.relative[1] = camera.velocity[1];
        camera.relative[2] = (uint16)(camera.relative[2] + camera.velocity[2]);
        if (r_u32(player + 0xf8) != 0 && (r_u32(player + 0x18) & 1) == 0 && (sint16)camera.relative[0] > 0)
            camera.relative[0] = 0;
    }
    else
    {
        if (camera.speed != 0)
        {
            camera.speed = (uint32)((sint32)camera.speed >> 1);
            uint32 magnitude = (sint32)camera.speed < 0 ? 0u - camera.speed : camera.speed;
            if ((sint32)magnitude < 2)
                camera.speed = 0;
        }
        if (camera.Turning())
        {
            uint32 squared = 0;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 delta = (sint16)camera.velocity[axis] >> 1;
                camera.velocity[axis] = (uint16)delta;
                camera.relative[axis] = (uint16)(camera.relative[axis] + delta);
                squared += (uint32)(delta * delta);
            }
            if ((sint32)squared < 4)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    camera.velocity[axis] = 0;
                }
            }
        }
    }
    uint32 player = player_lifecycle.object_address;
    camera.angles[0] = camera.relative[0];
    camera.angles[2] = (uint16)(camera.relative[2] + r_u16(player + 0x64) + 0x800);
    ClampPlayerLook(camera.relative[0], camera.relative[2]);
    BuildPlayerLookCommands(player, camera.relative[0], camera.relative[2]);
}

static uint32 UpdateLookCamera(uint32 object)
{
    FUNCTION_MARKER(0x80051A10, "SLUS_008.06");
    G3LookCamera &camera = game_progress.look_camera;
    uint16 pose[10];
    bool *completion = 0;
    if (!camera.positioned)
    {
        uint16 delta[3];
        uint32 squared = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose[axis] = r_u16(object + axis * 2);
            delta[axis] = (uint16)(camera.position[axis] - pose[axis]);
            sint32 component = (sint16)delta[axis];
            squared += (uint32)(component * component);
        }
        if ((sint32)(look_position_step * look_position_step) < (sint32)squared)
            G3VectorScaleToLength((uint8 *)delta, look_position_step, (const uint8 *)delta);
        else
            camera.positioned = true;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose[axis] = (uint16)(pose[axis] + delta[axis]);
        }
        if (!camera.initial_alignment)
            completion = &camera.initial_alignment;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose[axis] = camera.position[axis];
        }
        if (!camera.aligned)
            completion = &camera.aligned;
        else
            UpdateLookInput(camera);
    }
    if (completion != 0)
    {
        AdvanceLookAngle(camera.angles[2], camera.target_yaw, camera.velocity[2], camera.acceleration[1], look_yaw_step);
        AdvanceLookAngle(camera.angles[0], camera.target_pitch, camera.velocity[0], camera.acceleration[0], 64);
        if (!camera.Turning())
            *completion = true;
    }
    for (uint32 index = 0; index < 4; ++index)
    {
        pose[6 + index] = camera.angles[index];
    }
    return game_progress.ApplyCameraPose(object, (const uint8 *)pose);
}

static uint32 LeaveLookCamera(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8005210C, "SLUS_008.06");
    return incoming_v0;
}

uint32 HandleLookCameraEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005235C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (event)
    {
    case 0:
        InitializeLookCamera(object, frame);
        return 1;
    case 1:
        UpdateLookCamera(object);
        return 1;
    case 2:
        LeaveLookCamera(0x800523cc);
        return 1;
    case 6:
        ResetLookCamera();
        return 1;
    case 22:
        return payload == 5;
    case 24:
        return payload == 19 || payload == 6;
    case 25:
        if (game_progress.look_camera.positioned && game_progress.look_camera.aligned)
            return (uint32)(sint16)game_progress.look_camera.angles[2];
        return (uint32)(sint16)game_progress.look_camera.target_yaw;
    default:
        return 0;
    }
}

static uint32 ResetDeathCamera(void)
{
    FUNCTION_MARKER(0x8005169C, "SLUS_008.06");
    game_progress.death_camera.Clear();
    return 0x800a238c;
}

static uint32 BuildDeathCameraPose(uint8 *state)
{
    FUNCTION_MARKER(0x800516C8, "SLUS_008.06");
    G3VectorRotateXY((uint8 *)game_progress.death_camera.offset, 64);
    uint32 offset = game_progress.death_camera.offset[0];
    uint32 coordinate = game_progress.camera_tracking.position[0];
    WriteLe16(state, offset + coordinate);
    offset = game_progress.death_camera.offset[1];
    coordinate = game_progress.camera_tracking.position[1];
    WriteLe16(state + 2, offset + coordinate);
    offset = game_progress.death_camera.offset[2];
    coordinate = game_progress.camera_tracking.position[2];
    WriteLe16(state + 4, offset + coordinate);
    return G3VectorDirection(state + 0x0c, (const uint8 *)game_progress.camera_tracking.position, state);
}

static uint32 ApplyDeathCameraPose(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051748, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint8 pose[20];
    BuildDeathCameraPose(pose);
    WriteLe16(pose + 18, r_u16(frame + 0x22));
    return game_progress.ApplyCameraPose(object, pose);
}

uint32 HandleDeathCameraEvent(uint32 object, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005180C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event == 1)
    {
        ApplyDeathCameraPose(object, frame);
        return 1;
    }
    if (event == 6)
    {
        ResetDeathCamera();
        return 1;
    }
    return 0;
}

uint32 StartDeathCamera(uint32 position, uint32 target, uint16 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005177c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3Function80013C94(position, 7, frame);
    G3DeathCamera &camera = game_progress.death_camera;
    camera.offset[0] = (uint16)(r_u16(position) - game_progress.camera_tracking.position[0]);
    camera.offset[1] = (uint16)(r_u16(position + 2) - game_progress.camera_tracking.position[1]);
    uint32 difference = (uint32)r_u16(position + 4) - game_progress.camera_tracking.position[2];
    camera.target = target;
    uint32 result = difference + height;
    camera.offset[2] = (uint16)result;
    return result;
}
