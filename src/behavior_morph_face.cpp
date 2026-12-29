#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

static uint32 MorphFaceDistanceSquared(const ObjectPose &face, const ObjectPose &player)
{
    uint32 distance = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 delta = ((sint16)(face.pos.component[axis] - player.pos.component[axis]));
        distance += delta * delta;
    }
    return distance;
}

uint32 MorphFaceState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_04");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).MorphFaceInitialize();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).MorphFaceUpdate();
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).MorphFaceCollide(game, frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::MorphFaceConfigure(uint32 properties)
{
    FUNCTION_MARKER(0x0000007c, "G3L_04");
    MaskedBehavior &behavior = this->state.behavior.masked;
    MorphFaceState &actor_state = behavior.morph_face;
    LevelCommandCursor command(properties);
    if (properties == 0)
        return;
    actor_state.hide_between_cycles = (sint16)(0);
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 1)
        {
            if ((sint16)command.size >= 4)
            {
                uint32 value = (uint32)command.parameters[0];
                actor_state.activation_squared = value * value;
                value = (uint32)command.parameters[1];
                actor_state.release_squared = value * value;
            }
        }
        else if (kind == 0x22)
            actor_state.hide_between_cycles = (sint16)(1);
        else if (kind == 0x23)
        {
            actor_state.period = (sint16)((uint16)command.parameters[0]);
        }
        else if (kind == 0x24)
        {
            actor_state.offset = (sint16)((uint16)command.parameters[0]);
        }
    }
}

void ObjectSlot::MorphFaceInitialize()
{
    FUNCTION_MARKER(0x00000188, "G3L_04");
    MaskedBehavior &behavior = this->state.behavior.masked;
    MorphFaceState &actor_state = behavior.morph_face;
    actor_state.activation_squared = 0x19c990;
    actor_state.release_squared = 0xa62b10;
    actor_state.period = (sint16)(60);
    actor_state.offset = (sint16)(0);
    actor_state.hide_between_cycles = (sint16)(0);
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    this->MorphFaceConfigure(level_res.Resource(resource)->custom_data);
    this->MorphFaceConfigure(actor.custom_data);
    uint32 desc = LevelPlacement::Checked(actor.placement).resource;
    const LevelModel &model = level_res.Model(level_res.Resource(desc)->ModelEntry(0));
    sint32 count = (sint16)model.vertex_count;
    if (count > 0)
    {
        ModelVertex *vertices = level_res.Vertices(model.vertices, (uint32)count);
        for (sint32 index = 0; index < count; ++index)
        {
            vertices[index].normal = 0x5d;
        }
    }
    actor.flags = actor.flags | 0x100000;
    actor_state.sound = 0;
    actor_state.reserved_0c = (sint16)(0);
    resource = actor.resource;
    actor_state.last_frame = (sint16)((uint16)level_res.Resource(resource)->AnimationAt(0).frame_count - 1);
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 distance = MorphFaceDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
    sint32 threshold = (sint32)actor_state.activation_squared;
    if (threshold >= (sint32)distance)
    {
        uint32 offset = (uint32)actor_state.offset;
        uint32 tick = game_progress.pacing.render_frames;
        uint32 period = (uint32)actor_state.period;
        uint32 numerator = tick + offset;
        uint32 phase = period == 0 ? numerator : numerator % period;
        if (actor_state.last_frame >= (sint32)phase)
        {
            behavior.mode = 2;
            actor.pose.frame = (sint16)phase;
        }
        else
        {
            behavior.mode = 1;
            if (actor_state.hide_between_cycles != 0)
                actor.flags = actor.flags | 0x800;
            behavior.masks.spheres = 0xffffffff;
            uint32 flags = actor.event_flags;
            behavior.masks.boxes = 0;
            behavior.masks.faces = 0;
            actor.event_flags = flags | 0x20000000;
        }
        actor_state.countdown = (sint16)((uint16)actor_state.period - phase);
    }
    else
    {
        behavior.mode = 0;
        if (actor_state.hide_between_cycles != 0)
            actor.flags = actor.flags | 0x800;
        behavior.masks.spheres = 0xffffffff;
        uint32 flags = actor.event_flags;
        behavior.masks.boxes = 0;
        behavior.masks.faces = 0;
        actor.event_flags = flags | 0x20000000;
    }
}

