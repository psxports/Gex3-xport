#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 MissileState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_80");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 0;
    uint32 data = event_slot->state.render.private_data;
    if (data == 0 || MissileSettings::FromLevel(data).signature != 0x12b9b0a1)
    {
        const char *diagnostic = data == 0 ? "Error - missile script tune data missing\n" : "Error - missile script tune data in wrong format.\n";
        TextFormatOperands operands = {game ? LevelBindings::root : 0, message, event_data.value};
        PrintDiagnostic(diagnostic, operands);
        return 0;
    }
    switch (message)
    {
        case 1:
            event_slot->state.behavior.missile.Initialize();
            return 1;
        case 2:
            event_slot->state.behavior.missile.Update(*event_slot, frame);
            return 1;
        case 3:
            event_slot->HandleMissileCollision(frame);
            return 1;
        case 4:
            return 1;
        default:
            return 0;
    }
}

void ObjectPose::SetMissileOrientation(uint32 heading, uint32 pitch)
{
    FUNCTION_MARKER(0x000000d8, "G3L_80");
    sint16 rotation[4];
    MATRIX matrix;
    rotation[0] = (sint16)((uint16)pitch);
    rotation[1] = (sint16)(0);
    rotation[2] = (sint16)((uint16)(heading + 0x400));
    rotation[3] = (sint16)(0);
    EulerAnglesToMatrix(rotation, matrix);
    MatrixToEulerAngles(matrix, rotation, 0x14);
    this->angles.euler.x = rotation[2];
    this->angles.euler.y = rotation[1];
    this->angles.euler.z = rotation[0];
}

void MissileState::Initialize()
{
    FUNCTION_MARKER(0x00000158, "G3L_80");
    this->initialized = 0;
    this->trail_timer = 0;
}

void MissileState::CalculateTrajectory(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000168, "G3L_80");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 px = (uint32)player->state.render.pose.pos.xyz.x;
    const MissileSettings &settings = MissileSettings::FromLevel(actor.private_data);
    uint32 dx = px - x;
    uint32 py = (uint32)player->state.render.pose.pos.xyz.y;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 dy = py - y;
    uint32 heading = AngleFromXY(dy, dx);
    this->heading = (sint16)heading;
    actor.pose.angles.euler.z = (sint16)(heading + 0x400);
    uint32 sine = FixedSine(settings.angle);
    uint32 cosine = FixedCosine(settings.angle);
    uint32 speed = settings.speed;
    uint32 numerator = speed * sine;
    uint32 vertical = cosine == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / (sint32)cosine);
    this->vel_z = vertical << 16;
    uint32 length = RoundedPlanarLength(dx, dy);
    speed = settings.speed;
    uint32 duration = speed == 0 ? ((sint32)length < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)length / (sint32)speed);
    player = &player_lifecycle.default_slot;
    this->duration = duration;
    uint32 pz = (uint32)player->state.render.pose.pos.xyz.z;
    uint32 z = (uint32)actor.pose.pos.xyz.z;
    vertical = this->vel_z;
    uint32 height = (pz - z) << 8;
    if ((sint32)vertical < 0)
        vertical += 0xff;
    uint32 displacement = (uint32)((sint32)vertical >> 8) * duration;
    numerator = (height - displacement) << 9;
    uint32 acceleration = duration == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / (sint32)duration);
    acceleration = duration == 0 ? ((sint32)acceleration < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)acceleration / (sint32)duration);
    this->acceleration = acceleration;
}

void ObjectSlot::ExplodeMissile(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002ac, "G3L_80");
    uint32 frame = guest_stack - 0x18;
    const MissileSettings &settings = MissileSettings::FromLevel(this->state.render.private_data);
    uint32 resource = level_res.FindByName(settings.explosion_name);
    if (resource != 0)
        ObjectPool::SpawnResourceObject(this, resource, frame);
    this->StartDestruction(0, 0, frame);
}

void MissileState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002f8, "G3L_80");
    uint32 frame = guest_stack - 0x28;
    uint32 initialized = this->initialized;
    ObjectRenderState &actor = slot.state.render;
    const MissileSettings &settings = MissileSettings::FromLevel(actor.private_data);
    if (initialized == 0)
    {
        CalculateTrajectory(actor);
        this->initialized = 1;
    }
    uint16 step[2] = {(uint16)settings.speed, 0};
    uint32 heading = (uint32)this->heading;
    RotateVectorXY(step, heading);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 dx = step[0];
    actor.pose.pos.xyz.x = (sint16)(x + dx);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 dy = step[1];
    actor.pose.pos.xyz.y = (sint16)(y + dy);
    uint32 velocity = this->vel_z;
    uint32 acceleration = this->acceleration;
    velocity += acceleration;
    this->vel_z = velocity;
    if ((sint32)velocity < 0)
        velocity += 0xffff;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 vertical_step = (uint32)((sint32)velocity >> 16);
    actor.pose.pos.xyz.z = (sint16)(z + vertical_step);
    uint32 speed = settings.speed;
    uint32 angle = AngleFromXY(vertical_step, speed);
    uint32 pitch = (uint32)((sint32)(0 - (angle << 16)) >> 16);
    heading = (uint32)this->heading;
    actor.pose.SetMissileOrientation(heading, pitch);
    uint32 trail = this->trail_timer + 1;
    this->trail_timer = trail;
    sint32 interval = settings.trail_interval;
    if ((sint32)trail >= interval)
    {
        this->trail_timer = 0;
        uint32 resource = level_res.FindByName(settings.trail_name);
        if (resource != 0)
            ObjectPool::SpawnResourceObject(&slot, resource, frame);
    }
    uint32 elapsed = this->elapsed;
    sint32 duration = (sint32)this->duration;
    ++elapsed;
    this->elapsed = elapsed;
    if (duration < (sint32)elapsed)
        slot.ExplodeMissile(frame);
}

void ObjectSlot::HandleMissileCollision(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000464, "G3L_80");
    uint32 frame = guest_stack - 0x18;
    this->ExplodeMissile(frame);
}
