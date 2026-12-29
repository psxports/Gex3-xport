#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"

uint32 SaveMenuLayout::FinishSlotSelection(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068be8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    save_session.CloseMenu();
    return EnterGexCave(frame);
}

uint32 SaveMenuLayout::ConfirmCaveEntry(uint32 argument, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068c1c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event != MenuConfirm)
        return 7;
    PlayMenuSound(3, 0);
    return FinishSlotSelection(frame);
}

uint32 SaveMenuLayout::DrawCaveEntryPrompt(uint32 sel, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068c54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    DrawMenuHeading(GameTextCatalog::Lookup(6), GameTextCatalog::OriginalAddress(6), incoming_fmt_arg2);
    this->AddRow(0, GameTextCatalog::Lookup(7), &SaveMenuLayout::ConfirmCaveEntry, frame);
    uint32 result = this->AddRow(1, GameTextCatalog::Lookup(8), &SaveMenuLayout::CancelMenuPage, frame);
    if ((sint32)sel < 0)
        sel = 1;
    return this->Navigate(sel, 0, 2, result, frame);
}

uint32 SaveMenuLayout::RequestCaveEntry(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068cf0, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawCaveEntryPrompt, 0xffffffff, 0, result);
}

uint32 SaveMenuLayout::PlayMenuSoundOnConfirm(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80068fd8, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    return PlayMenuSound(6, 0);
}

uint32 SaveMenuLayout::CancelMenuPage(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800699ac, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(2, 0);
    return this->PopPage(result);
}

uint32 SaveMenuLayout::AcceptMenuPage(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800699e4, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PopPage(result);
}

uint32 SaveMenuLayout::HandleLevelStatsInput(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069d40, "SLUS_008.06");
    if (event == MenuConfirm)
    {
        PlayMenuSound(2, 0);
        uint32 result = ShowPauseLevelStats(1);
        this->PopPage(result);
    }
    if (event == MenuBack)
        ShowPauseLevelStats(1);
    if (event - MenuLeft >= 2)
        return 0;
    uint32 result = CyclePauseLevelStats(event);
    if (result != 0)
        return PlayMenuSound(4, 0);
    return result;
}

uint32 SaveMenuLayout::DrawLevelStatsPage(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069dd4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->AddRow(0, 0, &SaveMenuLayout::HandleLevelStatsInput, frame);
    uint32 result = DrawMenuHeading(GameTextCatalog::Lookup(31), GameTextCatalog::OriginalAddress(31), 0x80069d40);
    return this->Navigate(sel, 0, 1, result, frame);
}

uint32 SaveMenuLayout::OpenLevelStats(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069e3c, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    ShowPauseLevelStats(0);
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawLevelStatsPage, 0, 0, result);
}

uint32 SaveMenuLayout::DrawExitToFlyPrompt(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069e8c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->AddRow(0, GameTextCatalog::Lookup(16), &SaveMenuLayout::LeavePausedLevel, frame);
    uint32 result = this->AddRow(1, GameTextCatalog::Lookup(33), &SaveMenuLayout::CancelMenuPage, frame);
    return this->Navigate(sel, 0, 2, result, frame);
}

uint32 SaveMenuLayout::RequestExitToFly(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069f0c, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawExitToFlyPrompt, 1, 0, result);
}

uint32 SaveMenuLayout::DrawExitToCavePrompt(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069f54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->AddRow(0, GameTextCatalog::Lookup(28), &SaveMenuLayout::LeavePausedLevel, frame);
    uint32 result = this->AddRow(1, GameTextCatalog::Lookup(33), &SaveMenuLayout::CancelMenuPage, frame);
    return this->Navigate(sel, 0, 2, result, frame);
}

uint32 SaveMenuLayout::RequestExitToCave(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80069fd4, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawExitToCavePrompt, 1, 0, result);
}

uint32 SaveMenuLayout::AddVolumeRow(uint32 index, const uint8 *title, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a01c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 volume = ReadMenuVolumeStep(index);
    size_t title_len = strlen((const char *)title);
    size_t capacity = title_len + 13;
    if (capacity < title_len)
        abort();
    char *label = (char *)malloc(capacity);
    if (label == 0)
        abort();
    snprintf(label, capacity, "%s %d", (const char *)title, (int)(sint32)volume);
    uint32 result = this->AddRow(index, (const uint8 *)label, &SaveMenuLayout::AdjustMenuVolume, frame);
    free(label);
    return result;
}

