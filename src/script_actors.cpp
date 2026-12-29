#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 ObjectSlot::ScriptSendPlayerThreshold(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016d44, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectEventHandler target = this->state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(this, &game_progress, 0x3f2, command + 4, frame);
    }
    return 3;
}

uint32 ObjectSlot::ScriptSendPlayerSpeedCap(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016d80, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectEventHandler target = this->state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(this, &game_progress, 0x3f3, command + 4, frame);
    }
    return 2;
}

uint32 ObjectSlot::ScriptSendPendingDisplacement(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016de4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectEventHandler target = this->state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(this, &game_progress, 0x7e3, ScriptCommand<PlayerVectorCommand>(command).vector, frame);
    }
    return 3;
}

uint32 GameProgress::ScriptApplyPlayerImpulse(const PlayerVectorCommand &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001725c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    player_lifecycle.ApplyPlayerImpulse(args.vector, frame);
    return 3;
}

uint32 PlacementCommand::ProtectFromRemoval(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x8001847c, "SLUS_008.06");
    uint32 target = placement_reference;
    if (target)
        level_res.Placement(target).ProtectFromRemoval();
    return 2;
}

uint32 PlacementCommand::AllowRemoval(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800184cc, "SLUS_008.06");
    uint32 target = placement_reference;
    if (target)
        level_res.Placement(target).AllowRemoval();
    return 2;
}

uint32 ObjectVisibilityCommand::SetVisibility(ObjectSlot *object, uint32) const
{
    FUNCTION_MARKER(0x8001863c, "SLUS_008.06");
    if (this->use_player != 0)
        object = &player_lifecycle.default_slot;
    uint32 is_enabled = (uint32)this->enabled;
    uint32 flags = ObjectSlot::Checked(object).state.render.flags;
    if (is_enabled != 0)
        flags &= 0xfffff7ff;
    else
        flags |= 0x800;
    ObjectSlot::Checked(object).state.render.flags = flags;
    return 2;
}

uint32 GameProgress::ScriptForceLevelTint(const ScriptToggleCommand &args)
{
    FUNCTION_MARKER(0x80018688, "SLUS_008.06");
    uint32 enabled = args.enabled;
    uint32 flags = this->game_flags;
    if (enabled != 0)
        flags |= 0x80000;
    else
        flags &= 0xfff7ffff;
    this->game_flags = flags;
    return 2;
}

uint32 MorphCommand::ToResource(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x800186dc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 delay_ticks = this->duration;
    uint32 fade_ticks = this->fade;
    uint32 hold_ticks = this->hold;
    uint32 resource = this->target;
    uint32 morph_options = this->options;
    if (resource != 0)
    {
        ObjectSlot *created = ObjectPool::SpawnResourceObject(object, resource, frame);
        uint32 property = (uint32)ObjectSlot::Checked(object).state.render.layer;
        MorphState::Spawn(object, created, (uint16)property, (sint16)delay_ticks, (sint16)fade_ticks, (sint16)hold_ticks, (uint16)morph_options, frame);
    }
    return 4;
}

