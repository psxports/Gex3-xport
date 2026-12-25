#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_clock.h"
#include "psx_spu.h"

uint32 G3SequenceEvent::DispatchStatus(uint32 index, G3SequenceBankRef bank, uint32 guest_stack)
{
    switch (index)
    {
    case 0:
        G3Function80049DF4();
        return 0x80049df4;
    case 1:
        return PlayNote(bank);
    case 2:
        G3Function8004AA4C();
        return 0x8004aa4c;
    case 3:
        return DispatchController(bank, guest_stack);
    case 4:
        return ChangeProgram(bank);
    case 5:
        G3Function8004AAAC();
        return 0x8004aaac;
    case 6:
        return BendPitch(bank);
    case 7:
        G3Function8004AAFC();
        return 0x8004aafc;
    default: return 0;
    }
}

uint32 G3SequenceEvent::DispatchControl(uint32 index, G3SequenceBankRef bank, uint32 guest_stack)
{
    switch (index)
    {
    case 0:
        return SelectProgramGroup(bank);
    case 1:
        G3Function8004AC30();
        return 0x8004ac30;
    case 2:
        G3Function8004AC30();
        return 0x8004ac30;
    case 3:
        G3Function8004AC30();
        return 0x8004ac30;
    case 4:
        G3Function8004AC30();
        return 0x8004ac30;
    case 5:
        G3Function8004AC30();
        return 0x8004ac30;
    case 6:
        G3Function8004AC30();
        return 0x8004ac30;
    case 7:
        return ChangeVolume(bank);
    case 8:
        G3Function8004AC30();
        return 0x8004ac30;
    case 9:
        G3Function8004AC30();
        return 0x8004ac30;
    case 10:
        return ChangePan(bank);
    case 11:
        return NotifyParameter(bank, guest_stack);
    case 12:
        G3Function8004AC30();
        return 0x8004ac30;
    case 13:
        G3Function8004AC30();
        return 0x8004ac30;
    case 14:
        G3Function8004AC30();
        return 0x8004ac30;
    case 15:
        G3Function8004AC30();
        return 0x8004ac30;
    default: return 0;
    }
}

uint32 G3SequenceEvent::DispatchSpecial(uint32 index, G3SequenceBankRef bank, uint32 guest_stack)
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
        G3Function8004ADC4();
        return 0x8004adc4;
    case 4:
        G3Function8004ADCC();
        return 0x8004adcc;
    case 5:
        return ChangeTempo(bank);
    case 6:
        return CopyTempo(bank);
    case 7:
        G3Function8004AE40();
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
        G3Function8004AF30();
        return 0x8004af30;
    case 13:
        G3Function8004AF38();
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
        G3Function8004B1A4();
        return 0x8004b1a4;
    case 23:
        G3Function8004B1AC();
        return 0x8004b1ac;
    case 24:
        G3Function8004B1B4();
        return 0x8004b1b4;
    case 25:
        G3Function8004B1BC();
        return 0x8004b1bc;
    case 26:
        return SetChannelProgram(bank);
    case 27:
        G3Function8004B1DC();
        return 0x8004b1dc;
    case 28:
        G3Function8004B1E4();
        return 0x8004b1e4;
    case 29:
        G3Function8004B1EC();
        return 0x8004b1ec;
    case 30:
        G3Function8004B1F4();
        return 0x8004b1f4;
    case 31:
        G3Function8004B1FC();
        return 0x8004b1fc;
    case 32:
        G3Function8004B204();
        return 0x8004b204;
    case 33:
        G3Function8004B20C();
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
        G3Function8004B3E4();
        return 0x8004b3e4;
    case 43:
        G3Function8004B3A0();
        return 0x8004b3a0;
    case 44:
        return StoreChannelProgram(bank);
    case 45:
        G3Function8004B3DC();
        return 0x8004b3dc;
    case 46:
        G3Function8004B658();
        return 0x8004b658;
    case 47:
        G3Function8004B660();
        return 0x8004b660;
    case 48:
        G3Function8004B668();
        return 0x8004b668;
    case 49:
        G3Function8004B670();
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
        return EndSequence(bank, guest_stack);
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
    default: return 0;
    }
}

uint32 G3SequenceEvent::Dispatch(G3SequenceBankRef bank, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80049d50, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 status = status_byte;
    if ((status & 0x80) != 0)
        return DispatchStatus((status >> 4) & 7, bank, frame);
    ResolveArguments(bank);
    status = status_byte;
    if (status >= 0x4c)
        return 0;
    return DispatchSpecial(status & 0x7f, bank, frame);
}

uint32 G3SequenceEvent::ResolveArguments(G3SequenceBankRef bank)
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

uint32 G3AudioState::ResetSequence(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x80048fa4, "SLUS_008.06");
    uint32 flags = bank->flags;
    bank->status = 0;
    bank->flags = (uint16)((flags & 0x20) | 1);
    uint32 index = bank->sequence_number;
    uint32 sequences = Mixer().sequence.sequences;
    uint32 sequence = sound_bank.SequenceAddress(sequences, (uint16)index);
    bank->queued = 0;
    bank->write_index = 0;
    bank->read_index = 0;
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
    bank->selected_bank = bank.address;
    bank->selected_index = (uint8)result;
    return result;
}

