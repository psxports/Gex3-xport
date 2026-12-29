#ifndef COLLECTIBLES_H
#define COLLECTIBLES_H

class GameProgress;
struct ObjectSlot;

#include "xport.h"

struct CoinPosition
{
    uint16 x;
    uint16 y;
    uint16 z;
};

typedef char CoinPositionSize[sizeof(CoinPosition) == 6 ? 1 : -1];

struct Collectibles
{
    enum State
    {
        available,
        active,
        dormant,
        collected,
        saved
    };

    static const uint32 capacity = 100;

    uint32 depth;
    uint32 pos_base;
    uint32 pos_count;
    uint32 state_base;
    bool poss_ready;
    bool states_ready;
    CoinPosition poss[capacity];
    uint8 states[capacity];

    void Clear();
    void Allocate(uint32 entries);
    void InvalidateSpan(uint32 address, uint32 bytes);
    void RequireSlots(uint32 first_slot, uint32 count) const;
    CoinPosition &DropPosition(uint32 index);
    void ActivateNearby(uint32 guest_stack);
    void SaveCheckpoint();
    uint32 Scatter(ObjectSlot &source, uint32 no_placement_result, uint32 guest_stack);
    uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 payload, uint32 guest_stack);
    uint32 RestoreCheckpoint();
    uint32 Remaining(ObjectSlot &source);
    void InitializeLevel();
    uint32 ResetPlacementFlags();
    uint32 Reserve(ObjectSlot &source);
    ObjectSlot *Spawn(ObjectSlot &source, uint32 x, uint32 y, uint32 z, uint32 acceleration_z, uint32 guest_stack);
    void Respawn(uint32 index, uint32 guest_stack);
    uint32 ItemId(ObjectSlot &slot) const;
    uint32 InitializeObject(ObjectSlot &slot, uint32 guest_stack);
    void StorePosition(ObjectSlot &slot);
    uint32 BeginPickup(ObjectSlot &slot);
    uint32 Collect(ObjectSlot &slot);
    uint32 UpdateObject(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
};

typedef char CoinTableAlignment[(Collectibles::capacity * sizeof(CoinPosition)) % 4 == 0 && Collectibles::capacity % 4 == 0 ? 1 : -1];

extern Collectibles collectibles;

#endif
