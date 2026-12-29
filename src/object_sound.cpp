#include "game_functions.h"
#include "object_pool.h"
#include "psx.h"

struct SpatialMix
{
    uint16 gain;
    uint16 pan;
    sint16 pitch;
};

static void IgnoreUnknownSoundRecord(void)
{
    FUNCTION_MARKER(0x8003e30c, "SLUS_008.06");
}

static bool ComputeSpatialMix(const ObjectRenderState &actor, uint32 pitch, uint32 volume, uint32 raw_radius, SpatialMix &mix)
{
    if (volume << 16 == 0)
        return false;
    uint32 mode = game_progress.camera_modes.Current();
    bool camera_relative = false;
    if (mode == 5)
    {
        uint32 flags = game_progress.game_flags;
        camera_relative = (flags & 0x10) != 0;
    }
    uint32 radius;
    uint32 dx;
    uint32 dy;
    uint32 dz;
    if (camera_relative)
    {
        radius = ((sint32)(raw_radius << 16) >> 15);
        dx = actor.pose.pos.xyz.x - game_progress.camera_aim.position.xyz.x;
        dy = actor.pose.pos.xyz.y - game_progress.camera_aim.position.xyz.y;
        dz = actor.pose.pos.xyz.z - game_progress.camera_aim.position.xyz.z;
    }
    else
    {
        radius = ((sint16)raw_radius);
        const ObjectPose &listener = ObjectSlot::Checked(game_progress.level_bindings.player).state.render.pose;
        dx = actor.pose.pos.xyz.x - listener.pos.xyz.x;
        dy = actor.pose.pos.xyz.y - listener.pos.xyz.y;
        dz = actor.pose.pos.xyz.z - listener.pos.xyz.z;
    }
    uint32 sqs = dx * dx + dy * dy + dz * dz;
    uint32 distance = FixedSquareRoot(sqs, 0);
    if ((sint32)radius < (sint32)distance)
        return false;
    uint32 angle = AngleFromXY(dy, dx);
    uint32 divisor = (uint32)((sint64)(sint32)radius / ((sint16)volume));
    uint32 numerator = radius - distance;
    uint32 gain = divisor == 0 ? ((sint32)numerator < 0 ? 1 : 0xffffffff) : (uint32)((sint64)(sint32)numerator / (sint32)divisor);
    uint32 heading = (uint16)game_progress.camera_aim.saved_angles.euler.z;
    uint32 relative = heading - angle + 0x1c00;
    uint32 quadrant = (relative & 0xfff) >> 10;
    uint32 fraction = relative & 0x3ff;
    if (((sint16)gain) >= 128)
        gain = 127;
    uint32 pan;
    switch (quadrant)
    {
        case 0:
            pan = 63 - (fraction >> 4);
            pitch = pitch - 15 + (fraction >> 6);
            break;
        case 1:
            pan = fraction >> 4;
            pitch += fraction >> 6;
            break;
        case 2:
            pan = fraction >> 4 | 64;
            pitch = pitch + 15 - (fraction >> 6);
            break;
        default:
            pan = 127 - (fraction >> 4);
            pitch -= fraction >> 6;
            break;
    }
    numerator = distance << 8;
    uint32 attenuation = radius == 0 ? ((sint32)numerator < 0 ? 1 : 0xffffffff) : (uint32)((sint64)(sint32)numerator / (sint32)radius);
    uint32 signed_pan = ((sint16)pan);
    if ((sint32)signed_pan < 64)
    {
        uint32 product = (63 - signed_pan) * attenuation;
        pan = 63 - ((sint32)product >> 8);
    }
    else
    {
        uint32 product = (signed_pan - 64) * attenuation;
        pan = ((sint32)product >> 8) + 64;
    }
    mix.gain = (uint16)gain;
    mix.pan = (uint16)pan;
    mix.pitch = (sint16)pitch;
    return true;
}

// record layouts in player and level files
struct TriggerSound
{
    uint16 type;
    uint16 sound;
    sint16 radius;
    uint8 volume;
    uint8 volume_range;
    uint16 pitch;
    uint16 pitch_range;
};

struct DelayedSound
{
    uint16 type;
    uint16 sound;
    sint16 radius;
    uint8 volume;
    uint8 delay;
    sint16 pitch;
};

struct AlternatingSound
{
    uint16 type;
    uint16 sound[2];
    sint16 radius[2];
    uint8 volume[2];
    uint8 delay[2];
    sint16 pitch[2];
};

struct TimedSound
{
    TriggerSound trigger;
    uint16 delay;
    uint16 delay_range;
};

