#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "script_suspension.h"
#include "psx_spu.h"

uint32 SequenceEvent::DispatchStatus(uint32 index, SequenceBank *bank)
{
    switch (index)
    {
        case 0:
            IgnoreStatusGroup8();
            return 0x80049df4;
        case 1:
            return PlayNote(bank);
        case 2:
            IgnoreStatusGroupA();
            return 0x8004aa4c;
        case 3:
            return DispatchController(bank);
        case 4:
            return ChangeProgram(bank);
        case 5:
            IgnoreStatusGroupD();
            return 0x8004aaac;
        case 6:
            return BendPitch(bank);
        case 7:
            IgnoreStatusGroupF();
            return 0x8004aafc;
        default:
            return 0;
    }
}

uint32 SequenceEvent::DispatchControl(uint32 index, SequenceBank *bank)
{
    switch (index)
    {
        case 0:
            return SelectProgramGroup(bank);
        case 7:
            return ChangeVolume(bank);
        case 10:
            return ChangePan(bank);
        case 11:
            return NotifyParameter(bank);
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 12:
        case 13:
        case 14:
        case 15:
            IgnoreUnusedController();
            return 0x8004ac30;
        default:
            return 0;
    }
}

uint32 SequenceEvent::DispatchSpecial(uint32 index, SequenceBank *bank)
{
    switch (index)
    {
        case 0:
            return SelectChannel(bank);
        case 1:
            return SelectBank(bank);
        case 2:
            return AssignSequence(bank);
        case 3:
            IgnoreSpecialCommand3();
            return 0x8004adc4;
        case 4:
            IgnoreSpecialCommand4();
            return 0x8004adcc;
        case 5:
            return ChangeTempo(bank);
        case 6:
            return CopyTempo(bank);
        case 7:
            IgnoreSpecialCommand7();
            return 0x8004ae40;
        case 8:
            return StartBank(bank);
        case 9:
            return StopBank(bank);
        case 10:
            return PauseBank(bank);
        case 11:
            return ResumeBank(bank);
        case 12:
            IgnoreSpecialCommand12();
            return 0x8004af30;
        case 13:
            IgnoreSpecialCommand13();
            return 0x8004af38;
        case 14:
            return SetBankVolume(bank);
        case 15:
            return SetBankPan(bank);
        case 16:
            return SetChannelVolume(bank);
        case 17:
            return SetChannelPan(bank);
        case 18:
            return MuteChannel(bank);
        case 19:
            return UnmuteChannel(bank);
        case 20:
            return MuteMask(bank);
        case 21:
            return UnmuteMask(bank);
        case 22:
            IgnoreSpecialCommand22();
            return 0x8004b1a4;
        case 23:
            IgnoreSpecialCommand23();
            return 0x8004b1ac;
        case 24:
            IgnoreSpecialCommand24();
            return 0x8004b1b4;
        case 25:
            IgnoreSpecialCommand25();
            return 0x8004b1bc;
        case 26:
            return SetChannelProgram(bank);
        case 27:
            IgnoreSpecialCommand27();
            return 0x8004b1dc;
        case 28:
            IgnoreSpecialCommand28();
            return 0x8004b1e4;
        case 29:
            IgnoreSpecialCommand29();
            return 0x8004b1ec;
        case 30:
            IgnoreSpecialCommand30();
            return 0x8004b1f4;
        case 31:
            IgnoreSpecialCommand31();
            return 0x8004b1fc;
        case 32:
            IgnoreSpecialCommand32();
            return 0x8004b204;
        case 33:
            IgnoreSpecialCommand33();
            return 0x8004b20c;
        case 34:
            return StoreSequenceNumber(bank);
        case 35:
            return StoreTempo(bank);
        case 36:
            return StoreBankStatus(bank);
        case 37:
            return StoreBankVolume(bank);
        case 38:
            return StoreBankPan(bank);
        case 39:
            return StoreChannelVolume(bank);
        case 40:
            return StoreChannelPan(bank);
        case 41:
            return StoreMuteMask(bank);
        case 42:
            IgnoreSpecialCommand42();
            return 0x8004b3e4;
        case 43:
            IgnoreSpecialCommand43();
            return 0x8004b3a0;
        case 44:
            return StoreChannelProgram(bank);
        case 45:
            IgnoreSpecialCommand45();
            return 0x8004b3dc;
        case 46:
            IgnoreSpecialCommand46();
            return 0x8004b658;
        case 47:
            IgnoreSpecialCommand47();
            return 0x8004b660;
        case 48:
            IgnoreSpecialCommand48();
            return 0x8004b668;
        case 49:
            IgnoreSpecialCommand49();
            return 0x8004b670;
        case 50:
            return Jump(bank);
        case 51:
            return AssignVariable();
        case 52:
            return CopyVariable();
        case 53:
            return AddVariable();
        case 54:
            return SubtractVariable();
        case 55:
            return SetVariableBits();
        case 56:
            return ClearVariableBits();
        case 57:
            return JumpIfEqual(bank);
        case 58:
            return JumpIfNotEqual(bank);
        case 59:
            return JumpIfLess(bank);
        case 60:
            return JumpIfGreater(bank);
        case 61:
            return JumpIfLessOrEqual(bank);
        case 62:
            return JumpIfGreaterOrEqual(bank);
        case 63:
            return JumpIfAllBitsSet(bank);
        case 64:
            return JumpIfComplementMatches(bank);
        case 65:
            return SubstituteFirst(bank);
        case 66:
            return SubstituteSecond(bank);
        case 67:
            return SubstituteThird(bank);
        case 68:
            return EndSequence(bank);
        case 69:
            return audio_state.StartSoundCommand(*this);
        case 70:
            return audio_state.StopSoundCommand(*this);
        case 71:
            return audio_state.UpdateSoundCommand(*this);
        case 72:
            return JumpSelectedBank(bank);
        case 73:
            return EnableChannelUpdates(bank);
        case 74:
            return DisableChannelUpdates(bank);
        case 75:
            return MuteVariableMask(bank);
        default:
            return 0;
    }
}

uint32 SequenceEvent::Dispatch(SequenceBank *bank)
{
    FUNCTION_MARKER(0x80049d50, "SLUS_008.06");
    uint32 status = status_byte;
    if ((status & 0x80) != 0)
        return DispatchStatus((status >> 4) & 7, bank);
    ResolveArguments(bank);
    status = status_byte;
    if (status >= 0x4c)
        return 0;
    return DispatchSpecial(status & 0x7f, bank);
}

