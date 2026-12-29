#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

static const uint32 look_pos_step = 133;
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

uint32 PlayerLookRotations::GetLookCommands(SegmentRotation *&output)
{
    FUNCTION_MARKER(0x8004DA94, "SLUS_008.06");
    output = this->commands;
    return PlayerLookRotations::count;
}

uint32 ObjectRenderState::BuildPlayerLookCommands(uint16 pitch, uint16 yaw)
{
    FUNCTION_MARKER(0x8007DEAC, "SLUS_008.06");
    SegmentRotation *commands;
    uint32 count = game_progress.look_rots.GetLookCommands(commands);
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
        local.x = (sint16)(scaled_pitch >> 4);
        local.selector = (uint16)(10 + index);
        world.z = (sint16)(scaled_yaw >> 4);
        world.selector = (uint16)(0x100a + index);
    }
    commands[8].x = player_lifecycle.asset.rots.commands[2].x;
    commands[8].selector = 14;
    commands[9].selector = 0xffff;
    this->rot_commands.Bind(game_progress.look_rots.commands);
    player_lifecycle.asset.runtime.water.pitch_offset = (sint16)(pitch);
    player_lifecycle.asset.runtime.water.yaw_offset = (sint16)(yaw);
    return yaw;
}

uint32 PlayerLifecycle::StepPlayerLook(uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step, uint16 &new_yaw, uint16 &new_pitch) const
{
    FUNCTION_MARKER(0x8007e1c8, "SLUS_008.06");
    sint16 current_yaw = this->asset.runtime.models.look_yaw;
    StepToward(current_yaw, yaw, yaw_step);
    uint32 angle = (uint16)current_yaw & 0xfff;
    new_yaw = (uint16)(angle < 0x800 ? angle : angle - 0x1000);
    sint16 current_pitch = this->asset.runtime.water.look_pitch;
    StepToward(current_pitch, pitch, pitch_step);
    angle = (uint16)current_pitch & 0xfff;
    new_pitch = (uint16)(angle < 0x800 ? angle : angle - 0x1000);
    return angle < 0x800 ? 1 : angle - 0x1000;
}

uint32 PlayerLifecycle::UpdatePlayerLook(ObjectSlot *player, uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step)
{
    uint16 limited_yaw, limited_pitch;
    StepPlayerLook(yaw, pitch, yaw_step, pitch_step, limited_yaw, limited_pitch);
    ClampPlayerLook(limited_pitch, limited_yaw);
    this->asset.runtime.water.look_pitch = (sint16)(limited_pitch);
    this->asset.runtime.models.look_yaw = (sint16)(limited_yaw);
    return ObjectSlot::Checked(player).state.render.BuildPlayerLookCommands(limited_pitch, limited_yaw);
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
    uint32 updated_vel;
    if (mode == 0)
    {
        uint32 position = value;
        uint32 old_vel = velocity;
        uint32 delta = target - position;
        uint32 change = ((sint32)delta >> 2) - old_vel;
        acceleration = change;
        old_vel = velocity;
        updated_vel = old_vel + change;
    }
    else if (mode == 1)
    {
        uint32 position = value;
        uint32 delta = target - position;
        if (delta_limit != 0)
        {
            uint32 lower = 0 - delta_limit;
            if ((sint32)lower < (sint32)delta)
                lower = delta;
            delta = (sint32)lower < (sint32)delta_limit ? lower : delta_limit;
        }
        uint32 mag = (sint32)delta < 0 ? 0 - delta : delta;
        if ((sint32)limit >= (sint32)mag)
        {
            value = target;
            acceleration = 0;
            velocity = 0;
            return 0;
        }
        acceleration = delta;
        uint32 old_vel = velocity;
        uint32 lower = 0 - limit;
        uint32 sum = old_vel + delta;
        velocity = sum;
        if ((sint32)lower < (sint32)sum)
            lower = sum;
        updated_vel = (sint32)lower < (sint32)limit ? lower : limit;
    }
    else
        return 1;
    velocity = updated_vel;
    uint32 position = value;
    uint32 result = position + updated_vel;
    value = result;
    return result;
}

