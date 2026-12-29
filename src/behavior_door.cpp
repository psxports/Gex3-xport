#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 DoorState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_07");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).DoorInitialize(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).DoorUpdate();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::DoorInitialize(uint32)
{
    FUNCTION_MARKER(0x0000005c, "G3L_07");
    DoorState &actor_state = this->state.behavior.door;
    ObjectRenderState &actor = this->state.render;
    uint32 properties = actor.custom_data;
    actor.sounds.effect_handle = 0;
    actor.sounds.cooldown = 0;
    actor.sounds.timer = 0;
    actor_state.stage = 0;
    memcpy(actor.initial_pos.component, actor.pose.pos.component, sizeof(actor.initial_pos.component));
    if (properties != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = properties - file.address;
        if (!file.data || offset > file.bytes || file.bytes - offset < 2)
            abort();
        memcpy(&actor.hinge.options, file.data + offset, sizeof(actor.hinge.options));
    }
    else
        actor.hinge.options = 0;
    for (uint32 pivot = 0; pivot != 3; ++pivot)
    {
        uint16 offset[3] = {0, 0, 0};
        if (pivot == 0)
            offset[1] = 64;
        else if (pivot == 1)
            offset[1] = (uint16)-64;
        else
            offset[0] = (actor.hinge.options & 4) != 0 ? 0x280 : 0x140;
        RotateVectorXY(offset, (uint32)actor.pose.angles.euler.z);
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            actor_state.points[pivot][axis] = (sint16)((uint16)actor.initial_pos.component[axis] + (uint16)offset[axis]);
        }
    }
    uint32 value = actor.hinge.options;
    if ((value & 4) != 0)
    {
        actor.hinge.upper_x = 0x514;
        actor_state.lower_x = -20;
        actor_state.radius = 2000;
    }
    else
    {
        actor.hinge.upper_x = 0x294;
        actor_state.lower_x = -20;
        actor_state.radius = 1200;
    }
    actor_state.upper_z = 700;
    actor_state.lower_z = -200;
    value = actor.hinge.options;
    if ((value & 2) != 0)
    {
        actor_state.outer_span = 0x300;
        actor_state.inner_span = 0x200;
    }
    else
    {
        actor_state.outer_span = -0x300;
        actor_state.inner_span = -0x200;
    }
}

void ObjectSlot::DoorOpenNegative(const sint16 (&pivot)[3])
{
    FUNCTION_MARKER(0x00000268, "G3L_07");
    ObjectRenderState &actor = this->state.render;
    sint32 yaw = actor.pose.angles.euler.z;
    uint32 yaw_half = (uint16)actor.pose.angles.euler.z;
    if (yaw >= -0x3ff)
    {
        actor.pose.angles.euler.z = (sint16)(yaw_half + (uint32)-32);
        uint16 offset[3] = {0, 64, 0};
        uint32 angle = (uint32)actor.pose.angles.euler.z;
        RotateVectorXY(offset, angle);
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 rotated = (uint16)offset[axis];
            actor.pose.pos.component[axis] = (sint16)(rotated + (uint16)pivot[axis]);
        }
    }
    else
        this->state.behavior.door.stage = 4;
}

void ObjectSlot::DoorClosePositive(const sint16 (&pivot)[3])
{
    FUNCTION_MARKER(0x00000310, "G3L_07");
    ObjectRenderState &actor = this->state.render;
    sint32 yaw = actor.pose.angles.euler.z;
    uint32 yaw_half = (uint16)actor.pose.angles.euler.z;
    if (yaw > 0)
    {
        actor.pose.angles.euler.z = (sint16)(yaw_half + (uint32)-32);
        uint16 offset[3] = {0, (uint16)-64, 0};
        uint32 angle = (uint32)actor.pose.angles.euler.z;
        RotateVectorXY(offset, angle);
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 rotated = (uint16)offset[axis];
            actor.pose.pos.component[axis] = (sint16)(rotated + (uint16)pivot[axis]);
        }
    }
    else
        this->state.behavior.door.stage = 0;
}

void ObjectSlot::DoorOpenPositive(const sint16 (&pivot)[3])
{
    FUNCTION_MARKER(0x000003b0, "G3L_07");
    ObjectRenderState &actor = this->state.render;
    sint32 yaw = actor.pose.angles.euler.z;
    uint32 yaw_half = (uint16)actor.pose.angles.euler.z;
    if (yaw < 0x400)
    {
        actor.pose.angles.euler.z = (sint16)(yaw_half + (uint32)32);
        uint16 offset[3] = {0, (uint16)-64, 0};
        uint32 angle = (uint32)actor.pose.angles.euler.z;
        RotateVectorXY(offset, angle);
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 rotated = (uint16)offset[axis];
            actor.pose.pos.component[axis] = (sint16)(rotated + (uint16)pivot[axis]);
        }
    }
    else
        this->state.behavior.door.stage = 4;
}

