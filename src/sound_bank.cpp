#include <stdlib.h>
#include <string.h>

#include "level_code_registry.h"
#include "audio_state.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "psx.h"
#include "psx_spu.h"

// some instrument ranges extend into the following sample table
const SoundTone *SoundBank::Tone(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.bytes >= sizeof(SoundTone) && offset <= file.bytes - sizeof(SoundTone))
        return (const SoundTone *)(file.data + offset);
    return 0;
}

const SoundInstrument *SoundBank::Instrument(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.bytes >= sizeof(SoundInstrument) && offset <= file.bytes - sizeof(SoundInstrument))
        return (const SoundInstrument *)(file.data + offset);
    return 0;
}

const SoundBankHeader *SoundBank::Header(uint32 address) const
{
    if (address != file.address || (address & 3) != 0 || file.bytes < sizeof(SoundBankHeader))
        return 0;
    return (const SoundBankHeader *)file.data;
}

uint32 SoundBank::SequenceAddress(uint32 table, uint16 sequence) const
{
    uint32 address = table + ((uint32)sequence << 2);
    uint32 offset = address - file.address;
    if (!file.data || offset > file.bytes || file.bytes - offset < 4)
        abort();
    uint32 sequence_address;
    memcpy(&sequence_address, file.data + offset, sizeof(sequence_address));
    return sequence_address;
}

bool SoundBank::SampleAddress(uint32 table, sint16 sample_idx, uint32 &sample) const
{
    // a signed index of -1 selects the word immediately before the sample table
    uint32 address = table + ((uint32)(sint32)sample_idx << 2);
    uint32 offset = address - file.address;
    if (file.bytes < 4 || offset > file.bytes - 4)
        return false;
    memcpy(&sample, file.data + offset, sizeof(sample));
    return true;
}

static void MakeSoundArchiveName(const uint8 *source, uint8 *output, const char *suffix)
{
    uint32 index = 0;
    while (source[index] != 0)
    {
        output[index] = source[index];
        ++index;
    }
    for (uint32 suffix_idx = 0; suffix_idx < 5; ++suffix_idx)
    {
        output[index + suffix_idx] = (uint8)suffix[suffix_idx];
    }
}

uint32 AudioState::LoadLevelAudio(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ebe0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    SetTickPaused(1);
    if (game_progress.sound.active != 0)
        ClearBankReverb();
    game_progress.sound.active = 0;
    uint8 name[0x58];
    MakeSoundArchiveName(filename, name, ".snd");
    OwnedArchiveFile sound;
    sound.ReadFile(name, frame);
    uint32 error = LoadSequenceBank(sound);
    if (error != 0)
    {
        SetTickPaused(0);
        return error;
    }
    EnableBankReverb();
    game_progress.mempack.Push();
    MakeSoundArchiveName(filename, name, ".smp");
    OwnedArchiveFile samples;
    samples.ReadSectors(name, frame);
    if (!samples.file.data || samples.file.bytes < 8)
        abort();
    uint32 sample_bytes;
    memcpy(&sample_bytes, samples.file.data + 4, sizeof(sample_bytes));
    uint32 sample_transfer = sample_bytes > 0x7eff0 ? 0x7eff0 : sample_bytes;
    // rounded SPU reads can extend up to 48 bytes past the shipped sample files
    uint32 sample_span = (sample_transfer + 0x3f) & ~(uint32)0x3f;
    if (sample_transfer > samples.file.bytes - 8 || sample_span > samples.capacity - 8)
        abort();
    LoadSampleBank(samples.file.data + 8, sample_transfer);
    samples.ReleasePadding();
    samples.Clear();
    game_progress.mempack.Pop();
    ResetCommon();
    uint32 target = (uint32)(sint32)(sint16)game_progress.sound.master_volume;
    ScheduleMasterFade(target, 0x100);
    game_progress.sound.active = 1;
    return SetTickPaused(0);
}

uint32 AudioState::PackBankMagic(uint32 magic_byte0, uint32 magic_byte1, uint32 magic_byte2, uint32 magic_byte3)
{
    FUNCTION_MARKER(0x80048d94, "SLUS_008.06");
    return (magic_byte3 & 0xff) | ((magic_byte2 & 0xff) << 8) | ((magic_byte1 & 0xff) << 16) | (magic_byte0 << 24);
}

