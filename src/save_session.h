#ifndef SAVE_SESSION_H
#define SAVE_SESSION_H

#include "xport.h"

enum MenuAction
{
    MenuIdle = 1,
    MenuUp = 2,
    MenuDown = 3,
    MenuLeft = 4,
    MenuRight = 5,
    MenuBack = 6,
    MenuConfirm = 7
};

enum SaveMenuConstants
{
    SaveMenuHeadingY = 160,
    SaveMenuHeadingStep = 16,
    SaveMenuRowSpacing = 32,
    SaveMenuRowOrigin = 16,
    SaveMenuVolumeSteps = 11,
    SaveMenuFirstVolumeRow = 1,
    SaveMenuTitleArgument = 0,
    SaveMenuPauseArgument = 12
};

struct SavePayload;

struct SaveSlotLabel
{
    // longest title, separator, signed decimal value and terminator
    char text[12 + 1 + 11 + 1];
};

class SaveSession
{
public:
    uint32 sel_slot;
    uint32 elapsed;
    uint32 result;
    uint32 overwrite_slot;
    uint32 mode;
    uint32 active;
    uint32 label_val;

    sint32 SaveSelected();
    sint32 LoadSelected(uint32 guest_stack);
    sint32 Autosave();
    void Initialize();
    void Reset();
    uint32 MenuActive() const;
    uint32 CloseMenu();
    uint32 Elapsed() const;
    void SetElapsed(uint32 value);
    uint32 Selected() const;
    void SetSelected(uint32 value);
    void SetLabelValue(uint32 value);
    void FormatSlotLabel(SaveSlotLabel &label, const SavePayload *payload);
};

extern SaveSession save_session;

struct TextFormatOperands;

class SaveMenuLayout
{
    typedef uint32 (SaveMenuLayout::*SaveMenuRowCallback)(uint32 sel, uint32 event, uint32 guest_stack);
    typedef uint32 (SaveMenuLayout::*SaveMenuPageCallback)(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    typedef uint32 (SaveMenuLayout::*SaveMenuExitCallback)();

    struct SaveMenuPage
    {
        SaveMenuPageCallback callback;
        uint32 sel;
        uint32 argument;
        SaveMenuExitCallback exit_callback;
    };

public:
    uint32 ReserveStorage();

private:
    static uint32 FinishSlotSelection(uint32 guest_stack);
    uint32 ConfirmCaveEntry(uint32 argument, uint32 event, uint32 guest_stack);
    uint32 DrawCaveEntryPrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 RequestCaveEntry(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 ConfirmOverwrite(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawOverwritePrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 RequestOverwrite(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 CloseSlotMenu();
    uint32 CreateGameInSlot(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 LoadGameFromSlot(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 PlayMenuSoundOnConfirm(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawSlotSelection(uint32 sel, uint32 fmt_arg2, uint32 guest_stack);
    uint32 OpenSlotSelection(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawSaveResult(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 SaveFromPauseMenu(uint32 sel, uint32 event, uint32 guest_stack);

public:
    static uint32 ReservationSize();

private:
public:
    uint32 Attach();

private:
public:
    uint32 Game();

private:
public:
    uint32 PageArgument();

private:
public:
    uint32 IsRoot();

private:
public:
    void InsertPage(SaveMenuPageCallback callback, uint32 data, uint32 argument, SaveMenuExitCallback exit_callback);

private:
public:
    void StartPages(SaveMenuPageCallback callback, uint32 data, uint32 argument);

private:
public:
    uint32 PushPage(SaveMenuPageCallback callback, uint32 data, SaveMenuExitCallback on_exit, uint32 rejected_result);

private:
public:
    uint32 PopPage(uint32 detached_result);

private:
public:
    uint32 SetScale(uint32 value);

private:
    uint32 CancelMenuPage(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 AcceptMenuPage(uint32 sel, uint32 event, uint32 guest_stack);

public:
    void ResetRows();

private:
public:
    uint32 AddRow(uint32 index, const uint8 *text, SaveMenuRowCallback callback, uint32 guest_stack);

private:
public:
    uint32 InvokeRow(uint32 sel, uint32 event, uint32 detached_result, uint32 guest_stack);

private:
public:
    uint32 DrawPage(uint32 detached_result, uint32 guest_stack);

private:
public:
    uint32 Navigate(uint32 sel, uint32 minimum, uint32 maximum, uint32 detached_result, uint32 guest_stack);

private:
    uint32 HandleLevelStatsInput(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawLevelStatsPage(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 OpenLevelStats(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawExitToFlyPrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 RequestExitToFly(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawExitToCavePrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);

    uint32 RequestExitToCave(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawResultMessage(SaveMenuRowCallback callback, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 AddVolumeRow(uint32 index, const uint8 *title, uint32 guest_stack);
    uint32 ChooseSlot(uint32 sel, uint32 event, uint32 guest_stack, bool load);
    uint32 DrawOptionsPage(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 OpenOptions(uint32 sel, uint32 event, uint32 guest_stack);
    uint32 DrawDemoPage(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 OpenDemoPage(uint32 argument, uint32 event, uint32 guest_stack);
    uint32 DrawTitlePage(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 DrawPausePage(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack);

public:
    uint32 StartTitle();

private:
public:
    void StartPause();

private:
    static uint32 WaitForMenuSound(uint32 *fmt_arg2);
    static uint32 PlayMenuSound(uint32 event, uint32 *fmt_arg2);
    static void FinishMenuHeading(void);
    static uint32 QueueHeadingLine(uint32 y, const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2, TextFormatOperands *operands);
    static uint32 QueueWrappedRow(uint32 y, char *text, uint32 text_address, uint32 sel, uint32 size, uint32 guest_stack);

    bool attached;
    static uint32 DrawMenuHeadingLines(const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2);

public:
    uint32 count;
    uint32 auxiliary;
    uint32 position;
    uint32 scale;
    SaveMenuRowCallback rows[8];
    uint32 page_idx;
    SaveMenuPage pages[8];

    void Initialize();

private:
    static uint32 DrawMenuHeading(const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2);

public:
private:
    uint32 DrawMenuRowText(uint32 row_pos, const uint8 *text, uint32 sel, uint32 requested_scale, uint32 guest_stack);

public:
private:
    uint32 ReadAction();

public:
private:
    static uint32 ExitsToFly();

public:
private:
    static uint32 HasSelectedSaveSlot();

public:
private:
    static uint32 IsMenuCameraTrackingEnabled();

public:
private:
    uint32 ToggleCameraTracking(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    static uint32 SupportsMenuVibration();

public:
private:
    static uint32 IsMenuVibrationEnabled();

public:
private:
    uint32 ToggleMenuVibration(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    static uint32 ReadMenuVolumeStep(uint32 index);

public:
private:
    uint32 AdjustMenuVolume(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    uint32 ResumeGame(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    uint32 LeavePausedLevel(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    uint32 StartGexDemo(uint32 sel, uint32 event, uint32 guest_stack);

public:
private:
    static uint32 ShowPauseLevelStats(uint32 restore);

public:
private:
    static uint32 CyclePauseLevelStats(uint32 event);

public:
private:
    static uint32 EnterGexCave(uint32 guest_stack);

public:
};

extern SaveMenuLayout save_menu_layout;

#endif