struct RandomSound
{
    uint16 type;
    uint16 sounds[7];
    uint16 reserved;
    sint16 radius;
    uint8 volume;
    uint8 volume_range;
    uint16 pitch;
    uint16 pitch_range;
    uint16 delay;
    uint16 delay_range;
};

struct AnimationSoundHeader
{
    uint8 reserved;
    uint8 count;
    sint16 radius;
};

struct AnimationSoundKey
{
    uint8 frame;
    uint8 volume;
    uint16 sound;
    sint16 pitch;
};

typedef char TriggerSoundSize[sizeof(TriggerSound) == 12 ? 1 : -1];
typedef char DelayedSoundSize[sizeof(DelayedSound) == 10 ? 1 : -1];
typedef char AlternatingSoundSize[sizeof(AlternatingSound) == 18 ? 1 : -1];
typedef char TimedSoundSize[sizeof(TimedSound) == 16 ? 1 : -1];
typedef char RandomSoundSize[sizeof(RandomSound) == 30 ? 1 : -1];
typedef char RandomSoundRadius[offsetof(RandomSound, radius) == 18 ? 1 : -1];
typedef char AnimationSoundHeaderSize[sizeof(AnimationSoundHeader) == 4 ? 1 : -1];
typedef char AnimationSoundKeySize[sizeof(AnimationSoundKey) == 6 ? 1 : -1];

static uint32 SoundTableEntry(uint32 table, uint32 entry)
{
    const LoadedArchiveFile &file = level_res.AssetFile(table);
    uint32 offset = entry - file.address;
    if (!file.data || table - file.address >= file.bytes || offset & 3 || offset > file.bytes || file.bytes - offset < sizeof(uint32))
        abort();
    return *(const uint32 *)(file.data + offset);
}

class ObjectSoundRecord
{
    const uint8 *data;
    uint32 bytes;

public:
    uint32 PlayObjectSoundMask0x200(ObjectRenderState &actor) const;
    uint32 PlayObjectSoundMask0x100000(ObjectRenderState &actor) const;
    uint32 PlayObjectSoundMask0x400(ObjectRenderState &actor) const;
    uint32 PlayObjectSoundMask0x400000(ObjectRenderState &actor) const;
    uint32 UpdateDelayedObjectSound(ObjectRenderState &actor) const;
    uint32 UpdateAlternatingDelayedSound(ObjectRenderState &actor) const;
    uint32 UpdateIntermittentObjectSound(ObjectRenderState &actor) const;
    uint32 UpdateRepeatingObjectSound(ObjectRenderState &actor) const;
    uint32 UpdateAlternatingIntermittentSound(ObjectRenderState &actor) const;

    explicit ObjectSoundRecord(uint32 address)
    {
        // a costume can replace a player table entry with a level track
        const LoadedArchiveFile &file = level_res.AssetFile(address);
        uint32 offset = address - file.address;
        if (!file.data || (offset & 1) || offset >= file.bytes)
            abort();
        data = file.data + offset;
        bytes = file.bytes - offset;
    }

    template <class Record>
    const Record &As() const
    {
        if (bytes < sizeof(Record))
            abort();
        return *(const Record *)data;
    }

    const AnimationSoundKey &Key(uint32 index) const
    {
        if (bytes < sizeof(AnimationSoundHeader) || index >= (bytes - sizeof(AnimationSoundHeader)) / sizeof(AnimationSoundKey))
            abort();
        const AnimationSoundKey *keys = (const AnimationSoundKey *)(data + sizeof(AnimationSoundHeader));
        return keys[index];
    }
};

uint32 ObjectSoundRecord::PlayObjectSoundMask0x200(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003d4e4, "SLUS_008.06");
    const TriggerSound &effect = As<TriggerSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x200) == 0)
        return 0;
    actor.event_flags = flags & 0xfffffdff;
    actor.sounds.cooldown = 4;
    uint32 volume_range = effect.volume_range;
    uint32 volume = effect.volume;
    if (volume_range != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        uint32 divisor = effect.volume_range << 1;
        sint32 remainder = divisor == 0 ? random : random % (sint32)divisor;
        volume_range = effect.volume_range;
        volume += volume_range - (uint32)remainder;
    }
    uint32 pitch_range = effect.pitch_range;
    uint32 pitch = effect.pitch;
    if (pitch_range != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        pitch_range = effect.pitch_range;
        uint32 divisor = pitch_range << 1;
        sint32 remainder = divisor == 0 ? random : random % (sint32)divisor;
        pitch += pitch_range - (uint32)remainder;
    }
    pitch = (uint32)((sint32)(pitch << 16) >> 16);
    sint32 option = effect.radius;
    uint32 sound = effect.sound;
    volume = (uint32)((sint32)(volume << 16) >> 16);
    return actor.PlaySpatialSound(sound, pitch, volume, (uint32)option);
}

