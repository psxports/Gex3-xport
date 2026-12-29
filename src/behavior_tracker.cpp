#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 TrackerState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_28");
    uint32 frame = guest_stack - 0x18;
    if (message == 3)
    {
        ObjectSlot::Checked(event_slot).TrackerCollide(game, frame);
        return 1;
    }
    if (message == 4)
        return 1;
    if (message - 1 >= 2)
        return 0;
    TrackerState &projectile = ObjectSlot::Checked(event_slot).state.behavior.tracker;
    switch (message)
    {
        case 1:
            projectile.Initialize(event_slot, game, frame);
            return 1;
        case 2:
            projectile.Update(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void TrackerState::Configure(const TrackerLaunch &launch)
{
    FUNCTION_MARKER(0x000000a8, "G3L_28");
    this->forward_speed = launch.forward_speed;
    this->turn_limit = launch.turn_limit;
    uint32 maximum = (uint16)launch.maximum_turn;
    sint32 denominator = this->turn_limit;
    uint32 numerator = (uint32)((sint32)(maximum << 16) >> 4);
    uint32 gain = denominator == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / denominator);
    this->maximum_turn = (sint16)maximum;
    this->turn_gain = (sint16)gain;
    this->lifetime = launch.lifetime;
    this->maximum_climb = launch.maximum_climb;
    uint32 cur_acceleration = (uint16)launch.acceleration;
    this->vertical_speed = 0;
    this->acceleration = (sint16)cur_acceleration;
    this->climb_threshold = launch.climb_threshold;
    this->descent_threshold = launch.descent_threshold;
}

void TrackerState::Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000011c, "G3L_28");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    uint32 frame = guest_stack - 0x20;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 data = actor.private_data;
    this->forward_speed = 30;
    this->turn_limit = 0x155;
    sint32 denominator = this->turn_limit;
    uint32 gain = denominator == 0 ? 0xffffffff : (uint32)((sint64)0x28000 / denominator);
    this->descent_threshold = 0;
    this->climb_threshold = 0;
    this->acceleration = 0;
    this->vertical_speed = 0;
    this->maximum_climb = 0;
    this->lifetime = 1;
    this->maximum_turn = 40;
    this->turn_gain = (sint16)gain;
    if (data != 0)
        this->Configure(TrackerSettings::FromLevel(data).launch);
    ObjectSlot *owner = actor.parent;
    if (owner != 0)
    {
        ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
        if (!target.Empty())
            target.Invoke(owner, game, 2006, object, frame);
    }
    this->trail_counter = 0;
}

void TrackerState::Trail(uint32 data, ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000001e0, "G3L_28");
    uint32 frame = guest_stack - 0x18;
    if (data == 0)
        return;
    uint32 counter = (uint16)this->trail_counter + 1;
    this->trail_counter = (sint16)counter;
    const TrackerSettings &settings = TrackerSettings::FromLevel(data);
    sint32 interval = settings.trail_interval;
    if (((sint32)(counter << 16) >> 16) < interval)
        return;
    this->trail_counter = 0;
    uint32 resource = level_res.FindByName(settings.trail_name);
    if (resource != 0)
        ObjectPool::SpawnResourceObject(event_slot, resource, frame);
}

