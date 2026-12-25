#include "object_pool.h"
#include "game_functions.h"
#include "psx.h"

G3ObjectPool object_pool;

void G3ObjectPool::Clear()
{
    state_address = 0;
    storage_address = 0;
    depth = 0;
}

void G3ObjectPool::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0 || state_address == 0)
        return;
    if (address - state_address < state_bytes || state_address - address < bytes ||
        address - storage_address < storage_bytes || storage_address - address < bytes)
        Clear();
}

bool G3ObjectPool::OwnsState(uint32 address) const
{
    return state_address != 0 && address == state_address;
}

bool G3ObjectPool::OwnsStorage(uint32 address) const
{
    return storage_address != 0 && address == storage_address;
}

G3ObjectSlot *G3ObjectPool::Slot(uint32 object)
{
    uint32 offset = object - storage_address - 4;
    if (storage_address == 0 || offset >= capacity * object_stride || offset % object_stride != 0)
        return 0;
    return &slots[offset / object_stride];
}

G3ObjectLinks *G3ObjectPool::Links(uint32 object)
{
    // the original player keeps its links across script redirection
    if (object == G3PlayerLifecycle::default_object)
        return &player_lifecycle.default_links;
    G3ObjectSlot *slot = Slot(object);
    return slot != 0 ? &slot->links : 0;
}

G3CategoryLinks *G3ObjectPool::CategoryLinks(uint32 address)
{
    uint32 offset = address - state_address - 12;
    if (state_address != 0 && offset < category_count * 8 && (offset & 7) == 0)
        return &categories[offset / 8];
    G3ObjectLinks *slot = Links(address);
    return slot != 0 && slot->category_bound ? &slot->category : 0;
}

uint32 *G3ObjectPool::ScriptField(uint32 address)
{
    if (state_address != 0)
    {
        if (address == state_address)
            return &active_count;
        if (address == state_address + 4)
            return &first_active;
        if (address == state_address + 8)
            return &arena;
        if (address == storage_address)
            return &available;
        if (address == storage_address + free_head_offset)
            return &first_free;
    }
    G3CategoryLinks *links = CategoryLinks(address);
    if (links != 0)
        return &links->previous;
    links = CategoryLinks(address - 4);
    if (links != 0)
        return &links->next;
    G3ObjectLinks *slot = Links(address - 8);
    if (slot != 0)
        return &slot->next;
    slot = Links(address - 12);
    return slot != 0 ? &slot->previous : 0;
}

uint32 G3ObjectPool::Initialize(uint32 state, uint32 records, uint32 allocation_depth)
{
    FUNCTION_MARKER(0x80029010, "SLUS_008.06");
    state_address = state;
    storage_address = records;
    depth = allocation_depth;
    available = capacity;
    first_free = records + 4;
    for (uint32 index = 0; index < capacity; ++index)
    {
        uint32 address = first_free + index * object_stride;
        // the first insertion writes both category links
        slots[index].links.category_bound = false;
        slots[index].links.next = index + 1 == capacity ? 0 : address + object_stride;
        slots[index].links.previous = index == 0 ? 0 : address - object_stride;
    }
    arena = records;
    active_count = 0;
    first_active = 0;
    for (uint32 index = 0; index < category_count; ++index)
    {
        categories[index].next = 0;
        categories[index].previous = 0;
    }
    return 0;
}

uint32 G3ObjectPool::Acquire(uint32 pool)
{
    FUNCTION_MARKER(0x800290a0, "SLUS_008.06");
    bool local = OwnsState(pool);
    uint32 records = local ? arena : r_u32(pool + 8);
    uint32 count = OwnsStorage(records) ? available : r_u32(records);
    if (count == 0)
        return 0;
    if (OwnsStorage(records))
        available = count - 1;
    else
        w_u32(records, count - 1);
    records = local ? arena : r_u32(pool + 8);
    uint32 object = OwnsStorage(records) ? first_free : r_u32(records + free_head_offset);
    G3ObjectLinks *slot = Links(object);
    uint32 next = slot != 0 ? slot->next : r_u32(object + 8);
    if (OwnsStorage(records))
        first_free = next;
    else
        w_u32(records + free_head_offset, next);
    uint32 head = local ? first_active : r_u32(pool + 4);
    if (local)
        first_active = object;
    else
        w_u32(pool + 4, object);
    if (slot != 0)
        slot->next = head;
    else
        w_u32(object + 8, head);
    if (head != 0)
    {
        G3ObjectLinks *old = Links(head);
        if (old != 0)
            old->previous = object;
        else
            w_u32(head + 12, object);
    }
    if (slot != 0)
        slot->previous = 0;
    else
        w_u32(object + 12, 0);
    if (local)
        ++active_count;
    else
        w_u32(pool, r_u32(pool) + 1);
    return object;
}

