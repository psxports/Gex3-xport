#ifndef G3_GAME_PROGRESS_H
#define G3_GAME_PROGRESS_H

#include "xport.h"
#include "mempack.h"
#include "object_pool.h"
#include "psx.h"
#include "controller_input.h"
#include "sound_effect.h"
#include "path_cursor.h"
#include "results_scene.h"
#include "hud.h"
#include "frame_buffers.h"
#include "particle_trails.h"

struct G3LevelHeader;

struct G3PlayerModelDefaults
{
    static const uint32 address = 0x800a02c4;
    uint16 center[4];
    uint16 half_extent[4];

    static bool Contains(uint32 word)
    {
        return word - address < sizeof(G3PlayerModelDefaults) && (word & 3) == 0;
    }
};

typedef char G3PlayerModelDefaultsSize[sizeof(G3PlayerModelDefaults) == 16 ? 1 : -1];

struct G3PlayerLifecycle
{
    static const uint32 default_object = 0x800a2800;
    uint32 object_address;
    uint32 contact_workspace_address;
    G3PlayerModelDefaults model_defaults;
    G3ObjectLinks default_links;
    ObjectAnimation animation;

    uint32 LinkObject(uint32 linked_object);
    uint32 ApplyPendingDisplacement();
    void ProcessPendingMovementAndSequence(uint32 guest_stack);
    uint32 SetPendingDisplacement(uint32 vector);
    uint32 LatchEventPayload(uint32 state, uint32 payload, uint32 flag);
    uint32 HandleContact(uint32 object, uint32 game, uint32 result_address, uint32 guest_stack);
    void WriteContactPosition(uint32 object, uint32 output);
    uint32 HandleEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
    uint32 GetPreviousContactNormal(uint8 *output);
    uint32 MoveToLevelStart(uint32 object, const G3LevelHeader &level_header, uint32 game);
    uint32 ResetForLevel(uint32 object, const G3LevelHeader &level_header, uint32 game);
    uint32 InitializeForLevel(uint32 guest_stack);
    uint32 PlaceAtLevelStart(uint32 object);
    uint32 ResetMotion(uint32 object, uint32 state);
    uint32 ResetControls(uint32 state);
    uint32 InitializeModel(uint32 object, uint32 state, uint32 guest_stack);
    uint32 FinishInitialization(uint32 object, uint32 guest_stack);
};

extern G3PlayerLifecycle player_lifecycle;

struct G3MainState
{
    uint32 current;
    uint32 previous;
    uint32 choice;
    uint32 previous_choice;
    uint32 pending;
    uint32 reserved;
    uint32 exit_requested;
    uint32 movie_workspace_address;

    uint32 PlayMovie(uint32 guest_stack);

    void Clear()
    {
        current = previous = choice = previous_choice = pending = reserved = exit_requested = movie_workspace_address = 0;
    }
    uint32 &Word(uint32 index)
    {
        switch (index)
        {
        case 0: return current;
        case 1: return previous;
        case 2: return choice;
        case 3: return previous_choice;
        case 4: return pending;
        case 5: return reserved;
        default: return exit_requested;
        }
    }
    const uint32 &Word(uint32 index) const
    {
        switch (index)
        {
        case 0: return current;
        case 1: return previous;
        case 2: return choice;
        case 3: return previous_choice;
        case 4: return pending;
        case 5: return reserved;
        default: return exit_requested;
        }
    }
};

typedef void (*G3MainStateHandler)(G3MainState *state, uint32 guest_stack);

struct G3MainStateTarget
{
    G3MainStateHandler handler;
    uint32 identity;
    uint32 unresolved;
};

struct G3MainStateTargets
{
    G3MainStateTarget handlers[9];
    void Initialize();
    uint32 Read(uint32 index) const;
    void Set(uint32 index, uint32 target);
    void Invoke(uint32 index, G3MainState *state, uint32 guest_stack) const;
};

extern G3MainStateTargets main_state_targets;

struct G3LeafEffectState
{
    uint32 scale;
    uint32 phase;
    uint16 curve[30];
    uint32 ReadCurveHalf(uint32 byte_offset) const;
};

extern G3LeafEffectState leaf_effect;

