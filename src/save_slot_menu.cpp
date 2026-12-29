#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "save_slots.h"

uint32 SaveMenuLayout::DrawResultMessage(SaveMenuRowCallback callback, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x80;
    sint32 result = (sint32)save_session.result;
    const char *message;
    if (result == 1)
        message = "Game saved";
    else if (result == 0)
        message = "No saved game";
    else if (result == -2)
        message = "Saved game is invalid";
    else
        message = save_session.mode == 2 ? "Load failed" : "Save failed";
    DrawMenuHeading((const uint8 *)message, frame + 0x10, incoming_fmt_arg2);
    uint32 value = this->AddRow(0, GameTextCatalog::Lookup(result == 1 ? 0x2c : 8), callback, frame);
    return this->Navigate(0, 0, 1, value, frame);
}

uint32 SaveMenuLayout::ChooseSlot(uint32 sel, uint32 event, uint32 guest_stack, bool load)
{
    if (event != MenuConfirm || sel >= SAVE_SLOT_COUNT)
        return 7;
    uint32 frame = guest_stack - 0x20;
    PlayMenuSound(3, 0);
    uint32 previous_slot = save_session.sel_slot;
    uint32 prev_elapsed = save_session.elapsed;
    save_session.sel_slot = sel;
    if (!load)
        save_session.elapsed = 0;
    sint32 result = load ? save_session.LoadSelected(frame) : save_session.SaveSelected();
    save_session.sel_slot = sel;
    save_session.result = (uint32)result;
    if (result == 1)
        return FinishSlotSelection(frame);
    save_session.sel_slot = previous_slot;
    save_session.elapsed = prev_elapsed;
    return this->PushPage(&SaveMenuLayout::DrawSaveResult, 0, &SaveMenuLayout::CloseSlotMenu, (uint32)result);
}

uint32 SaveMenuLayout::ConfirmOverwrite(uint32 sel, uint32 event, uint32 guest_stack)
{
    if (event != MenuConfirm)
        return 7;
    uint32 frame = guest_stack - 0x18;
    uint32 slot = save_session.overwrite_slot;
    this->PopPage(0);
    return ChooseSlot(slot, event, frame, false);
}

uint32 SaveMenuLayout::DrawOverwritePrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068d90, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    DrawMenuHeading(GameTextCatalog::Lookup(9), GameTextCatalog::OriginalAddress(9), incoming_fmt_arg2);
    this->AddRow(0, GameTextCatalog::Lookup(10), &SaveMenuLayout::ConfirmOverwrite, frame);
    uint32 result = this->AddRow(1, GameTextCatalog::Lookup(8), &SaveMenuLayout::CancelMenuPage, frame);
    if ((sint32)sel < 0)
        sel = 1;
    return this->Navigate(sel, 0, 2, result, frame);
}

uint32 SaveMenuLayout::RequestOverwrite(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068e2c, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    save_session.overwrite_slot = sel;
    return this->PushPage(&SaveMenuLayout::DrawOverwritePrompt, 0xffffffff, 0, result);
}

uint32 SaveMenuLayout::CloseSlotMenu()
{
    FUNCTION_MARKER(0x80068e98, "SLUS_008.06");
    return save_session.CloseMenu();
}

uint32 SaveMenuLayout::CreateGameInSlot(uint32 sel, uint32 event, uint32 guest_stack)
{
    return ChooseSlot(sel, event, guest_stack, false);
}

uint32 SaveMenuLayout::LoadGameFromSlot(uint32 sel, uint32 event, uint32 guest_stack)
{
    return ChooseSlot(sel, event, guest_stack, true);
}

uint32 SaveMenuLayout::DrawSlotSelection(uint32 sel, uint32 fmt_arg2, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x120;
    const bool new_game = save_session.mode == 1;
    SaveSlots slots;
    sint32 status = slots.Load();
    if (status < 0)
    {
        save_session.result = (uint32)status;
        return DrawResultMessage(&SaveMenuLayout::CancelMenuPage, fmt_arg2, frame);
    }
    uint32 title_token = new_game ? 0x28 : 0x30;
    DrawMenuHeading(GameTextCatalog::Lookup(title_token), GameTextCatalog::OriginalAddress(title_token), fmt_arg2);
    uint32 result = 0;
    for (uint32 slot = 0; slot < SAVE_SLOT_COUNT; ++slot)
    {
        sint32 valid = slots.Validate(slot);
        SaveSlotLabel label;
        const uint8 *text;
        if (valid == 1)
        {
            save_session.FormatSlotLabel(label, &slots.Record(slot)->payload);
            text = (const uint8 *)label.text;
        }
        else
        {
            text = GameTextCatalog::Lookup(valid == 0 ? 11 : 12);
        }
        SaveMenuRowCallback callback = 0;
        if (new_game)
            callback = valid == 0 ? &SaveMenuLayout::CreateGameInSlot : &SaveMenuLayout::RequestOverwrite;
        else if (valid == 1)
            callback = &SaveMenuLayout::LoadGameFromSlot;
        result = this->AddRow(slot, text, callback, frame);
    }
    result = this->AddRow(SAVE_SLOT_COUNT, GameTextCatalog::Lookup(8), &SaveMenuLayout::CancelMenuPage, frame);
    if ((sint32)sel < 0 || sel > SAVE_SLOT_COUNT)
        sel = 0;
    return this->Navigate(sel, 0, SAVE_SLOT_COUNT + 1, result, frame);
}

uint32 SaveMenuLayout::OpenSlotSelection(uint32 sel, uint32 event, uint32 guest_stack)
{
    if (event != MenuConfirm || sel > 1)
        return 7;
    PlayMenuSound(3, 0);
    save_session.mode = sel + 1;
    save_session.active = 1;
    save_session.result = 0;
    return this->PushPage(&SaveMenuLayout::DrawSlotSelection, 0, &SaveMenuLayout::CloseSlotMenu, 0);
}

uint32 SaveMenuLayout::DrawSaveResult(uint32, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    return DrawResultMessage(&SaveMenuLayout::AcceptMenuPage, incoming_fmt_arg2, guest_stack);
}

uint32 SaveMenuLayout::SaveFromPauseMenu(uint32 sel, uint32 event, uint32 guest_stack)
{
    if (event != MenuConfirm)
        return 7;
    PlayMenuSound(3, 0);
    save_session.mode = 1;
    sint32 result = save_session.SaveSelected();
    save_session.result = (uint32)result;
    save_session.active = 1;
    return this->PushPage(&SaveMenuLayout::DrawSaveResult, 0, &SaveMenuLayout::CloseSlotMenu, (uint32)result);
}
