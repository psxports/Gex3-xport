#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

static void HitchupCollide(void)
{
    FUNCTION_MARKER(0x0000059c, "G3L_60");
}

uint32 HitchupState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_60");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).HitchupInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).HitchupUpdate(frame);
            return 1;
        case 3:
            HitchupCollide();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::HitchupConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x0000007c, "G3L_60");
    HitchupState &actor_state = this->state.behavior.hitchup;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x52)
            actor_state.target_name = command.payload;
        else if (kind == 0x5a)
        {
            command.parameters.CopyVector(actor_state.offset.component);
        }
        else if (kind == 0xa4)
        {
            actor_state.yaw_offset = command.parameters[0];
        }
        else if (kind == 0xa5)
        {
            sint32 radius = command.parameters[0];
            actor_state.radius_squared = radius * radius;
        }
        else if (kind == 0x28)
        {
            sint32 bytes = (sint16)command.size;
            uint32 boxes = command.payload;
            actor_state.boxes = boxes;
            actor_state.box_count = (sint16)(bytes / 12);
        }
    }
}

void ObjectSlot::HitchupInitialize()
{
    FUNCTION_MARKER(0x000001ac, "G3L_60");
    HitchupState &actor_state = this->state.behavior.hitchup;
    actor_state.offset.xyz.z = 0;
    actor_state.offset.xyz.y = 0;
    actor_state.offset.xyz.x = 0;
    actor_state.yaw_offset = 0;
    actor_state.target_name = 0;
    actor_state.radius_squared = 64000000;
    actor_state.boxes = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->HitchupConfigure(commands);
    commands = actor.custom_data;
    this->HitchupConfigure(commands);
    actor_state.processed = 0;
}

void ObjectSlot::HitchupUpdate(uint32)
{
    FUNCTION_MARKER(0x00000220, "G3L_60");
    ObjectRenderState &actor = this->state.render;
    HitchupState &actor_state = this->state.behavior.hitchup;
    sint32 processed = actor_state.processed;
    if (processed != 0)
        return;
    actor_state.processed = 1;
    if (player_lifecycle.objects.mount != 0)
        return;
    if (actor_state.target_name == 0)
        return;
    ActiveObjects active_objects(ObjectPool::ForLevel());
    while (active_objects.current)
    {
        uint32 resource = active_objects.current->state.render.resource;
        const uint8 *expected = level_res.Name(actor_state.target_name);
        const uint8 *name = level_res.Name(level_res.Resource(resource)->name);
        if (memcmp(expected, name, 8) == 0)
            break;
        active_objects.Advance();
    }
    if (!active_objects.current)
        return;
    ObjectRenderState &mount = active_objects.current->state.render;
    bool inside = false;
    if (actor_state.boxes != 0)
    {
        for (sint32 index = 0; index < actor_state.box_count; ++index)
        {
            const MovementBounds &box = *MovementBounds::FromCommand(actor_state.boxes + (uint32)index * 12);
            const sint16 *position = mount.pose.pos.component;
            if (position[0] < box.lower.xyz.x || box.upper.xyz.x < position[0])
                continue;
            if (position[1] < box.lower.xyz.y || box.upper.xyz.y < position[1])
                continue;
            if (position[2] < box.lower.xyz.z || box.upper.xyz.z < position[2])
                continue;
            inside = true;
            break;
        }
    }
    else
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint32 tx = (uint16)mount.pose.pos.xyz.x;
        uint32 dx = x - tx;
        sint32 component = (sint32)(dx << 16) >> 16;
        uint32 xx = (uint32)(component * component);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        uint32 ty = (uint16)mount.pose.pos.xyz.y;
        uint32 dy = y - ty;
        component = (sint32)(dy << 16) >> 16;
        uint32 yy = (uint32)(component * component);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        uint32 tz = (uint16)mount.pose.pos.xyz.z;
        uint32 dz = z - tz;
        component = (sint32)(dz << 16) >> 16;
        uint32 zz = (uint32)(component * component);
        sint32 limit = actor_state.radius_squared;
        inside = limit >= (sint32)(xx + yy + zz);
    }
    if (inside || (mount.flags & 0x200) != 0)
        return;
    uint32 yaw = (uint32)actor.pose.angles.euler.z;
    uint32 cosine = FixedCosine(yaw);
    uint32 sine = FixedSine(yaw);
    sint16 previous[3];
    memcpy(previous, mount.pose.pos.component, sizeof(previous));
    uint32 first_offset = (uint32)actor_state.offset.xyz.x;
    uint32 first_product = cosine * first_offset;
    uint32 second_offset = (uint32)actor_state.offset.xyz.y;
    uint32 second_product = sine * second_offset;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    x += (uint32)((sint32)first_product >> 12);
    x -= (uint32)((sint32)second_product >> 12);
    mount.pose.pos.xyz.x = (sint16)(x);
    first_offset = (uint32)actor_state.offset.xyz.x;
    first_product = sine * first_offset;
    second_offset = (uint32)actor_state.offset.xyz.y;
    second_product = cosine * second_offset;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    y += (uint32)((sint32)first_product >> 12);
    y += (uint32)((sint32)second_product >> 12);
    mount.pose.pos.xyz.y = (sint16)(y);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 z_offset = (uint16)actor_state.offset.xyz.z;
    mount.pose.pos.xyz.z = (sint16)(z + z_offset);
    ObjectTranslation displacement;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        displacement.axis[axis] = (uint16)(mount.pose.pos.component[axis] - previous[axis]);
    }
    mount.TranslateSegmentMatrices(displacement);
    memcpy(mount.prev_pose.pos.component, mount.pose.pos.component, sizeof(previous));
    mount.pose.angles.euler.y = 0;
    mount.pose.angles.euler.x = 0;
    yaw = (uint16)actor.pose.angles.euler.z;
    uint32 yaw_offset = (uint16)actor_state.yaw_offset;
    mount.pose.angles.euler.z = (sint16)(yaw + yaw_offset);
}