struct GameSoundSettings
{
    uint32 master_volume;
    uint32 volume_a;
    uint32 volume_b;
    uint32 volume_c;
    uint8 enabled_a;
    uint8 enabled_b;
    uint8 enabled_c;
    uint8 active;
};

struct G3EnvironmentMapping
{
    uint32 offset_u;
    uint32 offset_v;
    uint32 scale_u;
    uint32 scale_v;
    uint32 palette;
    uint32 page;
    const uint8 *normals;
    uint32 enabled;
};

struct G3PolygonRenderer
{
    uint32 (*callback)(uint32, uint32, uint32, uint32, uint32);
    uint32 unknown_target;
    void SetTarget(uint32 target);
    uint32 Render(uint32 model, uint32 vertices, uint32 packets, uint32 order_table, uint32 guest_stack) const;
};

struct G3PrimitiveRenderer
{
    uint32 (*callback)(const uint8 *, const uint8 *, const uint8 *, const uint8 *, uint32, uint32);
    uint32 unknown_target;
    void SetTarget(uint32 target);
    uint32 Render(const uint8 *model, const uint8 *object, const uint8 *vertices, const uint8 *matrix, uint32 packets, uint32 order_table) const;
};

struct G3CameraSearch
{
    uint32 count;
    uint32 angle;
    uint32 increment;
    uint32 limit;
    uint32 step;
    uint32 desired;
    uint16 offset[3];
    uint16 visible_point[3];
    uint16 padding;
    uint32 Begin(uint32 direction);
    uint32 Advance();
    uint32 SetTarget(const uint8 *origin, const uint8 *target, const uint8 *pivot, uint32 guest_stack);
};

struct G3CameraTrackingInput
{
    uint32 positive_hold;
    uint32 negative_hold;
    uint32 positive_timer;
    uint32 negative_timer;
    uint32 turn_angle;
    uint32 turn_duration;
    uint32 turn_speed;
    uint32 flags;
    uint16 target[3];
    uint32 ApplyRotation(const uint8 *position, const uint8 *pivot, uint8 *output, uint32 guest_stack);
    uint32 CheckOverride(const uint8 *pivot, const uint8 *point, uint32 guest_stack);
};

struct G3CameraFollowPosition
{
    uint16 current[3];
    uint16 previous[3];
    uint16 target[3];
    uint16 previous_target[3];
};

struct G3GameClock
{
    uint32 initialized;
    uint32 high;
    uint32 event;

    uint32 Start();
    void Stop();
    void OnCounter();
    uint32 ElapsedMicroseconds(uint32 timestamp);
    uint32 ElapsedDrawTime(uint32 timestamp);

    void Clear()
    {
        initialized = 0;
        high = 0;
        event = 0;
    }
};

// scripts can redirect these fields independently of the allocations
struct G3LevelBindings
{
    static const uint32 root = 0x800a3db4;
    uint32 object_pool_state;
    uint32 object_records;
    uint32 item_positions;
    uint32 item_states;
    uint32 transition_resource;
    uint32 transition_placement;

    uint32 *ScriptField(uint32 address);
};

struct G3LevelAllocations
{
    uint32 aux_pool;
    uint32 context;
    uint32 records;
    uint32 state;
    uint32 arena;
    uint8 *normal_buffer;

    void Clear()
    {
        aux_pool = 0;
        context = 0;
        records = 0;
        state = 0;
        arena = 0;
        normal_buffer = 0;
    }
};

struct G3RelativeOrbitCameraState
{
    uint32 mode;
    uint32 rotation[2];
    uint16 offset[3];
    uint16 padding;
    void Reset();
    uint32 Initialize(uint32 object, uint32 initial_mode);
    uint32 Update(uint32 object);
    uint32 HandleEvent(uint32 object, uint32 event, uint32 payload);
    void Clear()
    {
        mode = 0;
        rotation[0] = 0;
        rotation[1] = 0;
        for (uint32 index = 0; index < 3; ++index)
            offset[index] = 0;
        padding = 0;
    }
};

struct G3PauseSnapshot
{
    uint32 player_flags;
    uint32 player_mode;
    uint32 control_74;
    uint32 control_70;
    uint32 axis_x;
    uint32 axis_y;
    uint32 render_frames;
    void Clear()
    {
        player_flags = 0;
        player_mode = 0;
        control_74 = 0;
        control_70 = 0;
        axis_x = 0;
        axis_y = 0;
        render_frames = 0;
    }
};