uint32 ObjectSoundRecord::PlayObjectSoundMask0x100000(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003d5e8, "SLUS_008.06");
    const TriggerSound &effect = As<TriggerSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x100000) == 0)
        return 0;
    actor.event_flags = flags & 0xffefffff;
    actor.sounds.cooldown = 4;
    uint32 variation = effect.volume_range;
    uint32 volume = effect.volume;
    if (variation != 0)
    {
        uint32 random = secondary_game_random.Next();
        uint32 width = effect.volume_range * 2;
        uint32 remainder = width != 0 ? random % width : random;
        uint32 center = effect.volume_range;
        volume += center - remainder;
    }
    variation = effect.pitch_range;
    uint32 pitch = effect.pitch;
    if (variation != 0)
    {
        uint32 random = secondary_game_random.Next();
        uint32 width = effect.pitch_range;
        uint32 divisor = width * 2;
        uint32 remainder = divisor != 0 ? random % divisor : random;
        pitch += width - remainder;
    }
    pitch = (uint32)((sint32)(pitch << 16) >> 16);
    volume = (uint32)((sint32)(volume << 16) >> 16);
    uint32 distance = (uint32)effect.radius;
    uint32 sound = effect.sound;
    return actor.PlaySpatialSound(sound, pitch, volume, distance);
}

uint32 ObjectSoundRecord::PlayObjectSoundMask0x400(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003d6f0, "SLUS_008.06");
    const TriggerSound &effect = As<TriggerSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x400) == 0)
        return 0;
    actor.event_flags = flags & 0xfffffbff;
    actor.sounds.cooldown = 4;
    uint32 variance = effect.volume_range;
    uint32 volume = effect.volume;
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        sint32 divisor = (sint32)(effect.volume_range << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        uint32 offset = effect.volume_range;
        volume += offset - (uint32)remainder;
    }
    variance = effect.pitch_range;
    uint32 pitch = effect.pitch;
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        uint32 offset = effect.pitch_range;
        sint32 divisor = (sint32)(offset << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        pitch += offset - (uint32)remainder;
    }
    uint32 radius = (uint32)effect.radius;
    uint32 sound = effect.sound;
    return actor.PlaySpatialSound(sound, (uint32)(sint32)(sint16)pitch, (uint32)(sint32)(sint16)volume, radius);
}

uint32 ObjectSoundRecord::PlayObjectSoundMask0x400000(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003d7f4, "SLUS_008.06");
    const TriggerSound &effect = As<TriggerSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x400000) == 0)
        return 0;
    actor.event_flags = flags & 0xffbfffff;
    actor.sounds.cooldown = 4;
    uint32 variance = effect.volume_range;
    uint32 volume = effect.volume;
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        sint32 divisor = (sint32)(effect.volume_range << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        uint32 offset = effect.volume_range;
        volume += offset - (uint32)remainder;
    }
    variance = effect.pitch_range;
    uint32 pitch = effect.pitch;
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        uint32 offset = effect.pitch_range;
        sint32 divisor = (sint32)(offset << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        pitch += offset - (uint32)remainder;
    }
    uint32 radius = (uint32)effect.radius;
    uint32 sound = effect.sound;
    return actor.PlaySpatialSound(sound, (uint32)(sint32)(sint16)pitch, (uint32)(sint32)(sint16)volume, radius);
}

