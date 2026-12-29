#include <stdio.h>

#include "save_session.h"
#include "save_slots.h"
#include "game_functions.h"

SaveSession save_session;
SaveMenuLayout save_menu_layout;

void SaveMenuLayout::Initialize()
{
    attached = false;
    count = 0;
    auxiliary = 0;
    position = 0;
    scale = 0;
    page_idx = 0;
    for (uint32 index = 0; index < 8; ++index)
    {
        rows[index] = 0;
        pages[index].callback = 0;
        pages[index].sel = 0;
        pages[index].argument = 0;
        pages[index].exit_callback = 0;
    }
}

void SaveSession::Initialize()
{
    sel_slot = 0;
    elapsed = 0;
    result = 0;
    overwrite_slot = 0;
    mode = 0;
    active = 0;
    label_val = 0;
}

void SaveSession::Reset()
{
    sel_slot = 0xffffffff;
    elapsed = 0;
    result = 0;
    mode = 0;
}

uint32 SaveSession::MenuActive() const
{
    FUNCTION_MARKER(0x800689ac, "SLUS_008.06");
    return active;
}

uint32 SaveSession::CloseMenu()
{
    active = 0;
    return 0;
}

uint32 SaveSession::Elapsed() const
{
    FUNCTION_MARKER(0x80068bb8, "SLUS_008.06");
    return elapsed;
}

void SaveSession::SetElapsed(uint32 value)
{
    FUNCTION_MARKER(0x80068bc4, "SLUS_008.06");
    elapsed = value;
}

uint32 SaveSession::Selected() const
{
    FUNCTION_MARKER(0x80068bcc, "SLUS_008.06");
    return sel_slot;
}

void SaveSession::SetSelected(uint32 value)
{
    FUNCTION_MARKER(0x80068bd8, "SLUS_008.06");
    sel_slot = value;
}

void SaveSession::SetLabelValue(uint32 value)
{
    FUNCTION_MARKER(0x80068be0, "SLUS_008.06");
    label_val = value;
}

void SaveSession::FormatSlotLabel(SaveSlotLabel &label, const SavePayload *payload)
{
    FUNCTION_MARKER(0x8006b77c, "SLUS_008.06");
    if (payload == 0 || payload->magic != 0xabacabcd)
    {
        label.text[0] = 0;
        SetLabelValue(0xffffffff);
        return;
    }
    uint32 token = (uint32)(sint32)LevelSaveLabelToken(payload->level);
    if (token == 0)
        token = 0x1d;
    const char *title = (const char *)GameTextCatalog::Lookup(token);
    snprintf(label.text, sizeof(label.text), "%s-%ld", title, (long)(sint32)payload->remote_count);
    SetLabelValue(payload->elapsed);
}

uint32 SaveMenuLayout::ReserveStorage()
{
    FUNCTION_MARKER(0x8002e15c, "SLUS_008.06");
    uint32 context_bytes = SaveMenuLayout::ReservationSize();
    game_progress.mempack.Push();
    uint32 context = game_progress.mempack.Allocate(context_bytes);
    if (context != 0)
    {
        game_progress.save_menu_reset_word = 0;
        Attach();
        save_session.active = 0;
        save_session.Reset();
        return context;
    }
    uint32 result = game_progress.mempack.Pop();
    game_progress.save_menu_reset_word = 0;
    attached = false;
    return result;
}

uint32 SaveMenuLayout::ReservationSize()
{
    FUNCTION_MARKER(0x800697d0, "SLUS_008.06");
    return 0xb8;
}

uint32 SaveMenuLayout::Attach()
{
    FUNCTION_MARKER(0x800697d8, "SLUS_008.06");
    attached = true;
    page_idx = 0xffffffff;
    return 0xffffffff;
}

uint32 GameProgress::ResetTitleProgress()
{
    FUNCTION_MARKER(0x8006b83c, "SLUS_008.06");
    uint32 game = save_menu_layout.Game();
    this->lives = 5;
    this->seen_sequences = 0;
    this->health_cur = (uint16)(4);
    this->health_maximum = (uint16)(4);
    this->paw_coins = 0;
    this->bonus_coins = 0;
    this->remote_count = 0;
    this->fifty_reward_claimed = 0;
    this->level_completion_flags = 0;
    for (uint32 index = 0; index < 4; ++index)
    {
        this->named_flags[index] = 0;
    }
    this->ResetLevelItemMasks();
    this->ResetLevelMarks();
    return game + 0x67f8;
}

