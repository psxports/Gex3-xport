#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_code_registry.h"

G3NamedResourceTable named_resources;
G3LevelResourceList level_resources;

uint32 G3NamedResourceTable::Get(uint32 index) const
{
    uint32 wrapped = index & 0x1fffffff;
    if (wrapped < G3ResourceCount)
        return values[wrapped];
    return r_u32(0x800986ec + index * 8);
}

void G3NamedResourceTable::Set(uint32 index, uint32 value)
{
    values[index] = value;
}

static const char *const named_resource_names[] =
{
    "box_____",
    "sphere__",
    "shadow__",
    "shadow2_",
    "shadow3_",
    "hud_____",
    "flame___",
    "puffa___",
    "splata__",
    "dbg_cam_",
    "whack___",
    "fonts___",
    "gexeyes_",
    "pufstar_",
    "ptbug___",
    "coinfly_",
    "coinbon_",
    "coinpaw_",
    "sunglass",
    "waterfx_",
    "dbgfont_",
    "icecube_",
    "introfx_",
    "btimer__",
    "smokeb__",
    "starz___",
    "mapicon_",
    "spitpowr",
    "gxspit__",
    "spitpowr",
    "ammo____",
    "spitpowi",
    "gxspiti_",
    "spitpowf",
    "gxspitf_",
    "gatpoof_",
    "gathole_",
    "gexhead_",
    "fxgreen_",
    "remred__",
    "bossbar_",
};

typedef char G3NamedResourceNameCountCheck[
    sizeof(named_resource_names) / sizeof(named_resource_names[0]) == G3ResourceCount ? 1 : -1];

G3LevelHeader &G3LevelResourceList::Header(uint32 address) const
{
    if (address == file.address && file.bytes >= sizeof(G3LevelHeader))
        return *(G3LevelHeader *)file.data;
    return *(G3LevelHeader *)psx_addr(address, sizeof(G3LevelHeader));
}

const uint8 *G3LevelResourceList::Name(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.bytes >= 8 && offset <= file.bytes - 8)
        return file.data + offset;
    return (const uint8 *)psx_addr(address, 8);
}

G3PlacementGroup G3LevelResourceList::Group(uint32 address) const
{
    G3PlacementGroup group;
    group.members = 0;
    uint32 offset = address - file.address;
    if ((offset & 3) == 0 && file.bytes >= 4 && offset <= file.bytes - 4)
    {
        const uint32 *words = (const uint32 *)(file.data + offset);
        group.count = words[0];
        if (group.count <= (file.bytes - offset - 4) / 4)
            group.members = words + 1;
    }
    else
        group.count = r_u32(address);
    return group;
}

G3LevelPlacement &G3LevelResourceList::Placement(uint32 address) const
{
    uint32 offset = address - file.address;
    if ((offset & 3) == 0 && file.bytes >= sizeof(G3LevelPlacement) && offset <= file.bytes - sizeof(G3LevelPlacement))
        return *(G3LevelPlacement *)(file.data + offset);
    return *(G3LevelPlacement *)psx_addr(address, sizeof(G3LevelPlacement));
}

G3LevelModel &G3LevelResourceList::Model(uint32 address) const
{
    uint32 offset = address - file.address;
    if ((offset & 3) == 0 && file.bytes >= sizeof(G3LevelModel) && offset <= file.bytes - sizeof(G3LevelModel))
        return *(G3LevelModel *)(file.data + offset);
    return *(G3LevelModel *)psx_addr(address, sizeof(G3LevelModel));
}

G3ModelResource &G3LevelResourceList::ModelResource(uint32 address) const
{
    uint32 offset = address - file.address;
    if ((offset & 3) == 0 && file.bytes >= sizeof(G3ModelResource) && offset <= file.bytes - sizeof(G3ModelResource))
        return *(G3ModelResource *)(file.data + offset);
    return *(G3ModelResource *)psx_addr(address, sizeof(G3ModelResource));
}

G3LevelResource *G3LevelResourceList::Resource(uint32 address) const
{
    uint32 offset = address - file.address;
    if ((offset & 3) != 0 || file.bytes < sizeof(G3LevelResource) || offset > file.bytes - sizeof(G3LevelResource))
        return (G3LevelResource *)psx_addr(address, sizeof(G3LevelResource));
    return (G3LevelResource *)(file.data + offset);
}

