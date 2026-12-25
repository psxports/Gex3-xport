#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "costume_state.h"

static const uint32 g3_costume_special_words[6] = {
    0x5f5f5f5f,
    0x5f5f5f5f,
    0x68786567,
    0x5f637265,
    0x76786567,
    0x5f746c6f,
};

static const uint32 g3_costume_markers[13] = {
    0x74736f63,
    0x00656d75,
    0x00646e65,
    0x00696e61,
    0x00736e61,
    0x00657965,
    0x00707270,
    0x0079656b,
    0x006e7574,
    0x006c6576,
    0x00646c67,
    0x0072696d,
    0x00636f76,
};

G3CostumeState costume_state;

uint32 G3CostumeState::Apply(uint32 player, uint32 game, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006FF1C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 object = r_u32(game + 0x50);
    uint32 data = r_u32(object + 0x24);
    uint32 old_value = r_s16(data + 0x262);
    uint32 raw_value = r_u16(data + 0x262);
    uint32 changed = 0;
    if (old_value != 0)
        G3Function80043CF8(object, old_value, 0, frame, 0);
    uint32 held = r_u32(data + 0x50);
    if (held != 0)
        w_u32(data + 0x50, 0);
    uint32 flags = r_u32(player + 0x134);
    w_u32(player + 0x134, flags & 0xfffffffd);
    uint32 first = state != 0 ? r_u32(state) : 0x5f786567;
    uint32 expected = 0x5f786567;
    bool default_state = first == expected;
    if (default_state)
    {
        uint32 second = state != 0 ? r_u32(state + 4) : 0x5f5f5f5f;
        expected = 0x5f5f5f5f;
        default_state = second == expected;
    }
    if (default_state)
    {
        G3Function8006DAF4();
        flags = r_u32(player + 0x128);
        if ((flags & 0x2000) != 0)
        {
            const uint8 *previous_name = this->previous_name;
            uint32 previous = G3FindLevelResourceByNativeName(previous_name);
            ApplyResource(player, previous, 0, frame);
        }
        uint32 descriptor = r_u32(player + 0x1c);
        uint32 models = level_resources.Resource(descriptor)->models;
        uint32 model = r_u32(data + 0x1a0);
        w_u32(models, model);
        model = r_u32(data + 0x1a0);
        uint32 second = r_u32(data + 0x19c);
        uint32 third = r_u32(data + 0x198);
        w_u32(data + 0x1ac, model);
        w_u32(data + 0x1a8, second);
        w_u32(data + 0x1a4, third);
        this->DetachModelParts();
        changed = 1;
        this->BindModelParts();
        G3Function80043E70(player, 0);
        flags = r_u32(player + 0x128);
        w_u32(player + 0x128, flags & 0xffffdfff);
        w_u32(data + 0x184, 0);
        descriptor = r_u32(player + 0x1c);
        models = level_resources.Resource(descriptor)->models;
        model = r_u32(data + 0x1a0);
        w_u32(models + 4, model);
        descriptor = r_u32(player + 0x1c);
        level_resources.Resource(descriptor)->model_count = 2;
        descriptor = r_u32(player + 0x1c);
        this->previous_name = 0;
        level_resources.ModelResource(descriptor).detail_thresholds = 0;
    }
    else
    {
        uint32 resource = G3FindLevelResourceByName(state);
        bool costume = resource != 0;
        if (costume)
        {
            uint32 kind = r_u32(resource + 0x1c);
            expected = g3_costume_markers[0];
            first = r_u32(kind);
            costume = first == expected;
            if (costume)
            {
                uint32 second = r_u32(kind + 4);
                expected = g3_costume_markers[1];
                costume = second == expected;
            }
        }
        if (costume)
        {
            uint32 name = level_resources.Resource(resource)->name;
            expected = g3_costume_special_words[2];
            first = r_u32(name);
            bool special = false;
            if (first == expected)
            {
                uint32 second = r_u32(name + 4);
                expected = g3_costume_special_words[3];
                special = second == expected;
            }
            if (!special)
            {
                expected = g3_costume_special_words[4];
                if (first == expected)
                {
                    uint32 second = r_u32(name + 4);
                    expected = g3_costume_special_words[5];
                    special = second == expected;
                }
            }
            if (special)
            {
                flags = r_u32(player + 0x134);
                w_u32(player + 0x134, flags | 2);
            }
            const uint8 *previous_name = this->previous_name;
            bool same = false;
            if (previous_name != 0)
            {
                name = level_resources.Resource(resource)->name;
                first = ReadLe32(previous_name);
                uint32 current = r_u32(name);
                if (first == current)
                {
                    uint32 second = ReadLe32(previous_name + 4);
                    current = r_u32(name + 4);
                    same = second == current;
                }
            }
            if (!same)
            {
                G3Function8006DAF4();
                flags = r_u32(player + 0x128);
                if ((flags & 0x2000) != 0)
                {
                    previous_name = this->previous_name;
                    uint32 previous = G3FindLevelResourceByNativeName(previous_name);
                    ApplyResource(player, previous, 0, frame);
                }
                sint32 count = (sint16)level_resources.Resource(resource)->model_count;
                if (count != 0)
                {
                    uint32 descriptor = r_u32(player + 0x1c);
                    uint32 source = level_resources.Resource(resource)->models;
                    uint32 destination = level_resources.Resource(descriptor)->models;
                    uint32 model = r_u32(source);
                    w_u32(destination, model);
                    source = level_resources.Resource(resource)->models;
                    model = r_u32(source);
                    w_u32(data + 0x1ac, model);
                    source = level_resources.Resource(resource)->models;
                    model = r_u32(source);
                    G3Function80039834(model);
                    count = (sint16)level_resources.Resource(resource)->model_count;
                    bool second_model = count >= 2;
                    if (!second_model)
                    {
                        uint32 metadata = level_resources.ModelResource(resource).detail_thresholds;
                        if (metadata != 0)
                            second_model = r_s16(metadata) > 0;
                    }
                    if (second_model)
                    {
                        descriptor = r_u32(player + 0x1c);
                        source = level_resources.Resource(resource)->models;
                        destination = level_resources.Resource(descriptor)->models;
                        model = r_u32(source + 4);
                        w_u32(destination + 4, model);
                        source = level_resources.Resource(resource)->models;
                        model = r_u32(source + 4);
                        G3Function80039834(model);
                        source = level_resources.Resource(resource)->models;
                        model = r_u32(source + 4);
                        w_u32(data + 0x1a8, model);
                        source = level_resources.Resource(resource)->models;
                        model = r_u32(source + 4);
                        w_u32(data + 0x1a4, model);
                    }
                    else
                    {
                        source = level_resources.Resource(resource)->models;
                        model = r_u32(source);
                        w_u32(data + 0x1a8, model);
                        source = level_resources.Resource(resource)->models;
                        model = r_u32(source);
                        w_u32(data + 0x1a4, model);
                    }
                    uint32 metadata = level_resources.ModelResource(resource).detail_thresholds;
                    if (metadata != 0)
                    {
                        uint32 groups = (uint32)r_s16(metadata);
                        uint32 models_count = (uint32)(sint16)level_resources.Resource(resource)->model_count;
                        uint32 remaining = (groups + 1) * models_count;
                        while (remaining != 0)
                        {
                            uint32 offset = remaining << 2;
                            --remaining;
                            source = level_resources.Resource(resource)->models;
                            descriptor = r_u32(player + 0x1c);
                            destination = level_resources.Resource(descriptor)->models;
                            model = r_u32(source + offset - 4);
                            w_u32(destination + offset - 4, model);
                        }
                        descriptor = r_u32(player + 0x1c);
                        uint32 raw_count = level_resources.Resource(resource)->model_count;
                        level_resources.Resource(descriptor)->model_count = (uint16)raw_count;
                    }
                    descriptor = r_u32(player + 0x1c);
                    metadata = level_resources.ModelResource(resource).detail_thresholds;
                    level_resources.ModelResource(descriptor).detail_thresholds = metadata;
                }
                changed = 1;
                this->DetachModelParts();
                this->BindModelParts();
                ApplyResource(player, resource, 1, frame);
                flags = r_u32(player + 0x128);
                name = level_resources.Resource(resource)->name;
                this->previous_name = name != 0 ? level_resources.Name(name) : 0;
                w_u32(player + 0x128, flags | 0x2000);
                w_u32(data + 0x184, resource);
            }
        }
    }
    old_value = (uint32)(sint32)(sint16)raw_value;
    if (old_value != 0)
    {
        object = r_u32(game + 0x50);
        G3Function80043CF8(object, 0, old_value, frame, 0);
    }
    object = r_u32(game + 0x50);
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models);
    level_resources.Model(model).radius = 480;
    object = r_u32(game + 0x50);
    descriptor = r_u32(object + 0x1c);
    models = level_resources.Resource(descriptor)->models;
    model = r_u32(models);
    const G3PlayerModelDefaults &defaults = player_lifecycle.model_defaults;
    uint32 packed = defaults.center[0] | ((uint32)defaults.center[1] << 16);
    uint32 last = (uint32)(sint16)defaults.center[2];
    uint32 destination = model + 0x20;
    uint32 high_address = destination + 3;
    uint32 high_lane = high_address & 3;
    w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    uint32 low_lane = destination & 3;
    w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(model + 0x24, last);
    for (uint32 index = 0; index < 3; ++index)
    {
        object = r_u32(game + 0x50);
        descriptor = r_u32(object + 0x1c);
        models = level_resources.Resource(descriptor)->models;
        model = r_u32(models);
        uint32 component = defaults.half_extent[index];
        level_resources.Model(model).half_extent[index] = (uint16)component;
    }
    for (uint32 index = 0; index < 3; ++index)
    {
        object = r_u32(game + 0x50);
        uint32 component = defaults.half_extent[index];
        w_u16(object + 0xc8 + (index << 1), component);
    }
    if (changed != 0)
    {
        if (held != 0)
            G3Function8002A9AC(held, frame);
    }
    else if (held != 0)
        w_u32(data + 0x50, held);
    first = state != 0 ? r_u32(state) : 0x5f786567;
    expected = 0x5f786567;
    default_state = first == expected;
    if (default_state)
    {
        uint32 second = state != 0 ? r_u32(state + 4) : 0x5f5f5f5f;
        expected = 0x5f5f5f5f;
        default_state = second == expected;
    }
    if (!default_state)
        G3CopyString8008935C(game + 0x68c0, state);
    return changed;
}

