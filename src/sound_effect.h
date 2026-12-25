#ifndef G3_SOUND_EFFECT_H
#define G3_SOUND_EFFECT_H

#include "xport.h"
#include "path_cursor.h"

struct G3SoundEffectState
{
    uint32 handle;
    uint16 sound;
    uint16 radius;
    uint16 pitch;
    uint16 volume;
    uint16 flags;

    void Clear()
    {
        handle = 0;
        sound = radius = pitch = volume = flags = 0;
    }
};

class G3SoundHandleView
{
    uint8 *bytes;
    G3SoundEffectState *native;

public:
    G3SoundHandleView(uint8 *value) : bytes(value), native(0) {}
    G3SoundHandleView(G3SoundEffectState *value) : bytes(0), native(value) {}
    uint32 Handle() const { return native ? native->handle : ReadLe32(bytes); }
    void SetHandle(uint32 value) { if (native) native->handle = value; else WriteLe32(bytes, value); }
};

class G3SoundEffectView
{
    uint8 *bytes;
    G3SoundEffectState *native;

public:
    G3SoundEffectView(uint8 *value) : bytes(value), native(0) {}
    G3SoundEffectView(G3SoundEffectState *value) : bytes(0), native(value) {}
    uint32 Handle() const { return native ? native->handle : ReadLe32(bytes); }
    uint16 Sound() const { return native ? native->sound : ReadLe16(bytes + 4); }
    uint16 Radius() const { return native ? native->radius : ReadLe16(bytes + 6); }
    uint16 Pitch() const { return native ? native->pitch : ReadLe16(bytes + 8); }
    uint16 Volume() const { return native ? native->volume : ReadLe16(bytes + 10); }
    uint16 Flags() const { return native ? native->flags : ReadLe16(bytes + 12); }
    void SetHandle(uint32 value) { if (native) native->handle = value; else WriteLe32(bytes, value); }
};

#endif
