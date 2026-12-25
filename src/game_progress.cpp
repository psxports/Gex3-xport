#include "level_code_registry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_progress.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "psx.h"

#include "named_flag_keys.inc"

G3LeafEffectState leaf_effect = { 2, 0, { 0, 200, 100, 300, 200, 400, 300, 500, 400, 600, 500, 700, 600, 800, 700, 4400, 3800, 4300, 3900, 4200, 4000, 4150, 4050, 4096, 4096, 4096, 4096, 4096, 4096, 4096 } };

uint32 G3LeafEffectState::ReadCurveHalf(uint32 byte_offset) const
{
    uint32 address = 0x8009da4c + byte_offset;
    if (address >= 0x8009da44 && address < 0x8009da4c)
    {
        uint32 value = address < 0x8009da48 ? scale : phase;
        return (value >> ((address & 2) * 8)) & 0xffff;
    }
    if (address >= 0x8009da4c && address < 0x8009da88)
        return curve[(address - 0x8009da4c) >> 1];
    uint32 aligned = address & 0xfffffffcu;
    if (game_progress.level_bindings.ScriptField(aligned) != 0 || G3PlayerModelDefaults::Contains(aligned) ||
            collectibles.HasScriptWord(aligned) || object_pool.ScriptField(aligned) != 0 || LevelCodeRegistry::IsBuiltinWord(aligned) || G3AudioState::IsAudioWord(aligned) || aligned == 0x800a3d8c || game_progress.frame_buffers.IsEnvironmentWord(aligned) ||
        (aligned >= 0x80097714 && aligned <= 0x80097754 && ((aligned - 0x80097714) & 7) == 0) ||
        (aligned >= 0x800aa7b0 && aligned < 0x800aa7cc) ||
        (aligned >= 0x8009d670 && aligned < 0x8009d684) || (aligned >= 0x8009d68c && aligned < 0x8009d698) ||
        aligned == 0x8009d668 || aligned == 0x8009d66c || aligned == 0x8009d684 || aligned == 0x8009d688 ||
        aligned == 0x800a0284 ||
        aligned == 0x8009ebd8 ||
        aligned == 0x8009ea44 ||
        aligned == 0x80097048 ||
        (aligned >= 0x800991f4 && aligned < 0x800994a0) ||
        aligned == 0x8009efa0 ||
        (aligned >= 0x8009ee14 && aligned < 0x8009ef94) ||
        (aligned >= 0x8009edf4 && aligned < 0x8009ee04) ||
        (aligned >= 0x8009ede0 && aligned < 0x8009edf4) ||
        aligned == 0x800a0340 ||
        (aligned >= 0x800a0344 && aligned < 0x800a034c) ||
        (aligned >= 0x8009ec50 && aligned < 0x8009ec94) ||
        aligned == 0x80098ff0 ||
        (aligned >= 0x8009d344 && aligned < 0x8009d358) ||
        (aligned >= 0x8009d3b8 && aligned < 0x8009d614) ||
        aligned == 0x8009d628 || aligned == 0x8009d62c || aligned == 0x8009d6a4 ||
        (aligned >= 0x8009d6b4 && aligned < 0x8009d6c4) ||
        aligned == 0x8009d824 || aligned == 0x8009d828 || aligned == 0x8009d82c ||
        aligned == 0x8009d844 || aligned == 0x8009d848 || aligned == 0x800a04a8 ||
        (aligned >= 0x800a2a6c && aligned < 0x800a2a8c) ||
        (aligned >= 0x800a019c && aligned < 0x800a01d0) ||
        (aligned >= 0x800a01f4 && aligned < 0x800a0210) ||
        (aligned >= 0x800a029c && aligned < 0x800a02a4))
    {
        uint32 value = script_suspension.ReadVariable((aligned - 0x800a0760) >> 2);
        return (value >> ((address & 2) * 8)) & 0xffff;
    }
    return r_u16(address);
}

GameProgress game_progress;















void GameProgress::ClearProjectionVectors()
{
    for (uint32 index = 0; index < 5; ++index)
    {
        projection_vectors[index].vx = 0;
        projection_vectors[index].vy = 0;
        projection_vectors[index].vz = 0;
        projection_vectors[index].pad = 0;
    }
}























