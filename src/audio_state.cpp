#include "level_code_registry.h"
#include "audio_state.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "psx.h"
#include "psx_spu.h"

G3AudioState audio_state;

// some instrument ranges extend into the following sample table
const G3SoundTone *G3SoundBank::Tone(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.bytes >= sizeof(G3SoundTone) && offset <= file.bytes - sizeof(G3SoundTone))
        return (const G3SoundTone *)(file.data + offset);
    return (const G3SoundTone *)psx_addr(address, sizeof(G3SoundTone));
}

const G3SoundInstrument *G3SoundBank::Instrument(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.bytes >= sizeof(G3SoundInstrument) && offset <= file.bytes - sizeof(G3SoundInstrument))
        return (const G3SoundInstrument *)(file.data + offset);
    return (const G3SoundInstrument *)psx_addr(address, sizeof(G3SoundInstrument));
}

const G3SoundBankHeader *G3SoundBank::Header(uint32 address) const
{
    if (address != file.address || (address & 3) != 0 || file.bytes < sizeof(G3SoundBankHeader))
        return 0;
    return (const G3SoundBankHeader *)file.data;
}

uint32 G3SoundBank::SequenceAddress(uint32 table, uint16 sequence) const
{
    uint32 address = table + ((uint32)sequence << 2);
    uint32 offset = address - file.address;
    if (file.bytes >= 4 && offset <= file.bytes - 4)
        return ReadLe32(file.data + offset);
    return r_u32(address);
}

uint32 G3SoundBank::SampleAddress(uint32 table, sint16 sample_idx) const
{
    // a signed index of -1 selects the word immediately before the sample table
    uint32 address = table + ((uint32)(sint32)sample_idx << 2);
    uint32 offset = address - file.address;
    if (file.bytes >= 4 && offset <= file.bytes - 4)
        return ReadLe32(file.data + offset);
    return r_u32(address);
}

void G3AudioState::Initialize()
{
    buffer_address = 0;
    G3AudioMixer empty = {0};
    mixer_storage = empty;
    G3SequenceEvent initial_event = {0};
    decoded_event = initial_event;
    sound_bank.Clear();
}

G3AudioMixer &G3AudioState::Mixer()
{
    if (MixerOffset(buffer_address) == 0)
        return mixer_storage;
    // scripts can redirect the sound buffer
    return *(G3AudioMixer *)psx_addr(buffer_address, sizeof(G3AudioMixer));
}

uint32 G3AudioState::BankAddress(uint32 index)
{
    index &= 0xffff;
    if (index < 8)
        return Mixer().bank_addresses[index];
    // unchecked selectors can reach words beyond the bank table
    uint32 address = buffer_address + 0x20 + (index << 2);
    if (LevelCodeRegistry::IsBuiltinWord(address))
        return ReadLe32((const uint8 *)level_code_registry.builtins + LevelCodeRegistry::BuiltinOffset(address));
    if (IsDecodedWord(address))
        return ReadLe32((const uint8 *)&decoded_event + DecodedOffset(address));
    if (IsMixerWord(address))
        return ReadLe32((const uint8 *)&mixer_storage + MixerOffset(address));
    return r_u32(address);
}

uint32 G3AudioState::BankVolumeGain(const G3SequenceBank &bank) const
{
    uint32 offset = MixerOffset(bank.volume_source);
    if (offset == 0x10)
        return mixer_storage.sound_volume;
    if (offset == 0x11)
        return mixer_storage.sequence_volume;
    if (offset < sizeof(mixer_storage))
        return ((const uint8 *)&mixer_storage)[offset];
    uint32 decoded_offset = DecodedOffset(bank.volume_source);
    if (decoded_offset < sizeof(decoded_event))
        return ((const uint8 *)&decoded_event)[decoded_offset];
    uint32 builtin_offset = LevelCodeRegistry::BuiltinOffset(bank.volume_source);
    if (builtin_offset < sizeof(level_code_registry.builtins))
        return ((const uint8 *)level_code_registry.builtins)[builtin_offset];
    return r_u8(bank.volume_source);
}

G3SequenceBankRef G3AudioState::Bank(uint32 address)
{
    // retain the encoded address for self-links and script results
    uint32 offset = MixerOffset(address) - 0x5e4;
    G3SequenceBankRef bank;
    bank.address = address;
    if (offset < sizeof(mixer_storage.banks) && offset % sizeof(G3SequenceBank) == 0)
        bank.state = &mixer_storage.banks[offset / sizeof(G3SequenceBank)];
    else
        bank.state = (G3SequenceBank *)psx_addr(address, sizeof(G3SequenceBank));
    return bank;
}