uint32 G3ObjectPool::InsertPlayer(uint32 pool, uint32 player)
{
    FUNCTION_MARKER(0x80029294, "SLUS_008.06");
    bool local = OwnsState(pool);
    uint32 head = local ? first_active : r_u32(pool + 4);
    if (local)
        first_active = player;
    else
        w_u32(pool + 4, player);
    G3ObjectLinks *slot = Links(player);
    if (slot != 0)
    {
        slot->previous = 0;
        slot->next = head;
    }
    else
    {
        w_u32(player + 12, 0);
        w_u32(player + 8, head);
    }
    if (head != 0)
    {
        G3ObjectLinks *old = Links(head);
        if (old != 0)
            old->previous = player;
        else
            w_u32(head + 12, player);
    }
    return head;
}

uint32 G3ObjectPool::Release(uint32 pool, uint32 object)
{
    FUNCTION_MARKER(0x800292f0, "SLUS_008.06");
    G3ObjectLinks *slot = Links(object);
    uint32 previous = slot != 0 ? slot->previous : r_u32(object + 12);
    uint32 next = slot != 0 ? slot->next : r_u32(object + 8);
    bool local = OwnsState(pool);
    if (previous != 0)
    {
        G3ObjectLinks *before = Links(previous);
        if (before != 0)
            before->next = next;
        else
            w_u32(previous + 8, next);
    }
    else if (local)
        first_active = next;
    else
        w_u32(pool + 4, next);
    next = slot != 0 ? slot->next : r_u32(object + 8);
    if (next != 0)
    {
        previous = slot != 0 ? slot->previous : r_u32(object + 12);
        G3ObjectLinks *after = Links(next);
        if (after != 0)
            after->previous = previous;
        else
            w_u32(next + 12, previous);
    }
    uint32 active = local ? active_count : r_u32(pool);
    uint32 records = local ? arena : r_u32(pool + 8);
    if (local)
        active_count = active - 1;
    else
        w_u32(pool, active - 1);
    if (OwnsStorage(records))
        ++available;
    else
        w_u32(records, r_u32(records) + 1);
    records = local ? arena : r_u32(pool + 8);
    uint32 head = OwnsStorage(records) ? first_free : r_u32(records + free_head_offset);
    if (OwnsStorage(records))
        first_free = object;
    else
        w_u32(records + free_head_offset, object);
    if (slot != 0)
    {
        slot->previous = 0;
        slot->next = head;
    }
    else
    {
        w_u32(object + 12, 0);
        w_u32(object + 8, head);
    }
    if (head != 0)
    {
        G3ObjectLinks *old = Links(head);
        if (old != 0)
            old->previous = object;
        else
            w_u32(head + 12, object);
    }
    return records;
}

G3ActiveObjects::G3ActiveObjects(uint32 pool)
{
    current = object_pool.OwnsState(pool) ? object_pool.first_active : r_u32(pool + 4);
}

void G3ActiveObjects::Advance()
{
    G3ObjectLinks *slot = object_pool.Links(current);
    current = slot != 0 ? slot->next : r_u32(current + 8);
}

G3CategoryObjects::G3CategoryObjects(uint32 pool, uint32 category)
{
    if (object_pool.OwnsState(pool) && category < G3ObjectPool::category_count)
        current = object_pool.categories[category].next;
    else
    {
        // script-selected buckets retain the original wrapping offset
        uint32 address = pool + (category << 3) + 0x10;
        uint32 *field = object_pool.ScriptField(address);
        current = field != 0 ? *field : r_u32(address);
    }
}