uint32 SaveMenuLayout::Game()
{
    FUNCTION_MARKER(0x800697f0, "SLUS_008.06");
    return attached ? LevelBindings::root : 0;
}

uint32 SaveMenuLayout::PageArgument()
{
    FUNCTION_MARKER(0x80069804, "SLUS_008.06");
    sint32 index = (sint32)page_idx;
    if (!attached || index < 0 || index >= 8)
        return 0;
    return pages[index].argument;
}

uint32 SaveMenuLayout::IsRoot()
{
    FUNCTION_MARKER(0x8006983c, "SLUS_008.06");
    return page_idx == 0 ? 1 : 0;
}

void SaveMenuLayout::InsertPage(SaveMenuPageCallback callback, uint32 data, uint32 argument, SaveMenuExitCallback exit_callback)
{
    FUNCTION_MARKER(0x80069848, "SLUS_008.06");
    sint32 index = (sint32)page_idx;
    if (!attached || callback == 0)
        return;
    if (index < 0 || index >= 8)
        return;
    pages[index].callback = callback;
    pages[index].sel = data;
    pages[index].argument = argument;
    pages[index].exit_callback = exit_callback;
}

void SaveMenuLayout::StartPages(SaveMenuPageCallback callback, uint32 data, uint32 argument)
{
    FUNCTION_MARKER(0x80069894, "SLUS_008.06");
    if (attached && callback != 0)
    {
        page_idx = 0;
        InsertPage(callback, data, argument, 0);
    }
}

uint32 SaveMenuLayout::PushPage(SaveMenuPageCallback callback, uint32 data, SaveMenuExitCallback on_exit, uint32 rejected_result)
{
    FUNCTION_MARKER(0x800698c4, "SLUS_008.06");
    uint32 index = page_idx;
    if (!attached || callback == 0 || (sint32)index < 0)
        return rejected_result;
    uint32 next = index + 1;
    uint32 offset = index << 4;
    if ((sint32)next >= 8)
        return offset;
    uint32 prev_argument = pages[index].argument;
    page_idx = next;
    InsertPage(callback, data, prev_argument, on_exit);
    return 0;
}

uint32 SaveMenuLayout::PopPage(uint32 detached_result)
{
    FUNCTION_MARKER(0x80069918, "SLUS_008.06");
    uint32 index = page_idx;
    if (!attached)
        return detached_result;
    if ((sint32)index <= 0)
        return 1;
    uint32 offset = index << 4;
    if ((sint32)index >= 8)
        return offset;
    SaveMenuExitCallback callback = pages[index].exit_callback;
    if (callback != 0)
        (void)(this->*callback)();
    uint32 result = page_idx - 1;
    page_idx = result;
    return result;
}

uint32 SaveMenuLayout::SetScale(uint32 value)
{
    FUNCTION_MARKER(0x80069984, "SLUS_008.06");
    uint32 sel = 0x800;
    if ((sint32)value >= 0x800)
        sel = (sint32)value <= 0x1000 ? value : 0x1000;
    uint32 previous = scale;
    scale = sel;
    return previous;
}

void SaveMenuLayout::ResetRows()
{
    FUNCTION_MARKER(0x80069a1c, "SLUS_008.06");
    if (!attached)
        return;
    for (uint32 index = 0; index < 8; ++index)
    {
        rows[7 - index] = 0;
    }
    count = 0;
    auxiliary = 0;
    position = 0;
}

uint32 SaveMenuLayout::AddRow(uint32 index, const uint8 *text, SaveMenuRowCallback value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069a4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 current = page_idx;
    uint32 result = (current << 4) + 8;
    if (!attached)
        return result;
    result = (sint32)index < 8 ? 1 : 0;
    if ((sint32)index < 0 || result == 0)
        return result;
    if (text != 0)
    {
        uint32 sel = pages[current].sel;
        uint32 scale = this->scale;
        uint32 position = this->position;
        uint32 advance = DrawMenuRowText(position, text, index == sel ? 1 : 0, scale, frame);
        position = this->position;
        this->position = position + advance;
    }
    rows[index] = value;
    uint32 count = this->count;
    result = index + 1;
    if ((sint32)index >= (sint32)count)
        this->count = result;
    return result;
}