uint32 ObjectSoundRecord::UpdateDelayedObjectSound(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003d8fc, "SLUS_008.06");
    const DelayedSound &effect = As<DelayedSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x10000) != 0)
    {
        uint32 handle = actor.sounds.delayed_handle;
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
        {
            uint32 result = actor.event_flags & 0xfffcffff;
            actor.event_flags = result;
            return result;
        }
        handle = actor.sounds.delayed_handle;
        uint32 result = audio_state.IsEffectHandlePlaying(handle);
        if (result == 0)
            return result;
        flags = actor.event_flags;
        if ((flags & 0x8000) == 0)
        {
            result = flags | 0x8000;
            actor.event_flags = result;
            return result;
        }
        actor.event_flags = flags & 0xffff7fff;
        uint32 distance = (uint32)effect.radius;
        uint32 pitch = (uint32)effect.pitch;
        uint32 volume = effect.volume;
        handle = actor.sounds.delayed_handle;
        result = actor.UpdateSpatialSound(handle, pitch, volume, distance);
        if (result != 0)
            return result;
        handle = actor.sounds.delayed_handle;
        audio_state.StopEffect(handle);
        result = actor.event_flags & 0xfffcffff;
        actor.event_flags = result;
        return result;
    }
    if ((flags & 0x20000) == 0)
    {
        actor.event_flags = flags | 0x20000;
        uint32 delay = effect.delay;
        actor.sounds.delay = delay;
        return delay;
    }
    if ((flags & 0x1000) == 0)
        return 0;
    uint32 delay = actor.sounds.delay;
    if (delay != 0)
    {
        uint32 result = delay - 1;
        actor.sounds.delay = result;
        return result;
    }
    uint32 sound = effect.sound;
    uint32 pitch = (uint32)effect.pitch;
    uint32 volume = effect.volume;
    uint32 distance = (uint32)effect.radius;
    uint32 result = actor.PlaySpatialSound(sound, pitch, volume, distance);
    actor.sounds.delayed_handle = result;
    if (result != 0)
    {
        result = (actor.event_flags | 0x10000) & 0xffffefff;
        actor.event_flags = result;
    }
    return result;
}

uint32 ObjectSoundRecord::UpdateAlternatingDelayedSound(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003da70, "SLUS_008.06");
    const AlternatingSound &effect = As<AlternatingSound>();
    uint32 flags = actor.event_flags;
    uint32 selector = (flags >> 18) & 1;
    if ((flags & 0x10000) != 0)
    {
        uint32 handle = actor.sounds.delayed_handle;
        if (audio_state.FindQueuedEffectHandle(handle) != 0)
        {
            handle = actor.sounds.delayed_handle;
            if (audio_state.IsEffectHandlePlaying(handle) == 0)
                return 0;
            flags = actor.event_flags;
            if ((flags & 0x8000) == 0)
            {
                uint32 result = flags | 0x8000;
                actor.event_flags = result;
                return result;
            }
            actor.event_flags = flags & 0xffff7fff;
            uint32 pitch = (uint32)effect.pitch[selector];
            uint32 radius = (uint32)effect.radius[selector];
            uint32 volume = effect.volume[selector];
            handle = actor.sounds.delayed_handle;
            uint32 result = actor.UpdateSpatialSound(handle, pitch, volume, radius);
            if (result != 0)
                return result;
            handle = actor.sounds.delayed_handle;
            audio_state.StopEffect(handle);
        }
        flags = actor.event_flags;
        uint32 result = flags & 0xfffcffff;
        actor.event_flags = result;
        return result;
    }
    if ((flags & 0x20000) == 0)
    {
        actor.event_flags = flags | 0x20000;
        uint32 delay = effect.delay[selector];
        actor.sounds.delay = delay;
        return delay;
    }
    if ((flags & 0x1000) == 0)
        return 0;
    uint32 delay = actor.sounds.delay;
    if (delay != 0)
    {
        uint32 result = delay - 1;
        actor.sounds.delay = result;
        return result;
    }
    uint32 sound = effect.sound[selector];
    uint32 pitch = (uint32)effect.pitch[selector];
    uint32 volume = effect.volume[selector];
    uint32 radius = (uint32)effect.radius[selector];
    uint32 result = actor.PlaySpatialSound(sound, pitch, volume, radius);
    actor.sounds.delayed_handle = result;
    if (result != 0)
    {
        flags = actor.event_flags;
        result = ((flags | 0x10000) & 0xffffefff) ^ 0x40000;
        actor.event_flags = result;
    }
    return result;
}