struct G3OrbitCameraState
{
    uint32 HandleEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack);
    void Reset();
    uint32 Initialize(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack);
    uint32 BuildPose(uint32 object, uint32 game, uint8 *argument2, uint32 argument3);
    uint32 ApplyPose(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack);
    uint32 AdjustYaw(uint32 object, uint32 game, uint32 argument2, uint32 argument3, uint32 guest_stack);
    uint32 Configure(uint32 camera, uint32 command, uint32 guest_stack);
    uint16 distance;
    uint16 tilt;
    uint16 target_tilt;
    uint16 yaw;
    uint16 target_distance;
    uint16 lower[3];
    uint16 upper[3];
    void Clear()
    {
        distance = tilt = target_tilt = yaw = target_distance = 0;
        for (uint32 i = 0; i < 3; ++i) lower[i] = upper[i] = 0;
    }
    void SetBoundsWord(uint32 index, uint32 value)
    {
        uint32 high = value >> 16;
        if (index == 0) { lower[1] = (uint16)high; lower[0] = (uint16)value; }
        else if (index == 1) { upper[0] = (uint16)high; lower[2] = (uint16)value; }
        else { upper[2] = (uint16)high; upper[1] = (uint16)value; }
    }
};

struct G3CameraBlendState
{
    uint32 HandleEvent(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack);
    void Reset(void);
    uint32 Initialize(uint32 object, uint32 mode);
    uint32 Update(uint32 object, uint32 game, uint32 guest_stack);
    uint32 Finish(uint32 object, uint32 guest_stack);
    uint32 ForwardInput(uint32 object, uint32 payload, uint32 guest_stack);
    uint32 Blend(const uint8 *position, const uint8 *rotation, const uint8 *previous_position, const uint8 *previous_rotation, uint8 *output_position, uint8 *output_rotation, uint32 gated, uint8 *completed);
    uint32 SetGate(uint32 transition);
    uint32 previous_mode;
    uint32 mode;
    uint16 rate;
    uint32 progress;
    uint32 active;
    uint32 gate;
    uint16 previous_position[3];
    uint16 previous_rotation[4];
    uint32 duration;

    void Clear()
    {
        previous_mode = mode = rate = progress = active = gate = duration = 0;
        for (uint32 i = 0; i < 3; ++i) previous_position[i] = 0;
        for (uint32 i = 0; i < 4; ++i) previous_rotation[i] = 0;
    }
};

struct SegmentRotation
{
    uint16 x, y, z;
    uint16 selector;
};

struct PlayerLookRotations
{
    enum { count = 10 };
    static const uint32 object_reference = 0x80096aa0;
    SegmentRotation commands[count];

    void Clear()
    {
        const SegmentRotation empty = {0, 0, 0, 0};
        for (uint32 index = 0; index < count; ++index)
        {
            commands[index] = empty;
        }
    }
};

struct G3LookCamera
{
    uint16 position[3];
    uint16 angles[4];
    uint16 velocity[3];
    uint16 acceleration[2];
    uint16 relative[3];
    uint16 target_pitch;
    uint16 target_yaw;
    uint32 speed;
    bool positioned;
    bool aligned;
    bool initial_alignment;

    void Clear()
    {
        *this = G3LookCamera();
    }

    bool Turning() const
    {
        return velocity[0] != 0 || velocity[1] != 0 || velocity[2] != 0;
    }
};

struct G3DeathCamera
{
    uint16 offset[3];
    uint32 target;

    void Clear()
    {
        *this = G3DeathCamera();
    }
};

struct G3CameraTracking
{
    uint16 position[3];
    uint32 object_address;
    uint32 moved;
    uint16 previous_position[3];

    void Clear()
    {
        object_address = 0;
        moved = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = previous_position[axis] = 0;
        }
    }

    void CopyObjectPosition(uint32 object, uint32 height);
};

