#ifndef G3_AUDIO_STATE_H
#define G3_AUDIO_STATE_H

#include "xport.h"
#include "audio_commands.h"
#include "archive_directory.h"
#include <stddef.h>

struct G3SoundBankHeader
{
    uint32 magic;
    uint32 instrument_offset;
    uint16 version;
    uint8 reserved_a;
    uint8 instrument_count;
    uint16 tone_count;
    uint16 sample_count;
    uint8 sequence_count;
    uint8 reserved_11;
    uint16 label_count;
    uint8 reverb_mode;
    uint8 reserved_15;
    sint16 reverb_depth;
    uint8 reserved_18[0x38];
    uint8 program_offset[16];
    uint16 first_tone[16];
};

struct G3SequenceHeader
{
    uint32 magic;
    uint32 tempo;
    uint16 divisor;
    uint16 reserved_a;
};

typedef char G3SoundBankHeaderSize[sizeof(G3SoundBankHeader) == 0x80 ? 1 : -1];
typedef char G3SoundGroupOffset[offsetof(G3SoundBankHeader, program_offset) == 0x50 ? 1 : -1];
typedef char G3SequenceHeaderSize[sizeof(G3SequenceHeader) == 12 ? 1 : -1];

struct G3SoundInstrument
{
    uint8 tone_count[2];
    uint8 first_tone[2];
    uint8 gain;
    uint8 reserved[3];
};

struct G3SoundTone
{
    uint8 priority;
    uint8 instrument;
    uint8 gain;
    uint8 pan;
    uint8 base_note;
    uint8 tuning;
    uint8 min_note;
    uint8 max_note;
    uint8 effect;
    uint8 bend_range;
    uint8 adsr_1[2];
    uint8 adsr_2[2];
    uint8 sample_idx[2];
};

typedef char G3SoundInstrumentSize[sizeof(G3SoundInstrument) == 8 ? 1 : -1];
typedef char G3SoundToneSize[sizeof(G3SoundTone) == 16 ? 1 : -1];

struct G3SoundBank : G3ArchiveFileView
{
    const G3SoundTone *Tone(uint32 address) const;
    const G3SoundBankHeader *Header(uint32 address) const;
    uint32 SequenceAddress(uint32 table, uint16 sequence) const;
    uint32 SampleAddress(uint32 table, sint16 sample_idx) const;
    const G3SoundInstrument *Instrument(uint32 address) const;
};

struct G3AudioVoice
{
    uint32 mask;
    uint32 handle;
    uint8 owner;
    uint8 priority;
    uint8 note;
    uint8 program;
    uint8 reserved_c;
    uint8 velocity;
    uint8 volume;
    uint8 pan;
    uint8 index;
    uint8 reserved_11;
    uint16 flags;
    uint32 tone;
    uint32 instrument;
};

struct G3SequenceBank;

struct G3SequenceBankRef
{
    uint32 address;
    G3SequenceBank *state;

    G3SequenceBank *operator->() const { return state; }
};

struct G3SequenceEvent
{
    uint32 delta;
    uint8 status_byte;
    uint8 arguments[7];