uint32 ObjectSoundRecord::UpdateIntermittentObjectSound(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003dc08, "SLUS_008.06");
    const TimedSound &effect = As<TimedSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x2000) != 0)
    {
        uint32 handle = actor.sounds.timed_handle;
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
        {
            flags = actor.event_flags;
            actor.event_flags = flags & 0xffffdfff;
        }
        else
        {
            handle = actor.sounds.timed_handle;
            if (audio_state.IsEffectHandlePlaying(handle) != 0)
            {
                flags = actor.event_flags;
                if ((flags & 0x8000) == 0)
                    actor.event_flags = flags | 0x8000;
                else
                {
                    actor.event_flags = flags & 0xffff7fff;
                    uint32 radius = (uint32)effect.trigger.radius;
                    uint32 pitch = (uint32)actor.sounds.pitch;
                    uint32 volume = (uint32)actor.sounds.volume;
                    handle = actor.sounds.timed_handle;
                    if (actor.UpdateSpatialSound(handle, pitch, volume, radius) == 0)
                    {
                        flags = actor.event_flags;
                        handle = actor.sounds.timed_handle;
                        actor.event_flags = flags & 0xffffdfff;
                        audio_state.StopEffect(handle);
                        actor.sounds.timed_handle = 0;
                    }
                }
            }
        }
    }
    sint32 timer = actor.sounds.timer;
    uint32 unsigned_timer = (uint16)actor.sounds.timer;
    uint32 result = unsigned_timer - 1;
    if (timer != 0)
    {
        actor.sounds.timer = (sint16)(result);
        return result;
    }
    uint32 handle = actor.sounds.timed_handle;
    result = audio_state.FindQueuedEffectHandle(handle);
    if (result != 0)
        return result;
    uint32 threshold = effect.delay_range;
    if (threshold >= 0x2711)
    {
        uint32 sound = effect.trigger.sound;
        result = audio_state.CountPlayingEffects(sound);
        threshold = effect.delay_range - 0x2710;
        result = (sint32)result < (sint32)threshold ? 1 : 0;
        if (result == 0)
            return result;
    }
    flags = actor.event_flags;
    uint32 updated_flags = flags | 0x4000;
    if ((flags & 0x4000) != 0)
    {
        uint32 volume = effect.trigger.volume;
        actor.sounds.volume = (sint16)(volume);
        if (effect.trigger.volume_range != 0)
        {
            result = secondary_game_random.Next();
            uint32 divisor = effect.trigger.volume_range << 1;
            uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
            uint32 amplitude = effect.trigger.volume_range;
            volume = (uint16)actor.sounds.volume;
            actor.sounds.volume = (sint16)(volume + amplitude - remainder);
        }
        uint32 pitch = effect.trigger.pitch;
        actor.sounds.pitch = (sint16)(pitch);
        if (effect.trigger.pitch_range != 0)
        {
            result = secondary_game_random.Next();
            uint32 amplitude = effect.trigger.pitch_range;
            uint32 divisor = amplitude << 1;
            uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
            pitch = (uint16)actor.sounds.pitch;
            actor.sounds.pitch = (sint16)(pitch + amplitude - remainder);
        }
        uint32 sound = effect.trigger.sound;
        pitch = (uint32)actor.sounds.pitch;
        volume = (uint32)actor.sounds.volume;
        uint32 radius = (uint32)effect.trigger.radius;
        result = actor.PlaySpatialSound(sound, pitch, volume, radius);
        actor.sounds.timed_handle = result;
        if (result == 0)
            return result;
        updated_flags = actor.event_flags | 0x2000;
    }
    actor.event_flags = updated_flags;
    result = effect.delay_range;
    uint32 delay = effect.delay;
    if (result != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = effect.delay_range;
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        delay += amplitude - remainder;
    }
    actor.sounds.timer = (sint16)(delay);
    return result;
}

uint32 ObjectSoundRecord::UpdateRepeatingObjectSound(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003de64, "SLUS_008.06");
    const TimedSound &effect = As<TimedSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x2000) != 0)
    {
        uint32 handle = actor.sounds.timed_handle;
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
        {
            flags = actor.event_flags;
            actor.event_flags = flags & 0xffffdfff;
        }
        else
        {
            handle = actor.sounds.timed_handle;
            if (audio_state.IsEffectHandlePlaying(handle) != 0)
            {
                flags = actor.event_flags;
                if ((flags & 0x8000) == 0)
                    actor.event_flags = flags | 0x8000;
                else
                {
                    actor.event_flags = flags & 0xffff7fff;
                    uint32 radius = (uint32)effect.trigger.radius;
                    uint32 pitch = (uint32)actor.sounds.pitch;
                    uint32 volume = (uint32)actor.sounds.volume;
                    handle = actor.sounds.timed_handle;
                    if (actor.UpdateSpatialSound(handle, pitch, volume, radius) == 0)
                    {
                        flags = actor.event_flags;
                        handle = actor.sounds.timed_handle;
                        actor.event_flags = flags & 0xffffdfff;
                        audio_state.StopEffect(handle);
                        actor.sounds.timed_handle = 0;
                    }
                }
            }
        }
    }
    sint32 timer = actor.sounds.timer;
    uint32 unsigned_timer = (uint16)actor.sounds.timer;
    uint32 result = unsigned_timer - 1;
    if (timer != 0)
    {
        actor.sounds.timer = (sint16)(result);
        return result;
    }
    uint32 threshold = effect.delay_range;
    if (threshold >= 0x2711)
    {
        uint32 sound = effect.trigger.sound;
        result = audio_state.CountPlayingEffects(sound);
        threshold = effect.delay_range - 0x2710;
        result = (sint32)result < (sint32)threshold ? 1 : 0;
        if (result == 0)
            return result;
    }
    uint32 handle = actor.sounds.timed_handle;
    result = audio_state.FindQueuedEffectHandle(handle);
    if (result != 0)
        return result;
    uint32 volume = effect.trigger.volume;
    actor.sounds.volume = (sint16)(volume);
    if (effect.trigger.volume_range != 0)
    {
        result = secondary_game_random.Next();
        uint32 divisor = effect.trigger.volume_range << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        uint32 amplitude = effect.trigger.volume_range;
        volume = (uint16)actor.sounds.volume;
        actor.sounds.volume = (sint16)(volume + amplitude - remainder);
    }
    uint32 pitch = effect.trigger.pitch;
    actor.sounds.pitch = (sint16)(pitch);
    if (effect.trigger.pitch_range != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = effect.trigger.pitch_range;
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        pitch = (uint16)actor.sounds.pitch;
        actor.sounds.pitch = (sint16)(pitch + amplitude - remainder);
    }
    uint32 sound = effect.trigger.sound;
    pitch = (uint32)actor.sounds.pitch;
    volume = (uint32)actor.sounds.volume;
    uint32 radius = (uint32)effect.trigger.radius;
    result = actor.PlaySpatialSound(sound, pitch, volume, radius);
    actor.sounds.timed_handle = result;
    if (result == 0)
        return result;
    flags = actor.event_flags;
    actor.event_flags = flags | 0x2000;
    result = effect.delay_range;
    uint32 delay = effect.delay;
    if (result != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = effect.delay_range;
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        delay += amplitude - remainder;
    }
    actor.sounds.timer = (sint16)(delay);
    return result;
}

