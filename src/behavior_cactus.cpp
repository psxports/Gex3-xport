#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"

uint32 CactusState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_59");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).CactusInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).CactusUpdate();
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).CactusCollide(game, frame);
            return 1;
        default:
            return 0;
    }
}

struct CactusBounds
{
    sint16 half_extent[2];
    sint16 offset[2];
};

struct CactusProfile
{
    uint16 attack_time;
    uint16 retreat_time;
    sint16 approach_speed;
    sint16 chase_speed;
    sint16 return_speed;
    sint16 retreat_speed;
    sint16 selector;
    sint16 random_range;
    sint16 wake_radius;
    sint16 release_radius;
    uint16 mobile;
    CactusBounds bounds;
};

struct CactusPlacement
{
    uint16 mobile;
    sint16 wake_radius;
    sint16 release_radius;
    CactusBounds bounds;
};

typedef char CactusProfileLayout[sizeof(CactusProfile) == 30 && sizeof(CactusPlacement) == 14 ? 1 : -1];

static const CactusProfile &CactusSettings(uint32 resource)
{
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = level_res.Resource(resource)->custom_data - file.address;
    if (!file.data || offset & 1 || offset > file.bytes || file.bytes - offset < sizeof(CactusProfile))
        abort();
    return *(const CactusProfile *)(file.data + offset);
}

sint32 CactusState::DistanceSquared(const sint16 (&position)[3]) const
{
    uint32 distance = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 difference = (sint16)(position[axis] - origin.component[axis]);
        distance += (uint32)(difference * difference);
    }
    return (sint32)distance;
}

void CactusState::ClampPosition(ObjectPose &pose) const
{
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        if (pose.pos.component[axis] < minimum[axis])
            pose.pos.component[axis] = (sint16)minimum[axis];
        else if (pose.pos.component[axis] > maximum[axis])
            pose.pos.component[axis] = (sint16)maximum[axis];
    }
}

void ObjectSlot::CactusInitialize()
{
    FUNCTION_MARKER(0x0000007c, "G3L_59");
    ObjectRenderState &actor = this->state.render;
    CactusState &actor_state = this->state.behavior.cactus;
    actor_state.origin = actor.pose.pos;
    const CactusBounds *bounds;
    sint32 wake;
    sint32 release;
    if (actor.custom_data != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = actor.custom_data - file.address;
        if (!file.data || (offset & 1) || offset > file.bytes || file.bytes - offset < sizeof(CactusPlacement))
            abort();
        const CactusPlacement &placement = *(const CactusPlacement *)(file.data + offset);
        actor_state.mobile = placement.mobile;
        wake = placement.wake_radius;
        release = placement.release_radius;
        bounds = &placement.bounds;
    }
    else
    {
        const CactusProfile &profile = CactusSettings(actor.resource);
        actor_state.mobile = profile.mobile;
        wake = profile.wake_radius;
        release = profile.release_radius;
        bounds = &profile.bounds;
    }
    actor_state.wake_sq = wake * wake;
    actor_state.release_squared = release * release;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        if (actor_state.mobile)
        {
            sint32 extent = bounds->half_extent[axis];
            actor_state.minimum[axis] = actor_state.origin.component[axis] + bounds->offset[axis] - extent;
            actor_state.maximum[axis] = actor_state.minimum[axis] + 2 * extent;
        }
        uint32 sum = (uint32)actor_state.minimum[axis] + (uint32)actor_state.maximum[axis];
        actor_state.center[axis] = (sint32)sum >> 1;
    }
    actor_state.mode = 0;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor_state.initial_yaw = actor.pose.angles.euler.z;
}

uint32 ObjectSlot::CactusMoveToward(const sint16 (&target)[3], uint32 speed)
{
    FUNCTION_MARKER(0x00000228, "G3L_59");
    uint16 direction[3];
    uint32 target_x = (uint16)target[0];
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 dx = target_x - x;
    uint32 squared_x = (uint32)(sint32)(sint16)dx * (uint32)(sint32)(sint16)dx;
    direction[0] = (uint16)dx;
    uint32 target_y = (uint16)target[1];
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 dy = target_y - y;
    uint32 squared_y = (uint32)(sint32)(sint16)dy * (uint32)(sint32)(sint16)dy;
    uint32 sq_speed = speed * speed;
    direction[2] = 0;
    uint32 distance = squared_x + squared_y;
    bool outside = (sint32)sq_speed < (sint32)distance;
    direction[1] = (uint16)dy;
    if (outside)
    {
        uint16 displacement[3];
        ScaleVectorToLength(displacement, (uint32)(sint32)(sint16)speed, direction[0], direction[1], direction[2]);
        x = (uint16)actor.pose.pos.xyz.x;
        dx = displacement[0];
        actor.pose.pos.xyz.x = (sint16)(x + dx);
        y = (uint16)actor.pose.pos.xyz.y;
        dy = displacement[1];
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(y + dy);
        uint32 dz = displacement[2];
        actor.pose.pos.xyz.z = (sint16)(z + dz);
        return 0;
    }
    actor.pose.pos.xyz.x = target[0];
    actor.pose.pos.xyz.y = target[1];
    return 1;
}

