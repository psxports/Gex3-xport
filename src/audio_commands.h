#ifndef AUDIO_COMMANDS_H
#define AUDIO_COMMANDS_H

#include "xport.h"

struct AudioCommand
{
    enum Kind
    {
        Play = 0,
        Stop = 1,
        UpdateVolumePan = 2,
        UpdateParameters = 3,
        StopAll = 4,
        ReserveVoice = 5,
        ApplyStreamAttributes = 6,
        KeyOn = 7,
        KeyOff = 8
    };

    Kind kind;
    uint8 volume;
    uint8 pan;
    uint16 option;
    uint32 handle;

    uint32 Execute() const;
};

struct AudioCommandQueue
{
    AudioCommand entries[32];
    uint8 head;
    uint8 tail;
    uint16 count;

    uint32 FindHandle(uint32 handle);
    uint32 FindSound(uint32 sound, uint32 *mixer_token_out);
    void Enqueue(AudioCommand::Kind command, uint32 volume, uint32 pan, uint32 handle, uint32 option);
    void Drain();
};

#endif
