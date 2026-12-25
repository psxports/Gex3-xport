#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"

G3Collectibles collectibles;

void G3Collectibles::Clear()
{
    depth = 0;
    position_base = 0;
    position_count = 0;
    state_base = 0;
    positions_ready = false;
    states_ready = false;
}

void G3Collectibles::Allocate(uint32 game, uint32 entries)
{
    Clear();
    // retain allocation order and the two script-visible selectors
    uint32 points = game_progress.mempack.Allocate(entries * 6);
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.item_positions = points;
    else
        w_u32(game + 0x68ac, points);
    uint32 table = game_progress.mempack.Allocate(capacity);
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.item_states = table;
    else
        w_u32(game + 0x68b0, table);
    depth = game_progress.mempack.depth;
    position_base = points;
    position_count = entries <= capacity ? entries : 0;
    state_base = table;
}

void G3Collectibles::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0)
        return;
    if (position_count != 0 && (address - position_base < position_count * 6 || position_base - address < bytes))
    {
        position_count = 0;
        positions_ready = false;
    }
    if (state_base != 0 && (address - state_base < capacity || state_base - address < bytes))
    {
        state_base = 0;
        states_ready = false;
    }
}

uint8 *G3Collectibles::StateAt(uint32 address)
{
    uint32 index = address - state_base;
    return states_ready && index < capacity ? &states[index] : 0;
}

G3CoinPosition *G3Collectibles::PositionAt(uint32 address)
{
    uint32 offset = address - position_base;
    if (!positions_ready || offset >= position_count * 6 || offset % 6 != 0)
        return 0;
    return &positions[offset / 6];
}

uint8 *G3Collectibles::ScriptWord(uint32 address, uint32 &size)
{
    if ((address & 3) != 0)
        return 0;
    size = 4;
    uint8 *state = StateAt(address);
    if (state != 0)
        return state;
    uint32 offset = address - position_base;
    if (!positions_ready || offset >= position_count * 6)
        return 0;
    // odd counts leave the high halfword in allocation padding
    if (position_count * 6 - offset == 2)
        size = 2;
    return (uint8 *)positions + offset;
}

bool G3Collectibles::HasScriptWord(uint32 address)
{
    uint32 size;
    return ScriptWord(address, size) != 0;
}

void G3Collectibles::SaveCheckpoint(uint32 game)
{
    uint32 entries = game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0);
    for (uint32 index = 0; index < capacity; ++index)
    {
        uint8 *state = StateAt(entries + index);
        if (state != 0)
        {
            if (*state == collected)
                *state = saved;
        }
        else if (r_u8(entries + index) == collected)
            w_u8(entries + index, saved);
    }
}

uint32 G3Collectibles::HandleEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045cac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
    case 1:
        this->InitializeObject(object, frame);
        return 1;
    case 2:
        this->UpdateObject(object, game, frame);
        return 1;
    case 3:
    case 8:
    case 0x7e7:
        this->BeginPickup(object);
        return 1;
    case 4:
        this->StorePosition(object, game);
        return 1;
    case 10:
        this->InitializeLevel(game);
        return 1;
    case 11:
        this->RestoreCheckpoint(game);
        return 1;
    case 15:
        if (payload != 0)
            named_resources.Set(G3ResourceCoinfly, payload);
        return 1;
    case 0x7e1:
    {
        uint32 value = r_u32(payload);
        this->Respawn(game, value, frame);
        return 1;
    }
    case 0x7e4:
        this->BeginPickup(object);
        G3Function800193F8(0x01000000, object, frame);
        return 1;
    default:
        return 0;
    }
}

void G3Collectibles::InitializeLevel(uint32 game)
{
    FUNCTION_MARKER(0x80045e7c, "SLUS_008.06");
    uint32 level = r_u32(game + 0x48);
    uint32 next_id = level_resources.Header(level).item_count;
    uint32 record = level_resources.Header(level).placements;
    uint32 count = level_resources.Header(level).placement_count;
    ++next_id;
    uint32 target = named_resources.Get(G3ResourceCoinfly);
    uint32 index = 0;
    if ((sint32)count > 0)
    {
        do
        {
            G3LevelPlacement &placement = level_resources.Placement(record);
            if (placement.resource == target)
            {
                placement.item_id = (uint16)next_id;
                ++next_id;
                placement.item_count = 1;
            }
            level = r_u32(game + 0x48);
            count = level_resources.Header(level).placement_count;
            ++index;
            record += 0x34;
        } while ((sint32)index < (sint32)count);
    }
    level = r_u32(game + 0x48);
    game_progress.level_item_count = 0;
    game_progress.fifty_reward_claimed = 0;
    uint32 entries = level_resources.Header(level).item_count;
    uint32 destination = game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac);
    if (destination == position_base && destination != 0 && entries == position_count)
    {
        memset(positions, 0, entries * sizeof(G3CoinPosition));
        positions_ready = true;
    }
    else
        G3FillMemory80086094(destination, 0, entries * 6);
    destination = game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0);
    if (destination == state_base && destination != 0)
    {
        memset(states, available, sizeof(states));
        states_ready = true;
    }
    else
        G3FillMemory80086094(destination, 0, capacity);
}