uint32 G3SequenceEvent::DispatchController(G3SequenceBankRef bank, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004aa54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 command = arguments[0];
    return DispatchControl(command & 0x0f, bank, frame);
}

uint32 G3AudioState::SeekLabel(G3SequenceBankRef bank, uint32 label)
{
    FUNCTION_MARKER(0x8004b598, "SLUS_008.06");
    uint32 sequence_index = bank->sequence_number;
    uint32 sequence_table = Mixer().sequence.sequences;
    uint32 label_table = Mixer().sequence.labels;
    uint32 sequence = sound_bank.SequenceAddress(sequence_table, (uint16)sequence_index);
    uint32 entry = label_table + ((label & 0xff) << 2);
    uint32 position = entry - sound_bank.file.address;
    uint32 offset = sound_bank.file.bytes >= 4 && position <= sound_bank.file.bytes - 4
        ? ReadLe32(sound_bank.file.data + position) : r_u32(entry);
    uint32 count = bank->queued;
    bank->cursor = sequence + offset + 0x0c;
    if (count != 0)
    {
        do
        {
            uint32 head = bank->read_index;
            count = bank->queued;
            uint32 elapsed = bank->events[head].delta;
            head = bank->read_index;
            bank->queued = (uint16)(count - 1);
            uint32 time = bank->decode_time;
            head = (head + 1) & 0xff;
            bank->read_index = (uint8)head;
            bank->decode_time = time - elapsed;
            if (head == 0x10)
                bank->read_index = 0;
            count = bank->queued;
        } while (count != 0);
    }
    uint32 flags = bank->flags & 0xffef;
    bank->flags = (uint16)flags;
    return flags;
}

uint32 G3AudioState::DecodeSequenceEvent(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x80049bf8, "SLUS_008.06");
    const G3LoadedArchiveFile &file = sound_bank.file;
    uint32 cursor = bank->cursor - file.address;
    uint32 delta = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
    ++cursor;
    if ((delta & 0x80) != 0)
    {
        delta &= 0x7f;
        uint32 part;
        do
        {
            part = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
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
    uint32 status = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
    uint32 bytes;
    if (status == 0xff)
    {
        ++cursor;
        uint32 command = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
        ++cursor;
        decoded_event.status_byte = (uint8)command;
        bytes = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
        ++cursor;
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
    // short messages leave the remaining arguments from the previous event
    for (uint32 index = 0; index < bytes; ++index)
    {
        uint8 value = cursor < file.bytes ? file.data[cursor] : r_u8(file.address + cursor);
        ++cursor;
        if (index < sizeof(decoded_event.arguments))
            decoded_event.arguments[index] = value;
        else
            w_u8(decoded_base + 5 + index, value);
    }
    return file.address + cursor;
}


uint32 G3SequenceEvent::NotifyParameter(G3SequenceBankRef context, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004abe8, "SLUS_008.06");
    uint32 audio = audio_state.buffer_address;
    uint32 frame = guest_stack - 0x18;
    uint32 target = audio_state.Mixer().sequence.parameter_callback;
    if (target == 0)
        return audio;
    uint32 parameter = status_byte;
    uint32 owner = audio_state.Mixer().sequence.parameter_owner;
    uint32 channel = context->index;
    uint32 value = arguments[1];
    return G3DispatchAudioParameter(target, owner, channel, parameter & 0xf, value, frame);
}

uint32 G3SequenceEvent::EndSequence(G3SequenceBankRef context, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004b960, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    audio_state.ResetSequence(context);
    uint32 channel = context->index;
    audio_state.ReleaseBankVoices(channel);
    uint32 audio = audio_state.buffer_address;
    uint32 target = audio_state.Mixer().sequence.end_callback;
    if (target == 0)
        return audio;
    uint32 owner = audio_state.Mixer().sequence.end_owner;
    channel = context->index;
    return G3DispatchAudioParameter(target, owner, channel, 0, 0x800a0000, frame);
}

void G3Function8004AA4C(void)
{
    FUNCTION_MARKER(0x8004aa4c, "SLUS_008.06");
}

void G3Function8004AAAC(void)
{
    FUNCTION_MARKER(0x8004aaac, "SLUS_008.06");
}

void G3Function8004ADC4(void)
{
    FUNCTION_MARKER(0x8004adc4, "SLUS_008.06");
}

void G3Function8004ADCC(void)
{
    FUNCTION_MARKER(0x8004adcc, "SLUS_008.06");
}

void G3Function8004AE40(void)
{
    FUNCTION_MARKER(0x8004ae40, "SLUS_008.06");
}

void G3Function8004AF30(void)
{
    FUNCTION_MARKER(0x8004af30, "SLUS_008.06");
}

void G3Function8004AF38(void)
{
    FUNCTION_MARKER(0x8004af38, "SLUS_008.06");
}

void G3Function8004B1A4(void)
{
    FUNCTION_MARKER(0x8004b1a4, "SLUS_008.06");
}

void G3Function8004B1AC(void)
{
    FUNCTION_MARKER(0x8004b1ac, "SLUS_008.06");
}

void G3Function8004B1B4(void)
{
    FUNCTION_MARKER(0x8004b1b4, "SLUS_008.06");
}

void G3Function8004B1BC(void)
{
    FUNCTION_MARKER(0x8004b1bc, "SLUS_008.06");
}

void G3Function8004B1DC(void)
{
    FUNCTION_MARKER(0x8004b1dc, "SLUS_008.06");
}

void G3Function8004B1E4(void)
{
    FUNCTION_MARKER(0x8004b1e4, "SLUS_008.06");
}

void G3Function8004B1EC(void)
{
    FUNCTION_MARKER(0x8004b1ec, "SLUS_008.06");
}

void G3Function8004B1F4(void)
{
    FUNCTION_MARKER(0x8004b1f4, "SLUS_008.06");
}

void G3Function8004B1FC(void)
{
    FUNCTION_MARKER(0x8004b1fc, "SLUS_008.06");
}

void G3Function8004B204(void)
{
    FUNCTION_MARKER(0x8004b204, "SLUS_008.06");
}

void G3Function8004B20C(void)
{
    FUNCTION_MARKER(0x8004b20c, "SLUS_008.06");
}

void G3Function8004B3A0(void)
{
    FUNCTION_MARKER(0x8004b3a0, "SLUS_008.06");
}

void G3Function8004B3DC(void)
{
    FUNCTION_MARKER(0x8004b3dc, "SLUS_008.06");
}

void G3Function8004B3E4(void)
{
    FUNCTION_MARKER(0x8004b3e4, "SLUS_008.06");
}

void G3Function8004B658(void)
{
    FUNCTION_MARKER(0x8004b658, "SLUS_008.06");
}

void G3Function8004B660(void)
{
    FUNCTION_MARKER(0x8004b660, "SLUS_008.06");
}

void G3Function8004B668(void)
{
    FUNCTION_MARKER(0x8004b668, "SLUS_008.06");
}

uint32 G3SequenceEvent::ChangeProgram(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004aa94, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 value = arguments[0];
    channel &= 0x0f;
    bank->program[channel] = (uint8)value;
    return channel;
}

uint32 G3SequenceEvent::BendPitch(G3SequenceBankRef bank)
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

uint32 G3SequenceEvent::SelectBank(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004ad20, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 count = audio_state.Mixer().bank_count;
    if (index < count)
    {
        uint32 target = audio_state.BankAddress(index);
        bank->selected_index = (uint8)index;
        bank->selected_bank = target;
        return target;
    }
    if (index == 0x7f)
    {
        uint32 own_index = bank->index;
        bank->selected_bank = bank.address;
        bank->selected_index = (uint8)own_index;
        return own_index;
    }
    return 0x7f;
}

uint32 G3SequenceEvent::AssignSequence(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004ad74, "SLUS_008.06");
    uint32 sequence = arguments[0];
    uint32 count = audio_state.SequenceCount();
    if (sequence >= (count & 0xffff))
        return 0;
    uint32 index = bank->selected_index;
    return audio_state.AssignSequence(sequence, index);
}

