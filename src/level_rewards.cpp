#include <stdlib.h>
#include <string.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"
#include "level_selection.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 GameProgress::FindRewardResource(void)
{
    FUNCTION_MARKER(0x8006C634, "SLUS_008.06");
    uint32 resource = level_res.FindByName((const uint8 *)"boskeyb_");
    if (resource == 0)
    {
        resource = level_res.FindByName((const uint8 *)"boskeyc_");
        if (resource == 0)
            resource = level_res.FindByName((const uint8 *)"remred__");
    }
    uint32 level = this->cur_level;
    if (level - 11 < 5)
        resource = 0;
    return resource;
}

ObjectSlot *GameProgress::SpawnLevelReward(uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006C6B4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = this->FindRewardResource();
    if (resource == 0)
        return 0;
    ObjectSlot *object = ObjectPool::SpawnResourceObject(this->level_bindings.player, resource, frame);
    ObjectEventHandler callback = level_code_registry.FindBehavior((const uint8 *)"reward__");
    if (object == 0)
        return 0;
    if (!callback.Empty())
    {
        object->state.render.event_handler = callback;
        callback.Invoke(object, &game_progress, 1, 0, frame);
        object->state.render.model_idx = (sint16)model;
        return object;
    }
    uint32 flags = object->state.render.flags;
    object->state.render.flags = ((flags | 0x10) & 0xfffffbff) | 0x20;
    return 0;
}

uint32 GameProgress::CheckRewardUnlocks(GameProgress *game, uint32 prev_count, uint32 previous_flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006C774, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    bool awarded = false;
    uint32 count = this->remote_count;
    if (count != prev_count && count == 5)
    {
        this->SetNamedFlag(game, (const uint8 *)"boskey1_", 1);
        debug_menu_state.RemoteRow().maximum = 99;
        awarded = true;
    }
    uint32 level = this->cur_level;
    uint32 result = 1;
    if (level - 20 < 3)
    {
        level = this->cur_level;
        uint32 bit = 1u << (level & 31);
        result = previous_flags & bit;
        if (result == 0)
        {
            uint32 flags = this->level_completion_flags;
            result = 20;
            if ((flags & bit) != 0)
            {
                if (level == 20)
                {
                    this->SetNamedFlag(game, (const uint8 *)"dor2opn_", 1);
                    this->SetNamedFlag(game, (const uint8 *)"dor2cin_", 1);
                }
                level = this->cur_level;
                result = 22;
                if (level == 21)
                {
                    this->SetNamedFlag(game, (const uint8 *)"dor3opn_", 1);
                    this->SetNamedFlag(game, (const uint8 *)"dor3cin_", 1);
                    level = this->cur_level;
                    result = 22;
                }
                if (level == 22)
                {
                    this->SetNamedFlag(game, (const uint8 *)"dor4opn_", 1);
                    result = this->SetNamedFlag(game, (const uint8 *)"dor4cin_", 1);
                }
            }
        }
    }
    if (awarded)
    {
        level = this->cur_level;
        result = level - 23 < 4;
        if (result != 0)
        {
            result = this->level_bindings.Level().entry_scripts[0];
            if (result != 0)
            {
                this->ResumePlay();
                uint32 sequence = this->level_bindings.Level().entry_scripts[0];
                ObjectSlot *player = this->level_bindings.player;
                return script_suspension.RunObjectScript(player, sequence + 4, frame);
            }
        }
    }
    return result;
}

ObjectSlot *GameProgress::AwardLevelPickup(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006c914, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 level = this->cur_level;
    uint32 prev_count = this->remote_count;
    uint32 previous_flags = this->level_completion_flags;
    ObjectSlot *reward = 0;
    if (level - 11 < 5)
    {
        uint32 lives = this->lives;
        this->fifty_reward_claimed = 1;
        ++lives;
        this->lives = lives;
        if (lives == 100)
            this->lives = 99;
        ObjectSlot *player = this->level_bindings.player;
        uint32 data = named_res.Get(ResourceGexhead);
        ObjectPool::SpawnResourceObject(player, data, frame);
    }
    else if (((level - 20) & 0xffff) < 3)
    {
        uint32 shift = this->cur_level & 31;
        this->level_completion_flags = previous_flags | (uint32(1) << shift);
        reward = this->SpawnLevelReward(0, frame);
        ObjectSlot *player = &player_lifecycle.default_slot;
        ObjectSlot::Checked(player).state.render.pose.animation = 0;
        ObjectSlot::Checked(player).state.behavior.player.action = 0x02000000;
        if (this->cur_level == 22)
            this->remote_count = this->remote_count + 1;
    }
    else
    {
        uint32 repeat = 1;
        if (level < 28)
        {
            uint32 shift = this->cur_level & 31;
            uint32 bit = uint32(1) << shift;
            if ((previous_flags & bit) == 0)
            {
                repeat = 0;
                uint32 count = this->remote_count;
                this->level_completion_flags = previous_flags | bit;
                this->remote_count = count + 1;
            }
        }
        reward = this->SpawnLevelReward(repeat, frame);
    }
    this->camera_modes.ExitLookMode(frame);
    this->CheckRewardUnlocks(game, prev_count, previous_flags, frame);
    return reward;
}
