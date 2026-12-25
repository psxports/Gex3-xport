#include "save_session.h"
#include "game_functions.h"

SaveSession save_session;
SaveMenuLayout save_menu_layout;

void SaveMenuLayout::Initialize()
{
    game = 0;
    count = 0;
    auxiliary = 0;
    position = 0;
    scale = 0;
    page_index = 0;
    for (uint32 index = 0; index < 8; ++index)
    {
        rows[index] = 0;
        pages[index].callback = 0;
        pages[index].selected = 0;
        pages[index].argument = 0;
        pages[index].exit_callback = 0;
    }
}

void SaveSession::Initialize()
{
    selected_slot = 0;
    elapsed = 0;
    result = 0;
    overwrite_slot = 0;
    mode = 0;
    active = 0;
    label_value = 0;
    game = 0;
}

void SaveSession::Reset()
{
    selected_slot = 0xffffffff;
    elapsed = 0;
    result = 0;
    mode = 0;
}

uint32 SaveSession::Elapsed() const
{
    FUNCTION_MARKER(0x80068bb8, "SLUS_008.06");
    return elapsed;
}

uint32 SaveSession::Selected() const
{
    FUNCTION_MARKER(0x80068bcc, "SLUS_008.06");
    return selected_slot;
}

void SaveSession::SetElapsed(uint32 value)
{
    FUNCTION_MARKER(0x80068bc4, "SLUS_008.06");
    elapsed = value;
}

void SaveSession::SetSelected(uint32 value)
{
    FUNCTION_MARKER(0x80068bd8, "SLUS_008.06");
    selected_slot = value;
}

void SaveSession::SetLabelValue(uint32 value)
{
    FUNCTION_MARKER(0x80068be0, "SLUS_008.06");
    label_value = value;
}

uint32 SaveSession::CloseMenu()
{
    active = 0;
    return 0;
}

uint32 SaveSession::MenuActive() const
{
    FUNCTION_MARKER(0x800689ac, "SLUS_008.06");
    return active;
}

uint32 SaveSession::Game() const
{
    FUNCTION_MARKER(0x80068bac, "SLUS_008.06");
    return game;
}

uint32 SaveSession::PayloadGame() const
{
    FUNCTION_MARKER(0x8006a5e0, "SLUS_008.06");
    return Game();
}

uint32 SaveMenuLayout::Game(uint32 context)
{
    FUNCTION_MARKER(0x800697f0, "SLUS_008.06");
    return context == 0 ? 0 : game;
}

uint32 SaveMenuLayout::SetScale(uint32 value)
{
    FUNCTION_MARKER(0x80069984, "SLUS_008.06");
    uint32 selected = 0x800;
    if ((sint32)value >= 0x800)
        selected = (sint32)value <= 0x1000 ? value : 0x1000;
    uint32 previous = scale;
    scale = selected;
    return previous;
}

uint32 SaveMenuLayout::IsRoot()
{
    FUNCTION_MARKER(0x8006983c, "SLUS_008.06");
    return page_index == 0 ? 1 : 0;
}

uint32 SaveMenuLayout::PageArgument(uint32 context)
{
    FUNCTION_MARKER(0x80069804, "SLUS_008.06");
    sint32 index = (sint32)page_index;
    if (context == 0 || index < 0 || index >= 8)
        return 0;
    return pages[index].argument;
}

void SaveMenuLayout::InsertPage(uint32 context, SaveMenuPageCallback callback, uint32 data, uint32 argument, SaveMenuExitCallback exit_callback)
{
    FUNCTION_MARKER(0x80069848, "SLUS_008.06");
    sint32 index = (sint32)page_index;
    if (context == 0 || callback == 0)
        return;
    if (index < 0 || index >= 8)
        return;
    pages[index].callback = callback;
    pages[index].selected = data;
    pages[index].argument = argument;
    pages[index].exit_callback = exit_callback;
}

void SaveMenuLayout::StartPages(uint32 context, SaveMenuPageCallback callback, uint32 data, uint32 argument, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069894, "SLUS_008.06");
    (void)guest_stack;
    if (context != 0 && callback != 0)
    {
        page_index = 0;
        InsertPage(context, callback, data, argument, 0);
    }
}

