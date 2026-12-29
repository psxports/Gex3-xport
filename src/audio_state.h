#ifndef AUDIO_STATE_H
#define AUDIO_STATE_H

#include <stddef.h>

#include "xport.h"
#include "audio_commands.h"
#include "object_pool.h"
#include "archive_directory.h"

struct SoundBankHeader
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

struct SequenceHeader
{
    uint32 magic;
    uint32 tempo;
    uint16 divisor;
    uint16 reserved_a;
};

typedef char SoundBankHeaderSize[sizeof(SoundBankHeader) == 0x80 ? 1 : -1];
typedef char BankReverbModeOffset[offsetof(SoundBankHeader, reverb_mode) == 0x14 ? 1 : -1];
typedef char SoundGroupOffset[offsetof(SoundBankHeader, program_offset) == 0x50 ? 1 : -1];
typedef char SequenceHeaderSize[sizeof(SequenceHeader) == 12 ? 1 : -1];

// the bank stores its instrument offset in bytes without an alignment check
#pragma pack(push, 1)

struct SoundInstrument
{
    uint16 tone_count;
    uint16 first_tone;
    uint8 gain;
    uint8 reserved[3];
};

struct SoundTone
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
    uint16 adsr_1;
    uint16 adsr_2;
    sint16 sample_idx;
};

#pragma pack(pop)

typedef char SoundInstrumentSize[sizeof(SoundInstrument) == 8 && offsetof(SoundInstrument, first_tone) == 2 ? 1 : -1];
typedef char SoundToneSize[sizeof(SoundTone) == 16 && offsetof(SoundTone, adsr_1) == 10 && offsetof(SoundTone, adsr_2) == 12 && offsetof(SoundTone, sample_idx) == 14 ? 1 : -1];

struct PitchPosition
{
    uint32 index;
    sint32 remainder;
    sint32 step;
};

struct VoicePitchTable
{
    uint16 base[86];
    uint32 coefficient[85];
    sint16 slope[86];

    bool Locate(const SoundTone &tone, uint32 note, uint32 bend, PitchPosition &position) const;
    uint32 Tuned(uint32 index, uint8 tuning) const;
    uint32 Bent(const PitchPosition &position, uint8 tuning) const;
};

typedef char PitchTableLayout[sizeof(VoicePitchTable) == 0x2ac && offsetof(VoicePitchTable, coefficient) == 0xac && offsetof(VoicePitchTable, slope) == 0x200 ? 1 : -1];

struct SoundBank : OwnedArchiveFile
{
    const SoundTone *Tone(uint32 address) const;
    const SoundBankHeader *Header(uint32 address) const;
    uint32 SequenceAddress(uint32 table, uint16 sequence) const;
    bool SampleAddress(uint32 table, sint16 sample_idx, uint32 &sample) const;
    const SoundInstrument *Instrument(uint32 address) const;
};

struct AudioVoice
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

struct SequenceBank;

struct SequenceEvent
{
    uint32 delta;
    uint8 status_byte;
    uint8 arguments[7];