class GameProgress
{
public:
    uint32 UpdateCameraMatrices(uint32 game, uint32 guest_stack);
    uint32 UpdateTrackedCameraPosition(uint32 reset, uint32 guest_stack);
    uint32 ApplyCameraPose(uint32 object, const uint8 *packed);
    uint32 next_object_serial;
    uint32 property_lookup_exhausted;
    SVECTOR default_puff_size;
    G3ResultsSceneState results_scene;
    HudState hud;
    GameSoundSettings sound;
    G3SoundEffectState level_sound_effect;
    uint16 level_sound_effect_tail;
    uint8 level_archive_base[80];
    uint8 level_drm[80];
    uint8 level_vrm[80];
    uint8 level_bin[80];
    uint8 level_dat[80];
    uint32 visibility_camera_address;
    uint32 visibility_context_address;
    uint32 draw_start_time;
    uint32 draw_elapsed_time;
    uint32 frame_elapsed_time;
    uint32 display_wait_time;
    uint32 frame_start_time;
    G3EnvironmentMapping environment_mapping;
    G3PolygonRenderer polygon_renderer;
    G3PrimitiveRenderer primitive_renderer;
    uint32 (*terrain_renderer)(uint32, uint32, uint32, uint32, uint32);
    uint32 (*scene_renderer)(uint32, uint32, uint32, uint32);
    uint32 terrain_unknown_target;
    uint32 scene_unknown_target;
    uint32 (*line_plane_callback)(uint8 *, const uint8 *, const uint8 *, const uint8 *, uint32, uint32);
    uint32 (*nearest_point_callback)(uint8 *, const uint8 *, const uint8 *, const uint8 *);
    uint32 line_plane_unknown_target;
    uint32 nearest_point_unknown_target;
    uint32 render_stage;
    G3GameClock clock;
    G3MemPack mempack;
    G3LevelAllocations level_allocations;
    G3LevelBindings level_bindings;
    FrameBuffers frame_buffers;
    uint32 effect_pool_address;
    uint32 renderer_lighting_enabled;
    uint32 ordering_bucket_count;
    uint32 depth_bucket_shift;
    uint32 camera_bucket_depth;
    uint32 near_bucket_depth;
    uint32 palette_mode;
    uint32 reverse_winding;
    uint32 clip_background;
    uint32 projection_light_parameter;
    uint32 visual_effect_update_stage;
    uint32 stream_animation_stage;
    uint32 frame_subsystem_stage;
    uint32 scene_render_disabled;
    uint32 rendered_object_count;
    uint32 render_setup_value;
    uint32 texture_animation_stage;
    uint32 scene_prepare_stage;
    uint32 scene_render_stage;
    uint32 background_render_stage;
    uint32 object_render_stage;
    uint32 level_effect_stage;
    uint32 overlay_render_stage;
    uint32 frame_service_stage;
    uint32 frame_service_count;
    uint32 frame_snapshots[21];
    uint32 object_update_stage;
    uint32 screen_effect_stage;
    uint32 ordering_table_stage;
    uint32 frame_clock_stage;
    uint32 object_pool_stage;
    uint32 terrain_render_stage;
    uint32 level_camera_stage;
    uint32 frame_update_stage;
    uint32 camera_stage;
    uint32 player_stage;
    uint32 display_buffer;
    uint32 render_buffer;
    uint32 render_frames;
    uint32 display_fields;
    uint32 elapsed_fields;
    uint32 seen_sequences;
    uint32 named_flags[4];
    uint32 fifty_reward_claimed;
    uint32 game_flags;
    uint32 main_flags;
    uint8 transition_effect_color[4];
    uint16 transition_effect_counter;
    uint16 transition_effect_duration;
    uint16 transition_effect_mode;
    uint16 frame_auxiliary;
    uint32 system_flags;
    uint32 script_flags;
    uint32 level_scale;
    uint16 movement_step;
    uint8 level_tint[4];
    uint32 script_level_values[6];
    uint32 level_category_counts[3];
    uint32 level_entry_state;
    G3CameraBlendState camera_blend;
    G3CameraTracking camera_tracking;
    G3LookCamera look_camera;
    PlayerLookRotations look_rotations;
    static const uint32 camera_object_address = 0x800a064c;
    G3DeathCamera death_camera;
    uint16 camera_position[4];
    void ClearCameraPosition();
    uint16 camera_vectors[3][4];
    void ClearCameraVectors();
    void CopyCameraVector(uint16 *destination) const;
    void CopyCameraVectorWithPadding(uint16 *destination) const;
    uint32 SetCameraVector(uint32 position);
    uint16 camera_matrix_scale;
    uint16 camera_matrix_parameter;
    uint16 camera_matrix_vectors[2][4];
    uint16 camera_matrix_setting;
    uint16 camera_matrix_factor;
    void ClearCameraMatrixParameters();
    uint32 UpdateCameraMatrixScale(uint32 angle, uint32 guest_stack);
    uint32 camera_parameters[12];
    void ClearCameraParameters();
    uint32 camera_distance_presets[9];
    uint32 camera_pitch_presets[9];
    void ClearCameraPresets();
    G3RelativeOrbitCameraState camera_orbit;
    CameraPathSample camera_path_results[3];
    PathCursor camera_path_cursor;
    SVECTOR nearest_path_point;
    uint8 path_distance_result[8];
    uint32 camera_primary_matrix_address;
    uint32 camera_active_matrix_address;
    uint32 ApplyCameraTarget(uint32 object, uint32 flags, uint32 guest_stack);
    void SetCameraTargetResource(uint32 source);
    uint32 camera_target_resource;
    uint32 camera_path_reference;
    uint32 camera_secondary_reference;
    uint32 camera_path_resource;
    uint16 camera_path_radius;
    uint32 AdvanceCameraTransition();
    uint32 ConfigureCameraTransition(uint32 camera, uint32 command, uint32 guest_stack);
    uint32 HandleCameraTransitionEvent(uint32 object, uint32 event, uint32 payload, uint32 guest_stack);
    void ResetCameraTransition();
    uint32 ApplyCameraTransition(uint32 object, uint32 guest_stack);
    uint32 HasCameraTransition();
    uint32 UpdateCameraTransitionPose(uint8 *state, const uint8 *position);
    uint32 HasSavedPosition() const;
    uint32 ClearSavedPosition();
    uint32 InitializeLevelCamera(uint32 object, const G3LevelHeader &level, uint32 guest_stack);
    uint32 InitializeCameraTransition();
    uint32 ComputeCameraPosition(uint8 *output, const uint8 *position);
    uint32 ComputeCameraRotation(uint8 *output, const uint8 *state, const uint8 *position);
    uint32 UpdateCameraPoseDirection(uint8 *state, uint8 *rotation, const uint8 *position);
    uint32 camera_distance_target;
    uint32 camera_view_mode;
    uint32 camera_matrix_active;
    uint16 camera_gate;
    void GetCameraScale(uint16 *scale) const;
    void SetCameraScale(const uint16 *scale);
    uint16 camera_coefficients[4];
    uint16 camera_coefficient_padding;
    void ClearCameraCoefficients();
    uint32 camera_shake_frames;
    uint32 camera_shake_amplitude;
    sint16 camera_shake_offsets[16][3];
    uint32 camera_cycle_hold;
    void ClearCameraShakeAndCycle();
    uint16 camera_clip_bounds[6];
    void ClearCameraClipBounds();
    void SetCameraClipWord(uint32 index, uint32 value);
    uint16 camera_base_distance;
    uint16 camera_base_pitch;
    uint32 camera_bypass;
    uint32 camera_effect_timer;
    void ClearCameraBaseParameters();
    uint32 camera_recovery_timer;
    uint32 camera_input_positive;
    uint32 camera_input_negative;
    uint32 camera_input_override;
    uint32 camera_input_timeout;
    void ClearCameraInputTimers();
    uint32 camera_idle_counter;
    uint32 camera_history[4];
    uint32 camera_history_count;
    uint32 camera_control_flags;
    void ClearCameraHistory();
    uint32 camera_current_state;
    uint32 camera_state_parameter;
    uint32 camera_hold_frames;
    uint32 camera_zoom_index;
    uint32 camera_transition_mode;
    uint32 camera_flags;
    G3CameraSearch camera_search;
    G3CameraTrackingInput camera_tracking_input;
    uint16 camera_previous_position[3];
    uint16 camera_target_offset[4];
    uint32 camera_target_moving;
    G3CameraFollowPosition camera_follow_position;
    uint32 camera_smoothing_target[3];
    uint32 camera_smoothing_position[3];
    uint32 camera_smoothing_velocity[3];
    uint16 camera_trace_direction;
    uint16 camera_trace_turn;
    uint16 camera_trace_delta[3];
    uint32 camera_motion_flags;
    uint32 camera_override_active;
    uint16 camera_override_position[3];
    void ClearCameraOverride();
    uint32 ActivateCameraOverride(uint32 source);
    uint32 CancelCameraSearch();
    uint32 CameraTransitionActive();
    void SetCameraOverridePosition(uint32 source);
    void CopyCameraOverridePosition(uint32 destination) const;
    G3PauseSnapshot pause_snapshot;
    uint32 pause_menu_ready;
    uint32 camera_tracking_preference;
    G3OrbitCameraState orbit_camera;
    uint32 game_root_address;
    uint32 camera_options;
    uint32 camera_tuning[17];
    uint32 camera_limits[5];
    uint32 camera_effect_defaults[4];
    uint32 camera_timed_workspace_address;
    uint32 camera_timed_mode;
    uint32 camera_timed_flag_active;
    uint32 camera_tracking_mode;
    uint32 camera_heading_override;
    uint32 camera_saved_tracking_mode;
    uint32 camera_horizontal_lock;
    uint32 camera_vertical_lock;
    uint32 camera_turn_scale;
    void ClearCameraOptions();
    uint16 camera_vertical_speed;
    uint32 camera_previous_movement;
    uint32 camera_height_offset;
    uint32 camera_previous_z;
    uint32 camera_movement_timer;
    uint32 camera_input_hold_timer;
    uint32 camera_tracking_timer;
    uint16 camera_tracking_delay;
    uint16 camera_ceiling;
    uint16 camera_ceiling_target;
    uint16 camera_radius_limit;
    uint32 camera_motion_radius;
    uint32 camera_motion_radius_previous;
    uint16 camera_motion_height;
    uint16 camera_motion_heading;
    uint16 camera_motion_target_heading;
    uint16 camera_motion_distance;
    uint32 camera_motion_speed;
    uint32 camera_motion_tilt;
    void ClearCameraMotion();
    uint32 UpdateCameraHeightOffset(uint32 object, const uint8 *state);
    uint16 camera_target_yaw;
    uint16 camera_target_pitch;
    uint16 camera_current_yaw;
    uint16 camera_current_pitch;
    uint32 camera_current_distance;
    uint16 camera_radius_max;
    uint16 camera_radius_min;
    uint16 camera_height_max;
    uint16 camera_height_min;
    uint16 camera_origin_x;
    uint16 camera_origin_y;
    uint16 camera_origin_z;
    uint16 camera_endpoint_x;
    uint16 camera_endpoint_y;
    uint16 camera_endpoint_z;
    uint16 camera_reverse;
    SVECTOR projection_vectors[5];
    void ClearProjectionVectors();
    void WriteCameraParameter(uint32 index, uint32 value);
    GamePadSnapshot pad_snapshot[2];
    GameReplayInput replay_input;
    uint32 PollControllers(uint32 guest_stack);
    void UpdateControllers(uint32 game, uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack);
    GameControllerRecord raw_controls[2];
    GameControllerRecord scripted_controls[2];
    uint16 controller_previous_raw_buttons[2];
    uint32 controller_previous_buttons[2];
    uint8 controller_type[2];
    uint32 controller_missing_count;
    uint32 controller_auxiliary;
    uint8 replay_active;
    uint8 replay_pending;
    uint8 replay_auxiliary;
    uint8 level_start_flag;
    uint32 timer_display_row;
    uint32 timer_previous_ticks;
    uint32 DisplayTimer(uint32 minutes, uint32 seconds, uint32 ticks, uint32 guest_stack);
    uint32 level_event_count;
    uint32 transition_count;
    uint32 checkpoint_variant;
    G3MainState main_state;
    uint32 transition_remaining;
    uint32 transition_duration;
    uint8 transition_tint[3];
    uint8 transition_fade[4];
    uint32 item_count_a;
    uint32 item_count_b;
    uint32 item_count_c;
    uint32 level_completion_flags;
    uint32 level_item_count;
    uint32 lives;
    uint16 health_current;
    uint16 health_maximum;
    uint16 current_level;
    uint16 previous_level;
    uint16 sequence_level_a;
    uint16 sequence_level_b;
    uint16 saved_position[4];
    uint16 target_position[4];
    uint16 session_mode;
    uint16 transition_pending;
    uint16 play_mode;
    uint16 control_layout;
    uint16 game_mode;
    uint16 level_item_masks[56];
    uint8 level_marks[28];

