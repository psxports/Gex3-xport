#ifndef INTRO_SEQUENCE_H
#define INTRO_SEQUENCE_H

#include "xport.h"

struct ObjectSlot;

class IntroSequence
{
    uint32 initialized_count;
    uint32 sequence_pos;
    uint32 sequence_phase;
    uint32 prompt_frames;
    uint32 shutdown_ticks;

public:
    ObjectSlot *title_logo;

    void Initialize();
    void Reset();
    void Update(uint32 guest_stack);
    uint32 Prompt(uint32 guest_stack);

    uint32 Position() const
    {
        return sequence_pos;
    }

    uint32 Phase() const
    {
        return sequence_phase;
    }
};

extern IntroSequence intro_sequence;

#endif
