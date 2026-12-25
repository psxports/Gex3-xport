#ifndef LEVEL_SELECTION_H
#define LEVEL_SELECTION_H

#include "xport.h"

const uint8 *G3LevelName(uint32 index);
sint16 G3LevelTitleToken(uint32 index);
sint16 G3LevelSaveLabelToken(uint32 index);
sint16 G3LevelObjectiveToken(uint32 level, uint32 field);
uint16 G3LevelCategory(uint32 index);
uint16 G3LevelIconNumber(uint32 index);
sint16 G3LevelVoiceKey(uint32 index);
sint16 G3LevelVoiceDivisor(uint32 index);
sint16 G3LevelCompletionVoiceKey(uint32 index);

class LevelSelection
{
    uint16 selected_row;
    uint32 replay_cycle;
    uint8 cave_name[12];
    uint8 cave_root[8];
    uint8 fly_name[8];
    uint8 fly_root[4];
    uint8 *TransitionRegion(uint32 address, uint32 *remaining);

public:
    uint8 *TransitionString(uint32 address);
    uint8 *TransitionSpan(uint32 address, uint32 bytes);
    bool OwnsTransitionStringAddress(uint32 address) const;
    bool TouchesTransitionStrings(uint32 address, uint32 bytes) const;
    uint32 cave_root_address;
    uint32 cave_name_address;
    uint32 fly_root_address;
    uint32 fly_name_address;

    void Initialize() { selected_row = 0; }
    void InitializeTransitionAddresses()
    {
        cave_root_address = 0x8009d67c;
        cave_name_address = 0x8009d670;
        fly_root_address = 0x8009d694;
        fly_name_address = 0x8009d68c;
        const uint8 initial_cave_name[12] = "gexcave6";
        const uint8 initial_cave_root[8] = "gexcave";
        const uint8 initial_fly_name[8] = "fly77";
        const uint8 initial_fly_root[4] = "fly";
        for (uint32 i = 0; i < 12; ++i) cave_name[i] = initial_cave_name[i];
        for (uint32 i = 0; i < 8; ++i) { cave_root[i] = initial_cave_root[i]; fly_name[i] = initial_fly_name[i]; }
        for (uint32 i = 0; i < 4; ++i) fly_root[i] = initial_fly_root[i];
    }
    void InitializeReplayCycle() { replay_cycle = 0xffffffff; }
    uint32 NextReplayLevel()
    {
        static const uint8 levels[3] = {0, 13, 3};
        ++replay_cycle;
        if (replay_cycle == 3)
            replay_cycle = 0;
        return levels[replay_cycle];
    }
    uint32 Update(uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack);
    uint32 Advance(uint32 count);
    uint32 RowPosition(uint32 selection, uint32 count);
};

extern LevelSelection level_selection;

#endif