uint32 G3SequenceEvent::StartBank(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004aea0, "SLUS_008.06");
    uint32 index = bank->selected_index;
    return audio_state.StartSequence(index);
}

uint32 G3SequenceEvent::SetBankVolume(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004af40, "SLUS_008.06");
    uint32 volume = arguments[0];
    G3SequenceBankRef target = audio_state.Bank(bank->selected_bank);
    target->volume = (uint8)volume;
    target = audio_state.Bank(bank->selected_bank);
    return audio_state.UpdateBankVolume(target);
}

uint32 G3SequenceEvent::AssignVariable()
{
    FUNCTION_MARKER(0x8004b44c, "SLUS_008.06");
    uint32 index = arguments[1];
    uint32 value = arguments[0];
    if (index >= 0x80)
        return 0x800a0000;
    uint32 target = audio_state.buffer_address + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return target;
}

uint32 G3SequenceEvent::AddVariable()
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

uint32 G3SequenceEvent::Jump(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004b678, "SLUS_008.06");
    uint32 label = arguments[0];
    return audio_state.SeekLabel(bank, label);
}

uint32 G3SequenceEvent::JumpIfLess(G3SequenceBankRef bank)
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

uint32 G3SequenceEvent::SubstituteSecond(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004b938, "SLUS_008.06");
    uint32 flags = bank->flags | 4;
    bank->flags = (uint16)flags;
    return flags;
}

uint32 G3SequenceEvent::ChangeVolume(G3SequenceBankRef bank)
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