void GameProgress::Initialize()
{
    orbit_camera.Clear();
    camera_blend.Clear();
    camera_timed_mode = 0;
    camera_timed_flag_active = 0;
    pause_snapshot.Clear();
    pause_menu_ready = 0;
    camera_tracking_preference = 0;
    visibility_camera_address = 0;
    visibility_context_address = 0;
    sound.master_volume = 0;
    sound.volume_a = 0;
    sound.volume_b = 0;
    sound.volume_c = 0;
    sound.enabled_a = 0;
    sound.enabled_b = 0;
    sound.enabled_c = 0;
    sound.active = 0;
    for (uint32 index = 0; index < sizeof(level_archive_base); ++index)
    {
        level_archive_base[index] = 0;
        level_drm[index] = 0;
        level_vrm[index] = 0;
        level_bin[index] = 0;
        level_dat[index] = 0;
    }
    draw_start_time = 0;
    draw_elapsed_time = 0;
    frame_elapsed_time = 0;
    display_wait_time = 0;
    frame_start_time = 0;
    render_stage = 0;
    clock.event = 0;
    mempack.Clear();
    level_code_registry.ReleaseRecords();
    audio_state.sound_bank.Clear();
    level_resources.Clear();
    object_pool.Clear();
    collectibles.Clear();
    level_allocations.Clear();
    const G3LevelBindings empty_bindings = {0, 0, 0, 0, 0, 0};
    level_bindings = empty_bindings;
    frame_buffers.Clear();
    effect_pool_address = 0;
    property_lookup_exhausted = 0;
    default_puff_size.vx = 0x3000;
    default_puff_size.vy = 0x3000;
    default_puff_size.vz = 0x3000;
    default_puff_size.pad = 0;
    results_scene.Initialize();
    hud.Clear();
    camera_orbit.Clear();
    look_camera.Clear();
    death_camera.Clear();
    camera_path_cursor.Clear();
    nearest_path_point.vx = 0;
    nearest_path_point.vy = 0;
    nearest_path_point.vz = 0;
    nearest_path_point.pad = 0;
    for (uint32 index = 0; index < 8; ++index)
        path_distance_result[index] = 0;
    camera_path_resource = 0;
    camera_path_radius = 0;
    const CameraPathSample empty_sample = {0, {0, 0, 0, 0}, 0};
    for (uint32 record = 0; record < 3; ++record)
    {
        camera_path_results[record] = empty_sample;
    }
    ordering_bucket_count = 0;
    depth_bucket_shift = 0;
    camera_bucket_depth = 0;
    near_bucket_depth = 0;
    palette_mode = 0;
    reverse_winding = 0;
    clip_background = 0;
    projection_light_parameter = 0;
    visual_effect_update_stage = 0;
    stream_animation_stage = 0;
    frame_subsystem_stage = 0;
    scene_render_disabled = 0;
    rendered_object_count = 0;
    render_setup_value = 0;
    environment_mapping.enabled = 0;
    polygon_renderer.SetTarget(0);
    primitive_renderer.SetTarget(0);
    terrain_renderer = 0;
    scene_renderer = 0;
    terrain_unknown_target = 0;
    scene_unknown_target = 0;
    line_plane_callback = 0;
    nearest_point_callback = 0;
    line_plane_unknown_target = 0;
    nearest_point_unknown_target = 0;
    texture_animation_stage = 0;
    scene_prepare_stage = 0;
    scene_render_stage = 0;
    background_render_stage = 0;
    object_render_stage = 0;
    level_effect_stage = 0;
    overlay_render_stage = 0;
    frame_service_stage = 0;
    frame_service_count = 0;
    object_update_stage = 0;
    screen_effect_stage = 0;
    ordering_table_stage = 0;
    frame_clock_stage = 0;
    object_pool_stage = 0;
    terrain_render_stage = 0;
    level_camera_stage = 0;
    frame_update_stage = 0;
    camera_stage = 0;
    player_stage = 0;
    display_buffer = 0;
    render_buffer = 0;
    render_frames = 0;
    display_fields = 0;
    elapsed_fields = 0;
    seen_sequences = 0;
    fifty_reward_claimed = 0;
    game_flags = 0;
    main_flags = 0;
    for (uint32 component = 0; component < 4; ++component)
        transition_effect_color[component] = 0;
    transition_effect_counter = 0;
    transition_effect_duration = 0;
    transition_effect_mode = 0;
    frame_auxiliary = 0;
    system_flags = 0;
    script_flags = 0;
    level_scale = 0;
    movement_step = 0;
    for (uint32 component = 0; component < 4; ++component)
        level_tint[component] = 0;
    level_entry_state = 0;
    for (uint32 index = 0; index < 16; ++index)
        for (uint32 component = 0; component < 3; ++component)
            camera_shake_offsets[index][component] = 0;
    ClearCameraMotion();
    for (uint32 axis = 0; axis < 3; ++axis)
        camera_search.visible_point[axis] = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_smoothing_target[axis] = 0;
        camera_smoothing_position[axis] = 0;
        camera_smoothing_velocity[axis] = 0;
    }
    ClearCameraOptions();
    ClearCameraOverride();
    camera_target_yaw = 0;
    camera_target_pitch = 0;
    camera_current_yaw = 0;
    camera_current_pitch = 0;
    camera_current_distance = 0;
    camera_radius_max = 0;
    camera_radius_min = 0;
    camera_height_max = 0;
    camera_height_min = 0;
    camera_origin_x = 0;
    camera_origin_y = 0;
    camera_origin_z = 0;
    camera_endpoint_x = 0;
    camera_endpoint_y = 0;
    camera_endpoint_z = 0;
    camera_reverse = 0;
    pad_snapshot[0].Clear();
    pad_snapshot[1].Clear();
    controller_type[0] = 0;
    controller_type[1] = 0;
    controller_missing_count = 0;
    controller_auxiliary = 0;
    ClearRawControls();
    ClearScriptedControls();
    controller_previous_buttons[0] = 0;
    controller_previous_buttons[1] = 0;
    replay_active = 0;
    replay_pending = 0;
    replay_auxiliary = 0;
    level_start_flag = 0;
    timer_display_row = 0;
    level_event_count = 0;
    transition_count = 0;
    checkpoint_variant = 0;
    main_state.Clear();
    transition_remaining = 0;
    transition_duration = 0;
    for (uint32 component = 0; component < 3; ++component)
        transition_tint[component] = 0;
    for (uint32 component = 0; component < 4; ++component)
        transition_fade[component] = 0;
    for (uint32 index = 0; index < 6; ++index)
        script_level_values[index] = 0;
    for (uint32 category = 0; category < 3; ++category)
        level_category_counts[category] = 0;
    item_count_a = 0;
    item_count_b = 0;
    item_count_c = 0;
    level_completion_flags = 0;
    level_item_count = 0;
    lives = 0;
    health_current = 0;
    health_maximum = 0;
    current_level = 0;
    previous_level = 0;
    sequence_level_a = 0;
    sequence_level_b = 0;
    session_mode = 0;
    transition_pending = 0;
    play_mode = 0;
    control_layout = 0;
    game_mode = 0;
    for (uint32 component = 0; component < 4; ++component)
    {
        saved_position[component] = 0;
        target_position[component] = 0;
    }
    ResetLevelItemMasks();
    ResetLevelMarks();
    for (uint32 index = 0; index < 4; ++index)
        named_flags[index] = 0;
    controller_previous_raw_buttons[0] = 0;
    controller_previous_raw_buttons[1] = 0;
    replay_input.Initialize();
    camera_transition_mode = 0;
    camera_flags = 0;
    camera_hold_frames = 0;
    camera_zoom_index = 0;
    camera_current_state = 0;
    camera_state_parameter = 0;
    ClearCameraShakeAndCycle();
    camera_view_mode = 0;
    camera_matrix_active = 0;
    ClearCameraPresets();
    ClearCameraParameters();
    ClearCameraPosition();
    ClearCameraVectors();
    ClearCameraMatrixParameters();
    camera_distance_target = 0;
    camera_path_reference = 0;
    camera_target_resource = 0;
    camera_primary_matrix_address = 0;
    camera_active_matrix_address = 0;
    camera_secondary_reference = 0;
    ClearProjectionVectors();
    ClearCameraHistory();
    ClearCameraInputTimers();
    ClearCameraBaseParameters();
    ClearCameraClipBounds();
    ClearCameraCoefficients();
    clock.Clear();
    renderer_lighting_enabled = 0;
}

uint32 *G3LevelBindings::ScriptField(uint32 address)
{
    switch (address - root)
    {
    case 0x5c: return &object_pool_state;
    case 0x60: return &object_records;
    case 0x68ac: return &item_positions;
    case 0x68b0: return &item_states;
    case 0x68b8: return &transition_resource;
    case 0x68bc: return &transition_placement;
    default: return 0;
    }
}

uint32 *GameProgress::ScriptFrameField(uint32 offset)
{
    if (offset >= 0x68cc && offset < 0x68e4 && (offset & 3) == 0)
        return &script_level_values[(offset - 0x68cc) >> 2];
    switch (offset)
    {
    case 0x0: return &reverse_winding;
    case 0x4: return &clip_background;
    case 0x14: return &palette_mode;
    case 0x18: return &projection_light_parameter;
    case 0x28: return &ordering_bucket_count;
    case 0x2c: return &depth_bucket_shift;
    case 0x30: return &camera_bucket_depth;
    case 0x34: return &near_bucket_depth;
    case 0x38: return &frame_buffers.active_order_table;
    case 0x3c: return &frame_buffers.ordering_tables;
    case 0x54: return &display_buffer;
    case 0x58: return &render_buffer;
    case 0x64: return &frame_buffers.vertices;
    case 0x68: return &frame_buffers.active_packets;
    case 0x6c: return &frame_buffers.packet_capacity_words;
    case 0x13c: return &frame_buffers.pending_display_environment;
    case 0x140: return &frame_buffers.draw_time_destination;
    case 0x144: return &draw_start_time;
    case 0x148: return &frame_buffers.display_environments;
    case 0x14c: return &render_frames;
    case 0x150: return &display_fields;
    case 0x154: return &elapsed_fields;
    case 0x6558: return &frame_buffers.matrix_cursor;
    case 0x655c: return &frame_buffers.matrix_limit;
    case 0x6560: return &render_stage;
    case 0x6564: return &frame_clock_stage;
    case 0x6568: return &object_pool_stage;
    case 0x656c: return &terrain_render_stage;
    case 0x6570: return &draw_elapsed_time;
    case 0x6574: return &level_camera_stage;
    case 0x6578: return &frame_elapsed_time;
    case 0x657c: return &display_wait_time;
    case 0x6580: return &frame_update_stage;
    case 0x6584: return &camera_stage;
    case 0x6588: return &player_stage;
    case 0x6590: return &frame_start_time;
    case 0x6594: return &visual_effect_update_stage;
    case 0x6598: return &stream_animation_stage;
    case 0x659c: return &frame_subsystem_stage;
    case 0x65a0: return &texture_animation_stage;
    case 0x65a4: return &scene_prepare_stage;
    case 0x65a8: return &scene_render_stage;
    case 0x65ac: return &background_render_stage;
    case 0x65b0: return &object_render_stage;
    case 0x65b4: return &level_effect_stage;
    case 0x65b8: return &overlay_render_stage;
    case 0x65bc: return &frame_service_stage;
    case 0x65c0: return &frame_service_count;
    case 0x65c4: return &object_update_stage;
    case 0x65c8: return &screen_effect_stage;
    case 0x65cc: return &ordering_table_stage;
    case 0x65d0: return &rendered_object_count;
    case 0x65d4: return &render_setup_value;
    case 0x68e4: return &level_category_counts[0];
    case 0x68e8: return &level_category_counts[1];
    case 0x68ec: return &level_category_counts[2];
    case 0x68f0: return &level_entry_state;
    case 0x68f4: return &frame_buffers.used_packet_bytes;
    default: return 0;
    }
}

