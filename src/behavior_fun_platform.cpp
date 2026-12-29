#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 TiltingPlatform::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_22");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.platform.Initialize(event_slot, frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.platform.Update(event_slot, game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).state.behavior.platform.Collide(event_slot, game, frame);
            return 1;
        default:
            return 0;
    }
}

void TiltingPlatform::Initialize(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000088, "G3L_22");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = actor.flags;
    uint32 data = actor.custom_data;
    actor.flags = flags | 0x100000;
    static const PlatformSettings defaults = {256, 20, 0, 0};
    const PlatformSettings *source = &defaults;
    if (data != 0)
        source = &LevelPlacement::Checked(actor.placement).Platform();
    else
    {
        data = level_res.Resource(actor.resource)->custom_data;
        if (data != 0)
            source = &PlatformSettings::FromLevel(data);
    }
    const PlatformSettings &settings = *source;
    tilt_limit = settings.tilt_limit;
    speed_limit = settings.speed_limit;
    idle_amplitude = settings.amplitude;
    repeat = settings.direction == 0;
    direction[0] = settings.direction != -1;
    direction[1] = direction[0];
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint16 ray_end[4];
    uint16 ray_start[3];
    ray_start[0] = (uint16)(x);
    ray_end[0] = (uint16)(x);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    ray_start[1] = (uint16)(y);
    ray_end[1] = (uint16)(y);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    initial_z = (uint16)z;
    ray_end[2] = (uint16)(z);
    z = (uint16)actor.pose.pos.xyz.z;
    ray_start[2] = (uint16)(z + 128);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    col_state.TraceObjectTerrain(terrain, ray_end, ray_start, event_slot, frame);
}

uint32 TiltingPlatform::MovePath(ObjectSlot *event_slot, uint32 path, sint16 (&output)[4], uint32 channel)
{
    FUNCTION_MARKER(0x000001cc, "G3L_22");
    if (channel >= 2)
        abort();
    PathCursor *cursor = &cursors[channel];
    uint32 mode = direction[channel];
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 data = actor.custom_data;
    const PathChannel *track;
    if (mode == 0)
    {
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffbff;
        track = &PathChannel::FromLevel(path);
        track->SeekEnd(cursor, channel);
    }
    else
        track = &PathChannel::FromLevel(path);
    if (mode == 1)
    {
        if (cursor->Advance(track) == 0)
        {
            if (repeat != 0)
            {
                cursor->Retreat(track);
                direction[channel] = 2;
            }
            else
            {
                uint32 flags = actor.flags;
                actor.flags = flags & 0xfffffbff;
                direction[channel] = 0;
                if (data != 0)
                    LevelPlacement::Checked(actor.placement).Platform().direction = -1;
            }
        }
    }
    else if (mode == 2)
    {
        if (cursor->Retreat(track) == 0)
        {
            uint32 flags = actor.flags;
            actor.flags = flags & 0xfffffbff;
            cursor->Advance(track);
            direction[channel] = 1;
        }
    }
    if ((sint16)cursor->seg == 0)
    {
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffbff;
    }
    return cursor->Interpolate(track, output);
}

