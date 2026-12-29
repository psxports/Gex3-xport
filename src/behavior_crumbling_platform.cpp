#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 CrumblingPlatformState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_37");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).CrumblingPlatformInitialize(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).CrumblingPlatformUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).CrumblingPlatformCollide(game, frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::CrumblingPlatformInitialize(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000088, "G3L_37");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = this->state.render;
    uint32 data = actor.custom_data;
    uint32 flags = actor.flags;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor.flags = (flags & 0xfffffbff) | 0x100000;
    CrumblingPlatformState &actor_state = this->state.behavior.crumbling_platform;
    if (data == 0)
    {
        uint32 resource = actor.resource;
        data = level_res.Resource(resource)->custom_data;
    }
    const CrumblingPlatformSettings defaults = {256, 20, 0, 60};
    actor_state.settings = data ? CrumblingPlatformSettings::FromLevel(data) : defaults;
    actor_state.timer = 0;
    actor_state.forward = 1;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint16 ray_end[4];
    uint16 ray_start[3];
    ray_start[0] = (uint16)(x);
    ray_end[0] = (uint16)(x);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    ray_start[1] = (uint16)(y);
    ray_end[1] = (uint16)(y);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor_state.rest_z = (sint16)z;
    ray_end[2] = (uint16)(z);
    z = (uint16)actor.pose.pos.xyz.z;
    ray_start[2] = (uint16)(z + 128);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    col_state.TraceObjectTerrain(terrain, ray_end, ray_start, this, frame);
}

uint32 ObjectSlot::CrumblingPlatformMovePath()
{
    FUNCTION_MARKER(0x000001a4, "G3L_37");
    CrumblingPlatformState &actor_state = this->state.behavior.crumbling_platform;
    uint32 path = this->FindPositionTrack();
    if (path == 0)
        return 0;
    sint16 sample[4];
    const PathChannel *track = &PathChannel::FromLevel(path);
    const sint16 *point;
    if (actor_state.forward != 0)
        point = actor_state.cursor.SampleForward(track, sample);
    else
        point = actor_state.cursor.SampleBackward(track, sample);
    if (point == 0)
    {
        uint32 direction = actor_state.forward == 0 ? 1 : 0;
        actor_state.forward = direction;
        if (direction != 0)
            point = actor_state.cursor.SampleForward(track, sample);
        else
            point = actor_state.cursor.SampleBackward(track, sample);
        if (point == 0)
            return 0;
    }
    ObjectRenderState &actor = this->state.render;
    actor.pose.pos.xyz.x = point[0];
    actor.pose.pos.xyz.y = point[1];
    uint32 z = (uint16)point[2];
    actor.pose.pos.xyz.z = (sint16)z;
    return 1;
}