void ObjectSlot::DoorCloseNegative(const sint16 (&pivot)[3])
{
    FUNCTION_MARKER(0x00000458, "G3L_07");
    ObjectRenderState &actor = this->state.render;
    sint32 yaw = actor.pose.angles.euler.z;
    uint32 yaw_half = (uint16)actor.pose.angles.euler.z;
    if (yaw < 0)
    {
        actor.pose.angles.euler.z = (sint16)(yaw_half + (uint32)32);
        uint16 offset[3] = {0, 64, 0};
        uint32 angle = (uint32)actor.pose.angles.euler.z;
        RotateVectorXY(offset, angle);
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 rotated = (uint16)offset[axis];
            actor.pose.pos.component[axis] = (sint16)(rotated + (uint16)pivot[axis]);
        }
    }
    else
        this->state.behavior.door.stage = 0;
}

void ObjectSlot::DoorUpdate()
{
    FUNCTION_MARKER(0x000004f8, "G3L_07");
    DoorState &actor_state = this->state.behavior.door;
    ObjectRenderState &actor = this->state.render;
    uint32 handle = actor.sounds.effect_handle;
    if (handle != 0)
    {
        if (audio_state.IsEffectHandlePlaying(handle) == 0)
            actor.sounds.effect_handle = 0;
        else
        {
            handle = actor.sounds.effect_handle;
            this->state.render.UpdateSpatialSound(handle, 0, 0x5a, 0x157c);
        }
    }
    sint16 delta[3];
    uint16 local[3];
    uint32 flags = actor_state.flags;
    actor_state.flags = (uint8)(flags & 0xfe);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        uint32 door_coord = (uint16)actor_state.points[2][axis];
        uint32 player_coord = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[axis];
        delta[axis] = (sint16)(door_coord - player_coord);
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        uint32 door_coord = (uint16)actor.initial_pos.component[axis];
        uint32 player_coord = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[axis];
        local[axis] = (sint16)(door_coord - player_coord);
    }
    LevelPlacement *placement = actor.placement;
    uint32 yaw = LevelPlacement::Checked(placement).rotation[2];
    RotateVectorXY(local, (uint32)(sint32)(sint16)(0u - yaw));
    uint32 local_x = (uint32)(sint16)local[0];
    uint32 local_z = (uint32)(sint16)local[2];
    local[0] = (sint16)(0u - local_x);
    uint32 local_y = (uint32)(sint16)local[1];
    uint32 negative_z = 0u - local_z;
    local[2] = (sint16)(negative_z);
    local[1] = (sint16)(0u - local_y);
    uint32 stage = actor_state.stage;
    if (stage != 1)
    {
        uint32 x = (uint32)delta[0];
        uint32 square_x = x * x;
        uint32 y = (uint32)delta[1];
        uint32 square_y = y * y;
        uint32 radius = (uint32)actor_state.radius;
        bool near = (sint32)(square_x + square_y) < (sint32)(radius * radius);
        if (near)
        {
            uint32 depth = (negative_z + 600) & 0xffff;
            bool accepted = false;
            if (depth < 0xa29)
            {
                uint32 options = actor.hinge.options;
                accepted = (options & 0x20) == 0;
            }
            if (!accepted && depth < 0x759)
            {
                uint32 options = actor.hinge.options;
                accepted = (options & 0x20) != 0;
            }
            if (accepted)
            {
                uint32 options = actor.hinge.options;
                sint32 side = (sint16)local[1];
                bool reverse = (options & 2) != 0 ? side < 0 : side > 0;
                uint32 cur_stage = actor_state.stage;
                placement = actor.placement;
                const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
                if (list == 0)
                {
                    if (cur_stage == 0)
                        actor.hinge.direction = (sint16)(reverse ? 1 : 2);
                    actor_state.stage = 1;
                }
                else
                {
                    uint32 index = 1;
                    uint32 count = PlacementGroup::Checked(list).count;
                    if ((sint32)index < (sint32)(count + 1))
                    {
                        do
                        {
                            list = LevelPlacement::Checked(placement).grp;
                            const PlacementGroup &grp = PlacementGroup::Checked(list);
                            if (!grp.members || index - 1 >= grp.count)
                                abort();
                            LevelPlacement *rec = grp.members[index - 1];
                            ObjectSlot &linked = ObjectSlot::Checked(LevelPlacement::Checked(rec).object);
                            linked.state.behavior.door.stage = 1;
                            if (cur_stage == 0)
                            {
                                uint32 hinge_dir = reverse ? 2 : 1;
                                uint32 opposite_dir = reverse ? 1 : 2;
                                if (&linked == this)
                                {
                                    options = actor.hinge.options;
                                    actor.hinge.direction = (sint16)((options & 2) != 0 ? hinge_dir : opposite_dir);
                                }
                                else
                                {
                                    uint32 linked_options = linked.state.render.hinge.options;
                                    bool same = false;
                                    if ((linked_options & 4) != 0)
                                    {
                                        sint32 linked_signed = (sint16)linked_options;
                                        options = actor.hinge.options;
                                        sint32 own_signed = (sint16)options;
                                        same = linked_signed % 2 == own_signed % 2;
                                    }
                                    if (same)
                                        linked.state.render.hinge.direction = (sint16)((linked_options & 2) != 0 ? hinge_dir : opposite_dir);
                                    else
                                    {
                                        options = linked.state.render.hinge.options;
                                        linked.state.render.hinge.direction = (sint16)((options & 2) != 0 ? opposite_dir : hinge_dir);
                                    }
                                }
                            }
                            placement = actor.placement;
                            list = LevelPlacement::Checked(placement).grp;
                            count = PlacementGroup::Checked(list).count;
                            ++index;
                        } while ((sint32)index < (sint32)(count + 1));
                    }
                }
            }
        }
        stage = actor_state.stage;
    }
    if (stage == 1)
    {
        placement = actor.placement;
        const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
        if (list != 0)
        {
            uint32 options = actor.hinge.options;
            sint32 x = (sint16)local[0];
            sint32 upper_x = actor.hinge.upper_x;
            if (x <= upper_x)
            {
                sint32 lower_x = actor_state.lower_x;
                if (x >= lower_x)
                {
                    bool within_y;
                    if ((options & 2) != 0)
                    {
                        sint32 span = actor_state.inner_span;
                        sint32 y = (sint16)local[1];
                        within_y = y >= -span && y < span;
                    }
                    else
                    {
                        sint32 y = (sint16)local[1];
                        sint32 span = actor_state.inner_span;
                        within_y = span < y && y <= -span;
                    }
                    if (within_y)
                    {
                        sint32 z = (sint16)local[2];
                        sint32 upper_z = actor_state.upper_z;
                        if (z <= upper_z)
                        {
                            sint32 lower_z = actor_state.lower_z;
                            if (z >= lower_z)
                            {
                                flags = actor_state.flags;
                                actor_state.flags = (uint8)(flags | 1);
                            }
                        }
                    }
                }
            }
        }
        sint32 direction = actor.hinge.direction;
        if (direction == 2)
        {
            this->DoorOpenPositive(actor_state.points[0]);
        }
        else if (direction == 1)
        {
            this->DoorOpenNegative(actor_state.points[1]);
        }
    }
    else if (stage == 0)
    {
        sint32 direction = actor.hinge.direction;
        if (direction == 2)
        {
            this->DoorClosePositive(actor_state.points[0]);
        }
        else if (direction == 1)
        {
            this->DoorCloseNegative(actor_state.points[1]);
        }
        if (actor.sounds.timer != 0)
        {
            sint32 delay = actor.sounds.cooldown;
            uint32 delay_half = (uint16)actor.sounds.cooldown;
            if (delay != 0)
                actor.sounds.cooldown = (sint16)(delay_half - 1);
            else
                actor.sounds.timer = 0;
        }
    }
    else
    {
        if (stage == 3)
        {
            uint32 x = (uint32)delta[0];
            uint32 square_x = x * x;
            uint32 y = (uint32)delta[1];
            uint32 square_y = y * y;
            uint32 radius = (uint32)actor_state.radius;
            uint32 sq_radius = radius * radius;
            if ((sint32)(sq_radius * 3) < (sint32)(square_x + square_y))
            {
                actor_state.stage = 0;
                placement = actor.placement;
                const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
                if (list != 0)
                {
                    uint32 index = 1;
                    uint32 count = PlacementGroup::Checked(list).count;
                    if ((sint32)index < (sint32)(count + 1))
                    {
                        do
                        {
                            list = LevelPlacement::Checked(placement).grp;
                            const PlacementGroup &grp = PlacementGroup::Checked(list);
                            if (!grp.members || index - 1 >= grp.count)
                                abort();
                            LevelPlacement *rec = grp.members[index - 1];
                            ObjectSlot &linked = ObjectSlot::Checked(LevelPlacement::Checked(rec).object);
                            linked.state.behavior.door.stage = 0;
                            linked.state.render.sounds.timer = 1;
                            uint32 random = game_random.Next();
                            linked.state.render.sounds.cooldown = (sint16)(random & 7);
                            placement = actor.placement;
                            list = LevelPlacement::Checked(placement).grp;
                            count = PlacementGroup::Checked(list).count;
                            ++index;
                        } while ((sint32)index < (sint32)(count + 1));
                    }
                }
                goto Finish;
            }
        }
        if (actor_state.stage == 4)
            actor_state.stage = 3;
    }
Finish:
    flags = actor_state.flags;
    actor_state.flags = (uint8)((flags & 1) != 0 ? flags | 2 : flags & 0xfd);
}