uint32 G3SequenceEvent::PlayNote(G3SequenceBankRef bank)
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
        const G3SoundInstrument *instrument = audio_state.sound_bank.Instrument(instrument_address);
        uint32 index = ReadLe16(instrument->first_tone);
        uint32 count = ReadLe16(instrument->tone_count);
        if (index >= index + count)
            return 0;
        do
        {
            uint32 tone_address = tones + ((index & 0xffff) << 4);
            const G3SoundTone *tone = audio_state.sound_bank.Tone(tone_address);
            uint32 minimum = tone->min_note;
            if (note >= minimum)
            {
                uint32 maximum = tone->max_note;
                if (note <= maximum)
                {
                    uint32 priority = tone->priority;
                    uint32 bank_index = bank->index;
                    priority = (priority - (channel - 0x0f) + (bank_index << 4)) & 0xffff;
                    G3AudioVoice *entry = audio_state.AllocateVoice(priority);
                    if (entry != 0)
                    {
                        sint16 sample_idx = (sint16)ReadLe16(tone->sample_idx);
                        uint32 samples = audio_state.Mixer().sequence.samples;
                        uint32 range = tone->bend_range;
                        uint32 sample = audio_state.sound_bank.SampleAddress(samples, sample_idx);
                        bool bent = false;
                        if (range != 0)
                        {
                            uint32 bend = bank->pitch_bend[channel];
                            bent = bend != 0x2000;
                        }
                        velocity = arguments[1];
                        uint32 volume = bank->channel_volume[channel];
                        uint32 pan = bank->channel_pan[channel];
                        uint32 global_gain = bank->volume;
                        uint32 master_gain = audio_state.BankVolumeGain(*bank.state);
                        if (bent)
                        {
                            uint32 bend = (uint32)(sint32)(sint16)bank->pitch_bend[channel];
                            audio_state.StartInstrumentVoiceBent(tone, sample, instrument, note, velocity, volume, pan, global_gain, master_gain, entry, bend);
                        }
                        else
                            audio_state.StartInstrumentVoice(tone, sample, instrument, note, velocity, volume, pan, global_gain, master_gain, entry, 0);
                        entry->handle = 0;
                        uint32 group = bank->voice_group;
                        entry->owner = (uint8)(channel | group);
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
            uint32 first = ReadLe16(instrument->first_tone);
            count = ReadLe16(instrument->tone_count);
            if ((index & 0xffff) >= first + count)
                return 0;
        } while (true);
    }
    uint32 voice = 0;
    do
    {
        G3AudioVoice *entry = &audio_state.Mixer().voices[voice];
        uint32 group = bank->voice_group;
        uint32 owner = entry->owner;
        if (owner == (group | channel))
        {
            uint32 current_note = entry->note;
            if (current_note == note)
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

uint32 G3SequenceEvent::ChangeTempo(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004add4, "SLUS_008.06");
    uint32 value = arguments[0] << 16;
    uint32 part = arguments[1];
    value |= part << 8;
    part = arguments[2];
    value |= part;
    G3SequenceBankRef target = audio_state.Bank(bank->selected_bank);
    uint32 divisor = target->divisor;
    G3SequenceTempo tempo = {value, (uint16)divisor};
    uint32 index = bank->selected_index;
    return audio_state.SetTempo(index, tempo);
}

uint32 G3SequenceEvent::CopyTempo(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004ae48, "SLUS_008.06");
    uint32 sequence = arguments[0];
    uint32 count = audio_state.SequenceCount();
    if (sequence >= (count & 0xffff))
        return 0;
    G3SequenceTempo tempo = audio_state.ReadTempo(sequence);
    uint32 index = bank->selected_index;
    return audio_state.SetTempo(index, tempo);
}

void G3Function8004B670(void)
{
    FUNCTION_MARKER(0x8004b670, "SLUS_008.06");
}

void G3Function80049DF4(void)
{
    FUNCTION_MARKER(0x80049df4, "SLUS_008.06");
}

void G3Function8004AAFC(void)
{
    FUNCTION_MARKER(0x8004aafc, "SLUS_008.06");
}

uint32 G3SequenceEvent::SelectProgramGroup(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004ab04, "SLUS_008.06");
    uint32 channel = status_byte;
    uint32 index = arguments[1];
    channel &= 0xf;
    if (index >= 0x10)
        return 0x800a0000;
    uint32 table = audio_state.Mixer().sequence.data;
    const G3SoundBankHeader *header = audio_state.sound_bank.Header(table);
    uint32 value = header ? header->program_offset[index] : r_u8(table + index + 0x50);
    uint32 result = bank.address + channel;
    bank->program_offset[channel] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::ChangePan(G3SequenceBankRef bank)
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

void G3Function8004AC30(void)
{
    FUNCTION_MARKER(0x8004ac30, "SLUS_008.06");
}

uint32 G3SequenceEvent::SelectChannel(G3SequenceBankRef bank)
{
    FUNCTION_MARKER(0x8004ad00, "SLUS_008.06");
    uint32 value = arguments[0];
    if (value >= 0x10)
        return 0;
    bank->selected_channel = (uint8)value;
    return 1;
}

uint32 G3SequenceEvent::StopBank(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004aec4, "SLUS_008.06");
    uint32 index = context->selected_index;
    return audio_state.StopSequence(index);
}

uint32 G3SequenceEvent::PauseBank(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004aee8, "SLUS_008.06");
    uint32 index = context->selected_index;
    return audio_state.PauseSequence(index);
}

uint32 G3SequenceEvent::ResumeBank(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004af0c, "SLUS_008.06");
    uint32 index = context->selected_index;
    return audio_state.ResumeSequence(index);
}

