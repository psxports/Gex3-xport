#include <stdlib.h>

#include "audio_state.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "voice_stream.h"
#include "psx.h"
#include "psx_spu.h"

AudioState audio_state;

void AudioState::Initialize()
{
    mixer_started = false;
    AudioMixer empty = {0};
    mixer_storage = empty;
    SequenceEvent initial_event = {0};
    decoded_event = initial_event;
    sound_bank.Clear();
}

SequenceBank *AudioState::BankAt(uint32 index)
{
    index &= 0xffff;
    if (index >= AudioMixer::bank_capacity || index >= mixer_storage.bank_count)
        return 0;
    return &mixer_storage.banks[index];
}

uint32 SequenceBank::ReturnToken() const
{
    return AudioState::buffer_base + AudioState::BufferBytes(index);
}

bool AudioState::IsBankVolumeSource(const uint8 *source) const
{
    return source == &mixer_storage.sound_volume || source == &mixer_storage.sequence_volume;
}

const VoicePitchTable AudioState::pitch_table = {
    {128, 135, 143, 152, 161, 170, 181, 191, 203, 215, 228, 241, 256, 271, 287, 304, 322, 341, 362, 383, 406, 430, 456, 483, 512, 542, 574, 608, 645, 683, 724, 767, 812, 861, 912, 966, 1024, 1084, 1149, 1217, 1290, 1366, 1448, 1534, 1625, 1722, 1824, 1933, 2048, 2169, 2298, 2435, 2580, 2733, 2896, 3068, 3250, 3444, 3649, 3866, 4096, 4339, 4597, 4870, 5160, 5467, 5792, 6137, 6501, 6888, 7298, 7732, 8192, 8679, 9195, 9741, 10321, 10935, 11585, 12274, 13003, 13777, 14596, 15464, 16383, 0},
    {4587, 5242, 5898, 5898, 5898, 7208, 6553, 7864, 7864, 8519, 8519, 9830, 9830, 10485, 11141, 11796, 12451, 13762, 13762, 15073, 15728, 17039, 17694, 19005, 19660, 20971, 22282, 24248, 24903, 26869, 28180, 29491, 32112, 33423, 35389, 38010, 39321, 42598, 44564, 47841, 49807, 53739, 56360, 59637, 63569, 66846, 71434, 75366, 79298, 84541, 89784, 95027, 100270, 106823, 112721, 119275, 127139, 134348, 142213, 150732, 159252, 169082, 178913, 190054, 201195, 212992, 226099, 238551, 253624, 268697, 284426, 301465, 319160, 338165, 357826, 380108, 402391, 425984, 451543, 477757, 507248, 536739, 568852, 602931, 0},
    {7, 8, 9, 9, 9, 11, 10, 12, 12, 13, 13, 15, 15, 16, 17, 18, 19, 21, 21, 23, 24, 26, 27, 29, 30, 32, 34, 37, 38, 41, 43, 45, 49, 51, 54, 58, 60, 65, 68, 73, 76, 82, 86, 91, 97, 102, 109, 115, 121, 129, 137, 145, 153, 163, 172, 182, 194, 205, 217, 230, 243, 258, 273, 290, 307, 325, 345, 364, 387, 410, 434, 460, 487, 516, 546, 580, 614, 650, 689, 729, 774, 819, 868, 920, 0, 0}
};

bool VoicePitchTable::Locate(const SoundTone &tone, uint32 note, uint32 bend, PitchPosition &position) const
{
    sint32 delta = tone.bend_range ? (sint16)(bend - 0x2000) : 0;
    position.step = tone.bend_range ? 0x2000 / tone.bend_range : 1;
    position.remainder = delta % position.step;
    sint32 whole = delta / position.step;
    position.index = (note + 60 - tone.base_note + (uint32)whole) & 0xffff;
    return position.index < sizeof(coefficient) / sizeof(coefficient[0]);
}

uint32 VoicePitchTable::Tuned(uint32 index, uint8 tuning) const
{
    uint32 scaled = coefficient[index] * 100;
    if (tuning & 0x80)
        return base[index] - ((scaled * (0x100 - tuning)) >> 23);
    return base[index] + ((scaled * tuning) >> 23);
}

uint32 VoicePitchTable::Bent(const PitchPosition &position, uint8 tuning) const
{
    sint32 interpolation = slope[position.index] * position.remainder / position.step;
    return Tuned(position.index, tuning) + (uint32)interpolation;
}

static void SetSpuMasterVolume(uint32 left, uint32 right)
{
    SpuCommonAttr attribute = {0};
    attribute.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attribute.mvol.left = (sint16)(left & 0x7fff);
    attribute.mvol.right = (sint16)(right & 0x7fff);
    SpuSetCommonAttr(&attribute);
}