void TrackerState::Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000248, "G3L_28");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 data = actor.private_data;
    sint32 cur_lifetime = this->lifetime;
    uint32 lifetime_bits = (uint16)this->lifetime;
    if (cur_lifetime > 0)
    {
        uint32 remaining = lifetime_bits - 1;
        this->lifetime = (sint16)remaining;
        if ((remaining << 16) == 0)
        {
            ObjectSlot *owner = actor.parent;
            if (owner != 0)
            {
                ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(owner, game, 2007, object, frame);
            }
            uint32 resource = actor.resource;
            uint32 flags = level_res.Resource(resource)->flags;
            level_res.Resource(resource)->flags = flags | 8;
            ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
            level_res.Resource(resource)->flags = flags;
            return;
        }
    }
    uint32 angle = ((uint32)actor.pose.angles.euler.z + 0xc00) & 0xfff;
    uint32 cosine = FixedCosine(angle);
    uint32 speed = (uint32)this->forward_speed;
    uint32 product = speed * cosine;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.x = (sint16)(x + (uint32)((sint32)product >> 12));
    uint32 sine = FixedSine(angle);
    speed = (uint32)this->forward_speed;
    product = speed * sine;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.y = (sint16)(y + (uint32)((sint32)product >> 12));
    const ObjectPose &player_pose = player_lifecycle.default_slot.state.render.pose;
    uint32 px = (uint16)player_pose.pos.xyz.x;
    x = (uint16)actor.pose.pos.xyz.x;
    uint32 dx = px - x;
    uint32 signed_dx = (uint32)((sint32)(dx << 16) >> 16);
    uint32 py = (uint16)player_pose.pos.xyz.y;
    y = (uint16)actor.pose.pos.xyz.y;
    uint32 dy = py - y;
    uint32 signed_dy = (uint32)((sint32)(dy << 16) >> 16);
    uint32 heading = AngleFromXY(signed_dy, signed_dx);
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    uint32 target_heading = (uint32)((sint32)(heading << 16) >> 16);
    uint32 current_heading = (uint32)((sint32)((yaw + 0xc00) << 16) >> 16);
    uint32 difference = AngleDifference(current_heading, target_heading);
    sint32 error = (sint32)(difference << 16) >> 16;
    sint32 limit = this->turn_limit;
    uint32 turn;
    if (error < -limit)
        turn = 0x1000 - (uint32)this->maximum_turn;
    else if (error < 0)
    {
        uint32 gain = (uint32)this->turn_gain;
        product = (0 - (uint32)error) * gain;
        turn = 0x1000 - (uint32)((sint32)product >> 12);
    }
    else if (limit < error)
        turn = (uint32)this->maximum_turn;
    else
    {
        uint32 gain = (uint32)this->turn_gain;
        product = (uint32)error * gain;
        turn = (uint32)((sint32)product >> 12);
    }
    yaw = (uint16)actor.pose.angles.euler.z;
    actor.pose.angles.euler.z = (sint16)((yaw + turn) & 0xfff);
    sint32 player_height = player_pose.pos.xyz.z;
    sint32 upper = this->climb_threshold;
    sint32 height = actor.pose.pos.xyz.z;
    uint32 target_speed;
    if (height < player_height + upper)
        target_speed = (uint32)this->maximum_climb;
    else
    {
        sint32 lower = this->descent_threshold;
        if (height < player_height + lower)
            target_speed = 0;
        else
        {
            uint32 maximum = (uint16)this->maximum_climb;
            target_speed = (uint32)((sint32)((0 - maximum) << 16) >> 16);
        }
    }
    uint32 cur_acceleration = (uint32)this->acceleration;
    StepToward(this->vertical_speed, target_speed, cur_acceleration);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 cur_vertical_speed = (uint16)this->vertical_speed;
    actor.pose.pos.xyz.z = (sint16)(z + cur_vertical_speed);
    this->Trail(data, event_slot, frame);
}

void ObjectSlot::TrackerCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004e8, "G3L_28");
    PackedObjectIdentity object = links.token;
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    ContactClasses classes;
    event_packet.Classify(classes);
    ContactParticipant other = event_packet.other;
    if (other.Matches(player))
    {
        uint32 recipient_class = classes.recipient;
        bool damaged = false;
        if (recipient_class - 6 < 4)
        {
            uint32 other_class = classes.other;
            if (other_class == 9 || other_class - 3 < 3)
            {
                player_lifecycle.ForceHit(this, game, frame);
                damaged = true;
            }
        }
        if (!damaged)
        {
            uint32 other_class = classes.other;
            if (other_class - 6 >= 4)
                return;
            recipient_class = classes.recipient;
            if (recipient_class != 9 && recipient_class - 3 >= 3)
                return;
            if ((ObjectSlot::Checked(player).state.behavior.player.action & 0xa0) != 0)
                return;
        }
        ObjectSlot *owner = this->state.render.parent;
        if (owner != 0)
        {
            ObjectEventHandler target = ObjectSlot::Checked(owner).state.render.event_handler;
            if (!target.Empty())
                target.Invoke(owner, game, 2007, object, frame);
        }
    }
    this->StartDestruction(0, 0, frame);
}
