#include <stdio.h>
#include <stdlib.h>

#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "archive_queue.h"
#include "level_code_registry.h"

// event 2017 has a distinct payload for each projectile handler
static void CheckProjectileHandler(ObjectEventHandler target, NativeLevelEvent expected)
{
    const LevelCodeBinding *binding = target.Binding();
    if (!binding || !binding->definition || binding->definition->native_event != expected)
        abort();
}

uint32 PongballLaunch::Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const
{
    CheckProjectileHandler(target, PongballState::HandleEvent);
    projectile.state.behavior.pongball.Launch(&projectile, *this);
    return 1;
}

uint32 WakballLaunch::Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const
{
    CheckProjectileHandler(target, WakballState::HandleEvent);
    projectile.state.behavior.wakball.Launch(&projectile, *this);
    return 1;
}

uint32 TrackerLaunch::Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const
{
    CheckProjectileHandler(target, TrackerState::HandleEvent);
    projectile.state.behavior.tracker.Configure(*this);
    return 1;
}

// preserve original handler numbers for script fields and saved references
static const uint32 builtin_event_tokens[ObjectEventHandler::level_module] = {0, 0x8003774c, 0x8003acfc, 0x80045cac, 0x8005a2c8, 0x80063bb4, 0x800647a4, 0x800659b0, 0x80065d54, 0x8006b8cc, 0x80076450, PlayerLifecycle::event_handler, 0x8007c5d8, 0x80080610, 0x8008095c, 0x80081c84, 0x800836b0, 0x80084e1c};

ObjectEventHandler ObjectEventHandler::Resolve(uint32 token)
{
    for (uint32 i = 0; i < level_module; ++i)
    {
        if (builtin_event_tokens[i] == token)
        {
            ObjectEventHandler handler = {(Kind)i, 0};
            return handler;
        }
    }
    LevelEventEntry *entry = level_code_registry.FindActiveEntry(token);
    if (!entry)
        DispatchFailure("state event", token);
    ObjectEventHandler handler = {level_module, entry};
    return handler;
}

uint32 ObjectEventHandler::Token() const
{
    return kind == level_module ? MemPack::origin + entry->offset : builtin_event_tokens[kind];
}

uint32 ObjectEventHandler::Invoke(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack) const
{
    if ((message == 17 || message == 1008 || message == 2018 || message == 2019) != (data.translation != 0))
        abort();
    uint32 payload = data.value;
    switch (kind)
    {
        case on_destroy:
            return DestructionState::HandleEvent(event_slot, message, guest_stack);
        case on_generic_object:
            return GenericObjectState::HandleEvent(event_slot, game, message, data, guest_stack);
        case on_collectible:
            return collectibles.HandleEvent(event_slot, game, message, payload, guest_stack);
        case on_costume_change:
            return CostumeChange::HandleEvent(event_slot, message);
        case on_timed_tex:
            return ObjectSlot::HandleTimedTextureEvent(event_slot, message);
        case on_parent_contact:
            return ObjectSlot::HandleParentContactEvent(event_slot, game, message, guest_stack);
        case on_generator:
            return TimedGeneratorState::HandleEvent(event_slot, game, message, payload, guest_stack);
        case on_level_tv:
            return LevelTvState::HandleEvent(event_slot, message, guest_stack);
        case on_morph:
            return MorphState::HandleEvent(event_slot, message);
        case on_power_tv:
            return PowerTvState::HandleEvent(event_slot, game, message, data, guest_stack);
        case on_player:
            return player_lifecycle.HandleEvent(event_slot, game, message, data, guest_stack);
        case on_ptbug:
            return PtbugState::HandleEvent(event_slot, message, payload);
        case on_r_remote:
            return RedRemoteState::HandleEvent(event_slot, game, message, guest_stack);
        case on_pickup_effect:
            return PickupEffect::HandleEvent(event_slot, message, guest_stack);
        case on_spit_power:
            return SpitPowerState::HandleEvent(event_slot, message, guest_stack);
        case on_stars:
            return StarsState::HandleEvent(event_slot, message);
        case on_end_tv:
            return EndTvState::HandleEvent(event_slot, game, message, guest_stack);
        default:
        {
            const LevelCodeBinding *found = Binding();
            if (found)
            {
                LevelCodeBinding binding = *found;
                return binding.Invoke(event_slot, game, message, data, guest_stack);
            }
#ifndef NDEBUG
            fprintf(stderr, "G3 unresolved state event target %08X\n", (unsigned int)Token());
#endif
            abort();
        }
    }
}

uint32 DispatchFailure(const char *operation, uint32 target)
{
    {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved %s target %08X\n", operation, (unsigned int)target);
#endif
    }
    abort();
}

sint32 NativeMainEvent(void)
{
    return IgnoreMainEvent();
}

sint32 NativeClockEvent(void)
{
    game_progress.clock.OnCounter();
    return 0;
}

sint32 NativeAudioEvent(void)
{
    return (sint32)audio_state.Tick();
}