void SaveMenuLayout::ResetRows(uint32 context)
{
    FUNCTION_MARKER(0x80069a1c, "SLUS_008.06");
    if (context == 0)
        return;
    for (uint32 index = 0; index < 8; ++index)
    {
        rows[7 - index] = 0;
    }
    count = 0;
    auxiliary = 0;
    position = 0;
}

uint32 SaveMenuLayout::PushPage(uint32 context, SaveMenuPageCallback callback, uint32 data, SaveMenuExitCallback argument, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800698c4, "SLUS_008.06");
    (void)guest_stack;
    uint32 index = page_index;
    if (context == 0 || callback == 0 || (sint32)index < 0)
        return incoming_v0;
    uint32 next = index + 1;
    uint32 offset = index << 4;
    if ((sint32)next >= 8)
        return offset;
    uint32 previous_argument = pages[index].argument;
    page_index = next;
    InsertPage(context, callback, data, previous_argument, argument);
    return 0;
}

uint32 SaveMenuLayout::AddRow(uint32 context, uint32 index, const uint8 *text, SaveMenuRowCallback value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069a4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 current = page_index;
    uint32 result = (current << 4) + 8;
    if (context == 0)
        return result;
    result = (sint32)index < 8 ? 1 : 0;
    if ((sint32)index < 0 || result == 0)
        return result;
    if (text != 0)
    {
        uint32 selected = pages[current].selected;
        uint32 scale = this->scale;
        uint32 position = this->position;
        uint32 advance = G3Function8006AB04(context, position, text, index == selected ? 1 : 0, scale, frame);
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

uint32 SaveMenuLayout::InvokeRow(uint32 context, uint32 selected, uint32 event, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069b00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (context == 0)
        return incoming_v0;
    if ((sint32)selected < 0)
        return 1;
    uint32 offset = selected << 2;
    if ((sint32)selected >= 8)
        return offset;
    SaveMenuRowCallback callback = rows[selected];
    if (callback == 0)
        return 0;
    return callback(context, selected, event, frame);
}

uint32 SaveMenuLayout::PopPage(uint32 context, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069918, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = page_index;
    if (context == 0)
        return incoming_v0;
    if ((sint32)index <= 0)
        return 1;
    uint32 offset = index << 4;
    if ((sint32)index >= 8)
        return offset;
    SaveMenuExitCallback callback = pages[index].exit_callback;
    if (callback != 0)
        (void)callback(context, frame);
    uint32 result = page_index - 1;
    page_index = result;
    return result;
}

uint32 SaveMenuLayout::Navigate(uint32 context, uint32 selected, uint32 minimum, uint32 maximum, uint32 incoming_v0, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069bc8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 index = page_index;
    if (context == 0)
        return incoming_v0;
    if ((sint32)index < 0)
        return 1;
    uint32 offset = index << 4;
    if ((sint32)index >= 8)
        return offset;
    SaveMenuPage &entry = pages[index];
    uint32 action = G3Function8006ACD4(context);
    entry.selected = selected;
    if ((sint32)selected >= (sint32)minimum && (sint32)maximum >= (sint32)selected)
        InvokeRow(context, selected, action, 3, frame);
    if (action == 2)
    {
        if (selected == minimum)
            entry.selected = maximum - 1;
        else if ((sint32)minimum < (sint32)selected && (sint32)maximum >= (sint32)selected)
        {
            uint32 current = entry.selected;
            entry.selected = current - 1;
        }
    }
    else if (action == 3)
    {
        if (selected == maximum - 1)
            entry.selected = minimum;
        else if ((sint32)selected >= (sint32)minimum && (sint32)(selected + 1) < (sint32)maximum)
        {
            uint32 current = entry.selected;
            entry.selected = current + 1;
        }
    }
    else
    {
        if (action < 4)
            return 2;
        if (action != 6)
            return 6;
        uint32 root = IsRoot();
        if (root != 0)
            return root;
        uint32 result = G3Function8006A654(2, 0);
        return PopPage(context, result, frame);
    }
    uint32 current = entry.selected;
    if (selected != current)
        return G3Function8006A654(1, 0);
    return current;
}
