#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"
#include <stdio.h>
#include <stdlib.h>

/* Attach the game sequencer to the common physical field timeline */
static const uint16 g3_audio_timer_periods[4] = {262, 131, 312, 156};
static const uint32 g3_audio_sequencer_clocks[4] = {1092266667, 546133333, 1310720000, 655360000};

uint16 G3AudioTimerPeriod(uint32 index)
{
    return g3_audio_timer_periods[index];
}

uint32 G3AudioSequencerClock(uint32 index)
{
    return g3_audio_sequencer_clocks[index];
}

AudioFieldClock audio_field_clock;

void AudioFieldClock::Start(uint32 interval)
{
    active = false;
    ++generation;
    period = (interval & 0xffff) != 0 ? interval & 0xffff : 0x10000;
    lines = GetVideoMode() == MODE_PAL ? 314 : 263;
    uint32 field = (uint32)VSync(-1);
    phase = (uint32)((uint64)field * lines % period);
    active = true;
}

void AudioFieldClock::Stop()
{
    active = false;
    ++generation;
}

void AudioFieldClock::OnField()
{
    if (!active || polling || !psx_callbacks_allowed())
        return;
    polling = true;
    uint32 initial_generation = generation;
    uint64 total_lines = phase + lines;
    uint64 ticks = total_lines / period;
    phase = (uint32)(total_lines % period);
    while (ticks != 0 && active && generation == initial_generation)
    {
        --ticks;
        DeliverEvent(0xf2000001, 2);
    }
    polling = false;
}

void AudioFieldClock::InstallEvent(uint32 callback, uint32 interval)
{
    G3EnterCritical8008A05C();
    if (callback != 0x80048870)
    {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved audio timer callback %08X\n", (unsigned int)callback);
#endif
        abort();
    }
    sint32 handle = OpenEvent(0xf2000001, 2, 0x1000, G3NativeAudioEvent);
    SetEvent((uint32)handle);
    EnableEvent(handle);
    Start(interval);
    G3ExitCritical8008A03C();
}
