#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"

// retain the original sequencer ratios on the xport timeline
static const uint16 audio_sequence_periods[4] = {262, 131, 312, 156};
static const uint32 audio_sequencer_clocks[4] = {1092266667, 546133333, 1310720000, 655360000};

uint16 AudioSequencePeriod(uint32 index)
{
    return audio_sequence_periods[index];
}

uint32 AudioSequencerClock(uint32 index)
{
    return audio_sequencer_clocks[index];
}

AudioFieldClock audio_field_clock;

void AudioFieldClock::Start(uint32 interval)
{
    active = false;
    ++generation;
    period = (interval & 0xffff) != 0 ? interval & 0xffff : 0x10000;
    lines = GetVideoMode() == MODE_PAL ? 314 : 263;
    uint64 now = xport_frame();
    last_field = (uint32)now;
    phase = (uint32)(now * lines % period);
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
    uint64 now = xport_frame();
    uint32 elapsed = (uint32)now - last_field;
    if (!elapsed)
        return;
    last_field = (uint32)now;
    if (elapsed > 30)
    {
        phase = (uint32)(now * lines % period);
        return;
    }
    polling = true;
    uint32 initial_generation = generation;
    uint64 total_lines = phase + elapsed * lines;
    uint64 ticks = total_lines / period;
    phase = (uint32)(total_lines % period);
    while (ticks != 0 && active && generation == initial_generation)
    {
        --ticks;
        audio_state.Tick();
    }
    polling = false;
}
