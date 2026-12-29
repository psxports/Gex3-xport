#include <string.h>

#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "level_selection.h"
#include "voice_stream.h"

uint32 PlayerLifecycle::ResetLevelEquipment(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006F620, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot::Checked(event_slot);
    ObjectSlot *linked = this->objects.ptbug;
    if (linked != 0)
    {
        linked->state.behavior.ptbug.ReleasePtbug();
        this->objects.ptbug = 0;
        uint32 count = game_progress.health_cur;
        sint32 limit = (sint32)(sint16)game_progress.health_maximum;
        uint32 next = count + 1;
        game_progress.health_cur = (uint16)(next);
        bool clamp = limit < (sint32)(sint16)next;
        uint32 raw_limit = game_progress.health_maximum;
        if (clamp)
            game_progress.health_cur = (uint16)(raw_limit);
        game_progress.hud.ShowHealth();
    }
    ObjectSlot *active = this->objects.powerup;
    if (active != 0)
    {
        this->RemoveActiveSpitPower(event_slot);
        game_progress.hud.ShowHealth();
    }
    return costume_state.Apply(event_slot, 0, frame);
}

uint32 PlayerLifecycle::DetachPowerup(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800775C8, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = actor.flags;
    ObjectSlot::Checked(player);
    uint32 result = flags & 0xfffffbff;
    actor.flags = result;
    this->objects.powerup = 0;
    this->asset.runtime.equipment.powerup_seg = (sint16)(0);
    this->asset.runtime.jump.launcher_timer = (sint16)(0);
    this->asset.runtime.interactions.countdown = (sint16)(0);
    return result;
}

uint32 ObjectSlot::RemoveSpitPower()
{
    FUNCTION_MARKER(0x80081E08, "SLUS_008.06");
    uint32 variant = this->state.behavior.spit_power.variant;
    uint32 selection = variant == 1 ? 4 : variant == 2 ? 1 : 3;
    game_progress.hud.Hide(8);
    player_lifecycle.DetachPowerup(this);
    player_lifecycle.default_slot.ChangePlayerFaceColors(selection, 0, 0);
    return this->RequestRemoval();
}

uint32 PlayerLifecycle::LauncherTimer(ObjectSlot *event_slot)
{
    uint32 state = ObjectSlot::Checked(event_slot).state.render.private_data;
    if (state == 0)
        return 0;
    return (uint32)this->asset.runtime.jump.launcher_timer;
}
