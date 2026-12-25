#include "intro_sequence.h"
#include "game_functions.h"
#include "psx.h"

IntroSequence intro_sequence;

void IntroSequence::Initialize()
{
    initialized_count = 0;
    sequence_position = 0;
    sequence_phase = 0;
    prompt_frames = 0;
    shutdown_ticks = 0;
}

void IntroSequence::Reset(void)
{
    FUNCTION_MARKER(0x800657c0, "SLUS_008.06");
    initialized_count = 0;
    sequence_position = 0;
    sequence_phase = 0;
    prompt_frames = 0;
}

void IntroSequence::Update(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800657d8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (game_progress.current_level != 0x1b)
    {
        initialized_count = 0;
        sequence_position = 0;
        return;
    }
    uint32 timer = shutdown_ticks;
    if ((sint32)timer > 0)
    {
        --timer;
        shutdown_ticks = timer;
        if (timer == 0)
            G3Function8004DAFC();
        return;
    }
    uint32 position = G3Function8004D880(frame, 0);
    sequence_position = position;
    if ((sint32)position < 0)
        sequence_position = 0;
    if (r_u32(game + 0x69d8) == 0)
        return;
    if (initialized_count == 0)
    {
        uint32 context = r_u32(game + 0x67e4);
        G3Function8006A538(context, frame, 0);
        uint32 initialized = initialized_count;
        sequence_phase = 0;
        initialized_count = initialized + 1;
    }
    uint32 object = r_u32(game + 0x69d8);
    if (r_u32(object + 0x128) == 0)
        return;
    uint32 flags = r_u32(object + 0x18);
    if ((flags & 0x400) != 0)
    {
        if ((game_progress.raw_controls[0].held & 0x4000) != 0)
        {
            w_u32(object + 0x18, flags & 0xfffffbff);
            sequence_phase = 2;
            G3Function8003F128(0x827, 0);
        }
        else
        {
            Prompt(frame);
            sequence_phase = 1;
        }
        object = r_u32(game + 0x69d8);
        if ((r_u32(object + 0x18) & 0x400) != 0)
            return;
    }
    if (G3Function80012A14() == 0)
    {
        uint32 context = r_u32(game + 0x67e4);
        G3Function80069B48(context, 2, frame);
    }
    sequence_phase = 2;
}

uint32 IntroSequence::Prompt(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065948, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (G3Function80012A14() == 0)
    {
        G3Function80021A74(0x1cc);
        G3Function800234A0(G3NativeText(0x42), 0xe1, 0, 0, frame, 0);
    }
    uint32 count = prompt_frames + 1;
    prompt_frames = count;
    if (count == 0x294)
    {
        shutdown_ticks = 2;
        return G3Function800275E0(frame);
    }
    return 2;
}
