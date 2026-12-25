#ifndef G3_AUDIO_COMMANDS_H
#define G3_AUDIO_COMMANDS_H

#include "xport.h"

struct G3AudioCommand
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

    uint8 kind;
    uint8 volume;
    uint8 pan;
    uint8 reserved_03;
    uint32 handle;
    uint32 data;
    uint16 option;
    uint16 reserved_0e;

    uint32 Execute() const;
};

struct G3AudioCommandQueue
{
    G3AudioCommand entries[32];
    uint8 head;
    uint8 tail;
    uint16 count;

    uint32 FindHandle(uint32 handle);
    uint32 FindSound(uint32 sound, uint32 *third_glyph);
    void Enqueue(G3AudioCommand::Kind command, uint32 volume, uint32 pan, uint32 handle, uint32 data, uint32 option);
    void Drain();
};

#endif