uint32 G3LinkLevelResources(const G3LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003acc8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    named_resources.Clear();
    level_resources.InitializeLinks(level, frame);
    return level_resources.MarkActive(level);
}

void G3NamedResourceTable::Clear()
{
    FUNCTION_MARKER(0x8003ac34, "SLUS_008.06");
    for (uint32 index = 0; index < sizeof(named_resource_names) / sizeof(named_resource_names[0]); ++index)
        values[index] = 0;
}

void G3NamedResourceTable::Populate()
{
    for (uint32 index = 0; index < sizeof(named_resource_names) / sizeof(named_resource_names[0]); ++index)
    {
        uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)named_resource_names[index]);
        Set(index, resource);
    }
    uint32 icon = Get(G3ResourceMapicon);
    if (icon == 0)
    {
        icon = G3FindLevelResourceByNativeName((const uint8 *)"mapiconb");
        Set(G3ResourceMapicon, icon);
        if (icon == 0)
        {
            icon = G3FindLevelResourceByNativeName((const uint8 *)"mapiconc");
            Set(G3ResourceMapicon, icon);
            if (icon == 0)
            {
                icon = G3FindLevelResourceByNativeName((const uint8 *)"mapicond");
                Set(G3ResourceMapicon, icon);
            }
        }
    }
}

uint32 G3LevelResourceList::InitializeLinks(const G3LevelHeader &level, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8003aadc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 cursor = level.resources - file.address;
    uint32 idx = 0;
    uint32 offset = level.name - file.address;
    while (offset < file.bytes && file.data[offset] != 0x5f)
    {
        file.data[offset] |= 0x20;
        ++idx;
        offset = level.name + idx - file.address;
    }
    if (offset >= file.bytes)
        abort();
    named_resources.Populate();
    for (;;)
    {
        if ((cursor & 3) != 0 || file.bytes < 4 || cursor > file.bytes - 4)
            abort();
        uint32 address = *(const uint32 *)(file.data + cursor);
        uint32 sentinel = level.resources;
        if (address == sentinel)
            return sentinel;
        if (address != 0)
        {
            G3LevelResource *resource = Resource(address);
            LevelCodeBinding binding;
            uint32 target = G3FindLevelBehaviorByName(Name(resource->behavior_name), &binding);
            resource->handler = target;
            if (target != 0)
            {
                uint32 game = game_progress.game_root_address;
                if (binding.native_event != 0 || binding.native_module_event != 0)
                    binding.Invoke(0, game, 15, address, frame);
                else
                    G3DispatchStateEvent(target, 0, game, 15, address, frame);
            }
        }
        cursor += 4;
    }
}

uint32 G3LevelResourceList::MarkActive(const G3LevelHeader &level) const
{
    FUNCTION_MARKER(0x8003ac68, "SLUS_008.06");
    uint32 cursor = level.resources - file.address;
    for (;;)
    {
        if ((cursor & 3) != 0 || file.bytes < 4 || cursor > file.bytes - 4)
            abort();
        uint32 address = *(const uint32 *)(file.data + cursor);
        if (address == level.resources)
            return address;
        if (address != 0)
        {
            G3LevelResource *resource = Resource(address);
            if ((resource->flags & 0x40000000) != 0)
                resource->flags |= 2;
        }
        cursor += 4;
    }
}

bool G3LevelResourceList::ReadEntry(uint32 cursor, uint32 sentinel, uint32 &address) const
{
    uint32 offset = cursor - file.address;
    address = file.bytes >= 4 && offset <= file.bytes - 4 && (offset & 3) == 0
        ? *(const uint32 *)(file.data + offset) : r_u32(cursor);
    return address != sentinel;
}

uint32 G3LevelResourceList::Find(uint32 game, const uint8 *name, uint32 encoded_name) const
{
    uint32 table = Header(r_u32(game + 0x48)).resources;
    for (uint32 cursor = table;; cursor += 4)
    {
        uint32 address;
        if (!ReadEntry(cursor, table, address))
            return 0;
        if (address == 0)
            continue;
        const uint8 *candidate = Name(Resource(address)->name);
        if (name == 0)
            name = Name(encoded_name);
        if (ReadLe32(name) == ReadLe32(candidate) && ReadLe32(name + 4) == ReadLe32(candidate + 4))
            return address;
    }
}

