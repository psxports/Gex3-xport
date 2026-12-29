#include "xport.h"
#include "psx.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "archive_queue.h"

uint32 MainState::Initialize()
{
    FUNCTION_MARKER(0x8002da58, "SLUS_008.06");
    this->current = 1;
    this->previous = 0;
    this->movie_idx = 0xffffffff;
    this->movie_pending = 0;
    this->prev_movie = 0;
    this->exit_requested = 0;
    return 0xffffffff;
}

void EmptyMainState()
{
    FUNCTION_MARKER(0x8002e218, "SLUS_008.06");
}

uint32 MainState::Start(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e220, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    game_progress.frame_buffers.InitializeDisplay(0x200, 0xf0);
    InitGeom();
    SetGeomOffset(0x100, 0x78);
    SetGeomScreen(0x140);
    game_progress.clock.Start();
    game_text_state.Initialize();
    player_lifecycle.asset.LoadObject((const uint8 *)"\\g3\\object\\gex\\gex.drm", frame);
    player_lifecycle.asset.InitializeState();
    player_lifecycle.objects = PlayerObjectLinks();
    player_lifecycle.ground_query = SavedGroundQuery();
    player_lifecycle.default_slot.state.render.resource = player_lifecycle.asset.file.address;
    VSyncCallback(VBlankCallback);
    DrawSyncCallback(DrawCompleteCallback);
    game_progress.InitializeControllers();
    if ((game_progress.system_flags & 0x1000) == 0)
    {
        audio_state.StartGameAudio();
        voice_stream.InitializePlayback();
    }
    save_menu_layout.ReserveStorage();
    game_random.Seed(0);
    this->movie_idx = 0;
    this->current = 6;
    return 6;
}

uint32 GameProgress::UpdateGameFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027b20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    this->UpdateControllers(0, 0, frame);
    return this->UpdateFrame(frame);
}

uint32 MainState::RunGame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e370, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.UpdateGameFrame(frame);
    voice_stream.Update();
    if ((sint32)(sint16)game_progress.session_mode == 0)
        return 0;
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode != 0 && mode != 8 && mode != 9)
        return 9;
    game_progress.play_mode = (uint16)(0);
    game_progress.frame_buffers.FadeScreen();
    audio_state.ResetLevelAudio();
    game_progress.mempack.Pop();
    if ((sint32)(sint16)game_progress.session_mode == 2)
    {
        this->current = 6;
        this->movie_idx = 0x10;
        return 0x10;
    }
    this->current = 3;
    return game_progress.SelectTransitionSequence();
}

uint32 MainState::LoadLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e61c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 voice_phase = voice_stream.phase;
    if (voice_phase != 0)
    {
        do
        {
            voice_stream.Update();
            voice_phase = voice_stream.phase;
        } while (voice_phase != 0);
    }
    if (game_progress.level_bindings.level_status != LevelBindings::NoLevel && (game_progress.system_flags & 0x1000) == 0)
        audio_state.FadeOutLevel();
    if (this->previous == 6)
    {
        game_progress.frame_buffers.PresentDisplay();
        game_progress.ShowLoadingImage((const uint8 *)"\\g3\\game\\psx\\loading.tim", frame);
    }
    (uint32) DrawSync(0);
    game_progress.pacing.render_frames = 0;
    game_progress.mempack.Push();
    if ((game_progress.system_flags & 0x1000) == 0)
        audio_state.LoadLevelAudio(game_progress.level_archive_base, frame);
    game_progress.replay_input.LoadLevel(frame);
    game_progress.LoadLevel(frame);
    game_text_state.SelectFontTexture(game_progress.level_bindings.Level().font_name);
    if ((sint32)(sint16)game_progress.session_mode == 2)
    {
        uint32 flags = game_progress.game_flags;
        game_progress.play_mode = (uint16)(9);
        game_progress.game_flags = flags | 1;
    }
    game_progress.session_mode = (uint16)(0);
    this->current = 2;
    return game_progress.frame_buffers.PresentDisplay();
}

uint32 MainState::ShowWarning(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e7ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    (uint32) DrawSync(0);
    game_progress.mempack.Push();
    OwnedArchiveFile warning;
    warning.ReadFile((const uint8 *)"\\g3\\game\\psx\\warning.tim", frame);
    warning.file.UploadTim(0, 0, 0);
    game_progress.mempack.Pop();
    game_progress.pacing.elapsed_fields = 0;
    this->current = 5;
    return 5;
}

uint32 MainState::WaitForWarning(uint32)
{
    FUNCTION_MARKER(0x8002e8f4, "SLUS_008.06");
    if (game_progress.pacing.elapsed_fields >= 151)
    {
        this->current = 6;
        this->movie_idx = 0;
    }
    return 6;
}

uint32 MainState::RequestExit(uint32)
{
    FUNCTION_MARKER(0x8002ebcc, "SLUS_008.06");
    this->exit_requested = 1;
    return 1;
}

static void IdleMainState()
{
    FUNCTION_MARKER(0x8002ebd8, "SLUS_008.06");
}

struct MainStateAction
{
    uint32 (MainState::*update)(uint32);
    void (*idle)();
};

static const MainStateAction main_actions[] = {
    {0,                          EmptyMainState},
    {&MainState::Start,          0             },
    {&MainState::RunGame,        0             },
    {&MainState::LoadLevel,      0             },
    {&MainState::ShowWarning,    0             },
    {&MainState::WaitForWarning, 0             },
    {&MainState::PlayMovie,      0             },
    {&MainState::RequestExit,    0             },
    {0,                          IdleMainState },
};

void MainState::Invoke(uint32 guest_stack)
{
    uint32 index = current & 0x1fffffff;
    if (index >= sizeof(main_actions) / sizeof(main_actions[0]))
    {
        (void)DispatchFailure("main state", current);
        return;
    }
    const MainStateAction &action = main_actions[index];
    if (action.update)
        (void)(this->*action.update)(guest_stack);
    else
        action.idle();
}

uint32 GameProgress::RunMainLoop(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002ebe8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    this->ResetRuntimeState();
    sint32 event = OpenEvent(0xf0000010, 0x1000, 0x1000, NativeMainEvent);
    EnableEvent(event);
    this->mempack.Init();
    archive_directory.LoadDirectory("\\BIGFILE.DAT;1");
    this->prev_level = 0xff;
    this->cur_level = 0xff;
    this->main_flags = 0;
    this->disp_buffer = 0;
    this->render_buffer = 0;
    this->lives = 5;
    level_selection.InitializeStartupLevel();
    this->startup_reset_word = 0;
    main_state.Initialize();
    uint32 exiting;
    do
    {
        uint32 state = main_state.current;
        main_state.Invoke(frame);
        exiting = main_state.exit_requested;
        main_state.previous = state;
    } while (exiting == 0);
    ShutdownGame();
    return 0;
}
