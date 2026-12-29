#ifndef DEBUG_MENU_H
#define DEBUG_MENU_H

#include "xport.h"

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
    uint32 CountRows(const DebugMenuRow *entry);
    void SaveSelection();
    void Update(uint32 guest_stack);
    static uint32 SelectDebugLevel(uint32 guest_stack);
    static uint32 SelectLevelMovie(uint32 guest_stack);

    uint32 sel_row;
    DebugMenu *cur_menu;
    DebugMenuRow &RemoteRow();
    void Initialize();
    static uint32 SelectStoryMovie(uint32 guest_stack);
    static uint32 AwardRemote(uint32 guest_stack);
    static uint32 ExitAndToggleCheats(uint32 guest_stack);
};

extern DebugMenuState debug_menu_state;

#endif