void AudioState::FadeOutLevel()
{
    FUNCTION_MARKER(0x8002e43c, "SLUS_008.06");
    if (!mixer_started)
        return;
    EnterGameCriticalSection();
    SpuSetKey(0, 0xfffffe);
    for (uint32 index = 0; index < AudioMixer::bank_capacity; ++index)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            continue;
        bank->status = 0;
        bank->read_idx = 0;
        bank->write_idx = 0;
        bank->queued = 0;
    }
    for (uint32 index = 0; index < 0x18; ++index)
    {
        AudioVoice *voice = &Mixer().voices[index];
        if ((voice->flags & 1) == 0)
        {
            voice->owner = (uint8)0xff;
            voice->handle = 0;
        }
    }
    ExitGameCriticalSection();
    uint32 mode = ReverbMode();
    SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    uint32 volume = game_progress.sound.master_volume;
    uint32 last_bit = 0;
    while (volume != 0)
    {
        uint32 bit = volume & 0x80;
        uint32 product = volume * volume;
        if (bit != last_bit)
        {
            uint32 delay = product;
            bool repeat;
            do
            {
                ++delay;
                repeat = delay < 0x14;
                delay += product;
            } while (repeat);
            last_bit = volume & 0x80;
            SetSpuMasterVolume(volume, volume);
        }
        --volume;
    }
    SetSpuMasterVolume(0, 0);
}

uint32 AudioState::StartGameAudio()
{
    FUNCTION_MARKER(0x8003eb30, "SLUS_008.06");
    StartMixer(1);
    game_progress.sound.master_volume = 0x3fff;
    SetSequenceVolumeOption(0x68);
    SetSoundVolumeOption(0x74);
    SetVoiceVolumeOption(0x68);
    game_progress.sound.effects_enabled = (uint8)(1);
    game_progress.sound.music_enabled = (uint8)(1);
    game_progress.sound.voice_enabled = (uint8)(1);
    game_progress.sound.active = (uint8)(0);
    return SetBankVolumeSource(1, 1);
}

uint32 AudioState::SetSequenceVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ede8, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.music_volume;
    }
    game_progress.sound.music_volume = volume;
    return SetSequenceVolume(volume & 0xffff);
}

uint32 AudioState::SetSoundVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ee30, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.effect_volume;
    }
    game_progress.sound.effect_volume = volume;
    return SetSoundVolume(volume & 0xffff);
}

uint32 AudioState::SetVoiceVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ee78, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.voice_volume;
    }
    uint32 enabled = (sint32)volume > 0 ? 1 : 0;
    game_progress.sound.voice_volume = volume;
    game_progress.sound.voice_enabled = (uint8)(enabled);
    return enabled;
}

uint32 AudioState::ResetLevelAudio()
{
    FUNCTION_MARKER(0x8003ef1c, "SLUS_008.06");
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    EnqueueStopAll();
    ClearSequences();
    ClearBankReverb();
    return ClearVoicePause();
}

uint32 AudioState::BufferBytes(uint16 bank_count)
{
    FUNCTION_MARKER(0x80048344, "SLUS_008.06");
    return bank_start + (uint32)bank_count * bank_stride;
}

uint32 AudioState::StartMixer(uint16 timer_mode)
{
    FUNCTION_MARKER(0x80048368, "SLUS_008.06");
    EnterGameCriticalSection();
    sound_bank.Clear();
    mixer_started = true;
    AudioMixer empty = {0};
    mixer_storage = empty;
    SpuInit();
    SpuCommonAttr attributes = {0};
    attributes.mask = 0x0f;
    SpuSetCommonAttr(&attributes);
    spu_native_set_mute(0);
    AudioMixer &mix = mixer_storage;
    for (uint32 index = 0; index < AudioMixer::bank_capacity; ++index)
    {
        SequenceBank &bank = mix.banks[index];
        bank.index = (uint8)index;
        bank.voice_grp = (uint8)(index << 4);
        bank.volume = 0x7f;
        bank.pan = 0x3f;
        bank.sequence_number = 0xff;
        bank.volume_src = &mix.sequence_volume;
        for (uint32 channel = 0; channel < 16; ++channel)
        {
            bank.program[channel] = 0xff;
            bank.program_offset[channel] = 0;
            bank.channel_volume[channel] = 0x7f;
            bank.channel_pan[channel] = 0x3f;
            bank.pitch_bend[channel] = 0x2000;
        }
        bank.sel_idx = (uint8)index;
    }
    mix.sound_serial = 0x3039;
    mix.global_gain = 0x7f;
    mix.bank_count = AudioMixer::bank_capacity;
    mix.timer_mode = (uint8)timer_mode;
    mix.sound_volume = 0x7f;
    mix.sequence_volume = 0x7f;
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        AudioVoice &entry = mix.voices[voice];
        entry.owner = 0xff;
        entry.mask = 1u << voice;
        entry.index = (uint8)voice;
    }
    uint32 timer = mix.timer_mode;
    mix.key_off = 0;
    mix.key_on = 0;
    mix.reverb = 0;
    if (timer < 4)
    {
        timer = mix.timer_mode;
        uint32 period = AudioTimerPeriod(timer);
        audio_field_clock.InstallEvent(period);
    }
    Mixer().flags = 0;
    ExitGameCriticalSection();
    return 0;
}