    uint32 Dispatch(SequenceBank *bank);
    // ignored commands retain distinct callback identities
    static void IgnoreStatusGroup8();
    uint32 PlayNote(SequenceBank *bank);
    static void IgnoreStatusGroupA();
    uint32 DispatchController(SequenceBank *bank);
    uint32 ChangeProgram(SequenceBank *bank);
    static void IgnoreStatusGroupD();
    uint32 BendPitch(SequenceBank *bank);
    static void IgnoreStatusGroupF();
    uint32 SelectProgramGroup(SequenceBank *bank);
    uint32 ChangeVolume(SequenceBank *bank);
    uint32 ChangePan(SequenceBank *bank);
    uint32 NotifyParameter(SequenceBank *context);
    static void IgnoreUnusedController();
    uint32 ResolveArguments(SequenceBank *bank);
    uint32 SelectChannel(SequenceBank *bank);
    uint32 SelectBank(SequenceBank *bank);
    uint32 AssignSequence(SequenceBank *bank);
    static void IgnoreSpecialCommand3();
    static void IgnoreSpecialCommand4();
    uint32 ChangeTempo(SequenceBank *bank);
    static void IgnoreSpecialCommand7();
    uint32 CopyTempo(SequenceBank *bank);
    uint32 StartBank(SequenceBank *bank);
    uint32 StopBank(SequenceBank *context);
    uint32 PauseBank(SequenceBank *context);
    uint32 ResumeBank(SequenceBank *context);
    static void IgnoreSpecialCommand12();
    static void IgnoreSpecialCommand13();
    uint32 SetBankVolume(SequenceBank *bank);
    uint32 SetBankPan(SequenceBank *context);
    uint32 SetChannelVolume(SequenceBank *context);
    uint32 SetChannelPan(SequenceBank *context);
    uint32 EnableChannelUpdates(SequenceBank *context);
    uint32 DisableChannelUpdates(SequenceBank *context);
    uint32 MuteChannel(SequenceBank *context);
    uint32 UnmuteChannel(SequenceBank *context);
    uint32 MuteMask(SequenceBank *context);
    uint32 MuteVariableMask(SequenceBank *context);
    uint32 UnmuteMask(SequenceBank *context);
    static void IgnoreSpecialCommand22();
    static void IgnoreSpecialCommand23();
    static void IgnoreSpecialCommand24();
    static void IgnoreSpecialCommand25();
    uint32 SetChannelProgram(SequenceBank *context);
    static void IgnoreSpecialCommand27();
    static void IgnoreSpecialCommand28();
    static void IgnoreSpecialCommand29();
    static void IgnoreSpecialCommand30();
    static void IgnoreSpecialCommand31();
    static void IgnoreSpecialCommand32();
    static void IgnoreSpecialCommand33();
    uint32 StoreSequenceNumber(SequenceBank *context);
    uint32 StoreTempo(SequenceBank *context);
    uint32 StoreBankStatus(SequenceBank *context);
    uint32 StoreMuteMask(SequenceBank *context);
    uint32 StoreChannelVolume(SequenceBank *context);
    uint32 StoreChannelPan(SequenceBank *context);
    static void IgnoreSpecialCommand43();
    uint32 StoreChannelProgram(SequenceBank *context);
    static void IgnoreSpecialCommand45();
    static void IgnoreSpecialCommand42();
    uint32 StoreBankVolume(SequenceBank *context);
    uint32 StoreBankPan(SequenceBank *context);
    uint32 AssignVariable();
    uint32 CopyVariable();
    uint32 AddVariable();
    uint32 SubtractVariable();
    uint32 SetVariableBits();
    uint32 ClearVariableBits();
    static void IgnoreSpecialCommand46();
    static void IgnoreSpecialCommand47();
    static void IgnoreSpecialCommand48();
    static void IgnoreSpecialCommand49();
    uint32 Jump(SequenceBank *bank);
    uint32 JumpSelectedBank(SequenceBank *context);
    uint32 JumpIfEqual(SequenceBank *context);
    uint32 JumpIfNotEqual(SequenceBank *context);
    uint32 JumpIfLess(SequenceBank *bank);
    uint32 JumpIfGreater(SequenceBank *context);
    uint32 JumpIfLessOrEqual(SequenceBank *context);
    uint32 JumpIfGreaterOrEqual(SequenceBank *context);
    uint32 JumpIfAllBitsSet(SequenceBank *context);
    uint32 JumpIfComplementMatches(SequenceBank *context);
    uint32 SubstituteFirst(SequenceBank *context);
    uint32 SubstituteSecond(SequenceBank *bank);
    uint32 SubstituteThird(SequenceBank *context);
    uint32 EndSequence(SequenceBank *context);

    uint32 DispatchStatus(uint32 index, SequenceBank *bank);
    uint32 DispatchControl(uint32 index, SequenceBank *bank);
    uint32 DispatchSpecial(uint32 index, SequenceBank *bank);
};

typedef char SequenceEventSize[sizeof(SequenceEvent) == 12 ? 1 : -1];

struct SequenceBank
{
    uint32 ReturnToken() const;

    uint32 clock;
    uint32 fraction;
    uint32 tick_period;
    uint32 tick_remainder;
    uint16 tick_step;
    uint16 divisor;
    uint32 tempo;
    SequenceEvent events[16];
    uint8 write_idx;
    uint8 read_idx;
    uint16 queued;
    uint32 decode_time;
    uint32 play_time;
    uint32 cursor;
    uint8 sel_idx;
    uint8 sel_channel;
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
    uint8 voice_grp;
    uint16 reserved_fe;
    const uint8 *volume_src;
    uint16 reserved_104;
    uint16 pitch_bend[16];
    uint8 program[16];
    uint8 program_offset[16];
    uint8 channel_volume[16];
    uint8 channel_pan[16];
    uint16 reserved_166;
};