void TiltingPlatform::Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003a0, "G3L_22");
    uint32 frame = guest_stack - 0xf0;
    uint16 path_yaw = 0;
    uint32 pos_path = ObjectSlot::Checked(event_slot).FindPositionTrack();
    uint32 rot_path = ObjectSlot::Checked(event_slot).FindRotationTrack();
    const LevelPlacement *placement_src = event_slot->state.render.placement;
    bool absolute_pos = placement_src && placement_src->paths != 0;
    if (idle_amplitude > 0 && force[0] == 0 && force[1] == 0 && acceleration_z == 0)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 angle = (uint32)(sint32)(sint16)(random % 4096);
        uint32 cosine = FixedCosine(angle);
        uint32 amplitude = (uint32)idle_amplitude;
        uint32 product = cosine * amplitude;
        if ((sint32)product < 0)
            product += 0xfff;
        uint32 x = (uint32)((sint32)product >> 12);
        uint32 sine = FixedSine(angle);
        amplitude = (uint32)idle_amplitude;
        product = sine * amplitude;
        if ((sint32)product < 0)
            product += 0xfff;
        uint32 y = (uint32)((sint32)product >> 12);
        uint32 bound = amplitude << 1;
        sint32 speed = (sint32)vel_z;
        if ((sint32)(0 - bound) < speed && speed < (sint32)bound)
        {
            force[0] = (uint32)((sint32)(x << 16) >> 11);
            amplitude = (uint32)idle_amplitude;
            force[1] = (uint32)((sint32)(y << 16) >> 11);
            if ((sint32)amplitude < 0)
                amplitude += 127;
            uint32 impulse = (uint32)((sint32)amplitude >> 7) + 1;
            acceleration_z = 0 - (impulse << 12);
        }
    }
    if (pos_path != 0 || rot_path != 0)
    {
        uint32 flags = ObjectSlot::Checked(event_slot).state.render.flags;
        ObjectSlot::Checked(event_slot).state.render.flags = flags | 0x400;
    }
    if (pos_path != 0)
    {
        if (absolute_pos)
        {
            sint16 sample[4];
            if (MovePath(event_slot, pos_path, sample, 0))
            {
                ObjectPose &pose = ObjectSlot::Checked(event_slot).state.render.pose;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    pose.pos.component[axis] = sample[axis];
                }
                if (PathChannel::FromLevel(pos_path).format == 1)
                    pose.frame = sample[3];
            }
        }
        else
        {
            sint16 pos_sample[4];
            if (MovePath(event_slot, pos_path, pos_sample, 0) != 0)
            {
                LevelPlacement *intro = ObjectSlot::Checked(event_slot).state.render.placement;
                uint32 x = (uint16)pos_sample[0];
                uint32 base_x = LevelPlacement::Checked(intro).position[0];
                intro = ObjectSlot::Checked(event_slot).state.render.placement;
                ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.x = (sint16)(base_x + x);
                uint32 base_y = LevelPlacement::Checked(intro).position[1];
                uint32 y = (uint16)pos_sample[1];
                ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.y = (sint16)(base_y + y);
                uint32 base_z = LevelPlacement::Checked(intro).position[2];
                uint32 z = (uint16)pos_sample[2];
                ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z = (sint16)(base_z + z);
            }
        }
    }
    else
        ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z = (sint16)(initial_z);
    if (rot_path != 0)
    {
        sint16 rot_sample[4];
        if (MovePath(event_slot, rot_path, rot_sample, 1) != 0)
            path_yaw = (uint16)rot_sample[2];
    }
    uint32 angle_x = (uint32)angles.xyz.x;
    uint32 old_vx = angular_vel[0];
    uint32 angle_y = (uint32)angles.xyz.y;
    uint32 acceleration_x = (((0 - angle_x) << 5) - (uint32)((sint32)old_vx >> 6)) << 1;
    uint32 old_vy = angular_vel[1];
    uint32 acceleration_y = (((0 - angle_y) << 5) - (uint32)((sint32)old_vy >> 6)) << 1;
    if (player_contact)
        ObjectSlot::Checked(event_slot).UpdatePlatformContact(game, frame);
    uint32 force_x = force[0];
    old_vx = angular_vel[0];
    uint32 limit = (uint32)speed_limit;
    acceleration_x += force_x;
    uint32 force_y = force[1];
    angular_vel[0] = old_vx + acceleration_x;
    old_vy = angular_vel[1];
    uint32 vx = angular_vel[0];
    acceleration_y += force_y;
    angular_vel[1] = old_vy + acceleration_y;
    uint32 positive = limit << 12;
    uint32 negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)vx)
        angular_vel[0] = positive;
    else if ((sint32)vx < (sint32)negative)
        angular_vel[0] = negative;
    limit = (uint32)speed_limit;
    uint32 vy = angular_vel[1];
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)vy)
        angular_vel[1] = positive;
    else if ((sint32)vy < (sint32)negative)
        angular_vel[1] = negative;
    uint32 old_x = tilt[0];
    vx = angular_vel[0];
    uint32 old_y = tilt[1];
    vy = angular_vel[1];
    uint32 new_x = old_x + vx;
    limit = (uint32)tilt_limit;
    uint32 new_y = old_y + vy;
    tilt[0] = new_x;
    tilt[1] = new_y;
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)new_x)
        tilt[0] = positive;
    else if ((sint32)new_x < (sint32)negative)
        tilt[0] = negative;
    limit = (uint32)tilt_limit;
    new_y = tilt[1];
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)new_y)
        tilt[1] = positive;
    else if ((sint32)new_y < (sint32)negative)
        tilt[1] = negative;
    new_x = tilt[0];
    new_y = tilt[1];
    angles.xyz.z = (sint16)0;
    angles.xyz.x = (sint16)((sint32)new_x >> 12);
    angles.xyz.y = (sint16)((sint32)new_y >> 12);
    MATRIX tilt_matrix = {0};
    MATRIX path_matrix = {0};
    MATRIX intro_matrix = {0};
    BuildRotationMatrix(angles.xyz.x, angles.xyz.y, angles.xyz.z, tilt_matrix);
    BuildRotationMatrix(0, 0, path_yaw, path_matrix);
    LevelPlacement *intro = ObjectSlot::Checked(event_slot).state.render.placement;
    const uint16 *src_angles = LevelPlacement::Checked(intro).rotation;
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], intro_matrix);
    MATRIX combined_matrix;
    MulMatrix0(&path_matrix, &tilt_matrix, &combined_matrix);
    MATRIX final_matrix;
    MulMatrix0(&intro_matrix, &combined_matrix, &final_matrix);
    MatrixToEulerAngles(final_matrix, ObjectSlot::Checked(event_slot).state.render.pose.angles.component, 0x15);
    uint32 offset = offset_z;
    uint32 velocity = vel_z;
    uint32 acceleration = acceleration_z;
    uint32 damping = (uint32)((sint32)(0 - offset) >> 4) - (uint32)((sint32)velocity >> 6);
    acceleration += damping;
    offset = offset_z;
    velocity += acceleration;
    vel_z = velocity;
    offset += velocity;
    offset_z = offset;
    uint32 z = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z;
    ObjectSlot::Checked(event_slot).state.render.pose.pos.xyz.z = (sint16)(z + (uint32)((sint32)offset >> 12));
    uint32 contact = player_contact;
    player_contact = 0;
    force[0] = 0;
    force[1] = 0;
    acceleration_z = 0;
    prev_contact = contact;
}

void TiltingPlatform::Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000850, "G3L_22");
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    if ((sint32)event_packet.other_kind != 4)
        return;
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!other.Matches(player))
        return;
    SegmentMatrixSlot matrix = ObjectSlot::Checked(event_slot).state.render.matrices;
    if (matrix.Empty())
        return;
    MATRIX inverse;
    SetMatrixScaleFlag(inverse, 0);
    InvertTransform(inverse, *game_progress.frame_buffers.MatrixSpan(matrix));
    LoadRotationRows(inverse.m);
    SetTransMatrix(&inverse);
    VECTOR transformed;
    sint32 transform_flags;
    RotTrans(&event_packet.point, &transformed, &transform_flags);
    uint32 y = (uint32)transformed.vy;
    force[0] = (0 - y) << 6;
    uint32 x = (uint32)transformed.vx;
    uint32 previous = prev_contact;
    force[1] = x << 6;
    acceleration_z = previous != 0 ? 0xfffff000 : 0xffffc000;
    player_contact = !event_packet.other.Empty();
    ObjectSlot::Checked(event_slot).NotifyPlayerPlatformContact(game, frame);
}