uint32 G3FindLevelResourceByNativeName(const uint8 *name)
{
    FUNCTION_MARKER(0x8003aa48, "SLUS_008.06");
    return name != 0 ? level_resources.Find(game_progress.game_root_address, name, 0) : 0;
}

uint32 G3FindGameResource(uint32 name, uint32 game)
{
    return level_resources.Find(game, 0, name);
}

uint32 G3FindLevelResourceByName(uint32 name)
{
    if (name == 0)
        return 0;
    return G3FindLevelResourceByNativeName(level_resources.Name(name));
}

uint32 G3FindLevelBehaviorByName(const uint8 *name, LevelCodeBinding *native_binding)
{
    FUNCTION_MARKER(0x80039b78, "SLUS_008.06");
    if (native_binding != 0)
    {
        native_binding->native_event = 0;
        native_binding->native_module_event = 0;
    }
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 record = level_resources.Header(level).behaviors;
    while (record != 0)
    {
        const LevelBehaviorRecord &behavior = level_code_registry.Behavior(record);
        uint32 target = behavior.target;
        if (target == 0)
            return 0;
        uint32 first = ReadLe32(behavior.name);
        uint32 second = ReadLe32(name);
        if (first == second)
        {
            first = ReadLe32(behavior.name + 4);
            second = ReadLe32(name + 4);
            if (first == second)
            {
                if (native_binding != 0)
                {
                    uint32 block_offset;
                    const LevelCodeBinding *found = level_code_registry.Find(target, &block_offset);
                    if (found != 0 && block_offset == 0)
                        *native_binding = *found;
                }
                return target;
            }
        }
        record = behavior.link;
    }
    return 0;
}

uint32 G3CreateObjectFromResourceIndex(uint32 object, uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002A6F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = named_resources.Get(index);
    if ((sint32)index < G3ResourceCount && resource != 0)
        return G3SpawnResourceObject(object, resource, frame);
    return 0;
}


struct G3PropertyCommandEntry
{
    uint32 name_first;
    uint32 name_second;
    uint32 words;
};
static const G3PropertyCommandEntry g3_property_commands[19] = {
    {0x61727478, 0x6f666e69, 2},
    {0x6e656877, 0x5f656964, 3},
    {0x656c6f6e, 0x5f656764, 2},
    {0x65746f6e, 0x6e696172, 2},
    {0x676e6172, 0x5f5f7365, 7},
    {0x6f6c6576, 0x79746963, 3},
    {0x74696177, 0x5f6c7434, 2},
    {0x77696e61, 0x72646e61, 3},
    {0x65707974, 0x656d616e, 4},
    {0x67746e61, 0x6d72666f, 3},
    {0x656d6974, 0x5f5f5f5f, 3},
    {0x69646172, 0x5f5f7375, 3},
    {0x72786f62, 0x65676e61, 5},
    {0x6378616d, 0x646c6968, 3},
    {0x6b676973, 0x5f737965, 3},
    {0x636d756e, 0x5f6c6c6f, 3},
    {0x72626e75, 0x656c626b, 2},
    {0x6c636361, 0x5f5f5f5f, 3},
    {0x5f5f5f5f, 0x5f5f5f5f, 0},
};


uint32 G3SkipPropertyCommand(uint32 &cursor)
{
    FUNCTION_MARKER(0x80085b84, "SLUS_008.06");
    uint32 first_length = g3_property_commands[0].words;
    uint32 command = cursor;
    uint32 index = 0;
    if (first_length != 0)
    {
        uint32 three_first = G3PropertyValuePrefix;
        uint32 two = G3PropertyCommandPrefix;
        uint32 three_second = G3PropertyPointerPrefix;
        uint32 three_third = G3PropertyValuesPrefix;
        while (true)
        {
            const G3PropertyCommandEntry &entry = g3_property_commands[index];
            uint32 word = r_u32(command);
            uint32 expected = entry.name_first;
            if (word == expected)
            {
                uint32 tail = r_u32(command + 4);
                uint32 expected_tail = entry.name_second;
                if (tail == expected_tail)
                {
                    uint32 length = entry.words;
                    command += length << 2;
                    break;
                }
            }
            word = r_u32(command);
            if (word == three_first)
            {
                command += 12;
                break;
            }
            if (word == two)
            {
                command += 8;
                break;
            }
            if (word == three_second || word == three_third)
            {
                command += 12;
                break;
            }
            uint32 next = index + 1;
            uint32 length = g3_property_commands[next].words;
            index = next;
            if (length == 0)
                break;
        }
    }
    cursor = command;
    return g3_property_commands[index].words != 0;
}