uint32 ObjectSoundRecord::UpdateAlternatingIntermittentSound(ObjectRenderState &actor) const
{
    FUNCTION_MARKER(0x8003e0ac, "SLUS_008.06");
    const RandomSound &effect = As<RandomSound>();
    uint32 flags = actor.event_flags;
    if ((flags & 0x2000) != 0)
    {
        uint32 handle = actor.sounds.timed_handle;
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
        {
            flags = actor.event_flags;
            actor.event_flags = flags & 0xffffdfff;
        }
        else
        {
            handle = actor.sounds.timed_handle;
            if (audio_state.IsEffectHandlePlaying(handle) != 0)
            {
                flags = actor.event_flags;
                if ((flags & 0x8000) == 0)
                    actor.event_flags = flags | 0x8000;
                else
                {
                    actor.event_flags = flags & 0xffff7fff;
                    uint32 radius = (uint32)effect.radius;
                    uint32 pitch = (uint32)actor.sounds.pitch;
                    uint32 volume = (uint32)actor.sounds.volume;
                    handle = actor.sounds.timed_handle;
                    if (actor.UpdateSpatialSound(handle, pitch, volume, radius) == 0)
                    {
                        flags = actor.event_flags;
                        handle = actor.sounds.timed_handle;
                        actor.event_flags = flags & 0xffffdfff;
                        audio_state.StopEffect(handle);
                        actor.sounds.timed_handle = 0;
                    }
                }
            }
        }
    }
    sint32 timer = actor.sounds.timer;
    uint32 unsigned_timer = (uint16)actor.sounds.timer;
    uint32 result = unsigned_timer - 1;
    if (timer != 0)
    {
        actor.sounds.timer = (sint16)(result);
        return result;
    }
    uint32 handle = actor.sounds.timed_handle;
    result = audio_state.FindQueuedEffectHandle(handle);
    if (result != 0)
        return result;
    flags = actor.event_flags;
    uint32 updated_flags = flags | 0x4000;
    if ((flags & 0x4000) != 0)
    {
        uint32 volume = effect.volume;
        actor.sounds.volume = (sint16)(volume);
        if (effect.volume_range != 0)
        {
            result = secondary_game_random.Next();
            uint32 divisor = effect.volume_range << 1;
            uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
            uint32 amplitude = effect.volume_range;
            volume = (uint16)actor.sounds.volume;
            actor.sounds.volume = (sint16)(volume + amplitude - remainder);
        }
        uint32 pitch = effect.pitch;
        actor.sounds.pitch = (sint16)(pitch);
        if (effect.pitch_range != 0)
        {
            result = secondary_game_random.Next();
            uint32 amplitude = effect.pitch_range;
            uint32 divisor = amplitude << 1;
            uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
            pitch = (uint16)actor.sounds.pitch;
            actor.sounds.pitch = (sint16)(pitch + amplitude - remainder);
        }
        result = secondary_game_random.Next();
        pitch = (uint32)actor.sounds.pitch;
        volume = (uint32)actor.sounds.volume;
        uint32 sound = effect.sounds[result % 7];
        uint32 radius = (uint32)effect.radius;
        result = actor.PlaySpatialSound(sound, pitch, volume, radius);
        actor.sounds.timed_handle = result;
        if (result == 0)
            return result;
        updated_flags = actor.event_flags | 0x2000;
    }
    actor.event_flags = updated_flags;
    result = effect.delay_range;
    uint32 delay = effect.delay;
    if (result != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = effect.delay_range;
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        delay += amplitude - remainder;
    }
    actor.sounds.timer = (sint16)(delay);
    return result;
}

