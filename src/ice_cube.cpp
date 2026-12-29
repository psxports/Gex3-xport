#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "psx_gte.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ObjectSlot::SpawnIceCube(uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082648, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 resource = named_res.Get(ResourceIcecube);
    if (resource == 0)
        return 0;
    const ContactPacket *contact = this->contact.current;
    ObjectSlot *created = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (created == 0)
        return 0;
    ObjectState &created_state = created->state;
    IceCubeState &cube = created_state.behavior.ice_cube;
    cube.attached = this;
    ObjectRenderState &original = state.render;
    LevelPlacement *placement = original.placement;
    if (placement != 0 && (placement->flags & 0x4000) != 0)
        selector = 0;
    cube.selector = selector;
    cube.saved_handler = original.event_handler;
    uint32 coord = (uint32)original.pose.pos.xyz.z;
    cube.saved_z = coord;
    uint32 scale = (uint32)original.pose.scale.xyz.z;
    cube.saved_scale = scale;
    uint32 mask = original.EnabledCategoryMask();
    cube.categories = mask;
    uint32 created_desc = created_state.render.resource;
    uint32 created_idx = (uint32)created_state.render.model_idx;
    uint32 desc = original.resource;
    uint32 index = (uint32)original.model_idx;
    uint32 created_model = level_res.Resource(created_desc)->ModelEntry(created_idx);
    uint32 model = level_res.Resource(desc)->ModelEntry(index);
    uint32 created_extent = (uint32)level_res.Model(created_model).radius;
    uint32 extent = (uint32)level_res.Model(model).radius;
    uint32 numerator = created_extent << 12;
    uint32 ratio;
    if (extent == 0)
        ratio = (sint32)numerator < 0 ? 1u : 0xffffffff;
    else
        ratio = (uint32)((sint32)numerator / (sint32)extent);
    if ((sint32)ratio >= 0x1001)
        ratio = 0x1000;
    scale = (uint32)original.pose.scale.xyz.z;
    uint32 product = ratio * scale;
    if ((sint32)product < 0)
        product += 0xfff;
    scale = (uint32)((sint32)product >> 12);
    this->ReplaceEventHandler(ObjectEventHandler::None(), frame);
    ObjectRenderState &frozen = state.render;
    uint32 x = (uint32)frozen.pose.pos.xyz.x;
    uint32 prev_x = (uint32)frozen.prev_pose.pos.xyz.x;
    frozen.pose.scale.xyz.x = (sint16)scale;
    frozen.pose.scale.xyz.y = (sint16)scale;
    frozen.pose.scale.xyz.z = (sint16)scale;
    cube.velocity[0] = x - prev_x;
    uint32 y = (uint32)frozen.pose.pos.xyz.y;
    uint32 prev_y = (uint32)frozen.prev_pose.pos.xyz.y;
    cube.velocity[2] = 100;
    const ObjectRenderState &player = player_lifecycle.default_slot.state.render;
    cube.velocity[1] = y - prev_y;
    y = (uint16)frozen.pose.pos.xyz.y;
    uint32 player_y = (uint16)player.pose.pos.xyz.y;
    uint32 player_x = (uint16)player.pose.pos.xyz.x;
    x = (uint16)frozen.pose.pos.xyz.x;
    uint32 dir_x = 0;
    uint32 dir_y = 0;
    if (contact != 0)
    {
        const ContactPacket &event_packet = *contact;
        dir_x = (uint32)(uint16)event_packet.delta.vx;
        dir_y = (uint32)(uint16)event_packet.delta.vy;
    }
    uint32 delta_y = (uint32)(sint32)(sint16)(y - player_y);
    uint32 delta_x = (uint32)(sint32)(sint16)(player_x - x);
    dir_x = (uint32)(sint32)(sint16)dir_x;
    dir_y = (uint32)(sint32)(sint16)dir_y;
    uint32 dot = delta_y * dir_x + delta_x * dir_y;
    cube.turn = (sint32)dot > 0 ? 100u : 0xffffff9c;
    return PackedObjectIdentity::From(created).identity;
}