uint32 G3FindPropertyValue(uint32 commands, const uint8 *name)
{
    FUNCTION_MARKER(0x80085ab0, "SLUS_008.06");
    game_progress.property_lookup_exhausted = 0;
    if (commands == 0)
        return 0;
    uint32 word = r_u32(commands);
    uint32 terminator = G3PropertyEndFirst;
    while (true)
    {
        if (word == terminator)
        {
            uint32 tail = r_u32(commands + 4);
            uint32 end_tail = G3PropertyEndSecond;
            if (tail == end_tail)
                return 0;
        }
        uint32 expected = ReadLe32(name);
        uint32 actual = r_u32(commands);
        if (actual == expected)
        {
            uint32 actual_tail = r_u32(commands + 4);
            uint32 expected_tail = ReadLe32(name + 4);
            if (actual_tail == expected_tail)
                return commands + 8;
        }
        uint32 skipped = G3SkipPropertyCommand(commands);
        if (skipped == 0)
        {
            game_progress.property_lookup_exhausted = 1;
            return 0;
        }
        terminator = G3PropertyEndFirst;
        word = r_u32(commands);
    }
}

uint32 G3SpawnPlacement(uint32 placement, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029938, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    G3LevelPlacement &entry = level_resources.Placement(placement);
    uint32 flags = entry.flags;
    uint32 original_resource = entry.resource;
    if ((flags & 0x18) != 0)
        return entry.object;
    if (original_resource == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    uint32 object = object_pool.Acquire(pool);
    if (object == 0)
        return 0;
    G3InitializePoolObject(object, original_resource, frame);
    uint32 animations = level_resources.Resource(original_resource)->animations;
    if (animations != 0 && AllocateObjectAnimation(object) == 0)
    {
        game = game_progress.game_root_address;
        pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
        object_pool.Release(pool, object);
        return 0;
    }
    flags = entry.flags;
    entry.object = object;
    entry.flags = flags | 8;
    w_u32(object + 0x20, placement);
    uint32 sequence = entry.custom_data;
    w_u32(object + 0x28, sequence);
    uint32 packed = ReadLe32((const uint8 *)entry.position);
    uint32 component = (uint32)(sint16)entry.position[2];
    uint32 destination = object + 0x58;
    uint32 high_address = destination + 3;
    uint32 high_lane = high_address & 3;
    uint32 low_lane = destination & 3;
    w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(object + 0x5c, component);
    uint32 words[2];
    words[0] = ReadLe32((const uint8 *)entry.rotation);
    words[1] = entry.rotation[2] | ((uint32)entry.rotation_aux << 16);
    for (uint32 word = 0; word < 2; ++word)
    {
        destination = object + 0x60 + (word << 2);
        high_address = destination + 3;
        high_lane = high_address & 3;
        low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    w_u16(object + 0x7c, 0);
    w_u16(object + 0x7a, 0);
    w_u16(object + 0x78, 0);
    w_u16(object + 0x84, 0xffff);
    w_u16(object + 0x82, 0xffff);
    w_u16(object + 0x80, 0xffff);
    for (uint32 copy = 0; copy < 2; ++copy)
    {
        destination = object + (copy == 0 ? 0x88 : 0x70);
        if (copy == 0)
        {
            uint32 source = object + 0x58;
            high_address = source + 3;
            high_lane = high_address & 3;
            low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            component = (uint32)r_s16(source + 4);
        }
        else
        {
            packed = ReadLe32((const uint8 *)entry.position);
            component = (uint32)(sint16)entry.position[2];
        }
        high_address = destination + 3;
        high_lane = high_address & 3;
        low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
        w_u16(destination + 4, component);
    }
    uint32 resource = r_u32(object + 0x1c);
    uint32 models = level_resources.Resource(resource)->models;
    uint32 model = r_u32(models);
    resource = r_u32(object + 0x1c);
    component = level_resources.Model(model).half_extent[0];
    w_u16(object + 0xc8, component);
    models = level_resources.Resource(resource)->models;
    model = r_u32(models);
    component = level_resources.Model(model).half_extent[1];
    w_u16(object + 0xca, component);
    models = level_resources.Resource(resource)->models;
    model = r_u32(models);
    component = level_resources.Model(model).half_extent[2];
    w_u16(object + 0xcc, component);
    flags = level_resources.Resource(resource)->flags;
    if ((flags & 0x100) != 0)
        CreateObjectShadow(object, frame);
    w_u16(object + 0x68, 0x1000);
    w_u16(object + 0x6a, 0x1000);
    w_u16(object + 0x6c, 0x1000);
    flags = entry.flags;
    if ((flags & 0x200) != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x20000000);
    }
    flags = entry.flags;
    if ((flags & 0x2000) != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x400);
    }
    resource = entry.resource;
    flags = level_resources.Resource(resource)->flags;
    if ((flags & 0x80) != 0)
    {
        flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 8);
    }
    resource = entry.resource;
    flags = level_resources.Resource(resource)->flags;
    if ((flags & 0x800) != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x800);
    }
    if (FindObjectPaths(object, 0) == 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, (flags & 0xfdffffff) | 0x100000);
    }
    component = entry.rotation_aux;
    game = game_progress.game_root_address;
    w_u16(object + 0x8e, component);
    pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3InsertObjectInCategory(pool, object, frame);
    uint32 callback = level_resources.Resource(original_resource)->handler;
    w_u32(object + 0xec, callback);
    resource = entry.resource;
    flags = level_resources.Resource(resource)->flags;
    if ((flags & 0x1000) != 0)
    {
        game = game_progress.game_root_address;
        uint32 level = r_u32(game + 0x48);
        uint32 terrain = level_resources.Header(level).root;
        static const uint16 axis_extent[3][3] = {{0, 0, 0xff00}, {0, 0x100, 0}, {0x100, 0, 0}};
        uint16 lower[4];
        uint16 upper[4];
        uint16 upper_original[3];
        uint32 axis = 0;
        do
        {
            for (uint32 component_index = 0; component_index < 3; ++component_index)
            {
                uint32 position = r_u16(object + 0x58 + component_index * 2);
                uint32 radius = axis_extent[axis][component_index];
                lower[component_index] = (uint16)(position - radius);
            }
            for (uint32 component_index = 0; component_index < 3; ++component_index)
            {
                uint32 position = r_u16(object + 0x58 + component_index * 2);
                uint32 radius = axis_extent[axis][component_index];
                upper[component_index] = (uint16)(position + radius);
            }
            for (uint32 component_index = 0; component_index < 3; ++component_index)
            {
                upper_original[component_index] = upper[component_index];
            }
            G3Function800622EC(terrain, (uint8 *)upper, (const uint8 *)lower, object, frame);
            if (r_u32(object + 0xf8) != 0)
                break;
            G3Function800622EC(terrain, (uint8 *)lower, (const uint8 *)upper_original, object, frame);
            if (r_u32(object + 0xf8) != 0)
                break;
            axis += 1;
        } while (axis < 3);
    }
    G3DispatchObjectInitialization(object, frame);
    flags = level_resources.Resource(original_resource)->event_flags;
    if ((flags & 0x20000000) != 0)
        G3Function800193F8(0x20000000, object, frame);
    return object;
}

