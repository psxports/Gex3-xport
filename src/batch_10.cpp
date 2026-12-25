#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "costume_state.h"
#include "voice_stream.h"
#include <stdio.h>

uint32 G3Function80082854(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082854, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"firecvr_");
    uint32 result = 0;
    if (object != 0 && resource != 0)
    {
        result = G3SpawnResourceObject(object, resource, frame);
        if (result != 0)
        {
            uint32 mask = G3EnabledCategoryMask(object);
            G3SetObjectCategoryFlags(object, mask, frame);
            G3Function80039BF4(object, 0, frame);
        }
    }
    return result;
}

uint32 G3Function80037EAC(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037eac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"chunky__");
    uint32 descriptor = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    sint32 height = level_resources.Model(model).radius;
    sint32 candidate = height / 512 + 4;
    uint32 result = candidate < 9;
    uint32 count = result != 0 ? (uint32)candidate : 8;
    while (count != 0)
    {
        result = G3SpawnResourceObject(object, resource, frame);
        --count;
    }
    return result;
}

uint32 G3Function8003778C(uint32 object, uint32 callback, uint32 flags, uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003778c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    G3SetObjectCategoryFlags(object, 0x1000, frame);
    G3SetObjectCategoryFlags(object, 0x2000, frame);
    G3SetObjectCategoryFlags(object, 0x4000, frame);
    G3SetObjectCategoryFlags(object, 0x8000, frame);
    G3Function80039BF4(object, 0x8003774c, frame);
    w_u16(object + 0x104, selector);
    w_u16(object + 0x108, 0);
    w_u16(object + 0x10a, 0);
    w_u16(object + 0x10c, flags);
    w_u16(object + 0x10e, 1);
    return 1;
}

uint32 G3Function80039BF4(uint32 object, uint32 callback, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039bf4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 previous = r_u32(object + 0xec);
    if (previous != 0)
    {
        uint32 game = game_progress.game_root_address;
        G3DispatchStateEvent(previous, object, game, 7, 0, frame);
    }
    w_u32(object + 0xec, callback);
    return 0;
}

uint32 G3Function80037F5C(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037f5c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    w_u32(guest_stack + 4, game);
    uint32 effects = (uint32)r_s16(object + 0x10c);
    sint32 tick = r_s16(object + 0x10a);
    bool extended = (effects & 0xa00) != 0;
    bool player_effect = false;
    if ((effects & 0x100) != 0)
    {
        uint32 current_game = r_u32(guest_stack + 4);
        uint32 player = r_u32(current_game + 0x50);
        if (r_u32(player + 0x154) == 0x40000)
            player_effect = (r_u32(player + 0x128) & 8) != 0;
    }
    sint32 delay = r_s16(object + 0x10e);
    uint32 delay_value = r_u16(object + 0x10e);
    if (delay != 0)
    {
        uint32 result = delay_value - 1;
        w_u16(object + 0x10e, result);
        return result;
    }
    sint32 limit = player_effect ? 15 : extended ? 20 : 10;
    if (tick >= limit)
        return G3Function800376D8(object, frame);
    if (tick == 0)
        collectibles.Scatter(object, effects & 0x40, frame);
    if ((effects & 0x40) != 0 && tick == 0)
        w_u32(object + 0x10, r_u32(object + 0x10) | 0x800);
    if ((effects & 8) != 0 && tick == 0)
        ScatterModelFragments(object, frame);
    if ((effects & 0x80) != 0 && tick == 0)
        EmitModelFragments(object, frame);
    if ((effects & 2) != 0)
    {
        uint32 angle = r_u16(object + 0x108) + 0x100;
        w_u16(object + 0x108, angle);
        G3Function800378B8(object, (uint32)((sint32)(angle << 16) >> 16));
        G3Function80037824(object, 0x4b, 0x6e);
    }
    if ((effects & 4) != 0)
        G3Function80037824(object, 0x69, 0x32);
    if ((effects & 0x20) != 0)
        G3Function80037824(object, 0x4b, 0x4b);
    if ((effects & 1) != 0)
    {
        uint32 target = object;
        if (player_effect)
        {
            uint32 current_game = r_u32(guest_stack + 4);
            target = r_u32(current_game + 0x50);
        }
        uint32 first = FindBurstModel(0);
        uint32 second = FindBurstModel(1);
        uint32 third = ((uint32)tick & 1) != 0 ? first : second;
        uint32 radius = 0x6e - (uint32)tick * 3;
        SpawnRandomBallisticEffect(target, first, 0x14, 0x1e, radius, frame);
        SpawnRandomBallisticEffect(target, second, 0x14, 0x1e, radius, frame);
        SpawnRandomBallisticEffect(target, third, 0x14, 0x1e, radius, frame);
    }
    if ((effects & 0x10) != 0 && tick % 3 == 0)
    {
        uint32 target = object;
        if (player_effect)
        {
            uint32 current_game = r_u32(guest_stack + 4);
            target = r_u32(current_game + 0x50);
        }
        uint32 resource = FindBurstModel((uint32)tick & 1);
        SpawnBallisticRing(target, resource, 0x14, 0x4b - (uint32)tick * 3, 0x14, 0x4b, frame);
    }
    if ((effects & 0x200) != 0)
    {
        sint32 current_tick = r_s16(object + 0x10a);
        if (current_tick < 10 && current_tick % 3 == 2)
            w_u32(object + 0x18, r_u32(object + 0x18) & 0xffffffdf);
        else
        {
            w_u32(object + 0x18, r_u32(object + 0x18) | 0x20);
            w_u32(object + 0x14, (r_u32(object + 0x14) & 0xfffffeff) | 0x00800000);
        }
    }
    if ((effects & 0x800) != 0)
        G3Function80037DBC(object, frame);
    uint32 result = r_u16(object + 0x10a) + 1;
    w_u16(object + 0x10a, result);
    return result;
}

