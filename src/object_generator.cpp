#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

static uint32 InitializeObjectGenerator(uint32 object)
{
    FUNCTION_MARKER(0x80065a6c, "SLUS_008.06");
    uint32 result = r_u32(object + 0x10) | 0x100800;
    uint32 descriptor = r_u32(object + 0x28);
    uint32 state = object + 0x104;
    w_u32(object + 0x10, result);
    w_u32(state + 0xc, 0);
    w_u32(state + 4, 0);
    w_u32(state + 0x10, 0);
    if (descriptor == 0)
        return result;
    uint32 end = r_u32(descriptor + 4);
    if (end != 0 && (r_u16(descriptor + 0x10) & 4) == 0)
        w_u32(state + 0xc, 1);
    else
    {
        uint32 delay = r_u32(descriptor);
        w_u32(object + 0x104, delay);
    }
    uint32 flags = r_u16(descriptor + 0x10);
    result = flags & 2;
    if ((flags & 1) != 0 && result != 0)
    {
        uint32 pool = game_progress.effect_pool_address;
        result = AllocateEffectTransform(pool);
        w_u32(state + 4, result);
    }
    return result;
}

static uint32 UpdateObjectGenerator(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065b18, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 descriptor = r_u32(object + 0x28);
    uint32 state = object + 0x104;
    uint32 resource = G3FindLevelResourceByName(descriptor + 8);
    if (descriptor == 0 || resource == 0)
        return G3Function80038798(object, 0, 0, frame);
    uint32 mode = r_u32(state + 0xc);
    if (mode == 1)
    {
        uint32 result = r_u32(object + 0x104) + 1;
        w_u32(object + 0x104, result);
        uint32 end = r_u32(descriptor + 4);
        if (result == end)
        {
            result = r_u32(descriptor);
            w_u32(object + 0x104, result);
            w_u32(state + 0xc, 0);
        }
        return result;
    }
    uint32 timer = r_u32(object + 0x104) + 1;
    w_u32(object + 0x104, timer);
    uint32 delay = r_u32(descriptor);
    if ((sint32)timer < (sint32)delay)
        return 1;
    w_u32(object + 0x104, 0);
    if (r_u8(descriptor + 0x12) != 0)
    {
        uint32 sequence = r_u32(descriptor + 0x14);
        if (sequence != 0)
            script_suspension.RunObjectScript(object, sequence + 4, frame);
    }
    uint32 flags = r_u16(descriptor + 0x10);
    if ((flags & 1) != 0)
    {
        uint32 binding = FindObjectPaths(object, 0);
        uint32 storage = r_u32(state + 4);
        uint32 list = level_resources.Resource(resource)->models;
        uint32 pool = game_progress.effect_pool_address;
        uint32 entry = r_u32(list);
        return SpawnPathEffectPair(binding, entry, storage, pool);
    }
    uint32 created = G3SpawnResourceObject(object, resource, frame);
    if (created == 0)
        return 0;
    flags = r_u32(created + 0x14);
    w_u32(created + 0x14, flags | 0x10000000);
    uint32 target = G3FindLevelBehaviorByName((const uint8 *)"generic_");
    w_u32(created + 0xec, target);
    G3DispatchObjectInitialization(created, frame);
    flags = r_u16(descriptor + 0x10);
    if ((flags & 4) != 0)
    {
        uint32 notified = r_u32(state + 8);
        if (notified == 0)
        {
            uint32 player = player_lifecycle.object_address;
            w_u32(state + 8, 1);
            target = r_u32(player + 0xec);
            if (target != 0)
            {
                uint32 payload = r_u32(descriptor + 4);
                G3DispatchStateEvent(target, player, game, 0x7df, payload, frame);
            }
        }
    }
    uint32 count = r_u32(state + 0x10);
    w_u32(state + 0x10, count + 1);
    flags = r_u32(object + 0x10);
    uint32 result = flags | 0x400;
    w_u32(object + 0x10, result);
    return result;
}

static void HandleGeneratorPayload(uint32 object, uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065d14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (payload == 0)
        G3Function8002A9AC(object, frame);
}

uint32 DispatchObjectGenerator(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800659b0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        InitializeObjectGenerator(object);
        return 3;
    case 2:
        UpdateObjectGenerator(object, game, frame);
        return 3;
    case 9:
        HandleGeneratorPayload(object, game, payload, frame);
        return 3;
    case 16:
    {
        uint32 timer = r_u32(object + 0x114) - 1;
        w_u32(object + 0x114, timer);
        if ((sint32)timer <= 0)
        {
            w_u32(object + 0x114, 0);
            uint32 flags = r_u32(object + 0x10);
            w_u32(object + 0x10, flags & 0xfffffbff);
        }
        return 3;
    }
    default:
        return 0;
    }
}
