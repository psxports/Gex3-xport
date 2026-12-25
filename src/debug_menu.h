#ifndef G3_DEBUG_MENU_H
#define G3_DEBUG_MENU_H

#include "xport.h"

struct DebugLevelChoice
{
    const char *name;
    uint32 level;
};

extern const DebugLevelChoice debug_level_choices[13];
extern const DebugLevelChoice debug_sequence_choices[3];

struct DebugMenu;

struct DebugMenuRow
{
    uint32 kind;
    uint32 minimum;
    uint32 maximum;
    const char *text;
    uint32 mask;
    uint32 *value;
    uint32 (*action)(uint32 guest_stack);
    DebugMenu *submenu;
};

struct DebugMenu
{
    uint32 saved_row;
    const DebugMenuRow *rows;
};

extern DebugMenu debug_menus[18];

struct DebugMenuState
{
    uint32 selected_row;
    DebugMenu *current_menu;
    void Initialize();
    uint32 CountRows(const DebugMenuRow *entry);
    void SaveSelection(uint32 guest_stack);
    void Update(uint32 game, uint32 guest_stack);
};

extern DebugMenuState debug_menu_state;

#endif