uint32 IceCubeState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_00");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).IceCubeInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).IceCubeUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).IceCubeCollide(game, frame);
            return 1;
        case 8:
            if ((ObjectSlot::Checked(event_slot).state.render.event_flags & 2) == 0)
                ObjectSlot::Checked(event_slot).IceCubeBreak(game, 3, frame);
            return 1;
        case 2013:
            ObjectSlot::Checked(event_slot).IceCubeRestore();
            return 1;
        case 4:
        {
            uint32 restored_z = ObjectSlot::Checked(event_slot).IceCubeDetach();
            ObjectSlot::Checked(event_slot).state.behavior.ice_cube.sound.StopPlayback(restored_z);
            ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
            return 1;
        }
        default:
            return 0;
    }
}

void ObjectSlot::IceCubeInitialize()
{
    FUNCTION_MARKER(0x00000120, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    cube.gravity = 0xfffffff6;
    actor.pose.scale.xyz.x = (sint16)0x1900;
    actor.pose.scale.xyz.y = (sint16)0x1900;
    actor.pose.scale.xyz.z = (sint16)0x1900;
    cube.attached = 0;
    actor.prev_pose.pos.xyz.x = (sint16)x;
    actor.prev_pose.pos.xyz.y = (sint16)y;
    actor.prev_pose.pos.xyz.z = (sint16)z;
    cube.lifetime = 300;
    cube.sound.sound = 0x90f;
    cube.sound.volume = 100;
    cube.selector = 0;
    cube.saved_handler = ObjectEventHandler::None();
    cube.saved_z = 0;
    cube.saved_scale = 0;
    cube.categories = 0;
    cube.pushed = 0;
    cube.sound_request = 0;
    cube.sound.handle = 0;
    cube.sound.pitch = 0;
    cube.sound.radius = 0x157c;
    cube.sound.flags = 0;
}

void ObjectSlot::IceCubeRestore()
{
    FUNCTION_MARKER(0x000001a4, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint16)actor.prev_pose.pos.xyz.x;
    uint32 y = (uint16)actor.prev_pose.pos.xyz.y;
    uint32 z = (uint16)actor.prev_pose.pos.xyz.z;
    cube.lifetime = 300;
    actor.pose.pos.xyz.x = (sint16)x;
    actor.pose.pos.xyz.y = (sint16)y;
    actor.pose.pos.xyz.z = (sint16)z;
}

uint32 ObjectSlot::IceCubeDetach()
{
    FUNCTION_MARKER(0x000001c8, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    ObjectSlot *attached = cube.attached;
    actor.flags = flags & 0xfffffbff;
    ObjectSlot &frozen = ObjectSlot::Checked(attached);
    flags = frozen.state.render.flags;
    frozen.state.render.flags = flags & 0xfffffbff;
    uint32 mask = cube.categories;
    frozen.ClearCategoryFlags(mask);
    frozen.state.render.event_handler = cube.saved_handler;
    frozen.state.render.pose.scale.xyz.x = (sint16)((uint16)cube.saved_scale);
    frozen.state.render.pose.scale.xyz.y = (sint16)((uint16)cube.saved_scale);
    frozen.state.render.pose.scale.xyz.z = (sint16)((uint16)cube.saved_scale);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    frozen.state.render.pose.pos.xyz.z = (sint16)(z);
    return z;
}

void ObjectSlot::IceCubeUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000274, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    uint32 frame = guest_stack - 0x40;
    uint32 resource = ObjectSlot::Checked(cube.attached).state.render.resource;
    uint32 request = (uint32)(sint16)cube.sound_request;
    uint32 name = level_res.Resource(resource)->name;
    ObjectRenderState &actor = this->state.render;
    cube.sound.UpdatePlayback(&actor, request);
    uint32 flags = actor.flags;
    actor.flags = flags | 0x400;
    ObjectSlot &frozen = ObjectSlot::Checked(cube.attached);
    flags = frozen.state.render.flags;
    frozen.state.render.flags = flags | 0x400;
    uint32 lifetime = cube.lifetime - 1;
    cube.lifetime = lifetime;
    if ((sint32)lifetime <= 0)
    {
        uint32 x = (uint16)actor.pose.pos.xyz.x;
        uint16 ray_end[4];
        uint16 ray_start[3];
        ray_end[0] = (uint16)(x);
        ray_start[0] = (uint16)(x);
        uint32 y = (uint16)actor.pose.pos.xyz.y;
        ray_end[1] = (uint16)(y);
        ray_start[1] = (uint16)(y);
        uint32 z = (uint16)actor.pose.pos.xyz.z;
        ray_start[2] = (uint16)(z + 0x100);
        z = (uint16)actor.pose.pos.xyz.z;
        ray_end[2] = (uint16)(z - 0x100);
        bool myth = memcmp(level_res.Name(name), "myth____", 8) == 0;
        bool ground = false;
        if (!myth)
        {
            const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
            ground = col_state.TraceObjectTerrain(terrain, ray_end, ray_start, this, frame) != 0;
        }
        if (ground)
        {
            uint32 restored_z = this->IceCubeDetach();
            cube.sound.StopPlayback(restored_z);
            this->StartDestruction(0, 0, frame);
        }
        else
            this->IceCubeBreak(game, 0, frame);
        return;
    }
    uint32 velocity = cube.velocity[2];
    uint32 gravity = cube.gravity;
    velocity += gravity;
    cube.velocity[2] = velocity;
    if ((sint32)velocity < -128)
        velocity = 0xffffff80;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    cube.velocity[2] = velocity;
    uint32 dy = (uint16)cube.velocity[1];
    actor.prev_pose.pos.xyz.z = (sint16)z;
    uint32 dx = (uint16)cube.velocity[0];
    actor.prev_pose.pos.xyz.y = (sint16)y;
    actor.pose.pos.xyz.y = (sint16)(y + dy);
    uint32 dz = (uint16)cube.velocity[2];
    actor.prev_pose.pos.xyz.x = (sint16)x;
    actor.pose.pos.xyz.x = (sint16)(x + dx);
    z = (uint16)actor.pose.pos.xyz.z;
    uint32 moved_x = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.z = (sint16)(z + dz);
    frozen.state.render.pose.pos.xyz.x = (sint16)(moved_x);
    frozen.state.render.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y);
    z = (uint16)actor.pose.pos.xyz.z;
    frozen.state.render.pose.pos.xyz.z = (sint16)(z + 37);
    uint32 mask = cube.categories;
    frozen.SetCategoryFlags(mask);
    uint32 yaw = (uint16)actor.pose.angles.euler.z;
    uint32 turn = (uint16)cube.turn;
    yaw += turn;
    actor.pose.angles.euler.z = (sint16)yaw;
    frozen.state.render.pose.angles.euler.z = (sint16)(yaw);
    turn = cube.turn;
    if (turn != 0)
        cube.turn = (sint32)turn < 0 ? turn + 1 : turn - 1;
    cube.sound_request = 0;
}

