#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 WakballState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_46");
    uint32 frame = guest_stack - 0x18;
    if (message - 1 >= 3)
        return 0;
    WakballState &ball = ObjectSlot::Checked(event_slot).state.behavior.wakball;
    switch (message)
    {
        case 1:
            ball.Initialize(event_slot, game, frame);
            return 1;
        case 2:
            ball.Update(event_slot, frame);
            return 1;
        case 3:
            ball.Collide(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void WakballState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000000a0, "G3L_46");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x1e)
        {
            this->lifetime = command.parameters[0];
        }
        else if (kind == 0x15)
        {
            this->return_speed = command.parameters[0];
        }
        else if (kind == 0x95)
        {
            this->return_vertical = command.parameters[0];
        }
        else if (kind == 0x52)
        {
            uint32 name = command.payload;
            uint32 resource = level_res.FindByCommandName(name);
            this->effect_res = resource;
        }
    }
}

void WakballState::Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000188, "G3L_46");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    uint32 frame = guest_stack - 0x20;
    this->lifetime = 30;
    this->return_vertical = 10;
    this->return_speed = 80;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->Configure(commands);
    this->velocity.vy = 0;
    this->velocity.vx = 0;
    this->velocity.vz = 25;
    ObjectSlot *owner = actor.parent;
    if (owner != 0)
    {
        ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(owner, game, 2006, object, frame);
    }
    uint32 angle_x = (uint16)actor.pose.angles.euler.x;
    this->mode = 0;
    this->angles.xyz.x = (sint16)angle_x;
    this->angles.xyz.y = actor.pose.angles.euler.y;
    uint32 angle_z = (uint16)actor.pose.angles.euler.z;
    this->spin = 0;
    this->spin_axis = 2;
    this->deflection_factor = 0;
    this->deflection_limit = 0;
    this->angles.xyz.z = (sint16)angle_z;
}

void WakballState::Launch(ObjectSlot *event_slot, const WakballLaunch &launch)
{
    FUNCTION_MARKER(0x00000258, "G3L_46");
    uint32 angle = (uint32)(sint32)(sint16)((uint16)ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z - 0x400);
    uint32 cosine = FixedCosine(angle);
    uint32 speed = (uint32)launch.horizontal;
    uint32 product = speed * cosine;
    this->velocity.vx = (sint16)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    speed = (uint32)launch.horizontal;
    product = speed * sine;
    this->velocity.vy = (sint16)((sint32)product >> 12);
    this->velocity.vz = launch.vertical;
    this->gravity = launch.gravity;
    this->spin = launch.spin;
    this->spin_axis = launch.spin_axis;
    this->return_speed = launch.horizontal;
    this->deflection_limit = launch.deflection_limit;
    this->deflection_factor = launch.deflection_factor;
}

void WakballState::Destroy(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000334, "G3L_46");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = this->effect_res;
    if (resource != 0)
    {
        uint32 effect = level_res.Resource(resource)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(effect).FirstTextureTrack();
        uint32 width = track.frames;
        uint32 height = track.duration;
        uint32 count = (uint32)(sint32)(sint16)(width * height);
        game_progress.effect_pool.SpawnPair(ObjectSlot::Checked(event_slot).state.render.pose.pos.component, effect, count);
    }
    ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}

void WakballState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003b4, "G3L_46");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x70;
    sint32 cur_mode = this->mode;
    if (cur_mode == 0 || cur_mode == 2)
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 dx = (uint16)this->velocity.vx;
        actor.pose.pos.xyz.x = (sint16)(x + dx);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 dy = (uint16)this->velocity.vy;
        actor.pose.pos.xyz.y = (sint16)(y + dy);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 dz = (uint16)this->velocity.vz;
        actor.pose.pos.xyz.z = (sint16)(z + dz);
        dz = (uint16)this->velocity.vz;
        uint32 acceleration_z = (uint16)this->gravity;
        this->velocity.vz = (sint16)(dz + acceleration_z);
        sint32 turn = this->spin;
        uint32 turn_bits = (uint16)this->spin;
        if (turn == 0)
            return;
        uint32 axis = (uint32)this->spin_axis;
        if (axis >= 3)
            abort();
        uint32 angle = (uint16)this->angles.component[axis];
        this->angles.component[axis] = (sint16)(angle + turn_bits);
        MATRIX matrix;
        SetIdentityRotation(matrix);
        RotateMatrixRowsX((uint32)this->angles.xyz.x, matrix);
        RotateMatrixRowsY((uint32)this->angles.xyz.y, matrix);
        RotateMatrixRowsZ((uint32)this->angles.xyz.z, matrix);
        sint16 output[4];
        MatrixToEulerAngles(matrix, output, 0x15);
        actor.pose.angles.euler.x = output[0];
        actor.pose.angles.euler.y = output[1];
        actor.pose.angles.euler.z = output[2];
    }
    else if (cur_mode == 1)
    {
        uint32 remaining = (uint16)this->timer - 1;
        this->timer = (sint16)remaining;
        if ((sint16)remaining <= 0)
            this->Destroy(event_slot, frame);
    }
    else if (cur_mode == 3)
        this->Destroy(event_slot, frame);
}

