#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"

uint32 CannonBallState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_69");
    uint32 frame = guest_stack - 0x18;
    if (message == 4 || message == 7)
    {
        ObjectSlot::Checked(event_slot).CannonBallStop();
        return 1;
    }
    if (message - 1 >= 3 && message != 2008 && message != 2032 && message != 2009 && message != 2016 && message != 2022 && message != 2025)
        return 0;
    CannonBallState &ball = ObjectSlot::Checked(event_slot).state.behavior.cannon_ball;
    switch (message)
    {
        case 1:
            ball.Initialize(event_slot, game, frame);
            return 1;
        case 2:
            ball.Update(event_slot);
            return 1;
        case 3:
            ball.Collide(event_slot, game, frame);
            return 1;
        case 2008:
            ball.SetSpin(event_data.value);
            return 1;
        case 2032:
            ball.SetAxis(event_data.value);
            return 1;
        case 2009:
            if (!event_data.projectile)
                abort();
            ball.SetVelocity(*event_data.projectile);
            return 1;
        case 2016:
            if (!event_data.projectile)
                abort();
            ball.SetAcceleration(*event_data.projectile);
            return 1;
        case 2022:
            if (!event_data.polar)
                abort();
            ball.SetPolarVelocity(event_slot, *event_data.polar);
            return 1;
        case 2025:
            if (!event_data.launch)
                abort();
            ball.SetCylindricalVelocity(event_slot, *event_data.launch);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::CannonBallStop()
{
    FUNCTION_MARKER(0x00000168, "G3L_69");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    if ((level_res.Resource(resource)->event_flags & 0x1000) != 0)
    {
        uint32 flags = actor.event_flags;
        if ((flags & 0x2000) != 0)
        {
            uint32 handle = actor.sounds.timed_handle;
            actor.event_flags = flags & 0xffffdfff;
            audio_state.StopEffect(handle);
            actor.sounds.timed_handle = 0;
        }
    }
}

void CannonBallState::Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000001cc, "G3L_69");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    this->angles.xyz.x = actor.pose.angles.euler.x;
    this->angles.xyz.y = actor.pose.angles.euler.y;
    this->angles.xyz.z = actor.pose.angles.euler.z;
    uint32 angle = (uint32)(actor.pose.angles.euler.z - 0x400);
    uint32 cosine = FixedCosine(angle);
    ProjectileVector initial;
    initial.vx = (sint16)(cosine >> 6);
    angle = (uint32)(actor.pose.angles.euler.z - 0x400);
    uint32 sine = FixedSine(angle);
    initial.vy = (sint16)(sine >> 6);
    initial.vz = 0;
    this->velocity = initial;
    ObjectSlot *owner = actor.parent;
    if (owner != 0)
    {
        ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(owner, game, 2006, object, frame);
    }
    uint32 resource = actor.resource;
    uint32 name = level_res.Resource(resource)->custom_data;
    uint32 effect = 0;
    static const uint8 empty_prefix[4] = {0};
    if (name != 0 && memcmp(level_res.Name(name), empty_prefix, sizeof(empty_prefix)) != 0)
        effect = level_res.FindByOptionalName(name);
    this->effect_res = effect;
    this->spin = 0;
    this->spin_axis = 2;
}

void CannonBallState::Update(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000002e4, "G3L_69");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + (uint16)this->velocity.vx);
    actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y + (uint16)this->velocity.vy);
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + (uint16)this->velocity.vz);
    uint32 x = (uint16)this->velocity.vx;
    uint32 ax = (uint16)this->acceleration.vx;
    uint32 ay = (uint16)this->acceleration.vy;
    uint32 az = (uint16)this->acceleration.vz;
    this->velocity.vx = (sint16)(x + ax);
    uint32 y = (uint16)this->velocity.vy;
    uint32 z = (uint16)this->velocity.vz;
    this->velocity.vy = (sint16)(y + ay);
    sint32 turn_rate = this->spin;
    uint32 raw_spin = (uint16)this->spin;
    this->velocity.vz = (sint16)(z + az);
    if (turn_rate != 0)
    {
        uint32 axis = (uint32)this->spin_axis;
        this->angles.component[axis] = (sint16)((uint16)this->angles.component[axis] + raw_spin);
        MATRIX local_matrix;
        SetIdentityRotation(local_matrix);
        RotateMatrixRowsX((uint32)this->angles.xyz.x, local_matrix);
        RotateMatrixRowsY((uint32)this->angles.xyz.y, local_matrix);
        RotateMatrixRowsZ((uint32)this->angles.xyz.z, local_matrix);
        sint16 orientation[4];
        MatrixToEulerAngles(local_matrix, orientation, 0x15);
        actor.pose.angles.euler.x = orientation[0];
        actor.pose.angles.euler.y = orientation[1];
        actor.pose.angles.euler.z = orientation[2];
    }
}

