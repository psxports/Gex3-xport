#ifndef HUD_H
#define HUD_H

#include "xport.h"
#include "level_resources.h"

struct HudSprite
{
    NamedResourceSlot res_slot;
    uint32 face;
    uint32 time;
    uint32 x;
    uint32 y;
    uint16 mirror;
    uint16 translucent;
    uint32 scale_x;
    uint32 scale_y;
    uint32 original_address;

    uint32 DrawResource(uint32 resource, uint32 *fmt_arg1, uint32 *fmt_arg2) const;
    uint32 DrawTexturedIcon(uint32 center_x, uint32 center_y, uint32 resource, uint32 *fmt_arg1, uint32 *fmt_arg2) const;
    uint32 Draw(uint32 *fmt_arg1, uint32 *fmt_arg2) const;
    void DrawObjective(const uint8 *text, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack, uint32 *fmt_arg1, uint32 *fmt_arg2);
    uint32 DrawObjectiveWithMarker(const uint8 *text, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack, uint32 *fmt_arg1, uint32 *fmt_arg2);
};

struct HudCounter
{
    uint32 DrawCounterDigits(HudSprite &icon, uint32 single_pos, uint32 double_pos);
    uint32 CountLevelRewards(uint32 level);

    enum Phase
    {
        entering = 1,
        visible,
        leaving,
        hidden,
        disabled
    };

    uint16 displayed;
    uint16 target;
    uint16 phase;
    uint16 horizontal_offset;
    uint16 vertical_offset;
    uint16 hold_frames;
    uint16 anim_step;
    uint16 angle;
};

struct HudState
{
    HudCounter counters[12];

    void Clear();
    uint32 Reset();
    uint32 Hide(uint32 index);
    uint32 Disable(uint32 index);
    uint32 HideAll();
    static uint32 DrawRewardFraction(uint32 x, uint32 y, sint32 value, sint32 total);
    uint32 Draw(uint32 guest_stack);
    uint32 Show(uint32 kind, uint32 value);

    uint32 ShowLevel(uint32 level);
    uint32 CycleLevel(uint32 forward);
    uint32 ShowPawCoins();
    uint32 ShowHealth();
};

#endif