void ObjectSlot::IceCubeBreak(GameProgress *game, uint32 pieces, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004bc, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    uint32 frame = guest_stack - 0x28;
    uint32 resource = level_res.FindByName((const uint8 *)"chunky__");
    this->IceCubeDetach();
    ObjectSlot *attached = cube.attached;
    ObjectSlot &attached_recipient = ObjectSlot::Checked(attached);
    ObjectEventHandler callback = attached_recipient.state.render.event_handler;
    uint32 handled = 0;
    if (!callback.Empty())
        handled = callback.Invoke(&attached_recipient, game, 19, 0, frame);
    uint32 release_result;
    if (handled != 0)
        release_result = handled;
    else
    {
        uint32 remaining = pieces - 1;
        if (resource != 0 && remaining != 0xffffffff)
        {
            do
            {
                attached = cube.attached;
                ObjectPool::SpawnResourceObject(attached, resource, frame);
                --remaining;
            } while (remaining != 0xffffffff);
        }
        ObjectSlot &released = ObjectSlot::Checked(cube.attached);
        uint32 flags = released.state.render.event_flags;
        released.state.render.event_flags = flags | 4;
        release_result = released.ScatterAndRemove(frame);
    }
    cube.sound.StopPlayback(release_result);
    this->StartDestruction(0, 0, frame);
}

