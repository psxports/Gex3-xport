#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "audio_clock.h"
#include "save_slots.h"
#include "psx.h"
#include "psx_spu.h"

uint32 IgnoreMainEvent(void)
{
    FUNCTION_MARKER(0x8002ebe0, "SLUS_008.06");
    return 0;
}

void GameClock::OnCounter()
{
    FUNCTION_MARKER(0x8001947c, "SLUS_008.06");
    uint32 high = this->high;
    if (high == 0x7fffffff)
    {
        xport_mips_overflow_exception(0x80019498);
        return;
    }
    this->high = (high + 1) & 0xffff;
}

uint32 GameClock::Start()
{
    FUNCTION_MARKER(0x8002dcc4, "SLUS_008.06");
    EnterGameCriticalSection();
    sint32 event = OpenEvent(0xf2000000, 2, 0x1000, NativeClockEvent);
    this->event = (uint32)event;
    EnableEvent(event);
    SetGameRootCounter(0xf2000000, 0xffff, 0x1001);
    StartGameRootCounter(0xf2000000);
    ExitGameCriticalSection();
    this->initialized = 1;
    return 1;
}

void GameClock::Stop()
{
    StopGameRootCounter(0xf2000000);
    uint32 handle = this->event;
    DisableEvent((sint32)handle);
    handle = this->event;
    CloseEvent((sint32)handle);
}

uint32 GameClock::ElapsedDrawTime(uint32 timestamp)
{
    FUNCTION_MARKER(0x8003a2f8, "SLUS_008.06");
    uint32 low = ReadGameRootCounter(0xf2000000) & 0xffff;
    uint32 old_high = timestamp >> 16;
    uint32 high = this->high & 0xffff;
    uint32 high_delta;
    if (high < old_high)
        high_delta = high + 0x10000 - old_high;
    else
        high_delta = high - old_high;
    uint32 old_low = timestamp & 0xffff;
    uint32 low_delta;
    if (low < old_low)
    {
        low_delta = low + 0xffff - old_low;
        --high_delta;
    }
    else
        low_delta = low - old_low;
    uint32 result;
    if (high_delta >= 0x8d3)
        result = 0x41828f;
    else
    {
        uint32 low_scaled = (((low_delta << 3) - low_delta) << 2) + low_delta;
        uint32 high_scaled = (((high_delta << 3) - high_delta) << 2) + high_delta;
        uint32 ticks = low_scaled + (high_scaled << 16) - high_scaled;
        uint64 product = (uint64)ticks * 0x10624dd3;
        result = (uint32)(product >> 38);
    }
    if (this->initialized == 0)
        return 0;
    return result;
}

uint32 GameClock::ElapsedMicroseconds(uint32 timestamp)
{
    FUNCTION_MARKER(0x8003a3e4, "SLUS_008.06");
    if (this->initialized == 0)
        return 0;
    uint32 low = ReadGameRootCounter(0xf2000000) & 0xffff;
    uint32 high = this->high & 0xffff;
    uint32 old_high = timestamp >> 16;
    uint32 high_delta;
    if (high < old_high)
        high_delta = high + 0x10000 - old_high;
    else
        high_delta = high - old_high;
    uint32 old_low = timestamp & 0xffff;
    uint32 low_delta;
    if (low < old_low)
    {
        low_delta = low + 0xffff - old_low;
        --high_delta;
    }
    else
        low_delta = low - old_low;
    if (high_delta >= 0x11a5)
        return 0x41828f;
    uint32 low_scaled = (low_delta << 3) - low_delta;
    uint32 high_scaled = (high_delta << 3) - high_delta;
    uint32 ticks = (((high_scaled << 16) - high_scaled) + low_scaled) << 1;
    uint64 product = (uint64)ticks * 0x10624dd3;
    return (uint32)(product >> 38);
}

/* Adapt the proven game callback to the native interrupt signature */
void DrawCompleteCallback(void)
{
    game_progress.OnDrawComplete();
}

/* Narrow the target at the existing SDK scalar boundary */
uint32 SetGameRootCounter(uint32 counter, uint32 target, uint32 mode)
{
    return SetRCnt(counter, (uint16)target, (sint32)mode);
}

uint32 ReadGameRootCounter(uint32 counter)
{
    return GetRCnt(counter) & 0xffff;
}

uint32 StartGameRootCounter(uint32 counter)
{
    return StartRCnt(counter);
}

uint32 StopGameRootCounter(uint32 counter)
{
    return psx_root_counter_stop(counter);
}

/* Preserve the existing SDK service result at the scalar boundary */
uint32 EnterGameCriticalSection(void)
{
    return EnterCriticalSectionPSX();
}

/* The original callers do not consume a critical-exit result */
void ExitGameCriticalSection(void)
{
    ExitCriticalSection();
}

/* Adapt the proven VBlank handler to the native callback signature */
void VBlankCallback(void)
{
    game_progress.OnVBlank();
    audio_field_clock.OnField();
}

uint32 SetGameReverbMode(uint32 mode)
{
    SpuReverbAttr attribute = {0};
    attribute.mask = SPU_REV_MODE;
    attribute.mode = mode;
    return SpuSetReverbModeParam(&attribute);
}

void SetGameReverbDepth(uint32 left, uint32 right)
{
    SpuReverbAttr attribute = {0};
    attribute.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    attribute.depth.left = (sint16)(left & 0xffff);
    attribute.depth.right = (sint16)(right & 0xffff);
    SpuSetReverbDepth(&attribute);
}

uint32 ApplyVoiceEnvelope(uint32 voice, uint32 attack, uint32 decay, uint32 sustain, uint32 release, uint32 level, uint32 attack_mode, uint32 sustain_mode, uint32 release_mode)
{
    SpuVoiceAttr attribute = {0};
    attribute.voice = voice < 32 ? (1u << voice) : 0;
    attribute.mask = SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR | SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL | SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_RMODE;
    attribute.ar = (uint16)(attack & 0x7f);
    attribute.dr = (uint16)(decay & 0xf);
    attribute.sr = (uint16)(sustain & 0x7f);
    attribute.rr = (uint16)(release & 0x1f);
    attribute.sl = (uint16)(level & 0xf);
    attribute.a_mode = attack_mode;
    attribute.s_mode = sustain_mode;
    attribute.r_mode = release_mode;
    SpuSetVoiceAttr(&attribute);
    /* The original delay loop exits with a zero comparison result */
    return 0;
}