static uint32 AdvanceLookAngle(uint16 &angle, uint16 target_angle, uint16 &velocity, uint16 &acceleration, uint32 limit)
{
    FUNCTION_MARKER(0x8005222C, "SLUS_008.06");
    uint32 current = angle & 0xfff;
    uint32 target = target_angle & 0xfff;
    uint32 speed = ((sint16)velocity);
    uint32 change = ((sint16)acceleration);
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

uint32 LookCamera::Reset()
{
    FUNCTION_MARKER(0x80051864, "SLUS_008.06");
    this->Clear();
    return 0x800a23a4;
}

uint32 LookCamera::Initialize(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051890, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    LookCamera &camera = *this;
    camera.Clear();
    camera.position[0] = game_progress.camera_tracking.position[0];
    camera.position[1] = game_progress.camera_tracking.position[1];
    camera.position[2] = (uint16)(game_progress.camera_tracking.position[2] + 50);
    uint16 target[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        target[axis] = (uint16)game_progress.camera_aim.position.component[axis];
    }
    uint16 correction[3];
    col_state.QueryCameraTerrain(correction, camera.position, target, 408, 0x01d528e8, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera.position[axis] = (uint16)(camera.position[axis] + correction[axis]);
    }
    ObjectSlot *subject = game_progress.camera_tracking.subject;
    camera.initial_alignment = true;
    for (uint32 index = 0; index < 4; ++index)
    {
        camera.angles[index] = (uint16)game_progress.camera_aim.saved_angles.component[index];
    }
    camera.target_yaw = (uint16)(((uint16)ObjectSlot::Checked(subject).state.render.pose.angles.euler.z + 0x800) & 0xfff);
    return camera.target_yaw;
}

static void UpdateLookInput(LookCamera &camera)
{
    sint32 horizontal = game_progress.raw_controls[0].axis_x;
    sint32 vertical = game_progress.raw_controls[0].axis_y;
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
            direction[2] = (uint16)(0 - (look_speed_limit << 1));
        if (vertical < 0)
            direction[0] = (uint16)(0 - (look_pitch_limit << 1));
        else if (vertical > 0)
            direction[0] = (uint16)(look_pitch_limit << 1);
        uint32 length = FixedVectorLength(direction[0], direction[1], direction[2]);
        if ((sint32)camera.speed < (sint32)length)
            ScaleVectorToLength(camera.velocity, (uint32)(sint16)camera.speed, direction[0], direction[1], direction[2]);
        ObjectSlot *player = &player_lifecycle.default_slot;
        camera.relative[0] = (uint16)(camera.relative[0] + camera.velocity[0]);
        camera.relative[1] = camera.velocity[1];
        camera.relative[2] = (uint16)(camera.relative[2] + camera.velocity[2]);
        if (player->state.render.surface.Present() && (player->state.render.render_flags & 1) == 0 && (sint16)camera.relative[0] > 0)
            camera.relative[0] = 0;
    }
    else
    {
        if (camera.speed != 0)
        {
            camera.speed = ((sint32)camera.speed >> 1);
            uint32 mag = (sint32)camera.speed < 0 ? 0 - camera.speed : camera.speed;
            if ((sint32)mag < 2)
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
                squared += (delta * delta);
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
    ObjectSlot *player = &player_lifecycle.default_slot;
    camera.angles[0] = camera.relative[0];
    camera.angles[2] = (uint16)(camera.relative[2] + player->state.render.pose.angles.euler.z + 0x800);
    ClampPlayerLook(camera.relative[0], camera.relative[2]);
    player->state.render.BuildPlayerLookCommands(camera.relative[0], camera.relative[2]);
}

uint32 LookCamera::Update()
{
    FUNCTION_MARKER(0x80051A10, "SLUS_008.06");
    LookCamera &camera = *this;
    CameraPose pose;
    bool *completion = 0;
    if (!camera.positioned)
    {
        uint16 delta[3];
        uint32 squared = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.position[axis] = (uint16)game_progress.camera_aim.position.component[axis];
            delta[axis] = (uint16)(camera.position[axis] - pose.position[axis]);
            sint32 component = (sint16)delta[axis];
            squared += (uint32)(component * component);
        }
        if ((sint32)(look_pos_step * look_pos_step) < (sint32)squared)
            ScaleVectorToLength(delta, look_pos_step, delta[0], delta[1], delta[2]);
        else
            camera.positioned = true;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.position[axis] = (uint16)(pose.position[axis] + delta[axis]);
        }
        if (!camera.initial_alignment)
            completion = &camera.initial_alignment;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.position[axis] = camera.position[axis];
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
        pose.angles[index] = camera.angles[index];
    }
    return game_progress.ApplyCameraPose(pose, true);
}

