#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 VaultState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, LevelEventState &shared, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_68");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 resource = event_slot->state.render.resource;
    uint32 data = level_res.Resource(resource)->custom_data;
    if (!data)
        return 1;
    if (message == 1)
    {
        event_slot->state.behavior.vault.Initialize(VaultSettings::FromLevel(data));
        return 1;
    }
    if (message == 2)
    {
        event_slot->state.behavior.vault.Update(event_slot, VaultSettings::FromLevel(data), shared.vault_buttons, frame);
        return 1;
    }
    return 0;
}

void VaultState::Initialize(const VaultSettings &settings)
{
    FUNCTION_MARKER(0x0000007c, "G3L_68");
    blink = 1;
    ready = 0;
    stopped = 0;
    count = 0;
    sel = 0;
    elapsed = 0;
    delay = 60;
    memcpy(symbols, settings.initial, sizeof(symbols));
}

void VaultState::Collect(ObjectSlot *event_slot, const VaultSettings &settings)
{
    FUNCTION_MARKER(0x000000cc, "G3L_68");
    sint32 attachments = (sint32)ObjectSlot::Checked(event_slot).AttachmentCount();
    if (attachments != settings.digits + 1)
        stopped = 1;
    for (sint32 index = 0; index < attachments; ++index)
    {
        ObjectSlot *linked = event_slot->FindAttachedObject(index);
        if (linked != 0 && linked != event_slot)
        {
            if ((uint32)count >= 6)
                abort();
            disps[count] = linked;
            symbols[count] = settings.initial[count];
            linked->state.render.flags |= 0x80;
            ++count;
        }
    }
    if (count == settings.digits)
        ready = 1;
    else
        stopped = 1;
}

void VaultState::Update(ObjectSlot *event_slot, const VaultSettings &settings, uint32 &last_buttons, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000001d4, "G3L_68");
    uint32 frame = guest_stack - 0x28;
    if (stopped)
        return;
    if (!ready)
    {
        Collect(event_slot, settings);
        return;
    }
    if ((sint32)delay > 0)
        --delay;
    else
    {
        if ((sint16)elapsed < settings.blink_period)
        {
            ++elapsed;
            if ((sint16)elapsed == settings.blink_period)
            {
                elapsed = 0;
                blink ^= 1;
            }
        }
        uint32 result = Input(settings, last_buttons);
        if ((sint32)result >= 0)
        {
            code_sequence_recognizer.Activate(result, frame);
            audio_state.PlayEffect(0x802, 0x74, 0x40, 0x64);
        }
        if ((sint32)result >= 0 || result == 0xfffffffe)
        {
            uint32 scripts = game_progress.level_bindings.Level().entry_scripts[1];
            ObjectSlot *player = game_progress.level_bindings.player;
            script_suspension.RunObjectScript(player, scripts + 4, frame);
        }
    }
    Display();
}

void VaultState::Display() const
{
    FUNCTION_MARKER(0x00000314, "G3L_68");
    if (count > 6)
        abort();
    for (sint32 index = 0; index < count; ++index)
    {
        ObjectRenderState &digit = ObjectSlot::Checked(disps[index]).state.render;
        digit.tex_time = (sint8)symbols[index];
        digit.flags |= 0x200000;
    }
    if (blink)
    {
        if (sel >= 6)
            abort();
        ObjectSlot::Checked(disps[sel]).state.render.flags &= 0xffdfffff;
    }
}

uint32 VaultState::Check(const VaultSettings &settings)
{
    FUNCTION_MARKER(0x000003b0, "G3L_68");
    for (sint32 index = 0; index < settings.combinations; ++index)
    {
        const VaultCombination &code = settings.Combination(index);
        uint32 symbol = 0;
        while (symbol < 8)
        {
            if ((uint32)(sint8)symbols[symbol] != code.symbols[symbol])
                break;
            ++symbol;
        }
        if (symbol == 8)
        {
            audio_state.PlayDefaultEffect(0x827, 0);
            stopped = 1;
            return settings.Combination(index).action;
        }
    }
    audio_state.PlayDefaultEffect(0x800, 0);
    return 0xffffffff;
}

uint32 VaultState::Input(const VaultSettings &settings, uint32 &last_buttons)
{
    FUNCTION_MARKER(0x00000484, "G3L_68");
    uint32 current = game_progress.raw_controls[0].held;
    uint32 previous = last_buttons;
    last_buttons = current;
    uint32 pressed = current & ~previous;
    if (pressed & 0x80)
        return Check(settings);
    if (pressed & 0x10)
    {
        audio_state.PlayDefaultEffect(0x800, 0);
        stopped = 1;
        return 0xfffffffe;
    }
    if (pressed & 8)
    {
        audio_state.PlayDefaultEffect(0x829, 0);
        ++sel;
        if ((sint8)sel >= count)
            sel = 0;
        return 0xffffffff;
    }
    if (pressed & 4)
    {
        audio_state.PlayDefaultEffect(0x829, 0);
        --sel;
        if ((sint8)sel < 0)
            sel = (uint8)(sel + (uint8)count);
        return 0xffffffff;
    }
    if (pressed & 1)
    {
        audio_state.PlayDefaultEffect(0x802, 0);
        if (sel >= 6)
            abort();
        ++symbols[sel];
        if ((sint8)symbols[sel] >= settings.symbol_count)
            symbols[sel] = 0;
        return 0xffffffff;
    }
    if (pressed & 2)
    {
        audio_state.PlayDefaultEffect(0x802, 0);
        if (sel >= 6)
            abort();
        --symbols[sel];
        if ((sint8)symbols[sel] < 0)
            symbols[sel] = (uint8)(symbols[sel] + (uint8)settings.symbol_count);
    }
    return 0xffffffff;
}
