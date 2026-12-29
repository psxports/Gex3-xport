#ifndef COSTUME_STATE_H
#define COSTUME_STATE_H

#include "xport.h"

struct ObjectSlot;

struct CostumeState
{
    uint32 ChangeCostumeCommand(uint32 command, uint32 guest_stack);
    uint32 DiscoverModelParts();
    uint32 RestoreModelChannels();
    uint32 DetachModelParts();
    uint32 BindModelParts();
    uint32 RestoreFirstModelPart();
    void ResetPlayerModelChannels();

    const uint8 *prev_name;
    uint32 model_parts_initialized;

    void Initialize()
    {
        prev_name = 0;
        model_parts_initialized = 0;
    }

    uint32 ApplyResource(ObjectSlot *object, uint32 resource, uint32 enabled, uint32 guest_stack);
    uint32 Apply(ObjectSlot *player, const uint8 *requested_name, uint32 guest_stack);
};

extern CostumeState costume_state;

#endif
