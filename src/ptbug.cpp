#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "controller_input.h"
#include "level_resources.h"

uint32 PtbugState::ReleasePtbug()
{
    FUNCTION_MARKER(0x800740b0, "SLUS_008.06");
    mode = 3;
    return 3;
}

uint32 PtbugState::HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 payload)
{
    FUNCTION_MARKER(0x8007c5d8, "SLUS_008.06");
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.ptbug.InitializePtbug(slot);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.ptbug.UpdatePtbug(slot);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.ptbug.AttachPtbug(slot);
            return 1;
        }
        case 0x7d3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.ptbug.SelectPtbugReward(slot, payload);
            return 1;
        }
        case 0x7d4:
            return ObjectSlot::Checked(event_slot).state.behavior.ptbug.PtbugReward();
        case 0x7ef:
            return ObjectSlot::Checked(event_slot).state.behavior.ptbug.PtbugParameter();
        default:
            return 0;
    }
}

uint32 PtbugState::SelectPtbugReward(ObjectSlot &slot, uint32 value)
{
    FUNCTION_MARKER(0x8007c6b8, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    reward = value;
    uint32 model = level_res.Resource(actor.resource)->ModelEntry(0);
    uint32 scale = level_res.Model(model).FirstTextureTrack().duration;
    first_frame = (sint16)(value * scale);
    uint32 result = (value + 1) * scale - 1;
    last_frame = (sint16)result;
    actor.tex_time = (sint16)result;
    return result;
}

uint32 PtbugState::PtbugParameter() const
{
    FUNCTION_MARKER(0x8007c71c, "SLUS_008.06");
    return parameter;
}

uint32 PtbugState::PtbugReward() const
{
    FUNCTION_MARKER(0x8007c728, "SLUS_008.06");
    return reward;
}

uint32 PtbugState::InitializePtbug(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007c734, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 desc = actor.resource;
    uint32 extension = level_res.Resource(desc)->custom_data;
    radius = 200;
    uint32 flags = actor.flags;
    ObjectSlot *parent = actor.parent;
    uint32 result = flags | 0x480;
    actor.flags = result;
    if (parent == 0)
        return result;
    const ObjectRenderState &source = ObjectSlot::Checked(parent).state.render;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        origin[axis] = (uint16)source.pose.pos.component[axis];
        actor.initial_pos.component[axis] = actor.pose.pos.component[axis];
    }
    uint32 model = level_res.Resource(actor.resource)->ModelEntry(0);
    uint32 motion = level_res.Model(model).paths;
    if (motion != 0)
    {
        flags = actor.flags;
        actor.flags = flags | 0x100000;
        mode = 2;
        duration = extension != 0 ? PtbugSettings::FromLevel(extension).duration : 240;
    }
    actor.placement = 0;
    result = source.custom_data;
    parameter = result;
    return result;
}

