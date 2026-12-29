#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"
#include "level_code_registry.h"

uint32 SuctionState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_23");
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).SuckyInitialize();
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot::Checked(event_slot).SuckyUpdate();
        return 1;
    }
    return 0;
}

struct SuctionSettings
{
    uint32 duration;
    Vector3s offset;
};

typedef char SuctionSettingsLayout[offsetof(SuctionSettings, offset) == 4 ? 1 : -1];

void ObjectSlot::SuckyInitialize()
{
    FUNCTION_MARKER(0x0000005c, "G3L_23");
    uint32 data = this->state.render.custom_data;
    SuctionState &actor_state = this->state.behavior.suction;
    const SuctionSettings *settings = 0;
    if (data)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = data - file.address;
        if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(SuctionSettings))
            abort();
        settings = (const SuctionSettings *)(file.data + offset);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor_state.offset.component[axis] = settings ? settings->offset.component[axis] : 0;
    }
    actor_state.elapsed = 0;
    actor_state.threshold = 12;
    actor_state.remaining = 0;
    actor_state.duration = settings ? settings->duration : 150;
}

void ObjectSlot::SuckyUpdate()
{
    FUNCTION_MARKER(0x000000d8, "G3L_23");
    ObjectRenderState &actor = this->state.render;
    SuctionState &actor_state = this->state.behavior.suction;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 previous = actor_state.elapsed;
    ObjectSlot::Checked(player);
    actor_state.elapsed = 0;
    if (game_progress.camera_modes.Current() == 6)
    {
        if (game_progress.camera_modes.LookModeReady() != 0)
        {
            uint32 count = previous + 1;
            sint32 threshold = actor_state.threshold;
            actor_state.elapsed = count;
            if (threshold < (sint32)count && (sint32)actor.event_flags < 0 && actor_state.IsNearScreenCenter(*game_progress.frame_buffers.MatrixSpan(actor.matrices)) != 0)
            {
                player = game_progress.level_bindings.player;
                if (ObjectSlot::Checked(player).state.render.pending_sequence == 0 && player_lifecycle.asset.runtime.jump.damage_timer == 0)
                {
                    player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(35);
                    uint32 result = this->FindEventScript(0x40000000);
                    player = game_progress.level_bindings.player;
                    ObjectSlot::Checked(player).state.render.pending_sequence = result;
                    game_progress.camera_modes.DelayLookRecovery(30);
                    uint32 duration = actor_state.duration;
                    actor_state.elapsed = 0;
                    actor_state.remaining = (sint32)duration;
                }
            }
        }
    }
    sint32 remaining = actor_state.remaining;
    uint32 flags;
    if (remaining > 0)
    {
        actor_state.remaining = remaining - 1;
        player_lifecycle.objects.trail_src = this;
        flags = actor.flags | 0x400;
    }
    else
    {
        player_lifecycle.objects.trail_src = 0;
        flags = actor.flags & 0xfffffbff;
    }
    actor.flags = flags;
}

uint32 SuctionState::IsNearScreenCenter(const MATRIX &seg) const
{
    FUNCTION_MARKER(0x00000224, "G3L_23");
    MATRIX local;
    memcpy(&local, &seg, sizeof(local));
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        local.t[axis] = (sint32)((uint32)local.t[axis] + (uint32)offset.component[axis]);
    }
    MATRIX projected;
    ComposeModelView(game_progress.camera_matrices.projection, local, projected);
    uint32 proj_x = (uint32)projected.t[0];
    uint32 proj_y = (uint32)projected.t[1];
    uint32 depth = (uint32)projected.t[2];
    if (depth - 0x141 >= 0x81f)
        return 0;
    sint32 screen_x = (sint32)(((proj_x << 2) + proj_x) << 6) / (sint32)depth;
    sint32 screen_y = (sint32)(((proj_y << 2) + proj_y) << 6) / (sint32)depth;
    return screen_x > -50 && screen_x < 50 && screen_y > -50 && screen_y < 50 ? 1 : 0;
}