uint32 SaveMenuLayout::DrawOptionsPage(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a088, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 previous = this->SetScale(0x800);
    this->AddRow(0, GameTextCatalog::Lookup(46), 0, frame);
    AddVolumeRow(1, GameTextCatalog::Lookup(55), frame);
    AddVolumeRow(2, GameTextCatalog::Lookup(39), frame);
    AddVolumeRow(3, GameTextCatalog::Lookup(57), frame);
    uint32 enabled = IsMenuCameraTrackingEnabled();
    this->AddRow(4, GameTextCatalog::Lookup(enabled != 0 ? 17 : 18), &SaveMenuLayout::ToggleCameraTracking, frame);
    uint32 next = 5;
    if (SupportsMenuVibration() != 0)
    {
        enabled = IsMenuVibrationEnabled();
        this->AddRow(next, GameTextCatalog::Lookup(enabled != 0 ? 19 : 20), &SaveMenuLayout::ToggleMenuVibration, frame);
        ++next;
    }
    uint32 result = this->AddRow(next, GameTextCatalog::Lookup(21), &SaveMenuLayout::AcceptMenuPage, frame);
    ++next;
    this->Navigate(sel, 1, next, result, frame);
    return this->SetScale(previous);
}

uint32 SaveMenuLayout::OpenOptions(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a1fc, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawOptionsPage, 1, 0, result);
}

uint32 SaveMenuLayout::DrawDemoPage(uint32 sel, uint32, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x20;
    this->AddRow(0, GameTextCatalog::Lookup(62), &SaveMenuLayout::StartGexDemo, frame);
    uint32 result = this->AddRow(1, GameTextCatalog::Lookup(8), &SaveMenuLayout::CancelMenuPage, frame);
    return this->Navigate(sel, 0, 2, result, frame);
}

uint32 SaveMenuLayout::OpenDemoPage(uint32 argument, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a308, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 result = PlayMenuSound(3, 0);
    return this->PushPage(&SaveMenuLayout::DrawDemoPage, 0, 0, result);
}

uint32 SaveMenuLayout::DrawTitlePage(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a350, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    this->AddRow(0, GameTextCatalog::Lookup(0x28), &SaveMenuLayout::OpenSlotSelection, frame);
    this->AddRow(1, GameTextCatalog::Lookup(0x30), &SaveMenuLayout::OpenSlotSelection, frame);
    uint32 result = this->AddRow(2, GameTextCatalog::Lookup(0xb8), &SaveMenuLayout::OpenDemoPage, frame);
    return this->Navigate(sel, 0, 3, result, frame);
}

uint32 SaveMenuLayout::DrawPausePage(uint32 sel, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a3f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const uint8 *text;
    this->AddRow(0, GameTextCatalog::Lookup(51), &SaveMenuLayout::ResumeGame, frame);
    this->AddRow(1, GameTextCatalog::Lookup(45), &SaveMenuLayout::OpenOptions, frame);
    uint32 next = 2;
    if (HasSelectedSaveSlot() != 0)
    {
        this->AddRow(2, GameTextCatalog::Lookup(49), &SaveMenuLayout::SaveFromPauseMenu, frame);
        next = 3;
    }
    this->AddRow(next, GameTextCatalog::Lookup(30), &SaveMenuLayout::OpenLevelStats, frame);
    ++next;
    SaveMenuRowCallback target;
    if (ExitsToFly() != 0)
    {
        text = GameTextCatalog::Lookup(16);
        target = &SaveMenuLayout::RequestExitToFly;
    }
    else
    {
        text = GameTextCatalog::Lookup(28);
        target = &SaveMenuLayout::RequestExitToCave;
    }
    uint32 result = this->AddRow(next, text, target, frame);
    ++next;
    return this->Navigate(sel, 0, next, result, frame);
}

