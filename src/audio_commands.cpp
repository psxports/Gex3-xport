#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_commands.h"
#include "voice_stream.h"

void AudioCommandQueue::Drain()
{
    uint32 remaining = count;
    while (remaining != 0)
    {
        uint32 index = tail;
        entries[index].Execute();
        remaining = count;
        index = tail + 1;
        tail = (uint8)index;
        count = (uint16)(remaining - 1);
        if ((index & 0xff) == 32)
            tail = 0;
        remaining = count;
    }
}

uint32 AudioCommand::Execute() const
{
    FUNCTION_MARKER(0x8004c108, "SLUS_008.06");
    switch (kind)
    {
        case Play:
            return audio_state.StartSound(handle, volume, pan, option);
        case Stop:
            return audio_state.StopSound(handle);
        case UpdateVolumePan:
            return audio_state.UpdateSoundVolumePan(handle, volume, pan);
        case UpdateParameters:
            return audio_state.SetVoiceParameters(handle, volume, pan, option);
        case StopAll:
            return audio_state.StopAllSounds();
        case ReserveVoice:
            return audio_state.ReserveVoice();
        case ApplyStreamAttributes:
            return voice_stream.ApplyVoiceAttributes();
        case KeyOn:
            return audio_state.QueueKeyOn(handle);
        case KeyOff:
            return audio_state.QueueKeyOff(handle);
        default:
            return 0x800a0000;
    }
}

uint32 AudioCommandQueue::FindHandle(uint32 handle)
{
    FUNCTION_MARKER(0x8004bcd4, "SLUS_008.06");
    EnterGameCriticalSection();
    uint32 remaining = (uint32)(sint32)(sint16)this->count;
    uint32 head = this->tail;
    if (remaining != 0)
    {
        do
        {
            const AudioCommand *command = &this->entries[head];
            uint32 kind = command->kind;
            if (kind == AudioCommand::Play)
            {
                uint32 cur_handle = command->handle;
                if (cur_handle == handle)
                {
                    ExitGameCriticalSection();
                    return 1;
                }
            }
            ++head;
            if ((sint16)(head & 0xffff) == 0x20)
                head = 0;
            --remaining;
        } while ((remaining & 0xffff) != 0);
    }
    ExitGameCriticalSection();
    return audio_state.IsHandlePlaying(handle) & 0xffff;
}

uint32 AudioCommandQueue::FindSound(uint32 sound, uint32 *mixer_token_out)
{
    FUNCTION_MARKER(0x8004be24, "SLUS_008.06");
    EnterGameCriticalSection();
    uint32 remaining = (uint32)(sint32)(sint16)this->count;
    uint32 head = this->tail;
    if (remaining != 0)
    {
        do
        {
            const AudioCommand *command = &this->entries[head];
            uint32 kind = command->kind;
            if (kind == AudioCommand::Play)
            {
                uint32 cur_sound = (uint16)command->handle;
                if (cur_sound == (sound & 0xffff))
                {
                    ExitGameCriticalSection();
                    return 1;
                }
            }
            ++head;
            if ((sint16)(head & 0xffff) == 0x20)
                head = 0;
            --remaining;
        } while ((remaining & 0xffff) != 0);
    }
    ExitGameCriticalSection();
    return audio_state.IsSoundPlaying(sound & 0xffff, mixer_token_out) & 0xffff;
}

void AudioCommandQueue::Enqueue(AudioCommand::Kind command, uint32 volume, uint32 pan, uint32 handle, uint32 option)
{
    FUNCTION_MARKER(0x8004c008, "SLUS_008.06");
    uint32 count = this->count;
    if (count >= 0x1e)
    {
        command = AudioCommand::StopAll;
        if (count >= 0x1f)
            return;
    }
    EnterGameCriticalSection();
    uint32 index = this->head;
    AudioCommand *entry = &this->entries[index];
    entry->kind = command;
    entry->volume = (uint8)volume;
    entry->pan = (uint8)pan;
    entry->handle = handle;
    entry->option = (uint16)option;
    index = this->head + 1;
    this->head = (uint8)index;
    if ((index & 0xff) == 0x20)
        this->head = 0;
    this->count = (uint16)(this->count + 1);
    ExitGameCriticalSection();
}

uint32 AudioState::EnqueueVoiceReservation()
{
    FUNCTION_MARKER(0x80049934, "SLUS_008.06");
    mixer_storage.commands.Enqueue(AudioCommand::ReserveVoice, 0, 0, 0, 0);
    return 0;
}

uint32 AudioState::EnqueueStreamAttributes()
{
    FUNCTION_MARKER(0x80049968, "SLUS_008.06");
    mixer_storage.commands.Enqueue(AudioCommand::ApplyStreamAttributes, 0, 0, 0, 0);
    return 0;
}

uint32 AudioState::EnqueueVoiceKey(uint32 enabled, uint32 mask)
{
    FUNCTION_MARKER(0x8004999c, "SLUS_008.06");
    AudioCommand::Kind command = enabled == 1 ? AudioCommand::KeyOn : AudioCommand::KeyOff;
    mixer_storage.commands.Enqueue(command, 0, 0, mask, 0);
    return 0;
}

uint32 AudioState::EnqueueSound(uint32 sound, uint32 volume, uint32 pan, uint32 option)
{
    FUNCTION_MARKER(0x8004bb6c, "SLUS_008.06");
    uint32 handle = MakeSoundHandle(sound & 0xffff);
    uint32 signed_option = (uint32)(sint32)(sint16)(option & 0xffff);
    mixer_storage.commands.Enqueue(AudioCommand::Play, volume & 0xff, pan & 0xff, handle, signed_option);
    return handle;
}

uint32 AudioState::EnqueueStopSound(uint32 handle)
{
    FUNCTION_MARKER(0x8004bbd8, "SLUS_008.06");
    mixer_storage.commands.Enqueue(AudioCommand::Stop, 0, 0, handle, 0);
    return handle;
}

uint32 AudioState::EnqueueStopAll()
{
    FUNCTION_MARKER(0x8004bc18, "SLUS_008.06");
    mixer_storage.commands.Enqueue(AudioCommand::StopAll, 0, 0, 0, 0);
    return 0;
}

uint32 AudioState::EnqueueSoundParameters(uint32 handle, uint32 volume, uint32 pan, uint32 pitch)
{
    FUNCTION_MARKER(0x8004bf74, "SLUS_008.06");
    uint32 pitch_offset = (uint32)(sint32)(sint16)(pitch & 0xffff);
    mixer_storage.commands.Enqueue(AudioCommand::UpdateParameters, volume & 0xff, pan & 0xff, handle, pitch_offset);
    return handle;
}
