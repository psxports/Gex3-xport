#include <stdlib.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "save_slots.h"


sint32 G3NativeAutosaveGame(uint32 game, uint32 guest_stack)
{
    if (game_progress.replay_active != 0 || save_session.selected_slot == 0xffffffff)
        return 0;
    sint32 result = G3NativeSaveGame(guest_stack);
    save_session.result = (uint32)result;
    return result;
}







uint32 G3NativeSaveSlotsPage(uint32 context, uint32 selected, uint32 third_glyph, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x120;
    uint32 mode = save_session.mode;
    SaveSlots slots;
    sint32 status = slots.Load();
    if (status < 0)
    {
        save_session.result = (uint32)status;
        return G3NativeSaveResultPage(context, G3Function800699AC, third_glyph, frame);
    }
    uint32 title_token = mode == 1 ? 0x28 : 0x30;
    G3Function8006AAD4(context, G3NativeText(title_token), G3OriginalTextAddress(title_token), third_glyph, frame);
    uint32 result = 0;
    for (uint32 slot = 0; slot < SAVE_SLOT_COUNT; ++slot)
    {
        sint32 valid = slots.Validate(slot);
        char *label = 0;
        const uint8 *text;
        if (valid == 1)
        {
            label = G3Function8006B77C(&slots.Record(slot)->payload);
            text = (const uint8 *)label;
        }
        else
        {
            text = G3NativeText(valid == 0 ? 11 : 12);
        }
        SaveMenuRowCallback callback = mode == 1 ? (valid == 0 ? G3Function80068EC0 : G3Function80068E2C) : valid == 1 ? G3Function80068F1C : 0;
        result = save_menu_layout.AddRow(context, slot, text, callback, frame);
        free(label);
    }
    result = save_menu_layout.AddRow(context, SAVE_SLOT_COUNT, G3NativeText(8), G3Function800699AC, frame);
    if ((sint32)selected < 0 || selected > SAVE_SLOT_COUNT)
        selected = 0;
    return save_menu_layout.Navigate(context, selected, 0, SAVE_SLOT_COUNT + 1, result, frame);
}

static uint32 G3NativeChooseSaveSlot(uint32 context, uint32 selected, uint32 event, uint32 guest_stack, sint32 load)
{
    if (event != 7 || selected >= SAVE_SLOT_COUNT)
        return 7;
    uint32 frame = guest_stack - 0x20;
    G3Function8006A654(3, 0);
    uint32 previous_slot = save_session.selected_slot;
    uint32 previous_elapsed = save_session.elapsed;
    save_session.selected_slot = selected;
    if (!load)
        save_session.elapsed = 0;
    sint32 result = load ? G3NativeLoadGame(frame) : G3NativeSaveGame(frame);
    save_session.selected_slot = selected;
    save_session.result = (uint32)result;
    if (result == 1)
        return G3Function80068BE8(context, frame);
    save_session.selected_slot = previous_slot;
    save_session.elapsed = previous_elapsed;
    return save_menu_layout.PushPage(context, G3Function8006954C, 0, G3Function80068E98, (uint32)result, frame);
}

uint32 G3Function80068EC0(uint32 context, uint32 selected, uint32 event, uint32 guest_stack)
{
    return G3NativeChooseSaveSlot(context, selected, event, guest_stack, 0);
}

uint32 G3Function80068F1C(uint32 context, uint32 selected, uint32 event, uint32 guest_stack)
{
    return G3NativeChooseSaveSlot(context, selected, event, guest_stack, 1);
}


uint32 G3Function80068D90(uint32 context, uint32 selected, uint32 incoming_third_glyph, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068d90, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3Function8006AAD4(context, G3NativeText(9), G3OriginalTextAddress(9), incoming_third_glyph, frame);
    save_menu_layout.AddRow(context, 0, G3NativeText(10), G3Function80068D38, frame);
    uint32 result = save_menu_layout.AddRow(context, 1, G3NativeText(8), G3Function800699AC, frame);
    if ((sint32)selected < 0)
        selected = 1;
    return save_menu_layout.Navigate(context, selected, 0, 2, result, frame);
}


uint32 G3Function80068E2C(uint32 context, uint32 selected, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068e2c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (event != 7)
        return 7;
    uint32 result = G3Function8006A654(3, 0);
    save_session.overwrite_slot = selected;
    return save_menu_layout.PushPage(context, G3Function80068D90, 0xffffffff, 0, result, frame);
}

uint32 G3Function80068D38(uint32 context, uint32 selected, uint32 event, uint32 guest_stack)
{
    if (event != 7)
        return 7;
    uint32 frame = guest_stack - 0x18;
    uint32 slot = save_session.overwrite_slot;
    save_menu_layout.PopPage(context, 0, frame);
    return G3NativeChooseSaveSlot(context, slot, event, frame, 0);
}