uint32 G3SpawnPlacementGroup(uint32 placement, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002A930, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 list = level_resources.Placement(placement).group;
    if (list == 0)
        return G3SpawnPlacement(placement, frame);
    uint32 result = 0;
    uint32 remaining = level_resources.Group(list).count;
    uint32 index = 0;
    uint32 current = list + 4;
    while (remaining != 0)
    {
        const G3PlacementGroup group = level_resources.Group(list);
        uint32 entry = group.members != 0 && index < group.count ? group.members[index] : r_u32(current);
        ++index;
        if (entry != 0)
            result = G3SpawnPlacement(entry, frame);
        remaining -= 1;
        current += 4;
    }
    return result;
}

uint32 G3SpawnNearbyPlacements(uint32 placement, uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002AA0C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    const G3LevelPlacement &entry = level_resources.Placement(placement);
    uint32 descriptor = entry.resource;
    G3FillMemory80086094(frame + 0x18, 0, 8);
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 offset = component << 1;
        uint32 position = entry.position[component];
        uint32 origin = r_u16(camera + offset);
        w_u16(frame + 0x18 + offset, position - origin);
    }
    uint32 words[2];
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 source = frame + 0x18 + (word << 2);
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
        words[word] = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 destination = frame + 0x10 + (word << 2);
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    uint32 x = (uint32)r_s16(frame + 0x10);
    uint32 xx = x * x;
    uint32 y = (uint32)r_s16(frame + 0x12);
    uint32 yy = y * y;
    uint32 z = (uint32)r_s16(frame + 0x14);
    uint32 zz = z * z;
    uint32 result = xx + yy;
    uint32 distance = result + zz;
    if (descriptor != 0)
    {
        uint32 radius = (uint32)level_resources.Resource(descriptor)->activation_radius;
        uint32 limit = radius * radius;
        result = (sint32)distance < (sint32)limit ? 1 : 0;
        if (result != 0)
            return G3SpawnPlacementGroup(placement, frame);
    }
    return result;
}