void ObjectSlot::CactusUpdate()
{
    FUNCTION_MARKER(0x0000031c, "G3L_59");
    ObjectSlot *player = game_progress.level_bindings.player;
    CactusState &actor_state = this->state.behavior.cactus;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.event_flags;
    uint32 resource = actor.resource;
    flags &= 0xffffffef;
    const CactusProfile &profile = CactusSettings(resource);
    actor.event_flags = flags;
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    uint32 mode = actor_state.mode;
    if (mode >= 10)
        return;
    switch (mode)
    {
        case 0:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            if (actor_state.wake_sq < actor_state.DistanceSquared(player_pos))
                return;
            actor_state.mode = 1;
            actor.pose.animation = 1;
            actor.pose.frame = 0;
            uint32 y = (uint32)(sint16)(actor_state.origin.xyz.y - player_pos[1]);
            uint32 x = (uint32)(sint16)(actor_state.origin.xyz.x - player_pos[0]);
            uint32 heading = AngleFromXY(y, x);
            uint32 desired = (uint32)(sint32)(sint16)(heading - 0x400);
            uint32 yaw = (uint32)actor.pose.angles.euler.z;
            uint32 difference = AngleDifference(yaw, desired);
            actor_state.turn = (sint16)difference / 25;
            return;
        }
        case 1:
        {
            uint32 yaw = (uint16)actor.pose.angles.euler.z;
            uint32 turn = (uint16)actor_state.turn;
            uint32 finished = actor.event_flags & 0x10;
            actor.pose.angles.euler.z = (sint16)(yaw + turn);
            if (finished != 0)
            {
                actor_state.mode = 2;
                actor.pose.animation = 2;
                actor.pose.frame = 0;
            }
            return;
        }
        case 2:
            if ((actor.event_flags & 0x10) != 0)
            {
                actor_state.mode = actor_state.mobile ? 6 : 3;
                actor.pose.animation = 3;
                actor.pose.frame = 0;
                actor_state.timer = profile.attack_time;
            }
            return;
        case 3:
        {
            --actor_state.timer;
            if ((sint16)actor_state.timer <= 0)
            {
                actor_state.mode = 4;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
                actor.pose.angles.euler.z = (sint16)actor_state.initial_yaw;
            }
            return;
        }
        case 4:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            if (actor_state.release_squared < actor_state.DistanceSquared(player_pos))
            {
                actor_state.mode = 5;
                actor.pose.animation = 5;
                actor.pose.frame = 0;
            }
            return;
        }
        case 5:
            if ((actor.event_flags & 0x10) != 0)
            {
                actor_state.mode = 0;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
            }
            return;
        case 6:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            this->CactusMoveToward(player_pos, (uint32)profile.approach_speed);
            actor_state.ClampPosition(actor.pose);
            --actor_state.timer;
            if ((sint16)actor_state.timer <= 0)
            {
                actor_state.mode = 7;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
                actor.pose.angles.euler.z = (sint16)actor_state.initial_yaw;
            }
            return;
        }
        case 7:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            this->CactusMoveToward(player_pos, (uint32)profile.chase_speed);
            actor_state.ClampPosition(actor.pose);
            if (actor_state.release_squared < actor_state.DistanceSquared(player_pos))
            {
                actor_state.mode = 8;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
            }
            return;
        }
        case 8:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            if (actor_state.DistanceSquared(player_pos) < actor_state.wake_sq)
            {
                actor_state.mode = 7;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
            }
            else if (this->CactusMoveToward(actor_state.origin.component, (uint32)profile.return_speed) != 0)
            {
                actor_state.mode = 5;
                actor.pose.animation = 5;
                actor.pose.frame = 0;
            }
            return;
        }
        case 9:
        {
            const sint16(&player_pos)[3] = ObjectSlot::Checked(player).state.render.pose.pos.component;
            sint16 corner[3];
            for (uint32 axis = 0; axis < 2; ++axis)
            {
                corner[axis] = (sint16)(actor_state.center[axis] < player_pos[axis] ? actor_state.minimum[axis] : actor_state.maximum[axis]);
            }
            corner[2] = actor_state.origin.xyz.z;
            this->CactusMoveToward(corner, (uint32)profile.retreat_speed);
            --actor_state.timer;
            if ((sint16)actor_state.timer <= 0)
            {
                actor_state.mode = 7;
                actor.pose.animation = 4;
                actor.pose.frame = 0;
            }
            return;
        }
        default:
            return;
    }
}

void ObjectSlot::CactusCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000910, "G3L_59");
    uint32 frame = guest_stack - 0x30;
    ContactPacket &event_packet = this->contact.Current();
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    ObjectSlot *player = game_progress.level_bindings.player;
    const CactusProfile &profile = CactusSettings(resource);
    ContactClasses classes;
    event_packet.Classify(classes);
    if (!event_packet.other.Matches(player))
        return;
    uint32 recipient_class = classes.recipient;
    if (recipient_class - 6 < 4)
    {
        uint32 other_class = classes.other;
        if (other_class == 9 || other_class - 3 < 3)
        {
            player_lifecycle.ReceiveHit(this, game, frame);
            return;
        }
    }
    uint32 other_class = classes.other;
    if (other_class - 6 < 4 && (sint8)classes.recipient == 0 && (ObjectSlot::Checked(player).state.behavior.player.action & 0x20) != 0)
    {
        uint32 selector = (uint32)profile.selector;
        uint32 random_range = (uint32)profile.random_range;
        this->StartDestruction(selector, random_range, frame);
        return;
    }
    CactusState &actor_state = this->state.behavior.cactus;
    if (actor_state.mode != 7 || ObjectSlot::Checked(player).state.behavior.player.action != 0x40)
        return;
    sint32 player_z = ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    sint32 z = actor.pose.pos.xyz.z;
    if (player_z - z >= 121)
    {
        actor_state.mode = 9;
        actor.pose.animation = 4;
        actor.pose.frame = 0;
        actor_state.timer = profile.retreat_time;
    }
}
