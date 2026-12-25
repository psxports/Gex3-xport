#ifndef G3_TEXT_STATE_H
#define G3_TEXT_STATE_H

#include "xport.h"

struct GameTextCommand
{
    uint16 x;
    uint16 y;
    uint8 command;
    uint8 option;
    uint8 flags;
    uint8 reserved;
};

struct GameTextState
{
    uint32 font_resource_address;
    uint32 render_mode;
    uint32 normal_x;
    uint32 normal_y;
    uint32 large_x;
    uint32 large_y;
    uint16 preserve_indent;
    uint16 alternate_height;
    uint32 command_count;
    uint32 saved_command_count;
    uint16 texture_page;
    uint16 palette;
    uint16 texture_origin[2];
    uint16 texture_width;
    uint16 ordering_depth;
    uint32 large_depth;
    GameTextCommand commands[512];
    void Clear();
    void Initialize();
    uint32 Enqueue(uint32 command, uint32 x, uint32 y, uint32 option, uint32 enabled);
    void Render(uint32 guest_stack);
    void RestoreQueue();
    uint32 RenderNormal(uint32 guest_stack);
    void RenderLarge(uint32 guest_stack);
    uint32 DrawCommand(GameTextCommand *entry, uint32 guest_stack);
};

extern GameTextState game_text_state;

#endif