void G3CategoryObjects::Advance()
{
    const G3CategoryLinks *links = object_pool.CategoryLinks(current);
    current = links != 0 ? links->next : r_u32(current + 4);
}

uint32 G3ObjectCategory(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002910c, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 resource_flags = level_resources.Resource(descriptor)->flags;
    uint32 result = 0;
    if ((resource_flags & 0x10) != 0)
        result = (r_u32(object + 0x10) & 0x8000) == 0;
    if ((resource_flags & 4) != 0 && (r_u32(object + 0x10) & 0x2000) == 0)
        result |= 2;
    descriptor = r_u32(object + 0x1c);
    resource_flags = level_resources.Resource(descriptor)->flags;
    if ((resource_flags & 8) != 0 && (r_u32(object + 0x10) & 0x4000) == 0)
        result |= 4;
    descriptor = r_u32(object + 0x1c);
    resource_flags = level_resources.Resource(descriptor)->flags;
    if ((resource_flags & 2) != 0 && (r_u32(object + 0x10) & 0x1000) == 0)
        result |= 0x40;
    descriptor = r_u32(object + 0x1c);
    resource_flags = level_resources.Resource(descriptor)->flags;
    if ((resource_flags & 0x10000000) != 0 && (r_u32(object + 0x10) & 0x10000) == 0)
        result |= 8;
    descriptor = r_u32(object + 0x1c);
    resource_flags = level_resources.Resource(descriptor)->flags;
    if ((resource_flags & 0x08000000) != 0)
        return (result | 0x20) & 0xffffffef & 0xfffffff7;
    if ((resource_flags & 1) != 0)
        return result | 0x10;
    return result & 0xfffffffd & 0xfffffffe;
}

uint32 G3InsertObjectInCategory(uint32 pool, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002924c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 category = G3ObjectCategory(object, frame);
    uint32 anchor = pool + (category << 3) + 0xc;
    return InsertListNodeAfter(anchor, object);
}

uint32 G3MarkObjectForRemoval(uint32 state, uint32 object)
{
    FUNCTION_MARKER(0x800292b4, "SLUS_008.06");
    uint32 owner = player_lifecycle.object_address;
    uint32 data = r_u32(owner + 0x24);
    uint32 result = r_u32(data + 0x1fc);
    if (object != result)
    {
        uint32 flags = r_u32(object + 0x10);
        result = flags | 0x20;
        w_u32(object + 0x10, result);
    }
    return result;
}

uint32 G3DestroyPoolObject(uint32 pool, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002937c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    object_pool.Release(pool, object);
    UnlinkListNode(object);
    uint32 placement = r_u32(object + 0x20);
    w_u32(object + 0x38, 0xffffffff);
    if (placement != 0)
    {
        uint32 flags = level_resources.Placement(placement).flags;
        level_resources.Placement(placement).flags = flags & 0xfffffff7;
        placement = r_u32(object + 0x20);
        level_resources.Placement(placement).object = 0;
    }
    uint32 target = r_u32(object + 0xec);
    if (target != 0)
    {
        uint32 game = game_progress.game_root_address;
        G3DispatchStateEvent(target, object, game, 4, 0, frame);
    }
    if (object != 0 && (r_u32(object + 0x10) & 2) != 0)
    {
        uint32 parent = r_u32(object + 0x2c);
        if (parent != 0)
        {
            uint32 identity = r_u32(object + 0x3c);
            uint32 parent_identity = r_u32(parent + 0x38);
            if (identity == parent_identity)
            {
                target = r_u32(parent + 0xec);
                if (target != 0)
                {
                    uint32 game = game_progress.game_root_address;
                    G3DispatchStateEvent(target, parent, game, 16, object, frame);
                }
            }
        }
    }
    uint32 effect = r_u32(object + 0xe4);
    if (effect != 0)
        w_u16(effect + 0x22, 0);
    effect = r_u32(object + 0xe8);
    if (effect != 0)
        w_u16(effect + 0x22, 0);
    uint32 descriptor = r_u32(object + 0x1c);
    if ((level_resources.Resource(descriptor)->event_flags & 0x1000) != 0)
    {
        uint32 flags = r_u32(object + 0x14);
        if ((flags & 0x2000) != 0)
        {
            uint32 handle = r_u32(object + 0x44);
            w_u32(object + 0x14, flags & 0xffffdfff);
            G3Function8003F18C(handle);
            w_u32(object + 0x44, 0);
        }
        flags = r_u32(object + 0x14);
        if ((flags & 0x10000) != 0)
        {
            uint32 handle = r_u32(object + 0x50);
            G3Function8003F18C(handle);
            flags = r_u32(object + 0x14);
            w_u32(object + 0x14, flags & 0xfffcffff);
        }
    }
    uint32 player = player_lifecycle.object_address;
    uint32 private_state = r_u32(player + 0x24);
    if (r_u32(private_state + 0x1e8) == object)
        w_u32(private_state + 0x1e8, 0);
    if (r_u32(private_state + 0xec) == object)
        w_u32(private_state + 0xec, 0);
    if (r_u32(private_state + 0x1fc) == object)
        w_u32(private_state + 0x1fc, 0);
    descriptor = r_u32(object + 0x1c);
    uint32 result = level_resources.Resource(descriptor)->animations;
    if (result != 0)
        result = ReleaseObjectAnimation(object, result);
    return result;
}