uint32 PtbugState::UpdatePtbug(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007c800, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 counter = (uint16)actor.tex_time;
    ++counter;
    actor.tex_time = (sint16)counter;
    sint32 maximum = last_frame;
    if (maximum < (sint32)(sint16)counter)
    {
        uint32 start_tex_time = (uint16)first_frame;
        actor.tex_time = (sint16)start_tex_time;
    }
    actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (mode == 2)
    {
        uint32 owner = actor.resource;
        uint32 model = level_res.Resource(owner)->ModelEntry(0);
        uint32 channels = level_res.Model(model).paths;
        uint32 channel = PathTracks::FromLevel(channels).position;
        sint16 sample[4];
        const sint16 *point;
        if (ticks != 0)
            point = cursor.SampleForward(PathChannel::Optional(channel), sample);
        else
        {
            uint32 start_pos_addr = cursor.ResetVector(channel);
            point = 0;
            if (start_pos_addr != 0)
            {
                const VectorPathKey &key = PathChannel::FromLevel(channel).VectorKey(0);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    sample[axis] = key.sample.component[axis];
                }
                point = sample;
            }
        }
        if (point != 0)
        {
            sint16 target[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 coord = (uint16)point[axis];
                uint32 offset = origin[axis];
                target[axis] = (sint16)(coord + offset);
            }
            if (ApproachPathPoint(actor.pose.pos.component, target, 10000) != 0)
                mode = 1;
        }
        ++ticks;
    }
    else if (mode == 1)
    {
        uint32 owner = actor.resource;
        uint32 model = level_res.Resource(owner)->ModelEntry(0);
        uint32 channels = level_res.Model(model).paths;
        uint32 channel = PathTracks::FromLevel(channels).position;
        sint16 sample[4];
        const sint16 *point = cursor.SampleForward(PathChannel::Optional(channel), sample);
        if (point != 0)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 coord = (uint16)point[axis];
                uint32 offset = origin[axis];
                actor.pose.pos.component[axis] = (sint16)(coord + offset);
            }
        }
    }
    else if (mode == 3)
    {
        uint32 random = game_random.Next();
        uint32 coord = (uint16)actor.pose.pos.xyz.x;
        uint32 remainder = (uint32)((sint32)random % 64);
        actor.pose.pos.xyz.x = (sint16)(coord + remainder);
        random = game_random.Next();
        remainder = (uint32)((sint32)random % 64);
        coord = (uint16)actor.pose.pos.xyz.y;
        uint32 height = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.y = (sint16)(coord + remainder);
        actor.pose.pos.xyz.z = (sint16)(height + 0x80);
    }
    else if (mode == 4)
    {
        uint32 flags = actor.flags;
        if ((flags & 0x800) == 0)
        {
            ObjectSlot *player = game_progress.level_bindings.player;
            uint32 motion = ObjectSlot::Checked(player).state.behavior.player.action;
            if (motion == 0x100000)
            {
                uint32 player_heading = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.z;
                uint32 angle = orbit_angle;
                if (((player_heading - angle) & 0xfff) < 0x80)
                    actor.flags = flags | 0x800;
            }
            SegmentMatrixSlot model = ObjectSlot::Checked(player).state.render.matrices;
            uint32 angle = orbit_angle;
            SegmentMatrixSlot anchor = model.Advance(12);
            uint32 cosine = FixedCosine(angle);
            sint16 displacement[3];
            uint32 product = radius * cosine;
            displacement[0] = (sint16)((uint32)((sint32)product >> 12));
            angle = orbit_angle;
            uint32 sine = FixedSine(angle);
            product = radius * sine;
            displacement[2] = (sint16)(0);
            displacement[1] = (sint16)((uint32)((sint32)product >> 12));
            uint32 kind = ObjectSlot::Checked(player).state.behavior.player.mode;
            if (kind == 1)
            {
                MATRIX local_matrix;
                SetIdentityRotation(local_matrix);
                angle = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.x;
                RotateMatrixRowsX(angle, local_matrix);
                angle = (uint32)ObjectSlot::Checked(player).state.render.pose.angles.euler.y;
                RotateMatrixRowsY(angle, local_matrix);
                uint32 coefficient = (uint32)local_matrix.m[0][0];
                uint32 x = (uint32)displacement[0];
                uint32 product_00 = coefficient * x;
                uint32 y = (uint32)displacement[1];
                coefficient = (uint32)local_matrix.m[0][1];
                uint32 product_01 = coefficient * y;
                uint32 z = (uint32)displacement[2];
                coefficient = (uint32)local_matrix.m[0][2];
                uint32 product_02 = coefficient * z;
                coefficient = (uint32)local_matrix.m[1][0];
                uint32 product_10 = coefficient * x;
                coefficient = (uint32)local_matrix.m[1][1];
                uint32 product_11 = coefficient * y;
                coefficient = (uint32)local_matrix.m[1][2];
                uint32 product_12 = coefficient * z;
                coefficient = (uint32)local_matrix.m[2][0];
                uint32 product_20 = coefficient * x;
                coefficient = (uint32)local_matrix.m[2][1];
                uint32 product_21 = coefficient * y;
                coefficient = (uint32)local_matrix.m[2][2];
                uint32 product_22 = coefficient * z;
                uint32 row = product_00 + product_01 + product_02;
                uint32 rotated = (uint32)((sint32)row >> 12);
                displacement[0] = (sint16)(rotated);
                row = product_10 + product_11 + product_12;
                rotated = (uint32)((sint32)row >> 12);
                displacement[1] = (sint16)(rotated);
                row = product_20 + product_21 + product_22;
                rotated = (uint32)((sint32)row >> 12);
                displacement[2] = (sint16)(rotated);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 center = (uint16)game_progress.frame_buffers.MatrixSpan(anchor)->t[axis];
                uint32 offset = (uint16)displacement[axis];
                actor.pose.pos.component[axis] = (sint16)(center + offset);
            }
            angle = (orbit_angle + 0x80) & 0xfff;
            orbit_angle = angle;
            angle = (uint16)ObjectSlot::Checked(player).state.render.pose.angles.euler.x;
            actor.pose.angles.euler.x = (sint16)angle;
            angle = (uint16)ObjectSlot::Checked(player).state.render.pose.angles.euler.y;
            actor.pose.angles.euler.y = (sint16)angle;
            uint32 result = (uint16)orbit_angle + 0x800;
            actor.pose.angles.euler.z = (sint16)result;
            return result;
        }
    }
    uint32 x = (uint32)actor.pose.pos.xyz.x;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 prev_y = (uint32)actor.prev_pose.pos.xyz.y;
    uint32 prev_x = (uint32)actor.prev_pose.pos.xyz.x;
    uint32 result = AngleFromXY(y - prev_y, x - prev_x) + 0x400;
    actor.pose.angles.euler.z = (sint16)result;
    return result;
}

uint32 PtbugState::AttachPtbug(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007cc8c, "SLUS_008.06");
    ContactPacket &event_packet = slot.contact.Current();
    ContactParticipant collided = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!collided.Matches(player))
        return PackedObjectIdentity::From(player).identity;
    uint32 result = (sint32)mode < 3 ? 1 : 0;
    if (result == 0)
        return result;
    ObjectSlot::Checked(game_progress.level_bindings.player);
    ObjectSlot *previous = player_lifecycle.objects.ptbug;
    if (previous == &slot)
        return result;
    if (previous != 0)
        previous->state.behavior.ptbug.ReleasePtbug();
    player_lifecycle.objects.ptbug = &slot;
    mode = 4;
    ticks = 0;
    return 4;
}