typedef uint32 (ObjectSoundRecord::*ObjectSoundHandler)(ObjectRenderState &actor) const;
static const ObjectSoundHandler sound_handlers[9] = {&ObjectSoundRecord::PlayObjectSoundMask0x200, &ObjectSoundRecord::PlayObjectSoundMask0x400, &ObjectSoundRecord::PlayObjectSoundMask0x400000, &ObjectSoundRecord::UpdateDelayedObjectSound, &ObjectSoundRecord::UpdateIntermittentObjectSound, &ObjectSoundRecord::UpdateRepeatingObjectSound, &ObjectSoundRecord::UpdateAlternatingDelayedSound, &ObjectSoundRecord::UpdateAlternatingIntermittentSound, &ObjectSoundRecord::PlayObjectSoundMask0x100000};

uint32 ObjectRenderState::UpdateObjectSounds()
{
    FUNCTION_MARKER(0x8003d390, "SLUS_008.06");
    uint32 initial_flags = this->event_flags;
    uint32 pending = initial_flags & 0x200;
    uint32 result = game_progress.game_flags & 0x10000;
    if (result != 0)
        return result;
    result = this->render_flags & 0x800;
    if (result != 0)
        return result;
    bool delay = this->sounds.cooldown != 0;
    if (!delay)
    {
        uint32 desc = this->resource;
        delay = level_res.Resource(desc)->sound_effects == 0;
    }
    if (delay)
    {
        uint32 timer = (uint16)this->sounds.cooldown;
        this->sounds.cooldown = (sint16)(timer - 1);
        result = this->event_flags & 0xfffff1ff;
        this->event_flags = result;
        return result;
    }
    uint32 index = 0;
    do
    {
        uint32 desc = this->resource;
        uint32 effects = level_res.Resource(desc)->sound_effects;
        result = effects + (index << 2);
        uint32 effect = SoundTableEntry(effects, result);
        if (effect == 0)
            break;
        const ObjectSoundRecord rec(effect);
        uint32 type = rec.As<uint16>() & 0xf;
        ObjectSoundHandler callback = type < 9 ? sound_handlers[type] : 0;
        ++index;
        if (callback != 0)
            (rec.*callback)(*this);
        else
            IgnoreUnknownSoundRecord();
        result = index < 4;
    } while (result != 0);
    if (pending == 0)
        return result;
    result = this->event_flags & 0x200;
    if (result == 0)
        return result;
    audio_state.PlayDefaultEffect(0x810, 0);
    result = this->event_flags & 0xfffffdff;
    this->event_flags = result;
    return result;
}

uint32 ObjectRenderState::PlayAnimationSounds() const
{
    FUNCTION_MARKER(0x8003e314, "SLUS_008.06");
    uint32 result = game_progress.game_flags & 0x10000;
    if (result != 0)
        return result;
    result = this->render_flags & 0x800;
    if (result != 0)
        return result;
    result = this->resource;
    uint32 event_tables = level_res.Resource(result)->anim_sounds;
    if (event_tables == 0)
        return result;
    uint32 animation = this->pose.animation;
    result = event_tables + (animation << 2);
    const PlayerAsset &asset = player_lifecycle.asset;
    uint32 events;
    // the costume follower shares the live sound table
    if (asset.file.data && event_tables == asset.resource.desc.resource.anim_sounds)
    {
        if (animation >= 83)
            abort();
        events = asset.resource.anim_sounds[animation];
    }
    else
        events = SoundTableEntry(event_tables, result);
    if (events == 0)
        return result;
    const ObjectSlot *player = game_progress.level_bindings.player;
    bool is_player = player && this == &player->state.render;
    const ObjectSoundRecord rec(events);
    const AnimationSoundHeader &track = rec.As<AnimationSoundHeader>();
    result = track.count;
    if (result == 0)
        return result;
    uint32 index = 0;
    do
    {
        const AnimationSoundKey &key = rec.Key(index);
        uint32 event_key = key.frame;
        sint32 cur_key = this->pose.frame;
        if ((sint32)event_key == cur_key)
        {
            uint32 sound;
            bool emit = true;
            if (is_player)
            {
                uint32 original_sound = key.sound;
                if (original_sound == 0x812)
                {
                    bool on_surface = surface.Present();
                    if (!on_surface && floor_face.Empty())
                        emit = false;
                    else
                    {
                        uint32 face_flags = on_surface ? TerrainMaterial() : floor_face.Material();
                        sint32 replacement = game_progress.level_bindings.Level().SurfaceMaterial(face_flags).footstep_sound;
                        sound = replacement == 0 ? 0x812 : (uint32)replacement & 0xffff;
                    }
                }
                else
                    sound = key.sound;
            }
            else
                sound = key.sound;
            if (emit)
            {
                sint32 pitch = key.pitch;
                uint32 volume = key.volume;
                sint32 radius = track.radius;
                this->PlaySpatialSound(sound, (uint32)pitch, volume, (uint32)radius);
            }
        }
        uint32 count = track.count;
        ++index;
        result = index < count;
    } while (result != 0);
    return result;
}

