#ifndef G3_HUD_H
#define G3_HUD_H

#include "xport.h"

struct HudSprite
{
    uint32 resource_index;
    uint32 face;
    uint32 time;
    uint32 x;
    uint32 y;
    uint16 mirror;
    uint16 translucent;
    uint32 scale_x;
    uint32 scale_y;
    uint32 original_address;

    uint32 DrawResource(uint32 resource, uint32 *second_glyph, uint32 *third_glyph) const;
    uint32 Draw(uint32 *second_glyph, uint32 *third_glyph) const;
};

struct HudCounter
{
    enum Phase { entering = 1, visible, leaving, hidden, disabled };

    uint16 displayed;
    uint16 target;
    uint16 phase;
    uint16 horizontal_offset;
    uint16 vertical_offset;
    uint16 hold_frames;
    uint16 animation_step;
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
    uint32 Show(uint32 kind, uint32 value);
    uint32 ShowLevel(uint32 level);
    uint32 CycleLevel(uint32 forward);
    uint32 Draw(uint32 guest_stack);
};

uint32 DrawLevelObjectives(uint32 guest_stack);

#endif