uint32 ObjectSlot::ScriptSetInstanceOverlay(uint32 command)
{
    FUNCTION_MARKER(0x8001877c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    const ScriptToggleCommand &args = ScriptCommand<ScriptToggleCommand>(command);
    uint32 enabled = args.enabled;
    uint32 flags = actor.render_flags;
    if (enabled != 0)
        flags |= 0x10;
    else
        flags &= 0xffffffef;
    actor.render_flags = flags;
    return 2;
}

uint32 PlayerLifecycle::ScriptContinueTvApproach()
{
    FUNCTION_MARKER(0x800187b0, "SLUS_008.06");
    ObjectSlot *player = &this->default_slot;
    uint32 flags = player->state.behavior.player.ability_flags;
    if ((flags & 0x40) != 0)
        player->state.behavior.player.ability_flags = flags | 0x80;
    return 1;
}

uint32 MorphCommand::ToPlacement(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x800187dc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 placement = this->target;
    uint32 delay_ticks = this->duration;
    uint32 fade_ticks = this->fade;
    uint32 hold_ticks = this->hold;
    uint32 morph_options = this->options;
    ObjectSlot *spawned_object = level_res.Placement(placement).Spawn(frame);
    if (spawned_object != 0)
    {
        uint32 property = (uint32)ObjectSlot::Checked(object).state.render.layer;
        MorphState::Spawn(object, spawned_object, (uint16)property, (sint16)delay_ticks, (sint16)fade_ticks, (sint16)hold_ticks, (uint16)morph_options, frame);
    }
    return 4;
}

uint32 GameProgress::ScriptRequestSwimExit()
{
    FUNCTION_MARKER(0x8001893c, "SLUS_008.06");
    ObjectSlot *player = this->level_bindings.player;
    uint32 state = ObjectSlot::Checked(player).state.behavior.player.mode;
    if (state - 2 < 2)
    {
        uint32 flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
        ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags | 0x100;
    }
    return 1;
}

uint32 PlacementFadeCommand::FadeIn(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80018b1c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement_ref = this->placement;
    if (placement_ref != 0)
    {
        LevelPlacement &entry = level_res.Placement(placement_ref);
        entry.flags &= 0xffffff7f;
        sint32 effect_duration = this->duration;
        if (effect_duration >= 256)
            effect_duration = 255;
        ObjectSlot *object = entry.Spawn(frame);
        if (object != 0)
            object->state.render.StartFade((uint32)effect_duration, 1);
    }
    return 3;
}

uint32 PlacementFadeCommand::FadeOut(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018b90, "SLUS_008.06");
    uint32 placement_ref = this->placement;
    if (placement_ref != 0)
    {
        sint32 effect_duration = this->duration;
        if (effect_duration >= 256)
            effect_duration = 255;
        LevelPlacement &entry = level_res.Placement(placement_ref);
        ObjectSlot *object = entry.object;
        if (object != 0)
            object->state.render.StartFade((uint32)effect_duration, 0);
        else
        {
            entry.flags |= 0x80;
        }
    }
    return 3;
}

uint32 SpawnChunksCommand::SpawnChunks(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80018c00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 remaining = this->count;
    uint32 resource = level_res.FindByName(ScriptSuspensionState::chunk_res_key);
    if (resource != 0)
    {
        while (remaining != 0)
        {
            ObjectPool::SpawnResourceObject(object, resource, frame);
            --remaining;
        }
    }
    return 2;
}

uint32 PlayerLifecycle::ScriptRequestMountExit(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800188e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    ObjectSlot *mount = this->objects.mount;
    if (mount != 0)
    {
        ObjectEventHandler target = mount->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(mount, &game_progress, 0x7eb, PackedObjectIdentity::From(player), frame);
    }
    return 1;
}

uint32 PlayerLifecycle::ScriptRemoveSpitPower()
{
    FUNCTION_MARKER(0x80018ad4, "SLUS_008.06");
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    ObjectSlot *linked = this->objects.powerup;
    if (linked != 0)
        linked->RemoveSpitPower();
    return 1;
}

uint32 GameProgress::ScriptAwardLevelPickup(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018980, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *reward = this->AwardLevelPickup(this, frame);
    if (reward != 0)
    {
        ObjectEventHandler target = reward->state.render.event_handler;
        if (!target.Empty())
        {
            target.Invoke(reward, this, 0x7ee, 0, frame);
        }
    }
    return 1;
}

uint32 GameProgress::ScriptAwardExtraLife(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018cc4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 count = this->lives + 1;
    this->lives = count;
    if (count == 100)
        this->lives = 99;
    uint32 resource = named_res.Get(ResourceGexhead);
    ObjectPool::SpawnResourceObject(this->level_bindings.player, resource, frame);
    return 1;
}
