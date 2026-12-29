#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

uint32 BoingerState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_52");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).BoingerInitialize();
            return 3;
        case 2:
            ObjectSlot::Checked(event_slot).BoingerUpdate(game, frame);
            return 3;
        case 3:
            ObjectSlot::Checked(event_slot).BoingerCollide();
            return 3;
        case 9:
            ObjectSlot::Checked(event_slot).BoingerConfigure(event_data.value ? &ScriptCommand<uint8>(event_data.value) : 0);
            return 3;
        default:
            return 0;
    }
}

static uint32 BoingerTriangle(uint32 value)
{
    FUNCTION_MARKER(0x000000a0, "G3L_52");
    uint32 product = value * (value + 1);
    return (sint32)product >> 1;
}

void ObjectSlot::BoingerInitialize()
{
    FUNCTION_MARKER(0x000000b4, "G3L_52");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 data = level_res.Resource(resource)->custom_data;
    uint32 override_data = actor.custom_data;
    BoingerState &actor_state = this->state.behavior.boinger;
    if (override_data != 0)
        data = override_data;
    const BoingerSettings *settings = data ? &BoingerSettings::FromLevel(data) : 0;
    for (uint32 index = 0; index < 2; ++index)
    {
        BoingerJump &jump = actor_state.jumps[index];
        if (settings)
        {
            const BoingerSettings::Jump &source = settings->jumps[index];
            uint32 divisor = BoingerTriangle(source.duration >> 1);
            uint32 numerator = source.height << 8;
            jump.acceleration = divisor == 0 ? 0xffffffff : numerator / divisor;
            jump.launch_speed = (jump.acceleration * source.duration) >> 1;
            jump.animation = source.animation;
            jump.duration = source.duration;
            sint32 maximum = player_lifecycle.asset.runtime.tuning.speed.count;
            if ((sint32)jump.animation >= maximum)
                jump.animation = (uint16)((uint16)maximum - 1);
        }
        else
        {
            uint32 divisor = BoingerTriangle(225);
            jump.animation = 7;
            jump.duration = 450;
            jump.acceleration = divisor == 0 ? 0xffffffff : 0x190000 / divisor;
            jump.launch_speed = jump.acceleration * 225;
        }
    }
    if (settings)
        actor_state.script = settings->script;
    actor_state.speed = actor_state.jumps[0].acceleration >> 8;
    LevelPlacement *intro = actor.placement;
    actor.pose.animation = 1;
    uint32 flags = LevelPlacement::Checked(intro).flags;
    actor_state.enabled = (flags & 0x800) != 0 ? 0 : 1;
}

