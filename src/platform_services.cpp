#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "audio_clock.h"
#include "save_slots.h"
#include "psx.h"
#include "psx_spu.h"

/* Preserve the existing SDK service result at the scalar boundary */
uint32 EnterGameCriticalSection(void)
{
    return EnterCriticalSectionPSX();
}

/* The original callers do not consume a critical-exit result */
void ExitGameCriticalSection(void)
{
    ExitCriticalSection();
}

/* Adapt the proven VBlank handler to the native callback signature */
void VBlankCallback(void)
{
    audio_field_clock.OnField();
}

uint32 SetGameReverbMode(uint32 mode)
{
    SpuReverbAttr attribute = {0};
    attribute.mask = SPU_REV_MODE;
    attribute.mode = mode;
    return SpuSetReverbModeParam(&attribute);
}

void SetGameReverbDepth(uint32 left, uint32 right)
{
    SpuReverbAttr attribute = {0};
    attribute.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    attribute.depth.left = (sint16)(left & 0xffff);
    attribute.depth.right = (sint16)(right & 0xffff);
    SpuSetReverbDepth(&attribute);
}

uint32 ApplyVoiceEnvelope(uint32 voice, uint32 attack, uint32 decay, uint32 sustain, uint32 release, uint32 level, uint32 attack_mode, uint32 sustain_mode, uint32 release_mode)
{
    SpuVoiceAttr attribute = {0};
    attribute.voice = voice < 32 ? (1u << voice) : 0;
    attribute.mask = SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR | SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL | SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_RMODE;
    attribute.ar = (uint16)(attack & 0x7f);
    attribute.dr = (uint16)(decay & 0xf);
    attribute.sr = (uint16)(sustain & 0x7f);
    attribute.rr = (uint16)(release & 0x1f);
    attribute.sl = (uint16)(level & 0xf);
    attribute.a_mode = attack_mode;
    attribute.s_mode = sustain_mode;
    attribute.r_mode = release_mode;
    SpuSetVoiceAttr(&attribute);
    /* The original delay loop exits with a zero comparison result */
    return 0;
}