uint32 G3Collectibles::RestoreCheckpoint(uint32 game)
{
    FUNCTION_MARKER(0x80045e2c, "SLUS_008.06");
    uint32 cursor = game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0);
    game_progress.level_item_count = 0;
    for (uint32 index = 0; index < capacity; ++index)
    {
        uint8 *state = StateAt(cursor);
        uint32 value = state != 0 ? *state : r_u8(cursor);
        if (value == saved)
        {
            ++game_progress.level_item_count;
        }
        else if (state != 0)
            *state = available;
        else
            w_u8(cursor, available);
        ++cursor;
    }
    return 0;
}

uint32 G3Collectibles::Remaining(uint32 object)
{
    uint32 intro = r_u32(object + 0x20);
    if (intro == 0)
        return 0;
    uint32 offset = (uint32)(sint16)level_resources.Placement(intro).item_id;
    if (offset == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 begin = (game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0)) + offset;
    sint32 count = (sint16)level_resources.Placement(intro).item_count;
    uint32 cursor = begin - 1;
    uint32 remaining = 0;
    for (sint32 index = 0; index < count; ++index)
    {
        const uint8 *state = StateAt(cursor);
        if ((state != 0 ? *state : r_u8(cursor)) == available)
            ++remaining;
        ++cursor;
    }
    return remaining;
}

uint32 G3Collectibles::Reserve(uint32 object)
{
    FUNCTION_MARKER(0x80046064, "SLUS_008.06");
    uint32 intro = r_u32(object + 0x20);
    if (intro == 0)
        return 0xffffffff;
    sint32 offset = (sint16)level_resources.Placement(intro).item_id;
    if (offset == 0)
        return 0xffffffff;
    uint32 game = game_progress.game_root_address;
    uint32 table = game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0);
    uint32 first = table + (uint32)offset;
    sint32 count = (sint16)level_resources.Placement(intro).item_count;
    uint32 cursor = first - 1;
    if (count <= 0)
        return 0xffffffff;
    sint32 index = 0;
    do
    {
        uint8 *state = StateAt(cursor);
        uint32 occupied = state != 0 ? *state : r_u8(cursor);
        if (occupied == available)
        {
            if (state != 0)
                *state = active;
            else
                w_u8(cursor, active);
            return (uint32)index;
        }
        ++index;
        ++cursor;
    } while (index < count);
    return 0xffffffff;
}

uint32 G3Collectibles::Spawn(uint32 object, uint32 x, uint32 y, uint32 z, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800460e8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 first = r_u32(guest_stack + 0x10);
    uint32 second = r_u32(guest_stack + 0x14);
    uint32 intro = r_u32(object + 0x20);
    uint32 third = r_u32(guest_stack + 0x18);
    if (intro == 0)
        return 0;
    if ((sint16)level_resources.Placement(intro).item_id == 0)
        return 0;
    uint32 resource = named_resources.Get(G3ResourceCoinfly);
    if (resource == 0)
        return 0;
    uint32 descriptor = r_u32(object + 0x1c);
    if (descriptor == resource)
        return 0;
    uint32 slot = this->Reserve(object);
    if (slot == 0xffffffff)
        return 0;
    uint32 height = r_u16(object + 0x5c);
    w_u16(object + 0x5c, height + 0x80);
    uint32 created = G3SpawnResourceObject(object, resource, frame);
    height = r_u16(object + 0x5c);
    w_u16(object + 0x5c, height - 0x80);
    if (created == 0)
        return created;
    uint32 state = created + 0x128;
    w_u32(created + 0x20, 0);
    w_u16(created + 0x68, 0x1000);
    w_u16(created + 0x6a, 0x1000);
    w_u16(created + 0x6c, 0x1000);
    if (x != 0 || y != 0 || z != 0 || first != 0 || second != 0 || third != 0)
    {
        descriptor = r_u32(created + 0x1c);
        w_u32(created + 0x104, x);
        w_u32(created + 0x110, first);
        w_u32(created + 0x108, y);
        w_u32(created + 0x114, second);
        w_u32(created + 0x10c, z);
        w_u32(created + 0x118, third);
        uint32 flags = level_resources.Resource(descriptor)->flags;
        if ((flags & 0x100) != 0)
        {
            uint32 node = r_u32(created + 0xe4);
            if (node != 0)
            {
                w_u16(node + 0x22, 0);
                w_u32(created + 0xe4, 0);
            }
            node = r_u32(created + 0xe8);
            if (node != 0)
            {
                w_u16(node + 0x22, 0);
                w_u32(created + 0xe8, 0);
            }
        }
        flags = r_u32(created + 0x14);
        w_u32(created + 0x14, flags | 0x40);
        flags = r_u32(state);
        w_u32(state, flags | 2);
    }
    uint32 flags = r_u32(state);
    w_u32(state + 0x10, 0x1c2);
    w_u32(state, flags | 4);
    intro = r_u32(object + 0x20);
    uint32 offset = level_resources.Placement(intro).item_id;
    w_u16(state + 0x16, offset + slot);
    return created;
}

