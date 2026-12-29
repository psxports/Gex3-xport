#ifndef LEVEL_SELECTION_H
#define LEVEL_SELECTION_H

#include "xport.h"

struct LevelDescriptor
{
    const char *name;
    sint16 title_token;
    sint16 objective_tokens[5];
    uint16 category;
    uint16 icon_number;
    sint16 voice_key;
    sint16 voice_divisor;
    sint16 completion_voice_key;

    static const LevelDescriptor *Find(uint32 index);
    static const uint8 *Title(uint32 level, uint32 *text_address = 0, uint32 *count = 0);
    static uint32 Category(uint32 level);
};

const uint8 *LevelName(uint32 index);
sint32 FindLevelIndex(const uint8 *name);
sint16 LevelSaveLabelToken(uint32 index);
uint16 LevelIconNumber(uint32 index);

struct BonusLevelCode
{
    uint32 row;
    const char *flag;

    static const BonusLevelCode &ForLevel(uint32 level, uint32 variant);
};

const uint8 *VaultFlag(uint32 level);

class LevelSelection
{
    uint16 sel_row;
    uint32 replay_cycle;
    uint8 cave_name[12];
    uint8 cave_root[8];
    uint8 fly_name[8];
    uint8 fly_root[4];
    bool ValidTransition(const uint8 *root, const uint8 *name) const;

public:
    uint32 ReturnToCaveOrFly(uint32 selection, uint32 guest_stack);

private:
public:
    enum Destination
    {
        Cave,
        Fly
    };

private:
    sint32 PrepareArchiveNames(const uint8 *root, const uint8 *level_name);

public:
    uint32 EnterByIndex(uint32 index, uint32 guest_stack);
    uint32 StartNextReplay(uint32 guest_stack);
    uint32 EnterDestination(Destination destination, uint32 guest_stack);

    void Initialize()
    {
        sel_row = 0;
    }

    void InitializeDestinations();

    void InitializeReplayCycle()
    {
        replay_cycle = 0xffffffff;
    }

    uint32 EnterLevel(const uint8 *root, uint8 *name, uint32 guest_stack);
    uint32 RowPosition(uint32 selection, uint32 count);

    uint32 NextReplayLevel()
    {
        static const uint8 levels[3] = {0, 13, 3};
        ++replay_cycle;
        if (replay_cycle == 3)
            replay_cycle = 0;
        return levels[replay_cycle];
    }

    uint32 Advance(uint32 count);
    uint32 Update(uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 InitializeStartupLevel();
};

extern LevelSelection level_selection;

#endif