uint32 AudioState::ResetCommon()
{
    FUNCTION_MARKER(0x80048648, "SLUS_008.06");
    Mixer().master_volume = 0;
    SpuCommonAttr attributes = {0};
    attributes.mask = 0x3fcf;
    SpuSetCommonAttr(&attributes);
    return 0;
}

uint32 AudioState::SetMasterVolume(uint32 volume)
{
    FUNCTION_MARKER(0x800486ac, "SLUS_008.06");
    Mixer().master_volume = (uint16)volume;
    uint32 signed_volume = (uint32)(sint32)(sint16)(volume & 0xffff);
    SetSpuMasterVolume(signed_volume, signed_volume);
    return 0;
}

uint32 AudioState::ScheduleMasterFade(uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x800486e0, "SLUS_008.06");
    Mixer().master_step = (uint16)step;
    Mixer().master_target = (uint16)target;
    return 0;
}

uint32 AudioState::SetSoundVolume(uint32 volume)
{
    FUNCTION_MARKER(0x80048700, "SLUS_008.06");
    Mixer().sound_volume = (uint8)volume;
    return 0;
}

uint32 AudioState::SetSequenceVolume(uint32 volume)
{
    FUNCTION_MARKER(0x80048718, "SLUS_008.06");
    Mixer().sequence_volume = (uint8)volume;
    if (Mixer().bank_count != 0)
    {
        uint32 index = 0;
        uint32 count;
        do
        {
            SequenceBank *bank = BankAt(index);
            ++index;
            if (bank)
                UpdateBankVolume(bank);
            count = Mixer().bank_count;
        } while ((index & 0xffff) < count);
    }
    return 0;
}

uint32 AudioState::SetBankVolumeSource(uint32 bank, uint32 selector)
{
    FUNCTION_MARKER(0x800487a0, "SLUS_008.06");
    SequenceBank *target = BankAt(bank);
    if (!target)
        return 0;
    selector &= 0xffff;
    if (selector == 0)
        target->volume_src = mixer_started ? &mixer_storage.sequence_volume : 0;
    else if (selector == 1)
        target->volume_src = mixer_started ? &mixer_storage.sound_volume : 0;
    return 0;
}

uint32 AudioState::Shutdown()
{
    EnterGameCriticalSection();
    audio_field_clock.Stop();
    uint32 event = audio_field_clock.Event();
    DisableEvent((sint32)event);
    event = audio_field_clock.Event();
    CloseEvent((sint32)event);
    uint32 flags = Mixer().flags;
    Mixer().flags = (uint16)(flags | 2);
    ExitGameCriticalSection();
    SpuSetKey(0, 0x00ffffff);
    uint32 mode = ReverbMode();
    SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    SpuQuit();
    sound_bank.Clear();
    mixer_started = false;
    return 0;
}

uint32 AudioState::ReleaseBankVoices(uint32 index)
{
    FUNCTION_MARKER(0x800496bc, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 released = 0;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        uint32 voice_flags = entry->owner;
        uint32 bank_flags = bank->voice_grp;
        if ((voice_flags & 0xf0) == bank_flags)
        {
            uint32 bit = entry->mask;
            uint32 flags = entry->flags;
            entry->owner = (uint8)0xff;
            released |= bit;
            entry->flags = (uint16)(flags | 2);
        }
        ++voice;
    } while (voice < 0x18);
    if (released != 0)
    {
        uint32 pending = mix.key_off;
        mix.key_off = pending | released;
        pending = mix.key_on;
        mix.key_on = pending & ~released;
    }
    return 0;
}

