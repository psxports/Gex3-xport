#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ObjectSlot::InitializeObjectGenerator()
{
    FUNCTION_MARKER(0x80065a6c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 result = actor.flags | 0x100800;
    uint32 desc = actor.custom_data;
    TimedGeneratorState &generator = this->state.behavior.timed_generator;
    actor.flags = result;
    generator.waiting = 0;
    generator.transform = 0;
    generator.children = 0;
    if (desc == 0)
        return result;
    const TimedGeneratorSettings &settings = TimedGeneratorSettings::FromLevel(desc);
    uint32 end = settings.initial_delay;
    if (end != 0 && (settings.flags & 4) == 0)
        generator.waiting = 1;
    else
    {
        uint32 delay = settings.delay;
        generator.timer = delay;
    }
    uint32 flags = settings.flags;
    result = flags & 2;
    if ((flags & 1) != 0 && result != 0)
    {
        EffectTransform *transform = game_progress.effect_pool.AllocateTransform();
        result = transform != 0 ? transform->links.address : 0;
        generator.transform = transform;
    }
    return result;
}

uint32 ObjectSlot::UpdateObjectGenerator(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065b18, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x28;
    uint32 desc = actor.custom_data;
    TimedGeneratorState &generator = this->state.behavior.timed_generator;
    uint32 resource = desc != 0 ? level_res.FindByName(TimedGeneratorSettings::FromLevel(desc).res_name) : level_res.FindByOptionalName(desc + 8);
    if (desc == 0 || resource == 0)
        return this->StartDestruction(0, 0, frame);
    const TimedGeneratorSettings &settings = TimedGeneratorSettings::FromLevel(desc);
    uint32 mode = generator.waiting;
    if (mode == 1)
    {
        uint32 result = generator.timer + 1;
        generator.timer = result;
        uint32 end = settings.initial_delay;
        if (result == end)
        {
            result = settings.delay;
            generator.timer = result;
            generator.waiting = 0;
        }
        return result;
    }
    uint32 timer = generator.timer + 1;
    generator.timer = timer;
    uint32 delay = settings.delay;
    if ((sint32)timer < (sint32)delay)
        return 1;
    generator.timer = 0;
    if (settings.run_script != 0)
    {
        uint32 sequence = settings.sequence;
        if (sequence != 0)
            script_suspension.RunObjectScript(this, sequence + 4, frame);
    }
    uint32 flags = settings.flags;
    if ((flags & 1) != 0)
    {
        uint32 binding = this->FindPaths(0);
        EffectTransform *storage = generator.transform;
        uint32 entry = level_res.Resource(resource)->ModelEntry(0);
        return game_progress.effect_pool.SpawnPathPair(binding, entry, storage);
    }
    ObjectSlot *created = ObjectPool::SpawnResourceObject(this, resource, frame);
    if (created == 0)
        return 0;
    ObjectSlot &spawned_slot = *created;
    ObjectRenderState &child = spawned_slot.state.render;
    child.event_flags |= 0x10000000;
    child.event_handler = level_code_registry.FindBehavior((const uint8 *)"generic_");
    spawned_slot.DispatchInitialization(frame);
    flags = settings.flags;
    if ((flags & 4) != 0)
    {
        uint32 notified = generator.notified;
        if (notified == 0)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            generator.notified = 1;
            ObjectEventHandler target = player->state.render.event_handler;
            if (!target.Empty())
            {
                uint32 payload = settings.initial_delay;
                target.Invoke(player, game, 0x7df, payload, frame);
            }
        }
    }
    uint32 count = generator.children;
    generator.children = count + 1;
    flags = actor.flags;
    uint32 result = flags | 0x400;
    actor.flags = result;
    return result;
}

uint32 TimedGeneratorState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800659b0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).InitializeObjectGenerator();
            return 3;
        case 2:
            ObjectSlot::Checked(event_slot).UpdateObjectGenerator(game, frame);
            return 3;
        case 9:
            TimedGeneratorState::HandleCommand(event_slot, payload);
            return 3;
        case 16:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            TimedGeneratorState &state = slot.state.behavior.timed_generator;
            uint32 timer = state.children - 1;
            state.children = timer;
            if ((sint32)timer <= 0)
            {
                state.children = 0;
                ObjectRenderState &actor = slot.state.render;
                uint32 flags = actor.flags;
                actor.flags = flags & 0xfffffbff;
            }
            return 3;
        }
        default:
            return 0;
    }
}

void TimedGeneratorState::HandleCommand(ObjectSlot *event_slot, uint32 payload)
{
    FUNCTION_MARKER(0x80065d14, "SLUS_008.06");
    if (payload == 0)
        ObjectSlot::Checked(event_slot).RequestRemoval();
}
