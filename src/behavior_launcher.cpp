#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

uint32 LauncherState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_70");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).LauncherInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).LauncherUpdate(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).LauncherCollide();
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::LauncherConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x0000007c, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    actor_state.flags = 1;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        uint16 setting = 0;
        if (kind == 0x11 || kind == 0x12 || kind == 0x20)
        {
            const LoadedArchiveFile &file = level_res.file;
            uint32 offset = command.payload - file.address;
            if (!file.data || command.size < 2 || offset > file.bytes || file.bytes - offset < 2)
                abort();
            setting = (uint16)command.parameters[0];
        }
        switch (kind)
        {
            case 0x11:
            {
                actor_state.height = (uint32)(sint16)setting;
                break;
            }
            case 0x12:
            {
                actor_state.speed = setting;
                break;
            }
            case 0x13:
                actor_state.flags = actor_state.flags & 0xfffffffe;
                break;
            case 0x14:
                actor_state.flags = actor_state.flags | 2;
                break;
            case 0x20:
            {
                sint32 value = (sint16)setting;
                actor_state.speed_scale = (uint32)((value * 4096) / 100);
                break;
            }
            case 0x21:
                actor_state.flags = actor_state.flags | 0x10;
                break;
            case 0x97:
                actor_state.flags = actor_state.flags | 0x48;
                break;
            case 5:
                actor_state.flags = actor_state.flags | 0x100;
                break;
        }
    }
}

