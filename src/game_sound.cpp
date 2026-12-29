#include "xport.h"
#include "psx.h"
#include "psx_spu.h"
#include "game_functions.h"

uint32 AudioState::ShutdownGameAudio()
{
    FUNCTION_MARKER(0x8003ece0, "SLUS_008.06");
    game_progress.sound.active = (uint8)(0);
    return Shutdown();
}

uint32 AudioState::PauseGameAudio()
{
    FUNCTION_MARKER(0x8003eeac, "SLUS_008.06");
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    ClearBankReverb();
    return PauseVoices();
}

uint32 AudioState::ResumeGameAudio()
{
    FUNCTION_MARKER(0x8003eee4, "SLUS_008.06");
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    EnableBankReverb();
    return ResumeVoices();
}

uint32 AudioState::ResetLevelReverbAndAudio()
{
    FUNCTION_MARKER(0x8003ef64, "SLUS_008.06");
    ResetLevelAudio();
    return EnableBankReverb();
}

uint32 AudioState::ResetMusicTicks()
{
    FUNCTION_MARKER(0x8003ef8c, "SLUS_008.06");
    for (uint32 index = 2; index < 4; ++index)
    {
        DisableSequenceTicks(index);
        if ((SequenceStatus(index) & 0xffff) == 1)
        {
            StopSequence(index);
            StartSequence(index);
        }
    }
    return 0;
}

uint32 AudioState::EnableMusicTicks()
{
    FUNCTION_MARKER(0x8003f004, "SLUS_008.06");
    for (uint32 index = 2; index < 4; ++index)
    {
        EnableSequenceTicks(index);
    }
    return 0;
}

uint32 AudioState::StopGameEffects()
{
    FUNCTION_MARKER(0x8003f040, "SLUS_008.06");
    DisableSequenceTicks(1);
    return EnqueueStopAll();
}

uint32 AudioState::EnableEffectTicks()
{
    FUNCTION_MARKER(0x8003f068, "SLUS_008.06");
    return EnableSequenceTicks(1);
}

uint32 AudioState::IsEffectHandlePlaying(uint32 handle)
{
    FUNCTION_MARKER(0x8003f088, "SLUS_008.06");
    return IsHandlePlaying(handle) & 0xffff;
}

uint32 AudioState::FindQueuedEffectHandle(uint32 handle)
{
    FUNCTION_MARKER(0x8003f0a8, "SLUS_008.06");
    return mixer_storage.commands.FindHandle(handle) & 0xffff;
}

uint32 AudioState::IsEffectPlaying(uint32 sound)
{
    FUNCTION_MARKER(0x8003f0c8, "SLUS_008.06");
    return IsSoundPlaying(sound & 0xffff, 0) & 0xffff;
}

uint32 AudioState::FindQueuedEffect(uint32 sound, uint32 *mixer_token_out)
{
    FUNCTION_MARKER(0x8003f0e8, "SLUS_008.06");
    return mixer_storage.commands.FindSound(sound & 0xffff, mixer_token_out) & 0xffff;
}

uint32 AudioState::CountPlayingEffects(uint32 sound)
{
    FUNCTION_MARKER(0x8003f108, "SLUS_008.06");
    return CountPlayingSounds(sound & 0xffff) & 0xffff;
}

uint32 AudioState::PlayDefaultEffect(uint32 sound, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x8003f128, "SLUS_008.06");
    sound &= 0xffff;
    if (sound == 0)
        return 0;
    if (game_progress.sound.active == 0)
        return 0;
    uint32 enabled = game_progress.sound.effects_enabled;
    if (operands != 0)
        operands->fmt_arg0 = 0x5a;
    if (enabled == 0)
        return 0;
    uint32 handle = EnqueueSound(sound, 0x5a, 0x40, 0);
    if (operands != 0)
    {
        operands->fmt_arg1 = 0x40;
        operands->fmt_arg2 = handle;
    }
    return handle;
}

uint32 AudioState::StopEffect(uint32 handle)
{
    FUNCTION_MARKER(0x8003f18c, "SLUS_008.06");
    uint32 enabled = game_progress.sound.active;
    if (enabled != 0)
        return EnqueueStopSound(handle);
    return enabled;
}

uint32 AudioState::PlayEffect(uint32 sound, uint32 volume, uint32 pan, uint32 option)
{
    FUNCTION_MARKER(0x8003f1c4, "SLUS_008.06");
    sound &= 0xffff;
    if (sound == 0)
        return 0;
    uint32 enabled = game_progress.sound.active;
    if (enabled == 0)
        return 0;
    enabled = game_progress.sound.effects_enabled;
    if (enabled == 0)
        return 0;
    uint32 pitch = (uint32)(sint32)(sint16)(option & 0xffff);
    return EnqueueSound(sound, volume & 0xffff, pan & 0xffff, pitch);
}

uint32 AudioState::UpdateEffect(uint32 handle, uint32 volume, uint32 pan, uint32 pitch)
{
    FUNCTION_MARKER(0x8003f22c, "SLUS_008.06");
    if (handle == 0)
        return 0;
    if (game_progress.sound.active == 0)
        return 0;
    if (game_progress.sound.effects_enabled == 0)
        return 0;
    uint32 signed_pitch = (uint32)((sint32)(pitch << 16) >> 16);
    return EnqueueSoundParameters(handle, volume & 0xffff, pan & 0xffff, signed_pitch);
}