void WakballState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000610, "G3L_46");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x48;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (other.Matches(player))
    {
        uint32 recipient_class = classes.recipient;
        if (recipient_class - 6 < 4)
        {
            uint32 other_class = classes.other;
            if ((other_class == 9 || other_class - 3 < 3) && this->mode != 1)
            {
                player_lifecycle.ReceiveHit(event_slot, game, frame);
                this->mode = 3;
                return;
            }
        }
        uint32 other_class = classes.other;
        if (other_class - 6 >= 4)
            return;
        recipient_class = classes.recipient;
        if (recipient_class != 9 && recipient_class - 3 >= 3)
            return;
        sint32 cur_mode = this->mode;
        if (cur_mode < 0 || cur_mode >= 2)
            return;
        ObjectSlot *owner = actor.parent;
        this->mode = 2;
        uint32 angle;
        LaunchVelocity launch;
        if (owner != 0)
        {
            uint32 speed = (uint32)this->return_speed;
            uint32 acceleration_z = (uint32)this->gravity;
            const ObjectPose &parent_pose = ObjectSlot::Checked(owner).state.render.pose;
            if (launch.Calculate(actor.pose.pos.component, parent_pose.pos.component, speed, acceleration_z, 0, 32000) == 0)
            {
                this->mode = 2;
                return;
            }
            uint32 x = (uint32)actor.pose.pos.xyz.x;
            player = &player_lifecycle.default_slot;
            uint32 y = (uint32)actor.pose.pos.xyz.y;
            uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
            uint32 player_x = (uint32)player->state.render.pose.pos.xyz.x;
            uint32 heading = AngleFromXY(y - player_y, x - player_x);
            sint32 outgoing = (sint16)heading;
            uint32 owner_y = (uint32)parent_pose.pos.xyz.y;
            y = (uint32)actor.pose.pos.xyz.y;
            uint32 owner_x = (uint32)parent_pose.pos.xyz.x;
            x = (uint32)actor.pose.pos.xyz.x;
            heading = AngleFromXY(owner_y - y, owner_x - x);
            sint32 target_angle = (sint16)heading;
            sint32 difference = outgoing - target_angle;
            sint32 limit = this->deflection_limit;
            sint32 mag = difference < 0 ? -difference : difference;
            if (mag < limit)
            {
                uint32 factor = (uint32)this->deflection_factor;
                sint32 product = (sint32)((uint32)difference * factor);
                difference = product / limit;
            }
            angle = (uint32)difference + (uint32)target_angle;
        }
        else
        {
            uint32 speed = (uint16)this->return_speed;
            uint32 vertical = (uint16)this->return_vertical;
            launch.horizontal = (uint16)speed;
            launch.vertical = (uint16)vertical;
            uint32 x = (uint32)actor.pose.pos.xyz.x;
            player = &player_lifecycle.default_slot;
            uint32 y = (uint32)actor.pose.pos.xyz.y;
            uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
            uint32 player_x = (uint32)player->state.render.pose.pos.xyz.x;
            uint32 heading = AngleFromXY(y - player_y, x - player_x);
            angle = (uint32)(sint32)(sint16)heading;
        }
        uint32 cosine = FixedCosine(angle);
        uint32 speed = (uint32)(sint16)launch.horizontal;
        uint32 product = speed * cosine;
        this->velocity.vx = (sint16)((sint32)product >> 12);
        uint32 sine = FixedSine(angle);
        speed = (uint32)(sint16)launch.horizontal;
        product = speed * sine;
        uint32 vertical = launch.vertical;
        this->velocity.vz = (sint16)vertical;
        this->velocity.vy = (sint16)((sint32)product >> 12);
        return;
    }
    ObjectSlot *owner = actor.parent;
    if (other.Matches(owner))
    {
        if (this->mode == 2)
            this->mode = 3;
        return;
    }
    uint32 other_class = classes.other;
    if (other_class - 6 < 4)
    {
        uint32 recipient_class = classes.recipient;
        if (recipient_class == 9 || recipient_class - 3 < 3)
        {
            this->mode = 3;
            return;
        }
    }
    if (event_packet.RequiresSeparation(ContactPacket::CheckMaterial))
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 dx = (uint32)(uint16)event_packet.delta.vx;
        actor.pose.pos.xyz.x = (sint16)(x + dx);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 dy = (uint32)(uint16)event_packet.delta.vy;
        actor.pose.pos.xyz.y = (sint16)(y + dy);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 dz = (uint32)(uint16)event_packet.delta.vz;
        actor.pose.pos.xyz.z = (sint16)(z + dz);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
    }
    sint32 cur_mode = this->mode;
    if (cur_mode == 1)
        return;
    if (cur_mode == 0)
    {
        sint16 normal[3];
        if (event_packet.ResolveNormal(normal) != 0 && normal[2] >= 0xe67)
        {
            this->mode = 1;
            this->timer = this->lifetime;
        }
        else
            this->mode = 3;
    }
    else if (cur_mode == 2)
        this->mode = 3;
}