uint32 SaveMenuLayout::StartTitle()
{
    FUNCTION_MARKER(0x8006a538, "SLUS_008.06");
    game_progress.ResetTitleProgress();
    uint32 argument = SaveMenuTitleArgument;
    StartPages(&SaveMenuLayout::DrawTitlePage, 0, argument);
    return SetScale(0xaf0);
}

void SaveMenuLayout::StartPause()
{
    FUNCTION_MARKER(0x8006a580, "SLUS_008.06");
    uint32 argument = SaveMenuPauseArgument;
    StartPages(&SaveMenuLayout::DrawPausePage, 0, argument);
    SetScale(0xaf0);
}

struct MenuSound
{
    uint32 event;
    uint16 sound;
};

static const MenuSound menu_sounds[] = {
    {0, 0x000},
    {1, 0x829},
    {2, 0x800},
    {3, 0x827},
    {4, 0x802},
    {5, 0x823},
    {6, 0x800},
    {7, 0x81b},
    {8, 0x81c},
    {9, 0x827},
};

uint32 SaveMenuLayout::WaitForMenuSound(uint32 *fmt_arg2)
{
    FUNCTION_MARKER(0x8006a62c, "SLUS_008.06");
    uint32 result;
    do
    {
        result = audio_state.FindQueuedEffect(menu_sounds[9].sound, fmt_arg2);
        if (result != 0)
            psx_native_poll_events();
    } while (result != 0);
    return result;
}

uint32 SaveMenuLayout::PlayMenuSound(uint32 event, uint32 *fmt_arg2)
{
    FUNCTION_MARKER(0x8006a654, "SLUS_008.06");
    if (event - 1 >= 9)
        return 0;
    const MenuSound &entry = menu_sounds[event];
    uint32 sel = entry.event;
    if (sel != event)
        return 1;
    uint32 sound = entry.sound;
    TextFormatOperands operands;
    if (fmt_arg2 != 0)
        operands.fmt_arg2 = *fmt_arg2;
    audio_state.PlayDefaultEffect(sound, fmt_arg2 != 0 ? &operands : 0);
    if (fmt_arg2 != 0)
        *fmt_arg2 = operands.fmt_arg2;
    if (sel == 9)
        return WaitForMenuSound(fmt_arg2);
    return 9;
}

void SaveMenuLayout::FinishMenuHeading(void)
{
    FUNCTION_MARKER(0x8006a6bc, "SLUS_008.06");
}

uint32 SaveMenuLayout::ExitsToFly()
{
    FUNCTION_MARKER(0x8006ad74, "SLUS_008.06");
    uint32 level = game_progress.cur_level;
    return level - 23 < 4 ? 1 : 0;
}

uint32 SaveMenuLayout::HasSelectedSaveSlot()
{
    FUNCTION_MARKER(0x8006ad9c, "SLUS_008.06");
    uint32 result = save_session.Selected();
    return (~result) >> 31;
}

uint32 SaveMenuLayout::IsMenuCameraTrackingEnabled()
{
    FUNCTION_MARKER(0x8006adc8, "SLUS_008.06");
    return game_progress.CameraTrackingEnabled();
}

uint32 SaveMenuLayout::ToggleCameraTracking(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006ade8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event != MenuConfirm)
        return 7;
    uint32 enabled = IsMenuCameraTrackingEnabled();
    game_progress.SetCameraTrackingPreference(enabled == 0 ? 1 : 0, frame);
    return PlayMenuSound(4, 0);
}

uint32 SaveMenuLayout::SupportsMenuVibration()
{
    FUNCTION_MARKER(0x8006ae20, "SLUS_008.06");
    return pad_vibration.SupportsVibration();
}

uint32 SaveMenuLayout::IsMenuVibrationEnabled()
{
    FUNCTION_MARKER(0x8006ae40, "SLUS_008.06");
    return pad_vibration.VibrationEnabled();
}

uint32 SaveMenuLayout::ToggleMenuVibration(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006ae60, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    if (IsMenuVibrationEnabled() != 0)
    {
        uint32 result = PlayMenuSound(4, 0);
        pad_vibration.DisableVibration();
        return result;
    }
    PlayMenuSound(5, 0);
    pad_vibration.EnableVibration();
    return pad_vibration.StartEffect(0, 2, 0xffffffff, 0x1000, 20, false);
}

