#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"

uint32 ObjectSlot::ScaleDestructibleObject(uint32 strength, uint32 radius)
{
    FUNCTION_MARKER(0x80037824, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    sint32 x = actor.pose.scale.xyz.x;
    uint32 factor = strength * 41;
    sint32 scaled_x = (sint32)((uint32)x * factor) >> 12;
    sint32 next_x = scaled_x < 16 ? 16 : scaled_x;
    sint32 y = actor.pose.scale.xyz.y;
    uint32 product_y = (uint32)y * factor;
    actor.pose.scale.xyz.x = (sint16)((uint32)next_x);
    sint32 scaled_y = (sint32)product_y >> 12;
    sint32 next_y = scaled_y < 16 ? 16 : scaled_y;
    sint32 z = actor.pose.scale.xyz.z;
    sint32 scaled_z = (sint32)((uint32)z * (radius * 41)) >> 12;
    uint32 result = scaled_z < 16;
    actor.pose.scale.xyz.y = (sint16)((uint32)next_y);
    actor.pose.scale.xyz.z = (sint16)((uint32)(result != 0 ? 16 : scaled_z));
    return result;
}

uint32 ObjectSlot::RotateObjectZ(uint32 angle)
{
    FUNCTION_MARKER(0x800378b8, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 result = ((uint16)actor.pose.angles.euler.z + angle) & 0xfff;
    actor.pose.angles.euler.z = (sint16)result;
    return result;
}

uint32 ObjectSlot::SpawnChunksByRadius(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037eac, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x28;
    uint32 resource = level_res.FindByName((const uint8 *)"chunky__");
    uint32 desc = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)model_idx);
    sint32 height = level_res.Model(model).radius;
    sint32 candidate = height / 512 + 4;
    uint32 result = candidate < 9;
    uint32 count = result != 0 ? (uint32)candidate : 8;
    while (count != 0)
    {
        result = PackedObjectIdentity::From(ObjectPool::SpawnResourceObject(this, resource, frame)).identity;
        --count;
    }
    return result;
}