uint32 G3Function800378B8(uint32 object, uint32 angle)
{
    FUNCTION_MARKER(0x800378b8, "SLUS_008.06");
    uint32 result = (r_u16(object + 0x64) + angle) & 0xfff;
    w_u16(object + 0x64, result);
    return result;
}

uint32 G3Function80037824(uint32 object, uint32 strength, uint32 radius)
{
    FUNCTION_MARKER(0x80037824, "SLUS_008.06");
    sint32 x = r_s16(object + 0x68);
    uint32 factor = strength * 41;
    sint32 scaled_x = (sint32)((uint32)x * factor) >> 12;
    sint32 next_x = scaled_x < 16 ? 16 : scaled_x;
    sint32 y = r_s16(object + 0x6a);
    uint32 product_y = (uint32)y * factor;
    w_u16(object + 0x68, (uint32)next_x);
    sint32 scaled_y = (sint32)product_y >> 12;
    sint32 next_y = scaled_y < 16 ? 16 : scaled_y;
    sint32 z = r_s16(object + 0x6c);
    sint32 scaled_z = (sint32)((uint32)z * (radius * 41)) >> 12;
    uint32 result = scaled_z < 16;
    w_u16(object + 0x6a, (uint32)next_y);
    w_u16(object + 0x6c, (uint32)(result != 0 ? 16 : scaled_z));
    return result;
}

uint32 G3Function80037D10(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037d10, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    sint32 count = level_resources.Model(model).segment_count;
    sint32 adjusted = count + 7;
    if (adjusted < 0)
        adjusted = count + 14;
    uint32 step = (uint32)(adjusted >> 3);
    uint32 record = object + 0x110;
    w_u32(object + 0xa4, record);
    G3FillMemory80086094(record, 0, 0x40);
    count = level_resources.Model(model).segment_count;
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    uint32 result;
    do
    {
        w_u16(record + 6, index + 1);
        count = level_resources.Model(model).segment_count;
        index += step;
        result = (sint32)index < count;
        record += 8;
    } while (result != 0);
    return result;
}

