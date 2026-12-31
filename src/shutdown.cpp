#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "archive_queue.h"
#include "level_selection.h"
#include "psx.h"

void StopPadCommunication(void)
{
    FUNCTION_MARKER(0x80028524, "SLUS_008.06");
    PadStopCom();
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
    VSyncCallback(0);
    StopPadCommunication();
    StopCallback();
    this->replay_input.Initialize();
    {
#ifndef NDEBUG
        printf("--->DEMO: Bye!\n");
#endif
    }
}
