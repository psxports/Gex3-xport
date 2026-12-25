#ifndef G3_COSTUME_STATE_H
#define G3_COSTUME_STATE_H

#include "xport.h"

struct G3CostumeState
{
    uint32 DiscoverModelParts(uint32 guest_stack);
    uint32 DetachModelParts();
    uint32 BindModelParts();
    uint32 RestoreFirstModelPart(uint32 state);
    void ResetPlayerModelChannels(uint32 data);

    const uint8 *previous_name;
    uint32 model_parts_initialized;

    void Initialize() { previous_name = 0; model_parts_initialized = 0; }
    uint32 Apply(uint32 player, uint32 game, uint32 state, uint32 guest_stack);
    uint32 ApplyResource(uint32 object, uint32 resource, uint32 enabled, uint32 guest_stack);
};

extern G3CostumeState costume_state;

#endif
