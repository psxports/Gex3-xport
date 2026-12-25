#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "audio_commands.h"
#include "voice_stream.h"

void G3AudioCommandQueue::Drain()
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

uint32 G3AudioCommand::Execute() const
{
    FUNCTION_MARKER(0x8004c108, "SLUS_008.06");
    switch (kind)
    {
    case Play: return audio_state.StartSound(handle, volume, pan, option);
    case Stop: return audio_state.StopSound(handle);
    case UpdateVolumePan: return audio_state.UpdateSoundVolumePan(handle, volume, pan);
    case UpdateParameters: return audio_state.SetVoiceParameters(handle, volume, pan, option);
    case StopAll: return audio_state.StopAllSounds();
    case ReserveVoice: return audio_state.ReserveVoice(handle);
    case ApplyStreamAttributes: return voice_stream.ApplyVoiceAttributes();
    case KeyOn: return audio_state.QueueKeyOn(handle);
    case KeyOff: return audio_state.QueueKeyOff(handle);
    default: return 0x800a0000;
    }
}

uint32 G3AudioCommandQueue::FindHandle(uint32 handle)
{
    FUNCTION_MARKER(0x8004bcd4, "SLUS_008.06");
    G3EnterCritical8008A05C();
    uint32 remaining = (uint32)(sint32)(sint16)this->count;
    uint32 head = this->tail;
    if (remaining != 0)
    {
        do
        {
            const G3AudioCommand *command = &this->entries[head];
            uint32 kind = command->kind;
            if (kind == G3AudioCommand::Play)
            {
                uint32 current_handle = command->handle;
                if (current_handle == handle)
                {
                    G3ExitCritical8008A03C();
                    return 1;
                }
            }
            ++head;
            if ((sint16)(head & 0xffff) == 0x20)
                head = 0;
            --remaining;
        } while ((remaining & 0xffff) != 0);
    }
    G3ExitCritical8008A03C();
    return audio_state.IsHandlePlaying(handle) & 0xffff;
}

uint32 G3AudioCommandQueue::FindSound(uint32 sound, uint32 *third_glyph)
{
    FUNCTION_MARKER(0x8004be24, "SLUS_008.06");
    G3EnterCritical8008A05C();
    uint32 remaining = (uint32)(sint32)(sint16)this->count;
    uint32 head = this->tail;
    if (remaining != 0)
    {
        do
        {
            const G3AudioCommand *command = &this->entries[head];
            uint32 kind = command->kind;
            if (kind == G3AudioCommand::Play)
            {
                uint32 current_sound = (uint16)command->handle;
                if (current_sound == (sound & 0xffff))
                {
                    G3ExitCritical8008A03C();
                    return 1;
                }
            }
            ++head;
            if ((sint16)(head & 0xffff) == 0x20)
                head = 0;
            --remaining;
        } while ((remaining & 0xffff) != 0);
    }
    G3ExitCritical8008A03C();
    return audio_state.IsSoundPlaying(sound & 0xffff, third_glyph) & 0xffff;
}

void G3AudioCommandQueue::Enqueue(G3AudioCommand::Kind command, uint32 volume, uint32 pan, uint32 handle, uint32 data, uint32 option)
{
    FUNCTION_MARKER(0x8004c008, "SLUS_008.06");
    uint32 count = this->count;
    if (count >= 0x1e)
    {
        command = G3AudioCommand::StopAll;
        if (count >= 0x1f)
            return;
    }
    G3EnterCritical8008A05C();
    uint32 index = this->head;
    G3AudioCommand *entry = &this->entries[index];
    entry->kind = (uint8)command;
    entry->volume = (uint8)volume;
    entry->pan = (uint8)pan;
    entry->handle = handle;
    entry->option = (uint16)option;
    entry->data = data;
    index = this->head + 1;
    this->head = (uint8)index;
    if ((index & 0xff) == 0x20)
        this->head = 0;
    this->count = (uint16)(this->count + 1);
    G3ExitCritical8008A03C();
}

uint32 G3AudioState::EnqueueSound(uint32 sound, uint32 volume, uint32 pan, uint32 option)
{
    FUNCTION_MARKER(0x8004bb6c, "SLUS_008.06");
    uint32 handle = MakeSoundHandle(sound & 0xffff);
    uint32 signed_option = (uint32)(sint32)(sint16)(option & 0xffff);
    mixer_storage.commands.Enqueue(G3AudioCommand::Play, volume & 0xff, pan & 0xff, handle, 0, signed_option);
    return handle;
}

uint32 G3AudioState::EnqueueStopAll()
{
    FUNCTION_MARKER(0x8004bc18, "SLUS_008.06");
    mixer_storage.commands.Enqueue(G3AudioCommand::StopAll, 0, 0, 0, 0, 0);
    return 0;
}

uint32 G3AudioState::EnqueueVoiceReservation(uint32 callback)
{
    FUNCTION_MARKER(0x80049934, "SLUS_008.06");
    mixer_storage.commands.Enqueue(G3AudioCommand::ReserveVoice, 0, 0, callback, 0, 0);
    return 0;
}

uint32 G3AudioState::EnqueueStreamAttributes()
{
    FUNCTION_MARKER(0x80049968, "SLUS_008.06");
    mixer_storage.commands.Enqueue(G3AudioCommand::ApplyStreamAttributes, 0, 0, 0, 0, 0);
    return 0;
}

uint32 G3AudioState::EnqueueVoiceKey(uint32 enabled, uint32 mask)
{
    FUNCTION_MARKER(0x8004999c, "SLUS_008.06");
    G3AudioCommand::Kind command = enabled == 1 ? G3AudioCommand::KeyOn : G3AudioCommand::KeyOff;
    mixer_storage.commands.Enqueue(command, 0, 0, mask, 0, 0);
    return 0;
}

uint32 G3AudioState::EnqueueStopSound(uint32 handle)
{
    FUNCTION_MARKER(0x8004bbd8, "SLUS_008.06");
    mixer_storage.commands.Enqueue(G3AudioCommand::Stop, 0, 0, handle, 0, 0);
    return handle;
}

uint32 G3AudioState::EnqueueSoundParameters(uint32 handle, uint32 volume, uint32 pan, uint32 pitch)
{
    FUNCTION_MARKER(0x8004bf74, "SLUS_008.06");
    uint32 pitch_offset = (uint32)(sint32)(sint16)(pitch & 0xffff);
    mixer_storage.commands.Enqueue(G3AudioCommand::UpdateParameters, volume & 0xff, pan & 0xff, handle, 0, pitch_offset);
    return handle;
}