uint32 G3CostumeState::ApplyResource(uint32 object, uint32 resource, uint32 enabled, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006F6D8, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x38;
    uint32 mode = 10;
    w_u32(frame + 0x40, enabled);
    uint32 player = r_u32(game + 0x50);
    uint32 data = r_u32(player + 0x24);
    uint32 count = 0;
    if (resource == 0)
        return count;
    uint32 commands = r_u32(resource + 0x1c);
    if (commands == 0)
        return count;
    uint32 first = r_u32(commands);
    uint32 expected = g3_costume_markers[0];
    if (first != expected)
        return count;
    uint32 second = r_u32(commands + 4);
    expected = g3_costume_markers[1];
    if (second != expected)
        return count;
    uint32 use_first = r_u32(commands + 8);
    G3Function80043E70(object, use_first);
    uint32 cursor = commands + 12;
    first = r_u32(commands + 12);
    expected = g3_costume_markers[2];
    if (first == expected)
        return count;
    first = r_u32(cursor);
    const uint32 modes[10] = { 0, 6, 1, 2, 3, 4, 5, 7, 8, 9 };
    for (;;)
    {
        for (uint32 index = 0; index < 10; ++index)
        {
            expected = g3_costume_markers[3 + index];
            if (first == expected)
            {
                uint32 selected = modes[index];
                if (mode != selected)
                    cursor += 4;
                mode = selected;
                break;
            }
        }
        uint32 value = r_u32(cursor);
        bool marker = false;
        for (uint32 index = 0; index < 10; ++index)
        {
            expected = g3_costume_markers[3 + index];
            if (value == expected)
            {
                mode = index == 4 ? 10 : modes[index];
                marker = true;
                break;
            }
        }
        if (!marker)
        {
            uint32 key = r_u32(cursor);
            expected = g3_costume_markers[2];
            if (key == expected)
                mode = 3;
            else
            {
                uint32 action = r_u32(frame + 0x40);
                if (action == 1)
                {
                    if (mode == 0)
                    {
                        uint32 descriptor = r_u32(object + 0x1c);
                        uint32 table = r_u32(descriptor + 0x10);
                        uint32 replacement = r_u32(cursor + 4);
                        uint32 previous = r_u32(table + (key << 2));
                        ++count;
                        w_u32(cursor + 8, previous);
                        descriptor = r_u32(object + 0x1c);
                        uint32 index = r_u32(cursor);
                        table = r_u32(descriptor + 0x10);
                        w_u32(table + (index << 2), replacement);
                        w_u16(object + 0x86, 0xffff);
                    }
                    if (mode == 6)
                    {
                        uint32 descriptor = r_u32(object + 0x1c);
                        uint32 index = r_u32(cursor);
                        uint32 replacement = r_u32(cursor + 4);
                        uint32 table = r_u32(descriptor + 0x2c);
                        uint32 previous = r_u32(table + (index << 2));
                        ++count;
                        w_u32(cursor + 8, previous);
                        descriptor = r_u32(object + 0x1c);
                        index = r_u32(cursor);
                        table = r_u32(descriptor + 0x2c);
                        w_u32(table + (index << 2), replacement);
                    }
                    if (mode == 2)
                    {
                        uint32 index = r_u32(cursor);
                        uint32 table = r_u32(data + 0x40);
                        uint32 replacement = r_u32(cursor + 4);
                        uint32 previous = r_u32(table + (index << 2));
                        index = r_u32(cursor);
                        ++count;
                        w_u32(cursor + 8, previous);
                        table = r_u32(data + 0x40);
                        w_u32(table + (index << 2), replacement);
                    }
                    if (mode == 3)
                    {
                        uint32 word = r_u32(cursor + 4);
                        w_u32(data + 0x48, word);
                        word = r_u32(cursor + 8);
                        w_u32(data + 0x4c, word);
                        word = r_u32(cursor);
                        w_u32(data + 0x44, word);
                        uint32 selected = G3FindLevelResourceByName(data + 0x48);
                        if (selected != 0)
                        {
                            uint32 created = G3SpawnResourceObject(0, selected, frame);
                            w_u32(data + 0x50, created);
                            uint32 flags = r_u32(created + 0x10);
                            w_u32(created + 0x10, flags | 0x800);
                            created = r_u32(data + 0x50);
                            flags = r_u32(created + 0x10);
                            w_u32(created + 0x10, flags | 0x400);
                        }
                        else
                            w_u32(data + 0x50, 0);
                        ++count;
                    }
                    if (mode == 4)
                    {
                        uint32 offset = r_u32(cursor);
                        uint32 address = data + offset;
                        if ((sint32)offset < 1000)
                        {
                            uint32 previous = r_s16(address);
                            uint32 replacement = r_u16(cursor + 4);
                            w_u32(cursor + 8, previous);
                            w_u16(address, replacement);
                        }
                        else
                        {
                            address = data + offset - 1000;
                            uint32 previous = r_u32(address);
                            uint32 replacement = r_u32(cursor + 4);
                            w_u32(cursor + 8, previous);
                            w_u32(address, replacement);
                        }
                        ++count;
                    }
                    if (mode == 5)
                    {
                        uint32 offset = r_u32(cursor);
                        if ((sint32)offset < 1000)
                        {
                            uint32 base = r_u32(data + 0x2c);
                            uint32 previous = r_s16(base + offset);
                            w_u32(cursor + 8, previous);
                            base = r_u32(data + 0x2c);
                            uint32 replacement = r_u16(cursor + 4);
                            w_u16(base + offset, replacement);
                        }
                        else
                        {
                            uint32 base = r_u32(data + 0x2c);
                            offset -= 1000;
                            uint32 previous = r_u32(base + offset);
                            w_u32(cursor + 8, previous);
                            base = r_u32(data + 0x2c);
                            uint32 replacement = r_u32(cursor + 4);
                            w_u32(base + offset, replacement);
                        }
                        ++count;
                    }
                    if (mode == 7)
                    {
                        uint32 flags = r_u32(player + 0x134);
                        w_u32(player + 0x134, (flags | 4) & 0xfffffff7);
                        for (uint32 index = 0; index < 8; ++index)
                        {
                            uint32 half = r_u16(cursor + (index << 1));
                            uint32 offset = index < 4 ? 0x240 : 0x242;
                            w_u16(data + offset + (index << 1), half);
                        }
                    }
                    if (mode == 8)
                    {
                        uint32 flags = r_u32(player + 0x18);
                        w_u32(player + 0x18, flags | 4);
                    }
                    if (mode == 9)
                    {
                        for (uint32 index = 0; index < 3; ++index)
                        {
                            uint32 half = r_u16(cursor + (index << 1));
                            voice_stream.override_values[index] = (uint16)half;
                        }
                    }
                }
                else if (action == 0)
                {
                    if (mode == 0)
                    {
                        ++count;
                        uint32 descriptor = r_u32(object + 0x1c);
                        uint32 table = r_u32(descriptor + 0x10);
                        uint32 previous = r_u32(cursor + 8);
                        w_u32(table + (key << 2), previous);
                        w_u16(object + 0x86, 0xffff);
                        w_u32(cursor + 8, 0);
                    }
                    if (mode == 6)
                    {
                        ++count;
                        uint32 index = r_u32(cursor);
                        uint32 descriptor = r_u32(object + 0x1c);
                        uint32 previous = r_u32(cursor + 8);
                        uint32 table = r_u32(descriptor + 0x2c);
                        w_u32(table + (index << 2), previous);
                        w_u32(cursor + 8, 0);
                    }
                    if (mode == 2)
                    {
                        ++count;
                        uint32 index = r_u32(cursor);
                        uint32 table = r_u32(data + 0x40);
                        uint32 previous = r_u32(cursor + 8);
                        w_u32(table + (index << 2), previous);
                        w_u32(cursor + 8, 0);
                    }
                    if (mode == 3)
                    {
                        uint32 word = g3_costume_special_words[0];
                        w_u32(data + 0x48, word);
                        word = g3_costume_special_words[1];
                        ++count;
                        w_u32(data + 0x44, 0);
                        w_u32(data + 0x4c, word);
                    }
                    if (mode == 4)
                    {
                        uint32 offset = r_u32(cursor);
                        if ((sint32)offset < 1000)
                        {
                            uint32 previous = r_u16(cursor + 8);
                            w_u16(data + offset, previous);
                        }
                        else
                        {
                            uint32 previous = r_u32(cursor + 8);
                            w_u32(data + offset - 1000, previous);
                        }
                        w_u32(cursor + 8, 0);
                        ++count;
                    }
                    if (mode == 5)
                    {
                        uint32 offset = r_u32(cursor);
                        uint32 base = r_u32(data + 0x2c);
                        if ((sint32)offset < 1000)
                        {
                            uint32 previous = r_u16(cursor + 8);
                            w_u16(base + offset, previous);
                        }
                        else
                        {
                            uint32 previous = r_u32(cursor + 8);
                            w_u32(base + offset - 1000, previous);
                        }
                        w_u32(cursor + 8, 0);
                        ++count;
                    }
                    if (mode == 7)
                    {
                        uint32 flags = r_u32(player + 0x134);
                        w_u32(player + 0x134, flags & 0xfffffff3);
                    }
                    if (mode == 8)
                    {
                        uint32 flags = r_u32(player + 0x18);
                        w_u32(player + 0x18, flags & 0xfffffffb);
                    }
                    if (mode == 9)
                    {
                        sint32 current = (sint16)voice_stream.override_values[0];
                        sint32 requested = r_s16(cursor);
                        if (current == requested)
                            voice_stream.override_values[0] = (uint16)(0xffff);
                    }
                }
                cursor += mode == 7 ? 16 : mode == 9 ? 8 : 12;
            }
        }
        first = r_u32(cursor);
        expected = g3_costume_markers[2];
        if (first == expected)
            return count;
    }
}