void G3AudioState::InitializePitchWords()
{
    static const uint32 initial[171] = {
        0x00870080, 0x0098008f, 0x00aa00a1, 0x00bf00b5, 0x00d700cb, 0x00f100e4, 0x010f0100, 0x0130011f,
        0x01550142, 0x017f016a, 0x01ae0196, 0x01e301c8, 0x021e0200, 0x0260023e, 0x02ab0285, 0x02ff02d4,
        0x035d032c, 0x03c60390, 0x043c0400, 0x04c1047d, 0x0556050a, 0x05fe05a8, 0x06ba0659, 0x078d0720,
        0x08790800, 0x098308fa, 0x0aad0a14, 0x0bfc0b50, 0x0d740cb2, 0x0f1a0e41, 0x10f31000, 0x130611f5,
        0x155b1428, 0x17f916a0, 0x1ae81965, 0x1e341c82, 0x21e72000, 0x260d23eb, 0x2ab72851, 0x2ff22d41,
        0x35d132cb, 0x3c683904, 0x00003fff, 0x000011eb, 0x0000147a, 0x0000170a, 0x0000170a, 0x0000170a,
        0x00001c28, 0x00001999, 0x00001eb8, 0x00001eb8, 0x00002147, 0x00002147, 0x00002666, 0x00002666,
        0x000028f5, 0x00002b85, 0x00002e14, 0x000030a3, 0x000035c2, 0x000035c2, 0x00003ae1, 0x00003d70,
        0x0000428f, 0x0000451e, 0x00004a3d, 0x00004ccc, 0x000051eb, 0x0000570a, 0x00005eb8, 0x00006147,
        0x000068f5, 0x00006e14, 0x00007333, 0x00007d70, 0x0000828f, 0x00008a3d, 0x0000947a, 0x00009999,
        0x0000a666, 0x0000ae14, 0x0000bae1, 0x0000c28f, 0x0000d1eb, 0x0000dc28, 0x0000e8f5, 0x0000f851,
        0x0001051e, 0x0001170a, 0x00012666, 0x000135c2, 0x00014a3d, 0x00015eb8, 0x00017333, 0x000187ae,
        0x0001a147, 0x0001b851, 0x0001d1eb, 0x0001f0a3, 0x00020ccc, 0x00022b85, 0x00024ccc, 0x00026e14,
        0x0002947a, 0x0002bae1, 0x0002e666, 0x000311eb, 0x00034000, 0x00037333, 0x0003a3d7, 0x0003deb8,
        0x00041999, 0x0004570a, 0x00049999, 0x0004deb8, 0x000528f5, 0x000575c2, 0x0005cccc, 0x000623d7,
        0x00068000, 0x0006e3d7, 0x00074a3d, 0x0007bd70, 0x000830a3, 0x0008ae14, 0x00093333, 0x00000000,
        0x00080007, 0x00090009, 0x000b0009, 0x000c000a, 0x000d000c, 0x000f000d, 0x0010000f, 0x00120011,
        0x00150013, 0x00170015, 0x001a0018, 0x001d001b, 0x0020001e, 0x00250022, 0x00290026, 0x002d002b,
        0x00330031, 0x003a0036, 0x0041003c, 0x00490044, 0x0052004c, 0x005b0056, 0x00660061, 0x0073006d,
        0x00810079, 0x00910089, 0x00a30099, 0x00b600ac, 0x00cd00c2, 0x00e600d9, 0x010200f3, 0x01220111,
        0x01450133, 0x016c0159, 0x019a0183, 0x01cc01b2, 0x020401e7, 0x02440222, 0x028a0266, 0x02d902b1,
        0x03330306, 0x03980364, 0x00000000,
    };
    for (uint32 i = 0; i < 171; ++i)
    {
        pitch_words[i] = initial[i];
    }
}

uint32 G3AudioState::ReadPitchHalf(uint32 address) const
{
    if (address >= 0x800991f4 && address < 0x800994a0 && (address & 1) == 0)
        return (pitch_words[(address - 0x800991f4) >> 2] >> ((address & 2) * 8)) & 0xffff;
    if ((address & 1) == 0 && LevelCodeRegistry::IsBuiltinWord(address & ~uint32(3)))
        return ReadLe16((const uint8 *)level_code_registry.builtins + LevelCodeRegistry::BuiltinOffset(address));
    if ((address & 1) == 0 && IsDecodedWord(address & ~uint32(3)))
        return ReadLe16((const uint8 *)&decoded_event + DecodedOffset(address));
    if ((address & 1) == 0 && IsMixerWord(address & ~uint32(3)))
        return ReadLe16((const uint8 *)&mixer_storage + MixerOffset(address));
    return r_u16(address);
}

uint32 G3AudioState::ReadPitchWord(uint32 address) const
{
    if (address >= 0x800991f4 && address < 0x800994a0 && (address & 3) == 0)
        return pitch_words[(address - 0x800991f4) >> 2];
    if (LevelCodeRegistry::IsBuiltinWord(address))
        return ReadLe32((const uint8 *)level_code_registry.builtins + LevelCodeRegistry::BuiltinOffset(address));
    if (IsDecodedWord(address))
        return ReadLe32((const uint8 *)&decoded_event + DecodedOffset(address));
    if (IsMixerWord(address))
        return ReadLe32((const uint8 *)&mixer_storage + MixerOffset(address));
    return r_u32(address);
}


uint32 G3AudioState::BufferBytes(uint16 bank_count)
{
    FUNCTION_MARKER(0x80048344, "SLUS_008.06");
    uint32 banks = bank_count;
    uint32 triple = (banks << 1) + banks;
    return (((triple << 4) - triple) << 3) + 0x5e4;
}