void ObjectSlot::LauncherInitialize()
{
    FUNCTION_MARKER(0x000001e0, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    actor_state.progress = 0;
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 flags = actor.flags;
    actor.pose.frame = 0;
    actor.flags = flags | 0x800;
    actor.initial_pos.xyz.x = (sint16)x;
    actor.initial_pos.xyz.y = (sint16)y;
    actor.initial_pos.xyz.z = (sint16)z;
    actor_state.height = 0x500;
    actor_state.speed = 0x80;
    actor_state.speed_scale = 0x1000;
    actor_state.step = 4;
    actor_state.travel = 20;
    actor_state.flags = 0;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->LauncherConfigure(commands);
    commands = actor.custom_data;
    this->LauncherConfigure(commands);
    if ((actor_state.flags & 2) != 0)
    {
        actor_state.amplitude = 0x200;
        flags = actor.flags;
        actor.flags = flags & 0xfffff7ff;
    }
    actor_state.initial_speed = actor_state.speed;
    actor_state.mode = 0;
}

void ObjectSlot::LauncherUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002bc, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 flags = actor_state.flags;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    if ((flags & 0x80) != 0)
    {
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        if ((actor.event_flags & 0x10) != 0)
        {
            flags = actor_state.flags;
            actor_state.flags = flags & 0xffffff7f;
            flags = actor.event_flags;
            actor.pose.frame = 0;
            actor.event_flags = flags & 0xffffffef;
        }
    }
    if (actor_state.mode == 0 && (actor_state.flags & 0x30) == 0x30)
    {
        bool activate = (game_progress.mapped_controls[0].buttons.pressed & 0x80) != 0;
        if (!activate)
        {
            uint32 player_flags = ObjectSlot::Checked(player).state.behavior.player.action;
            activate = player_flags == 0x20 || player_flags == 0x80;
        }
        if (activate)
        {
            if (this->LauncherHasBusyPeer() == 0)
            {
                if (motion_state.input_heading != 0 && (actor_state.flags & 0x100) == 0)
                    this->LauncherStartJump();
                else
                    this->LauncherStartLift();
            }
            flags = actor_state.flags;
            if ((flags & 0x40) != 0)
            {
                actor_state.flags = flags | 0x80;
                flags = actor.event_flags;
                actor.pose.frame = 0;
                actor.event_flags = flags & 0xffffffef;
            }
        }
    }
    uint32 depression = actor_state.depression;
    if ((sint32)depression > 0)
    {
        uint32 step = actor_state.step;
        depression -= step;
        actor_state.depression = depression;
        if ((sint32)depression <= 0)
        {
            if ((actor_state.flags & 2) == 0)
            {
                flags = actor.flags;
                actor.flags = flags | 0x800;
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                actor.pose.pos.component[axis] = actor.initial_pos.component[axis];
            }
            actor_state.depression = 0;
        }
        for (uint32 component = 0; component != 3; ++component)
        {
            uint32 amount = actor_state.depression;
            uint32 amplitude = actor_state.amplitude;
            sint32 product = (sint32)(amount * amplitude);
            sint32 divisor = (sint32)actor_state.travel;
            uint32 quotient = divisor == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)((sint64)product / divisor);
            actor.pose.scale.component[component] = (sint16)(quotient + 0x1000);
        }
    }
    uint32 mode = actor_state.mode;
    if (mode == 2)
    {
        flags = ObjectSlot::Checked(player).state.behavior.player.flags;
        ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x40;
        player_lifecycle.asset.runtime.body.speed_scale = (sint16)((uint16)actor_state.speed_scale);
        uint32 count = actor_state.jump_frames;
        actor_state.jump_frames = count + 1;
        motion_state.speed_counter = (sint16)((uint16)motion_state.speed_limit - 1);
        mode = actor_state.mode;
    }
    if (mode == 1)
    {
        sint32 speed = (sint16)actor_state.speed;
        uint32 height = actor_state.height;
        uint32 quotient = speed == 0 ? ((sint32)height < 0 ? 1 : 0xffffffff) : (uint32)((sint64)(sint32)height / speed);
        uint32 terminal = (uint32)speed * (quotient - (uint32)(speed / 32));
        uint32 progress = actor_state.progress;
        bool finished = (sint32)(progress + (uint32)speed) >= (sint32)height;
        uint32 lift = finished ? height - progress : (uint32)speed;
        ObjectTranslation lift_offset = {
            {0, 0, (uint16)lift}
        };
        ObjectEventHandler callback = ObjectSlot::Checked(player).state.render.event_handler;
        if (!callback.Empty())
            callback.Invoke(player, game, 2018, lift_offset, frame);
        if (finished)
        {
            actor_state.mode = 3;
            actor_state.progress = 0;
            flags = ObjectSlot::Checked(player).state.render.flags;
            ObjectSlot::Checked(player).state.render.flags = flags & 0xffbfffff;
        }
        else
        {
            progress = actor_state.progress + lift;
            actor_state.progress = progress;
            if ((sint32)terminal < (sint32)progress)
            {
                sint32 cur_speed = (sint16)actor_state.speed;
                uint32 speed_bits = (uint16)actor_state.speed;
                if (32 < cur_speed)
                    actor_state.speed = (uint16)(speed_bits - 32);
            }
        }
    }
    mode = actor_state.mode;
    if ((sint32)mode >= 2)
    {
        sint32 count = (sint32)actor_state.jump_frames;
        if (count >= 5 || mode != 2)
        {
            bool release = player_lifecycle.QueryCameraMovement(player, frame) != 0;
            if (!release)
                release = (ObjectSlot::Checked(player).state.behavior.player.action & 0x8000) != 0;
            if (release)
            {
                flags = actor.flags;
                actor.flags = flags & 0xfffffbff;
                flags = ObjectSlot::Checked(player).state.behavior.player.flags;
                flags &= 0xffffffbf;
                flags &= 0xfffffbff;
                ObjectSlot::Checked(player).state.behavior.player.flags = flags;
                actor_state.mode = 0;
                actor_state.jump_frames = 0;
            }
        }
    }
    if ((sint32)actor_state.mode > 0)
    {
        uint32 resource = named_res.Get(ResourcePufstar);
        if (resource != 0)
        {
            uint32 effect_res = level_res.Resource(resource)->ModelEntry(0);
            game_progress.effect_pool.SpawnPair(ObjectSlot::Checked(player).state.render.pose.pos.component, effect_res, 10);
        }
    }
    flags = actor_state.flags;
    actor_state.flags = flags & 0xffffffdf;
}