uint32 FindModelPartChannel(uint32 type, uint32 model)
{
    FUNCTION_MARKER(0x8006d93c, "SLUS_008.06");
    uint32 count = (uint32)(sint32)level_resources.Model(model).segment_count;
    uint32 cursor = level_resources.Model(model).segments;
    uint32 end = cursor + count * uint32(24);
    uint32 index = 0;
    uint32 result = 0xffffffff;
    while (cursor < end)
    {
        uint32 data = r_u32(cursor + 0x14);
        if (data != 0)
        {
            uint32 entries = r_u32(data + 8);
            if (entries != 0)
            {
                uint32 entry = r_u32(data + 12);
                uint32 limit = entry + (entries << 4);
                while (entry < limit)
                {
                    uint32 value = r_u8(entry + 4);
                    if (value == type)
                        result = index;
                    entry += 16;
                }
            }
        }
        cursor += 24;
        ++index;
    }
    return result;
}

uint32 G3CostumeState::DiscoverModelParts(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006d9d8, "SLUS_008.06");
    uint32 object = player_lifecycle.object_address;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 chain = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(chain);
    uint32 state = r_u32(object + 0x24);
    uint32 found = FindModelPartChannel(9, model);
    w_u16(state + 0x1b2, found);
    uint32 index = (uint32)(sint32)(sint16)(found & 0xffff);
    if (index != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 value = r_u32(table + index * uint32(24) + 20);
        w_u32(state + 0xf0, value);
    }
    found = FindModelPartChannel(8, model);
    w_u16(state + 0x1b4, found);
    index = (uint32)(sint32)(sint16)(found & 0xffff);
    if (index != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 value = r_u32(table + index * uint32(24) + 20);
        w_u32(state + 0xf4, value);
    }
    found = FindModelPartChannel(0, model);
    w_u16(state + 0x1b0, found);
    index = (uint32)(sint32)(sint16)(found & 0xffff);
    uint32 result = index << 1;
    if (index != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 entry = table + index * uint32(24);
        uint32 value = r_u32(entry + 20);
        w_u32(state + 0xf8, value);
        value = r_u32(entry + 20);
        uint32 data = r_u32(value + 12);
        result = r_u16(data + 12);
        w_u16(state + 0x18a, result);
    }
    return result;
}