void SequenceEvent::IgnoreStatusGroup8()
{
    FUNCTION_MARKER(0x80049df4, "SLUS_008.06");
}

uint32 SequenceEvent::PlayNote(SequenceBank *bank)
{
    FUNCTION_MARKER(0x80049dfc, "SLUS_008.06");
    uint32 channel = status_byte & 0x0f;
    uint32 flags = bank->muted_channels;
    if (((flags >> channel) & 1) != 0)
        return 0xff;
    uint32 program = bank->program[channel];
    if (program == 0xff)
        return 0xff;
    uint32 velocity = arguments[1];
    uint32 note = arguments[0];
    if (velocity != 0)
    {
        uint32 program_offset = bank->program_offset[channel];
        uint32 instruments = audio_state.Mixer().sequence.instruments;
        uint32 tones = audio_state.Mixer().sequence.tones;
        uint32 instrument_address = instruments + ((program + program_offset) << 3);
        const SoundInstrument *instrument = audio_state.sound_bank.Instrument(instrument_address);
        if (!instrument)
            return 0;
        uint32 index = instrument->first_tone;
        uint32 count = instrument->tone_count;
        if (index >= index + count)
            return 0;
        do
        {
            uint32 tone_address = tones + ((index & 0xffff) << 4);
            const SoundTone *tone = audio_state.sound_bank.Tone(tone_address);
            if (!tone)
                return 0;
            uint32 minimum = tone->min_note;
            if (note >= minimum)
            {
                uint32 maximum = tone->max_note;
                if (note <= maximum)
                {
                    uint32 priority = tone->priority;
                    uint32 bank_idx = bank->index;
                    priority = (priority - (channel - 0x0f) + (bank_idx << 4)) & 0xffff;
                    sint16 sample_idx = tone->sample_idx;
                    uint32 samples = audio_state.Mixer().sequence.samples;
                    uint32 sample;
                    if (!audio_state.sound_bank.SampleAddress(samples, sample_idx, sample))
                        return 0;
                    const uint8 *source = bank->volume_src;
                    if (!audio_state.IsBankVolumeSource(source))
                        return 0;
                    uint32 bend = bank->pitch_bend[channel];
                    PitchPosition position;
                    AudioVoice *entry = audio_state.pitch_table.Locate(*tone, note, bend, position) ? audio_state.AllocateVoice(priority) : 0;
                    if (entry != 0)
                    {
                        velocity = arguments[1];
                        uint32 volume = bank->channel_volume[channel];
                        uint32 pan = bank->channel_pan[channel];
                        uint32 global_gain = bank->volume;
                        uint32 master_gain = *source;
                        if (tone->bend_range && bend != 0x2000)
                            audio_state.StartInstrumentVoiceBent(tone, sample, instrument, position, velocity, volume, pan, global_gain, master_gain, entry);
                        else
                            audio_state.StartInstrumentVoice(tone, sample, instrument, position.index, velocity, volume, pan, global_gain, master_gain, entry, 0);
                        entry->handle = 0;
                        uint32 grp = bank->voice_grp;
                        entry->owner = (uint8)(channel | grp);
                        priority = tone->priority;
                        entry->note = (uint8)note;
                        entry->priority = (uint8)priority;
                        program = bank->program[channel];
                        entry->program = (uint8)program;
                        velocity = arguments[1];
                        entry->velocity = (uint8)velocity;
                        volume = bank->channel_volume[channel];
                        entry->volume = (uint8)volume;
                        pan = bank->channel_pan[channel];
                        entry->instrument = instrument_address;
                        entry->tone = tone_address;
                        entry->pan = (uint8)pan;
                    }
                }
            }
            ++index;
            uint32 tone_start = instrument->first_tone;
            count = instrument->tone_count;
            if (index > 0xffff || index >= tone_start + count)
                return 0;
        } while (true);
    }
    uint32 voice = 0;
    do
    {
        AudioVoice *entry = &audio_state.Mixer().voices[voice];
        uint32 grp = bank->voice_grp;
        uint32 owner = entry->owner;
        if (owner == (grp | channel))
        {
            uint32 cur_note = entry->note;
            if (cur_note == note)
            {
                uint32 state = audio_state.Mixer().status[voice];
                if (state != 0 && state != 2)
                {
                    uint32 released = audio_state.Mixer().key_off;
                    uint32 bit = entry->mask;
                    audio_state.Mixer().key_off = released | bit;
                    bit = entry->mask;
                    uint32 pending = audio_state.Mixer().key_on;
                    audio_state.Mixer().key_on = pending & ~bit;
                    entry->owner = (uint8)0xff;
                }
            }
        }
        ++voice;
    } while (voice < 0x18);
    return 0;
}

void SequenceEvent::IgnoreStatusGroupA()
{
    FUNCTION_MARKER(0x8004aa4c, "SLUS_008.06");
}

uint32 SequenceEvent::DispatchController(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004aa54, "SLUS_008.06");
    uint32 command = arguments[0];
    return DispatchControl(command & 0x0f, bank);
}

uint32 SequenceEvent::ChangeProgram(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004aa94, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 value = arguments[0];
    channel &= 0x0f;
    bank->program[channel] = (uint8)value;
    return channel;
}

void SequenceEvent::IgnoreStatusGroupD()
{
    FUNCTION_MARKER(0x8004aaac, "SLUS_008.06");
}

uint32 SequenceEvent::BendPitch(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004aab4, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 high = arguments[1];
    uint32 low = arguments[0];
    channel &= 0x0f;
    uint32 value = low | (high << 7);
    bank->pitch_bend[channel] = (uint16)value;
    return audio_state.UpdateChannelPitch(bank, channel);
}

void SequenceEvent::IgnoreStatusGroupF()
{
    FUNCTION_MARKER(0x8004aafc, "SLUS_008.06");
}

uint32 SequenceEvent::SelectProgramGroup(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ab04, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 index = arguments[1];
    channel &= 0xf;
    if (index >= 0x10)
        return 0x800a0000;
    uint32 table = audio_state.Mixer().sequence.data;
    const SoundBankHeader *header = audio_state.sound_bank.Header(table);
    if (!header)
        return 0x800a0000;
    uint32 value = header->program_offset[index];
    uint32 result = bank->ReturnToken() + channel;
    bank->program_offset[channel] = (uint8)value;
    return result;
}