uint32 ObjectRenderState::PlaySpatialSound(uint32 sound, uint32 pitch, uint32 volume, uint32 radius) const
{
    FUNCTION_MARKER(0x8003E518, "SLUS_008.06");
    SpatialMix mix;
    if (!ComputeSpatialMix(*this, pitch, volume, radius, mix))
        return 0;
    return audio_state.PlayEffect(sound & 0xffff, mix.gain, mix.pan, (uint32)mix.pitch);
}

uint32 ObjectRenderState::UpdateSpatialSound(uint32 handle, uint32 pitch, uint32 volume, uint32 radius) const
{
    FUNCTION_MARKER(0x8003E7E4, "SLUS_008.06");
    SpatialMix mix;
    if (!ComputeSpatialMix(*this, pitch, volume, radius, mix))
        return 0;
    return audio_state.UpdateEffect(handle, mix.gain, mix.pan, (uint32)mix.pitch);
}

uint32 SoundEffectState::UpdatePlayback(const ObjectRenderState *owner, uint32 request)
{
    FUNCTION_MARKER(0x80039F5C, "SLUS_008.06");
    uint32 handle = this->handle;
    bool create = handle == 0 && request != 0;
    if (handle != 0)
    {
        uint32 flags = this->flags;
        if ((flags & 1) != 0)
        {
            uint32 playing = audio_state.FindQueuedEffectHandle(handle);
            create = playing == 0 && request != 0;
            if (!create)
                handle = this->handle;
        }
        if (!create)
        {
            if (audio_state.IsEffectHandlePlaying(handle) == 0)
                return 0;
            uint32 updated;
            if (owner != 0)
            {
                uint32 radius = (uint32)(sint16)this->radius;
                uint32 pitch = (uint32)(sint16)this->pitch;
                uint32 volume = (uint32)(sint16)this->volume;
                handle = this->handle;
                updated = owner->UpdateSpatialSound(handle, pitch, volume, radius);
            }
            else
            {
                handle = this->handle;
                uint32 volume = this->volume;
                uint32 pitch = (uint32)(sint16)this->pitch;
                updated = audio_state.UpdateEffect(handle, volume, 0x40, pitch);
            }
            if (updated == 0 || request == 0)
            {
                handle = this->handle;
                audio_state.StopEffect(handle);
                this->handle = 0;
            }
            return 0;
        }
    }
    if (!create)
        return 0;
    if (owner != 0)
    {
        uint32 sound = this->sound;
        uint32 pitch = (uint32)(sint16)this->pitch;
        uint32 volume = (uint32)(sint16)this->volume;
        uint32 radius = (uint32)(sint16)this->radius;
        handle = owner->PlaySpatialSound(sound, pitch, volume, radius);
    }
    else
    {
        uint32 sound = this->sound;
        uint32 volume = this->volume;
        uint32 pitch = (uint32)(sint16)this->pitch;
        handle = audio_state.PlayEffect(sound, volume, 0x40, pitch);
    }
    this->handle = handle;
    return 1;
}

uint32 SoundEffectState::StopPlayback(uint32 idle_result)
{
    FUNCTION_MARKER(0x8003a114, "SLUS_008.06");
    uint32 handle = this->handle;
    if (handle == 0)
        return idle_result;
    uint32 result = audio_state.StopEffect(handle);
    this->handle = 0;
    return result;
}