uint32 SaveMenuLayout::ReadMenuVolumeStep(uint32 index)
{
    FUNCTION_MARKER(0x8006aed8, "SLUS_008.06");
    uint32 base = SaveMenuFirstVolumeRow;
    uint32 sel = index - base;
    uint32 volume = 0;
    if (sel == 0)
        volume = game_progress.sound.effect_volume;
    else if (sel == 1)
        volume = game_progress.sound.music_volume;
    else if (sel == 2)
        volume = game_progress.sound.voice_volume;
    uint32 volume_steps = SaveMenuVolumeSteps;
    uint32 product = volume_steps * volume;
    sint64 wide = (sint64)(sint32)product * (sint64)(sint32)0x81020409;
    uint32 high = (uint32)((uint64)wide >> 32);
    uint32 shifted = (uint32)((sint32)(high + product) >> 6);
    uint32 sign = (uint32)((sint32)product >> 31);
    return shifted - sign;
}

uint32 SaveMenuLayout::AdjustMenuVolume(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006af68, "SLUS_008.06");
    uint32 base = SaveMenuFirstVolumeRow;
    uint32 channel = sel - base;
    uint32 volume = ReadMenuVolumeStep(sel);
    if (event - MenuLeft >= 2)
        return 4;
    if (event == MenuLeft)
    {
        if ((sint32)volume <= 0)
            return 5;
        --volume;
    }
    if (event == MenuRight)
    {
        sint32 maximum = SaveMenuVolumeSteps;
        if ((sint32)volume >= maximum)
            return 0;
        ++volume;
    }
    uint32 volume_steps = SaveMenuVolumeSteps;
    uint32 numerator = (volume << 7) - volume + volume_steps - 1;
    uint32 quotient;
    if (volume_steps == 0)
        quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
    else if (numerator == 0x80000000 && volume_steps == 0xffffffff)
        quotient = 0x80000000;
    else
        quotient = (uint32)((sint32)numerator / (sint32)volume_steps);
    if (channel == 1)
        audio_state.SetSequenceVolumeOption(quotient);
    else if ((sint32)channel < 2)
    {
        if (channel != 0)
            return 1;
        audio_state.SetSoundVolumeOption(quotient);
    }
    else
    {
        if (channel != 2)
            return 2;
        audio_state.SetVoiceVolumeOption(quotient);
    }
    return PlayMenuSound(4, 0);
}

uint32 SaveMenuLayout::ResumeGame(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b08c, "SLUS_008.06");
    if (event != MenuConfirm)
        return 7;
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x200000;
    return PlayMenuSound(3, 0);
}

uint32 SaveMenuLayout::LeavePausedLevel(uint32 sel, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b0cc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (event != MenuConfirm)
        return 7;
    uint32 level = game_progress.cur_level;
    level_selection.EnterDestination(level - 23 < 4 ? LevelSelection::Fly : LevelSelection::Cave, frame);
    return ResumeGame(sel, event, frame);
}

uint32 SaveMenuLayout::StartGexDemo(uint32 sel, uint32 event, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x20;
    if (event != MenuConfirm || sel != 0)
        return 7;
    PlayMenuSound(9, 0);
    game_progress.main_state.prev_movie = 0xffffffff;
    uint32 level = game_progress.cur_level;
    game_progress.sequence_level_a = (uint16)(level);
    return level_selection.EnterDestination(LevelSelection::Fly, frame);
}

uint32 SaveMenuLayout::ShowPauseLevelStats(uint32 restore)
{
    FUNCTION_MARKER(0x8006b258, "SLUS_008.06");
    uint32 level = 0xffffffff;
    if (restore == 0)
        level = game_progress.cur_level;
    return game_progress.hud.ShowLevel(level);
}

uint32 SaveMenuLayout::CyclePauseLevelStats(uint32 event)
{
    FUNCTION_MARKER(0x8006b290, "SLUS_008.06");
    return game_progress.hud.CycleLevel(event == MenuRight ? 1 : 0);
}

uint32 SaveMenuLayout::EnterGexCave(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b2b4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    WaitForMenuSound(0);
    uint8 level_name[] = "gexcave6";
    return level_selection.EnterLevel((const uint8 *)"gexcave", level_name, frame);
}
