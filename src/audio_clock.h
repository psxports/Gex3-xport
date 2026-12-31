#ifndef AUDIO_CLOCK_H
#define AUDIO_CLOCK_H

#include "xport.h"

class AudioFieldClock
{
    uint32 period;
    uint32 lines;
    uint32 phase;
    uint32 last_field;
    uint32 generation;
    bool active;
    bool polling;

public:
    void Start(uint32 interval);
    void Stop();
    void OnField();
};

uint16 AudioSequencePeriod(uint32 index);
uint32 AudioSequencerClock(uint32 index);

extern AudioFieldClock audio_field_clock;

#endif