uint32 G3Collectibles::Scatter(uint32 object, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800374fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 intro = r_u32(object + 0x20);
    if (intro == 0)
        return incoming_v0;
    uint32 result = (uint32)(sint16)level_resources.Placement(intro).item_id;
    if (result == 0)
        return result;
    sint32 count = (sint16)level_resources.Placement(intro).item_count;
    if (count <= 0)
        return result;
    for (sint32 index = 0; index < count; ++index)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 x = (uint32)(random % 30) - 15;
        random = (sint32)game_random.Next();
        w_u32(frame + 0x10, 0);
        w_u32(frame + 0x14, 0);
        w_u32(frame + 0x18, 0xfffffffa);
        w_u32(frame + 0x1c, 0);
        w_u32(frame + 0x20, 0);
        w_u32(frame + 0x24, 0);
        uint32 y = (uint32)(random % 30) - 15;
        uint32 spawned = this->Spawn(object, x, y, 30, frame);
        if (spawned != 0)
        {
            uint32 z = r_u16(spawned + 0x5c);
            w_u16(spawned + 0x5c, z + 0x100);
        }
    }
    return 0;
}

void G3Collectibles::ActivateNearby(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026A9C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 resource = named_resources.Get(G3ResourceCoinfly);
    if (resource == 0)
        return;
    uint32 name = level_resources.Resource(resource)->behavior_name;
    uint32 target = G3FindLevelBehaviorByName(level_resources.Name(name));
    uint32 state_address = game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0);
    w_u32(frame + 0x18, 0);
    uint32 level = r_u32(game + 0x48);
    uint32 count = level_resources.Header(level).item_count;
    uint32 camera = r_u32(game + 0x4c);
    if (count == 0)
        return;
    for (;;)
    {
        const uint8 *state = StateAt(state_address);
        if ((state != 0 ? *state : r_u8(state_address)) == dormant)
        {
            uint32 index = r_u32(frame + 0x18);
            uint32 point = (game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac)) + index * 6;
            const G3CoinPosition *position = PositionAt(point);
            uint32 first = r_u16(camera);
            uint32 second = position != 0 ? position->x : r_u16(point);
            uint32 difference = first - second;
            sint32 component = (sint32)(difference << 16) >> 16;
            uint32 distance = (uint32)component * (uint32)component;
            w_u16(frame + 0x10, difference);
            first = r_u16(camera + 2);
            second = position != 0 ? position->y : r_u16(point + 2);
            difference = first - second;
            component = (sint32)(difference << 16) >> 16;
            uint32 square_y = (uint32)component * (uint32)component;
            w_u16(frame + 0x12, difference);
            first = r_u16(camera + 4);
            second = position != 0 ? position->z : r_u16(point + 4);
            difference = first - second;
            component = (sint32)(difference << 16) >> 16;
            uint32 square_z = (uint32)component * (uint32)component;
            w_u16(frame + 0x14, difference);
            uint32 radius = level_resources.Resource(resource)->activation_radius;
            distance += square_y;
            distance += square_z;
            if (radius * radius >= distance)
            {
                uint32 current_game = game_progress.game_root_address;
                G3DispatchStateEvent(target, 0, current_game, 2017, frame + 0x18, frame);
            }
        }
        level = r_u32(game + 0x48);
        uint32 index = r_u32(frame + 0x18);
        count = level_resources.Header(level).item_count;
        ++index;
        w_u32(frame + 0x18, index);
        ++state_address;
        if (index >= count)
            break;
    }
}