uint32 G3Function80037DBC(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037dbc, "SLUS_008.06");
    uint32 record = object + 0x110;
    for (uint32 i = 0; i < 8; ++i)
    {
        if (r_s16(record + 6) > 0)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 random = (sint32)game_random.Next();
                uint32 coordinate = r_u16(record + axis * 2);
                w_u16(record + axis * 2, coordinate - 0x100 + (uint32)(random % 512));
            }
        }
        record += 8;
    }
    return 0;
}

uint32 GameControllerVibration::StartSpatialEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081a90, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 first = r_u32(guest_stack + 0x10);
    uint32 second = r_u32(guest_stack + 0x14);
    uint32 position = r_u32(guest_stack + 0x18);
    uint32 rate = r_u32(guest_stack + 0x24);
    uint32 borrowed = r_u32(guest_stack + 0x28);
    sint32 signed_radius = r_s16(guest_stack + 0x20);
    uint32 radius = r_u32(guest_stack + 0x20);
    if (signed_radius <= 0)
        return 1;
    w_u32(frame + 0x10, (uint32)((sint32)(first << 16) >> 16));
    kind = (uint32)((sint32)(kind << 16) >> 16);
    mode = (uint32)((sint32)(mode << 16) >> 16);
    index = (uint32)((sint32)(index << 16) >> 16);
    strength = (uint32)((sint32)(strength << 16) >> 16);
    w_u32(frame + 0x14, (uint32)((sint32)(second << 16) >> 16));
    if (this->StartEffect(kind, mode, index, strength, frame) == 0)
        return 0;
    uint32 effect = this->current_effect;
    uint32 target = r_u32(guest_stack + 0x1c);
    uint32 flags = r_u16(effect + 6);
    w_u32(effect + 0x20, target);
    w_u16(effect + 0x2e, radius);
    w_u16(effect + 0x30, rate);
    w_u16(effect + 6, flags | 0x10);
    if (borrowed != 0)
        w_u32(effect + 0x24, position);
    else
    {
        uint32 current_effect = this->current_effect;
        uint32 high_address = position + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = position & 3;
        uint32 low = r_masked_u32(position & 0xfffffffc, (15 << low_lane) & 15);
        uint32 packed = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
        uint32 z = (uint32)r_s16(position + 4);
        uint32 destination = effect + 0x28;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15 << low_lane) & 15);
        w_u16(effect + 0x2c, z);
        w_u32(current_effect + 0x24, current_effect + 0x28);
    }
    return 1;
}

uint32 GameControllerVibration::StartEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008194c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = r_u32(guest_stack + 0x14);
    uint32 scale = r_u16(guest_stack + 0x10);
    if ((kind & 0xffff) >= 2)
        return 0;
    sint32 signed_mode = (sint32)(mode << 16) >> 16;
    if (signed_mode < 0 || signed_mode >= 16)
        return 0;
    uint32 effect = this->FindEffect((uint32)((sint32)(kind << 16) >> 16), (uint32)((sint32)(index << 16) >> 16), 1);
    if (effect == 0)
        return 0;
    if ((flags & 1) != 0)
        w_u16(effect + 6, r_u16(effect + 6) | 2);
    sint32 signed_strength = (sint32)(strength << 16) >> 16;
    uint32 amount = signed_strength < 0 ? 0 : signed_strength >= 0x1000 ? 0x1000 : strength;
    w_u16(effect + 8, amount);
    if ((sint32)(scale << 16) > 0)
        w_u16(effect + 0x0a, scale);
    uint32 table = 0x800a03a4 + (uint32)signed_mode * 8;
    uint32 data = r_u32(table + 4);
    w_u32(effect + 0x18, data);
    w_u32(effect + 0x14, data);
    sint32 count = r_s16(table);
    uint32 base = r_u32(table + 4);
    data = r_u32(effect + 0x18);
    w_u32(effect + 0x1c, base + (uint32)count * 6);
    sint32 current_scale = r_s16(effect + 0x0a);
    sint32 duration = r_s16(data + 2);
    uint32 product = (uint32)duration * (uint32)current_scale;
    this->current_effect = effect;
    w_u16(effect + 0x0c, (uint32)((sint32)product >> 12));
    return 1;
}