uint32 G3CheckGroupRemoval(uint32 pool, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029574, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x10);
    if ((flags & 2) != 0)
        return G3MarkObjectForRemoval(pool, object);
    uint32 resource = r_u32(object + 0x20);
    uint32 table = level_resources.Placement(resource).group;
    if (table == 0 || (flags & 0x10) != 0)
        return G3MarkObjectForRemoval(pool, object);
    uint32 matches = 0;
    G3PlacementGroup group = level_resources.Group(table);
    uint32 remaining = group.count;
    uint32 cursor = table + 4;
    while (remaining != 0)
    {
        uint32 entry = group.members != 0 ? group.members[group.count - remaining] : r_u32(cursor);
        bool matched = entry == 0;
        if (entry != 0)
        {
            uint32 entry_resource = level_resources.Placement(entry).object;
            matched = entry_resource == 0;
            if (entry_resource != 0)
                matched = (r_u32(entry_resource + 0x10) & 0x420) == 0x20;
        }
        if (matched)
            ++matches;
        --remaining;
        cursor += 4;
    }
    uint32 result = r_u32(object + 0x20);
    table = level_resources.Placement(result).group;
    group = level_resources.Group(table);
    remaining = group.count;
    cursor = table + 4;
    if (remaining != matches && remaining != 0)
    {
        do
        {
            result = group.members != 0 ? group.members[group.count - remaining] : r_u32(cursor);
            if (result != 0)
            {
                uint32 entry_resource = level_resources.Placement(result).object;
                if (entry_resource != 0)
                {
                    result = r_u32(entry_resource + 0x10) & 0xffffffdf;
                    w_u32(entry_resource + 0x10, result);
                }
            }
            --remaining;
            cursor += 4;
        } while (remaining != 0);
    }
    return result;
}

void G3RemoveMarkedObjects(uint32 pool, uint32 mark_placement, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029690, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    G3ActiveObjects active_objects(pool);
    if (active_objects.current != 0)
    {
        do
        {
            uint32 object = active_objects.current;
            uint32 flags = r_u32(object + 0x10);
            active_objects.Advance();
            if ((flags & 0x400) == 0)
            {
                if ((flags & 0x20) != 0)
                    G3CheckGroupRemoval(pool, object, frame);
            }
            else if ((flags & 0x20) != 0)
                w_u32(object + 0x10, flags & 0xffffffdf);
        } while (active_objects.current != 0);
        active_objects = G3ActiveObjects(pool);
    }
    while (active_objects.current != 0)
    {
        uint32 object = active_objects.current;
        uint32 flags = r_u32(object + 0x10);
        active_objects.Advance();
        if ((flags & 0x20) != 0)
        {
            uint32 placement = r_u32(object + 0x20);
            if (placement != 0 && mark_placement != 0)
                level_resources.Placement(placement).flags |= 0x10;
            G3DestroyPoolObject(pool, object, frame);
        }
    }
}