uint32 AudioState::MuteChannels(uint32 index, uint32 mask)
{
    FUNCTION_MARKER(0x80049810, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 sel = mask & 0xffff;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    uint32 flags = bank->muted_channels;
    bank->muted_channels = (uint16)(flags | mask);
    uint32 voices = 0;
    for (uint32 channel = 0; channel < 16; ++channel)
    {
        if (((sel >> channel) & 1) == 0)
            continue;
        for (uint32 voice_idx = 0; voice_idx < 24; ++voice_idx)
        {
            AudioVoice *voice = &mix.voices[voice_idx];
            uint32 bank_flags = bank->voice_grp;
            uint32 voice_flags = voice->owner;
            if (voice_flags == (bank_flags | channel))
            {
                uint32 voice_mask = voice->mask;
                voice->owner = (uint8)0xff;
                voices |= voice_mask;
            }
        }
    }
    if (voices != 0)
    {
        flags = mix.key_off;
        mix.key_off = flags | voices;
        flags = mix.key_on;
        mix.key_on = flags & ~voices;
    }
    return 0;
}

uint32 AudioState::SetTickPaused(uint32 paused)
{
    FUNCTION_MARKER(0x80049a18, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    if ((paused & 0xffff) != 0)
        flags |= 2;
    else
        flags &= 0xfffd;
    Mixer().flags = (uint16)flags;
    return 0;
}

uint32 AudioState::PauseVoices()
{
    FUNCTION_MARKER(0x80049a60, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    if ((flags & 8) != 0)
        return 0;
    Mixer().flags = (uint16)(flags | 0xc);
    for (uint32 index = 0; index < 24; ++index)
    {
        AudioVoice *voice = &Mixer().voices[index];
        flags = voice->flags;
        if ((flags & 1) != 0)
            continue;
        voice->flags = (uint16)(flags & 0xfffd);
        SpuVoiceAttr attributes = {0};
        attributes.voice = 1 << index;
        attributes.mask = SPU_VOICE_PITCH;
        SpuGetVoiceAttr(&attributes);
        Mixer().saved_pitch[index] = attributes.pitch;
        SpuSetVoicePitch((sint32)index, 0);
    }
    return 0;
}

uint32 AudioState::ClearVoicePause()
{
    FUNCTION_MARKER(0x80049b20, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    Mixer().flags = (uint16)(flags & 0xfff3);
    return 0;
}

uint32 AudioState::ResumeVoices()
{
    FUNCTION_MARKER(0x80049b44, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    if ((flags & 8) == 0)
        return 0;
    Mixer().flags = (uint16)(flags & 0xfff3);
    for (uint32 index = 0; index < 24; ++index)
    {
        AudioVoice *voice = &Mixer().voices[index];
        if ((voice->flags & 1) != 0)
            continue;
        if ((voice->flags & 2) != 0)
            continue;
        uint32 pitch = Mixer().saved_pitch[index];
        SpuSetVoicePitch((sint32)index, (uint16)pitch);
    }
    return 0;
}

uint32 AudioState::UpdateChannelVolume(SequenceBank *bank, uint32 channel)
{
    FUNCTION_MARKER(0x8004a184, "SLUS_008.06");
    channel &= 0xffff;
    for (uint32 voice = 0; voice < 0x18; ++voice)
    {
        AudioVoice *entry = &Mixer().voices[voice];
        uint32 bank_flags = bank->voice_grp;
        uint32 channel_flags = entry->owner;
        if (channel_flags == (bank_flags | channel))
        {
            uint32 gain = entry->velocity;
            uint32 left = gain * gain;
            gain = entry->velocity;
            uint32 right = gain * gain;
            uint32 mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                uint32 pan = bank->channel_pan[channel];
                if (pan >= 0x41)
                {
                    uint32 attenuation = (0x7f - pan) & 0xff;
                    uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
                    product *= attenuation;
                    left = (uint32)((sint32)product >> 12) & 0xffff;
                }
                else if (pan < 0x3f)
                {
                    pan = bank->channel_pan[channel];
                    uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
                    product *= pan;
                    right = (uint32)((sint32)product >> 12) & 0xffff;
                }
            }
            const SoundTone *tone = sound_bank.Tone(entry->tone);
            const SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
            if (!tone || !instrument)
                continue;
            gain = tone->gain;
            uint32 squared = gain * gain;
            uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                uint32 pan = tone->pan;
                if (pan >= 0x41)
                {
                    uint32 attenuation = (0x7f - pan) & 0xff;
                    uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
                    product *= attenuation;
                    left = (uint32)((sint32)product >> 12) & 0xffff;
                }
                else if (pan < 0x3f)
                {
                    pan = tone->pan;
                    uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
                    product *= pan;
                    right = (uint32)((sint32)product >> 12) & 0xffff;
                }
            }
            gain = bank->channel_volume[channel];
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            gain = instrument->gain;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            gain = bank->volume;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            const uint8 *source = bank->volume_src;
            if (!IsBankVolumeSource(source))
                continue;
            gain = *source;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
            gain = bank->channel_volume[channel];
            entry->volume = (uint8)gain;
            uint32 pan = bank->channel_pan[channel];
            entry->pan = (uint8)pan;
        }
    }
    return 0;
}

uint32 AudioState::UpdateBankVolume(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004a504, "SLUS_008.06");
    for (uint32 voice = 0; voice < 0x18; ++voice)
    {
        AudioVoice *entry = &Mixer().voices[voice];
        uint32 channel_flags = entry->owner;
        uint32 bank_flags = bank->voice_grp;
        uint32 channel = channel_flags & 0x0f;
        if ((channel_flags & 0xf0) == bank_flags)
        {
            uint32 gain = entry->velocity;
            uint32 left = gain * gain;
            gain = entry->velocity;
            uint32 right = gain * gain;
            uint32 mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                uint32 pan = bank->channel_pan[channel];
                if (pan >= 0x41)
                {
                    uint32 attenuation = (0x7f - pan) & 0xff;
                    uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
                    product *= attenuation;
                    left = (uint32)((sint32)product >> 12) & 0xffff;
                }
                else if (pan < 0x3f)
                {
                    pan = bank->channel_pan[channel];
                    uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
                    product *= pan;
                    right = (uint32)((sint32)product >> 12) & 0xffff;
                }
            }
            const SoundTone *tone = sound_bank.Tone(entry->tone);
            const SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
            if (!tone || !instrument)
                continue;
            gain = tone->gain;
            uint32 squared = gain * gain;
            uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                uint32 pan = tone->pan;
                if (pan >= 0x41)
                {
                    uint32 attenuation = (0x7f - pan) & 0xff;
                    uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
                    product *= attenuation;
                    left = (uint32)((sint32)product >> 12) & 0xffff;
                }
                else if (pan < 0x3f)
                {
                    pan = tone->pan;
                    uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
                    product *= pan;
                    right = (uint32)((sint32)product >> 12) & 0xffff;
                }
            }
            gain = bank->channel_volume[channel];
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            gain = instrument->gain;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            gain = bank->volume;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            const uint8 *source = bank->volume_src;
            if (!IsBankVolumeSource(source))
                continue;
            gain = *source;
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
        }
    }
    return 0;
}