    void Initialize();
    void ClearScriptedControls();
    void ClearRawControls();
    void UpdateVisibleStreams(uint32 game, uint32 guest_stack);
    void RenderFrame(uint32 game, uint32 guest_stack);
    void InitializeRenderCallbacks();
    void SetTerrainRenderer(uint32 target);
    void SetSceneRenderer(uint32 target);
    uint32 RenderTerrain(uint32 context, uint32 level, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack);
    void RenderScene(uint32 scene, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack);
    void SetLinePlaneTarget(uint32 target);
    void SetNearestPointTarget(uint32 target);
    uint32 IntersectLinePlane(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *normal, uint32 plane, uint32 guest_stack);
    uint32 FindNearestPoint(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *point, uint32 guest_stack);
    void PresentFrame(uint32 game, uint32 guest_stack);
    uint32 UpdateFrame(uint32 game, uint32 guest_stack);
    uint32 SelectTransitionSequence(G3MainState *state, uint32 game);
    uint32 OnDrawComplete();
    void UpdateFrameClock(uint32 game, uint32 guest_stack);
    void PrepareOrderingTable();
    void UpdateFrameVisualEffects(uint32 game, uint32 guest_stack);
    void UpdateFrameObjectPool(uint32 game, uint32 guest_stack);
    void UpdateFrameObjects(uint32 game, uint32 guest_stack);
    void UpdateFrameResources(uint32 game, uint32 guest_stack);
    void UpdateFrameSubsystem(uint32 game, uint32 guest_stack);
    void AnimateFrameTextures(uint32 game);
    void PrepareFrameScene(uint32 game, uint32 guest_stack);
    void InitializeFrameDiagnostics();
    uint32 QueueFrameOverlay(uint32 game, uint32 guest_stack);
    uint32 DrawFrameDiagnostics(uint32 game, uint32 guest_stack);
    void RenderFrameService(uint32 game, uint32 guest_stack);
    uint32 LinkBackgroundPacket(uint32 game);
    uint32 StartScriptTransition(uint32 command);
    uint32 SetScriptTransitionColor(uint32 command);
    uint32 SetScriptLevelTint(uint32 command);
    void DrawTransition(uint32 game, uint32 order_table);
    void RenderFrameTransition(uint32 game);
    void RenderFrameScene(uint32 game, uint32 guest_stack);
    void RenderFrameObjects(uint32 game, uint32 guest_stack);
    void PrepareFrameLevel(uint32 game, uint32 guest_stack);
    void RenderFrameTerrain(uint32 game, uint32 guest_stack);
    void RenderFrameLevelEffects(uint32 game, uint32 guest_stack);
    void RenderFrameOverlay(uint32 game, uint32 guest_stack);
    void RenderFrameScreenEffect(uint32 game);
    void WaitDrawCompletion();
    void WaitDisplay();
    void SubmitFrame(uint32 game);
    uint32 OnVBlank();
    uint32 *ScriptFrameField(uint32 offset);
    void WriteScriptLevelWord(uint32 game, uint32 index, uint32 value);
    uint8 ReadLevelMark(uint32 game, uint32 index) const;
    void WriteLevelMark(uint32 game, uint32 index, uint32 value);
    uint32 ReadLevelMarkWord(uint32 index) const;
    void WriteLevelMarkWord(uint32 index, uint32 value);
    void ResetLevelMarks();
    uint32 SetNamedFlag(uint32 game, const uint8 *name, uint32 enabled);
    uint32 ReadNamedFlag(uint32 game, const uint8 *name, uint32 *value_pointer, uint32 *matched_index);
    uint16 ReadLevelItemMask(uint32 game, uint32 region, uint32 index) const;
    void WriteLevelItemMask(uint32 game, uint32 region, uint32 index, uint32 value);
    uint32 ReadLevelItemWord(uint32 region, uint32 index) const;
    void WriteLevelItemWord(uint32 region, uint32 index, uint32 value);
    void ResetLevelItemMasks();
};

extern GameProgress game_progress;

#endif