uint32 LookCamera::IsReady() const
{
    FUNCTION_MARKER(0x800520cc, "SLUS_008.06");
    if (!this->positioned)
        return 0;
    if (!this->aligned)
        return 0;
    return game_progress.camera_modes.recovery_timer == 0;
}

static uint32 LeaveLookCamera(uint32 preserved_result)
{
    FUNCTION_MARKER(0x8005210C, "SLUS_008.06");
    return preserved_result;
}

uint32 LookCamera::HandleEvent(uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005235C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (event)
    {
        case 0:
            this->Initialize(frame);
            return 1;
        case 1:
            this->Update();
            return 1;
        case 2:
            LeaveLookCamera(0x800523cc);
            return 1;
        case 6:
            this->Reset();
            return 1;
        case 22:
            return payload == 5;
        case 24:
            return payload == 19 || payload == 6;
        case 25:
            if (this->positioned && this->aligned)
                return (uint32)(sint16)this->angles[2];
            return (uint32)(sint16)this->target_yaw;
        default:
            return 0;
    }
}

uint32 DeathCamera::Reset()
{
    FUNCTION_MARKER(0x8005169C, "SLUS_008.06");
    this->Clear();
    return 0x800a238c;
}

uint32 DeathCamera::BuildPose(CameraPose &pose)
{
    FUNCTION_MARKER(0x800516C8, "SLUS_008.06");
    RotateVectorXY(this->offset, 64);
    uint32 component = this->offset[0];
    uint32 coord = game_progress.camera_tracking.position[0];
    pose.position[0] = (uint16)(component + coord);
    component = this->offset[1];
    coord = game_progress.camera_tracking.position[1];
    pose.position[1] = (uint16)(component + coord);
    component = this->offset[2];
    coord = game_progress.camera_tracking.position[2];
    pose.position[2] = (uint16)(component + coord);
    const uint16 *focus = game_progress.camera_tracking.position;
    return ComputeDirectionAngles(pose.angles, (sint16)pose.position[0] - (sint16)focus[0], (sint16)pose.position[1] - (sint16)focus[1], (sint16)pose.position[2] - (sint16)focus[2]);
}

uint32 DeathCamera::ApplyPose()
{
    FUNCTION_MARKER(0x80051748, "SLUS_008.06");
    CameraPose pose;
    this->BuildPose(pose);
    return game_progress.ApplyCameraPose(pose);
}

uint32 DeathCamera::Start(uint32 target_val, uint16 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005177c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.camera_modes.Select(7, frame);
    DeathCamera &camera = *this;
    camera.offset[0] = (uint16)((uint16)game_progress.camera_aim.position.xyz.x - game_progress.camera_tracking.position[0]);
    camera.offset[1] = (uint16)((uint16)game_progress.camera_aim.position.xyz.y - game_progress.camera_tracking.position[1]);
    uint32 difference = (uint32)(uint16)game_progress.camera_aim.position.xyz.z - game_progress.camera_tracking.position[2];
    camera.target = target_val;
    uint32 result = difference + height;
    camera.offset[2] = (uint16)result;
    return result;
}

uint32 DeathCamera::HandleEvent(uint32 event)
{
    FUNCTION_MARKER(0x8005180C, "SLUS_008.06");
    if (event == 1)
    {
        this->ApplyPose();
        return 1;
    }
    if (event == 6)
    {
        this->Reset();
        return 1;
    }
    return 0;
}