uint32 G3AudioState::Start(uint16 timer_mode, uint16 bank_count, uint32 buffer)
{
    FUNCTION_MARKER(0x80048368, "SLUS_008.06");
    G3EnterCritical8008A05C();
    uint32 bytes = BufferBytes(bank_count);
    buffer_address = buffer;
    if (buffer == 0)
        return 0x1009;
    if (MixerOffset(buffer) == 0)
    {
        G3AudioMixer empty = {0};
        mixer_storage = empty;
    }
    else
    {
        G3FillMemory80086094(buffer, 0, bytes);
        G3AudioCommandQueue empty = {0};
        mixer_storage.commands = empty;
    }
    SpuInit();
    SpuCommonAttr attributes = {0};
    attributes.mask = 0x0f;
    SpuSetCommonAttr(&attributes);
    spu_native_set_mute(0);
    G3AudioMixer &mix = Mixer();
    uint32 bank_limit = bank_count;
    if (bank_limit != 0)
    {
        uint32 index = 0;
        do
        {
            uint32 slot = index & 0xffff;
            uint32 triple = (slot << 1) + slot;
            uint32 offset = (((triple << 4) - triple) << 3) + 0x5e4;
            G3SequenceBankRef bank = Bank(buffer_address + offset);
            mix.bank_addresses[slot] = bank.address;
            bank->index = (uint8)index;
            bank->voice_group = (uint8)(index << 4);
            bank->volume = 0x7f;
            bank->pan = 0x3f;
            bank->sequence_number = 0xff;
            bank->volume_source = buffer_address + 0x11;
            uint32 channel = 0;
            do
            {
                uint32 channel_slot = channel & 0xffff;
                ++channel;
                bank->program[channel_slot] = 0xff;
                bank->program_offset[channel_slot] = 0;
                bank->channel_volume[channel_slot] = 0x7f;
                bank->channel_pan[channel_slot] = 0x3f;
                bank->pitch_bend[channel_slot] = 0x2000;
            } while ((channel & 0xffff) < 0x10);
            bank->selected_index = (uint8)index;
            ++index;
            bank->selected_bank = bank.address;
            bank_limit = bank_count;
        } while ((index & 0xffff) < bank_limit);
    }
    mix.sound_serial = 0x3039;
    mix.global_gain = 0x7f;
    mix.bank_count = (uint8)bank_count;
    mix.timer_mode = (uint8)timer_mode;
    mix.sound_volume = 0x7f;
    mix.sequence_volume = 0x7f;
    mix.sequence.end_callback = 0;
    mix.sequence.parameter_callback = 0;
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        G3AudioVoice &entry = mix.voices[voice];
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
        uint32 period = G3AudioTimerPeriod(timer);
        audio_field_clock.InstallEvent(0x80048870, period);
    }
    Mixer().flags = 0;
    G3ExitCritical8008A03C();
    return 0;
}

uint32 G3AudioState::Shutdown()
{
    G3EnterCritical8008A05C();
    audio_field_clock.Stop();
    uint32 event = audio_field_clock.Event();
    DisableEvent((sint32)event);
    event = audio_field_clock.Event();
    CloseEvent((sint32)event);
    uint32 flags = Mixer().flags;
    Mixer().flags = (uint16)(flags | 2);
    G3ExitCritical8008A03C();
    SpuSetKey(0, 0x00ffffff);
    uint32 mode = ReverbMode();
    SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    SpuQuit();
    buffer_address = 0;
    return 0;
}

uint32 G3AudioState::SetBankVolumeSource(uint32 bank, uint32 selector)
{
    FUNCTION_MARKER(0x800487a0, "SLUS_008.06");
    G3SequenceBankRef target = Bank(BankAddress(bank));
    selector &= 0xffff;
    if (selector == 0)
        target->volume_source = buffer_address + 0x11;
    else if (selector == 1)
        target->volume_source = buffer_address + 0x10;
    return 0;
}

uint32 G3AudioState::ReverbMode()
{
    FUNCTION_MARKER(0x80049040, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    const G3SoundBankHeader *header = sound_bank.Header(bank);
    return header ? header->reverb_mode : r_u8(bank + 0x14);
}


uint32 G3AudioState::ResetCommon()
{
    FUNCTION_MARKER(0x80048648, "SLUS_008.06");
    Mixer().master_volume = 0;
    SpuCommonAttr attributes = {0};
    attributes.mask = 0x3fcf;
    SpuSetCommonAttr(&attributes);
    return 0;
}

uint32 G3AudioState::SetMasterVolume(uint32 volume)
{
    FUNCTION_MARKER(0x800486ac, "SLUS_008.06");
    Mixer().master_volume = (uint16)volume;
    uint32 signed_volume = (uint32)(sint32)(sint16)(volume & 0xffff);
    G3Function8008C1E4(signed_volume, signed_volume);
    return 0;
}

uint32 G3AudioState::ScheduleMasterFade(uint32 target, uint32 step, uint32 callback)
{
    FUNCTION_MARKER(0x800486e0, "SLUS_008.06");
    Mixer().master_step = (uint16)step;
    Mixer().master_target = (uint16)target;
    Mixer().master_callback = callback;
    return 0;
}




uint32 G3AudioState::SetVariable(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x800499E0, "SLUS_008.06");
    index &= 0xffff;
    if (index < 128)
        Mixer().sequence.variables[index] = (uint8)value;
    else if (index - 128 < sizeof(mixer_storage.banks))
        ((uint8 *)&Mixer().banks)[index - 128] = (uint8)value;
    else
        w_u8(buffer_address + index + 0x564, value);
    return 0;
}

uint32 G3AudioState::SetScriptVariable(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x8003EDC4, "SLUS_008.06");
    return SetVariable(index & 0xffff, value & 0xffff);
}

uint32 G3AudioState::ResetLevelAudio()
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

static void G3MakeSoundArchiveName(const uint8 *source, uint8 *output, const char *suffix)
{
    uint32 index = 0;
    while (source[index] != 0)
    {
        output[index] = source[index];
        ++index;
    }
    for (uint32 suffix_index = 0; suffix_index < 5; ++suffix_index)
    {
        output[index + suffix_index] = (uint8)suffix[suffix_index];
    }
}