void CannonBallState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000404, "G3L_69");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = 0;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    sint32 kind = (sint32)event_packet.other_kind;
    if (kind == 1 || kind == 5)
    {
        uint32 primitive = event_packet.other_prim;
        flags = kind == 1 ? (uint16)level_res.ContactSphere(primitive).flags : level_res.CollisionBoxes(primitive, 1)->flags;
        kind = (sint32)event_packet.other_kind;
    }
    if (kind != 3)
    {
        uint32 type = classes.other;
        if (type - 6 < 4 || (flags & 0x2000) == 0)
            return;
    }
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (other.Matches(player))
        player_lifecycle.ReceiveHit(event_slot, game, frame);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot *owner = actor.parent;
    if (owner != 0 && event_packet.other.Matches(owner))
        return;
    uint32 resource = this->effect_res;
    if (resource != 0)
    {
        uint32 desc = level_res.Resource(resource)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(desc).FirstTextureTrack();
        uint32 tex_frame_count = track.frames;
        uint32 frame_duration = track.duration;
        uint32 track_duration = tex_frame_count * frame_duration;
        uint32 count = (uint32)(sint32)(sint16)track_duration;
        game_progress.effect_pool.SpawnPair(actor.pose.pos.component, desc, count);
    }
    ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}

void CannonBallState::SetSpin(uint32 value)
{
    FUNCTION_MARKER(0x00000554, "G3L_69");
    this->spin = (sint16)value;
}

void CannonBallState::SetAxis(uint32 value)
{
    FUNCTION_MARKER(0x0000055c, "G3L_69");
    if ((sint32)value < 0)
        value = 0;
    if ((sint32)value >= 3)
        value = 2;
    this->spin_axis = (sint16)value;
}

void CannonBallState::SetVelocity(const ProjectileVector &vector)
{
    FUNCTION_MARKER(0x00000580, "G3L_69");
    this->velocity = vector;
}

void CannonBallState::SetAcceleration(const ProjectileVector &vector)
{
    FUNCTION_MARKER(0x000005a8, "G3L_69");
    this->acceleration = vector;
}

void CannonBallState::SetPolarVelocity(ObjectSlot *event_slot, const PolarVelocity &parameters)
{
    FUNCTION_MARKER(0x000005d0, "G3L_69");
    uint32 yaw = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z;
    uint32 pitch = (uint32)parameters.pitch;
    uint32 angle = yaw - 0x400;
    uint32 cosine = FixedCosine(pitch);
    uint32 mag = (uint32)parameters.mag;
    uint32 product = mag * cosine;
    angle = (uint32)(sint32)(sint16)angle;
    uint32 radial = (uint32)((sint32)product >> 12);
    cosine = FixedCosine(angle);
    product = radial * cosine;
    this->velocity.vx = (sint16)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    product = radial * sine;
    this->velocity.vy = (sint16)((sint32)product >> 12);
    pitch = (uint32)parameters.pitch;
    sine = FixedSine(pitch);
    mag = (uint32)parameters.mag;
    product = mag * sine;
    this->velocity.vz = (sint16)((sint32)product >> 12);
}

void CannonBallState::SetCylindricalVelocity(ObjectSlot *event_slot, const LaunchVelocity &launch)
{
    FUNCTION_MARKER(0x00000690, "G3L_69");
    uint32 yaw = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z;
    uint32 mag = (uint32)(sint16)launch.horizontal;
    uint32 angle = (uint32)(sint32)(sint16)(yaw - 0x400);
    uint32 cosine = FixedCosine(angle);
    uint32 product = mag * cosine;
    this->velocity.vx = (sint16)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    product = mag * sine;
    this->velocity.vy = (sint16)((sint32)product >> 12);
    this->velocity.vz = (sint16)launch.vertical;
}