    uint32 Dispatch(G3SequenceBankRef bank, uint32 guest_stack);
    uint32 ResolveArguments(G3SequenceBankRef bank);
    uint32 DispatchController(G3SequenceBankRef bank, uint32 guest_stack);
    uint32 NotifyParameter(G3SequenceBankRef context, uint32 guest_stack);
    uint32 EndSequence(G3SequenceBankRef context, uint32 guest_stack);
    uint32 ChangeProgram(G3SequenceBankRef bank);
    uint32 BendPitch(G3SequenceBankRef bank);
    uint32 SelectBank(G3SequenceBankRef bank);
    uint32 AssignSequence(G3SequenceBankRef bank);
    uint32 StartBank(G3SequenceBankRef bank);
    uint32 SetBankVolume(G3SequenceBankRef bank);
    uint32 AssignVariable();
    uint32 AddVariable();
    uint32 Jump(G3SequenceBankRef bank);
    uint32 JumpIfLess(G3SequenceBankRef bank);
    uint32 SubstituteSecond(G3SequenceBankRef bank);
    uint32 ChangeVolume(G3SequenceBankRef bank);
    uint32 PlayNote(G3SequenceBankRef bank);
    uint32 ChangeTempo(G3SequenceBankRef bank);
    uint32 CopyTempo(G3SequenceBankRef bank);
    uint32 SelectProgramGroup(G3SequenceBankRef bank);
    uint32 ChangePan(G3SequenceBankRef bank);
    uint32 SelectChannel(G3SequenceBankRef bank);
    uint32 StopBank(G3SequenceBankRef context);
    uint32 PauseBank(G3SequenceBankRef context);
    uint32 ResumeBank(G3SequenceBankRef context);
    uint32 SetBankPan(G3SequenceBankRef context);
    uint32 SetChannelVolume(G3SequenceBankRef context);
    uint32 SetChannelPan(G3SequenceBankRef context);
    uint32 EnableChannelUpdates(G3SequenceBankRef context);
    uint32 DisableChannelUpdates(G3SequenceBankRef context);
    uint32 MuteChannel(G3SequenceBankRef context);
    uint32 UnmuteChannel(G3SequenceBankRef context);
    uint32 MuteMask(G3SequenceBankRef context);
    uint32 MuteVariableMask(G3SequenceBankRef context);
    uint32 UnmuteMask(G3SequenceBankRef context);
    uint32 SetChannelProgram(G3SequenceBankRef context);
    uint32 StoreSequenceNumber(G3SequenceBankRef context);
    uint32 StoreTempo(G3SequenceBankRef context);
    uint32 StoreBankStatus(G3SequenceBankRef context);
    uint32 StoreMuteMask(G3SequenceBankRef context);
    uint32 StoreChannelVolume(G3SequenceBankRef context);
    uint32 StoreChannelPan(G3SequenceBankRef context);
    uint32 StoreChannelProgram(G3SequenceBankRef context);
    uint32 StoreBankVolume(G3SequenceBankRef context);
    uint32 StoreBankPan(G3SequenceBankRef context);
    uint32 CopyVariable();
    uint32 SubtractVariable();
    uint32 SetVariableBits();
    uint32 ClearVariableBits();
    uint32 JumpSelectedBank(G3SequenceBankRef context);
    uint32 JumpIfEqual(G3SequenceBankRef context);
    uint32 JumpIfNotEqual(G3SequenceBankRef context);
    uint32 JumpIfGreater(G3SequenceBankRef context);
    uint32 JumpIfLessOrEqual(G3SequenceBankRef context);
    uint32 JumpIfGreaterOrEqual(G3SequenceBankRef context);
    uint32 JumpIfAllBitsSet(G3SequenceBankRef context);
    uint32 JumpIfComplementMatches(G3SequenceBankRef context);
    uint32 SubstituteFirst(G3SequenceBankRef context);
    uint32 SubstituteThird(G3SequenceBankRef context);
    uint32 DispatchStatus(uint32 index, G3SequenceBankRef bank, uint32 guest_stack);
    uint32 DispatchControl(uint32 index, G3SequenceBankRef bank, uint32 guest_stack);
    uint32 DispatchSpecial(uint32 index, G3SequenceBankRef bank, uint32 guest_stack);
};

typedef char G3SequenceEventSize[sizeof(G3SequenceEvent) == 12 ? 1 : -1];

struct G3SequenceBank
{
    uint32 clock;
    uint32 fraction;
    uint32 tick_period;
    uint32 tick_remainder;
    uint16 tick_step;
    uint16 divisor;
    uint32 tempo;
    G3SequenceEvent events[16];
    uint8 write_index;
    uint8 read_index;
    uint16 queued;
    uint32 decode_time;
    uint32 play_time;
    uint32 cursor;
    uint32 selected_bank;
    uint8 selected_index;
    uint8 selected_channel;
    uint16 sequence_number;
    uint8 index;
    uint8 reserved_f1;
    uint16 status;
    uint16 flags;
    uint16 muted_channels;
    uint16 live_channels;
    uint8 volume;
    uint8 pan;
    uint8 running_status;
    uint8 voice_group;
    uint16 reserved_fe;
    uint32 volume_source;
    uint16 reserved_104;
    uint16 pitch_bend[16];
    uint8 program[16];
    uint8 program_offset[16];
    uint8 channel_volume[16];
    uint8 channel_pan[16];
    uint16 reserved_166;
};

typedef char G3SequenceEventOffset[offsetof(G3SequenceBank, events) == 0x18 ? 1 : -1];
typedef char G3SequenceQueueOffset[offsetof(G3SequenceBank, write_index) == 0xd8 ? 1 : -1];
typedef char G3SequenceProgramOffset[offsetof(G3SequenceBank, program) == 0x126 ? 1 : -1];
typedef char G3SequenceBankSize[sizeof(G3SequenceBank) == 0x168 ? 1 : -1];

struct G3SequenceSnapshot
{
    uint16 sequence_number;
    uint16 status;
    uint16 muted_channels;
    uint8 volume;
    uint8 pan;
    uint16 queued;
};

struct G3SequenceTempo
{
    uint32 value;
    uint16 divisor;
};