uint32 G3AudioState::LoadLevelAudio(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ebe0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    SetTickPaused(1);
    if (game_progress.sound.active != 0)
        ClearBankReverb();
    game_progress.sound.active = 0;
    uint8 name[0x58];
    G3MakeSoundArchiveName(filename, name, ".snd");
    G3LoadedArchiveFile sound = G3LoadFileByNativeName(name, frame);
    LoadSequenceBank(sound);
    EnableBankReverb();
    game_progress.mempack.Push();
    G3MakeSoundArchiveName(filename, name, ".smp");
    G3LoadedArchiveFile samples = G3LoadFileByNativeName(name, frame);
    const uint8 *size_word = samples.bytes >= 8 ? samples.data + 4 : (const uint8 *)psx_addr(samples.address + 4, 4);
    uint32 sample_bytes = ReadLe32(size_word);
    uint32 sample_transfer = sample_bytes > 0x7eff0 ? 0x7eff0 : sample_bytes;
    // rounded SPU reads can extend up to 48 bytes past the shipped sample files
    uint32 sample_span = (sample_transfer + 0x3f) & ~(uint32)0x3f;
    const uint8 *sample_data = (const uint8 *)psx_addr(samples.address + 8, sample_span);
    LoadSampleBank(sound, sample_data, sample_transfer);
    game_progress.mempack.Pop();
    ResetCommon();
    uint32 target = (uint32)(sint32)(sint16)game_progress.sound.master_volume;
    ScheduleMasterFade(target, 0x100, 0);
    game_progress.sound.active = 1;
    return SetTickPaused(0);
}

uint32 G3AudioState::WaitForSampleTransfer()
{
    FUNCTION_MARKER(0x80049080, "SLUS_008.06");
    uint32 remaining = 0x2710;
    do
    {
        if (SpuIsTransferCompleted(0) != 0)
            return 1;
        --remaining;
    } while (remaining != 0);
    return 0;
}

uint32 G3AudioState::EnableBankReverb()
{
    FUNCTION_MARKER(0x800490bc, "SLUS_008.06");
    uint32 mode = ReverbMode();
    G3Function8008C3A4(mode & 0xffff);
    SpuSetReverbVoice(0, 0x00ffffff);
    if (WaitForSampleTransfer() != 0)
    {
        mode = ReverbMode();
        SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    }
    uint32 left = ReverbDepth();
    left = (uint32)(sint32)(sint16)(left & 0xffff);
    uint32 right = ReverbDepth();
    right = (uint32)(sint32)(sint16)(right & 0xffff);
    G3SetReverbDepth8008C098(left, right);
    SpuSetReverb(1);
    return 0;
}

uint32 G3AudioState::ClearBankReverb()
{
    FUNCTION_MARKER(0x80049144, "SLUS_008.06");
    if (WaitForSampleTransfer() != 0)
    {
        uint32 mode = ReverbMode();
        SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    }
    return 0;
}

uint32 G3AudioState::LoadSequenceBank(const G3LoadedArchiveFile &sound)
{
    FUNCTION_MARKER(0x80048dbc, "SLUS_008.06");
    uint32 data = sound.address;
    const uint8 *header = sound.bytes >= 0x14 ? sound.data : (const uint8 *)psx_addr(data, 0x14);
    uint32 expected = PackBankMagic(0x61, 0x53, 0x4e, 0x44);
    uint32 magic = ReadLe32(header);
    if (magic != expected)
        return 0x1001;
    if (ReadLe16(header + 8) != 0x106)
        return 0x1002;
    sound_bank.file = sound;
    sound_bank.depth = game_progress.mempack.depth;
    G3SequenceState &sequence = Mixer().sequence;
    uint32 offset = ReadLe32(header + 4);
    uint32 instrument_count = header[0x0b];
    uint32 tone_count = ReadLe16(header + 0x0c);
    uint32 sample_count = ReadLe16(header + 0x0e);
    uint32 sequence_count = header[0x10];
    uint32 word_count = ReadLe16(header + 0x12);
    uint32 instruments = data + offset;
    sequence.instruments = instruments;
    uint32 tones = instruments + (instrument_count << 3);
    sequence.tones = tones;
    uint32 samples = tones + (tone_count << 4);
    uint32 sequences = samples + (sample_count << 2);
    uint32 words = sequences + (sequence_count << 2);
    sequence.data = data;
    sequence.samples = samples;
    sequence.sequences = sequences;
    sequence.labels = words;
    sequence_count = header[0x10];
    uint32 payload = words + (word_count << 2);
    if (sequence_count != 0)
    {
        uint32 index = 0;
        do
        {
            uint32 slot = (index & 0xffff) << 2;
            ++index;
            uint32 entry = sequences + slot;
            uint32 position = entry - data;
            uint8 *word = sound.bytes >= 4 && position <= sound.bytes - 4
                ? sound.data + position : (uint8 *)psx_addr(entry, 4);
            uint32 relative = ReadLe32(word);
            WriteLe32(word, payload + relative);
            sequence_count = header[0x10];
        } while ((index & 0xffff) < sequence_count);
    }
    for (uint32 index = 0; index < 128; ++index)
    {
        sequence.variables[index] = 0;
    }
    return 0;
}

uint32 G3AudioState::LoadSampleBank(const G3LoadedArchiveFile &sound, const uint8 *samples, uint32 transfer_bytes)
{
    FUNCTION_MARKER(0x80048ef0, "SLUS_008.06");
    SpuSetTransferStartAddr(0x3010);
    SpuWrite(samples, transfer_bytes);
    uint32 bank = Mixer().sequence.data;
    uint32 count = bank == sound.address && sound.bytes >= 0x10 ? ReadLe16(sound.data + 0x0e) : r_u16(bank + 0x0e);
    if (count != 0)
    {
        uint32 index = 0;
        do
        {
            uint32 sample_table = Mixer().sequence.samples;
            uint32 entry = sample_table + (index << 2);
            uint32 position = entry - sound.address;
            uint8 *word = sound.bytes >= 4 && position <= sound.bytes - 4
                ? sound.data + position : (uint8 *)psx_addr(entry, 4);
            uint32 address = ReadLe32(word);
            address += 0x3010;
            WriteLe32(word, address);
            bank = Mixer().sequence.data;
            count = bank == sound.address && sound.bytes >= 0x10 ? ReadLe16(sound.data + 0x0e) : r_u16(bank + 0x0e);
            ++index;
        } while ((sint32)index < (sint32)count);
    }
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    return 0;
}