struct SequenceSnapshot
{
    uint16 sequence_number;
    uint16 status;
    uint16 muted_channels;
    uint8 volume;
    uint8 pan;
    uint16 queued;
};

struct SequenceTempo
{
    uint32 value;
    uint16 divisor;
};

struct SequenceState
{
    typedef uint32 (*ParameterCallback)(uint32 owner, uint32 bank, uint32 channel, uint32 value);
    typedef uint32 (*EndCallback)(uint32 owner, uint32 bank, uint32 status);

    uint32 data;
    uint32 instruments;
    uint32 tones;
    uint32 samples;
    uint32 sequences;
    uint32 labels;
    ParameterCallback parameter_callback;
    EndCallback end_callback;
    uint32 parameter_owner;
    uint32 end_owner;

    enum
    {
        variable_count = 128
    };

    uint8 variables[variable_count];
};

struct AudioMixer
{
    uint32 clock;
    uint8 bank_count;
    uint8 timer_mode;
    uint16 master_volume;
    uint16 master_step;
    uint16 master_target;
    uint8 sound_volume;
    uint8 sequence_volume;
    uint16 flags;
    uint16 sequence_step;
    uint16 sequence_target;
    uint32 reserved_1c;
    AudioCommandQueue commands;
    uint16 sound_serial;
    uint8 global_gain;
    uint8 reserved_247;
    AudioVoice voices[24];
    uint8 status[24];
    uint16 saved_pitch[24];
    uint32 key_off;
    uint32 key_on;
    uint32 reverb;
    SequenceState sequence;

    enum
    {
        bank_capacity = 4
    };

    SequenceBank banks[bank_capacity];
};

typedef char AudioVoiceSize[sizeof(AudioVoice) == 28 ? 1 : -1];

struct TextFormatOperands;

struct AudioState
{
    static const uint32 buffer_base = 0x800a1594;

    enum
    {
        bank_start = 0x5e4,
        bank_stride = 0x168
    };

    bool mixer_started;

    uint32 MixerToken() const
    {
        return mixer_started ? buffer_base : 0;
    }

    AudioMixer mixer_storage;
    SequenceEvent decoded_event;
    SoundBank sound_bank;

    AudioMixer &Mixer()
    {
        return mixer_storage;
    }