uint32 SequenceEvent::ChangeVolume(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ab48, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 value = arguments[1];
    channel &= 0x0f;
    bank->channel_volume[channel] = (uint8)value;
    uint32 flags = bank->live_channels;
    if (((flags >> channel) & 1) != 0)
        return audio_state.UpdateChannelVolume(bank, channel);
    return 0;
}

uint32 SequenceEvent::ChangePan(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ab98, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 value = arguments[1];
    channel &= 0xf;
    bank->channel_pan[channel] = (uint8)value;
    uint32 flags = bank->live_channels;
    if (((flags >> channel) & 1) == 0)
        return 0;
    return audio_state.UpdateChannelVolume(bank, channel);
}

uint32 SequenceEvent::NotifyParameter(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004abe8, "SLUS_008.06");
    uint32 audio = audio_state.MixerToken();
    SequenceState::ParameterCallback target = audio_state.Mixer().sequence.parameter_callback;
    if (!target)
        return audio;
    uint32 parameter = status_byte;
    uint32 owner = audio_state.Mixer().sequence.parameter_owner;
    uint32 bank_idx = context->index;
    uint32 value = arguments[1];
    return target(owner, bank_idx, parameter & 0xf, value);
}

void SequenceEvent::IgnoreUnusedController()
{
    FUNCTION_MARKER(0x8004ac30, "SLUS_008.06");
}

uint32 SequenceEvent::ResolveArguments(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ac38, "SLUS_008.06");
    uint32 status = status_byte;
    if (status - 0x41 < 3)
        return 1;
    uint32 flags = bank->flags;
    if ((flags & 2) != 0)
    {
        bank->flags = (uint16)(flags & 0xfffd);
        uint32 index = arguments[0];
        uint32 value = audio_state.ReadSequenceVariable(index);
        arguments[0] = (uint8)(value);
        flags = bank->flags;
    }
    if ((flags & 4) != 0)
    {
        bank->flags = (uint16)(flags & 0xfffb);
        uint32 index = arguments[1];
        uint32 value = audio_state.ReadSequenceVariable(index);
        arguments[1] = (uint8)(value);
    }
    flags = bank->flags;
    uint32 result = flags & 0xfff7;
    if ((flags & 8) != 0)
    {
        bank->flags = (uint16)result;
        uint32 index = arguments[2];
        result = audio_state.ReadSequenceVariable(index);
        arguments[2] = (uint8)(result);
    }
    return result;
}

uint32 SequenceEvent::SelectChannel(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ad00, "SLUS_008.06");
    uint32 value = arguments[0];
    if (value >= 0x10)
        return 0;
    bank->sel_channel = (uint8)value;
    return 1;
}

uint32 SequenceEvent::SelectBank(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ad20, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 count = audio_state.Mixer().bank_count;
    if (index < count)
    {
        SequenceBank *target = audio_state.BankAt(index);
        if (!target)
            return 0x7f;
        bank->sel_idx = (uint8)index;
        return target->ReturnToken();
    }
    if (index == 0x7f)
    {
        uint32 own_idx = bank->index;
        bank->sel_idx = (uint8)own_idx;
        return own_idx;
    }
    return 0x7f;
}

uint32 SequenceEvent::AssignSequence(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ad74, "SLUS_008.06");
    uint32 sequence = arguments[0];
    uint32 count = audio_state.SequenceCount();
    if (sequence >= (count & 0xffff))
        return 0;
    uint32 index = bank->sel_idx;
    return audio_state.AssignSequence(sequence, index);
}

void SequenceEvent::IgnoreSpecialCommand3()
{
    FUNCTION_MARKER(0x8004adc4, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand4()
{
    FUNCTION_MARKER(0x8004adcc, "SLUS_008.06");
}

uint32 SequenceEvent::ChangeTempo(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004add4, "SLUS_008.06");
    uint32 value = arguments[0] << 16;
    uint32 part = arguments[1];
    value |= part << 8;
    part = arguments[2];
    value |= part;
    SequenceBank *target = audio_state.BankAt(bank->sel_idx);
    if (!target)
        return 0;
    uint32 divisor = target->divisor;
    SequenceTempo tempo = {value, (uint16)divisor};
    uint32 index = bank->sel_idx;
    return audio_state.SetTempo(index, tempo);
}

void SequenceEvent::IgnoreSpecialCommand7()
{
    FUNCTION_MARKER(0x8004ae40, "SLUS_008.06");
}

uint32 SequenceEvent::CopyTempo(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004ae48, "SLUS_008.06");
    uint32 sequence = arguments[0];
    uint32 count = audio_state.SequenceCount();
    if (sequence >= (count & 0xffff))
        return 0;
    SequenceTempo tempo = audio_state.ReadTempo(sequence);
    uint32 index = bank->sel_idx;
    return audio_state.SetTempo(index, tempo);
}

uint32 SequenceEvent::StartBank(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004aea0, "SLUS_008.06");
    uint32 index = bank->sel_idx;
    return audio_state.StartSequence(index);
}

uint32 SequenceEvent::StopBank(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004aec4, "SLUS_008.06");
    uint32 index = context->sel_idx;
    return audio_state.StopSequence(index);
}

uint32 SequenceEvent::PauseBank(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004aee8, "SLUS_008.06");
    uint32 index = context->sel_idx;
    return audio_state.PauseSequence(index);
}

uint32 SequenceEvent::ResumeBank(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004af0c, "SLUS_008.06");
    uint32 index = context->sel_idx;
    return audio_state.ResumeSequence(index);
}

void SequenceEvent::IgnoreSpecialCommand12()
{
    FUNCTION_MARKER(0x8004af30, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand13()
{
    FUNCTION_MARKER(0x8004af38, "SLUS_008.06");
}

uint32 SequenceEvent::SetBankVolume(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004af40, "SLUS_008.06");
    uint32 volume = arguments[0];
    SequenceBank *target = audio_state.BankAt(bank->sel_idx);
    if (!target)
        return 0;
    target->volume = (uint8)volume;
    return audio_state.UpdateBankVolume(target);
}

uint32 SequenceEvent::SetBankPan(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004af74, "SLUS_008.06");
    uint32 value = arguments[0];
    SequenceBank *bank = audio_state.BankAt(context->sel_idx);
    if (!bank)
        return 0;
    bank->pan = (uint8)value;
    return audio_state.UpdateBankVolume(bank);
}