uint32 AudioState::LoadSequenceBank(OwnedArchiveFile &incoming)
{
    FUNCTION_MARKER(0x80048dbc, "SLUS_008.06");
    const LoadedArchiveFile sound = incoming.file;
    uint32 data = sound.address;
    if (!sound.data || (data & 3) || sound.bytes < sizeof(SoundBankHeader))
        abort();
    const SoundBankHeader &header = *(const SoundBankHeader *)sound.data;
    if (header.magic != PackBankMagic(0x61, 0x53, 0x4e, 0x44))
        return 0x1001;
    if (header.version != 0x106)
        return 0x1002;

    uint32 instruments = header.instrument_offset;
    uint32 instrument_bytes = header.instrument_count * (uint32)sizeof(SoundInstrument);
    uint32 tone_bytes = header.tone_count * (uint32)sizeof(SoundTone);
    uint32 sample_bytes = header.sample_count * 4;
    uint32 sequence_bytes = header.sequence_count * 4;
    uint32 label_bytes = header.label_count * 4;
    uint32 table_bytes = instrument_bytes + tone_bytes + sample_bytes + sequence_bytes + label_bytes;
    if (instruments < sizeof(header) || instruments > sound.bytes || table_bytes > sound.bytes - instruments)
        abort();

    sound_bank.Take(incoming);
    SequenceState &sequence = Mixer().sequence;
    sequence.instruments = data + instruments;
    sequence.tones = sequence.instruments + instrument_bytes;
    sequence.data = data;
    sequence.samples = sequence.tones + tone_bytes;
    sequence.sequences = sequence.samples + sample_bytes;
    sequence.labels = sequence.sequences + sequence_bytes;
    uint32 payload = sequence.labels + label_bytes;
    uint8 *entries = sound.data + (sequence.sequences - data);
    for (uint32 index = 0; index < header.sequence_count; ++index)
    {
        uint8 *entry = entries + index * 4;
        uint32 sequence_address;
        memcpy(&sequence_address, entry, sizeof(sequence_address));
        sequence_address += payload;
        memcpy(entry, &sequence_address, sizeof(sequence_address));
    }
    for (uint32 index = 0; index < SequenceState::variable_count; ++index)
    {
        sequence.variables[index] = 0;
    }
    return 0;
}

uint32 AudioState::LoadSampleBank(const uint8 *samples, uint32 transfer_bytes)
{
    FUNCTION_MARKER(0x80048ef0, "SLUS_008.06");
    SpuSetTransferStartAddr(0x3010);
    SpuWrite(samples, transfer_bytes);
    const SequenceState &sequence = Mixer().sequence;
    const SoundBankHeader *header = sound_bank.Header(sequence.data);
    if (!header)
        abort();
    const LoadedArchiveFile &sound = sound_bank.file;
    uint32 offset = sequence.samples - sound.address;
    if (offset > sound.bytes || header->sample_count > (sound.bytes - offset) / 4)
        abort();
    for (uint32 index = 0; index < header->sample_count; ++index)
    {
        uint8 *entry = sound.data + offset + index * 4;
        uint32 sample_address;
        memcpy(&sample_address, entry, sizeof(sample_address));
        sample_address += 0x3010;
        memcpy(entry, &sample_address, sizeof(sample_address));
    }
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    return 0;
}

uint32 AudioState::ReverbMode()
{
    FUNCTION_MARKER(0x80049040, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    const SoundBankHeader *header = sound_bank.Header(bank);
    return header ? header->reverb_mode : 0;
}

uint32 AudioState::ReverbDepth()
{
    FUNCTION_MARKER(0x80049060, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    const SoundBankHeader *header = sound_bank.Header(bank);
    return header ? (uint32)(sint32)header->reverb_depth : 0;
}

uint32 AudioState::WaitForSampleTransfer()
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

uint32 AudioState::EnableBankReverb()
{
    FUNCTION_MARKER(0x800490bc, "SLUS_008.06");
    uint32 mode = ReverbMode();
    SetGameReverbMode(mode & 0xffff);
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
    SetGameReverbDepth(left, right);
    SpuSetReverb(1);
    return 0;
}

uint32 AudioState::ClearBankReverb()
{
    FUNCTION_MARKER(0x80049144, "SLUS_008.06");
    if (WaitForSampleTransfer() != 0)
    {
        uint32 mode = ReverbMode();
        SpuClearReverbWorkArea((sint32)(mode & 0xffff));
    }
    return 0;
}

uint32 AudioState::SequenceCount()
{
    FUNCTION_MARKER(0x8004917c, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    if (bank == 0)
        return 0;
    const SoundBankHeader *header = sound_bank.Header(bank);
    return header ? header->sequence_count : 0;
}