uint32 GameControllerVibration::FindEffect(uint32 kind, uint32 index, uint32 allocate)
{
    FUNCTION_MARKER(0x80081754, "SLUS_008.06");
    sint32 signed_index = (sint32)(index << 16) >> 16;
    if (signed_index < 0 && allocate == 0)
        return 0;
    sint32 signed_kind = (sint32)(kind << 16) >> 16;
    uint32 base = 0x800a2a9c + (uint32)signed_kind * 0xd0;
    if (signed_index >= 0)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            uint32 slot = base + i * 0x34;
            if ((r_u16(slot + 6) & 1) != 0 && r_s16(slot + 4) == signed_index)
            {
                if (allocate != 0)
                {
                    w_u16(slot + 6, 1);
                    w_u16(slot + 8, 0x1000);
                    w_u16(slot + 2, 0);
                    w_u16(slot, 0);
                    w_u16(slot + 0x0a, 0x1e);
                }
                return slot;
            }
        }
        if (allocate == 0)
            return 0;
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        uint32 slot = base + i * 0x34;
        if ((r_u16(slot + 6) & 1) == 0)
        {
            w_u16(slot + 6, 1);
            if (signed_index < 0)
            {
                w_u16(slot + 4, 0xffff);
                w_u16(slot + 8, 0x1000);
            }
            else
            {
                w_u16(slot + 8, 0x1000);
                w_u16(slot + 4, index);
            }
            w_u16(slot + 2, 0);
            w_u16(slot, 0);
            w_u16(slot + 0x0a, 0x1e);
            return slot;
        }
    }
    return 0;
}

