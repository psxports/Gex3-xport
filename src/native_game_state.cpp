#include <string.h>

#include "object_pool.h"
#include "level_code_registry.h"
#include "game_random.h"
#include "game_functions.h"
#include "psx.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "text_state.h"
#include "intro_sequence.h"
#include "cinematic_state.h"
#include "collision_state.h"
#include "level_selection.h"
#include "save_session.h"
#include "debug_menu.h"
#include "level_resources.h"
#include "archive_queue.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "audio_state.h"

uint32 GameProgress::ResetRuntimeState()
{
    FUNCTION_MARKER(0x80019440, "SLUS_008.06");
    ObjectSlot &player = player_lifecycle.default_slot;
    memset(&player.state.render, 0, sizeof(player.state.render));
    player.contact.Clear();
    memset(&player.state.behavior, 0, sizeof(player.state.behavior));
    memset(this->console_words, 0, sizeof(this->console_words));
    const ObjectLinks empty_links = {
        {0, 0},
        true, 0, 0, {PlayerLifecycle::default_object}
    };
    player.links = empty_links;
    this->Initialize();
    CameraViewMatrices empty_matrices = {0};
    this->camera_matrices = empty_matrices;
    memset(&this->frustum, 0, sizeof(this->frustum));
    script_suspension.ClearVariables();
    script_suspension.ClearAuxiliaryVariables();
    script_suspension.ClearThresholdSlots();
    script_suspension.ClearTextSlots();
    script_suspension.ClearTimedSlots();
    pad_vibration.ClearDeviceState();
    col_state.ResetContacts();
    return MemPack::origin;
}

static void InitializeNativeGameState()
{
    game_random.Initialize();
    audio_state.Initialize();
    game_progress.Initialize();
    game_progress.adjusted_level_parameter = 320;
    game_progress.pause_transition_word = 0;
    game_progress.camera_tracking.Clear();
    player_lifecycle.InitializeProbes();
    game_progress.camera_options = 0;
    game_progress.camera_tuning.Initialize();
    game_progress.timer_prev_ticks = 0xffffffff;
    game_progress.next_object_serial = 1;
    game_progress.level_sound_effect.Clear();
    game_progress.level_sound_effect_tail = 0;
    script_suspension.Initialize();
    script_pos.Initialize();
    costume_state.Initialize();
    named_res.Clear();
    archive_queue.Initialize();
    voice_stream.Initialize();
    archive_directory.Initialize();
    debug_menu_state.Initialize();
    game_progress.InitializeFrameDiagnostics();
    player_lifecycle.blink_phase = 0;
    particle_trails.Initialize();
    code_sequence_recognizer.Initialize();
    pad_vibration.Initialize();
    game_text_state.Clear();
    secondary_game_random.Initialize();
    game_progress.secondary_rng_reset_flag = 0;
    intro_sequence.Initialize();
    cinematic_sequences.Clear();
    cinematic_sequences.ClearPlayback();
    level_selection.Initialize();
    level_selection.InitializeReplayCycle();
    level_selection.InitializeDestinations();
    save_session.Initialize();
    save_menu_layout.Initialize();
    col_state.Initialize();
    col_state.plane_test_mode = 1;
}

extern "C" void RunGame(void)
{
    const uint32 stack_top = 0x80200000;
    const uint32 stack_base = stack_top - 8;
    InitializeNativeGameState();
    const uint32 heap_bytes = MemPack::stack_limit - MemPack::origin - 8;
    // the original delay slot advances only the heap start
    InitHeap(MemPack::origin + 4, heap_bytes);
    (void)game_progress.RunMainLoop(stack_base);
    game_progress.frame_buffers.ReleaseBuffers();
    game_progress.replay_input.Initialize();
    level_code_registry.Reset();
    level_res.Clear();
    player_lifecycle.asset.Clear();
}
