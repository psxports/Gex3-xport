#ifndef G3_OBJECT_POOL_H
#define G3_OBJECT_POOL_H

#include "xport.h"

struct AnimationMasks;
struct AnimationChannels;

struct ObjectAnimation
{
    AnimationMasks *masks;
    AnimationChannels *channels;
    sint16 channel_capacity;
};

struct G3CategoryLinks
{
    uint32 previous;
    uint32 next;
};

struct G3ObjectLinks
{
    G3CategoryLinks category;
    bool category_bound;
    uint32 next;
    uint32 previous;
};

struct G3ObjectSlot
{
    G3ObjectLinks links;
    ObjectAnimation animation;
};

struct G3ObjectPool
{
    static const uint32 capacity = 88;
    static const uint32 category_count = 128;
    static const uint32 object_stride = 0x158;
    static const uint32 state_bytes = 12 + category_count * 8;
    static const uint32 free_head_offset = 4 + capacity * object_stride;
    static const uint32 storage_bytes = free_head_offset + 4;

    uint32 state_address;
    uint32 storage_address;
    uint32 depth;
    uint32 active_count;
    uint32 first_active;
    uint32 arena;
    uint32 available;
    uint32 first_free;
    G3CategoryLinks categories[category_count];
    G3ObjectSlot slots[capacity];

    void Clear();
    void InvalidateSpan(uint32 address, uint32 bytes);
    bool OwnsState(uint32 address) const;
    bool OwnsStorage(uint32 address) const;
    G3ObjectSlot *Slot(uint32 object);
    G3ObjectLinks *Links(uint32 object);
    G3CategoryLinks *CategoryLinks(uint32 address);
    uint32 *ScriptField(uint32 address);
    uint32 Initialize(uint32 state, uint32 records, uint32 allocation_depth);
    uint32 Acquire(uint32 pool);
    uint32 InsertPlayer(uint32 pool, uint32 player);
    uint32 Release(uint32 pool, uint32 object);
};

extern G3ObjectPool object_pool;

struct G3ActiveObjects
{
    uint32 current;

    explicit G3ActiveObjects(uint32 pool);
    void Advance();
};

struct G3CategoryObjects
{
    uint32 current;

    G3CategoryObjects(uint32 pool, uint32 category);
    void Advance();
};

uint32 G3EnabledCategoryMask(uint32 object);
uint32 G3SetObjectCategoryFlags(uint32 object, uint32 mask, uint32 guest_stack);
uint32 G3ClearObjectCategoryFlags(uint32 object, uint32 mask, uint32 guest_stack);
uint32 G3ObjectCategory(uint32 object, uint32 guest_stack);
uint32 G3InsertObjectInCategory(uint32 pool, uint32 object, uint32 guest_stack);
uint32 G3MarkObjectForRemoval(uint32 state, uint32 object);
uint32 G3DestroyPoolObject(uint32 pool, uint32 object, uint32 guest_stack);
uint32 G3CheckGroupRemoval(uint32 pool, uint32 object, uint32 guest_stack);
void G3RemoveMarkedObjects(uint32 pool, uint32 mark_placement, uint32 guest_stack);
void G3RemoveMarkedLevelObjects(uint32 game, uint32 guest_stack);
void G3CullDistantObjects(uint32 game, uint32 guest_stack);
void G3UpdateActiveObjects(uint32 pool, uint32 guest_stack);
uint32 G3DispatchObjectInitialization(uint32 object, uint32 guest_stack);
uint32 G3SpawnResourceObject(uint32 parent, uint32 resource, uint32 guest_stack);
uint32 G3InitializePoolObject(uint32 object, uint32 data, uint32 guest_stack);
uint32 G3DestroyNonPlayerObjects(uint32 guest_stack);

#endif