uint32 G3Function80024254(uint32 game, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80024254, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function8003A114(&game_progress.level_sound_effect, incoming_v0);
    game_progress.level_sound_effect.sound = 2100;
    game_progress.level_sound_effect.pitch = 4000;
    game_progress.level_sound_effect.volume = 70;
    game_progress.level_sound_effect.radius = 32000;
    game_progress.level_sound_effect.handle = 0;
    game_progress.level_sound_effect.flags = 1;
    controller_vibration.ResetEffects();
    controller_vibration.ResetMotorState();
    G3Function8003EF64(frame);
    voice_stream.default_key = (uint16)(0xffffffff);
    voice_stream.override_values[0] = (uint16)(0xffffffff);
    uint32 level = r_u32(game + 0x48);
    uint32 player = player_lifecycle.object_address;
    player_lifecycle.ResetForLevel(player, level_resources.Header(level), game);
    uint32 camera = r_u32(game + 0x4c);
    G3Function80013D38(camera, frame);
    camera = r_u32(game + 0x4c);
    level = r_u32(game + 0x48);
    sint32 distance = r_s32(camera + 0x88);
    uint32 shift = level_resources.Header(level).depth_bucket_shift;
    uint32 scaled_distance = (uint32)(distance >> 2) << (shift & 31);
    G3Function8004D8B0(camera, scaled_distance);
    G3DestroyNonPlayerObjects(frame);
    G3ResetPlacementFlags(game);
    level = r_u32(game + 0x48);
    game_progress.level_category_counts[0] = 0;
    game_progress.level_category_counts[1] = 0;
    game_progress.level_category_counts[2] = 0;
    uint32 root = level_resources.Header(level).root;
    sint32 count = (sint32)level_resources.Header(level).placement_count;
    uint32 record = r_u32(root + 0x14);
    for (sint32 index = 0; index < count; ++index, record += 0x34)
    {
        G3LevelPlacement &placement = level_resources.Placement(record);
        if (placement.resource == 0)
            continue;
        uint32 original_flags = placement.flags;
        placement.flags = original_flags & 0xfffffe7f;
        for (uint32 kind = 0; kind < 3; ++kind)
        {
            uint32 descriptor = placement.resource;
            level = r_u32(game + 0x48);
            const uint8 *name = level_resources.Name(level_resources.Resource(descriptor)->name);
            const uint8 *candidate = level_resources.Name(level_resources.Header(level).category_names[kind]);
            uint32 name_word = ReadLe32(name);
            uint32 candidate_word = ReadLe32(candidate);
            if (name_word != candidate_word)
                continue;
            name_word = ReadLe32(name + 4);
            candidate_word = ReadLe32(candidate + 4);
            if (name_word != candidate_word)
                continue;
            uint32 flags = kind == 0 ? original_flags : placement.flags;
            if ((flags & 0x10) == 0)
                continue;
            uint32 total = game_progress.level_category_counts[kind];
            game_progress.level_category_counts[kind] = total + 1;
            break;
        }
    }
    level = r_u32(game + 0x48);
    level_code_registry.StopBehaviors(level, frame);
    level = r_u32(game + 0x48);
    root = level_resources.Header(level).root;
    uint32 unsigned_count = level_resources.Header(level).placement_count;
    record = r_u32(root + 0x14);
    G3DispatchPlacementReset(record, unsigned_count, frame);
    uint32 flags = game_progress.game_flags;
    player = player_lifecycle.object_address;
    game_progress.game_flags = flags & 0xfffff9ff;
    w_u32(player + 0x14, r_u32(player + 0x14) & 0xfdffffff);
    game_progress.transition_remaining = 80;
    game_progress.transition_duration = 80;
    flags = game_progress.game_flags;
    level = r_u32(game + 0x48);
    game_progress.scene_render_disabled = 0;
    game_progress.game_flags = flags & 0xffffefff;
    uint32 sequences = r_u32(level + 0xa8);
    script_suspension.ApplyWriteList(sequences, flags & 0xffffefff);
    script_suspension.ResetForLevel(frame);
    level = r_u32(game + 0x48);
    uint32 sequence = level_resources.Header(level).start_script;
    if (sequence != 0)
    {
        player = player_lifecycle.object_address;
        script_suspension.RunObjectScript(player, sequence + 4, frame);
    }
    uint32 mode = game_progress.current_level;
    uint32 saved = game_progress.health_maximum;
    game_progress.health_current = (uint16)(saved);
    if (mode - 20 >= 3)
    {
        game_progress.hud.Show(1, game_progress.level_item_count);
        game_progress.hud.Show(2, game_progress.item_count_b);
        game_progress.hud.Show(4, game_progress.item_count_a);
        game_progress.hud.Show(3, game_progress.item_count_c);
    }
    level = r_u32(game + 0x48);
    shift = level_resources.Header(level).depth_bucket_shift & 31;
    G3Function8001946C(0x555 >> shift, 0x400 >> shift);
    player = player_lifecycle.object_address;
    uint32 result = r_u32(player + 0x128) & 0x2000;
    if (result == 0)
        result = costume_state.Apply(player, game, game + 0x68c0, frame);
    return G3Function8004DF4C(1, result);
}