struct G3SequenceState
{
    uint32 data;
    uint32 instruments;
    uint32 tones;
    uint32 samples;
    uint32 sequences;
    uint32 labels;
    uint32 parameter_callback;
    uint32 end_callback;
    uint32 parameter_owner;
    uint32 end_owner;
    uint8 variables[128];
};

struct G3AudioMixer
{
    uint32 clock;
    uint8 bank_count;
    uint8 timer_mode;
    uint16 master_volume;
    uint16 master_step;
    uint16 master_target;
    uint32 master_callback;
    uint8 sound_volume;
    uint8 sequence_volume;
    uint16 flags;
    uint16 sequence_step;
    uint16 sequence_target;
    uint32 sequence_callback;
    uint32 reserved_1c;
    uint32 bank_addresses[8];
    G3AudioCommandQueue commands;
    uint16 sound_serial;
    uint8 global_gain;
    uint8 reserved_247;
    G3AudioVoice voices[24];
    uint8 status[24];
    uint16 saved_pitch[24];
    uint32 key_off;
    uint32 key_on;
    uint32 reverb;
    G3SequenceState sequence;
    G3SequenceBank banks[4];
};

typedef char G3AudioVoiceSize[sizeof(G3AudioVoice) == 28 ? 1 : -1];
typedef char G3AudioCommandSize[sizeof(G3AudioCommand) == 16 ? 1 : -1];
typedef char G3AudioCommandOffset[offsetof(G3AudioMixer, commands) == 0x40 ? 1 : -1];
typedef char G3AudioSerialOffset[offsetof(G3AudioMixer, sound_serial) == 0x244 ? 1 : -1];
typedef char G3AudioVoicesOffset[offsetof(G3AudioMixer, voices) == 0x248 ? 1 : -1];
typedef char G3SequenceBankOffset[offsetof(G3AudioMixer, banks) == 0x5e4 ? 1 : -1];
typedef char G3AudioMixerSize[sizeof(G3AudioMixer) == 0xb84 ? 1 : -1];

struct G3AudioState
{
    static const uint32 callback_frame = 0x8009b5b8 - 0x30;
    static const uint32 decoded_base = callback_frame + 0x10;
    static const uint32 buffer_base = 0x800a1594;
    uint32 buffer_address;
    G3AudioMixer mixer_storage;
    G3SequenceEvent decoded_event;
    G3SoundBank sound_bank;

    static uint32 AudioOffset(uint32 address, uint32 base)
    {
        uint32 physical = address & 0x1fffffff;
        if (physical < 0x200000 || address - 0x80000000u < 0x800000 || address - 0xa0000000u < 0x800000)
            return (address - base) & 0x1fffff;
        return 0xffffffff;
    }

    static uint32 DecodedOffset(uint32 address)
    {
        return AudioOffset(address, decoded_base);
    }

    static uint32 MixerOffset(uint32 address)
    {
        return AudioOffset(address, buffer_base);
    }

    static bool IsDecodedWord(uint32 address)
    {
        return (address & 3) == 0 && DecodedOffset(address) < sizeof(G3SequenceEvent);
    }

    static bool IsAudioWord(uint32 address)
    {
        return IsDecodedWord(address) || IsMixerWord(address);
    }

    static bool IsMixerWord(uint32 address)
    {
        return (address & 3) == 0 && MixerOffset(address) < sizeof(G3AudioMixer);
    }