uint32 SaveMenuLayout::InvokeRow(uint32 sel, uint32 event, uint32 detached_result, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069b00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (!attached)
        return detached_result;
    if ((sint32)sel < 0)
        return 1;
    uint32 offset = sel << 2;
    if ((sint32)sel >= 8)
        return offset;
    SaveMenuRowCallback callback = rows[sel];
    if (callback == 0)
        return 0;
    return (this->*callback)(sel, event, frame);
}

uint32 SaveMenuLayout::DrawPage(uint32 detached_result, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069b48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 index = (sint32)page_idx;
    if (!attached)
        return detached_result;
    if (index < 0)
        return 1;
    if (index >= 8)
        return 0;
    SaveMenuPage &entry = pages[index];
    ResetRows();
    game_text_state.QueueFormattedText((const uint8 *)"$", LargeText, TextArguments(), 0);
    game_progress.DrawSaveMenuBackdrop();
    uint32 sel = entry.sel;
    SaveMenuPageCallback callback = entry.callback;
    return (this->*callback)(sel, 0, frame);
}

uint32 SaveMenuLayout::Navigate(uint32 sel, uint32 minimum, uint32 maximum, uint32 detached_result, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069bc8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 index = page_idx;
    if (!attached)
        return detached_result;
    if ((sint32)index < 0)
        return 1;
    uint32 offset = index << 4;
    if ((sint32)index >= 8)
        return offset;
    SaveMenuPage &entry = pages[index];
    uint32 action = ReadAction();
    entry.sel = sel;
    if ((sint32)sel >= (sint32)minimum && (sint32)maximum >= (sint32)sel)
        InvokeRow(sel, action, 3, frame);
    if (action == MenuUp)
    {
        if (sel == minimum)
            entry.sel = maximum - 1;
        else if ((sint32)minimum < (sint32)sel && (sint32)maximum >= (sint32)sel)
        {
            uint32 current = entry.sel;
            entry.sel = current - 1;
        }
    }
    else if (action == MenuDown)
    {
        if (sel == maximum - 1)
            entry.sel = minimum;
        else if ((sint32)sel >= (sint32)minimum && (sint32)(sel + 1) < (sint32)maximum)
        {
            uint32 current = entry.sel;
            entry.sel = current + 1;
        }
    }
    else
    {
        if (action < MenuLeft)
            return 2;
        if (action != MenuBack)
            return 6;
        uint32 root = IsRoot();
        if (root != 0)
            return root;
        uint32 result = PlayMenuSound(2, 0);
        return PopPage(result);
    }
    uint32 current = entry.sel;
    if (sel != current)
        return PlayMenuSound(1, 0);
    return current;
}

uint32 SaveMenuLayout::ReadAction()
{
    FUNCTION_MARKER(0x8006acd4, "SLUS_008.06");
    if ((game_progress.raw_controls[0].held & 0xc00) != 0)
        return MenuIdle;
    uint32 pressed = game_progress.raw_controls[0].pressed;
    if ((pressed & 1) != 0)
        return MenuUp;
    if ((pressed & 2) != 0)
        return MenuDown;
    if ((pressed & 4) != 0)
        return MenuLeft;
    if ((pressed & 8) != 0)
        return MenuRight;
    if ((pressed & 0x10) != 0)
        return MenuBack;
    if ((pressed & 0x80) != 0)
        return MenuConfirm;
    return MenuIdle;
}

sint32 SaveSession::SaveSelected()
{
    SaveRecord rec;
    rec.payload.Capture();
    rec.present = 1;
    rec.checksum = (uint16)rec.Checksum();
    uint32 sel = sel_slot;
    SaveSlots slots;
    return slots.Write(sel, rec);
}

sint32 SaveSession::LoadSelected(uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x100;
    SaveRecord rec;
    uint32 sel = sel_slot;
    SaveSlots slots;
    sint32 status = slots.Read(sel, rec);
    if (status != 1)
        return status;
    return rec.payload.Restore(0, frame) != 0 ? 1 : -2;
}

sint32 SaveSession::Autosave()
{
    if (game_progress.replay_active != 0 || sel_slot == 0xffffffff)
        return 0;
    sint32 status = SaveSelected();
    result = (uint32)status;
    return status;
}