void GameProgress::WriteScriptLevelWord(uint32 game, uint32 index, uint32 value)
{
    uint32 offset = 0x68cc + (index << 2);
    uint32 *frame_field = level_bindings.ScriptField(game + offset);
    if (frame_field == 0)
        frame_field = ScriptFrameField(offset);
    if (frame_field != 0)
        *frame_field = value;
    else if (offset >= 0x98 && offset < 0xc0)
    {
        uint32 slot = (offset - 0x98) / 20;
        uint32 field = ((offset - 0x98) % 20) / 4;
        GameControllerRecord &record = raw_controls[slot];
        if (field == 0) record.held = value;
        else if (field == 1) record.pressed = value;
        else if (field == 2) record.released = value;
        else if (field == 3) record.axis_x = value;
        else record.axis_y = value;
    }
    else if (offset >= 0xc0 && offset < 0xe8)
    {
        uint32 slot = (offset - 0xc0) / 20;
        uint32 field = ((offset - 0xc0) % 20) / 4;
        GameControllerRecord &record = scripted_controls[slot];
        if (field == 0) record.held = value;
        else if (field == 1) record.pressed = value;
        else if (field == 2) record.released = value;
        else if (field == 3) record.axis_x = value;
        else record.axis_y = value;
    }
    else if (offset == 0xe8) main_flags = value;
    else if (offset == 0xec)
    {
        for (uint32 component = 0; component < 4; ++component)
            transition_effect_color[component] = (uint8)(value >> (component * 8));
    }
    else if (offset == 0xf0)
    {
        transition_effect_counter = (uint16)value;
        transition_effect_duration = (uint16)(value >> 16);
    }
    else if (offset == 0xf4)
    {
        transition_effect_mode = (uint16)value;
        frame_auxiliary = (uint16)(value >> 16);
    }
    else if (offset >= 0x67f8 && offset < 0x6814)
        WriteLevelMarkWord((offset - 0x67f8) / 4, value);
    else if (offset == 0x65d8) polygon_renderer.SetTarget(value);
    else if (offset == 0x65dc) primitive_renderer.SetTarget(value);
    else if (offset == 0x65e0) SetTerrainRenderer(value);
    else if (offset == 0x65e4) SetSceneRenderer(value);
    else if (offset == 0x65e8) SetLinePlaneTarget(value);
    else if (offset == 0x65ec) SetNearestPointTarget(value);
    else if (offset == 0x6790) scene_render_disabled = value;
    else if (offset == 0x6780)
    {
        session_mode = (uint16)value;
        transition_pending = (uint16)(value >> 16);
    }
    else if (offset == 0x6784)
    {
        w_u16(game + 0x6784, value);
        play_mode = (uint16)(value >> 16);
    }
    else if (offset == 0x67ec)
    {
        control_layout = (uint16)value;
        game_mode = (uint16)(value >> 16);
    }
    else if (offset == 0x67f0 || offset == 0x67f4)
    {
        uint32 component = (offset - 0x67f0) / 2;
        saved_position[component] = (uint16)value;
        saved_position[component + 1] = (uint16)(value >> 16);
    }
    else if (offset == 0x6818) lives = value;
    else if (offset == 0x681c)
    {
        health_current = (uint16)value;
        health_maximum = (uint16)(value >> 16);
    }
    else if (offset == 0x6820) level_item_count = value;
    else if (offset == 0x6824) item_count_a = value;
    else if (offset == 0x6828) item_count_b = value;
    else if (offset == 0x682c) item_count_c = value;
    else if (offset == 0x6830) fifty_reward_claimed = value;
    else if (offset == 0x6834) game_flags = value;
    else if (offset == 0x6838) level_completion_flags = value;
    else if (offset >= 0x683c && offset < 0x68ac)
    {
        uint32 position = (offset - 0x683c) / 4;
        WriteLevelItemWord(position / 14, position % 14, value);
    }
    else if (offset == 0x68b4)
    {
        current_level = (uint16)value;
        previous_level = (uint16)(value >> 16);
    }
    else if (offset == 0x68f8)
    {
        replay_active = (uint8)value;
        replay_pending = (uint8)(value >> 8);
        replay_auxiliary = (uint8)(value >> 16);
        level_start_flag = (uint8)(value >> 24);
    }
    else if (offset == 0x6900) script_flags = value;
    else if (offset >= 0x69fc && offset < 0x6a18) main_state.Word((offset - 0x69fc) >> 2) = value;
    else if (offset == 0x69b8) system_flags = value;
    else if (offset == 0x69bc)
    {
        movement_step = (uint16)value;
        w_u16(game + 0x69be, value >> 16);
    }
    else if (offset == 0x69c0) level_scale = value;
    else if (offset == 0x69c4)
    {
        for (uint32 component = 0; component < 4; ++component)
            level_tint[component] = (uint8)(value >> (component * 8));
    }
    else if (offset >= 0x69c8 && offset < 0x69d8)
        named_flags[(offset - 0x69c8) / 4] = value;
    else if (offset == 0x69dc)
    {
        sequence_level_a = (uint16)value;
        sequence_level_b = (uint16)(value >> 16);
    }
    else if (offset == 0x69e0) seen_sequences = value;
    else if (offset == 0x69e4 || offset == 0x69e8)
    {
        uint32 component = (offset - 0x69e4) / 2;
        target_position[component] = (uint16)value;
        target_position[component + 1] = (uint16)(value >> 16);
    }
    else if (offset == 0x69ec) timer_display_row = value;
    else if (offset == 0x69f0) level_event_count = value;
    else if (offset == 0x69f4) transition_count = value;
    else if (offset == 0x69f8) checkpoint_variant = value;
    else if (offset == 0x67c4) transition_remaining = value;
    else if (offset == 0x67c8) transition_duration = value;
    else if (offset == 0x67cc) sound.master_volume = value;
    else if (offset == 0x67d0) sound.volume_a = value;
    else if (offset == 0x67d4) sound.volume_b = value;
    else if (offset == 0x67d8) sound.volume_c = value;
    else if (offset == 0x67dc)
    {
        sound.enabled_a = (uint8)value;
        sound.enabled_b = (uint8)(value >> 8);
        sound.enabled_c = (uint8)(value >> 16);
        sound.active = (uint8)(value >> 24);
    }
    else if (offset == 0x67bc)
    {
        transition_tint[0] = (uint8)value;
        transition_tint[1] = (uint8)(value >> 8);
        transition_tint[2] = (uint8)(value >> 16);
        w_u8(game + 0x67bf, value >> 24);
    }
    else if (offset == 0x67c0)
    {
        for (uint32 component = 0; component < 4; ++component)
            transition_fade[component] = (uint8)(value >> (component * 8));
    }
    else if (G3PlayerModelDefaults::Contains(game + offset) ||
            collectibles.HasScriptWord(game + offset) || object_pool.ScriptField(game + offset) != 0 || LevelCodeRegistry::IsBuiltinWord(game + offset) || G3AudioState::IsAudioWord(game + offset) || game + offset == 0x800a3d8c || frame_buffers.IsEnvironmentWord(game + offset))
        script_suspension.WriteVariable((game + offset - 0x800a0760) >> 2, value);
    else
        w_u32(game + offset, value);
}

