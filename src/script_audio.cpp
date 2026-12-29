#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "voice_stream.h"

uint32 AudioScriptCommand::PlaySequence(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015DF0, "SLUS_008.06");
    this->Dispatch();
    return 3;
}

// short records lack the second operand required by both audio actions
uint32 ShortAudioCommand::SkipShortAudioOpcode26(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015e30, "SLUS_008.06");
    return 2;
}

uint32 ShortAudioCommand::SkipShortAudioOpcode27(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015e64, "SLUS_008.06");
    return 2;
}

uint32 ShortAudioCommand::SkipShortAudioOpcode28(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015e98, "SLUS_008.06");
    return 2;
}

uint32 AudioScriptCommand::DispatchAudioOpcode29(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015ecc, "SLUS_008.06");
    this->Dispatch();
    return 3;
}

uint32 AudioScriptCommand::DispatchAudioOpcode30(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015f0c, "SLUS_008.06");
    this->Dispatch();
    return 3;
}

uint32 AudioScriptCommand::SetVariable(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800174d8, "SLUS_008.06");
    this->Dispatch();
    return 3;
}

void AudioScriptCommand::Dispatch() const
{
    FUNCTION_MARKER(0x8003EAB0, "SLUS_008.06");
    if (opcode == 25)
        audio_state.PlayScriptSequence(sequence_or_var_idx, bank_idx_or_val);
    else if (opcode == 86)
        audio_state.SetScriptVariable((uint32)(sint16)sequence_or_var_idx, (uint32)(sint16)bank_idx_or_val);
}

uint32 ScriptSoundCommand::ControlSound(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80017410, "SLUS_008.06");
    uint32 sel_mode = this->mode;
    if (sel_mode == 0xffff)
    {
        game_progress.sound.effects_enabled = (uint8)(1);
        game_progress.sound.music_enabled = (uint8)(1);
        audio_state.EnableEffectTicks();
        audio_state.EnableMusicTicks();
    }
    else if (sel_mode == 0xfffe)
    {
        game_progress.sound.effects_enabled = (uint8)(0);
        game_progress.sound.music_enabled = (uint8)(0);
        audio_state.StopGameEffects();
        audio_state.ResetMusicTicks();
    }
    else if ((sint32)sel_mode >= 128)
    {
        uint32 sound = (uint16)sel_mode;
        audio_state.PlayDefaultEffect(sound, 0);
    }
    return 2;
}

uint32 SequenceVolumeCommand::SetVolume(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800174b4, "SLUS_008.06");
    uint32 sequence_volume = this->volume;
    audio_state.SetSequenceVolumeOption(sequence_volume);
    return 2;
}

uint32 RandomVoiceCommand::RequestRandom(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80017dd0, "SLUS_008.06");
    uint32 voice_key = this->key;
    uint32 voice_divisor = this->divisor;
    voice_stream.RequestRandom(voice_key, voice_divisor);
    return 3;
}

uint32 VoiceRequestCommand::RequestVoice(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80017df8, "SLUS_008.06");
    uint32 voice_key = this->key;
    uint32 is_enabled = this->enabled;
    voice_stream.Request(voice_key, is_enabled);
    return 3;
}

uint32 VoiceStreamState::ScriptResetVoicePlayback()
{
    FUNCTION_MARKER(0x80017e20, "SLUS_008.06");
    this->ResetPlayback();
    return 1;
}

uint32 VoiceStreamState::ScriptPauseVoicePlayback()
{
    FUNCTION_MARKER(0x80017e40, "SLUS_008.06");
    this->RequestPause();
    return 1;
}

uint32 VoiceStreamState::ScriptResumeVoicePlayback()
{
    FUNCTION_MARKER(0x80017e60, "SLUS_008.06");
    this->Resume();
    return 1;
}

uint32 RandomVoiceCommand::SetDefault(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018c7c, "SLUS_008.06");
    uint32 voice_key = this->key;
    uint32 voice_divisor = this->divisor;
    voice_stream.SetDefault(voice_key, voice_divisor);
    return 3;
}

uint32 VoiceStreamState::ScriptClearDefaultVoice()
{
    FUNCTION_MARKER(0x80018ca4, "SLUS_008.06");
    this->ClearDefault();
    return 1;
}