    G3AudioMixer &Mixer();
    uint32 SetSequenceVolume(uint32 volume);
    uint32 SetSoundVolume(uint32 volume);
    uint32 SetTickPaused(uint32 paused);
    uint32 ClearVoicePause();
    uint32 SetSequenceVolumeOption(uint32 volume);
    uint32 SetSoundVolumeOption(uint32 volume);
    uint32 SetVoiceVolumeOption(uint32 volume);
    uint32 StartGameAudio();
    uint32 EnqueueSound(uint32 sound, uint32 volume, uint32 pan, uint32 option);
    uint32 EnqueueStopAll();
    uint32 EnqueueVoiceReservation(uint32 callback);
    uint32 EnqueueStreamAttributes();
    uint32 EnqueueVoiceKey(uint32 enabled, uint32 mask);
    uint32 EnqueueStopSound(uint32 handle);
    uint32 EnqueueSoundParameters(uint32 handle, uint32 volume, uint32 pan, uint32 pitch);
    uint32 SetVoiceEnvelope(uint32 voice, uint32 adsr_1, uint32 adsr_2);
    uint32 BankAddress(uint32 index);
    G3SequenceBankRef Bank(uint32 address);
    uint32 BankVolumeGain(const G3SequenceBank &bank) const;
    uint32 pitch_words[171];
    void InitializePitchWords();
    uint32 ReadPitchHalf(uint32 address) const;
    uint32 ReadPitchWord(uint32 address) const;
    void Initialize();
    uint32 BufferBytes(uint16 bank_count);
    uint32 Start(uint16 timer_mode, uint16 bank_count, uint32 buffer);
    uint32 Shutdown();
    uint32 StopAllSounds();
    uint32 ReserveVoice(uint32 callback);
    uint32 ReleaseBankVoices(uint32 index);
    uint32 IsHandlePlaying(uint32 handle);
    uint32 IsSoundPlaying(uint32 sound, uint32 *audio_source);
    uint32 CountPlayingSounds(uint32 sound);
    uint32 PauseVoices();
    uint32 ResumeVoices();
    uint32 MuteChannels(uint32 index, uint32 mask);
    uint32 Tick();
    uint32 UpdateChannelVolume(G3SequenceBankRef bank, uint32 channel);
    uint32 UpdateBankVolume(G3SequenceBankRef bank);
    uint32 QueueKeyOn(uint32 mask);
    uint32 QueueKeyOff(uint32 mask);
    G3AudioVoice *AllocateVoice(uint32 priority);
    uint32 MakeSoundHandle(uint32 sound);
    uint32 StartSound(uint32 handle, uint32 volume, uint32 pan, uint32 pitch_value);
    uint32 StopSound(uint32 handle);
    uint32 UpdateSoundVolumePan(uint32 handle, uint32 volume, uint32 pan);
    uint32 SetVoiceParameters(uint32 handle, uint32 volume, uint32 pan_value, uint32 pitch_value);
    uint32 UpdateChannelPitch(G3SequenceBankRef bank, uint32 channel);
    uint32 StartInstrumentVoice(const G3SoundTone *tone, uint32 sample, const G3SoundInstrument *instrument, uint32 note, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, G3AudioVoice *voice_entry, uint32 pitch_offset);
    uint32 StartInstrumentVoiceBent(const G3SoundTone *tone, uint32 sample, const G3SoundInstrument *instrument, uint32 note, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, G3AudioVoice *voice_entry, uint32 pitch_bend);
    uint32 StartSoundCommand(const G3SequenceEvent &command);
    uint32 StopSoundCommand(const G3SequenceEvent &command);
    uint32 UpdateSoundCommand(const G3SequenceEvent &command);
    uint32 SetBankVolumeSource(uint32 bank, uint32 selector);
    const G3AudioVoice *VoiceRecord(uint32 index);
    uint32 ReadSequenceVariable(uint32 index);
    uint32 SnapshotVoiceStatus(uint8 (&output)[24]);
    static uint32 PackBankMagic(uint32 first, uint32 second, uint32 third, uint32 fourth);
    uint32 ReverbDepth();
    uint32 SequenceCount();
    uint32 ResetSequence(G3SequenceBankRef bank);
    uint32 SeekLabel(G3SequenceBankRef bank, uint32 label);
    uint32 DecodeSequenceEvent(G3SequenceBankRef bank);
    G3SequenceTempo ReadTempo(uint32 sequence);
    uint32 SetTempo(uint32 index, const G3SequenceTempo &parameters);
    uint32 AssignSequence(uint32 sequence, uint32 index);
    G3SequenceSnapshot SnapshotSequence(uint32 index);
    uint32 ClearSequences();
    uint32 EnableSequenceTicks(uint32 index);
    uint32 DisableSequenceTicks(uint32 index);
    uint32 SequenceStatus(uint32 index);
    uint32 PlayScriptSequence(uint32 sequence, uint32 index);
    uint32 StartSequence(uint32 index);
    uint32 StopSequence(uint32 index);
    uint32 PauseSequence(uint32 index);
    uint32 ResumeSequence(uint32 index);
    uint32 UnmuteChannels(uint32 index, uint32 mask);
    uint32 ReverbMode();
    uint32 ResetCommon();
    uint32 SetMasterVolume(uint32 volume);
    uint32 ScheduleMasterFade(uint32 target, uint32 step, uint32 callback);
    uint32 SetVariable(uint32 index, uint32 value);
    uint32 SetScriptVariable(uint32 index, uint32 value);
    uint32 ResetLevelAudio();
    uint32 LoadLevelAudio(const uint8 *filename, uint32 guest_stack);
    uint32 WaitForSampleTransfer();
    uint32 EnableBankReverb();
    uint32 ClearBankReverb();
    uint32 LoadSequenceBank(const G3LoadedArchiveFile &sound);
    uint32 LoadSampleBank(const G3LoadedArchiveFile &sound, const uint8 *samples, uint32 transfer_bytes);
};

extern G3AudioState audio_state;

#endif
