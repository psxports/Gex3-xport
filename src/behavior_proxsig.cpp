#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ProximityState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_71");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.proximity.Initialize(slot.state.render);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.proximity.Update(slot.state.render, shared.proximity_script, frame);
            return 1;
        }
        case 9:
            ObjectSlot::Checked(event_slot).state.behavior.proximity.Configure(event_data.value);
            return 1;
        case 15:
            shared.LoadProximityScript(event_data.value);
            return 1;
        default:
            return 0;
    }
}

uint32 ProximityState::PlayerDistance(const ObjectPose &origin) const
{
    FUNCTION_MARKER(0x0000009c, "G3L_71");
    const ObjectPose &player = player_lifecycle.default_slot.state.render.pose;
    sint32 x = (sint16)((uint16)origin.pos.xyz.x - (uint16)player.pos.xyz.x);
    sint32 y = (sint16)((uint16)origin.pos.xyz.y - (uint16)player.pos.xyz.y);
    sint32 z = (sint16)((uint16)origin.pos.xyz.z - (uint16)player.pos.xyz.z);
    if (this->ignore_height)
        z = 0;
    uint32 xx = (uint32)(x * x);
    uint32 yy = (uint32)(y * y);
    uint32 zz = (uint32)(z * z);
    return FixedSquareRoot(xx + yy + zz, 0);
}

void LevelEventState::LoadProximityScript(uint32 resource)
{
    FUNCTION_MARKER(0x00000128, "G3L_71");
    const LevelResource &desc = *level_res.Resource(resource);
    if (memcmp(level_res.Name(desc.name), "cyls", 4) != 0)
        return;
    uint32 commands = desc.custom_data;
    if (commands == 0)
        return;
    uint32 definitions;
    if (!game_progress.FindPropertyValue(commands, (const uint8 *)"ptr_defs", &definitions))
        return;
    if (definitions != 0)
        proximity_script = definitions;
}

void ProximityState::Initialize(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000198, "G3L_71");
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(commands);
    actor.flags = actor.flags | 0x800;
    this->prev_distance = PlayerDistance(actor.pose);
}

void ProximityState::Update(const ObjectRenderState &actor, uint32 default_script, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000264, "G3L_71");
    uint32 frame = guest_stack - 0x38;
    uint32 distance = 0;
    if (this->enabled)
    {
        uint32 data = actor.custom_data;
        distance = PlayerDistance(actor.pose);
        uint32 count = 1;
        const ProximityBand fallback = {0, 0x500, default_script};
        const ProximityBand *bands = data ? ProximityBand::FromLevel(data, count) : &fallback;
        for (uint32 index = 0; index < count; ++index)
        {
            const ProximityBand &band = bands[index];
            sint32 lower = band.lower;
            if ((sint32)distance >= lower)
            {
                sint32 upper = band.upper;
                if ((sint32)distance < upper)
                {
                    bool trigger = true;
                    if (this->on_entry != 0)
                    {
                        sint32 previous = (sint32)this->prev_distance;
                        if (previous >= lower && previous < upper)
                            trigger = false;
                    }
                    if (trigger)
                    {
                        uint32 script = band.script;
                        ObjectSlot *player = &player_lifecycle.default_slot;
                        script_suspension.RunObjectScript(player, script + 4, frame);
                    }
                }
            }
        }
    }
    this->prev_distance = distance;
}

void ProximityState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000003a4, "G3L_71");
    if (commands == 0)
        return;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_on__"))
        this->enabled = 1;
    else if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_off_"))
        this->enabled = 0;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_nter"))
        this->on_entry = 1;
    if (game_progress.FindPropertyValue(commands, (const uint8 *)"cmd_infi"))
        this->ignore_height = 1;
}