void ObjectSlot::MorphFaceUpdate()
{
    FUNCTION_MARKER(0x00000440, "G3L_04");
    MaskedBehavior &behavior = this->state.behavior.masked;
    MorphFaceState &actor_state = behavior.morph_face;
    ObjectRenderState &actor = this->state.render;
    uint32 mode = behavior.mode;
    if (mode == 0)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        uint32 distance = MorphFaceDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
        sint32 threshold = (sint32)actor_state.activation_squared;
        if (threshold >= (sint32)distance)
        {
            uint32 offset = (uint32)actor_state.offset;
            uint32 tick = game_progress.pacing.render_frames;
            uint32 period = (uint32)actor_state.period;
            behavior.mode = 1;
            uint32 numerator = tick + offset;
            sint32 hidden = actor_state.hide_between_cycles;
            uint32 phase = period == 0 ? numerator : numerator % period;
            if (hidden != 0)
                actor.flags = actor.flags | 0x800;
            behavior.masks.spheres = 0xffffffff;
            uint32 flags = actor.event_flags;
            behavior.masks.boxes = 0;
            behavior.masks.faces = 0;
            actor.event_flags = flags | 0x20000000;
            actor_state.countdown = (sint16)((uint16)actor_state.period - phase);
        }
    }
    else if (mode == 1)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        uint32 distance = MorphFaceDistanceSquared(actor.pose, ObjectSlot::Checked(player).state.render.pose);
        sint32 threshold = (sint32)actor_state.release_squared;
        if (threshold < (sint32)distance)
            behavior.mode = 0;
        else
        {
            uint32 next = (uint16)actor_state.countdown - 1;
            actor_state.countdown = (sint16)(next);
            if ((sint16)next <= 0)
            {
                behavior.mode = 2;
                actor.pose.frame = 0;
                uint32 period = (uint16)actor_state.period;
                sint32 hidden = actor_state.hide_between_cycles;
                actor_state.countdown = (sint16)(period);
                if (hidden != 0)
                    actor.flags = actor.flags & 0xfffff7ff;
                actor.event_flags = actor.event_flags & 0xdfffffff;
            }
        }
    }
    else if (mode == 2)
    {
        sint32 current = actor.pose.frame;
        sint32 last = actor_state.last_frame;
        if (current == last)
        {
            actor.pose.frame = 0;
            behavior.mode = 1;
            sint32 hidden = actor_state.hide_between_cycles;
            actor_state.reserved_0c = (sint16)(0);
            if (hidden != 0)
                actor.flags = actor.flags | 0x800;
            behavior.masks.spheres = 0xffffffff;
            uint32 flags = actor.event_flags;
            behavior.masks.boxes = 0;
            behavior.masks.faces = 0;
            actor.event_flags = flags | 0x20000000;
        }
        else
        {
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 next = (uint16)actor_state.countdown - 1;
            actor_state.countdown = (sint16)(next);
            if ((sint16)next <= 0)
            {
                actor.pose.frame = 0;
                actor_state.countdown = (sint16)((uint16)actor_state.period);
            }
        }
    }
    uint32 handle = actor_state.sound;
    if (handle != 0)
    {
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
            actor_state.sound = 0;
        else
        {
            handle = actor_state.sound;
            this->state.render.UpdateSpatialSound(handle, 0, 100, 7500);
        }
    }
}

void ObjectSlot::MorphFaceCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000768, "G3L_04");
    uint32 frame = guest_stack - 0x18;
    ContactPacket &event_packet = this->contact.Current();
    if ((sint32)event_packet.other_kind != 1)
        return;
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (other.Matches(player))
        player_lifecycle.ReceiveHit(this, game, frame);
}
