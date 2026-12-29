#ifndef RESULTS_SCENE_H
#define RESULTS_SCENE_H

#include "xport.h"
#include "psx.h"

struct TextFormatOperands;
struct ObjectSlot;
struct ObjectRenderState;

struct ResultsSceneState
{
    enum
    {
        icon_count = 6
    };

    uint16 animation;
    ObjectSlot *icons[icon_count];
    uint32 poss[13];
    SVECTOR effect_origin;
    uint8 text[20];
    void Initialize();
    ObjectSlot *CreateObject(uint32 resource, SVECTOR *position, uint32 model, uint32 guest_stack);
    void HideLevelObjects();
    ObjectSlot *CreateSingleIcon(SVECTOR *position, uint32 guest_stack);
    uint32 SelectModel(uint32 index);
    uint32 CreateLevelIcons(SVECTOR *position, uint32 guest_stack);
    ObjectSlot *CreateBonusIcons(SVECTOR *position, uint32 guest_stack);
    uint32 SetUp(uint32 guest_stack);
    uint32 DrawHeading(uint32 guest_stack, TextFormatOperands *operands);
    uint32 SpawnRewardEffect();
    void RotateObjects();
    uint32 Render(ObjectRenderState &actor, uint32 guest_stack);

    void Clear()
    {
        animation = 0;
        for (uint32 i = 0; i < icon_count; ++i)
        {
            icons[i] = 0;
        }
    }
};

#endif