uint32 G3CostumeState::DetachModelParts(void)
{
    FUNCTION_MARKER(0x8006db98, "SLUS_008.06");
    uint32 object = player_lifecycle.object_address;
    uint32 state = r_u32(object + 0x24);
    uint32 first = (uint32)(sint32)r_s16(state + 0x1b2);
    uint32 model = r_u32(state + 0x1ac);
    if (first != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 entry = table + first * uint32(24);
        w_u32(state + 0xfc, entry + 20);
        w_u32(entry + 20, 0);
    }
    uint32 second = (uint32)(sint32)r_s16(state + 0x1b4);
    if (first != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 entry = table + second * uint32(24);
        w_u32(state + 0x100, entry + 20);
        w_u32(entry + 20, 0);
    }
    uint32 third = (uint32)(sint32)r_s16(state + 0x1b0);
    uint32 result = third << 1;
    if (third != 0xffffffff)
    {
        uint32 table = level_resources.Model(model).segments;
        uint32 entry = table + third * uint32(24);
        result = entry + 20;
        w_u32(state + 0x104, result);
        w_u32(entry + 20, 0);
    }
    return result;
}

uint32 G3CostumeState::BindModelParts(void)
{
    FUNCTION_MARKER(0x8006dc34, "SLUS_008.06");
    uint32 object = player_lifecycle.object_address;
    uint32 state = r_u32(object + 0x24);
    uint32 model = r_u32(state + 0x1a8);
    if (model != 0)
    {
        uint32 first = (uint32)(sint32)r_s16(state + 0x1b2);
        uint32 table = level_resources.Model(model).segments;
        uint32 second = (uint32)(sint32)r_s16(state + 0x1b4);
        w_u32(state + 0x108, table + first * uint32(24) + 20);
        model = r_u32(state + 0x1a8);
        table = level_resources.Model(model).segments;
        uint32 third = (uint32)(sint32)r_s16(state + 0x1b0);
        w_u32(state + 0x10c, table + second * uint32(24) + 20);
        model = r_u32(state + 0x1a8);
        table = level_resources.Model(model).segments;
        w_u32(state + 0x110, table + third * uint32(24) + 20);
    }
    else
    {
        uint32 first = r_u32(state + 0xfc);
        uint32 second = r_u32(state + 0x100);
        uint32 third = r_u32(state + 0x104);
        w_u32(state + 0x108, first);
        w_u32(state + 0x10c, second);
        w_u32(state + 0x110, third);
    }
    model = r_u32(state + 0x1a4);
    if (model != 0)
    {
        uint32 first = (uint32)(sint32)r_s16(state + 0x1b2);
        uint32 table = level_resources.Model(model).segments;
        uint32 second = (uint32)(sint32)r_s16(state + 0x1b4);
        w_u32(state + 0x114, table + first * uint32(24) + 20);
        model = r_u32(state + 0x1a4);
        table = level_resources.Model(model).segments;
        uint32 third = (uint32)(sint32)r_s16(state + 0x1b0);
        w_u32(state + 0x118, table + second * uint32(24) + 20);
        model = r_u32(state + 0x1a4);
        table = level_resources.Model(model).segments;
        uint32 result = table + third * uint32(24) + 20;
        w_u32(state + 0x11c, result);
        return result;
    }
    uint32 first = r_u32(state + 0xfc);
    uint32 second = r_u32(state + 0x100);
    uint32 third = r_u32(state + 0x104);
    w_u32(state + 0x114, first);
    w_u32(state + 0x118, second);
    w_u32(state + 0x11c, third);
    return first;
}