uint32 AudioState::UpdateChannelPitch(SequenceBank *bank, uint32 channel)
{
    FUNCTION_MARKER(0x8004a854, "SLUS_008.06");
    channel &= 0xffff;
    uint32 bend = bank->pitch_bend[channel];
    for (uint32 voice = 0; voice < 0x18; ++voice)
    {
        AudioVoice *entry = &Mixer().voices[voice];
        uint32 grp = bank->voice_grp;
        uint32 owner = entry->owner;
        if (owner == (grp | channel))
        {
            const SoundTone *tone = sound_bank.Tone(entry->tone);
            if (!tone)
                continue;
            uint32 range = tone->bend_range;
            if (range != 0)
            {
                PitchPosition position;
                if (!pitch_table.Locate(*tone, entry->note, bend, position))
                    continue;
                uint32 pitch = pitch_table.Bent(position, tone->tuning);
                SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
            }
        }
    }
    return 0;
}

uint32 AudioState::IsHandlePlaying(uint32 handle)
{
    FUNCTION_MARKER(0x8004bc4c, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        uint32 owner = entry->owner;
        if (owner == 0xd0)
        {
            uint32 state = mix.status[voice];
            if (state != 0 && state != 2)
            {
                uint32 cur_handle = entry->handle;
                if (cur_handle == handle)
                    return 1;
            }
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}

uint32 AudioState::IsSoundPlaying(uint32 sound, uint32 *audio_src)
{
    FUNCTION_MARKER(0x8004bd98, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 audio = MixerToken();
    if (audio_src != 0)
        *audio_src = audio;
    sound &= 0xffff;
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        uint32 owner = entry->owner;
        if (owner == 0xd0)
        {
            uint32 cur_sound = (uint16)entry->handle;
            if (cur_sound == sound)
            {
                uint32 state = mix.status[voice];
                if (state != 0 && state != 2)
                    return 1;
            }
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}

uint32 AudioState::CountPlayingSounds(uint32 sound)
{
    FUNCTION_MARKER(0x8004bee8, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 count = 0;
    sound &= 0xffff;
    for (uint32 index = 0; index < 24; ++index)
    {
        AudioVoice *voice = &mix.voices[index];
        if (voice->owner != 0xd0)
            continue;
        if ((uint16)voice->handle != sound)
            continue;
        uint32 state = mix.status[index];
        if (state != 0 && state != 2)
            ++count;
    }
    return count & 0xffff;
}

uint32 AudioState::MakeSoundHandle(uint32 sound)
{
    FUNCTION_MARKER(0x8004bfbc, "SLUS_008.06");
    uint32 serial = Mixer().sound_serial;
    uint32 next = serial + 1;
    Mixer().sound_serial = (uint16)next;
    if ((next & 0xffff) == 0)
        Mixer().sound_serial = (uint16)(serial + 2);
    serial = Mixer().sound_serial;
    return (serial << 16) | (sound & 0xffff);
}

uint32 AudioState::StartSound(uint32 handle, uint32 volume, uint32 pan, uint32 pitch_val)
{
    FUNCTION_MARKER(0x8004c154, "SLUS_008.06");
    uint32 grp = (handle >> 8) & 0x0f;
    uint32 bank = Mixer().sequence.data;
    const SoundBankHeader *header = sound_bank.Header(bank);
    if (!header)
        return 0;
    uint32 tone_index = header->first_tone[grp];
    uint32 samples = Mixer().sequence.samples;
    uint32 instrument_offset = header->program_offset[grp];
    tone_index = (tone_index + (handle & 0xff)) & 0xffff;
    uint32 tones = Mixer().sequence.tones;
    uint32 tone_address = tones + (tone_index << 4);
    const SoundTone *tone = sound_bank.Tone(tone_address);
    if (!tone)
        return 0;
    sint16 sample_idx = tone->sample_idx;
    uint32 priority = tone->priority;
    uint32 instrument_idx = tone->instrument;
    uint32 note = tone->min_note;
    uint32 instruments = Mixer().sequence.instruments;
    uint32 instrument_address = instruments + ((instrument_idx + instrument_offset) << 3);
    const SoundInstrument *instrument = sound_bank.Instrument(instrument_address);
    uint32 sample;
    if (!instrument || !sound_bank.SampleAddress(samples, sample_idx, sample))
        return 0;
    PitchPosition position;
    if (!pitch_table.Locate(*tone, note, 0x2000, position))
        return 0;
    AudioVoice *voice_entry = AllocateVoice(priority);
    if (voice_entry == 0)
        return 0;
    volume &= 0xff;
    pan &= 0xff;
    uint32 global_gain = Mixer().global_gain;
    uint32 master_gain = Mixer().sound_volume;
    uint32 pitch_offset = (uint32)(sint32)(sint16)pitch_val;
    this->StartInstrumentVoice(tone, sample, instrument, position.index, 0x7f, volume, pan, global_gain, master_gain, voice_entry, pitch_offset);
    voice_entry->handle = handle;
    voice_entry->owner = (uint8)0xd0;
    priority = tone->priority;
    voice_entry->note = (uint8)note;
    voice_entry->priority = (uint8)priority;
    instrument_idx = tone->instrument;
    voice_entry->velocity = (uint8)0x7f;
    voice_entry->program = (uint8)instrument_idx;
    volume &= 0xff;
    voice_entry->volume = (uint8)volume;
    pan &= 0xff;
    voice_entry->instrument = instrument_address;
    voice_entry->tone = tone_address;
    voice_entry->pan = (uint8)pan;
    return pan;
}

uint32 AudioState::StopSound(uint32 handle)
{
    FUNCTION_MARKER(0x8004c2c0, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 released = 0;
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 cur_handle = entry->handle;
            if (cur_handle == handle)
            {
                uint32 state = mix.status[voice];
                if (state != 0 && state != 2)
                {
                    uint32 bit = entry->mask;
                    entry->owner = (uint8)0xff;
                    released |= bit;
                }
            }
        }
        ++voice;
    } while (voice < 0x18);
    uint32 pending = mix.key_off;
    mix.key_off = pending | released;
    pending = mix.key_on;
    uint32 result = pending & ~released;
    mix.key_on = result;
    return result;
}

uint32 AudioState::StopAllSounds()
{
    FUNCTION_MARKER(0x8004c380, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 released = 0;
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 state = mix.status[voice];
            if (state != 0 && state != 2)
            {
                uint32 bit = entry->mask;
                entry->owner = (uint8)0xff;
                released |= bit;
            }
        }
        ++voice;
    } while (voice < 0x18);
    uint32 pending = mix.key_off;
    mix.key_off = pending | released;
    pending = mix.key_on;
    uint32 result = pending & ~released;
    mix.key_on = result;
    return result;
}

uint32 AudioState::UpdateSoundVolumePan(uint32 handle, uint32 volume, uint32 pan)
{
    FUNCTION_MARKER(0x8004c42c, "SLUS_008.06");
    uint32 voice = 0;
    AudioVoice *entry;
    for (;;)
    {
        entry = &Mixer().voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 cur_handle = entry->handle;
            if (cur_handle == handle)
            {
                uint32 state = Mixer().status[voice];
                if (state != 0 && state != 2)
                    break;
            }
        }
        ++voice;
        if (voice >= 0x18)
            return 0;
    }
    uint32 gain = entry->velocity;
    uint32 left = gain * gain;
    gain = entry->velocity;
    uint32 right = gain * gain;
    uint32 mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        pan &= 0xff;
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            pan &= 0xff;
            uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    const SoundTone *tone = sound_bank.Tone(entry->tone);
    const SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
    if (!tone || !instrument)
        return 0;
    gain = tone->gain;
    uint32 squared = gain * gain;
    uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        uint32 pan = tone->pan;
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            pan = tone->pan;
            uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    gain = volume & 0xff;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = volume & 0xff;
    entry->volume = (uint8)gain;
    gain = instrument->gain;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = Mixer().global_gain;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = Mixer().sound_volume;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
    return 0;
}

uint32 AudioState::SetVoiceParameters(uint32 handle, uint32 volume, uint32 pan_val, uint32 pitch_val)
{
    FUNCTION_MARKER(0x8004c78c, "SLUS_008.06");
    uint32 voice = 0;
    AudioVoice *entry;
    for (;;)
    {
        entry = &Mixer().voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 cur_handle = entry->handle;
            if (cur_handle == handle)
            {
                uint32 state = Mixer().status[voice];
                if (state != 0 && state != 2)
                    break;
            }
        }
        ++voice;
        if (voice >= 0x18)
            return 0;
    }
    uint32 gain = entry->velocity;
    uint32 left = gain * gain;
    gain = entry->velocity;
    uint32 right = gain * gain;
    uint32 mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        uint32 pan = pan_val & 0xff;
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            pan = pan_val & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    const SoundTone *tone = sound_bank.Tone(entry->tone);
    const SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
    if (!tone || !instrument)
        return 0;
    gain = tone->gain;
    uint32 squared = gain * gain;
    uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        uint32 pan = tone->pan;
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            pan = tone->pan;
            uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    gain = volume & 0xff;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = volume & 0xff;
    entry->volume = (uint8)gain;
    gain = instrument->gain;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = Mixer().global_gain;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    gain = Mixer().sound_volume;
    squared = gain * gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
    PitchPosition position;
    if (!pitch_table.Locate(*tone, entry->note, 0x2000, position))
        return 0;
    uint32 pitch = pitch_table.Tuned(position.index, tone->tuning);
    uint32 pitch_offset = (uint16)pitch_val;
    SpuSetVoicePitch((sint32)voice, (uint16)((pitch + pitch_offset) & 0xffff));
    return 0;
}

uint32 AudioState::ReserveVoice()
{
    FUNCTION_MARKER(0x8004cbf4, "SLUS_008.06");
    AudioVoice *entry = AllocateVoice(0xff);
    uint32 mask = 0;
    if (entry != 0)
    {
        uint32 flags = entry->flags;
        mask = entry->mask;
        entry->flags = (uint16)(flags | 1);
    }
    return voice_stream.SetVoiceMask(mask);
}

uint32 AudioState::QueueKeyOn(uint32 mask)
{
    FUNCTION_MARKER(0x8004cccc, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 pending = mix.key_on;
    uint32 result = pending | mask;
    mix.key_on = result;
    return result;
}

uint32 AudioState::QueueKeyOff(uint32 mask)
{
    FUNCTION_MARKER(0x8004ccec, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 pending = mix.key_off;
    mix.key_off = pending | mask;
    pending = mix.key_on;
    uint32 result = ~mask;
    mix.key_on = pending & result;
    return result;
}

AudioVoice *AudioState::AllocateVoice(uint32 priority)
{
    FUNCTION_MARKER(0x8004cd20, "SLUS_008.06");
    AudioMixer &mix = Mixer();
    uint32 minimum = 0x7fff;
    AudioVoice *candidate = 0;
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &mix.voices[voice];
        uint32 flags = entry->flags;
        if ((flags & 1) == 0)
        {
            uint32 state = mix.status[voice];
            if (state == 0)
            {
                mix.status[voice] = 1;
                flags = entry->flags;
                entry->flags = (uint16)(flags | 2);
                return entry;
            }
            uint32 cur_priority = entry->priority;
            if (cur_priority < minimum)
            {
                minimum = cur_priority;
                candidate = entry;
            }
        }
        ++voice;
    } while (voice < 0x18);
    if (!candidate || (priority & 0xffff) < minimum)
        return 0;
    uint32 flags = candidate->flags;
    candidate->flags = (uint16)(flags | 2);
    return candidate;
}

uint32 AudioState::SetVoiceEnvelope(uint32 voice, uint32 adsr_1, uint32 adsr_2)
{
    FUNCTION_MARKER(0x8004cde4, "SLUS_008.06");
    uint32 level = adsr_1 & 0x0f;
    uint32 attack_decay_word = adsr_1 & 0xffff;
    uint32 decay = (attack_decay_word >> 4) & 0x0f;
    uint32 attack = (attack_decay_word >> 8) & 0x7f;
    uint32 attack_mode = (adsr_1 & 0x8000) != 0 ? 5 : 1;
    uint32 release = adsr_2 & 0x1f;
    uint32 release_mode = (adsr_2 & 0x20) != 0 ? 7 : 3;
    uint32 sustain = (adsr_2 >> 6) & 0x7f;
    uint32 sustain_mode;
    if ((adsr_2 & 0x4000) != 0)
        sustain_mode = (adsr_2 & 0x8000) != 0 ? 7 : 3;
    else
        sustain_mode = (adsr_2 & 0x8000) != 0 ? 5 : 1;
    return ApplyVoiceEnvelope(voice, attack, decay, sustain, release, level, attack_mode, sustain_mode, release_mode);
}

uint32 AudioState::StartInstrumentVoice(const SoundTone *tone, uint32 sample, const SoundInstrument *instrument, uint32 pitch_idx, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, AudioVoice *voice_entry, uint32 pitch_offset)
{
    FUNCTION_MARKER(0x8004ce8c, "SLUS_008.06");
    volume &= 0xffff;
    pan &= 0xffff;
    global_gain &= 0xffff;
    master_gain &= 0xffff;
    pitch_offset &= 0xffff;
    uint32 left = (gain * gain) & 0xffff;
    uint32 right = left;
    uint32 mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)left * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            uint32 product = (uint32)(sint32)(sint16)left * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    uint32 tone_gain = tone->gain;
    uint32 squared = tone_gain * tone_gain;
    uint32 left_product = (uint32)(sint32)(sint16)left * squared;
    uint32 right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        uint32 tone_pan = tone->pan;
        if (tone_pan >= 0x41)
        {
            uint32 attenuation = (0x7f - tone_pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)right * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (tone_pan < 0x3f)
        {
            tone_pan = tone->pan;
            uint32 product = (uint32)(sint32)(sint16)left * tone_pan;
            product *= tone_pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    squared = volume * volume;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    uint32 instrument_gain = instrument->gain;
    squared = instrument_gain * instrument_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    squared = global_gain * global_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    squared = master_gain * master_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    uint32 voice = voice_entry->index;
    SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
    uint32 pitch = pitch_table.Tuned(pitch_idx, tone->tuning);
    pitch += pitch_offset;
    voice = voice_entry->index;
    SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
    voice = voice_entry->index;
    SpuSetVoiceStartAddr((sint32)voice, sample);
    voice = voice_entry->index;
    uint32 adsr_1 = tone->adsr_1;
    uint32 adsr_2 = tone->adsr_2;
    SetVoiceEnvelope(voice, adsr_1, adsr_2);
    uint32 effect = tone->effect;
    uint32 bit = voice_entry->mask;
    uint32 effects = Mixer().reverb;
    if (effect == 4)
        Mixer().reverb = effects | bit;
    else
        Mixer().reverb = effects & ~bit;
    bit = voice_entry->mask;
    uint32 pending = Mixer().key_on;
    uint32 result = pending | bit;
    Mixer().key_on = result;
    return result;
}

uint32 AudioState::StartInstrumentVoiceBent(const SoundTone *tone, uint32 sample, const SoundInstrument *instrument, const PitchPosition &position, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, AudioVoice *voice_entry)
{
    FUNCTION_MARKER(0x8004d2e0, "SLUS_008.06");
    volume &= 0xffff;
    pan &= 0xffff;
    global_gain &= 0xffff;
    master_gain &= 0xffff;
    uint32 left = (gain * gain) & 0xffff;
    uint32 right = left;
    uint32 mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)left * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            uint32 product = (uint32)(sint32)(sint16)left * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    uint32 tone_gain = tone->gain;
    uint32 squared = tone_gain * tone_gain;
    uint32 left_product = (uint32)(sint32)(sint16)left * squared;
    uint32 right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        uint32 tone_pan = tone->pan;
        if (tone_pan >= 0x41)
        {
            uint32 attenuation = (0x7f - tone_pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)right * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (tone_pan < 0x3f)
        {
            tone_pan = tone->pan;
            uint32 product = (uint32)(sint32)(sint16)left * tone_pan;
            product *= tone_pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    squared = volume * volume;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    uint32 instrument_gain = instrument->gain;
    squared = instrument_gain * instrument_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    squared = global_gain * global_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    squared = master_gain * master_gain;
    left_product = (uint32)(sint32)(sint16)left * squared;
    right_product = (uint32)(sint32)(sint16)right * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    uint32 voice = voice_entry->index;
    SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
    uint32 pitch = pitch_table.Bent(position, tone->tuning);
    voice = voice_entry->index;
    SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
    voice = voice_entry->index;
    SpuSetVoiceStartAddr((sint32)voice, sample);
    voice = voice_entry->index;
    uint32 adsr_1 = tone->adsr_1;
    uint32 adsr_2 = tone->adsr_2;
    SetVoiceEnvelope(voice, adsr_1, adsr_2);
    uint32 effect = tone->effect;
    uint32 bit = voice_entry->mask;
    uint32 effects = Mixer().reverb;
    if (effect == 4)
        Mixer().reverb = effects | bit;
    else
        Mixer().reverb = effects & ~bit;
    bit = voice_entry->mask;
    uint32 pending = Mixer().key_on;
    uint32 result = pending | bit;
    Mixer().key_on = result;
    return result;
}