uint32 G3SequenceEvent::SetBankPan(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004af74, "SLUS_008.06");
    uint32 value = arguments[0];
    G3SequenceBankRef bank = audio_state.Bank(context->selected_bank);
    bank->pan = (uint8)value;
    bank = audio_state.Bank(context->selected_bank);
    return audio_state.UpdateBankVolume(bank);
}

uint32 G3SequenceEvent::SetChannelVolume(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004afa8, "SLUS_008.06");
    G3SequenceBankRef bank = audio_state.Bank(context->selected_bank);
    uint32 channel = context->selected_channel;
    uint32 value = arguments[0];
    bank->channel_volume[channel] = (uint8)value;
    bank = audio_state.Bank(context->selected_bank);
    channel = context->selected_channel;
    return audio_state.UpdateChannelVolume(bank, channel);
}

uint32 G3SequenceEvent::SetChannelPan(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004afe4, "SLUS_008.06");
    G3SequenceBankRef bank = audio_state.Bank(context->selected_bank);
    uint32 channel = context->selected_channel;
    uint32 value = arguments[0];
    bank->channel_pan[channel] = (uint8)value;
    bank = audio_state.Bank(context->selected_bank);
    channel = context->selected_channel;
    return audio_state.UpdateChannelVolume(bank, channel);
}

uint32 G3SequenceEvent::EnableChannelUpdates(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b020, "SLUS_008.06");
    G3SequenceBankRef bank = audio_state.Bank(context->selected_bank);
    uint32 channel = context->selected_channel;
    uint32 flags = bank->live_channels;
    uint32 result = flags | (uint32(1) << (channel & 31));
    bank->live_channels = (uint16)result;
    return result;
}

uint32 G3SequenceEvent::DisableChannelUpdates(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b040, "SLUS_008.06");
    uint32 channel = context->selected_channel;
    G3SequenceBankRef bank = audio_state.Bank(context->selected_bank);
    uint32 flags = bank->live_channels;
    uint32 result = flags & ~(uint32(1) << (channel & 31));
    bank->live_channels = (uint16)result;
    return result;
}

uint32 G3SequenceEvent::MuteChannel(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b064, "SLUS_008.06");
    uint32 channel = context->selected_channel;
    uint32 index = context->selected_index;
    uint32 mask = (uint32(1) << (channel & 31)) & 0xffff;
    return audio_state.MuteChannels(index, mask);
}

uint32 G3SequenceEvent::UnmuteChannel(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b094, "SLUS_008.06");
    uint32 channel = context->selected_channel;
    uint32 index = context->selected_index;
    uint32 mask = (uint32(1) << (channel & 31)) & 0xffff;
    return audio_state.UnmuteChannels(index, mask);
}

uint32 G3SequenceEvent::MuteMask(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b0c4, "SLUS_008.06");
    uint32 high = arguments[1];
    uint32 low = arguments[0];
    uint32 index = context->selected_index;
    return audio_state.MuteChannels(index, low | (high << 8));
}

uint32 G3SequenceEvent::MuteVariableMask(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b0f4, "SLUS_008.06");
    uint32 low_index = arguments[0];
    uint32 high_index = arguments[1];
    if (low_index >= 128)
        return 0;
    if (high_index >= 128)
        return 0x800a0000;
    uint32 index = context->selected_index;
    uint32 high = audio_state.Mixer().sequence.variables[high_index];
    uint32 low = audio_state.Mixer().sequence.variables[low_index];
    uint32 mask = low | (high << 8);
    audio_state.UnmuteChannels(index, (~mask) & 0xffff);
    index = context->selected_index;
    return audio_state.MuteChannels(index, mask);
}

uint32 G3SequenceEvent::UnmuteMask(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b174, "SLUS_008.06");
    uint32 high = arguments[1];
    uint32 low = arguments[0];
    uint32 index = context->selected_index;
    return audio_state.UnmuteChannels(index, low | (high << 8));
}

uint32 G3SequenceEvent::SetChannelProgram(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b1c4, "SLUS_008.06");
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 channel = context->selected_channel;
    uint32 value = arguments[0];
    uint32 result = owner.address + channel;
    owner->program[channel] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreSequenceNumber(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b214, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = (uint8)owner->sequence_number;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreTempo(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b244, "SLUS_008.06");
    uint32 first = arguments[0];
    uint32 second = arguments[1];
    uint32 third = arguments[2];
    if (first >= 128 || second >= 128 || third >= 128)
        return 0;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 value = owner->tempo;
    audio_state.Mixer().sequence.variables[first] = (uint8)value;
    audio_state.Mixer().sequence.variables[second] = (uint8)(value >> 8);
    uint32 result = audio_state.buffer_address + third;
    audio_state.Mixer().sequence.variables[third] = (uint8)(value >> 16);
    return result;
}

uint32 G3SequenceEvent::StoreBankStatus(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b2b4, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = (uint8)owner->status;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreMuteMask(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b2e4, "SLUS_008.06");
    uint32 first = arguments[0];
    uint32 second = arguments[1];
    if (first >= 128 || second >= 128)
        return 0;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 value = (uint8)owner->muted_channels;
    audio_state.Mixer().sequence.variables[first] = (uint8)value;
    owner = audio_state.Bank(context->selected_bank);
    uint32 result = owner->muted_channels >> 8;
    audio_state.Mixer().sequence.variables[second] = (uint8)result;
    return result;
}

