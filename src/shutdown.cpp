#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "archive_queue.h"
#include "level_selection.h"
#include "psx.h"

/* Extracted-file backend initialization boundary */
uint32 ArchiveQueueState::ReinitializeFileIo()
{
    this->receive_pending = 0;
    return 1;
}

void StopPadCommunication(void)
{
    FUNCTION_MARKER(0x80028524, "SLUS_008.06");
    PadStopCom();
}

void GameProgress::StopCallbacksAndClock(void)
{
    FUNCTION_MARKER(0x8002ed54, "SLUS_008.06");
    DrawSyncCallback(0);
    VSyncCallback(0);
    CdSyncCallback(0);
    CdReadyCallback(0);
    EnterGameCriticalSection();
    this->clock.Stop();
    ExitGameCriticalSection();
}

void GameProgress::ShutdownGame()
{
    PSX_RECT clear_rect;
    clear_rect.x = 0;
    clear_rect.y = 0;
    clear_rect.w = 1024;
    clear_rect.h = 512;
    audio_state.ResetLevelAudio();
    audio_state.ShutdownGameAudio();
    SetDispMask(0);
    ClearImage(&clear_rect, 0, 0, 0);
    DrawSync(0);
    {
#ifndef NDEBUG
        printf("--->DEMO: Cleanup!\n");
#endif
    }
    this->StopCallbacksAndClock();
    StopPadCommunication();
    VSync(5);
    StopCallback();
    this->replay_input.Initialize();
    {
#ifndef NDEBUG
        printf("--->DEMO: Bye!\n");
#endif
    }
}