uint8 GameProgress::ReadLevelMark(uint32 game, uint32 index) const
{
    if (index < 28)
        return level_marks[index];
    uint32 offset = index - 28;
    uint32 value = 0;
    if (offset >= 4 && offset < 8)
        value = lives;
    else if (offset >= 8 && offset < 12)
        value = (uint32)health_current | ((uint32)health_maximum << 16);
    else if (offset >= 12 && offset < 16)
        value = level_item_count;
    else if (offset >= 16 && offset < 20)
        value = item_count_a;
    else if (offset >= 20 && offset < 24)
        value = item_count_b;
    else if (offset >= 24 && offset < 28)
        value = item_count_c;
    else if (offset >= 28 && offset < 32)
        value = fifty_reward_claimed;
    else if (offset >= 32 && offset < 36)
        value = game_flags;
    else if (offset >= 36 && offset < 40)
        value = level_completion_flags;
    else if (offset >= 40 && offset < 152)
    {
        uint32 position = offset - 40;
        return (uint8)(level_item_masks[position / 2] >> ((position & 1) * 8));
    }
    else if (game == G3LevelBindings::root && offset >= 152 && offset < 160)
        value = offset < 156 ? level_bindings.item_positions : level_bindings.item_states;
    else if (game == G3LevelBindings::root && offset >= 164 && offset < 172)
        value = offset < 168 ? level_bindings.transition_resource : level_bindings.transition_placement;
    else if (offset >= 160 && offset < 164)
    {
        uint32 packed = (uint32)current_level | ((uint32)previous_level << 16);
        return (uint8)(packed >> ((offset - 160) * 8));
    }
    else if (offset >= 184 && offset < 208)
    {
        uint32 position = offset - 184;
        return (uint8)(script_level_values[position / 4] >> ((position & 3) * 8));
    }
    else if (offset >= 208 && offset < 220)
    {
        uint32 position = offset - 208;
        return (uint8)(level_category_counts[position / 4] >> ((position & 3) * 8));
    }
    else if (offset >= 220 && offset < 224)
        return (uint8)(level_entry_state >> ((offset - 220) * 8));
    else if (index >= 516 && index < 544) return (uint8)(main_state.Word((index - 516) >> 2) >> (((index - 516) & 3) * 8));
    else if (index == 256) return replay_active;
    else if (index == 257) return replay_pending;
    else if (index == 258) return replay_auxiliary;
    else if (index == 259) return level_start_flag;
    else if (index >= 264 && index < 268)
        return (uint8)(script_flags >> ((index - 264) * 8));
    else if (index >= 448 && index < 452)
        return (uint8)(system_flags >> ((index - 448) * 8));
    else if (index >= 452 && index < 454)
        return (uint8)(movement_step >> ((index - 452) * 8));
    else if (index >= 456 && index < 460)
        return (uint8)(level_scale >> ((index - 456) * 8));
    else if (index >= 460 && index < 464)
        return level_tint[index - 460];
    else if (index >= 464 && index < 480)
    {
        uint32 position = index - 464;
        return (uint8)(named_flags[position / 4] >> ((position & 3) * 8));
    }
    else if (index >= 484 && index < 488)
    {
        uint32 packed = (uint32)sequence_level_a | ((uint32)sequence_level_b << 16);
        return (uint8)(packed >> ((index - 484) * 8));
    }
    else if (index >= 488 && index < 492)
        return (uint8)(seen_sequences >> ((index - 488) * 8));
    else if (index >= 492 && index < 500)
    {
        uint32 position = index - 492;
        return (uint8)(target_position[position / 2] >> ((position & 1) * 8));
    }
    else if (index >= 500 && index < 504)
        return (uint8)(timer_display_row >> ((index - 500) * 8));
    else if (index >= 512 && index < 516)
        return (uint8)(checkpoint_variant >> ((index - 512) * 8));
    else if (index >= 504 && index < 512)
    {
        uint32 position = index - 504;
        uint32 word = position < 4 ? level_event_count : transition_count;
        return (uint8)(word >> ((position & 3) * 8));
    }
    else
        return r_u8(game + index + 0x67f8);
    return (uint8)(value >> ((offset & 3) * 8));
}

