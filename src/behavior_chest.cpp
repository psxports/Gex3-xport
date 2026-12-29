#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "script_suspension.h"

uint32 ChestState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_09");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.chest.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.chest.Update(event_slot, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).state.behavior.chest.Collide(event_slot);
            return 1;
        case 5:
            LevelPlacement::Checked(event_data.placement).CommandHeader().value = 2;
            return 1;
        default:
            return 0;
    }
}

void ChestState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x00000098, "G3L_09");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x5b || kind == 0xb || kind == 0x76)
        {
            if (kind == 0x5b)
                this->trigger_frame = command.parameters[0];
            else if (kind == 0xb)
                this->launch_speed = command.parameters[0];
            else
                this->gravity = command.parameters[0];
        }
        else if (kind == 0x75 || kind == 9)
        {
            uint32 angle = (uint32)command.parameters[0] << 12;
            sint64 product = (sint64)(sint32)angle * (sint32)0x91a2b3c5;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + angle;
            uint32 quotient = (uint32)((sint32)sum >> 11) - (uint32)((sint32)angle >> 31);
            if (kind == 0x75)
                this->launch_angle = (sint16)quotient;
            else
                this->spread = (uint16)quotient;
        }
    }
}

void ChestState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000001e8, "G3L_09");
    this->trigger_frame = 0;
    this->launch_speed = 40;
    this->launch_angle = 51;
    this->spread = 51;
    this->gravity = -7;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    sint16 saved = 0;
    this->Configure(commands);
    commands = actor.custom_data;
    if (commands != 0)
    {
        const PlacementCommandHeader &placement = LevelPlacement::Checked(actor.placement).CommandHeader();
        if (placement.kind == 0)
        {
            saved = placement.value;
            commands += sizeof(PlacementCommandHeader);
        }
        this->Configure(commands);
    }
    if (saved == 0 || saved == 2)
    {
        this->mode = 0;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
    }
    else if (saved == 1)
    {
        resource = actor.resource;
        this->mode = 2;
        actor.pose.animation = 0;
        actor.pose.frame = (sint16)((uint16)level_res.Resource(resource)->AnimationAt(0).frame_count - 1);
    }
    uint32 angle = (uint32)this->launch_angle;
    uint32 cosine = FixedCosine(angle);
    uint32 speed = (uint32)this->launch_speed;
    uint32 product = speed * cosine;
    angle = (uint32)this->launch_angle;
    this->radial_speed = (sint16)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    speed = (uint32)this->launch_speed;
    product = speed * sine;
    this->vertical_speed = (sint16)((sint32)product >> 12);
}

void ChestState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000338, "G3L_09");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 opening = this->mode;
    if (opening != 1)
        return;
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (this->emitted == 0)
    {
        sint32 anim_frame = actor.pose.frame;
        sint32 trigger_frame = this->trigger_frame;
        if (anim_frame >= trigger_frame)
        {
            uint32 base_heading = (uint16)actor.pose.angles.euler.z;
            uint32 spread = this->spread;
            base_heading += 0x400;
            for (uint32 side = 0; side < 2; ++side)
            {
                if (side != 0)
                    spread = this->spread;
                uint32 raw_angle = side == 0 ? base_heading - spread : base_heading + spread;
                uint32 angle = (uint32)((sint32)(raw_angle << 16) >> 16);
                uint32 cosine = FixedCosine(angle);
                uint32 radial = (uint32)this->radial_speed;
                uint32 x_product = radial * cosine;
                uint32 x_shifted = (uint32)((sint32)x_product >> 12);
                uint32 sine = FixedSine(angle);
                radial = (uint32)this->radial_speed;
                uint32 y_product = radial * sine;
                uint32 z = (uint32)this->vertical_speed;
                uint32 fall = (uint32)this->gravity;
                uint32 x = (uint32)((sint32)(x_shifted << 16) >> 16);
                uint32 y = (uint32)((sint32)(y_product << 4) >> 16);
                collectibles.Spawn(ObjectSlot::Checked(event_slot), x, y, z, fall, frame);
            }
            this->emitted = (uint16)opening;
            uint32 save = actor.custom_data;
            if (save != 0)
                LevelPlacement::Checked(actor.placement).CommandHeader().value = (sint16)opening;
        }
    }
    uint32 resource = actor.resource;
    uint32 index = actor.pose.animation;
    sint32 frames = level_res.Resource(resource)->AnimationAt(index).frame_count;
    sint32 current = actor.pose.frame;
    if (current == frames - 1)
    {
        this->mode = 2;
        actor.flags = actor.flags & 0xfffffbff;
    }
}

void ChestState::Collide(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000518, "G3L_09");
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    uint32 type = classes.other;
    if (type - 6 >= 4)
        return;
    if ((player_lifecycle.default_slot.state.behavior.player.action & 0xa0) != 0)
        return;
    if (this->mode != 0)
        return;
    this->mode = 1;
    this->emitted = 0;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.flags = actor.flags | 0x400;
}