void G3RemoveMarkedLevelObjects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029784, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3RemoveMarkedObjects(pool, 1, frame);
}

void G3CullDistantObjects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800297A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3ActiveObjects active_objects(pool);
    const uint32 &object = active_objects.current;
    uint32 camera = r_u32(game + 0x4c);
    while (object != 0)
    {
        uint32 placement = r_u32(object + 0x20);
        bool remove = false;
        if (placement != 0)
        {
            uint32 flags = level_resources.Placement(placement).flags;
            if ((flags & 0x80) != 0)
                remove = (r_u32(object + 0x10) & 2) == 0;
        }
        if (!remove)
        {
            uint32 position = r_u16(object + 0x58);
            uint32 origin = r_u16(camera);
            w_u16(0x1f800000, position - origin);
            uint32 x = (uint32)r_s16(0x1f800000);
            uint32 xx = x * x;
            origin = r_u16(camera + 2);
            position = r_u16(object + 0x5a);
            uint32 difference = position - origin;
            w_u16(0x1f800002, difference);
            uint32 y = (uint32)(sint32)(sint16)difference;
            uint32 yy = y * y;
            position = r_u16(object + 0x5c);
            origin = r_u16(camera + 4);
            difference = position - origin;
            uint32 z = (uint32)(sint32)(sint16)difference;
            uint32 zz = z * z;
            w_u16(0x1f800004, difference);
            uint32 flags = r_u32(object + 0x10);
            uint32 radius;
            if ((flags & 0x200) != 0)
            {
                uint32 descriptor = r_u32(object + 0x1c);
                radius = (uint32)level_resources.Resource(descriptor)->alternate_removal_radius;
            }
            else
            {
                flags = r_u32(object + 0x14);
                if ((flags & 0x80000) == 0)
                {
                    uint32 descriptor = r_u32(object + 0x1c);
                    radius = (uint32)level_resources.Resource(descriptor)->removal_radius;
                }
                else
                    radius = game_progress.script_level_values[3];
            }
            uint32 limit = radius * radius;
            uint32 distance = xx + yy + zz;
            remove = (sint32)limit < (sint32)distance;
        }
        if (remove)
            G3MarkObjectForRemoval(pool, object);
        active_objects.Advance();
    }
    pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3RemoveMarkedObjects(pool, 0, frame);
}

void G3UpdateActiveObjects(uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029D88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.main_flags;
    G3ActiveObjects active_objects(pool);
    const uint32 &object = active_objects.current;
    if ((flags & 0x08000010) != 0)
        return;
    while (object != 0)
    {
        game = game_progress.game_root_address;
        uint32 player = r_u32(game + 0x50);
        uint32 placement = r_u32(object + 0x20);
        bool process = object != player;
        if (placement != 0 && (level_resources.Placement(placement).flags & 0x100) != 0)
            process = false;
        flags = r_u32(object + 0x14);
        if ((flags & 4) != 0)
            process = false;
        placement = r_u32(object + 0x20);
        if (placement != 0 && (level_resources.Placement(placement).flags & 0x80) != 0)
        {
            flags = r_u32(object + 0x10);
            if ((flags & 0x402) == 0)
                process = false;
        }
        if (process)
        {
            uint32 target = r_u32(object + 0xec);
            if (target != 0)
            {
                game = game_progress.game_root_address;
                G3DispatchStateEvent(target, object, game, 2, 0, frame);
            }
            uint32 descriptor = r_u32(object + 0x1c);
            flags = level_resources.Resource(descriptor)->event_flags;
            if ((flags & 0x1000) != 0)
                G3Function8003D390(object, frame);
        }
        flags = r_u32(object + 0x10);
        if ((flags & 0x80) == 0)
        {
            uint32 counter = r_u16(object + 0x9e);
            w_u16(object + 0x9e, counter + 1);
        }
        uint32 descriptor = r_u32(object + 0x1c);
        if (descriptor != 0 && (level_resources.Resource(descriptor)->event_flags & 0x10000000) != 0)
            G3Function8007E100(object, frame);
        active_objects.Advance();
    }
}

