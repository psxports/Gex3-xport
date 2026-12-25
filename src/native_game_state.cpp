#include "level_code_registry.h"
#include "game_random.h"
#include "game_progress.h"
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

void G3InitializeCharacterAnimation();
void G3InitializePlayerDeathDelay();

extern "C" void initialize_native_game_state(void)
{
    game_random.Initialize();
    level_code_registry.InitializeBuiltins();
    audio_state.Initialize();
    audio_state.InitializePitchWords();
    game_progress.Initialize();
    game_progress.camera_tracking.Clear();
    player_lifecycle.contact_workspace_address = 0x80099eb0;
    // original model center and half extents at 0x800a02c4
    const G3PlayerModelDefaults defaults = {{0, 0, 100, 0}, {335, 325, 250, 0}};
    player_lifecycle.model_defaults = defaults;
    game_progress.camera_timed_workspace_address = 0x800a23f4;
    game_progress.game_root_address = G3LevelBindings::root;
    game_progress.camera_options = 0;
    game_progress.camera_tuning[0] = 4060;
    game_progress.camera_tuning[1] = 8;
    game_progress.camera_tuning[2] = 16;
    game_progress.camera_tuning[3] = 64;
    game_progress.camera_tuning[4] = 10;
    game_progress.camera_tuning[5] = 40;
    game_progress.camera_tuning[6] = 100;
    game_progress.camera_tuning[7] = 64;
    game_progress.camera_tuning[8] = 20;
    game_progress.camera_tuning[9] = 15;
    game_progress.camera_tuning[10] = 13;
    game_progress.camera_tuning[11] = 3950;
    game_progress.camera_tuning[12] = 3174;
    game_progress.camera_tuning[13] = 5;
    game_progress.camera_tuning[14] = 350;
    game_progress.camera_tuning[15] = 32;
    game_progress.camera_tuning[16] = 15;
    game_progress.camera_limits[0] = 4;
    game_progress.camera_limits[1] = 220;
    game_progress.camera_limits[2] = 130;
    game_progress.camera_limits[3] = 60;
    game_progress.camera_limits[4] = 60;
    game_progress.camera_effect_defaults[0] = 0x0;
    game_progress.camera_effect_defaults[1] = 0x1000;
    game_progress.camera_effect_defaults[2] = 0xf0c40000;
    game_progress.camera_effect_defaults[3] = 0xfb50;
    main_state_targets.Initialize();
    game_progress.timer_previous_ticks = 0xffffffff;
    game_progress.next_object_serial = 1;
    game_progress.level_sound_effect.Clear();
    game_progress.level_sound_effect_tail = 0;
    script_suspension.Initialize();
    script_position.Initialize();
    costume_state.Initialize();
    named_resources.Clear();
    archive_queue.Initialize();
    voice_stream.Initialize();
    archive_directory.Initialize();
    debug_menu_state.Initialize();
    game_progress.InitializeFrameDiagnostics();
    G3InitializeCharacterAnimation();
    G3InitializePlayerDeathDelay();
    particle_trails.Initialize();
    code_sequence_recognizer.Initialize();
    controller_vibration.Initialize();
    game_text_state.Clear();
    secondary_game_random.Initialize();
    intro_sequence.Initialize();
    cinematic_sequences.Clear();
    cinematic_sequences.ClearPlayback();
    level_selection.Initialize();
    level_selection.InitializeReplayCycle();
    level_selection.InitializeTransitionAddresses();
    save_session.Initialize();
    save_menu_layout.Initialize();
    collision_state.Initialize();
    collision_state.InitializeBucketIndices();
    collision_state.plane_test_mode = 1;
}