uint32 SequenceEvent::SetChannelVolume(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004afa8, "SLUS_008.06");
    SequenceBank *bank = audio_state.BankAt(context->sel_idx);
    if (!bank)
        return 0;
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0;
    uint32 value = arguments[0];
    bank->channel_volume[channel] = (uint8)value;
    return audio_state.UpdateChannelVolume(bank, channel);
}

uint32 SequenceEvent::SetChannelPan(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004afe4, "SLUS_008.06");
    SequenceBank *bank = audio_state.BankAt(context->sel_idx);
    if (!bank)
        return 0;
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0;
    uint32 value = arguments[0];
    bank->channel_pan[channel] = (uint8)value;
    return audio_state.UpdateChannelVolume(bank, channel);
}

uint32 SequenceEvent::EnableChannelUpdates(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b020, "SLUS_008.06");
    SequenceBank *bank = audio_state.BankAt(context->sel_idx);
    if (!bank)
        return 0;
    uint32 channel = context->sel_channel;
    uint32 flags = bank->live_channels;
    uint32 result = flags | (uint32(1) << (channel & 31));
    bank->live_channels = (uint16)result;
    return result;
}

uint32 SequenceEvent::DisableChannelUpdates(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b040, "SLUS_008.06");
    uint32 channel = context->sel_channel;
    SequenceBank *bank = audio_state.BankAt(context->sel_idx);
    if (!bank)
        return 0;
    uint32 flags = bank->live_channels;
    uint32 result = flags & ~(uint32(1) << (channel & 31));
    bank->live_channels = (uint16)result;
    return result;
}

uint32 SequenceEvent::MuteChannel(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b064, "SLUS_008.06");
    uint32 channel = context->sel_channel;
    uint32 index = context->sel_idx;
    uint32 mask = (uint32(1) << (channel & 31)) & 0xffff;
    return audio_state.MuteChannels(index, mask);
}

uint32 SequenceEvent::UnmuteChannel(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b094, "SLUS_008.06");
    uint32 channel = context->sel_channel;
    uint32 index = context->sel_idx;
    uint32 mask = (uint32(1) << (channel & 31)) & 0xffff;
    return audio_state.UnmuteChannels(index, mask);
}

uint32 SequenceEvent::MuteMask(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b0c4, "SLUS_008.06");
    uint32 high = arguments[1];
    uint32 low = arguments[0];
    uint32 index = context->sel_idx;
    return audio_state.MuteChannels(index, low | (high << 8));
}

uint32 SequenceEvent::MuteVariableMask(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b0f4, "SLUS_008.06");
    uint32 low_idx = arguments[0];
    uint32 high_idx = arguments[1];
    if (low_idx >= 128)
        return 0;
    if (high_idx >= 128)
        return 0x800a0000;
    uint32 index = context->sel_idx;
    uint32 high = audio_state.Mixer().sequence.variables[high_idx];
    uint32 low = audio_state.Mixer().sequence.variables[low_idx];
    uint32 mask = low | (high << 8);
    audio_state.UnmuteChannels(index, (~mask) & 0xffff);
    index = context->sel_idx;
    return audio_state.MuteChannels(index, mask);
}

uint32 SequenceEvent::UnmuteMask(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b174, "SLUS_008.06");
    uint32 high = arguments[1];
    uint32 low = arguments[0];
    uint32 index = context->sel_idx;
    return audio_state.UnmuteChannels(index, low | (high << 8));
}