void G3Collectibles::Respawn(uint32 game, uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800462d4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 data = named_resources.Get(G3ResourceCoinfly);
    uint32 object = G3SpawnResourceObject(0, data, frame);
    if (object == 0)
        return;
    uint32 points = game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac);
    w_u32(object + 0x138, 0x1c2);
    uint32 flags = r_u32(object + 0x128);
    w_u32(object + 0x128, flags | 4);
    w_u16(object + 0x13e, index + 1);
    uint32 point = points + index * 6;
    const G3CoinPosition *position = PositionAt(point);
    w_u16(object + 0x58, position != 0 ? position->x : r_u16(point));
    w_u16(object + 0x5a, position != 0 ? position->y : r_u16(point + 2));
    w_u16(object + 0x5c, position != 0 ? position->z : r_u16(point + 4));
    uint32 address = (game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0)) + index;
    uint8 *state = StateAt(address);
    if (state != 0)
        *state = active;
    else
        w_u8(address, active);
}

uint32 G3Collectibles::ItemId(uint32 object) const
{
    FUNCTION_MARKER(0x80046384, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x20);
    if (descriptor != 0)
        return (uint32)(sint16)level_resources.Placement(descriptor).item_id;
    return (uint32)(sint32)r_s16(object + 0x13e);
}

uint32 G3Collectibles::InitializeObject(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800463ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    w_u32(object + 0x134, 0);
    w_u16(object + 0x13e, 0);
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x80);
    uint32 mode = r_u32(object + 0x128);
    uint32 parent = r_u32(object + 0x2c);
    w_u32(object + 0x128, mode & 0xfffffffe);
    if (parent != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x100000);
    }
    flags = r_u32(object + 0x10);
    w_u32(object + 0x40, 0);
    w_u32(object + 0x10, flags | 0x40);
    G3Function80036D1C(object, 0x100, 0x500, frame);
    uint32 position = r_u16(object + 0x5c);
    uint32 baseline = r_u16(object + 0xe0);
    w_u16(object + 0x13c, position - baseline);
    flags = r_u32(object + 0x10);
    uint32 result = flags & 0xf7ffffff;
    w_u32(object + 0x10, result);
    return result;
}

void G3Collectibles::StorePosition(uint32 object, uint32 game)
{
    FUNCTION_MARKER(0x80046458, "SLUS_008.06");
    uint32 index = this->ItemId(object);
    if (index == 0)
        return;
    uint32 level = r_u32(game + 0x48);
    uint32 count = level_resources.Header(level).item_count;
    if ((sint32)count < (sint32)index)
        return;
    uint32 address = (game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0)) + index - 1;
    uint8 *slot = StateAt(address);
    uint32 state = slot != 0 ? *slot : r_u8(address);
    if (state == collected || state == saved)
        return;
    if (slot != 0)
        *slot = dormant;
    else
        w_u8(address, dormant);
    uint32 offset = (index - 1) * 6;
    uint32 point = (game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac)) + offset;
    uint32 coordinate = r_u16(object + 0x58);
    G3CoinPosition *position = PositionAt(point);
    if (position != 0)
        position->x = (uint16)coordinate;
    else
        w_u16(point, coordinate);
    point = (game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac)) + offset;
    coordinate = r_u16(object + 0x5a);
    position = PositionAt(point);
    if (position != 0)
        position->y = (uint16)coordinate;
    else
        w_u16(point + 2, coordinate);
    point = (game == G3LevelBindings::root ? game_progress.level_bindings.item_positions : r_u32(game + 0x68ac)) + offset;
    coordinate = r_u16(object + 0x5c);
    position = PositionAt(point);
    if (position != 0)
        position->z = (uint16)coordinate;
    else
        w_u16(point + 4, coordinate);
}

uint32 G3Collectibles::BeginPickup(uint32 object)
{
    FUNCTION_MARKER(0x80046514, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x128);
    uint32 result = flags & 9;
    if (result == 0)
    {
        w_u32(object + 0x128, flags | 8);
        w_u32(object + 0x138, 6);
        return 6;
    }
    return result;
}