uint32 G3InitializePoolObject(uint32 object, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a7ec, "SLUS_008.06");
    G3FillMemory80086094(object + 0x10, 0, 0x148);
    ResetObjectAnimation(object);
    uint32 serial = game_progress.next_object_serial;
    w_u32(object + 0x1c, data);
    w_u32(object + 0x38, serial);
    uint32 private_data = level_resources.Resource(data)->custom_data;
    w_u16(object + 0x9e, 0);
    w_u16(object + 0xce, 0);
    w_u32(object + 0x24, private_data);
    uint32 flags = level_resources.Resource(data)->flags;
    game_progress.next_object_serial = serial + 1;
    if ((flags & 0x80) != 0)
    {
        flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 8);
    }
    uint32 descriptor = r_u32(object + 0x1c);
    flags = level_resources.Resource(descriptor)->flags;
    if ((flags & 0x200) != 0)
    {
        flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 0x40);
    }
    descriptor = r_u32(object + 0x1c);
    flags = level_resources.Resource(descriptor)->flags;
    if ((flags & 0x10000) != 0)
    {
        flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 0x10000000);
    }
    descriptor = r_u32(object + 0x1c);
    flags = level_resources.Resource(descriptor)->flags;
    if ((flags & 0x84000) == 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x02000000);
    }
    descriptor = r_u32(object + 0x1c);
    flags = level_resources.Resource(descriptor)->event_flags;
    if ((flags & 0x40000000) != 0)
    {
        flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 0x80000000);
    }
    uint32 result = r_u32(object + 0x14) | 0x08000000;
    w_u32(object + 0x14, result);
    return result;
}

uint32 G3DestroyNonPlayerObjects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002acc8, "SLUS_008.06");
    uint32 result = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x20;
    uint32 pool = result == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(result + 0x5c);
    G3ActiveObjects active_objects(pool);
    while (active_objects.current != 0)
    {
        uint32 object = active_objects.current;
        uint32 game = game_progress.game_root_address;
        result = r_u32(game + 0x50);
        active_objects.Advance();
        if (object != result)
            result = G3DestroyPoolObject(pool, object, frame);
    }
    return result;
}

uint32 G3EnabledCategoryMask(uint32 object)
{
    FUNCTION_MARKER(0x80037094, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x10);
    return (~flags) & 0x1f000;
}

uint32 G3SetObjectCategoryFlags(uint32 object, uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800370e8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    w_u32(object + 0x10, r_u32(object + 0x10) | mask);
    uint32 bucket = G3ObjectCategory(object, frame);
    UnlinkListNode(object);
    uint32 offset = (bucket << 3) + 0xc;
    uint32 game = game_progress.game_root_address;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    return InsertListNodeAfter(pool + offset, object);
}

uint32 G3ClearObjectCategoryFlags(uint32 object, uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037150, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    w_u32(object + 0x10, r_u32(object + 0x10) & ~mask);
    uint32 bucket = G3ObjectCategory(object, frame);
    UnlinkListNode(object);
    uint32 offset = (bucket << 3) + 0xc;
    uint32 game = game_progress.game_root_address;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    return InsertListNodeAfter(pool + offset, object);
}

uint32 G3DispatchObjectInitialization(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003a9f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 target = r_u32(object + 0xec);
    if (target == 0)
        return target;
    uint32 game = game_progress.game_root_address;
    G3DispatchStateEvent(target, object, game, 1, 0, frame);
    uint32 result = r_u32(object + 0x14) | 0x200000;
    w_u32(object + 0x14, result);
    return result;
}

