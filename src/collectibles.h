#ifndef G3_COLLECTIBLES_H
#define G3_COLLECTIBLES_H

#include "xport.h"

struct G3CoinPosition
{
    uint16 x;
    uint16 y;
    uint16 z;
};

typedef char G3CoinPositionSize[sizeof(G3CoinPosition) == 6 ? 1 : -1];

struct G3Collectibles
{
    enum State { available, active, dormant, collected, saved };
    static const uint32 capacity = 100;

    uint32 depth;
    uint32 position_base;
    uint32 position_count;
    uint32 state_base;
    bool positions_ready;
    bool states_ready;
    G3CoinPosition positions[capacity];
    uint8 states[capacity];

    void Clear();
    void Allocate(uint32 game, uint32 entries);
    void InvalidateSpan(uint32 address, uint32 bytes);
    uint8 *StateAt(uint32 address);
    G3CoinPosition *PositionAt(uint32 address);
    uint8 *ScriptWord(uint32 address, uint32 &size);
    bool HasScriptWord(uint32 address);
    void SaveCheckpoint(uint32 game);
    uint32 HandleEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
    void InitializeLevel(uint32 game);
    uint32 RestoreCheckpoint(uint32 game);
    uint32 Remaining(uint32 object);
    uint32 Reserve(uint32 object);
    uint32 Spawn(uint32 object, uint32 x, uint32 y, uint32 z, uint32 guest_stack);
    uint32 Scatter(uint32 object, uint32 incoming_v0, uint32 guest_stack);
    void ActivateNearby(uint32 game, uint32 guest_stack);
    void Respawn(uint32 game, uint32 index, uint32 guest_stack);
    uint32 ItemId(uint32 object) const;
    uint32 InitializeObject(uint32 object, uint32 guest_stack);
    void StorePosition(uint32 object, uint32 game);
    uint32 BeginPickup(uint32 object);
    uint32 Collect(uint32 object, uint32 game, uint32 guest_stack);
    uint32 UpdateObject(uint32 object, uint32 game, uint32 guest_stack);
};

extern G3Collectibles collectibles;

#endif
