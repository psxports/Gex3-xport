#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 ObjectRenderState::ProcessRemovalSounds()
{
    FUNCTION_MARKER(0x8003742c, "SLUS_008.06");
    uint32 desc = this->resource;
    uint32 result = level_res.Resource(desc)->event_flags & 0x1000;
    if (result == 0)
        return result;
    uint32 flags = this->event_flags;
    this->event_flags = flags | 0x100000;
    UpdateObjectSounds();
    flags = this->event_flags;
    if ((flags & 0x2000) == 0)
        return 0xffffdfff;
    uint32 handle = this->sounds.timed_handle;
    this->event_flags = flags & 0xffffdfff;
    result = audio_state.StopEffect(handle);
    this->sounds.timed_handle = 0;
    return result;
}

uint32 ObjectRenderState::StepAnimationBack()
{
    FUNCTION_MARKER(0x8003763c, "SLUS_008.06");
    uint32 desc = this->resource;
    uint32 result = level_res.Resource(desc)->anims;
    if (result == 0)
        return result;
    result = (uint16)this->pose.frame - 1;
    this->pose.frame = (sint16)result;
    result <<= 16;
    if ((sint32)result < 0)
    {
        desc = this->resource;
        uint32 index = this->pose.animation;
        result = (uint16)level_res.Resource(desc)->AnimationAt(index).frame_count - 1;
        this->pose.frame = (sint16)result;
    }
    return result;
}

uint32 ObjectSlot::RequestRemoval()
{
    FUNCTION_MARKER(0x8002a9ac, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 flags = actor.flags;
    uint32 properties = actor.render_flags;
    actor.flags = (flags | 0x10) & 0xfffffbff;
    if ((properties & 0x200) == 0)
        actor.ProcessNonDestructionRemovalSounds();
    return MarkObjectForRemoval();
}

uint32 ObjectSlot::RunDestructionScriptOnce(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800374a4, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x20;
    uint32 result = actor.event_flags & 0x04000000;
    if (result == 0)
    {
        RunEventScript(0x40000, frame);
        result = actor.event_flags | 0x04000000;
        actor.event_flags = result;
    }
    return result;
}

uint32 ObjectSlot::PrepareDestruction(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800376a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    state.render.ProcessRemovalSounds();
    RunDestructionScriptOnce(frame);
    return state.render.StepAnimationBack();
}

uint32 ObjectSlot::FinishDestruction(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800376d8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    LevelPlacement *intro = state.render.placement;
    if (intro != 0)
    {
        uint32 flags = LevelPlacement::Checked(intro).flags;
        if ((flags & 4) != 0)
            SpawnCounterEffect(frame);
    }
    return RequestRemoval();
}

uint32 ObjectSlot::StartDestruction(uint32 selector, uint32 random_range, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038798, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x28;
    uint32 flags = actor.render_flags;
    uint32 desc = actor.resource;
    actor.render_flags = flags | 0x200;
    PrepareDestruction(frame);
    LevelPlacement *intro = actor.placement;
    if (intro != 0)
    {
        uint32 intro_flags = LevelPlacement::Checked(intro).flags;
        LevelPlacement::Checked(intro).flags = intro_flags | 0x10;
    }
    if (random_range != 0)
    {
        sint32 random = (sint32)game_random.Next();
        sint32 divisor = (sint32)(random_range + 1);
        sint32 remainder;
        if (divisor == 0)
            remainder = random;
        else if ((uint32)random == 0x80000000 && divisor == -1)
            remainder = 0;
        else
            remainder = random % divisor;
        selector += (uint32)remainder;
    }
    uint32 res_flags = level_res.Resource(desc)->event_flags;
    if ((res_flags & 8) == 0)
        return BeginDestructionEffects(selector, frame);
    collectibles.Scatter(*this, res_flags & 8, frame);
    return FinishDestruction(frame);
}

uint32 ObjectRenderState::ProcessNonDestructionRemovalSounds()
{
    FUNCTION_MARKER(0x8003772c, "SLUS_008.06");
    return ProcessRemovalSounds();
}

uint32 ObjectSlot::ScatterAndRemove(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038864, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x18;
    uint32 flags = actor.render_flags;
    actor.render_flags = flags | 0x200;
    uint32 carry = PrepareDestruction(frame);
    LevelPlacement *linked = actor.placement;
    if (linked != 0)
    {
        LevelPlacement &placement = LevelPlacement::Checked(linked);
        carry = placement.flags | 0x10;
        placement.flags = carry;
    }
    collectibles.Scatter(*this, carry, frame);
    return FinishDestruction(frame);
}