void ObjectSlot::CrumblingPlatformUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000280, "G3L_37");
    uint32 frame = guest_stack - 0xd8;
    CrumblingPlatformState &actor_state = this->state.behavior.crumbling_platform;
    const sint16 reference_angles[3] = {0, 0, 0};
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    if ((level_res.Resource(resource)->event_flags & 0x2000) != 0)
        this->state.render.PlayAnimationSounds();
    if ((actor.flags & 0x800) != 0)
    {
        actor.pose.pos.xyz.z = actor_state.rest_z;
        uint32 next = (uint16)actor_state.timer - 1;
        actor_state.timer = (sint16)next;
        if ((sint16)next <= 0)
        {
            actor_state.timer = 0;
            actor.pose.animation = 2;
            uint32 flags = actor.flags;
            actor.pose.frame = 0;
            actor.flags = flags & 0xfffff7ff;
        }
    }
    else
    {
        uint32 sel = actor.pose.animation;
        if (sel == 1)
        {
            resource = actor.resource;
            uint32 rest_z = (uint16)actor_state.rest_z;
            sint32 length = level_res.Resource(resource)->LevelAnimationFrames((sint32)sel);
            uint32 next = (uint16)actor.pose.frame + 1;
            actor.pose.pos.xyz.z = (sint16)rest_z;
            actor.pose.frame = (sint16)next;
            if ((sint16)next >= length)
            {
                actor_state.timer = actor_state.settings.respawn_delay;
                uint32 flags = actor.flags;
                actor.pose.animation = 2;
                actor.pose.frame = 0;
                actor.flags = flags | 0x800;
                return;
            }
        }
        else if (sel == 2)
        {
            resource = actor.resource;
            uint32 rest_z = (uint16)actor_state.rest_z;
            sint32 length = level_res.Resource(resource)->LevelAnimationFrames((sint32)sel);
            uint32 next = (uint16)actor.pose.frame + 1;
            actor.pose.pos.xyz.z = (sint16)rest_z;
            actor.pose.frame = (sint16)next;
            if ((sint16)next >= length)
            {
                uint32 flags = actor.flags;
                actor.pose.animation = 0;
                actor.pose.frame = 0;
                actor.flags = flags & 0xfffffbff;
            }
        }
        else if (this->CrumblingPlatformMovePath() == 0)
            actor.pose.pos.xyz.z = actor_state.rest_z;
    }
    if (actor_state.settings.amplitude > 0 && actor_state.force[0] == 0 && actor_state.force[1] == 0 && actor_state.vertical_force == 0)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 angle = (uint32)(sint32)(sint16)(random % 4096);
        uint32 cosine = FixedCosine(angle);
        uint32 amplitude = (uint32)actor_state.settings.amplitude;
        uint32 product = cosine * amplitude;
        if ((sint32)product < 0)
            product += 0xfff;
        uint32 x = (uint32)((sint32)product >> 12);
        uint32 sine = FixedSine(angle);
        amplitude = (uint32)actor_state.settings.amplitude;
        product = sine * amplitude;
        if ((sint32)product < 0)
            product += 0xfff;
        uint32 y = (uint32)((sint32)product >> 12);
        uint32 bound = amplitude << 1;
        sint32 speed = (sint32)actor_state.vertical_vel;
        if ((sint32)(0 - bound) < speed && speed < (sint32)bound)
        {
            actor_state.force[0] = (uint32)((sint32)(x << 16) >> 11);
            amplitude = (uint32)actor_state.settings.amplitude;
            actor_state.force[1] = (uint32)((sint32)(y << 16) >> 11);
            if ((sint32)amplitude < 0)
                amplitude += 127;
            uint32 impulse = (uint32)((sint32)amplitude >> 7) + 1;
            actor_state.vertical_force = 0 - (impulse << 12);
        }
    }
    uint32 angle_x = (uint32)actor_state.angles.xyz.x;
    uint32 old_vx = actor_state.velocity[0];
    uint32 angle_y = (uint32)actor_state.angles.xyz.y;
    uint32 acceleration_x = (((0 - angle_x) << 5) - (uint32)((sint32)old_vx >> 6)) << 1;
    uint32 old_vy = actor_state.velocity[1];
    uint32 acceleration_y = (((0 - angle_y) << 5) - (uint32)((sint32)old_vy >> 6)) << 1;
    this->UpdatePlatformContact(game, frame);
    uint32 force_x = actor_state.force[0];
    old_vx = actor_state.velocity[0];
    uint32 limit = (uint32)actor_state.settings.speed_limit;
    acceleration_x += force_x;
    uint32 force_y = actor_state.force[1];
    actor_state.velocity[0] = old_vx + acceleration_x;
    old_vy = actor_state.velocity[1];
    uint32 vx = actor_state.velocity[0];
    acceleration_y += force_y;
    actor_state.velocity[1] = old_vy + acceleration_y;
    uint32 positive = limit << 12;
    uint32 negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)vx)
        actor_state.velocity[0] = positive;
    else if ((sint32)vx < (sint32)negative)
        actor_state.velocity[0] = negative;
    limit = (uint32)actor_state.settings.speed_limit;
    uint32 vy = actor_state.velocity[1];
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)vy)
        actor_state.velocity[1] = positive;
    else if ((sint32)vy < (sint32)negative)
        actor_state.velocity[1] = negative;
    uint32 old_x = actor_state.tilt[0];
    vx = actor_state.velocity[0];
    uint32 old_y = actor_state.tilt[1];
    vy = actor_state.velocity[1];
    uint32 new_x = old_x + vx;
    limit = (uint32)actor_state.settings.tilt_limit;
    uint32 new_y = old_y + vy;
    actor_state.tilt[0] = new_x;
    actor_state.tilt[1] = new_y;
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)new_x)
        actor_state.tilt[0] = positive;
    else if ((sint32)new_x < (sint32)negative)
        actor_state.tilt[0] = negative;
    limit = (uint32)actor_state.settings.tilt_limit;
    new_y = actor_state.tilt[1];
    positive = limit << 12;
    negative = (0 - limit) << 12;
    if ((sint32)positive < (sint32)new_y)
        actor_state.tilt[1] = positive;
    else if ((sint32)new_y < (sint32)negative)
        actor_state.tilt[1] = negative;
    new_x = actor_state.tilt[0];
    new_y = actor_state.tilt[1];
    actor_state.angles.xyz.z = 0;
    actor_state.angles.xyz.x = (sint16)((sint32)new_x >> 12);
    actor_state.angles.xyz.y = (sint16)((sint32)new_y >> 12);
    MATRIX tilt_matrix;
    SetMatrixScaleFlag(tilt_matrix, 0);
    BuildRotationMatrix(actor_state.angles.xyz.x, actor_state.angles.xyz.y, actor_state.angles.xyz.z, tilt_matrix);
    MATRIX reference_matrix;
    SetMatrixScaleFlag(reference_matrix, 0);
    BuildRotationMatrix(reference_angles[0], reference_angles[1], reference_angles[2], reference_matrix);
    LevelPlacement *intro = actor.placement;
    MATRIX intro_matrix;
    SetMatrixScaleFlag(intro_matrix, 0);
    const uint16 *src_angles = LevelPlacement::Checked(intro).rotation;
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], intro_matrix);
    MATRIX combined_matrix;
    MATRIX world_matrix;
    MulMatrix0(&reference_matrix, &tilt_matrix, &combined_matrix);
    MulMatrix0(&intro_matrix, &combined_matrix, &world_matrix);
    MatrixToEulerAngles(world_matrix, actor.pose.angles.component, 0x15);
    uint32 offset = actor_state.vertical_offset;
    uint32 velocity = actor_state.vertical_vel;
    uint32 acceleration = actor_state.vertical_force;
    uint32 damping = (uint32)((sint32)(0 - offset) >> 4) - (uint32)((sint32)velocity >> 6);
    acceleration += damping;
    offset = actor_state.vertical_offset;
    velocity += acceleration;
    actor_state.vertical_vel = velocity;
    offset += velocity;
    actor_state.vertical_offset = offset;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + (uint32)((sint32)offset >> 12));
    uint32 col = actor_state.player_contact;
    actor_state.player_contact = 0;
    actor_state.force[0] = 0;
    actor_state.force[1] = 0;
    actor_state.vertical_force = 0;
    actor_state.prev_contact = col;
}

void ObjectSlot::CrumblingPlatformCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000774, "G3L_37");
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = this->contact.Current();
    CrumblingPlatformState &actor_state = this->state.behavior.crumbling_platform;
    if ((sint32)event_packet.other_kind != 4)
        return;
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!other.Matches(player))
        return;
    ObjectRenderState &actor = this->state.render;
    SegmentMatrixSlot matrix = actor.matrices;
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
    actor_state.force[0] = (0 - y) << 6;
    uint32 x = (uint32)transformed.vx;
    uint32 previous = actor_state.prev_contact;
    actor_state.force[1] = x << 6;
    actor_state.vertical_force = previous != 0 ? 0xfffff000 : 0xffffc000;
    actor_state.player_contact = !event_packet.other.Empty();
    this->NotifyPlayerPlatformContact(game, frame);
    if (actor.pose.animation == 0)
    {
        uint32 flags = actor.flags;
        actor.pose.animation = 1;
        actor.pose.frame = 0;
        actor.flags = flags | 0x400;
    }
}
