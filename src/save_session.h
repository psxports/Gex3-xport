#ifndef SAVE_SESSION_H
#define SAVE_SESSION_H

#include "xport.h"

enum SaveMenuConstants
{
    SaveMenuHeadingY = 160,
    SaveMenuHeadingStep = 16,
    SaveMenuRowSpacing = 32,
    SaveMenuRowOrigin = 16,
    SaveMenuVolumeSteps = 11
};

class SaveSession
{
public:
    uint32 selected_slot;
    uint32 elapsed;
    uint32 result;
    uint32 overwrite_slot;
    uint32 mode;
    uint32 active;
    uint32 label_value;
    uint32 game;

    void Initialize();
    void Reset();
    uint32 Elapsed() const;
    uint32 Selected() const;
    void SetElapsed(uint32 value);
    void SetSelected(uint32 value);
    void SetLabelValue(uint32 value);
    uint32 CloseMenu();
    uint32 MenuActive() const;
    uint32 Game() const;
    uint32 PayloadGame() const;
};

extern SaveSession save_session;

typedef uint32 (*SaveMenuRowCallback)(uint32, uint32, uint32, uint32);
typedef uint32 (*SaveMenuPageCallback)(uint32, uint32, uint32, uint32);
typedef uint32 (*SaveMenuExitCallback)(uint32, uint32);

struct SaveMenuPage
{
    SaveMenuPageCallback callback;
    uint32 selected;
    uint32 argument;
    SaveMenuExitCallback exit_callback;
};

class SaveMenuLayout
{
public:
    uint32 game;
    uint32 count;
    uint32 auxiliary;
    uint32 position;
    uint32 scale;
    SaveMenuRowCallback rows[8];
    uint32 page_index;
    SaveMenuPage pages[8];

    void Initialize();
    uint32 Game(uint32 context);
    uint32 SetScale(uint32 value);
    uint32 IsRoot();
    uint32 PageArgument(uint32 context);
    void InsertPage(uint32 context, SaveMenuPageCallback callback, uint32 data, uint32 argument, SaveMenuExitCallback exit_callback);
    void StartPages(uint32 context, SaveMenuPageCallback callback, uint32 data, uint32 argument, uint32 guest_stack);
    uint32 PushPage(uint32 context, SaveMenuPageCallback callback, uint32 data, SaveMenuExitCallback argument, uint32 incoming_v0, uint32 guest_stack);
    void ResetRows(uint32 context);
    uint32 AddRow(uint32 context, uint32 index, const uint8 *text, SaveMenuRowCallback callback, uint32 guest_stack);
    uint32 InvokeRow(uint32 context, uint32 selected, uint32 event, uint32 incoming_v0, uint32 guest_stack);
    uint32 PopPage(uint32 context, uint32 incoming_v0, uint32 guest_stack);
    uint32 Navigate(uint32 context, uint32 selected, uint32 minimum, uint32 maximum, uint32 incoming_v0, uint32 guest_stack);
};

extern SaveMenuLayout save_menu_layout;

#endif
