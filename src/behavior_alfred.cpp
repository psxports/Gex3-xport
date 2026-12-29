#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "psx.h"

uint32 AlfredState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_57");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.alfred.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.alfred.Update(event_slot, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).state.behavior.alfred.Collide(event_slot);
            return 1;
        case 8:
        case 9:
        case 2020:
        {
            AlfredState &state = ObjectSlot::Checked(event_slot).state.behavior.alfred;
            state.activated = 1;
            state.timer = 0;
            return 1;
        }
        default:
            return 0;
    }
}

void AlfredState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000000b0, "G3L_57");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x31)
        {
            uint32 angle = (uint32)command.parameters[0] << 12;
            sint64 product = (sint64)(sint32)angle * (sint32)0x91a2b3c5;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + angle;
            uint32 quotient = (uint32)((sint32)sum >> 11) - (uint32)((sint32)angle >> 31);
            turn_step = (sint16)quotient;
        }
        else if (kind == 0xa9)
        {
            voice_key = command.parameters[0];
        }
        else if (kind == 0x25)
        {
            script = command.parameters.ScriptAddress();
        }
    }
}

void AlfredState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000018c, "G3L_57");
    voice_key = 0;
    turn_step = 0x5b;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    script = 0;
    uint32 commands = level_res.Resource(resource)->custom_data;
    Configure(commands);
    commands = actor.custom_data;
    Configure(commands);
    mode = 0;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    rots[0].selector = 14;
    rots[0].z = 0;
    rots[0].y = 0;
    rots[0].x = 0;
    rots[1].selector = 0xffff;
    activated = 0;
    resource = actor.resource;
    uint32 model = level_res.ModelTable(*level_res.Resource(resource), 1)[0];
    level_res.Model(model).SetUnitTextureDuration();
    uint32 flags = actor.flags;
    actor.tex_time = 0;
    actor.flags = flags | 0x80;
}

void AlfredState::FacePlayer(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000023c, "G3L_57");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    const ObjectRenderState &target = player_lifecycle.default_slot.state.render;
    sint32 x = (sint16)(target.pose.pos.xyz.x - actor.pose.pos.xyz.x);
    sint32 y = (sint16)(target.pose.pos.xyz.y - actor.pose.pos.xyz.y);
    uint32 angle = AngleFromXY((uint32)y, (uint32)x);
    uint32 rotated = (angle + 0x400) << 16;
    uint32 step = (uint32)turn_step;
    StepTowardAngle(ObjectSlot::Checked(event_slot).state.render.pose.angles.euler.z, (uint32)((sint32)rotated >> 16), step);
}

uint32 AlfredState::SpeechFrame(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000031c, "G3L_57");
    uint32 phase = voice_stream.phase;
    uint32 count = voice_stream.buffer[4];
    if (phase != 3 || voice_stream.mode != 2 || count == 0)
        return 0;
    ObjectSlot::Checked(event_slot).state.render.rot_commands.Bind(rots);
    uint32 now = game_progress.pacing.elapsed_fields;
    uint32 start = voice_stream.started_field;
    uint32 index = ((now - start) >> 1) + 1;
    if ((sint32)index < 0)
        index = 0;
    if ((sint32)index >= (sint32)count)
        index = count - 1;
    uint32 glyph = voice_stream.buffer[5 + index];
    rots[0].x = (sint16)(glyph << 2);
    return 1;
}

void AlfredState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003b4, "G3L_57");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    if (mode == 0)
    {
        FacePlayer(event_slot);
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        if (activated == 0)
            return;
        if (voice_stream.CanPlay() != 0)
        {
            mode = 1;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
            uint32 key = (uint32)voice_key;
            voice_stream.Request(key, 2);
            speaking = 0;
            return;
        }
        if (timer == 0)
        {
            if (script != 0)
                script_suspension.RunObjectScript(&ObjectSlot::Checked(event_slot), script + 4, frame);
        }
        ++timer;
        if ((sint16)timer >= 31)
            activated = 0;
    }
    else if (mode == 1)
    {
        FacePlayer(event_slot);
        ObjectSlot::Checked(event_slot).state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
        uint32 active = SpeechFrame(event_slot);
        sint32 previous = speaking;
        if (previous != 0)
        {
            if (active == 0)
            {
                mode = 0;
                rots[0].x = 0;
                activated = 0;
            }
        }
        else if (active != 0)
        {
            if (script != 0)
                script_suspension.RunObjectScript(&ObjectSlot::Checked(event_slot), script + 4, frame);
        }
        speaking = (uint16)active;
    }
}

void AlfredState::Collide(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000524, "G3L_57");
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactParticipant other = event_packet.other;
    ContactClasses classes;
    event_packet.Classify(classes);
    if (activated != 0)
        return;
    if (!other.Matches(&player_lifecycle.default_slot))
        return;
    uint32 other_class = classes.other;
    if (other_class - 6 >= 4)
        return;
    uint32 recipient_class = classes.recipient;
    if (recipient_class == 9 || recipient_class - 3 < 3)
    {
        activated = 1;
        timer = 0;
    }
}