uint32 G3PlacementResourceOrdinal(uint32 placement)
{
    FUNCTION_MARKER(0x80039DFC, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 current = level_resources.Header(level).placements;
    uint32 resource = level_resources.Placement(placement).resource;
    uint32 count = 0;
    while (current != placement)
    {
        uint32 candidate = level_resources.Placement(current).resource;
        if (candidate == resource)
            count += 1;
        current += 0x34;
    }
    return count;
}

void G3DisablePlacement(uint32 placement, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800151D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (placement == 0)
        return;
    G3LevelPlacement &entry = level_resources.Placement(placement);
    uint32 flags = entry.flags;
    entry.flags = flags | 0x80;
    uint32 object = entry.object;
    if (object == 0 || (flags & 0x80) != 0)
        return;
    uint32 target = r_u32(object + 0xec);
    if (target != 0)
    {
        uint32 game = game_progress.game_root_address;
        G3DispatchStateEvent(target, object, game, 22, 0, frame);
    }
}

void G3EnablePlacement(uint32 placement, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015238, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (placement == 0)
        return;
    G3LevelPlacement &entry = level_resources.Placement(placement);
    uint32 flags = entry.flags;
    uint32 object = entry.object;
    entry.flags = flags & 0xffffff7f;
    if (object == 0 || (flags & 0x80) == 0)
        return;
    uint32 target = r_u32(object + 0xec);
    if (target != 0)
    {
        uint32 game = game_progress.game_root_address;
        G3DispatchStateEvent(target, object, game, 23, 0, frame);
    }
}

uint32 G3DispatchPlacementStart(uint32 records, uint32 count, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002ab10, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.main_flags;
    uint32 frame = guest_stack - 0x20;
    if ((flags & 0x10) != 0)
        return flags & 0x10;
    uint32 end = records + count * uint32(0x34);
    while (records < end)
    {
        uint32 descriptor = level_resources.Placement(records).resource;
        if (descriptor != 0)
        {
            uint32 target = level_resources.Resource(descriptor)->handler;
            if (target != 0)
            {
                game = game_progress.game_root_address;
                G3DispatchStateEvent(target, 0, game, 12, records, frame);
            }
        }
        records += 0x34;
    }
    return 0;
}

uint32 G3DispatchPlacementReset(uint32 records, uint32 count, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002abb8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 end = records + count * 52;
    while (records < end)
    {
        uint32 descriptor = level_resources.Placement(records).resource;
        if (descriptor != 0)
        {
            uint32 target = level_resources.Resource(descriptor)->handler;
            if (target != 0)
            {
                uint32 game = game_progress.game_root_address;
                G3DispatchStateEvent(target, 0, game, 5, records, frame);
            }
        }
        records += 52;
    }
    return 0;
}

uint32 G3ResetPlacementFlags(uint32 game)
{
    FUNCTION_MARKER(0x8002ac44, "SLUS_008.06");
    uint32 level = r_u32(game + 0x48);
    uint32 root = level_resources.Header(level).root;
    sint32 count = (sint32)level_resources.Header(level).placement_count;
    uint32 record = r_u32(root + 0x14);
    if (count <= 0)
        return level;
    for (sint32 index = 0; index < count; ++index, record += 0x34)
    {
        G3LevelPlacement &placement = level_resources.Placement(record);
        uint32 flags = placement.flags;
        if ((flags & 0x10) != 0)
        {
            uint32 descriptor = placement.resource;
            if (descriptor != 0 && (level_resources.Resource(descriptor)->flags & 0x100000) == 0)
                placement.flags = (flags & 0xffffffef) | 0x4000;
        }
    }
    return 0;
}

uint32 G3SetLevelCheckpoint(uint32 object, uint32 game, uint32 script)
{
    FUNCTION_MARKER(0x80039e48, "SLUS_008.06");
    uint32 settings = r_u32(object + 0x20);
    uint32 angle = (uint32)(sint32)r_s16(settings + 0xc);
    uint32 sine = G3Function8005B470(angle);
    uint32 offset = (uint32)((sint32)(sine << 8) >> 12);
    uint32 position = r_u16(object + 0x58);
    uint32 level = r_u32(game + 0x48);
    level_resources.Header(level).start_position[0] = (uint16)(position + offset);
    settings = r_u32(object + 0x20);
    angle = (uint32)(sint32)r_s16(settings + 0xc);
    uint32 cosine = G3Function8005B590(angle);
    offset = (uint32)((sint32)(cosine << 8) >> 12);
    position = r_u16(object + 0x5a);
    level = r_u32(game + 0x48);
    level_resources.Header(level).start_position[1] = (uint16)(position + offset);
    level = r_u32(game + 0x48);
    position = r_u16(object + 0x5c);
    level_resources.Header(level).start_position[2] = (uint16)(position);
    level = r_u32(game + 0x48);
    level_resources.Header(level).start_script = script;
    collectibles.SaveCheckpoint(game);
    return 0;
}

uint32 G3SelectDetailModel(uint32 object, const G3ModelResource &descriptor, uint32 depth)
{
    FUNCTION_MARKER(0x800338e4, "SLUS_008.06");
    uint32 thresholds = descriptor.detail_thresholds;
    uint32 index = (uint32)r_s16(object + 0xa2);
    if (thresholds != 0)
    {
        uint32 offset = thresholds - level_resources.file.address;
        bool local = (offset & 1) == 0 && level_resources.file.bytes >= 2 && offset <= level_resources.file.bytes - 2;
        const uint16 *table = local ? (const uint16 *)(level_resources.file.data + offset) : 0;
        uint32 count = local ? table[0] : ReadLe16((const uint8 *)psx_addr(thresholds, 2));
        thresholds += 2;
        if (count != 0)
        {
            local = local && count * 2 <= level_resources.file.bytes - offset - 2;
            const uint8 *external = local ? 0 : (const uint8 *)psx_addr(thresholds, count * 2);
            uint32 step = 0;
            sint32 signed_depth = (sint32)(depth << 16) >> 16;
            do
            {
                sint32 threshold = (sint16)(local ? table[step + 1] : ReadLe16(external + step * 2));
                ++step;
                if (threshold >= signed_depth)
                    break;
                uint32 stride = (uint32)(sint16)descriptor.resource.model_count;
                --count;
                index += stride;
            } while ((count & 0xffff) != 0);
        }
    }
    uint32 models = descriptor.resource.models;
    uint32 entry = models + (index << 2);
    uint32 offset = entry - level_resources.file.address;
    if ((offset & 3) == 0 && level_resources.file.bytes >= 4 && offset <= level_resources.file.bytes - 4)
        return *(const uint32 *)(level_resources.file.data + offset);
    return ReadLe32((const uint8 *)psx_addr(entry, 4));
}