uint32 ObjectSlot::BeginDestructionEffects(uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038318, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x48;
    const LevelModelResource &desc = level_res.ModelResource(actor.resource);
    uint32 res_flags = desc.render_flags;
    uint32 effects = 0;
    if ((res_flags & 0x100) != 0)
        return SpawnFireCover(frame);
    if ((res_flags & 0x3400) != 0)
    {
        uint32 result = SpawnChunksByRadius(frame);
        collectibles.Scatter(*this, result, frame);
        FinishDestruction(frame);
        res_flags = desc.render_flags;
        uint32 strength;
        uint32 radius;
        uint32 rate;
        if ((res_flags & 0x1000) != 0)
        {
            strength = (res_flags & 0x2000) != 0 ? 0x733 : 0x4cc;
            radius = (res_flags & 0x2000) != 0 ? 0x258 : 0x190;
            rate = 0x64;
        }
        else
        {
            strength = (res_flags & 0x2000) != 0 ? 0x999 : 0xc00;
            radius = (res_flags & 0x2000) != 0 ? 0x320 : 0x3e8;
            rate = 0xc8;
        }
        return pad_vibration.StartSpatialEffect(1, strength, 8, actor, radius, rate, false);
    }
    uint32 flags = desc.resource.event_flags;
    if ((flags & 0x10) != 0)
        effects = 0x49;
    if ((flags & 0x800) != 0)
        effects |= 0xc1;
    if ((flags & 0x40) != 0)
        effects |= 0x14;
    if ((flags & 0x20) != 0)
        effects |= 3;
    if ((flags & 0x80) != 0)
        effects |= 0x21;
    if ((flags & 0x02000000) != 0)
    {
        uint32 explosion = level_res.FindByName((const uint8 *)"explode_");
        actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + 0x1f4);
        if (explosion != 0)
        {
            uint32 model = level_res.Resource(explosion)->ModelEntry(0);
            const TextureTrack &track = level_res.Model(model).FirstTextureTrack();
            uint32 count = (uint32)(sint16)(track.frames * track.duration);
            game_progress.effect_pool.SpawnPair(actor.pose.pos.component, model, count);
        }
        effects &= 0xfffffffe;
        actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z - 0x1f4);
    }
    res_flags = desc.render_flags;
    if ((res_flags & 0x20) != 0)
    {
        effects |= 0x200;
        pad_vibration.StartSpatialEffect(0, 0x1000, 0x14, actor, 0x4b0, 0, false);
    }
    else
    {
        const uint8 *behavior = level_res.Name(desc.resource.behavior_name);
        bool matched = memcmp(behavior, "chunky__", 8) == 0;
        if (!matched)
        {
            const uint8 *name = level_res.Name(desc.resource.name);
            matched = memcmp(name, "covrobj_", 8) == 0;
        }
        if (!matched)
        {
            pad_vibration.StartSpatialEffect(1, 0xc00, 8, actor, 0x3e8, 0x64, false);
        }
    }
    if ((desc.render_flags & 0x80) != 0 && (desc.resource.flags & 0x40) == 0 && desc.resource.anims != 0)
    {
        state.behavior.destruction.InitializeRotations(*this);
        effects |= 0x800;
    }
    bool check_flag = true;
    if (effects == 0)
    {
        uint32 object_flags = actor.event_flags;
        if ((object_flags & 1) != 0)
            effects = 3;
        if ((object_flags & 2) != 0)
        {
            uint32 model_flags = desc.resource.event_flags;
            effects |= 0x10;
            effects |= (model_flags & 0x400) != 0 ? 0x48 : 4;
        }
        if ((actor.event_flags & 0x01000000) == 0)
            check_flag = false;
        else
            effects |= 0x49;
    }
    if (check_flag && (actor.event_flags & 0x01000000) != 0)
        effects |= 0x100;
    flags = desc.resource.event_flags;
    if ((flags & 0x100) != 0)
    {
        effects &= 0x11;
        if (effects == 0)
            effects = 1;
        effects |= 0x40;
    }
    else if ((flags & 0x200) != 0)
        effects &= 0xffffffee;
    uint32 result = DestructionState::Begin(*this, effects, selector, frame);
    if (effects != 0)
    {
        result = state.behavior.destruction.Update(*this, frame);
    }
    return result;
}

uint32 ObjectSlot::ReplaceEventHandler(ObjectEventHandler callback, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039bf4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectEventHandler previous = state.render.event_handler;
    if (!previous.Empty())
    {
        previous.Invoke(this, &game_progress, 7, 0, frame);
    }
    state.render.event_handler = callback;
    return 0;
}

uint32 ObjectSlot::SpawnFireCover(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082854, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = level_res.FindByName((const uint8 *)"firecvr_");
    uint32 result = 0;
    if (resource != 0)
    {
        result = PackedObjectIdentity::From(ObjectPool::SpawnResourceObject(this, resource, frame)).identity;
        if (result != 0)
        {
            uint32 mask = this->state.render.EnabledCategoryMask();
            this->SetCategoryFlags(mask);
            this->ReplaceEventHandler(ObjectEventHandler::None(), frame);
        }
    }
    return result;
}

uint32 DestructionState::HandleEvent(ObjectSlot *event_slot, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003774C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event != 2)
        return 0;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    slot.state.behavior.destruction.Update(slot, frame);
    return 1;
}

uint32 DestructionState::Begin(ObjectSlot &slot, uint32 flags, uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003778c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    slot.SetCategoryFlags(0x1000);
    slot.SetCategoryFlags(0x2000);
    slot.SetCategoryFlags(0x4000);
    slot.SetCategoryFlags(0x8000);
    slot.ReplaceEventHandler(ObjectEventHandler::Destruction(), frame);
    DestructionState &state = slot.state.behavior.destruction;
    state.selector = (uint16)selector;
    state.spin = 0;
    state.elapsed = 0;
    state.effect_flags = (sint16)flags;
    state.delay = 1;
    return 1;
}

void DestructionState::InitializeRotations(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80037d10, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 desc = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)model_idx);
    sint32 count = level_res.Model(model).seg_count;
    actor.rot_commands.Bind(commands);
    memset(commands, 0, capacity * sizeof(commands[0]));
    if (count <= 0)
        return;
    sint32 step = (count + capacity - 1) / capacity;
    uint32 command_idx = 0;
    for (sint32 seg = 0; seg < count; seg += step)
    {
        commands[command_idx++].selector = (uint16)(seg + 1);
    }
}