uint32 G3SequenceEvent::StoreChannelVolume(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b338, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->selected_channel;
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = owner->channel_volume[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreChannelPan(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b36c, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->selected_channel;
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = owner->channel_pan[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreChannelProgram(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b3a8, "SLUS_008.06");
    uint32 index = arguments[0];
    uint32 channel = context->selected_channel;
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = owner->program[channel];
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreBankVolume(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b3ec, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = owner->volume;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::StoreBankPan(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b41c, "SLUS_008.06");
    uint32 index = arguments[0];
    if (index >= 128)
        return 0x800a0000;
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    uint32 audio = audio_state.buffer_address;
    uint32 value = owner->pan;
    uint32 result = audio + index;
    audio_state.Mixer().sequence.variables[index] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::CopyVariable()
{
    FUNCTION_MARKER(0x8004b478, "SLUS_008.06");
    uint32 source = arguments[0];
    uint32 destination = arguments[1];
    if (source >= 128)
        return 0;
    if (destination >= 128)
        return 0x800a0000;
    uint32 audio = audio_state.buffer_address;
    uint32 value = audio_state.Mixer().sequence.variables[source];
    uint32 result = audio + destination;
    audio_state.Mixer().sequence.variables[destination] = (uint8)value;
    return result;
}

uint32 G3SequenceEvent::SubtractVariable()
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

uint32 G3SequenceEvent::SetVariableBits()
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

uint32 G3SequenceEvent::ClearVariableBits()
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

uint32 G3SequenceEvent::JumpSelectedBank(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b6a0, "SLUS_008.06");
    uint32 label = arguments[0];
    G3SequenceBankRef owner = audio_state.Bank(context->selected_bank);
    return audio_state.SeekLabel(owner, label);
}

uint32 G3SequenceEvent::JumpIfEqual(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfNotEqual(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfGreater(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfLessOrEqual(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfGreaterOrEqual(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfAllBitsSet(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::JumpIfComplementMatches(G3SequenceBankRef context)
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

uint32 G3SequenceEvent::SubstituteFirst(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b924, "SLUS_008.06");
    uint32 flags = context->flags;
    uint32 result = flags | 2;
    context->flags = (uint16)result;
    return result;
}

uint32 G3SequenceEvent::SubstituteThird(G3SequenceBankRef context)
{
    FUNCTION_MARKER(0x8004b94c, "SLUS_008.06");
    uint32 flags = context->flags;
    uint32 result = flags | 8;
    context->flags = (uint16)result;
    return result;
}

uint32 G3AudioState::StartSoundCommand(const G3SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004b9c0, "SLUS_008.06");
    uint32 high = command.arguments[3];
    uint32 low = command.arguments[4];
    uint32 handle = audio_state.MakeSoundHandle(low | (high << 8));
    uint32 volume = command.arguments[0];
    uint32 pan = command.arguments[1];
    uint32 pitch = command.arguments[2];
    uint32 index = command.arguments[5];
    SetVariable(index, handle);
    SetVariable(index + 1, handle >> 8);
    SetVariable(index + 2, handle >> 16);
    SetVariable(index + 3, handle >> 24);
    return audio_state.StartSound(handle, volume, pan, (uint16)((pitch - 128) << 5));
}

uint32 G3AudioState::StopSoundCommand(const G3SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004ba78, "SLUS_008.06");
    uint32 index = command.arguments[0];
    uint32 second = ReadSequenceVariable(index + 1);
    uint32 first = ReadSequenceVariable(index);
    uint32 third = ReadSequenceVariable(index + 2);
    uint32 fourth = ReadSequenceVariable(index + 3);
    uint32 handle = first | (second << 8) | (third << 16) | (fourth << 24);
    return audio_state.StopSound(handle);
}

uint32 G3AudioState::UpdateSoundCommand(const G3SequenceEvent &command)
{
    FUNCTION_MARKER(0x8004bae8, "SLUS_008.06");
    uint32 index = command.arguments[3];
    uint32 second = ReadSequenceVariable(index + 1);
    uint32 first = ReadSequenceVariable(index);
    uint32 third = ReadSequenceVariable(index + 2);
    uint32 fourth = ReadSequenceVariable(index + 3);
    uint32 handle = first | (second << 8) | (third << 16) | (fourth << 24);
    uint32 volume = command.arguments[0];
    uint32 pan = command.arguments[1];
    return audio_state.UpdateSoundVolumePan(handle, volume, pan);
}


G3SequenceSnapshot G3AudioState::SnapshotSequence(uint32 index)
{
    FUNCTION_MARKER(0x80049650, "SLUS_008.06");
    index &= 0xffff;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    G3SequenceSnapshot snapshot;
    snapshot.sequence_number = bank->sequence_number;
    snapshot.status = bank->status;
    snapshot.muted_channels = bank->muted_channels;
    snapshot.volume = bank->volume;
    snapshot.pan = bank->pan;
    snapshot.queued = bank->queued;
    return snapshot;
}

uint32 G3AudioState::Tick()
{
    FUNCTION_MARKER(0x80048870, "SLUS_008.06");
    const uint32 frame = callback_frame;
    if (buffer_address == 0)
        return 0;
    if ((Mixer().flags & 2) == 0)
    {
        SpuGetAllKeysStatus(Mixer().status);
        G3AudioMixer &mix = Mixer();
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
                G3SequenceBankRef bank = Bank(BankAddress(index));
                if ((bank->status & 1) != 0 && (bank->flags & 0x20) == 0)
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
                        uint32 head = bank->write_index;
                        bank->cursor = result;
                        bank->events[head] = decoded_event;
                        uint32 count = bank->queued;
                        head = bank->write_index + 1;
                        bank->write_index = (uint8)head;
                        bank->queued = (uint16)(count + 1);
                        if ((head & 0xff) == 16)
                            bank->write_index = 0;
                    }
                    while (bank->queued != 0)
                    {
                        uint32 tail = bank->read_index;
                        G3SequenceEvent &event = bank->events[tail];
                        uint32 delta = event.delta;
                        clock = bank->play_time;
                        uint32 now = bank->clock;
                        uint32 due = delta + clock;
                        if (now < due)
                            break;
                        uint32 count = bank->queued;
                        tail = bank->read_index + 1;
                        bank->play_time = due;
                        bank->queued = (uint16)(count - 1);
                        bank->read_index = (uint8)tail;
                        if ((tail & 0xff) == 16)
                            bank->read_index = 0;
                        event.Dispatch(bank, frame);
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
        sint32 signed_value = (sint32)(value << 16) >> 16;
        sint32 target = (sint16)Mixer().master_target;
        bool reached = step < 0 ? signed_value < target : target < signed_value;
        if (reached)
        {
            value = Mixer().master_target;
            uint32 callback = Mixer().master_callback;
            Mixer().master_step = 0;
            if (callback != 0)
                G3DispatchAudioFade(callback, frame);
        }
        SetMasterVolume((uint32)((sint32)(value << 16) >> 16));
    }
    step = (sint16)Mixer().sequence_step;
    unsigned_step = Mixer().sequence_step;
    if (step != 0 && (Mixer().clock & 1) == 0)
    {
        uint32 value = Mixer().sequence_volume + unsigned_step;
        sint32 signed_value = (sint32)(value << 16) >> 16;
        sint32 target = (sint16)Mixer().sequence_target;
        bool reached = step < 0 ? signed_value <= target : target <= signed_value;
        if (reached)
        {
            value = Mixer().sequence_target;
            uint32 callback = Mixer().sequence_callback;
            Mixer().sequence_step = 0;
            if (callback != 0)
                G3DispatchAudioFade(callback, frame);
        }
        SetSequenceVolume(value & 0xffff);
    }
    uint32 clock = Mixer().clock;
    Mixer().clock = clock + 1;
    return 0;
}

uint32 G3AudioState::PackBankMagic(uint32 first, uint32 second, uint32 third, uint32 fourth)
{
    FUNCTION_MARKER(0x80048d94, "SLUS_008.06");
    return (fourth & 0xff) | ((third & 0xff) << 8) | ((second & 0xff) << 16) | (first << 24);
}

uint32 G3AudioState::ReverbDepth()
{
    FUNCTION_MARKER(0x80049060, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    const G3SoundBankHeader *header = sound_bank.Header(bank);
    return (uint32)(sint32)(header ? header->reverb_depth : r_s16(bank + 0x16));
}

uint32 G3AudioState::SequenceCount()
{
    FUNCTION_MARKER(0x8004917c, "SLUS_008.06");
    uint32 bank = Mixer().sequence.data;
    if (bank == 0)
        return 0;
    const G3SoundBankHeader *header = sound_bank.Header(bank);
    return header ? header->sequence_count : r_u8(bank + 0x10);
}

G3SequenceTempo G3AudioState::ReadTempo(uint32 sequence)
{
    FUNCTION_MARKER(0x8004923c, "SLUS_008.06");
    uint32 table = Mixer().sequence.sequences;
    uint32 data = sound_bank.SequenceAddress(table, (uint16)sequence);
    uint32 offset = data - sound_bank.file.address;
    G3SequenceTempo tempo;
    if ((data & 3) == 0 && sound_bank.file.bytes >= sizeof(G3SequenceHeader) && offset <= sound_bank.file.bytes - sizeof(G3SequenceHeader))
    {
        const G3SequenceHeader *header = (const G3SequenceHeader *)(sound_bank.file.data + offset);
        tempo.value = header->tempo;
        tempo.divisor = header->divisor;
    }
    else
    {
        tempo.value = r_u32(data + 4);
        tempo.divisor = r_u16(data + 8);
    }
    return tempo;
}

uint32 G3AudioState::SetTempo(uint32 index, const G3SequenceTempo &parameters)
{
    FUNCTION_MARKER(0x80049274, "SLUS_008.06");
    uint32 divisor = parameters.divisor;
    uint32 value = parameters.value;
    uint32 whole = divisor != 0 ? value / divisor : 0xffffffff;
    uint32 remainder = divisor != 0 ? value % divisor : value;
    uint32 fraction = divisor != 0 ? (remainder << 16) / divisor : 0xffffffff;
    index &= 0xffff;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    uint32 rate = (whole << 16) + fraction;
    bank->tick_period = rate;
    uint32 mode = Mixer().timer_mode;
    uint32 clock = G3AudioSequencerClock(mode & 3);
    uint32 interval = rate != 0 ? clock / rate : 0xffffffff;
    bank->tick_step = (uint16)interval;
    mode = Mixer().timer_mode;
    rate = bank->tick_period;
    clock = G3AudioSequencerClock(mode & 3);
    remainder = rate != 0 ? clock % rate : clock;
    bank->tick_remainder = remainder;
    value = parameters.value;
    bank->tempo = value;
    divisor = parameters.divisor;
    bank->divisor = (uint16)divisor;
    return 0;
}

uint32 G3AudioState::AssignSequence(uint32 sequence, uint32 index)
{
    FUNCTION_MARKER(0x800491ac, "SLUS_008.06");
    index &= 0xffff;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    bank->sequence_number = (uint16)sequence;
    ResetSequence(bank);
    ReleaseBankVoices(index);
    uint32 interval = bank->tick_step;
    if (interval == 0)
    {
        G3SequenceTempo parameters = ReadTempo(sequence & 0xffff);
        SetTempo(index, parameters);
    }
    bank->muted_channels = 0;
    bank->live_channels = 0;
    return 0;
}

uint32 G3AudioState::StartSequence(uint32 index)
{
    FUNCTION_MARKER(0x8004933c, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        G3SequenceBankRef bank = Bank(BankAddress(index));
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

uint32 G3AudioState::StopSequence(uint32 index)
{
    FUNCTION_MARKER(0x800493c0, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        G3SequenceBankRef bank = Bank(BankAddress(index));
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

uint32 G3AudioState::PauseSequence(uint32 index)
{
    FUNCTION_MARKER(0x80049578, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        G3SequenceBankRef bank = Bank(BankAddress(index));
        uint32 flags = bank->status;
        bank->status = (uint16)(flags & 0xfffe);
        ReleaseBankVoices(index);
    }
    return 0;
}

uint32 G3AudioState::ResumeSequence(uint32 index)
{
    FUNCTION_MARKER(0x800495cc, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index >= count)
        return 0;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    if (bank->sequence_number == 0xff)
        return 0;
    uint32 flags4 = bank->flags;
    uint32 flags2 = bank->status;
    bank->flags = (uint16)(flags4 | 1);
    bank->status = (uint16)(flags2 | 1);
    return 0;
}

uint32 G3AudioState::UnmuteChannels(uint32 index, uint32 mask)
{
    FUNCTION_MARKER(0x80049900, "SLUS_008.06");
    G3SequenceBankRef bank = Bank(BankAddress(index));
    uint32 flags = bank->muted_channels;
    bank->muted_channels = (uint16)(flags & ~mask);
    return 0;
}

uint32 G3AudioState::ClearSequences()
{
    FUNCTION_MARKER(0x80049434, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    if (count != 0)
    {
        uint32 index = 0;
        do
        {
            G3SequenceBankRef bank = Bank(BankAddress(index));
            uint32 flags = bank->status;
            if ((flags & 1) != 0)
                StopSequence(index & 0xffff);
            ++index;
            bank->sequence_number = 0xff;
            count = Mixer().bank_count;
        } while ((index & 0xffff) < count);
    }
    return 0;
}

uint32 G3AudioState::EnableSequenceTicks(uint32 index)
{
    FUNCTION_MARKER(0x80049534, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        G3SequenceBankRef bank = Bank(BankAddress(index));
        uint32 flags = bank->flags;
        bank->flags = (uint16)(flags & 0xffdf);
    }
    return 0;
}

uint32 G3AudioState::DisableSequenceTicks(uint32 index)
{
    FUNCTION_MARKER(0x800494e0, "SLUS_008.06");
    uint32 count = Mixer().bank_count;
    index &= 0xffff;
    if (index < count)
    {
        G3SequenceBankRef bank = Bank(BankAddress(index));
        uint32 flags = bank->flags;
        bank->flags = (uint16)(flags | 0x20);
        ReleaseBankVoices(index);
    }
    return 0;
}

uint32 G3AudioState::SequenceStatus(uint32 index)
{
    FUNCTION_MARKER(0x80049628, "SLUS_008.06");
    index &= 0xffff;
    G3SequenceBankRef bank = Bank(BankAddress(index));
    return bank->status;
}

uint32 G3AudioState::PlayScriptSequence(uint32 sequence, uint32 index)
{
    FUNCTION_MARKER(0x8003ed08, "SLUS_008.06");
    uint32 enabled = game_progress.sound.active;
    if (enabled == 0)
        return 0;
    if ((sint32)index >= 2)
    {
        enabled = game_progress.sound.enabled_b;
        if (enabled == 0)
            return 0;
    }
    uint32 count = SequenceCount() & 0xffff;
    if ((sint32)sequence >= (sint32)count)
        sequence = 0;
    index &= 0xffff;
    G3SequenceSnapshot snapshot = SnapshotSequence(index);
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