void GameProgress::WriteLevelMark(uint32 game, uint32 index, uint32 value)
{
    if (index < 28)
    {
        level_marks[index] = (uint8)value;
        return;
    }
    uint32 offset = index - 28;
    uint32 shift = (offset & 3) * 8;
    uint32 mask = 0xffu << shift;
    uint32 *word = 0;
    if (offset >= 4 && offset < 8) word = &lives;
    else if (offset >= 12 && offset < 16) word = &level_item_count;
    else if (offset >= 16 && offset < 20) word = &item_count_a;
    else if (offset >= 20 && offset < 24) word = &item_count_b;
    else if (offset >= 24 && offset < 28) word = &item_count_c;
    else if (offset >= 28 && offset < 32) word = &fifty_reward_claimed;
    else if (offset >= 32 && offset < 36) word = &game_flags;
    else if (offset >= 36 && offset < 40) word = &level_completion_flags;
    else if (game == G3LevelBindings::root && offset >= 152 && offset < 160)
        word = offset < 156 ? &level_bindings.item_positions : &level_bindings.item_states;
    else if (game == G3LevelBindings::root && offset >= 164 && offset < 172)
        word = offset < 168 ? &level_bindings.transition_resource : &level_bindings.transition_placement;
    if (word != 0)
        *word = (*word & ~mask) | ((value & 0xff) << shift);
    else if (offset >= 8 && offset < 12)
    {
        uint32 packed = (uint32)health_current | ((uint32)health_maximum << 16);
        packed = (packed & ~mask) | ((value & 0xff) << shift);
        health_current = (uint16)packed;
        health_maximum = (uint16)(packed >> 16);
    }
    else if (offset >= 40 && offset < 152)
    {
        uint32 position = offset - 40;
        uint32 bit = (position & 1) * 8;
        uint32 prior = level_item_masks[position / 2];
        level_item_masks[position / 2] = (uint16)((prior & ~(0xffu << bit)) | ((value & 0xff) << bit));
    }
    else if (offset >= 160 && offset < 164)
    {
        uint32 bit = (offset - 160) * 8;
        uint32 packed = (uint32)current_level | ((uint32)previous_level << 16);
        packed = (packed & ~(0xffu << bit)) | ((value & 0xff) << bit);
        current_level = (uint16)packed;
        previous_level = (uint16)(packed >> 16);
    }
    else if (offset >= 184 && offset < 208)
    {
        uint32 position = offset - 184;
        uint32 bit = (position & 3) * 8;
        uint32 &word = script_level_values[position / 4];
        word = (word & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (offset >= 208 && offset < 220)
    {
        uint32 position = offset - 208;
        uint32 bit = (position & 3) * 8;
        uint32 &word = level_category_counts[position / 4];
        word = (word & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (offset >= 220 && offset < 224)
    {
        uint32 bit = (offset - 220) * 8;
        level_entry_state = (level_entry_state & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 516 && index < 544)
    {
        uint32 position = index - 516;
        uint32 bit = (position & 3) * 8;
        uint32 &word = main_state.Word(position >> 2);
        word = (word & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index == 256) replay_active = (uint8)value;
    else if (index == 257) replay_pending = (uint8)value;
    else if (index == 258) replay_auxiliary = (uint8)value;
    else if (index == 259) level_start_flag = (uint8)value;
    else if (index >= 264 && index < 268)
    {
        uint32 bit = (index - 264) * 8;
        script_flags = (script_flags & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 448 && index < 452)
    {
        uint32 bit = (index - 448) * 8;
        system_flags = (system_flags & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 452 && index < 454)
    {
        uint32 bit = (index - 452) * 8;
        movement_step = (uint16)((movement_step & ~(0xffu << bit)) | ((value & 0xffu) << bit));
    }
    else if (index >= 456 && index < 460)
    {
        uint32 bit = (index - 456) * 8;
        level_scale = (level_scale & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 460 && index < 464)
        level_tint[index - 460] = (uint8)value;
    else if (index >= 464 && index < 480)
    {
        uint32 position = index - 464;
        uint32 bit = (position & 3) * 8;
        uint32 &word = named_flags[position / 4];
        word = (word & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 484 && index < 488)
    {
        uint32 bit = (index - 484) * 8;
        uint32 packed = (uint32)sequence_level_a | ((uint32)sequence_level_b << 16);
        packed = (packed & ~(0xffu << bit)) | ((value & 0xffu) << bit);
        sequence_level_a = (uint16)packed;
        sequence_level_b = (uint16)(packed >> 16);
    }
    else if (index >= 488 && index < 492)
    {
        uint32 bit = (index - 488) * 8;
        seen_sequences = (seen_sequences & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 492 && index < 500)
    {
        uint32 position = index - 492;
        uint32 bit = (position & 1) * 8;
        uint32 prior = target_position[position / 2];
        target_position[position / 2] = (uint16)((prior & ~(0xffu << bit)) | ((value & 0xffu) << bit));
    }
    else if (index >= 500 && index < 504)
    {
        uint32 bit = (index - 500) * 8;
        timer_display_row = (timer_display_row & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 512 && index < 516)
    {
        uint32 bit = (index - 512) * 8;
        checkpoint_variant = (checkpoint_variant & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else if (index >= 504 && index < 512)
    {
        uint32 position = index - 504;
        uint32 bit = (position & 3) * 8;
        uint32 &word = position < 4 ? level_event_count : transition_count;
        word = (word & ~(0xffu << bit)) | ((value & 0xffu) << bit);
    }
    else
        w_u8(game + index + 0x67f8, value);
}

uint32 GameProgress::ReadLevelMarkWord(uint32 index) const
{
    uint32 position = index * 4;
    return (uint32)level_marks[position] | ((uint32)level_marks[position + 1] << 8) |
        ((uint32)level_marks[position + 2] << 16) | ((uint32)level_marks[position + 3] << 24);
}

void GameProgress::WriteLevelMarkWord(uint32 index, uint32 value)
{
    uint32 position = index * 4;
    for (uint32 byte = 0; byte < 4; ++byte)
        level_marks[position + byte] = (uint8)(value >> (byte * 8));
}

void GameProgress::ResetLevelMarks()
{
    for (uint32 index = 0; index < 28; ++index)
        level_marks[index] = 0;
}

uint16 GameProgress::ReadLevelItemMask(uint32 game, uint32 region, uint32 index) const
{
    uint32 offset = region * 28 + index;
    if (offset < 56)
        return level_item_masks[offset];
    if (offset == 60)
        return current_level;
    if (offset == 61)
        return previous_level;
    if (offset >= 72 && offset < 84)
    {
        uint32 position = offset - 72;
        return (uint16)(script_level_values[position / 2] >> ((position & 1) * 16));
    }
    if (offset >= 84 && offset < 90)
    {
        uint32 position = offset - 84;
        return (uint16)(level_category_counts[position / 2] >> ((position & 1) * 16));
    }
    if (offset >= 90 && offset < 92)
        return (uint16)(level_entry_state >> ((offset - 90) * 16));
    if (offset >= 224 && offset < 238) return (uint16)(main_state.Word((offset - 224) >> 1) >> (((offset - 224) & 1) * 16));
    if (offset == 94)
        return (uint16)((uint32)replay_active | ((uint32)replay_pending << 8));
    if (offset == 95)
        return (uint16)((uint32)replay_auxiliary | ((uint32)level_start_flag << 8));
    if (offset >= 98 && offset < 100)
        return (uint16)(script_flags >> ((offset - 98) * 16));
    if (offset >= 190 && offset < 192)
        return (uint16)(system_flags >> ((offset - 190) * 16));
    if (offset == 192)
        return movement_step;
    if (offset >= 194 && offset < 196)
        return (uint16)(level_scale >> ((offset - 194) * 16));
    if (offset >= 196 && offset < 198)
    {
        uint32 position = (offset - 196) * 2;
        return (uint16)((uint32)level_tint[position] | ((uint32)level_tint[position + 1] << 8));
    }
    if (offset >= 198 && offset < 206)
    {
        uint32 position = offset - 198;
        return (uint16)(named_flags[position / 2] >> ((position & 1) * 16));
    }
    if (offset == 208) return sequence_level_a;
    if (offset == 209) return sequence_level_b;
    if (offset >= 210 && offset < 212)
        return (uint16)(seen_sequences >> ((offset - 210) * 16));
    if (offset >= 212 && offset < 216)
        return target_position[offset - 212];
    if (offset >= 216 && offset < 218)
        return (uint16)(timer_display_row >> ((offset - 216) * 16));
    if (offset >= 218 && offset < 222)
    {
        uint32 position = offset - 218;
        uint32 word = position < 2 ? level_event_count : transition_count;
        return (uint16)(word >> ((position & 1) * 16));
    }
    if (offset >= 222 && offset < 224)
        return (uint16)(checkpoint_variant >> ((offset - 222) * 16));
    return r_u16(game + 0x683c + (offset << 1));
}

void GameProgress::WriteLevelItemMask(uint32 game, uint32 region, uint32 index, uint32 value)
{
    uint32 offset = region * 28 + index;
    if (offset < 56)
        level_item_masks[offset] = (uint16)value;
    else if (offset == 60)
        current_level = (uint16)value;
    else if (offset == 61)
        previous_level = (uint16)value;
    else if (offset >= 72 && offset < 84)
    {
        uint32 position = offset - 72;
        uint32 bit = (position & 1) * 16;
        uint32 &word = script_level_values[position / 2];
        word = (word & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 84 && offset < 90)
    {
        uint32 position = offset - 84;
        uint32 bit = (position & 1) * 16;
        uint32 &word = level_category_counts[position / 2];
        word = (word & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 90 && offset < 92)
    {
        uint32 bit = (offset - 90) * 16;
        level_entry_state = (level_entry_state & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 224 && offset < 238)
    {
        uint32 position = offset - 224;
        uint32 bit = (position & 1) * 16;
        uint32 &word = main_state.Word(position >> 1);
        word = (word & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset == 94)
    {
        replay_active = (uint8)value;
        replay_pending = (uint8)(value >> 8);
    }
    else if (offset == 95)
    {
        replay_auxiliary = (uint8)value;
        level_start_flag = (uint8)(value >> 8);
    }
    else if (offset >= 98 && offset < 100)
    {
        uint32 bit = (offset - 98) * 16;
        script_flags = (script_flags & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 190 && offset < 192)
    {
        uint32 bit = (offset - 190) * 16;
        system_flags = (system_flags & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset == 192)
        movement_step = (uint16)value;
    else if (offset >= 194 && offset < 196)
    {
        uint32 bit = (offset - 194) * 16;
        level_scale = (level_scale & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 196 && offset < 198)
    {
        uint32 position = (offset - 196) * 2;
        level_tint[position] = (uint8)value;
        level_tint[position + 1] = (uint8)(value >> 8);
    }
    else if (offset >= 198 && offset < 206)
    {
        uint32 position = offset - 198;
        uint32 shift = (position & 1) * 16;
        uint32 &word = named_flags[position / 2];
        word = (word & ~(0xffffu << shift)) | ((value & 0xffffu) << shift);
    }
    else if (offset == 208) sequence_level_a = (uint16)value;
    else if (offset == 209) sequence_level_b = (uint16)value;
    else if (offset >= 210 && offset < 212)
    {
        uint32 shift = (offset - 210) * 16;
        seen_sequences = (seen_sequences & ~(0xffffu << shift)) | ((value & 0xffffu) << shift);
    }
    else if (offset >= 212 && offset < 216)
        target_position[offset - 212] = (uint16)value;
    else if (offset >= 216 && offset < 218)
    {
        uint32 bit = (offset - 216) * 16;
        timer_display_row = (timer_display_row & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 218 && offset < 222)
    {
        uint32 position = offset - 218;
        uint32 bit = (position & 1) * 16;
        uint32 &word = position < 2 ? level_event_count : transition_count;
        word = (word & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else if (offset >= 222 && offset < 224)
    {
        uint32 bit = (offset - 222) * 16;
        checkpoint_variant = (checkpoint_variant & ~(0xffffu << bit)) | ((value & 0xffffu) << bit);
    }
    else
        w_u16(game + 0x683c + (offset << 1), value);
}

uint32 GameProgress::ReadLevelItemWord(uint32 region, uint32 index) const
{
    uint32 offset = region * 28 + index * 2;
    return (uint32)level_item_masks[offset] | ((uint32)level_item_masks[offset + 1] << 16);
}

void GameProgress::WriteLevelItemWord(uint32 region, uint32 index, uint32 value)
{
    uint32 offset = region * 28 + index * 2;
    level_item_masks[offset] = (uint16)value;
    level_item_masks[offset + 1] = (uint16)(value >> 16);
}

void GameProgress::ResetLevelItemMasks()
{
    for (uint32 index = 0; index < 56; ++index)
        level_item_masks[index] = 0;
}

uint32 GameProgress::ReadNamedFlag(uint32 game, const uint8 *name, uint32 *value_pointer, uint32 *matched_index)
{
    FUNCTION_MARKER(0x8002786c, "SLUS_008.06");
    (void)game;
    *value_pointer = 0;
    uint32 index = 0;
    do
    {
        uint32 first_name_word;
        memcpy(&first_name_word, name, sizeof(first_name_word));
        uint32 first_entry_word = named_flag_keys[index][0];
        if (first_name_word == first_entry_word)
        {
            uint32 second_name_word;
            memcpy(&second_name_word, name + 4, sizeof(second_name_word));
            uint32 second_entry_word = named_flag_keys[index][1];
            if (second_name_word == second_entry_word)
            {
                uint32 flags = named_flags[index >> 5];
                uint32 bit = 1;
                bit <<= index & 0x1f;
                *value_pointer = flags & bit;
                if (matched_index != 0)
                    *matched_index = index;
                return 1;
            }
        }
        ++index;
    } while (index < 0x27);
    if (matched_index != 0)
        *matched_index = index;
    return 0;
}

uint32 GameProgress::SetNamedFlag(uint32 game, const uint8 *name, uint32 enabled)
{
    FUNCTION_MARKER(0x800277A4, "SLUS_008.06");
    uint32 index = 0;
    do
    {
        uint32 name_word;
        memcpy(&name_word, name, sizeof(name_word));
        uint32 entry_word = named_flag_keys[index][0];
        if (name_word == entry_word)
        {
            memcpy(&name_word, name + 4, sizeof(name_word));
            entry_word = named_flag_keys[index][1];
            if (name_word == entry_word)
            {
                uint32 result = game + ((index >> 5) << 2);
                uint32 bit = 1u << (index & 0x1f);
                uint32 flags = named_flags[index >> 5];
                if (enabled == 1)
                    flags |= bit;
                else
                    flags &= ~bit;
                named_flags[index >> 5] = flags;
                return result;
            }
        }
        index += 1;
    } while (index < 0x27);
    return 0;
}

uint32 GameProgress::SelectTransitionSequence(G3MainState *state, uint32 game)
{
    FUNCTION_MARKER(0x8002DFD8, "SLUS_008.06");
    if (state->pending != 0)
    {
        state->pending = 0;
        state->current = 6;
        return 6;
    }
    state->choice = 0xffffffff;
    if ((uint16)((uint32)replay_active | ((uint32)replay_pending << 8)) != 0)
        return 0x1b;
    uint32 level = previous_level;
    bool selected = false;
    if (level == 0x1b && (sint32)(sint16)sequence_level_a != (sint32)level)
    {
        state->choice = 1;
        selected = true;
    }
    if (!selected)
    {
        level = previous_level;
        if (level < 0x0b)
        {
            level = previous_level;
            if (ReadLevelMark(game, level) != 0)
            {
                state->choice = level + 3;
                selected = true;
            }
        }
    }
    if (!selected)
    {
        level = previous_level;
        if (level - 0x14 < 3)
        {
            level = previous_level;
            uint32 flags = level_completion_flags;
            if ((flags & (1u << (level & 31))) != 0)
            {
                state->choice = level - 6;
                selected = true;
            }
        }
    }
    if (!selected)
    {
        sint32 previous = (sint32)(sint16)sequence_level_a;
        if (previous == 0x13)
            state->choice = 0x11;
        else if (previous == 0x11)
            state->choice = 0x12;
        else if (previous == 0x10)
            state->choice = 0x13;
        else if (previous == 0x1b)
        {
            state->choice = 0x16;
            sequence_level_a = (uint16)(previous);
        }
    }
    uint32 selection = state->choice;
    if (selection == 0xffffffff)
        return 0xffffffff;
    uint32 previous = state->previous_choice;
    if (selection == previous)
        return previous;
    uint32 seen = seen_sequences;
    if ((seen & (1u << (selection & 31))) != 0)
        return 6;
    selection = state->choice;
    state->current = 6;
    if (selection == 0x10)
        return 0x10;
    seen = seen_sequences;
    seen_sequences = seen | (1u << (selection & 31));
    selection = state->choice;
    state->previous_choice = selection;
    return selection;
}

uint32 GameProgress::UpdateFrame(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026F28, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function80026904();
    G3Function8002690C(game, frame);
    UpdateFrameClock(game, frame);
    frame_buffers.BeginFrame();
    uint32 flags = game_flags & 0xfeffffff;
    uint32 buffer_index = render_buffer;
    frame_auxiliary = 0;
    game_flags = flags;
    render_buffer = 1u - buffer_index;
    ClearScriptedControls();
    player_lifecycle.ProcessPendingMovementAndSequence(frame);
    G3Function800271F8(game, frame);
    PrepareOrderingTable();
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)session_mode == 0)
    {
        timer_display_row = 0;
        collectibles.ActivateNearby(game, frame);
        G3Function80026C00(game, frame);
        UpdateFrameVisualEffects(game, frame);
        UpdateVisibleStreams(game, frame);
        UpdateFrameObjectPool(game, frame);
        voice_stream.UpdateAmbientVoices(game, frame);
    }
    UpdateFrameSubsystem(game, frame);
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)session_mode == 0)
    {
        UpdateFrameObjects(game, frame);
        G3Function8002B0F0(game);
        UpdateFrameResources(game, frame);
        UpdateCameraMatrices(game, frame);
    }
    G3Function80026EC4(game, frame);
    intro_sequence.Update(game, frame);
    G3Function80026EFC();
    G3Function80026F04(game);
    if ((sint32)(sint16)session_mode == 0)
        PresentFrame(game, frame);
    else
    {
        game_text_state.RestoreQueue();
        render_buffer = 1u - render_buffer;
    }
    G3Function80026F20();
    uint32 count = render_frames;
    flags = main_flags & 0xf7ffffff;
    render_frames = count + 1;
    main_flags = flags;
    controller_vibration.Update(frame);
    uint32 request = game_flags & 0x1000000;
    uint32 result = G3Function80039F5C(0, &level_sound_effect, request, frame);
    if (result != 0)
    {
        sint32 value = (sint16)level_sound_effect.pitch;
        level_sound_effect.pitch = value == 4000 ? 6000 : 4000;
        result = 6000;
    }
    return result;
}

void GameProgress::SetLinePlaneTarget(uint32 target)
{
    line_plane_callback = target == 0x8005f518 ? G3Function8005F518 : 0;
    line_plane_unknown_target = line_plane_callback == 0 ? target : 0;
}

void GameProgress::SetNearestPointTarget(uint32 target)
{
    nearest_point_callback = target == 0x8005fc70 ? G3Function8005FC70 : 0;
    nearest_point_unknown_target = nearest_point_callback == 0 ? target : 0;
}

uint32 GameProgress::IntersectLinePlane(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *normal, uint32 plane, uint32 guest_stack)
{
    if (line_plane_callback != 0)
        return line_plane_callback(output, start, end, normal, plane, guest_stack);
    return G3DispatchLinePlane(line_plane_unknown_target, output, start, end, normal, plane, guest_stack);
}

uint32 GameProgress::FindNearestPoint(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *point, uint32 guest_stack)
{
    if (nearest_point_callback != 0)
        return nearest_point_callback(output, start, end, point);
    return G3DispatchNearestPoint(nearest_point_unknown_target, output, start, end, point, guest_stack);
}

void GameProgress::SetTerrainRenderer(uint32 target)
{
    terrain_renderer = target == 0x80084a64 ? G3Function80084A64 : 0;
    terrain_unknown_target = terrain_renderer == 0 ? target : 0;
}

void GameProgress::SetSceneRenderer(uint32 target)
{
    scene_renderer = target == 0x8001ce1c ? G3Function8001CE1C : 0;
    scene_unknown_target = scene_renderer == 0 ? target : 0;
}

uint32 GameProgress::RenderTerrain(uint32 context, uint32 level, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    if (terrain_renderer != 0)
        return terrain_renderer(context, level, camera, packets, guest_stack);
    return G3DispatchTerrainRender(terrain_unknown_target, context, level, camera, packets, order_table, guest_stack);
}

void GameProgress::RenderScene(uint32 scene, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    if (scene_renderer != 0)
        (void)scene_renderer(scene, camera, packets, order_table);
    else
        G3DispatchSceneRender(scene_unknown_target, scene, camera, packets, order_table, guest_stack);
}

void G3PolygonRenderer::SetTarget(uint32 target)
{
    callback = target == 0x80063c6c ? G3Function80063C6C : 0;
    unknown_target = callback == 0 ? target : 0;
}

uint32 G3PolygonRenderer::Render(uint32 model, uint32 vertices, uint32 packets, uint32 order_table, uint32 guest_stack) const
{
    if (callback != 0)
        return callback(model, vertices, packets, order_table, guest_stack);
    return G3DispatchPolygonRender(unknown_target, model, vertices, packets, order_table, guest_stack);
}

void G3PrimitiveRenderer::SetTarget(uint32 target)
{
    callback = target == 0x80019fc8 ? G3Function80019FC8 : 0;
    unknown_target = callback == 0 ? target : 0;
}

uint32 G3PrimitiveRenderer::Render(const uint8 *model, const uint8 *object, const uint8 *vertices, const uint8 *matrix, uint32 packets, uint32 order_table) const
{
    if (callback != 0)
        return callback(model, object, vertices, matrix, packets, order_table);
    return G3DispatchPrimitiveRender(unknown_target, model, object, vertices, matrix, packets, order_table);
}

void GameProgress::InitializeRenderCallbacks()
{
    FUNCTION_MARKER(0x80025FC4, "SLUS_008.06");
    render_setup_value = 0xcd;
    polygon_renderer.callback = G3Function80063C6C;
    polygon_renderer.unknown_target = 0;
    primitive_renderer.callback = G3Function80019FC8;
    primitive_renderer.unknown_target = 0;
    terrain_renderer = G3Function80084A64;
    terrain_unknown_target = 0;
    scene_renderer = G3Function8001CE1C;
    scene_unknown_target = 0;
    line_plane_callback = G3Function8005F518;
    line_plane_unknown_target = 0;
    nearest_point_callback = G3Function8005FC70;
    nearest_point_unknown_target = 0;
}

void GameProgress::RenderFrame(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800265AC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    InitializeRenderCallbacks();
    if ((sint32)(sint16)play_mode == 6)
    {
        RenderFrameService(game, frame);
        LinkBackgroundPacket(game);
    }
    else
    {
        AnimateFrameTextures(game);
        PrepareFrameScene(game, frame);
        frame_buffers.UseOverlayBuckets();
        RenderFrameService(game, frame);
        frame_buffers.RestoreSceneBuckets();
        RenderFrameTransition(game);
        RenderFrameScene(game, frame);
        RenderFrameObjects(game, frame);
        PrepareFrameLevel(game, frame);
        RenderFrameTerrain(game, frame);
        RenderFrameLevelEffects(game, frame);
        RenderFrameOverlay(game, frame);
        G3Function80026438();
        G3Function80025BA8(game, frame);
        LinkBackgroundPacket(game);
        RenderFrameScreenEffect(game);
    }
    render_stage = 1;
}

void GameProgress::PrepareFrameScene(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026090, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 context = r_u32(game + 0x138);
    uint32 scene = r_u32(game + 0x48);
    uint32 camera = r_u32(game + 0x4c);
    r_u32(scene);
    scene_prepare_stage = 1;
    G3Function8002BD64();
    w_u32(context + 0x3d8, 0);
    G3Function8002BE94(camera, scene, context, frame);
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3Function8002BFF0(context, pool, frame);
    G3Function8002BD6C();
    scene_prepare_stage = 1;
}

void GameProgress::RenderFrameService(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026128, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    QueueFrameOverlay(game, frame);
    game_text_state.Render(frame);
    uint32 value = frame_service_stage;
    frame_service_count = value + 1;
}

void GameProgress::RenderFrameScene(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026190, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 scene = r_u32(game + 0x48);
    uint32 disabled = scene_render_disabled;
    scene_render_stage = 1;
    uint32 value = level_resources.Header(scene).fog_near;
    near_bucket_depth = value;
    if (disabled == 0)
    {
        uint32 camera = r_u32(game + 0x4c);
        uint32 packets = frame_buffers.active_packets;
        uint32 order_table = frame_buffers.active_order_table;
        RenderScene(scene, camera, packets, order_table, frame);
    }
    scene_render_stage = 1;
}

void GameProgress::RenderFrameObjects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800261F0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 scene = r_u32(game + 0x48);
    background_render_stage = 1;
    const G3LevelHeader &header = level_resources.Header(scene);
    uint32 red = header.background_far_color[0];
    uint32 green = header.background_far_color[1];
    uint32 blue = header.background_far_color[2];
    uint32 order_table = frame_buffers.active_order_table;
    SetFarColor(red, green, blue);
    G3Function8003420C(game, order_table, frame);
    red = header.far_color[0];
    green = header.far_color[1];
    blue = header.far_color[2];
    SetFarColor(red, green, blue);
    background_render_stage = 1;
    object_render_stage = 1;
    G3CullDistantObjects(game, frame);
    object_render_stage = 1;
}

void GameProgress::PrepareFrameLevel(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026280, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 scene = r_u32(game + 0x48);
    uint32 camera = r_u32(game + 0x4c);
    uint32 context = this->level_allocations.context;
    uint32 level = level_resources.Header(scene).root;
    level_camera_stage = 1;
    G3Function8005AECC(level, camera, context, frame);
    level_camera_stage = 1;
}

void GameProgress::RenderFrameTerrain(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800262C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 first_scene = r_u32(game + 0x48);
    uint32 second_scene = r_u32(game + 0x48);
    uint32 camera = r_u32(game + 0x4c);
    uint32 level = level_resources.Header(first_scene).root;
    terrain_render_stage = 1;
    uint32 value = r_u32(first_scene + 0xf4);
    w_u32(game + 0x20, value);
    value = r_u32(second_scene + 0xf0);
    uint32 shift = depth_bucket_shift;
    w_u32(game + 0x24, value);
    sint32 depth = r_s32(camera + 0x88);
    uint32 scene = r_u32(game + 0x48);
    depth >>= shift & 31;
    camera_bucket_depth = depth;
    sint32 limit = (sint32)level_resources.Header(scene).ordering_bucket_count;
    uint32 order_table = frame_buffers.active_order_table;
    if (limit < depth)
        camera_bucket_depth = limit;
    if ((game_flags & 0x200) == 0)
    {
        uint32 context = this->level_allocations.context;
        w_u32(frame + 0x10, order_table);
        uint32 packets = frame_buffers.active_packets;
        uint32 result = RenderTerrain(context, level, camera, packets, order_table, frame);
        packets = frame_buffers.active_packets;
        w_u32(packets + 4, result);
    }
    terrain_render_stage = 1;
}

void GameProgress::RenderFrameLevelEffects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026384, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 scene = r_u32(game + 0x48);
    uint32 camera = r_u32(game + 0x4c);
    uint32 context = r_u32(game + 0x138);
    uint32 level = r_u32(scene);
    level_effect_stage = 1;
    G3Function8003A9C0(level, camera, context, frame);
    level_effect_stage = 1;
}

void GameProgress::RenderFrameOverlay(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800263CC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = game_flags;
    uint32 order_table = frame_buffers.active_order_table;
    overlay_render_stage = 1;
    if ((flags & 0x1000) == 0)
    {
        uint32 owner = this->mempack.shared_owner;
        DrawEffectPool(owner, game, order_table, frame);
        particle_trails.Draw(game, order_table);
    }
    overlay_render_stage = 1;
}

void GameProgress::UpdateFrameClock(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026948, "SLUS_008.06");
    uint32 timestamp = frame_start_time;
    uint32 elapsed = this->clock.ElapsedDrawTime(timestamp);
    frame_elapsed_time = elapsed;
    uint32 low = G3ReadRootCounter800895D4(0xf2000000);
    frame_clock_stage = 1;
    uint32 high = this->clock.high;
    timestamp = (low & 0xffff) | (high << 16);
    frame_start_time = timestamp;
}

void GameProgress::PrepareOrderingTable()
{
    FUNCTION_MARKER(0x80026A34, "SLUS_008.06");
    uint32 count = ordering_bucket_count;
    uint32 index = render_buffer;
    uint32 offset = index * (count + 0x80);
    uint32 table = frame_buffers.ordering_tables;
    count = ordering_bucket_count + 0x80;
    ordering_table_stage = 1;
    table += offset << 2;
    frame_buffers.active_order_table = table + 0x200;
    G3Function800866D8(table, count);
    ordering_table_stage = 1;
}

void GameProgress::UpdateFrameVisualEffects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026C54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 mode = (sint32)(sint16)play_mode;
    visual_effect_update_stage = 1;
    if (mode != 6)
    {
        uint32 owner = this->mempack.shared_owner;
        UpdateEffectPool(owner, frame);
        particle_trails.UpdateEmitters();
    }
    visual_effect_update_stage = 1;
}

void GameProgress::UpdateFrameObjectPool(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026CEC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    object_pool_stage = 1;
    G3UpdateActiveObjects(pool, frame);
    G3RemoveMarkedLevelObjects(game, frame);
    uint32 player = player_lifecycle.object_address;
    if ((r_u32(player + 0x18) & 1) == 0)
        w_u32(player + 0xf8, 0);
    object_pool_stage = 1;
}

void GameProgress::UpdateFrameObjects(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026D8C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = main_flags & 0x08000010;
    object_update_stage = 1;
    bool process_objects = true;
    if (flags == 0)
    {
        if ((sint32)(sint16)play_mode == 6)
            process_objects = false;
        else
            script_suspension.UpdateTimedScripts(frame);
    }
    if (process_objects && (sint32)(sint16)play_mode != 6)
    {
        uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
        collision_state.ProcessObjectPairs(pool, frame);
        uint32 scene = r_u32(game + 0x48);
        pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
        uint32 level = level_resources.Header(scene).root;
        collision_state.ProcessTerrainObjects(pool, level, frame);
    }
    G3Function8002B9D4(game, frame);
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)game_mode != 1)
        G3Function8006EB20(game, frame);
    object_update_stage = 1;
}

void GameProgress::UpdateFrameResources(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026E48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    frame_update_stage = 1;
    G3RemoveMarkedLevelObjects(game, frame);
    frame_update_stage = 1;
}

void GameProgress::UpdateFrameSubsystem(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026D54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    frame_subsystem_stage = 1;
    G3Function800322CC(game, frame);
    frame_subsystem_stage = 1;
}

void GameProgress::UpdateVisibleStreams(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026cac, "SLUS_008.06");
    uint32 scene = r_u32(game + 0x48);
    uint32 camera = r_u32(game + 0x4c);
    stream_animation_stage = 1;
    G3AnimateVisibleStreams8005B0F0(scene, camera);
    stream_animation_stage = 1;
}

void GameProgress::ClearScriptedControls()
{
    for (uint32 index = 0; index < 2; ++index)
        scripted_controls[index].Clear();
}

void GameProgress::ClearRawControls()
{
    for (uint32 index = 0; index < 2; ++index)
        raw_controls[index].Clear();
}

void GameControllerRecord::Clear()
{
    held = 0;
    pressed = 0;
    released = 0;
    axis_x = 0;
    axis_y = 0;
}

uint32 GameProgress::DisplayTimer(uint32 minutes, uint32 seconds, uint32 ticks, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003a150, "SLUS_008.06");
    uint32 previous_ticks = this->timer_previous_ticks;
    uint32 frame = guest_stack - 0x78;
    if (ticks != previous_ticks)
    {
        uint32 game = game_progress.game_root_address;
        uint32 flags = this->game_flags;
        this->timer_previous_ticks = ticks;
        this->game_flags = flags | 0x1000000;
    }
    if ((sint32)seconds >= 60)
    {
        uint32 whole_minutes = (uint32)((sint32)seconds / 60);
        minutes += whole_minutes;
        seconds -= whole_minutes * 60;
    }
    uint32 game = game_progress.game_root_address;
    uint32 row = this->timer_display_row;
    uint32 position = 0xe6 - row * 40;
    this->timer_display_row = row + 1;
    G3Function80021A74(400);
    uint32 y = (uint32)(sint32)(sint16)(position & 0xffff);
    G3Function80022E90(0xfffffffe, y);
    char minute_digits[12];
    char rendered[32];
    int minute_length = snprintf(minute_digits, sizeof(minute_digits), "%d", (int)(sint32)minutes);
    int rendered_length = snprintf(rendered, sizeof(rendered), "%d%d", (int)(sint32)minutes, (int)(sint32)(seconds + 100));
    if (minute_length < 0 || rendered_length < 0)
        abort();
    uint32 last_field_address = frame + 0x10 + (uint32)minute_length;
    sint32 phase = (sint32)ticks % 30;
    rendered[1] = phase < 15 ? '.' : ' ';
    G3TextMeasureOperands operands;
    G3TextPrintWideNative((const uint8 *)rendered, frame + 0x10, 0, 0xffffffff, last_field_address, frame, &operands);
    if (phase < 15)
    {
        uint32 dot_y = (uint32)(sint32)(sint16)((position - 15) & 0xffff);
        G3Function80022E90(40, dot_y);
        G3TextPrintWideNative((const uint8 *)".", 0x8009db64, dot_y, operands.second_glyph, operands.third_glyph, frame, 0);
    }
    return G3Function80021A74(320);
}

uint32 GameProgress::HasSavedPosition() const
{
    FUNCTION_MARKER(0x80023a68, "SLUS_008.06");
    uint32 level = this->current_level;
    if (level - 0x17 >= 4)
        return 0;
    sint32 first = (sint32)(sint16)this->saved_position[0];
    if (first == 0)
        return 0;
    sint32 second = (sint32)(sint16)this->saved_position[1];
    return second != 0 ? 1 : 0;
}

uint32 GameProgress::ClearSavedPosition()
{
    FUNCTION_MARKER(0x80023AAC, "SLUS_008.06");
    uint32 active_game = this->game_root_address;
    this->saved_position[0] = (uint16)(0);
    this->saved_position[1] = (uint16)(0);
    this->saved_position[2] = (uint16)(0);
    return active_game;
}