void SequenceEvent::IgnoreSpecialCommand22()
{
    FUNCTION_MARKER(0x8004b1a4, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand23()
{
    FUNCTION_MARKER(0x8004b1ac, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand24()
{
    FUNCTION_MARKER(0x8004b1b4, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand25()
{
    FUNCTION_MARKER(0x8004b1bc, "SLUS_008.06");
}

uint32 SequenceEvent::SetChannelProgram(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b1c4, "SLUS_008.06");
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0;
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0;
    uint32 value = arguments[0];
    uint32 result = owner->ReturnToken() + channel;
    owner->program[channel] = (uint8)value;
    return result;
}

void SequenceEvent::IgnoreSpecialCommand27()
{
    FUNCTION_MARKER(0x8004b1dc, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand28()
{
    FUNCTION_MARKER(0x8004b1e4, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand29()
{
    FUNCTION_MARKER(0x8004b1ec, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand30()
{
    FUNCTION_MARKER(0x8004b1f4, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand31()
{
    FUNCTION_MARKER(0x8004b1fc, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand32()
{
    FUNCTION_MARKER(0x8004b204, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand33()
{
    FUNCTION_MARKER(0x8004b20c, "SLUS_008.06");
}

uint32 SequenceEvent::StoreSequenceNumber(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b214, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = (uint8)owner->sequence_number;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 SequenceEvent::StoreTempo(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b244, "SLUS_008.06");
    uint32 low_byte_idx = arguments[0];
    uint32 mid_byte_idx = arguments[1];
    uint32 high_byte_idx = arguments[2];
    if (low_byte_idx >= 128 || mid_byte_idx >= 128 || high_byte_idx >= 128)
        return 0;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0;
    uint32 bank_tempo = owner->tempo;
    audio_state.Mixer().sequence.variables[low_byte_idx] = (uint8)bank_tempo;
    audio_state.Mixer().sequence.variables[mid_byte_idx] = (uint8)(bank_tempo >> 8);
    uint32 high_byte_token = audio_state.MixerToken() + high_byte_idx;
    audio_state.Mixer().sequence.variables[high_byte_idx] = (uint8)(bank_tempo >> 16);
    return high_byte_token;
}

uint32 SequenceEvent::StoreBankStatus(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b2b4, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = (uint8)owner->status;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 SequenceEvent::StoreMuteMask(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b2e4, "SLUS_008.06");
    uint32 low_byte_idx = arguments[0];
    uint32 high_byte_idx = arguments[1];
    if (low_byte_idx >= 128 || high_byte_idx >= 128)
        return 0;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0;
    uint32 low_mask = (uint8)owner->muted_channels;
    audio_state.Mixer().sequence.variables[low_byte_idx] = (uint8)low_mask;
    uint32 high_mask = owner->muted_channels >> 8;
    audio_state.Mixer().sequence.variables[high_byte_idx] = (uint8)high_mask;
    return high_mask;
}

uint32 SequenceEvent::StoreChannelVolume(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b338, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0x800a0000;
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = owner->channel_volume[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 SequenceEvent::StoreChannelPan(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b36c, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0x800a0000;
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = owner->channel_pan[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

void SequenceEvent::IgnoreSpecialCommand43()
{
    FUNCTION_MARKER(0x8004b3a0, "SLUS_008.06");
}

uint32 SequenceEvent::StoreChannelProgram(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b3a8, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->sel_channel;
    if (channel >= 16)
        return 0x800a0000;
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = owner->program[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

void SequenceEvent::IgnoreSpecialCommand45()
{
    FUNCTION_MARKER(0x8004b3dc, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand42()
{
    FUNCTION_MARKER(0x8004b3e4, "SLUS_008.06");
}

uint32 SequenceEvent::StoreBankVolume(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b3ec, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = owner->volume;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 SequenceEvent::StoreBankPan(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b41c, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = owner->pan;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 SequenceEvent::AssignVariable()
{
    FUNCTION_MARKER(0x8004b44c, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 value = arguments[0];
    if (index >= 0x80)
        return 0x800a0000;
    uint32 target = audio_state.MixerToken() + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return target;
}

uint32 SequenceEvent::CopyVariable()
{
    FUNCTION_MARKER(0x8004b478, "SLUS_008.06");
    uint32 source = arguments[0];
    uint32 destination = arguments[1];
    if (source >= 128)
        return 0;
    if (destination >= 128)
        return 0x800a0000;
    uint32 audio = audio_state.MixerToken();
    uint32 value = audio_state.Mixer().sequence.variables[source];
    uint32 result = audio + destination;
    audio_state.Mixer().sequence.variables[destination] = (uint8)value;
    return result;
}

uint32 SequenceEvent::AddVariable()
{
    FUNCTION_MARKER(0x8004b4b8, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 value = arguments[0];
    if (index >= 0x80)
        return 0x800a0000;
    uint32 previous = audio_state.Mixer().sequence.variables[index];
    uint32 result = value + previous;
    audio_state.Mixer().sequence.variables[index] = (uint8)result;
    return result;
}

uint32 SequenceEvent::SubtractVariable()
{
    FUNCTION_MARKER(0x8004b4f0, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 operand = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    uint32 value = audio_state.Mixer().sequence.variables[index];
    uint32 result = value - operand;
    audio_state.Mixer().sequence.variables[index] = (uint8)result;
    return result;
}

uint32 SequenceEvent::SetVariableBits()
{
    FUNCTION_MARKER(0x8004b528, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 operand = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    uint32 value = audio_state.Mixer().sequence.variables[index];
    uint32 result = operand | value;
    audio_state.Mixer().sequence.variables[index] = (uint8)result;
    return result;
}

uint32 SequenceEvent::ClearVariableBits()
{
    FUNCTION_MARKER(0x8004b560, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 operand = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    uint32 value = audio_state.Mixer().sequence.variables[index];
    uint32 result = value & ~operand;
    audio_state.Mixer().sequence.variables[index] = (uint8)result;
    return result;
}

void SequenceEvent::IgnoreSpecialCommand46()
{
    FUNCTION_MARKER(0x8004b658, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand47()
{
    FUNCTION_MARKER(0x8004b660, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand48()
{
    FUNCTION_MARKER(0x8004b668, "SLUS_008.06");
}

void SequenceEvent::IgnoreSpecialCommand49()
{
    FUNCTION_MARKER(0x8004b670, "SLUS_008.06");
}

uint32 SequenceEvent::Jump(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004b678, "SLUS_008.06");
    uint32 label = arguments[0];
    return audio_state.SeekLabel(bank, label);
}

uint32 SequenceEvent::JumpSelectedBank(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b6a0, "SLUS_008.06");
    uint32 label = arguments[0];
    SequenceBank *owner = audio_state.BankAt(context->sel_idx);
    if (!owner)
        return 0;
    return audio_state.SeekLabel(owner, label);
}

uint32 SequenceEvent::JumpIfEqual(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b6c8, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = operand;
    if (value == operand)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfNotEqual(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b710, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = operand;
    if (value != operand)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfLess(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004b758, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 threshold = arguments[1];
    uint32 label = arguments[2];
    if (value < threshold)
        return audio_state.SeekLabel(bank, label);
    return 0;
}

uint32 SequenceEvent::JumpIfGreater(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b7a4, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = operand < value ? 1 : 0;
    if (result != 0)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfLessOrEqual(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b7f0, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = operand < value ? 1 : 0;
    if (result == 0)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfGreaterOrEqual(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b83c, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = value < operand ? 1 : 0;
    if (result == 0)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfAllBitsSet(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b888, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = value & operand;
    if (result == operand)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::JumpIfComplementMatches(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b8d4, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 value = audio_state.ReadSequenceVariable(index);
    uint32 operand = arguments[1];
    uint32 label = arguments[2];
    uint32 result = ~(value & operand);
    if (result == operand)
        return audio_state.SeekLabel(context, label);
    return result;
}

uint32 SequenceEvent::SubstituteFirst(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b924, "SLUS_008.06");
    uint32 flags = context->flags;
    uint32 result = flags | 2;
    context->flags = (uint16)result;
    return result;
}

uint32 SequenceEvent::SubstituteSecond(SequenceBank *bank)
{
    FUNCTION_MARKER(0x8004b938, "SLUS_008.06");
    uint32 flags = bank->flags | 4;
    bank->flags = (uint16)flags;
    return flags;
}

uint32 SequenceEvent::SubstituteThird(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b94c, "SLUS_008.06");
    uint32 flags = context->flags;
    uint32 result = flags | 8;
    context->flags = (uint16)result;
    return result;
}

uint32 SequenceEvent::EndSequence(SequenceBank *context)
{
    FUNCTION_MARKER(0x8004b960, "SLUS_008.06");
    audio_state.ResetSequence(context);
    uint32 bank_idx = context->index;
    audio_state.ReleaseBankVoices(bank_idx);
    uint32 audio = audio_state.MixerToken();
    SequenceState::EndCallback target = audio_state.Mixer().sequence.end_callback;
    if (!target)
        return audio;
    uint32 owner = audio_state.Mixer().sequence.end_owner;
    bank_idx = context->index;
    return target(owner, bank_idx, 0);
}

uint32 AudioState::PlayScriptSequence(uint32 sequence, uint32 index)
{
    FUNCTION_MARKER(0x8003ed08, "SLUS_008.06");
    uint32 enabled = game_progress.sound.active;
    if (enabled == 0)
        return 0;
    if ((sint32)index >= 2)
    {
        enabled = game_progress.sound.music_enabled;
        if (enabled == 0)
            return 0;
    }
    uint32 count = SequenceCount() & 0xffff;
    if ((sint32)sequence >= (sint32)count)
        sequence = 0;
    index &= 0xffff;
    SequenceSnapshot snapshot;
    if (!SnapshotSequence(index, snapshot))
        return 0;
    uint32 flags = snapshot.status;
    if ((flags & 1) != 0)
    {
        uint32 current = snapshot.sequence_number;
        if (current == sequence)
            return current;
    }
    AssignSequence(sequence & 0xffff, index);
    return StartSequence(index);
}

uint32 AudioState::SetScriptVariable(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x8003EDC4, "SLUS_008.06");
    return SetVariable(index & 0xffff, value & 0xffff);
}

uint32 AudioState::Tick()
{
    FUNCTION_MARKER(0x80048870, "SLUS_008.06");
    if (!mixer_started)
        return 0;
    if ((Mixer().flags & 2) == 0)
    {
        SpuGetAllKeysStatus(Mixer().status);
        AudioMixer &mix = Mixer();
        uint32 bit = 1;
        for (uint32 voice = 0; voice < 24; ++voice, bit <<= 1)
        {
            uint32 status = mix.status[voice];
            uint32 mask = mix.key_off;
            if (status == 3)
                mix.key_off = mask | bit;
            else if ((mask & bit) != 0 && (status == 0 || status == 2))
                mix.key_off = mask & ~bit;
        }
        if ((Mixer().flags & 4) == 0 && Mixer().bank_count != 0)
        {
            uint32 index = 0;
            do
            {
                SequenceBank *bank = BankAt(index);
                if (bank && (bank->status & 1) != 0 && (bank->flags & 0x20) == 0)
                {
                    uint32 tick = bank->tick_step;
                    uint32 clock = bank->clock;
                    uint32 fraction = bank->fraction;
                    bank->clock = clock + tick;
                    uint32 increment = bank->tick_remainder;
                    uint32 threshold = bank->tick_period;
                    uint32 next = fraction + increment;
                    bank->fraction = next;
                    if (next >= threshold)
                    {
                        clock = bank->clock;
                        bank->fraction = next - threshold;
                        bank->clock = clock + 1;
                    }
                    while (bank->queued < 15)
                    {
                        if ((bank->flags & 0x10) != 0)
                            break;
                        uint32 result = DecodeSequenceEvent(bank);
                        uint32 head = bank->write_idx;
                        bank->cursor = result;
                        bank->events[head] = decoded_event;
                        uint32 count = bank->queued;
                        head = bank->write_idx + 1;
                        bank->write_idx = (uint8)head;
                        bank->queued = (uint16)(count + 1);
                        if ((head & 0xff) == 16)
                            bank->write_idx = 0;
                    }
                    while (bank->queued != 0)
                    {
                        uint32 tail = bank->read_idx;
                        SequenceEvent &event = bank->events[tail];
                        uint32 delta = event.delta;
                        clock = bank->play_time;
                        uint32 now = bank->clock;
                        uint32 due = delta + clock;
                        if (now < due)
                            break;
                        uint32 count = bank->queued;
                        tail = bank->read_idx + 1;
                        bank->play_time = due;
                        bank->queued = (uint16)(count - 1);
                        bank->read_idx = (uint8)tail;
                        if ((tail & 0xff) == 16)
                            bank->read_idx = 0;
                        event.Dispatch(bank);
                    }
                }
                ++index;
                uint32 banks = Mixer().bank_count;
                if ((index & 0xffff) >= banks)
                    break;
            } while (true);
        }
        mixer_storage.commands.Drain();
        uint32 key_on = Mixer().key_on;
        uint32 key_off = Mixer().key_off;
        key_off &= ~key_on;
        Mixer().key_off = key_off;
        if (key_off != 0)
            SpuSetKey(0, key_off);
        uint32 reverb = Mixer().reverb;
        SpuSetReverbVoice(1, reverb);
        reverb = Mixer().reverb;
        SpuSetReverbVoice(0, ~reverb);
        key_on = Mixer().key_on;
        if (key_on != 0)
        {
            SpuSetKey(1, key_on);
            Mixer().key_on = 0;
        }
    }
    sint32 step = (sint16)Mixer().master_step;
    uint32 unsigned_step = Mixer().master_step;
    if (step != 0)
    {
        uint32 value = Mixer().master_volume + unsigned_step;
        sint32 signed_val = (sint32)(value << 16) >> 16;
        sint32 target = (sint16)Mixer().master_target;
        bool reached = step < 0 ? signed_val < target : target < signed_val;
        if (reached)
        {
            value = Mixer().master_target;
            Mixer().master_step = 0;
        }
        SetMasterVolume((uint32)((sint32)(value << 16) >> 16));
    }
    step = (sint16)Mixer().sequence_step;
    unsigned_step = Mixer().sequence_step;
    if (step != 0 && (Mixer().clock & 1) == 0)
    {
        uint32 value = Mixer().sequence_volume + unsigned_step;
        sint32 signed_val = (sint32)(value << 16) >> 16;
        sint32 target = (sint16)Mixer().sequence_target;
        bool reached = step < 0 ? signed_val <= target : target <= signed_val;
        if (reached)
        {
            value = Mixer().sequence_target;
            Mixer().sequence_step = 0;
        }
        SetSequenceVolume(value & 0xffff);
    }
    uint32 clock = Mixer().clock;
    Mixer().clock = clock + 1;
    return 0;
}

uint32 AudioState::ResetSequence(SequenceBank *bank)
{
    FUNCTION_MARKER(0x80048fa4, "SLUS_008.06");
    uint32 flags = bank->flags;
    bank->status = 0;
    bank->flags = (uint16)((flags & 0x20) | 1);
    uint32 index = bank->sequence_number;
    uint32 sequences = Mixer().sequence.sequences;
    uint32 sequence = sound_bank.SequenceAddress(sequences, (uint16)index);
    bank->queued = 0;
    bank->write_idx = 0;
    bank->read_idx = 0;
    bank->cursor = sequence + 0x0c;
    uint32 channel = 0;
    do
    {
        uint32 slot = channel & 0xffff;
        ++channel;
        bank->program[slot] = 0xff;
        bank->program_offset[slot] = 0;
        bank->channel_volume[slot] = 0x7f;
        bank->channel_pan[slot] = 0x3f;
        bank->pitch_bend[slot] = 0x2000;
    } while ((channel & 0xffff) < 0x10);
    uint32 result = bank->index;
    bank->sel_idx = (uint8)result;
    return result;
}

uint32 AudioState::AssignSequence(uint32 sequence, uint32 index)
{
    FUNCTION_MARKER(0x800491ac, "SLUS_008.06");
    index &= 0xffff;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    bank->sequence_number = (uint16)sequence;
    ResetSequence(bank);
    ReleaseBankVoices(index);
    uint32 interval = bank->tick_step;
    if (interval == 0)
    {
        SequenceTempo parameters = ReadTempo(sequence & 0xffff);
        SetTempo(index, parameters);
    }
    bank->muted_channels = 0;
    bank->live_channels = 0;
    return 0;
}

SequenceTempo AudioState::ReadTempo(uint32 sequence)
{
    FUNCTION_MARKER(0x8004923c, "SLUS_008.06");
    uint32 table = Mixer().sequence.sequences;
    uint32 data = sound_bank.SequenceAddress(table, (uint16)sequence);
    uint32 offset = data - sound_bank.file.address;
    const LoadedArchiveFile &file = sound_bank.file;
    if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(SequenceHeader))
        abort();
    const SequenceHeader &header = *(const SequenceHeader *)(file.data + offset);
    SequenceTempo tempo = {header.tempo, header.divisor};
    return tempo;
}

uint32 AudioState::SetTempo(uint32 index, const SequenceTempo &parameters)
{
    FUNCTION_MARKER(0x80049274, "SLUS_008.06");
    uint32 divisor = parameters.divisor;
    uint32 value = parameters.value;
    uint32 whole = divisor != 0 ? value / divisor : 0xffffffff;
    uint32 remainder = divisor != 0 ? value % divisor : value;
    uint32 fraction = divisor != 0 ? (remainder << 16) / divisor : 0xffffffff;
    index &= 0xffff;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    uint32 rate = (whole << 16) + fraction;
    bank->tick_period = rate;
    uint32 mode = Mixer().timer_mode;
    uint32 clock = AudioSequencerClock(mode & 3);
    uint32 interval = rate != 0 ? clock / rate : 0xffffffff;
    bank->tick_step = (uint16)interval;
    mode = Mixer().timer_mode;
    rate = bank->tick_period;
    clock = AudioSequencerClock(mode & 3);
    remainder = rate != 0 ? clock % rate : clock;
    bank->tick_remainder = remainder;
    value = parameters.value;
    bank->tempo = value;
    divisor = parameters.divisor;
    bank->divisor = (uint16)divisor;
    return 0;
}

uint32 AudioState::StartSequence(uint32 index)
{
    FUNCTION_MARKER(0x8004933c, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            return 0;
        uint32 flags = bank->status;
        if ((flags & 1) == 0)
        {
            uint32 sequence = bank->sequence_number;
            if (sequence != 0xff)
            {
                ResetSequence(bank);
                flags = bank->status;
                bank->status = (uint16)(flags | 1);
            }
        }
    }
    return 0;
}

uint32 AudioState::StopSequence(uint32 index)
{
    FUNCTION_MARKER(0x800493c0, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            return 0;
        if (bank->sequence_number != 0xff)
        {
            uint32 flags = bank->status;
            bank->status = (uint16)(flags & 0xfffe);
            ResetSequence(bank);
            ReleaseBankVoices(index);
        }
    }
    return 0;
}

uint32 AudioState::ClearSequences()
{
    FUNCTION_MARKER(0x80049434, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    if (count != 0)
    {
        uint32 index = 0;
        do
        {
            SequenceBank *bank = BankAt(index);
            if (bank)
            {
                if ((bank->status & 1) != 0)
                    StopSequence(index & 0xffff);
                bank->sequence_number = 0xff;
            }
            ++index;
            count = Mixer().bank_count;
        } while ((index & 0xffff) < count);
    }
    return 0;
}

uint32 AudioState::DisableSequenceTicks(uint32 index)
{
    FUNCTION_MARKER(0x800494e0, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            return 0;
        uint32 flags = bank->flags;
        bank->flags = (uint16)(flags | 0x20);
        ReleaseBankVoices(index);
    }
    return 0;
}

uint32 AudioState::EnableSequenceTicks(uint32 index)
{
    FUNCTION_MARKER(0x80049534, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            return 0;
        uint32 flags = bank->flags;
        bank->flags = (uint16)(flags & 0xffdf);
    }
    return 0;
}

uint32 AudioState::PauseSequence(uint32 index)
{
    FUNCTION_MARKER(0x80049578, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        SequenceBank *bank = BankAt(index);
        if (!bank)
            return 0;
        uint32 flags = bank->status;
        bank->status = (uint16)(flags & 0xfffe);
        ReleaseBankVoices(index);
    }
    return 0;
}

uint32 AudioState::ResumeSequence(uint32 index)
{
    FUNCTION_MARKER(0x800495cc, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index >= count)
        return 0;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    if (bank->sequence_number == 0xff)
        return 0;
    uint32 flags4 = bank->flags;
    uint32 flags2 = bank->status;
    bank->flags = (uint16)(flags4 | 1);
    bank->status = (uint16)(flags2 | 1);
    return 0;
}

uint32 AudioState::SequenceStatus(uint32 index)
{
    FUNCTION_MARKER(0x80049628, "SLUS_008.06");
    index &= 0xffff;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    return bank->status;
}

bool AudioState::SnapshotSequence(uint32 index, SequenceSnapshot &snapshot)
{
    FUNCTION_MARKER(0x80049650, "SLUS_008.06");
    index &= 0xffff;
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return false;
    snapshot.sequence_number = bank->sequence_number;
    snapshot.status = bank->status;
    snapshot.muted_channels = bank->muted_channels;
    snapshot.volume = bank->volume;
    snapshot.pan = bank->pan;
    snapshot.queued = bank->queued;
    return true;
}

uint32 AudioState::UnmuteChannels(uint32 index, uint32 mask)
{
    FUNCTION_MARKER(0x80049900, "SLUS_008.06");
    SequenceBank *bank = BankAt(index);
    if (!bank)
        return 0;
    uint32 flags = bank->muted_channels;
    bank->muted_channels = (uint16)(flags & ~mask);
    return 0;
}

uint32 AudioState::SetVariable(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x800499E0, "SLUS_008.06");
    index &= 0xffff;
    if (index < SequenceState::variable_count)
        Mixer().sequence.variables[index] = (uint8)value;
    return 0;
}

uint32 AudioState::ReadSequenceVariable(uint32 index)
{
    FUNCTION_MARKER(0x800499fc, "SLUS_008.06");
    index &= 0xffff;
    if (index >= SequenceState::variable_count)
        return 0;
    return Mixer().sequence.variables[index];
}

uint32 AudioState::DecodeSequenceEvent(SequenceBank *bank)
{
    FUNCTION_MARKER(0x80049bf8, "SLUS_008.06");
    const LoadedArchiveFile &file = sound_bank.file;
    uint32 cursor = bank->cursor - file.address;
    if (!file.data || cursor >= file.bytes)
        abort();
    uint32 delta = file.data[cursor++];
    if ((delta & 0x80) != 0)
    {
        delta &= 0x7f;
        uint32 part;
        do
        {
            if (cursor >= file.bytes)
                abort();
            part = file.data[cursor];
            delta = (delta << 7) | (part & 0x7f);
            ++cursor;
        } while ((part & 0x80) != 0);
    }
    uint32 flags = bank->flags;
    if ((flags & 1) != 0)
    {
        flags = bank->flags;
        uint32 timestamp = bank->clock;
        bank->decode_time = timestamp;
        bank->play_time = timestamp;
        bank->flags = (uint16)(flags & 0xfffe);
    }
    decoded_event.delta = delta;
    uint32 timestamp = bank->decode_time;
    bank->decode_time = timestamp + delta;
    if (cursor >= file.bytes)
        abort();
    uint32 status = file.data[cursor];
    uint32 bytes;
    if (status == 0xff)
    {
        if (file.bytes - cursor < 3)
            abort();
        ++cursor;
        uint32 command = file.data[cursor++];
        decoded_event.status_byte = (uint8)command;
        bytes = file.data[cursor++];
        if (command == 0x44)
        {
            flags = bank->flags;
            bank->flags = (uint16)(flags | 0x10);
        }
    }
    else
    {
        if ((status & 0x80) != 0)
        {
            ++cursor;
            decoded_event.status_byte = (uint8)status;
            bank->running_status = (uint8)status;
        }
        else
        {
            status = bank->running_status;
            decoded_event.status_byte = (uint8)status;
        }
        status = decoded_event.status_byte;
        static const uint8 message_bytes[8] = {2, 2, 2, 2, 1, 1, 2, 2};
        bytes = message_bytes[(status >> 4) & 7];
    }
    if (bytes > sizeof(decoded_event.arguments) || bytes > file.bytes - cursor)
        abort();
    // short messages retain the previous event's unused arguments
    for (uint32 index = 0; index < bytes; ++index)
    {
        decoded_event.arguments[index] = file.data[cursor++];
    }
    return file.address + cursor;
}

uint32 AudioState::SeekLabel(SequenceBank *bank, uint32 label)
{
    FUNCTION_MARKER(0x8004b598, "SLUS_008.06");
    uint32 sequence_idx = bank->sequence_number;
    uint32 sequence_table = Mixer().sequence.sequences;
    uint32 label_table = Mixer().sequence.labels;
    uint32 sequence = sound_bank.SequenceAddress(sequence_table, (uint16)sequence_idx);
    uint32 entry = label_table + ((label & 0xff) << 2);
    uint32 position = entry - sound_bank.file.address;
    const LoadedArchiveFile &file = sound_bank.file;
    if (!file.data || position > file.bytes || file.bytes - position < 4)
        abort();
    uint32 offset;
    memcpy(&offset, file.data + position, sizeof(offset));
    uint32 count = bank->queued;
    bank->cursor = sequence + offset + 0x0c;
    if (count != 0)
    {
        do
        {
            uint32 head = bank->read_idx;
            count = bank->queued;
            uint32 elapsed = bank->events[head].delta;
            head = bank->read_idx;
            bank->queued = (uint16)(count - 1);
            uint32 time = bank->decode_time;
            head = (head + 1) & 0xff;
            bank->read_idx = (uint8)head;
            bank->decode_time = time - elapsed;
            if (head == 0x10)
                bank->read_idx = 0;
            count = bank->queued;
        } while (count != 0);
    }
    uint32 flags = bank->flags & 0xffef;
    bank->flags = (uint16)flags;
    return flags;
}

uint32 AudioState::StartSoundCommand(const SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004b9c0, "SLUS_008.06");
    uint32 high = command.arguments[3];
    uint32 low = command.arguments[4];
    uint32 handle = audio_state.MakeSoundHandle(low | (high << 8));
    uint32 volume = command.arguments[0];
    uint32 pan = command.arguments[1];
    uint32 pitch = command.arguments[2];
    uint32 index = command.arguments[5];
    if (index <= SequenceState::variable_count - 4)
        memcpy(Mixer().sequence.variables + index, &handle, sizeof(handle));
    return audio_state.StartSound(handle, volume, pan, (uint16)((pitch - 128) << 5));
}

uint32 AudioState::StopSoundCommand(const SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004ba78, "SLUS_008.06");
    uint32 index = command.arguments[0];
    if (index > SequenceState::variable_count - 4)
        return Mixer().key_on;
    uint32 handle;
    memcpy(&handle, Mixer().sequence.variables + index, sizeof(handle));
    return audio_state.StopSound(handle);
}

uint32 AudioState::UpdateSoundCommand(const SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004bae8, "SLUS_008.06");
    uint32 index = command.arguments[3];
    if (index > SequenceState::variable_count - 4)
        return 0;
    uint32 handle;
    memcpy(&handle, Mixer().sequence.variables + index, sizeof(handle));
    uint32 volume = command.arguments[0];
    uint32 pan = command.arguments[1];
    return audio_state.UpdateSoundVolumePan(handle, volume, pan);
}