    void FadeOutLevel();
    uint32 StartGameAudio();
    uint32 LoadLevelAudio(const uint8 *filename, uint32 guest_stack);
    uint32 ShutdownGameAudio();
    uint32 PlayScriptSequence(uint32 sequence, uint32 index);
    uint32 SetScriptVariable(uint32 index, uint32 value);
    uint32 SetSequenceVolumeOption(uint32 volume);
    uint32 SetSoundVolumeOption(uint32 volume);
    uint32 SetVoiceVolumeOption(uint32 volume);
    uint32 PauseGameAudio();
    uint32 ResumeGameAudio();
    uint32 ResetLevelAudio();
    uint32 ResetLevelReverbAndAudio();
    uint32 ResetMusicTicks();
    uint32 EnableMusicTicks();
    uint32 StopGameEffects();
    uint32 EnableEffectTicks();
    uint32 IsEffectHandlePlaying(uint32 handle);
    uint32 FindQueuedEffectHandle(uint32 handle);
    uint32 IsEffectPlaying(uint32 sound);
    uint32 FindQueuedEffect(uint32 sound, uint32 *mixer_token_out);
    uint32 CountPlayingEffects(uint32 sound);
    uint32 PlayDefaultEffect(uint32 sound, TextFormatOperands *operands);
    uint32 StopEffect(uint32 handle);
    uint32 PlayEffect(uint32 sound, uint32 volume, uint32 pan, uint32 option);
    uint32 UpdateEffect(uint32 handle, uint32 volume, uint32 pan, uint32 pitch);
    static uint32 BufferBytes(uint16 bank_count);
    uint32 StartMixer(uint16 timer_mode);
    uint32 ResetCommon();
    uint32 SetMasterVolume(uint32 volume);
    uint32 ScheduleMasterFade(uint32 target, uint32 step);
    uint32 SetSoundVolume(uint32 volume);
    uint32 SetSequenceVolume(uint32 volume);
    SequenceBank *BankAt(uint32 index);
    bool IsBankVolumeSource(const uint8 *source) const;
    static const VoicePitchTable pitch_table;
    void Initialize();
    uint32 SetBankVolumeSource(uint32 bank, uint32 selector);
    uint32 Shutdown();
    uint32 Tick();
    static uint32 PackBankMagic(uint32 magic_byte0, uint32 magic_byte1, uint32 magic_byte2, uint32 magic_byte3);
    uint32 LoadSequenceBank(OwnedArchiveFile &incoming);
    uint32 LoadSampleBank(const uint8 *samples, uint32 transfer_bytes);
    uint32 ResetSequence(SequenceBank *bank);
    uint32 ReverbMode();
    uint32 ReverbDepth();
    uint32 WaitForSampleTransfer();
    uint32 EnableBankReverb();
    uint32 ClearBankReverb();
    uint32 SequenceCount();
    uint32 AssignSequence(uint32 sequence, uint32 index);
    SequenceTempo ReadTempo(uint32 sequence);
    uint32 SetTempo(uint32 index, const SequenceTempo &parameters);
    uint32 StartSequence(uint32 index);
    uint32 StopSequence(uint32 index);
    uint32 ClearSequences();
    uint32 DisableSequenceTicks(uint32 index);
    uint32 EnableSequenceTicks(uint32 index);
    uint32 PauseSequence(uint32 index);
    uint32 ResumeSequence(uint32 index);
    uint32 SequenceStatus(uint32 index);
    bool SnapshotSequence(uint32 index, SequenceSnapshot &snapshot);
    uint32 ReleaseBankVoices(uint32 index);
    uint32 SnapshotVoiceStatus(uint8 (&output)[24]);
    const AudioVoice *VoiceRecord(uint32 index);
    uint32 MuteChannels(uint32 index, uint32 mask);
    uint32 UnmuteChannels(uint32 index, uint32 mask);
    uint32 EnqueueVoiceReservation();
    uint32 EnqueueStreamAttributes();
    uint32 EnqueueVoiceKey(uint32 enabled, uint32 mask);
    uint32 SetVariable(uint32 index, uint32 value);
    uint32 ReadSequenceVariable(uint32 index);
    uint32 SetTickPaused(uint32 paused);
    uint32 PauseVoices();
    uint32 ClearVoicePause();
    uint32 ResumeVoices();
    uint32 DecodeSequenceEvent(SequenceBank *bank);
    uint32 UpdateChannelVolume(SequenceBank *bank, uint32 channel);
    uint32 UpdateBankVolume(SequenceBank *bank);
    uint32 UpdateChannelPitch(SequenceBank *bank, uint32 channel);
    uint32 SeekLabel(SequenceBank *bank, uint32 label);
    uint32 StartSoundCommand(const SequenceEvent &command);
    uint32 StopSoundCommand(const SequenceEvent &command);
    uint32 UpdateSoundCommand(const SequenceEvent &command);
    uint32 EnqueueSound(uint32 sound, uint32 volume, uint32 pan, uint32 option);
    uint32 EnqueueStopSound(uint32 handle);
    uint32 EnqueueStopAll();
    uint32 IsHandlePlaying(uint32 handle);
    uint32 IsSoundPlaying(uint32 sound, uint32 *audio_src);
    uint32 CountPlayingSounds(uint32 sound);
    uint32 EnqueueSoundParameters(uint32 handle, uint32 volume, uint32 pan, uint32 pitch);
    uint32 MakeSoundHandle(uint32 sound);
    uint32 StartSound(uint32 handle, uint32 volume, uint32 pan, uint32 pitch_val);
    uint32 StopSound(uint32 handle);
    uint32 StopAllSounds();
    uint32 UpdateSoundVolumePan(uint32 handle, uint32 volume, uint32 pan);
    uint32 SetVoiceParameters(uint32 handle, uint32 volume, uint32 pan_val, uint32 pitch_val);
    uint32 ReserveVoice();
    uint32 QueueKeyOn(uint32 mask);
    uint32 QueueKeyOff(uint32 mask);
    AudioVoice *AllocateVoice(uint32 priority);
    uint32 SetVoiceEnvelope(uint32 voice, uint32 adsr_1, uint32 adsr_2);
    uint32 StartInstrumentVoice(const SoundTone *tone, uint32 sample, const SoundInstrument *instrument, uint32 pitch_idx, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, AudioVoice *voice_entry, uint32 pitch_offset);
    uint32 StartInstrumentVoiceBent(const SoundTone *tone, uint32 sample, const SoundInstrument *instrument, const PitchPosition &position, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, AudioVoice *voice_entry);
};

extern AudioState audio_state;

#endif