uint32 G3CostumeState::RestoreFirstModelPart(uint32 state)
{
    uint32 destination = r_u32(state + 0xfc);
    uint32 value = r_u32(state + 0xf0);
    w_u32(destination, value);
    destination = r_u32(state + 0x108);
    value = r_u32(state + 0xf0);
    w_u32(destination, value);
    destination = r_u32(state + 0x114);
    value = r_u32(state + 0xf0);
    w_u32(destination, value);
    return value;
}

void G3CostumeState::ResetPlayerModelChannels(uint32 data)
{
    uint32 destination = r_u32(data + 0x100);
    w_u32(destination, 0);
    destination = r_u32(data + 0x10c);
    w_u32(destination, 0);
    destination = r_u32(data + 0x118);
    w_u32(destination, 0);
    destination = r_u32(data + 0xfc);
    w_u32(destination, 0);
    destination = r_u32(data + 0x108);
    w_u32(destination, 0);
    destination = r_u32(data + 0x114);
    w_u32(destination, 0);
    destination = r_u32(data + 0x104);
    uint32 channel = r_u32(data + 0xf8);
    w_u32(destination, channel);
    destination = r_u32(data + 0x110);
    channel = r_u32(data + 0xf8);
    w_u32(destination, channel);
    destination = r_u32(data + 0x11c);
    channel = r_u32(data + 0xf8);
    w_u32(destination, channel);
}