void ObjectSlot::BoingerUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000258, "G3L_52");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    uint32 anim_id = actor.pose.animation;
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 anim_count = level_res.Resource(resource)->anim_count;
    BoingerState &actor_state = this->state.behavior.boinger;
    if ((sint32)anim_id < anim_count)
    {
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        if ((actor.event_flags & 0x10) != 0)
            actor.RequestAnimation(1, 0);
    }
    uint32 mode = actor_state.mode;
    if (mode == 1)
    {
        player = &player_lifecycle.default_slot;
        actor_state.mode = 0;
        uint32 flags = player->state.behavior.player.action;
        actor_state.selection = (flags & 0xa0) != 0 ? 1 : 0;
        player = &player_lifecycle.default_slot;
        bool accepted = player_lifecycle.HasJumpOrBounceAction(player) != 0;
        if (!accepted)
        {
            uint32 selection = actor_state.selection;
            player = &player_lifecycle.default_slot;
            uint32 speed = actor_state.jumps[selection].launch_speed;
            ObjectEventHandler target = player->state.render.event_handler;
            uint32 result = 0;
            if (!target.Empty())
                result = target.Invoke(player, game, 1004, speed >> 8, frame);
            accepted = result == 3;
        }
        if (!accepted)
            return;
        uint32 selection = actor_state.selection;
        player = &player_lifecycle.default_slot;
        ObjectEventHandler target = player->state.render.event_handler;
        uint32 sel_anim = actor_state.jumps[selection].animation;
        if (!target.Empty())
            target.Invoke(player, game, 1005, sel_anim, frame);
        selection = actor_state.selection;
        uint32 acceleration = actor_state.jumps[selection].acceleration;
        player = &player_lifecycle.default_slot;
        uint32 speed = acceleration >> 8;
        actor_state.speed = speed;
        target = player->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(player, game, 1006, speed, frame);
        actor_state.mode = 2;
        this->state.render.RequestAnimation(0, 0);
        selection = actor_state.selection;
        actor_state.remaining = (sint16)(actor_state.jumps[selection].duration);
        actor.flags = actor.flags | 0x400;
        selection = actor_state.selection;
        uint32 script = actor_state.script;
        uint32 initial_speed = actor_state.jumps[selection].launch_speed;
        actor_state.grace = 5;
        actor_state.accumulated = initial_speed;
        if (script != 0)
        {
            player = &player_lifecycle.default_slot;
            script_suspension.RunObjectScript(player, script + 4, frame);
        }
        return;
    }
    if (mode != 2)
        return;
    sint32 grace = actor_state.grace;
    uint32 grace_bits = (uint16)actor_state.grace;
    if (grace != 0)
    {
        actor_state.grace = (sint16)(grace_bits - 1);
        uint32 flags = player_lifecycle.asset.runtime.events.flags;
        if ((flags & 1) != 0)
            player_lifecycle.asset.runtime.events.flags = flags & 0xfffffffe;
    }
    uint32 counter = (uint16)actor_state.remaining;
    grace = actor_state.grace;
    actor_state.remaining = (sint16)(counter - 1);
    if (grace == 0 && (player_lifecycle.asset.runtime.movement.flags & 0x80) != 0)
        actor_state.remaining = 0;
    if (actor_state.remaining == 0)
    {
        uint32 flags = actor.flags;
        actor_state.mode = 0;
        actor.flags = flags & 0xfffffbff;
        return;
    }
    uint32 selection = actor_state.selection;
    uint32 accumulated = actor_state.accumulated;
    uint32 acceleration = actor_state.jumps[selection].acceleration;
    player = &player_lifecycle.default_slot;
    accumulated -= acceleration;
    actor_state.accumulated = accumulated;
    uint32 actual_speed = player->state.behavior.player.velocity[2];
    uint32 speed = actor_state.speed;
    uint32 adjusted = accumulated;
    if ((sint32)adjusted < 0)
        adjusted += 0xff;
    uint32 expected = (uint32)((sint32)adjusted >> 8);
    if (actual_speed + speed != expected)
    {
        uint32 correction = accumulated - (actual_speed << 8);
        if ((sint32)correction < 0)
            correction += 0xff;
        actor_state.speed = (uint32)((sint32)correction >> 8);
    }
    player = &player_lifecycle.default_slot;
    speed = actor_state.speed;
    ObjectEventHandler target = player->state.render.event_handler;
    target.Invoke(this, game, 1006, speed, frame);
    selection = actor_state.selection;
    player = &player_lifecycle.default_slot;
    uint32 sel_anim = actor_state.jumps[selection].animation;
    target = player->state.render.event_handler;
    target.Invoke(this, game, 1005, sel_anim, frame);
}

void ObjectSlot::BoingerCollide()
{
    FUNCTION_MARKER(0x000005ec, "G3L_52");
    BoingerState &actor_state = this->state.behavior.boinger;
    uint32 enabled = actor_state.enabled;
    if (enabled == 0 || actor_state.mode != 0)
        return;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!other.Matches(player))
        return;
    ContactClasses classes;
    event_packet.Classify(classes);
    if ((sint8)classes.recipient <= 0)
        actor_state.mode = 1;
}

void ObjectSlot::BoingerConfigure(const uint8 *enabled_val)
{
    FUNCTION_MARKER(0x0000065c, "G3L_52");
    BoingerState &actor_state = this->state.behavior.boinger;
    if (enabled_val)
        actor_state.enabled = *enabled_val;
    else
        actor_state.enabled = actor_state.enabled == 0 ? 1 : 0;
    uint32 enabled = actor_state.enabled;
    LevelPlacement &intro = LevelPlacement::Checked(this->state.render.placement);
    uint32 flags = intro.flags;
    intro.flags = enabled != 0 ? flags & 0xfffff7ff : flags | 0x800;
}
