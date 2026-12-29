#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

void PongballThrow::Configure(const LevelCommandCursor &command)
{
    uint16 kind = command.kind;
    uint16 size = command.size;
    switch (kind)
    {
        case 0x31:
        case 0x55:
        {
            if (size < 2)
                abort();
            sint32 scaled = (sint32)((uint32)command.parameters[0] << 12);
            sint16 angle = (sint16)(scaled / 3600);
            if (kind == 0x31)
                turn_step = angle;
            else
                spin = angle;
            break;
        }
        case 0x5a:
            if (size < sizeof(offset.component))
                abort();
            command.parameters.CopyVector(offset.component);
            break;
        case 0x5b:
        case 0x5c:
        case 0x9d:
        case 0x5e:
            if (size < 2)
                abort();
            if (kind == 0x5b)
                fire_frame = command.parameters[0];
            if (kind == 0x5c)
                bone = command.parameters[0];
            if (kind == 0x9d)
                speed = command.parameters[0];
            if (kind == 0x5e)
                delay = command.parameters[0];
            break;
    }
}

uint32 PongballState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_43");
    uint32 frame = guest_stack - 0x18;
    if (message - 1 >= 3)
        return 0;
    PongballState &ball = ObjectSlot::Checked(event_slot).state.behavior.pongball;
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

void PongballState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000000a0, "G3L_43");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x15)
        {
            this->return_speed = command.parameters[0];
        }
        else if (kind == 0x52)
        {
            uint32 name = command.payload;
            uint32 resource = level_res.FindByCommandName(name);
            this->effect_res = resource;
        }
    }
}

void PongballState::Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000013c, "G3L_43");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    uint32 frame = guest_stack - 0x20;
    this->return_speed = 0;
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
    this->mode = 0;
}

void PongballState::Launch(ObjectSlot *event_slot, const PongballLaunch &launch)
{
    FUNCTION_MARKER(0x000001c8, "G3L_43");
    uint32 angle = (uint32)((sint32)(((uint16)ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z - 0x400) << 16) >> 16);
    uint32 cosine = FixedCosine(angle);
    uint32 speed = (uint32)launch.speed;
    uint32 product = speed * cosine;
    this->velocity.vx = (sint16)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    speed = (uint32)launch.speed;
    product = speed * sine;
    sint32 configured_speed = this->return_speed;
    this->velocity.vy = (sint16)((sint32)product >> 12);
    this->velocity.vz = launch.vertical;
    if (configured_speed == 0)
        this->return_speed = launch.speed;
    this->spin = launch.spin;
    this->height_offset = launch.height_offset;
}

void PongballState::Destroy(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000284, "G3L_43");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = this->effect_res;
    if (resource != 0)
    {
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(model).FirstTextureTrack();
        uint32 tex_frame_count = track.frames;
        uint32 frame_duration = track.duration;
        uint32 track_duration = tex_frame_count * frame_duration;
        uint32 count = (uint32)((sint32)(track_duration << 16) >> 16);
        game_progress.effect_pool.SpawnPair(ObjectSlot::Checked(event_slot).state.render.pose.pos.component, model, count);
    }
    ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}

void PongballState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000304, "G3L_43");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x18;
    sint32 cur_mode = this->mode;
    if (cur_mode == 0 || cur_mode == 1)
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
        uint32 yaw = (uint16)actor.pose.angles.euler.z;
        uint32 turn = (uint16)this->spin;
        actor.pose.angles.euler.z = (sint16)(yaw + turn);
    }
    else if (cur_mode == 2)
        this->Destroy(event_slot, frame);
}

void PongballState::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003a4, "G3L_43");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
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
            if ((other_class == 9 || other_class - 3 < 3) && this->mode == 0)
            {
                player_lifecycle.ForceHit(event_slot, game, frame);
                this->mode = 2;
                return;
            }
        }
        uint32 other_class = classes.other;
        if (other_class - 6 >= 4)
            return;
        recipient_class = classes.recipient;
        if (recipient_class != 9 && recipient_class - 3 >= 3)
            return;
        if (this->mode != 0)
            return;
        ObjectSlot *owner = actor.parent;
        this->mode = 1;
        if (owner == 0)
            return;
        uint32 owner_y = (uint32)ObjectSlot::Checked(owner).state.render.pose.pos.xyz.y;
        uint32 y = (uint32)actor.pose.pos.xyz.y;
        uint32 owner_x = (uint32)ObjectSlot::Checked(owner).state.render.pose.pos.xyz.x;
        uint32 dy = owner_y - y;
        uint32 x = (uint32)actor.pose.pos.xyz.x;
        uint32 dx = owner_x - x;
        uint32 heading = AngleFromXY(dy, dx);
        uint32 angle = (uint32)((sint32)(heading << 16) >> 16);
        uint32 cosine = FixedCosine(angle);
        uint32 speed = (uint32)this->return_speed;
        uint32 product = speed * cosine;
        this->velocity.vx = (sint16)((sint32)product >> 12);
        uint32 sine = FixedSine(angle);
        uint32 xx = dx * dx;
        uint32 yy = dy * dy;
        speed = (uint32)this->return_speed;
        product = speed * sine;
        this->velocity.vy = (sint16)((sint32)product >> 12);
        uint32 distance = FixedSquareRoot(xx + yy, 0);
        if (distance == 0)
        {
            this->velocity.vz = 0;
            return;
        }
        owner = actor.parent;
        uint32 offset_z = (uint32)this->height_offset;
        uint32 owner_z = (uint32)ObjectSlot::Checked(owner).state.render.pose.pos.xyz.z;
        uint32 height = owner_z + offset_z;
        uint32 z = (uint32)actor.pose.pos.xyz.z;
        speed = (uint32)this->return_speed;
        product = speed * (height - z);
        uint32 vertical = (uint32)((sint64)(sint32)product / (sint32)distance);
        this->velocity.vz = (sint16)vertical;
        return;
    }
    ObjectSlot *owner = actor.parent;
    if (other.Matches(owner))
    {
        if (this->mode == 1)
            this->mode = 2;
        return;
    }
    uint32 other_class = classes.other;
    bool finish = false;
    if (other_class - 6 < 4)
    {
        uint32 recipient_class = classes.recipient;
        finish = recipient_class == 9 || recipient_class - 3 < 3;
    }
    if (!finish)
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
    this->mode = 2;
}