uint32 G3Function80023AC8(const uint8 *drm, const uint8 *vrm, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80023ac8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_random.Seed(0);
    G3Function8003A114(&game_progress.level_sound_effect, 0);
    game_progress.level_sound_effect.sound = 2100;
    game_progress.level_sound_effect.pitch = 4000;
    game_progress.level_sound_effect.volume = 70;
    game_progress.level_sound_effect.radius = 32000;
    game_progress.level_sound_effect.handle = 0;
    game_progress.level_sound_effect.flags = 1;
    controller_vibration.ResetEffects();
    controller_vibration.ResetMotorState();
    game_progress.mempack.Push();
    G3LoadLevelTextures(vrm, frame);
    game_progress.mempack.Pop();
    game_progress.hud.Reset();
    G3LoadedArchiveFile level_file = G3LoadObjectByNativeName(drm, frame);
    level_resources.file = level_file;
    level_resources.depth = game_progress.mempack.depth;
    uint32 level = level_file.address;
    G3LevelHeader &header = level_code_registry.Load(level_file, game_progress.level_bin, frame);
    while (game_progress.level_entry_state == 0)
    {
        G3WaitArchiveRead8002C830(0xffffffff, frame);
    }
    w_u32(game + 0x48, level);
    uint32 shift = header.depth_bucket_shift & 31;
    G3Function8001946C(0x555 >> shift, 0x400 >> shift);
    if ((sint32)(sint16)game_progress.session_mode == 2)
    {
        uint32 offset = header.name - level;
        if (offset > level_file.bytes - 9)
            abort();
        memcpy(level_file.data + offset, "credits_", 9);
    }
    uint32 current_level = r_u32(game + 0x48);
    level_resources.Header(current_level).item_goal = 50;
    current_level = r_u32(game + 0x48);
    level_resources.Header(current_level).reserved_34 = 10;
    current_level = r_u32(game + 0x48);
    level_resources.Header(current_level).reserved_38 = 3;
    InitializeAnimationPools();
    G3AllocateLevelBuffers(game, header);
    uint32 camera = GameProgress::camera_object_address;
    uint32 state = game_progress.level_allocations.state;
    uint32 player = player_lifecycle.object_address;
    game_progress.frame_buffers.display_environments = FrameBuffers::display_base;
    uint32 records = game_progress.level_allocations.records;
    w_u32(game + 0x4c, camera);
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.object_pool_state = state;
    else
        w_u32(game + 0x5c, state);
    uint32 auxiliary = game_progress.frame_buffers.packet_pages[0];
    uint32 pool = game_progress.level_allocations.aux_pool;
    uint32 arena = game_progress.level_allocations.arena;
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.object_records = records;
    else
        w_u32(game + 0x60, records);
    game_progress.script_level_values[2] = 10000;
    game_progress.script_level_values[3] = 4000;
    w_u32(game + 0x50, player);
    game_progress.frame_start_time = 0;
    game_progress.game_flags = 0;
    game_progress.frame_buffers.pending_display_environment = 0;
    game_progress.frame_buffers.draw_time_destination = 0;
    game_progress.elapsed_fields = 0;
    game_progress.display_fields = 0;
    game_progress.render_frames = 0;
    w_u32(game + 0x6788, 0);
    w_u32(game + 0x6794, 0);
    game_progress.script_level_values[1] = 0;
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.transition_placement = 0;
    else
        w_u32(game + 0x68bc, 0);
    game_progress.transition_effect_color[2] = 0;
    game_progress.transition_effect_color[1] = 0;
    game_progress.transition_effect_color[0] = 0;
    w_u16(game + 0x69b0, 10);
    game_progress.sequence_level_a = (uint16)(0);
    game_progress.frame_buffers.vertices = pool;
    w_u32(game + 0x138, arena);
    game_progress.frame_buffers.active_packets = auxiliary;
    game_progress.sequence_level_b = (uint16)(0);
    game_progress.movement_step = (uint16)(40);
    game_progress.level_scale = 0x800;
    game_progress.level_tint[0] = (uint8)(0x60);
    game_progress.level_tint[1] = (uint8)(0x60);
    game_progress.level_tint[2] = (uint8)(0xa0);
    game_progress.nearest_point_callback = G3Function8005FC70;
    game_progress.nearest_point_unknown_target = 0;
    uint32 mode = game_progress.current_level;
    game_progress.line_plane_callback = G3Function8005F518;
    game_progress.line_plane_unknown_target = 0;
    game_progress.transition_count = 0;
    game_progress.level_event_count = 0;
    w_u32(game + 0x69d8, 0);
    game_progress.level_category_counts[0] = 0;
    game_progress.level_category_counts[1] = 0;
    game_progress.level_category_counts[2] = 0;
    if (mode != 27 && mode != 20)
    {
        game_progress.transition_remaining = 100;
        game_progress.transition_duration = 100;
    }
    for (uint32 i = 0; i < 8; ++i)
        w_u32(game + 0x67b4 - i * 4, 0);
    if ((game_progress.main_flags & 0x2000) != 0)
        game_progress.current_level = (uint16)(2);
    uint32 storage = game_progress.mempack.shared_owner;
    ResetEffectPool(storage);
    particle_trails.Reset();
    state = game_progress.level_allocations.state;
    records = game_progress.level_allocations.records;
    object_pool.Initialize(state, records, game_progress.mempack.depth);
    current_level = r_u32(game + 0x48);
    if (level_resources.Header(current_level).version != 2)
    {
        static const uint8 message[] = "\nlevel out of date - gettools, reset and rebuild\n";
        G3TextPrintNarrowNative(message, sizeof(message), 0x8009d6d0, 0, 0, 0, frame, 0);
        {
#ifndef NDEBUG
        printf("%s", (const char *)message);
#endif
        }
    }
    level_code_registry.LinkBehaviors(header);
    G3LinkLevelResources(header, frame);
    level_code_registry.StartBehaviors(header, frame);
    current_level = r_u32(game + 0x48);
    uint32 root = level_resources.Header(current_level).root;
    uint32 count = level_resources.Header(current_level).placement_count;
    uint32 list = r_u32(root + 0x14);
    G3DispatchPlacementStart(list, count, frame);
    uint32 descriptor = named_resources.Get(G3ResourceFonts);
    uint32 object_descriptor = named_resources.Get(G3ResourceIntrofx);
    game_text_state.font_resource_address = descriptor;
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.transition_resource = object_descriptor;
    else
        w_u32(game + 0x68b8, object_descriptor);
    voice_stream.ResetPlayback();
    voice_stream.InitializeLevelVoices(game);
    voice_stream.ClearPauseCount();
    player = player_lifecycle.object_address;
    descriptor = r_u32(player + 0x1c);
    uint32 private_state = level_resources.Resource(descriptor)->custom_data;
    w_u32(player + 0x24, private_state);
    player_lifecycle.InitializeForLevel(frame);
    player = player_lifecycle.object_address;
    uint32 player_flags = r_u32(player + 0x10);
    uint32 private_flags = r_u32(player + 0x128);
    w_u32(player + 0x10, player_flags | 0x800);
    if ((private_flags & 0x2000) == 0)
    {
        const uint8 *player_name = (const uint8 *)"gex_____";
        uint32 first = ReadLe32(player_name);
        uint32 second = ReadLe32(player_name + 4);
        uint32 terminator = 0;
        w_u32(game + 0x68c0, first);
        w_u32(game + 0x68c4, second);
        w_u8(game + 0x68c8, terminator);
    }
    current_level = r_u32(game + 0x48);
    if ((level_resources.Header(current_level).flags & 2) != 0)
    {
        player = player_lifecycle.object_address;
        w_u32(player + 0x150, 7);
    }
    else
    {
        state = game_progress.level_allocations.state;
        player = player_lifecycle.object_address;
        object_pool.InsertPlayer(state, player);
    }
    camera = GameProgress::camera_object_address;
    game_progress.InitializeLevelCamera(camera, header, frame);
    camera = r_u32(game + 0x4c);
    sint32 distance = r_s32(camera + 0x88);
    shift = header.depth_bucket_shift & 31;
    G3Function8004D8B0(camera, (uint32)(distance >> 2) << shift);
    uint32 current_game = game_progress.game_root_address;
    uint32 level_data = header.depth_buckets;
    w_u32(current_game + 0x10, level_data);
    G3UpdateFogTable(header);
    uint32 red = header.far_color[0];
    uint32 green = header.far_color[1];
    uint32 blue = header.far_color[2];
    SetFarColor((sint32)red, (sint32)green, (sint32)blue);
    FrameBuffers &buffers = game_progress.frame_buffers;
    buffers.background->rgbc.r = header.background_color[0];
    buffers.background->rgbc.g = header.background_color[1];
    blue = header.background_color[2];
    POLY_F4 &transition = buffers.effects->transition;
    transition.tag = (transition.tag & 0xffffff) | 0x05000000;
    transition.rgbc.code = 0x28;
    buffers.background->rgbc.b = (uint8)blue;
    transition.rgbc.r = header.background_color[0];
    transition.rgbc.g = header.background_color[1];
    blue = header.background_color[2];
    POLY_F3 &lower = buffers.effects->flash[0];
    POLY_F3 &upper = buffers.effects->flash[1];
    upper.p[2].y = 240;
    lower.p[1].y = 240;
    lower.p[2].y = 240;
    upper.p[1].x = 512;
    upper.p[2].x = 512;
    lower.p[1].x = 512;
    upper.p[0].x = 0;
    upper.p[0].y = 0;
    upper.p[1].y = 0;
    lower.p[0].x = 0;
    lower.p[0].y = 0;
    lower.p[2].x = 0;
    upper.tag = (upper.tag & 0xffffff) | 0x04000000;
    upper.rgbc.code = 0x20;
    lower.tag = (lower.tag & 0xffffff) | 0x04000000;
    lower.rgbc.code = 0x20;
    upper.rgbc.r = 255;
    upper.rgbc.g = 255;
    upper.rgbc.b = 255;
    transition.rgbc.b = (uint8)blue;
    lower.rgbc.r = 255;
    arena = game_progress.level_allocations.arena;
    lower.rgbc.g = 255;
    lower.rgbc.b = 255;
    G3Function8002BCA8(arena, frame);
    G3Function8002B428(level, frame);
    level_data = r_u32(level + 0x60);
    game_progress.scene_render_disabled = 0;
    w_u32(game + 0x678c, 0);
    w_u32(0x8009db6c, level_data + 8);
    script_suspension.ResetForLevel(frame);
    G3Function800151AC(frame);
    current_game = game_progress.game_root_address;
    game_progress.transition_effect_mode = (uint16)(0);
    game_progress.transition_effect_counter = (uint16)(30);
    game_progress.transition_effect_duration = (uint16)(30);
    mode = game_progress.current_level;
    if (mode - 11 < 5)
        script_suspension.variables[63] = game_progress.checkpoint_variant;
    mode = game_progress.current_level;
    if (mode - 11 < 5 || mode - 20 < 3 || mode >= 23)
        game_progress.level_entry_state = 0xffffffff;
    mode = game_progress.current_level;
    if (mode == 27)
    {
        intro_sequence.Reset();
        G3Function80081010();
    }
    sint32 start = (sint32)game_progress.level_entry_state;
    uint32 sequence = 0;
    if (start > 0)
        sequence = r_u32(level + (((uint32)start - 1) << 2) + 0xc0);
    if (sequence == 0)
        sequence = header.start_script;
    if (sequence != 0)
    {
        player = r_u32(game + 0x50);
        script_suspension.RunObjectScript(player, sequence + 4, frame);
    }
    G3Function80028F78();
    uint32 resource_name = header.cold_model_name;
    uint32 resource = G3FindLevelResourceByName(resource_name);
    uint32 cold = G3FindLevelResourceByNativeName((const uint8 *)"cold____");
    if (resource != 0 && cold != 0)
        level_resources.Resource(cold)->models = level_resources.Resource(resource)->models;
    current_level = r_u32(game + 0x48);
    if ((level_resources.Header(current_level).flags & 4) != 0)
    {
        for (uint32 i = 1; i < 12; ++i)
        {
            game_progress.hud.Disable(i);
        }
        if (game_progress.current_level == 255)
            game_progress.hud.Disable(0);
    }
    if (game_progress.HasSavedPosition() != 0)
        game_progress.ClearSavedPosition();
    if (game_progress.current_level != 27)
        G3Function8004DF4C(1, 27);
    game_random.Seed(0);
    uint32 pending = r_u32(0x8009d838);
    if (pending != 0 || game_progress.replay_active != 0)
        secondary_game_random.Seed(0);
    uint32 flags = game_progress.system_flags;
    current_game = game_progress.game_root_address;
    game_progress.system_flags = flags & 0xfffeffff;
    mode = game_progress.current_level;
    uint32 result = mode - 11 < 5 ? 1 : 0;
    if (result != 0)
        result = voice_stream.Request(0x122, 1, frame);
    return result;
}