uint32 G3Collectibles::Collect(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80046540, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 result = r_u32(object + 0x128) & 1;
    if (result != 0)
        return result;
    uint32 index = this->ItemId(object);
    if (index != 0 && (sint32)index < 101)
    {
        uint32 address = (game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0)) + index - 1;
        uint8 *state = StateAt(address);
        if (state != 0)
            *state = collected;
        else
            w_u8(address, collected);
    }
    uint32 flags = r_u32(object + 0x128);
    w_u32(object + 0x128, (flags | 1) & 0xfffffff7);
    result = r_u32(object + 0x40);
    if (result == 0)
    {
        w_u32(frame + 0x10, 1500);
        result = G3Function8003E518(object, 0x802, 0, 127, frame);
        w_u32(object + 0x40, result);
    }
    return result;
}

uint32 G3Collectibles::UpdateObject(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800465f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 index = this->ItemId(object);
    if (index != 0 && (sint32)index < 101)
    {
        uint32 address = (game == G3LevelBindings::root ? game_progress.level_bindings.item_states : r_u32(game + 0x68b0)) + index - 1;
        const uint8 *state = StateAt(address);
        if ((state != 0 ? *state : r_u8(address)) == saved)
        {
            uint32 result = ((r_u32(object + 0x10) | 0x10) & 0xfffffbff) | 0x20;
            w_u32(object + 0x10, result);
            return result;
        }
    }
    if (r_u32(object + 0x40) != 0)
    {
        w_u32(frame + 0x10, 1500);
        uint32 handle = r_u32(object + 0x40);
        G3Function8003E7E4(object, handle, 0, 127, frame);
    }
    w_u16(object + 0x9e, r_u16(object + 0x9e) + 1);
    uint32 flags = r_u32(object + 0x128);
    if (flags == 0)
        return flags & 8;
    if ((flags & 8) != 0)
    {
        uint32 remaining = r_u32(object + 0x138) - 1;
        w_u32(object + 0x138, remaining);
        if (remaining == 0xffffffff)
            this->Collect(object, game, frame);
    }
    else if ((flags & 1) != 0)
    {
        uint32 z = (uint32)r_s16(object + 0x5c);
        uint32 pool = game_progress.effect_pool_address;
        uint32 x = (uint32)r_s16(object + 0x58);
        uint32 y = (uint32)r_s16(object + 0x5a);
        SpawnWhackBurst(pool, x, y, z, frame);
        uint32 count = game_progress.level_item_count + 1;
        game_progress.level_item_count = count;
        bool award = false;
        if (count == 50 && game_progress.fifty_reward_claimed == 0)
        {
            uint32 lives = game_progress.lives;
            game_progress.fifty_reward_claimed = 1;
            ++lives;
            game_progress.lives = lives;
            if (lives == 100)
                game_progress.lives = 99;
            uint32 player = r_u32(game + 0x50);
            uint32 data = named_resources.Get(G3ResourceGexhead);
            G3SpawnResourceObject(player, data, frame);
            award = true;
        }
        else if (game_progress.level_item_count == 100)
        {
            G3Function8006C914(game, frame);
            award = true;
        }
        if (award)
        {
            voice_stream.Request(0x120, 3, frame);
            if (game_progress.level_item_count != 100)
                game_progress.hud.Show(1, game_progress.level_item_count);
        }
        else
            game_progress.hud.Show(1, game_progress.level_item_count);
        uint32 object_flags = r_u32(object + 0x10);
        w_u32(object + 0x10, object_flags | 0x10);
        G3Function800193F8(0x40000, object, frame);
        return G3Function8002A9AC(object, frame);
    }
    if ((r_u32(object + 0x128) & 2) == 0)
        return 0;
    uint32 vx = r_u32(object + 0x104);
    uint32 ax = r_u32(object + 0x110);
    uint32 ay = r_u32(object + 0x114);
    uint32 az = r_u32(object + 0x118);
    w_u32(object + 0x104, vx + ax);
    uint32 vy = r_u32(object + 0x108);
    uint32 vz = r_u32(object + 0x10c);
    w_u32(object + 0x108, vy + ay);
    uint32 x = r_u16(object + 0x58);
    vx = r_u16(object + 0x104);
    w_u32(object + 0x10c, vz + az);
    uint32 y = r_u16(object + 0x5a);
    vy = r_u16(object + 0x108);
    w_u16(object + 0x58, x + vx);
    uint32 z = r_u16(object + 0x5c);
    w_u16(object + 0x5a, y + vy);
    vz = r_u16(object + 0x10c);
    uint32 floor = r_u16(object + 0xe0);
    z += vz;
    w_u16(object + 0x5c, z);
    sint32 ceiling = r_s16(object + 0x13c);
    if (ceiling + 0x300 < (sint16)(z - floor))
    {
        ax = r_u32(object + 0x110);
        ay = r_u32(object + 0x114);
        w_u32(object + 0x110, 0 - ax);
        vx = r_u32(object + 0x104);
        w_u32(object + 0x114, 0 - ay);
        vy = r_u32(object + 0x108);
        w_u32(object + 0x104, 0 - vx);
        w_u32(object + 0x108, 0 - vy);
        uint32 source = object + 0x70;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
        uint32 value = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        uint32 restored_z = (uint32)r_s16(object + 0x74);
        uint32 destination = object + 0x58;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, value >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, value << (low_lane * 8), (15 << low_lane) & 15);
        w_u16(object + 0x5c, restored_z);
        x = r_u16(object + 0x58);
        vx = r_u16(object + 0x104);
        y = r_u16(object + 0x5a);
        vy = r_u16(object + 0x108);
        w_u16(object + 0x58, x + vx);
        w_u16(object + 0x5a, y + vy);
    }
    else
    {
        if (r_s16(object + 0xb8) < 0xb50)
        {
            uint32 drift_x = r_u16(object + 0xb4);
            x = r_u16(object + 0x58);
            uint32 drift_y = r_u16(object + 0xb6);
            w_u16(object + 0x58, x + (uint32)((sint16)drift_x >> 10));
            y = r_u16(object + 0x5a);
            uint32 drift_z = r_u16(object + 0xb8);
            w_u16(object + 0x5a, y + (uint32)((sint16)drift_y >> 10));
            z = r_u16(object + 0x5c);
            w_u16(object + 0x5c, z + (uint32)((sint16)drift_z >> 10));
        }
        sint32 height = r_s16(object + 0x5c);
        sint32 ground = r_s16(object + 0xe0);
        bool settle;
        if (height - ground < 128 && r_s32(object + 0x118) >= 0)
            settle = true;
        else
        {
            if (height - ground < 128)
            {
                vz = r_u32(object + 0x10c);
                uint32 rounded = vz + (vz >> 31);
                az = r_u32(object + 0x118);
                w_u32(object + 0x10c, 0 - (uint32)((sint32)rounded >> 1));
                w_u32(object + 0x118, az + 2);
            }
            settle = r_s32(object + 0x118) >= 0;
        }
        if (settle)
        {
            ax = r_u32(object + 0x110);
            ay = r_u32(object + 0x114);
            height = r_s16(object + 0x5c);
            ground = r_s16(object + 0xe0);
            az = r_u32(object + 0x118);
            vx = r_u32(object + 0x104);
            vy = r_u32(object + 0x108);
            vz = r_u32(object + 0x10c);
            z = r_u16(object + 0x5c);
            w_u32(object + 0x110, (uint32)((sint32)ax > 0) - (ax >> 31));
            w_u32(object + 0x114, (uint32)((sint32)ay > 0) - (ay >> 31));
            w_u32(object + 0x118, (uint32)((sint32)az > 0) - (az >> 31));
            w_u32(object + 0x104, (uint32)((sint32)vx > 0) - (vx >> 31));
            w_u32(object + 0x118, 0);
            w_u32(object + 0x10c, (uint32)((sint32)vz > 0) - (vz >> 31));
            w_u32(object + 0x108, (uint32)((sint32)vy > 0) - (vy >> 31));
            w_u32(object + 0x10c, 0);
            if (height - ground < 128)
                w_u16(object + 0x5c, z + 1);
            else if (height - ground >= 129)
                w_u16(object + 0x5c, z - 1);
            else
                w_u32(object + 0x128, r_u32(object + 0x128) & 0xfffffffd);
        }
    }
    uint32 result = r_u32(object + 0x128) & 2;
    if (result != 0)
        return result;
    uint32 model = r_u32(object + 0x1c);
    w_u32(object + 0x110, 0);
    w_u32(object + 0x104, 0);
    w_u32(object + 0x114, 0);
    w_u32(object + 0x108, 0);
    w_u32(object + 0x118, 0);
    w_u32(object + 0x10c, 0);
    uint32 model_flags = level_resources.Resource(model)->event_flags;
    level_resources.Resource(model)->event_flags = model_flags & 0xffffffbf;
    CreateObjectShadow(object, frame);
    result = r_u32(object + 0x128) & 0xfffffffd;
    w_u32(object + 0x128, result);
    return result;
}