uint32 G3AudioState::SetVoiceParameters(uint32 handle, uint32 volume, uint32 pan_value, uint32 pitch_value)
{
    FUNCTION_MARKER(0x8004c78c, "SLUS_008.06");
    uint32 voice = 0;
    G3AudioVoice *entry;
    for (;;)
    {
        entry = &Mixer().voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 current_handle = entry->handle;
            if (current_handle == handle)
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
        uint32 pan = pan_value & 0xff;
        if (pan >= 0x41)
        {
            uint32 attenuation = (0x7f - pan) & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(right & 0xffff) * attenuation;
            product *= attenuation;
            left = (uint32)((sint32)product >> 12) & 0xffff;
        }
        else if (pan < 0x3f)
        {
            pan = pan_value & 0xff;
            uint32 product = (uint32)(sint32)(sint16)(left & 0xffff) * pan;
            product *= pan;
            right = (uint32)((sint32)product >> 12) & 0xffff;
        }
    }
    const G3SoundTone *tone = sound_bank.Tone(entry->tone);
    gain = tone->gain;
    uint32 squared = gain * gain;
    uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        tone = sound_bank.Tone(entry->tone);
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
    const G3SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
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
    tone = sound_bank.Tone(entry->tone);
    uint32 note = entry->note;
    uint32 base_note = tone->base_note;
    uint32 tuning = tone->tuning;
    uint32 pitch_index = (note - (base_note - 0x3c)) & 0xffff;
    uint32 pitch;
    if ((tuning & 0x80) != 0)
    {
        tuning = tone->tuning;
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        uint32 scaled = (((((coefficient << 1) + coefficient) << 3) + coefficient) << 2);
        uint32 product = scaled * ((0x100 - tuning) & 0xffff);
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch -= product >> 23;
    }
    else
    {
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        uint32 scaled = (((((coefficient << 1) + coefficient) << 3) + coefficient) << 2);
        tuning = tone->tuning;
        uint32 product = scaled * tuning;
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch += product >> 23;
    }
    uint32 pitch_offset = (uint16)pitch_value;
    SpuSetVoicePitch((sint32)voice, (uint16)((pitch + pitch_offset) & 0xffff));
    return 0;
}