void DestructionState::ShakeSegments()
{
    FUNCTION_MARKER(0x80037dbc, "SLUS_008.06");
    for (uint32 i = 0; i < capacity; ++i)
    {
        SegmentRotation &command = commands[i];
        if ((sint16)command.selector <= 0)
            continue;
        sint16 *axes[] = {&command.x, &command.y, &command.z};
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = (sint32)game_random.Next();
            uint32 coord = (uint16)*axes[axis];
            *axes[axis] = (sint16)(coord - 0x100 + (uint32)(random % 512));
        }
    }
}

uint32 DestructionState::Update(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037f5c, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 effects = (uint32)effect_flags;
    sint32 tick = elapsed;
    bool extended = (effects & 0xa00) != 0;
    bool player_effect = false;
    if ((effects & 0x100) != 0)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        if (ObjectSlot::Checked(player).state.behavior.player.action == 0x40000)
            player_effect = (ObjectSlot::Checked(player).state.behavior.player.flags & 8) != 0;
    }
    if (delay != 0)
    {
        uint32 result = delay - 1;
        delay = (uint16)result;
        return result;
    }
    sint32 limit = player_effect ? 15 : extended ? 20 : 10;
    if (tick >= limit)
        return slot.FinishDestruction(frame);
    if (tick == 0)
        collectibles.Scatter(slot, effects & 0x40, frame);
    if ((effects & 0x40) != 0 && tick == 0)
        actor.flags = actor.flags | 0x800;
    if ((effects & 8) != 0 && tick == 0)
        actor.ScatterModelFragments();
    if ((effects & 0x80) != 0 && tick == 0)
        actor.EmitModelFragments();
    if ((effects & 2) != 0)
    {
        uint32 angle = spin + 0x100;
        spin = (uint16)angle;
        slot.RotateObjectZ((uint32)((sint32)(angle << 16) >> 16));
        slot.ScaleDestructibleObject(0x4b, 0x6e);
    }
    if ((effects & 4) != 0)
        slot.ScaleDestructibleObject(0x69, 0x32);
    if ((effects & 0x20) != 0)
        slot.ScaleDestructibleObject(0x4b, 0x4b);
    if ((effects & 1) != 0)
    {
        ObjectSlot *target = player_effect ? game_progress.level_bindings.player : &slot;
        uint32 burst_model0 = level_res.FindBurstModel(0);
        uint32 burst_model1 = level_res.FindBurstModel(1);
        uint32 alternating_model = ((uint32)tick & 1) != 0 ? burst_model0 : burst_model1;
        uint32 radius = 0x6e - (uint32)tick * 3;
        game_progress.effect_pool.SpawnRandomBallisticEffect(target, burst_model0, 0x14, 0x1e, radius);
        game_progress.effect_pool.SpawnRandomBallisticEffect(target, burst_model1, 0x14, 0x1e, radius);
        game_progress.effect_pool.SpawnRandomBallisticEffect(target, alternating_model, 0x14, 0x1e, radius);
    }
    if ((effects & 0x10) != 0 && tick % 3 == 0)
    {
        ObjectSlot *target = player_effect ? game_progress.level_bindings.player : &slot;
        uint32 resource = level_res.FindBurstModel((uint32)tick & 1);
        game_progress.effect_pool.SpawnBallisticRing(target, resource, 0x14, 0x4b - (uint32)tick * 3, 0x14, 0x4b);
    }
    if ((effects & 0x200) != 0)
    {
        sint32 cur_tick = elapsed;
        if (cur_tick < 10 && cur_tick % 3 == 2)
            actor.render_flags = actor.render_flags & 0xffffffdf;
        else
        {
            actor.render_flags = actor.render_flags | 0x20;
            actor.event_flags = (actor.event_flags & 0xfffffeff) | 0x00800000;
        }
    }
    if ((effects & 0x800) != 0)
        ShakeSegments();
    uint32 result = (uint16)elapsed + 1;
    elapsed = (sint16)result;
    return result;
}