void ObjectSlot::IceCubeCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000005b4, "G3L_00");
    IceCubeState &cube = this->state.behavior.ice_cube;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    ContactParticipant other = event_packet.other;
    ObjectSlot::Checked(player);
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    if (other.Matches(player))
    {
        sint32 original_kind = (sint32)event_packet.other_kind;
        if (original_kind != 1)
            return;
        uint32 surface = event_packet.other_prim;
        if (level_res.ContactSphere(surface).id != 0)
            return;
        uint32 y = (uint32)actor.pose.pos.xyz.y;
        uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
        uint32 x = (uint32)actor.pose.pos.xyz.x;
        uint32 player_x = (uint32)player->state.render.pose.pos.xyz.x;
        uint32 heading = AngleFromXY(y - player_y, x - player_x);
        uint32 facing = (uint16)motion_state.heading.requested;
        uint32 angle_bits = (heading + 0x400 - facing) & 0xfff;
        if (angle_bits >= 0x800)
            angle_bits |= 0xf000;
        if ((sint32)event_packet.other_kind == original_kind)
        {
            sint32 angle = (sint16)angle_bits;
            if (angle < 0)
                angle = -angle;
            if (angle > 0x300)
                return;
        }
        if (motion_state.speed_idx < 3)
            return;
        sint32 abs_x = (sint32)event_packet.delta.vx;
        sint32 abs_z = (sint32)event_packet.delta.vz;
        if (abs_x < 0)
            abs_x = -abs_x;
        sint32 abs_y = (sint32)event_packet.delta.vy;
        if (abs_z < 0)
            abs_z = -abs_z;
        if (abs_y < 0)
            abs_y = -abs_y;
        if (abs_x > abs_y)
        {
            sint32 swap = abs_x;
            abs_x = abs_y;
            abs_y = swap;
        }
        if (abs_y > abs_z)
        {
            sint32 swap = abs_y;
            abs_y = abs_z;
            abs_z = swap;
        }
        if (abs_x > abs_y)
        {
            sint32 swap = abs_x;
            abs_x = abs_y;
            abs_y = swap;
        }
        uint32 mag = (uint32)((30 * abs_z + 12 * abs_y + 9 * abs_x) >> 5);
        uint32 angle = (uint32)motion_state.heading.requested - 0x400;
        ObjectTranslation push;
        uint32 cosine = FixedCosine(angle);
        uint32 product = cosine * mag;
        push.axis[0] = (uint16)((sint32)product >> 12);
        angle = (uint32)motion_state.heading.requested - 0x400;
        uint32 sine = FixedSine(angle);
        product = sine * mag;
        uint32 dx = push.axis[0];
        push.axis[2] = 0;
        push.axis[1] = (uint16)((sint32)product >> 12);
        x = (uint16)actor.pose.pos.xyz.x;
        actor.pose.pos.xyz.x = (sint16)(x + dx);
        y = (uint16)actor.pose.pos.xyz.y;
        uint32 dy = push.axis[1];
        actor.pose.pos.xyz.y = (sint16)(y + dy);
        this->state.render.TranslateSegmentMatrices(push);
        ObjectEventHandler callback = ObjectSlot::Checked(player).state.render.event_handler;
        if (!callback.Empty())
        {
            callback.Invoke(player, game, 1005, 3, frame);
            callback = ObjectSlot::Checked(player).state.render.event_handler;
            if (!callback.Empty())
                callback.Invoke(player, game, 1007, 0, frame);
        }
        uint32 pushed = cube.pushed;
        cube.sound_request = 1;
        if (pushed != 0)
        {
            cube.pushed = 0;
            event_packet.delta.vx = (sint16)push.axis[0];
            event_packet.delta.vy = (sint16)push.axis[1];
        }
        else
        {
            event_packet.delta.vx = 0;
            event_packet.delta.vy = 0;
            event_packet.delta.vz = 0;
        }
        return;
    }
    uint32 saved_z_delta = (uint32)(uint16)event_packet.delta.vz;
    if (!other.Empty())
    {
        const ObjectRenderState &partner = other.RequireSlot().state.render;
        uint32 resource = partner.resource;
        if (resource != 0)
        {
            uint32 name = level_res.Resource(resource)->behavior_name;
            bool other_cube = memcmp(level_res.Name(name), "icecube_", 8) == 0;
            if (other_cube)
            {
                uint32 pair = event_packet.Kinds();
                if (pair == 0x20001)
                {
                    event_packet.delta.vx = 0;
                    event_packet.delta.vy = 0;
                    pair = event_packet.Kinds();
                }
                if (pair == 0x10002)
                    event_packet.delta.vz = 0;
                pair = event_packet.Kinds();
                if (pair == 0x10001)
                {
                    sint32 vertical = (sint32)event_packet.delta.vz;
                    if (vertical < 0)
                        vertical = -vertical;
                    if (vertical >= 9)
                    {
                        event_packet.delta.vx = 0;
                        event_packet.delta.vy = 0;
                        event_packet.delta.vz = 0;
                    }
                }
            }
            else
            {
                resource = partner.resource;
                name = level_res.Resource(resource)->name;
                bool spit = memcmp(level_res.Name(name), "gxspiti_", 8) == 0;
                if (spit)
                {
                    uint32 x = (uint16)actor.prev_pose.pos.xyz.x;
                    uint32 y = (uint16)actor.prev_pose.pos.xyz.y;
                    uint32 z = (uint16)actor.prev_pose.pos.xyz.z;
                    actor.pose.pos.xyz.x = (sint16)x;
                    actor.pose.pos.xyz.y = (sint16)y;
                    actor.pose.pos.xyz.z = (sint16)z;
                    return;
                }
            }
        }
    }
    uint32 kind = (uint32)(uint16)event_packet.other_kind;
    if (kind - 2 < 2)
    {
        sint32 vx = (sint32)cube.velocity[0];
        cube.velocity[2] = 0;
        if (vx > 0)
            cube.velocity[0] = vx < 6 ? 0 : (uint32)vx - 5;
        vx = (sint32)cube.velocity[0];
        if (vx < 0)
            cube.velocity[0] = vx < -5 ? (uint32)vx + 5 : 0;
        sint32 vy = (sint32)cube.velocity[1];
        if (vy > 0)
        {
            cube.velocity[1] = vy < 6 ? 0 : (uint32)vy - 5;
            vy = (sint32)cube.velocity[1];
        }
        if (vy < 0)
            cube.velocity[1] = vy < -5 ? (uint32)vy + 5 : 0;
    }
    sint32 dx = (sint32)event_packet.delta.vx;
    if (dx < 0)
        dx = -dx;
    bool pushed = dx >= 9;
    if (!pushed)
    {
        sint32 dy = (sint32)event_packet.delta.vy;
        if (dy < 0)
            dy = -dy;
        pushed = dy >= 9;
    }
    if (pushed)
        cube.pushed = 1;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 offset_x = (uint32)(uint16)event_packet.delta.vx;
    actor.pose.pos.xyz.x = (sint16)(x + offset_x);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 offset_y = (uint32)(uint16)event_packet.delta.vy;
    actor.pose.pos.xyz.y = (sint16)(y + offset_y);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 offset_z = (uint32)(uint16)event_packet.delta.vz;
    actor.pose.pos.xyz.z = (sint16)(z + offset_z);
    this->state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
    event_packet.delta.vz = (sint16)saved_z_delta;
}
