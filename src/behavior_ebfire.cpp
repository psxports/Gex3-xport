#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 FireEmitterState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_12");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).EbfireInitialize(frame);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot::Checked(event_slot).EbfireUpdate(frame);
        return 1;
    }
    return 0;
}

void ObjectSlot::EbfireInitialize(uint32)
{
    FUNCTION_MARKER(0x0000005c, "G3L_12");
    ObjectRenderState &actor = this->state.render;
    uint32 data = actor.custom_data;
    FireEmitterState &actor_state = this->state.behavior.fire_emitter;
    if (data == 0)
    {
        uint32 resource = actor.resource;
        data = level_res.Resource(resource)->custom_data;
    }
    actor_state.burst_res = level_res.FindByName((const uint8 *)"anibrst_");
    actor_state.side = 0;
    if (data != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = data - file.address;

        struct FireEmitterSettings
        {
            uint32 radius;
            uint32 offset;
            uint32 speed;
            uint32 spin;
        } settings;

        if (!file.data || offset > file.bytes || file.bytes - offset < sizeof(settings))
            abort();
        memcpy(&settings, file.data + offset, sizeof(settings));
        actor_state.radius_squared = settings.radius * settings.radius;
        actor_state.offset = settings.offset;
        actor_state.speed = settings.speed;
        actor_state.spin = settings.spin;
    }
    else
    {
        actor_state.radius_squared = 2500 * 2500;
        actor_state.offset = 500;
        actor_state.speed = 55;
        actor_state.spin = 32;
    }
}

void ObjectSlot::EbfireUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000012c, "G3L_12");
    uint32 frame = guest_stack - 0x20;
    FireEmitterState &actor_state = this->state.behavior.fire_emitter;
    if (actor_state.spin != 0)
        this->EbfireRotate();
    uint32 distance = this->EbfireDistance();
    uint32 radius_squared = actor_state.radius_squared;
    if ((sint32)distance < (sint32)radius_squared)
        this->EbfireSpawn(frame);
}

uint32 ObjectSlot::EbfireDistance()
{
    FUNCTION_MARKER(0x00000194, "G3L_12");
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 px = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 dx = x - px;
    uint32 xx = dx * dx;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 py = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    uint32 dy = y - py;
    uint32 yy = dy * dy;
    uint32 pz = (uint32)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    uint32 z = (uint32)actor.pose.pos.xyz.z;
    uint32 dz = z - pz;
    return xx + yy + dz * dz;
}

void ObjectSlot::EbfireRotate()
{
    FUNCTION_MARKER(0x000001f0, "G3L_12");
    ObjectRenderState &actor = this->state.render;
    FireEmitterState &actor_state = this->state.behavior.fire_emitter;
    if (actor_state.spin == 0)
        return;
    MATRIX local_matrix;
    SetIdentityRotation(local_matrix);
    MATRIX spin_matrix;
    SetIdentityRotation(spin_matrix);
    RotateMatrixRowsZ(actor_state.spin, spin_matrix);
    RotateMatrixRowsZ((uint32)actor.pose.angles.euler.z, local_matrix);
    RotateMatrixRowsY((uint32)actor.pose.angles.euler.y, local_matrix);
    RotateMatrixRowsX((uint32)actor.pose.angles.euler.x, local_matrix);
    SetMatrixScaleFlag(local_matrix, 0);
    SetMatrixScaleFlag(spin_matrix, 0);
    MulMatrix2(&local_matrix, &spin_matrix);
    sint16 angles[4];
    MatrixToEulerAngles(spin_matrix, angles, 0x15);
    actor.pose.angles.euler.x = angles[0];
    actor.pose.angles.euler.y = angles[1];
    actor.pose.angles.euler.z = angles[2];
}

void ObjectSlot::EbfireSpawn(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002b8, "G3L_12");
    uint32 frame = guest_stack - 0x30;
    FireEmitterState &actor_state = this->state.behavior.fire_emitter;
    uint32 previous = actor_state.side;
    uint32 offset = actor_state.offset;
    uint32 side = previous == 0 ? 1 : 0;
    actor_state.side = side;
    if (side == 0)
        offset = 0 - offset;
    uint32 speed = actor_state.speed;
    if (side == 0)
        speed = 0 - speed;
    SVECTOR position = {0, (sint16)offset, 100, 0};
    this->EbfireVector(position);
    SVECTOR velocity = {0, (sint16)speed, 0, 0};
    this->EbfireVector(velocity);
    uint32 resource = actor_state.burst_res;
    if (resource == 0)
        return;
    ObjectSlot *child = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (child == 0)
        return;
    ObjectRenderState &shot = child->state.render;
    shot.SetUnitScale();
    shot.placement = 0;
    shot.pose.pos.xyz.x = (sint16)((uint16)shot.pose.pos.xyz.x + (uint16)position.vx);
    shot.pose.pos.xyz.y = (sint16)((uint16)shot.pose.pos.xyz.y + (uint16)position.vy);
    shot.pose.pos.xyz.z = (sint16)((uint16)shot.pose.pos.xyz.z + (uint16)position.vz);
    AnimatedBombState &bomb = child->state.behavior.masked.bomb;
    bomb.velocity[0] = (uint32)velocity.vx;
    bomb.velocity[1] = (uint32)velocity.vy;
    bomb.velocity[2] = (uint32)velocity.vz;
}

void ObjectSlot::EbfireVector(SVECTOR &vector)
{
    FUNCTION_MARKER(0x000003d0, "G3L_12");
    MATRIX local_matrix;
    SVECTOR output_vector;
    SetMatrixScaleFlag(local_matrix, 0);
    const sint16 *src_angles = this->state.render.pose.angles.component;
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], local_matrix);
    ApplyMatrixSV(&local_matrix, &vector, &output_vector);
    vector.vx = output_vector.vx;
    vector.vy = output_vector.vy;
    vector.vz = output_vector.vz;
}
