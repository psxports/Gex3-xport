#ifndef G3_RESULTS_SCENE_H
#define G3_RESULTS_SCENE_H

#include "xport.h"
#include "psx.h"

struct G3TextMeasureOperands;

struct G3ResultsSceneState
{
    uint32 reserved_word;
    uint16 reserved_half;
    uint16 animation;
    uint32 objects[6];
    uint32 positions[13];
    uint32 effect_origin[2];
    uint8 text[20];
    void Initialize();
    uint32 CreateObject(uint32 resource, SVECTOR *position, uint32 model, uint32 guest_stack);
    uint32 SelectModel(uint32 game, uint32 index);
    uint32 DrawHeading(uint32 game, uint32 guest_stack, G3TextMeasureOperands *operands);
    uint32 SetUp(uint32 game, uint32 guest_stack);
    void HideLevelObjects(uint32 list);
    void RotateObjects();
    uint32 SpawnRewardEffect(uint32 game, uint32 guest_stack);
    uint32 Render(uint32 object, uint32 game, uint32 guest_stack);
    uint32 CreateSingleIcon(SVECTOR *position, uint32 guest_stack);
    uint32 CreateLevelIcons(uint32 game, SVECTOR *position, uint32 guest_stack);
    uint32 CreateBonusIcons(SVECTOR *position, uint32 guest_stack);

    void Clear()
    {
        reserved_word = 0;
        reserved_half = 0;
        animation = 0;
        for (uint32 i = 0; i < 6; ++i) objects[i] = 0;
    }

    uint32 ReadWord(uint32 offset) const
    {
        if (offset == 0) return reserved_word;
        if (offset == 4) return (uint32)reserved_half | ((uint32)animation << 16);
        return objects[(offset - 8) >> 2];
    }

    void WriteWord(uint32 offset, uint32 value)
    {
        if (offset == 0) reserved_word = value;
        else if (offset == 4) { reserved_half = (uint16)value; animation = (uint16)(value >> 16); }
        else objects[(offset - 8) >> 2] = value;
    }
};

#endif
