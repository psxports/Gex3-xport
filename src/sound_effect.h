#ifndef SOUND_EFFECT_H
#define SOUND_EFFECT_H

#include "xport.h"
#include "path_cursor.h"

struct ObjectRenderState;

struct SoundEffectState
{
    uint32 handle;
    uint16 sound;
    uint16 radius;
    uint16 pitch;
    uint16 volume;
    uint16 flags;

    uint32 UpdatePlayback(const ObjectRenderState *owner, uint32 request);
    uint32 StopPlayback(uint32 idle_result);

    void Clear()
    {
        handle = 0;
        sound = radius = pitch = volume = flags = 0;
    }
};

#endif
