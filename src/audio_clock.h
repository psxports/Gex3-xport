#ifndef AUDIO_CLOCK_H
#define AUDIO_CLOCK_H

#include "xport.h"

class AudioFieldClock
{
    uint32 event;
    uint32 period;
    uint32 lines;
    uint32 phase;
    uint32 generation;
    bool active;
    bool polling;

public:
    void InstallEvent(uint32 callback, uint32 interval);
    void SetEvent(uint32 value) { event = value; }
    uint32 Event() const { return event; }
    void Start(uint32 interval);
    void Stop();
    void OnField();
};

uint16 G3AudioTimerPeriod(uint32 index);
uint32 G3AudioSequencerClock(uint32 index);

extern AudioFieldClock audio_field_clock;

#endif