uint32 G3AudioState::UpdateChannelPitch(G3SequenceBankRef bank, uint32 channel)
{
    FUNCTION_MARKER(0x8004a854, "SLUS_008.06");
    channel &= 0xffff;
    uint32 bend_value = bank->pitch_bend[channel];
    sint32 bend = (sint16)((bend_value - 0x2000) & 0xffff);
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &Mixer().voices[voice];
        uint32 group = bank->voice_group;
        uint32 owner = entry->owner;
        if (owner == (group | channel))
        {
            const G3SoundTone *tone = sound_bank.Tone(entry->tone);
            uint32 range = tone->bend_range;
            if (range != 0)
            {
                sint32 step = (sint32)(0x2000 / range);
                sint32 whole = bend / step;
                sint32 remainder = bend % step;
                uint32 note = entry->note;
                uint32 base = tone->base_note;
                uint32 pitch_index = (uint32)(sint32)(sint16)((note + 0x3c - base + (uint32)whole) & 0xffff);
                sint32 slope = (sint16)this->ReadPitchHalf(0x800993f4 + (pitch_index << 1));
                sint32 interpolation_product = slope * remainder;
                uint32 tuning = tone->tuning;
                sint32 interpolation = interpolation_product / step;
                uint32 pitch;
                if ((tuning & 0x80) != 0)
                {
                    tuning = tone->tuning;
                    uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
                    uint32 product = (coefficient * 100) * ((0x100 - tuning) & 0xffff);
                    pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
                    pitch -= product >> 23;
                }
                else
                {
                    uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
                    tuning = tone->tuning;
                    uint32 product = (coefficient * 100) * tuning;
                    pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
                    pitch += product >> 23;
                }
                pitch += (uint32)interpolation;
                SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
            }
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}


uint32 G3AudioState::StartInstrumentVoice(const G3SoundTone *tone, uint32 sample, const G3SoundInstrument *instrument, uint32 note, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, G3AudioVoice *voice_entry, uint32 pitch_offset)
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
    uint32 base_note = tone->base_note;
    uint32 tuning = tone->tuning;
    uint32 pitch_index = (note - (base_note - 0x3c)) & 0xffff;
    uint32 pitch;
    if ((tuning & 0x80) != 0)
    {
        tuning = tone->tuning;
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        uint32 scaled = (((((coefficient << 1) + coefficient) << 3) + coefficient) << 2);
        uint32 product = scaled * ((0x100 - tuning) & 0xffff);
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch -= product >> 23;
    }
    else
    {
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        uint32 scaled = (((((coefficient << 1) + coefficient) << 3) + coefficient) << 2);
        tuning = tone->tuning;
        uint32 product = scaled * tuning;
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch += product >> 23;
    }
    pitch += pitch_offset;
    voice = voice_entry->index;
    SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
    voice = voice_entry->index;
    SpuSetVoiceStartAddr((sint32)voice, sample);
    voice = voice_entry->index;
    uint32 adsr_1 = ReadLe16(tone->adsr_1);
    uint32 adsr_2 = ReadLe16(tone->adsr_2);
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


uint32 G3AudioState::StartInstrumentVoiceBent(const G3SoundTone *tone, uint32 sample, const G3SoundInstrument *instrument, uint32 note, uint32 gain, uint32 volume, uint32 pan, uint32 global_gain, uint32 master_gain, G3AudioVoice *voice_entry, uint32 pitch_bend)
{
    FUNCTION_MARKER(0x8004d2e0, "SLUS_008.06");
    volume &= 0xffff;
    pan &= 0xffff;
    global_gain &= 0xffff;
    master_gain &= 0xffff;
    pitch_bend &= 0xffff;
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
    uint32 range = tone->bend_range;
    sint32 step = range != 0 ? (sint32)(0x2000 / range) : -1;
    sint32 bend = (sint16)((pitch_bend - 0x2000) & 0xffff);
    sint32 whole = bend / step;
    sint32 remainder = bend % step;
    uint32 base_note = tone->base_note;
    uint32 pitch_index = (uint32)(sint32)(sint16)((note + 0x3c - base_note + (uint32)whole) & 0xffff);
    sint32 slope = (sint16)this->ReadPitchHalf(0x800993f4 + (pitch_index << 1));
    sint32 interpolation_product = slope * remainder;
    uint32 tuning = tone->tuning;
    sint32 interpolation = interpolation_product / step;
    uint32 pitch;
    if ((tuning & 0x80) != 0)
    {
        tuning = tone->tuning;
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        uint32 product = (coefficient * 100) * ((0x100 - tuning) & 0xffff);
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch -= product >> 23;
    }
    else
    {
        uint32 coefficient = this->ReadPitchWord(0x800992a0 + (pitch_index << 2));
        tuning = tone->tuning;
        uint32 product = (coefficient * 100) * tuning;
        pitch = this->ReadPitchHalf(0x800991f4 + (pitch_index << 1));
        pitch += product >> 23;
    }
    pitch += (uint32)interpolation;
    voice = voice_entry->index;
    SpuSetVoicePitch((sint32)voice, (uint16)(pitch & 0xffff));
    voice = voice_entry->index;
    SpuSetVoiceStartAddr((sint32)voice, sample);
    voice = voice_entry->index;
    uint32 adsr_1 = ReadLe16(tone->adsr_1);
    uint32 adsr_2 = ReadLe16(tone->adsr_2);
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


uint32 G3AudioState::MakeSoundHandle(uint32 sound)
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


uint32 G3AudioState::StartSound(uint32 handle, uint32 volume, uint32 pan, uint32 pitch_value)
{
    FUNCTION_MARKER(0x8004c154, "SLUS_008.06");
    uint32 group = (handle >> 8) & 0x0f;
    uint32 bank = Mixer().sequence.data;
    const G3SoundBankHeader *header = sound_bank.Header(bank);
    uint32 tone_index = header ? header->first_tone[group] : r_u16(bank + (group << 1) + 0x60);
    uint32 samples = Mixer().sequence.samples;
    uint32 instrument_offset = header ? header->program_offset[group] : r_u8(bank + group + 0x50);
    tone_index = (tone_index + (handle & 0xff)) & 0xffff;
    uint32 tones = Mixer().sequence.tones;
    uint32 tone_address = tones + (tone_index << 4);
    const G3SoundTone *tone = sound_bank.Tone(tone_address);
    sint16 sample_idx = (sint16)ReadLe16(tone->sample_idx);
    uint32 priority = tone->priority;
    uint32 instrument_index = tone->instrument;
    uint32 note = tone->min_note;
    uint32 instruments = Mixer().sequence.instruments;
    uint32 sample = sound_bank.SampleAddress(samples, sample_idx);
    uint32 instrument_address = instruments + ((instrument_index + instrument_offset) << 3);
    G3AudioVoice *voice_entry = AllocateVoice(priority);
    if (voice_entry == 0)
        return 0;
    volume &= 0xff;
    pan &= 0xff;
    uint32 global_gain = Mixer().global_gain;
    uint32 master_gain = Mixer().sound_volume;
    uint32 pitch_offset = (uint32)(sint32)(sint16)pitch_value;
    const G3SoundInstrument *instrument = sound_bank.Instrument(instrument_address);
    this->StartInstrumentVoice(tone, sample, instrument, note, 0x7f, volume, pan, global_gain, master_gain, voice_entry, pitch_offset);
    voice_entry->handle = handle;
    voice_entry->owner = (uint8)0xd0;
    priority = tone->priority;
    voice_entry->note = (uint8)note;
    voice_entry->priority = (uint8)priority;
    instrument_index = tone->instrument;
    voice_entry->velocity = (uint8)0x7f;
    voice_entry->program = (uint8)instrument_index;
    volume &= 0xff;
    voice_entry->volume = (uint8)volume;
    pan &= 0xff;
    voice_entry->instrument = instrument_address;
    voice_entry->tone = tone_address;
    voice_entry->pan = (uint8)pan;
    return pan;
}


uint32 G3AudioState::StopSound(uint32 handle)
{
    FUNCTION_MARKER(0x8004c2c0, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 released = 0;
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 current_handle = entry->handle;
            if (current_handle == handle)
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


uint32 G3AudioState::UpdateSoundVolumePan(uint32 handle, uint32 volume, uint32 pan)
{
    FUNCTION_MARKER(0x8004c42c, "SLUS_008.06");
    uint32 voice = 0;
    G3AudioVoice *entry;
    for (;;)
    {
        entry = &Mixer().voices[voice];
        if (entry->owner == 0xd0)
        {
            uint32 current_handle = entry->handle;
            if (current_handle == handle)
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
    const G3SoundTone *tone = sound_bank.Tone(entry->tone);
    gain = tone->gain;
    uint32 squared = gain * gain;
    uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
    uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
    left = (left_product >> 14) & 0xffff;
    right = (right_product >> 14) & 0xffff;
    mode = Mixer().flags;
    if ((mode & 1) == 0)
    {
        tone = sound_bank.Tone(entry->tone);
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
    const G3SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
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


uint32 G3AudioState::QueueKeyOn(uint32 mask)
{
    FUNCTION_MARKER(0x8004cccc, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 pending = mix.key_on;
    uint32 result = pending | mask;
    mix.key_on = result;
    return result;
}


uint32 G3AudioState::QueueKeyOff(uint32 mask)
{
    FUNCTION_MARKER(0x8004ccec, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 pending = mix.key_off;
    mix.key_off = pending | mask;
    pending = mix.key_on;
    uint32 result = ~mask;
    mix.key_on = pending & result;
    return result;
}


G3AudioVoice *G3AudioState::AllocateVoice(uint32 priority)
{
    FUNCTION_MARKER(0x8004cd20, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 minimum = 0x7fff;
    G3AudioVoice *candidate = 0;
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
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
            uint32 current_priority = entry->priority;
            if (current_priority < minimum)
            {
                minimum = current_priority;
                candidate = entry;
            }
        }
        ++voice;
    } while (voice < 0x18);
    if ((priority & 0xffff) < minimum)
        return 0;
    if (candidate == 0)
    {
        // preserve the original zero-base access when all voices are locked
        uint32 flags = r_u16(0x12);
        w_u16(0x12, flags | 2);
        return 0;
    }
    uint32 flags = candidate->flags;
    candidate->flags = (uint16)(flags | 2);
    return candidate;
}


uint32 G3AudioState::StopAllSounds()
{
    FUNCTION_MARKER(0x8004c380, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 released = 0;
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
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

uint32 G3AudioState::ReserveVoice(uint32 callback)
{
    FUNCTION_MARKER(0x8004cbf4, "SLUS_008.06");
    G3AudioVoice *entry = AllocateVoice(0xff);
    uint32 mask = 0;
    if (entry != 0)
    {
        uint32 flags = entry->flags;
        mask = entry->mask;
        entry->flags = (uint16)(flags | 1);
    }
    return G3DispatchAllocatedVoice(callback, mask);
}

uint32 G3AudioState::ReleaseBankVoices(uint32 index)
{
    FUNCTION_MARKER(0x800496bc, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 released = 0;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
        uint32 voice_flags = entry->owner;
        uint32 bank_flags = bank->voice_group;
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

uint32 G3AudioState::IsHandlePlaying(uint32 handle)
{
    FUNCTION_MARKER(0x8004bc4c, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
        uint32 owner = entry->owner;
        if (owner == 0xd0)
        {
            uint32 state = mix.status[voice];
            if (state != 0 && state != 2)
            {
                uint32 current_handle = entry->handle;
                if (current_handle == handle)
                    return 1;
            }
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}

uint32 G3AudioState::IsSoundPlaying(uint32 sound, uint32 *audio_source)
{
    FUNCTION_MARKER(0x8004bd98, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 audio = buffer_address;
    if (audio_source != 0)
        *audio_source = audio;
    sound &= 0xffff;
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &mix.voices[voice];
        uint32 owner = entry->owner;
        if (owner == 0xd0)
        {
            uint32 current_sound = (uint16)entry->handle;
            if (current_sound == sound)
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

uint32 G3AudioState::CountPlayingSounds(uint32 sound)
{
    FUNCTION_MARKER(0x8004bee8, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 count = 0;
    sound &= 0xffff;
    for (uint32 index = 0; index < 24; ++index)
    {
        G3AudioVoice *voice = &mix.voices[index];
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

uint32 G3AudioState::PauseVoices()
{
    FUNCTION_MARKER(0x80049a60, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    if ((flags & 8) != 0)
        return 0;
    Mixer().flags = (uint16)(flags | 0xc);
    for (uint32 index = 0; index < 24; ++index)
    {
        G3AudioVoice *voice = &Mixer().voices[index];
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

uint32 G3AudioState::ResumeVoices()
{
    FUNCTION_MARKER(0x80049b44, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    if ((flags & 8) == 0)
        return 0;
    Mixer().flags = (uint16)(flags & 0xfff3);
    for (uint32 index = 0; index < 24; ++index)
    {
        G3AudioVoice *voice = &Mixer().voices[index];
        if ((voice->flags & 1) != 0)
            continue;
        if ((voice->flags & 2) != 0)
            continue;
        uint32 pitch = Mixer().saved_pitch[index];
        SpuSetVoicePitch((sint32)index, (uint16)pitch);
    }
    return 0;
}

uint32 G3AudioState::MuteChannels(uint32 index, uint32 mask)
{
    FUNCTION_MARKER(0x80049810, "SLUS_008.06");
    G3AudioMixer &mix = Mixer();
    uint32 selected = mask & 0xffff;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    uint32 flags = bank->muted_channels;
    bank->muted_channels = (uint16)(flags | mask);
    uint32 voices = 0;
    for (uint32 channel = 0; channel < 16; ++channel)
    {
        if (((selected >> channel) & 1) == 0)
            continue;
        for (uint32 voice_index = 0; voice_index < 24; ++voice_index)
        {
            G3AudioVoice *voice = &mix.voices[voice_index];
            uint32 bank_flags = bank->voice_group;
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

uint32 G3AudioState::UpdateChannelVolume(G3SequenceBankRef bank, uint32 channel)
{
    FUNCTION_MARKER(0x8004a184, "SLUS_008.06");
    channel &= 0xffff;
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &Mixer().voices[voice];
        uint32 bank_flags = bank->voice_group;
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
            const G3SoundTone *tone = sound_bank.Tone(entry->tone);
            gain = tone->gain;
            uint32 squared = gain * gain;
            uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                tone = sound_bank.Tone(entry->tone);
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
            const G3SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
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
            gain = BankVolumeGain(*bank.state);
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
        ++voice;
    } while (voice < 0x18);
    return 0;
}

uint32 G3AudioState::UpdateBankVolume(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004a504, "SLUS_008.06");
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &Mixer().voices[voice];
        uint32 channel_flags = entry->owner;
        uint32 bank_flags = bank->voice_group;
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
            const G3SoundTone *tone = sound_bank.Tone(entry->tone);
            gain = tone->gain;
            uint32 squared = gain * gain;
            uint32 left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            uint32 right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            mode = Mixer().flags;
            if ((mode & 1) == 0)
            {
                tone = sound_bank.Tone(entry->tone);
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
            const G3SoundInstrument *instrument = sound_bank.Instrument(entry->instrument);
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
            gain = BankVolumeGain(*bank.state);
            squared = gain * gain;
            left_product = (uint32)(sint32)(sint16)(left & 0xffff) * squared;
            right_product = (uint32)(sint32)(sint16)(right & 0xffff) * squared;
            left = (left_product >> 14) & 0xffff;
            right = (right_product >> 14) & 0xffff;
            SpuSetVoiceVolume((sint32)voice, (sint16)left, (sint16)right);
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}

uint32 G3AudioState::ReadSequenceVariable(uint32 index)
{
    FUNCTION_MARKER(0x800499fc, "SLUS_008.06");
    index &= 0xffff;
    if (index < 128)
        return Mixer().sequence.variables[index];
    if (index - 128 < sizeof(mixer_storage.banks))
        return ((const uint8 *)&Mixer().banks)[index - 128];
    return r_u8(buffer_address + index + 0x564);
}

uint32 G3AudioState::SetSequenceVolume(uint32 volume)
{
    FUNCTION_MARKER(0x80048718, "SLUS_008.06");
    Mixer().sequence_volume = (uint8)volume;
    if (Mixer().bank_count != 0)
    {
        uint32 index = 0;
        uint32 count;
        do
        {
            G3SequenceBankRef bank = Bank(BankAddress(index));
            ++index;
            UpdateBankVolume(bank);
            count = Mixer().bank_count;
        } while ((index & 0xffff) < count);
    }
    return 0;
}

uint32 G3AudioState::SetSoundVolume(uint32 volume)
{
    FUNCTION_MARKER(0x80048700, "SLUS_008.06");
    Mixer().sound_volume = (uint8)volume;
    return 0;
}

uint32 G3AudioState::SetTickPaused(uint32 paused)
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

uint32 G3AudioState::ClearVoicePause()
{
    FUNCTION_MARKER(0x80049b20, "SLUS_008.06");
    uint32 flags = Mixer().flags;
    Mixer().flags = (uint16)(flags & 0xfff3);
    return 0;
}

uint32 G3AudioState::SetSequenceVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ede8, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.volume_a;
    }
    game_progress.sound.volume_a = volume;
    return SetSequenceVolume(volume & 0xffff);
}

uint32 G3AudioState::SetSoundVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ee30, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.volume_b;
    }
    game_progress.sound.volume_b = volume;
    return SetSoundVolume(volume & 0xffff);
}

uint32 G3AudioState::SetVoiceVolumeOption(uint32 volume)
{
    FUNCTION_MARKER(0x8003ee78, "SLUS_008.06");
    if (volume == 0xffffffff)
    {
        volume = game_progress.sound.volume_c;
    }
    uint32 enabled = (sint32)volume > 0 ? 1 : 0;
    game_progress.sound.volume_c = volume;
    game_progress.sound.enabled_c = (uint8)(enabled);
    return enabled;
}

uint32 G3AudioState::StartGameAudio()
{
    FUNCTION_MARKER(0x8003eb30, "SLUS_008.06");
    BufferBytes(4);
    Start(1, 4, buffer_base);
    game_progress.sound.master_volume = 0x3fff;
    SetSequenceVolumeOption(0x68);
    SetSoundVolumeOption(0x74);
    SetVoiceVolumeOption(0x68);
    game_progress.sound.enabled_a = (uint8)(1);
    game_progress.sound.enabled_b = (uint8)(1);
    game_progress.sound.enabled_c = (uint8)(1);
    game_progress.sound.active = (uint8)(0);
    return SetBankVolumeSource(1, 1);
}

uint32 G3AudioState::SetVoiceEnvelope(uint32 voice, uint32 adsr_1, uint32 adsr_2)
{
    FUNCTION_MARKER(0x8004cde4, "SLUS_008.06");
    uint32 level = adsr_1 & 0x0f;
    uint32 first = adsr_1 & 0xffff;
    uint32 decay = (first >> 4) & 0x0f;
    uint32 attack = (first >> 8) & 0x7f;
    uint32 attack_mode = (adsr_1 & 0x8000) != 0 ? 5 : 1;
    uint32 release = adsr_2 & 0x1f;
    uint32 release_mode = (adsr_2 & 0x20) != 0 ? 7 : 3;
    uint32 sustain = (adsr_2 >> 6) & 0x7f;
    uint32 sustain_mode;
    if ((adsr_2 & 0x4000) != 0)
        sustain_mode = (adsr_2 & 0x8000) != 0 ? 7 : 3;
    else
        sustain_mode = (adsr_2 & 0x8000) != 0 ? 5 : 1;
    return G3Function8008C6D4(voice, attack, decay, sustain, release, level, attack_mode, sustain_mode, release_mode);
}