uint32 G3SpawnResourceObject(uint32 parent, uint32 resource, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a454, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (resource == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    uint32 created = object_pool.Acquire(pool);
    if (created == 0)
        return 0;
    G3InitializePoolObject(created, resource, frame);
    uint32 animation = level_resources.Resource(resource)->animations;
    if (animation != 0 && AllocateObjectAnimation(created) == 0)
    {
        game = game_progress.game_root_address;
        pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
        object_pool.Release(pool, created);
        return 0;
    }
    uint32 flags = r_u32(created + 0x10);
    w_u32(created + 0x10, flags | 2);
    if (parent != 0)
    {
        w_u32(created + 0x2c, parent);
        for (uint32 copy = 0; copy < 3; ++copy)
        {
            uint32 source = (copy == 1 ? created : parent) + 0x58;
            uint32 destination = created + (copy == 0 ? 0x58 : (copy == 1 ? 0x88 : 0x70));
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low_lane = source & 3;
            uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
            uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            uint32 z = (uint32)r_s16(source + 4);
            high_address = destination + 3;
            high_lane = high_address & 3;
            w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            low_lane = destination & 3;
            w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15 << low_lane) & 15);
            w_u16(destination + 4, z);
        }
        uint32 rotation[2];
        for (uint32 index = 0; index < 2; ++index)
        {
            uint32 source = parent + 0x60 + (index << 2);
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low_lane = source & 3;
            uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
            rotation[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 index = 0; index < 2; ++index)
        {
            uint32 destination = created + 0x60 + (index << 2);
            uint32 high_address = destination + 3;
            uint32 high_lane = high_address & 3;
            w_masked_u32(high_address & 0xfffffffc, rotation[index] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            uint32 low_lane = destination & 3;
            w_masked_u32(destination & 0xfffffffc, rotation[index] << (low_lane * 8), (15 << low_lane) & 15);
        }
        w_u16(created + 0x7c, 0);
        w_u16(created + 0x7a, 0);
        w_u16(created + 0x78, 0);
        uint32 source = parent + 0x68;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
        uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        uint32 z = (uint32)r_s16(parent + 0x6c);
        uint32 destination = created + 0x68;
        high_address = destination + 3;
        high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, word << (low_lane * 8), (15 << low_lane) & 15);
        w_u16(created + 0x6c, z);
        w_u16(created + 0x84, 0xffff);
        w_u16(created + 0x82, 0xffff);
        w_u16(created + 0x80, 0xffff);
        uint32 value = r_u16(parent + 0x8e);
        w_u16(created + 0x8e, value);
        value = r_u32(parent + 0x38);
        w_u32(created + 0x3c, value);
        value = r_u32(parent + 0x10);
        if ((value & 0x20000000) != 0)
        {
            flags = r_u32(created + 0x10);
            w_u32(created + 0x10, flags | 0x20000000);
        }
    }
    else
    {
        w_u16(created + 0x68, 0x1000);
        w_u16(created + 0x6a, 0x1000);
        w_u16(created + 0x6c, 0x1000);
    }
    uint32 descriptor = r_u32(created + 0x1c);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models);
    descriptor = r_u32(created + 0x1c);
    uint32 value = level_resources.Model(model).half_extent[0];
    w_u16(created + 0xc8, value);
    models = level_resources.Resource(descriptor)->models;
    model = r_u32(models);
    value = level_resources.Model(model).half_extent[1];
    w_u16(created + 0xca, value);
    models = level_resources.Resource(descriptor)->models;
    model = r_u32(models);
    value = level_resources.Model(model).half_extent[2];
    w_u16(created + 0xcc, value);
    flags = level_resources.Resource(descriptor)->flags;
    if ((flags & 0x100) != 0)
        CreateObjectShadow(created, frame);
    if (FindObjectPaths(created, 0) == 0)
    {
        flags = r_u32(created + 0x10);
        w_u32(created + 0x10, flags | 0x100000);
    }
    game = game_progress.game_root_address;
    pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3InsertObjectInCategory(pool, created, frame);
    uint32 callback = level_resources.Resource(resource)->handler;
    w_u32(created + 0xec, callback);
    G3DispatchObjectInitialization(created, frame);
    flags = level_resources.Resource(resource)->event_flags;
    if ((flags & 0x20000000) != 0)
        G3Function800193F8(0x20000000, created, frame);
    return created;
}