void ObjectSlot::LauncherCollide()
{
    FUNCTION_MARKER(0x0000073c, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    uint32 mode = actor_state.mode;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (mode - 1 < 2 || actor_state.progress != 0)
        return;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    if (!other.Matches(player) || (sint32)event_packet.kind != 5)
        return;
    uint32 primitive = event_packet.primitive;
    if (level_res.CollisionBoxes(primitive, 1)->id != 0)
        return;
    if ((actor_state.flags & 0x10) != 0)
    {
        uint32 flags = ObjectSlot::Checked(player).state.behavior.player.flags;
        ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x200;
        flags = actor_state.flags;
        actor_state.flags = flags | 0x20;
        return;
    }
    bool activate = false;
    if (player_lifecycle.LauncherTimer(&ObjectSlot::Checked(player)) != 0)
        activate = actor_state.flags == 0;
    if (!activate)
        activate = (actor_state.flags & 1) != 0;
    if (activate && this->LauncherHasBusyPeer() == 0)
        this->LauncherStartLift();
}

void ObjectSlot::LauncherPrepare()
{
    FUNCTION_MARKER(0x00000858, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    ObjectSlot *player = game_progress.level_bindings.player;
    actor.flags = flags & 0xfffff7ff;
    if ((actor_state.flags & 8) == 0)
    {
        actor_state.depression = actor_state.travel;
        actor.pose.pos.xyz.x = (sint16)((uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x);
        actor.pose.pos.xyz.y = (sint16)((uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y);
    }
}

uint32 ObjectSlot::LauncherHasBusyPeer()
{
    FUNCTION_MARKER(0x000008b0, "G3L_70");
    LevelPlacement *intro = this->state.render.placement;
    if (intro == 0)
        return 0;
    const PlacementGroup *list = LevelPlacement::Checked(intro).grp;
    if (list == 0)
        return 0;
    const PlacementGroup &grp = *list;
    sint32 count = (sint32)grp.count;
    if (count <= 0)
        return 0;
    sint32 index = 0;
    do
    {
        LevelPlacement *entry = grp.members[index];
        uint32 definition = LevelPlacement::Checked(entry).resource;
        const uint8 *name = level_res.Name(level_res.Resource(definition)->behavior_name);
        if (memcmp(name, "launcher", 8) == 0)
        {
            ObjectSlot *peer = LevelPlacement::Checked(entry).object;
            if (peer != 0)
            {
                uint32 mode = peer->state.behavior.launcher.mode;
                if (mode - 1 < 2)
                    return 1;
                if (peer->state.behavior.launcher.progress != 0)
                    return 1;
            }
        }
        ++index;
    } while (index < count);
    return 0;
}

void ObjectSlot::LauncherStartJump()
{
    FUNCTION_MARKER(0x00000980, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    ObjectSlot::Checked(player);
    actor.flags = flags | 0x400;
    this->LauncherPrepare();
    actor_state.mode = 2;
    flags = ObjectSlot::Checked(player).state.behavior.player.flags;
    uint32 jump = (uint32)player_lifecycle.asset.runtime.tuning.physics.held_gravity;
    ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x400;
    ObjectSlot::Checked(player).state.behavior.player.acceleration[2] = jump;
}

void ObjectSlot::LauncherStartLift()
{
    FUNCTION_MARKER(0x000009e4, "G3L_70");
    LauncherState &actor_state = this->state.behavior.launcher;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    ObjectSlot::Checked(player);
    actor.flags = flags | 0x400;
    this->LauncherPrepare();
    uint32 first_frame = (uint16)player_lifecycle.asset.runtime.tuning.speed.count;
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    uint32 second_frame = (uint16)motion_state.speed_limit;
    motion_state.speed_idx = (sint16)(first_frame - 1);
    motion_state.speed_counter = (sint16)(second_frame - 1);
    actor_state.mode = 1;
    actor_state.speed = actor_state.initial_speed;
    flags = ObjectSlot::Checked(player).state.render.flags;
    ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 0;
    ObjectSlot::Checked(player).state.behavior.player.acceleration[2] = 0;
    ObjectSlot::Checked(player).state.render.flags = flags | 0x400000;
    player_lifecycle.BeginKnockback();
    motion_state.velocity.xyz.x = (sint16)(0);
    motion_state.velocity.xyz.y = (sint16)(0);
    motion_state.velocity.xyz.z = (sint16)(0);
    motion_state.acceleration.xyz.x = (sint16)(0);
    motion_state.acceleration.xyz.y = (sint16)(0);
    motion_state.acceleration.xyz.z = (sint16)(0);
}
