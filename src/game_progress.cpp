#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "level_code_registry.h"
#include "object_pool.h"
#include "game_progress.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "costume_state.h"
#include "voice_stream.h"
#include "psx.h"
#include "named_flag_keys.inc"

const uint16 recovery_scale_curve[recovery_scale_count] = {0, 200, 100, 300, 200, 400, 300, 500, 400, 600, 500, 700, 600, 800, 700, 4400, 3800, 4300, 3900, 4200, 4000, 4150, 4050, 4096, 4096, 4096, 4096, 4096, 4096, 4096};

GameProgress game_progress;

void GameProgress::Initialize()
{
    orbit_camera.Clear();
    camera_blend.Clear();
    timed_camera.resume_mode = 0;
    timed_camera.cinematic_flags_active = 0;
    startup_reset_word = 0;
    save_menu_reset_word = 0;
    pause_snapshot.Clear();
    pause_menu_ready = 0;
    camera_tracking_preference = 0;
    sound.master_volume = 0;
    sound.music_volume = 0;
    sound.effect_volume = 0;
    sound.voice_volume = 0;
    sound.effects_enabled = 0;
    sound.music_enabled = 0;
    sound.voice_enabled = 0;
    sound.active = 0;
    for (uint32 index = 0; index < sizeof(level_archive_base); ++index)
    {
        level_archive_base[index] = 0;
        level_drm[index] = 0;
        level_vrm[index] = 0;
        level_dat[index] = 0;
    }
    const FramePacing empty_pacing = {FramePacing::idle};
    pacing = empty_pacing;
    frame_elapsed_time = 0;
    frame_start_time = 0;
    render_stage = 0;
    clock.event = 0;
    mempack.Clear();
    player_lifecycle.asset.Clear();
    level_code_registry.Reset();
    audio_state.sound_bank.Clear();
    level_res.Clear();
    object_pool.Clear();
    collectibles.Clear();
    level_allocations.Clear();
    const LevelBindings empty_bindings = {0};
    level_bindings = empty_bindings;
    frame_buffers.Clear();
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
    path_camera.cursor.Clear();
    for (uint32 index = 0; index < 4; ++index)
    {
        nearest_path_point.component[index] = 0;
        path_distance_result.component[index] = 0;
    }
    path_camera.resource = 0;
    path_camera.radius = 0;
    ordering_bucket_count = 0;
    depth_bucket_shift = 0;
    camera_bucket_depth = 0;
    near_bucket_depth = 0;
    pal_mode = 0;
    reverse_winding = 0;
    clip_background = 0;
    proj_light_parameter = 0;
    visual_effect_update_stage = 0;
    stream_anim_stage = 0;
    frame_subsystem_stage = 0;
    scene_render_disabled = 0;
    rendered_object_count = 0;
    render_setup_val = 0;
    environment_mapping.enabled = 0;
    polygon_renderer = 0;
    prim_renderer = 0;
    terrain_renderer = 0;
    scene_renderer = 0;
    line_plane_callback = 0;
    nearest_point_callback = 0;
    tex_anim_stage = 0;
    scene_prepare_stage = 0;
    scene_render_stage = 0;
    background_render_stage = 0;
    object_render_stage = 0;
    level_effect_stage = 0;
    overlay_render_stage = 0;
    frame_service_stage = 0;
    frame_service_count = 0;
    object_update_stage = 0;
    scr_effect_stage = 0;
    ordering_table_stage = 0;
    frame_clock_stage = 0;
    object_pool_stage = 0;
    terrain_render_stage = 0;
    level_camera_stage = 0;
    frame_update_stage = 0;
    camera_stage = 0;
    player_stage = 0;
    disp_buffer = 0;
    render_buffer = 0;
    seen_sequences = 0;
    fifty_reward_claimed = 0;
    game_flags = 0;
    main_flags = 0;
    transition_effect_color.rgbc = 0;
    transition_effect_counter = 0;
    transition_effect_duration = 0;
    transition_effect_mode = 0;
    frame_auxiliary = 0;
    system_flags = 0;
    script_flags = 0;
    level_scale = 0;
    movement_step = 0;
    movement_step_high = 0;
    level_tint.rgbc = 0;
    level_entry_state = 0;
    for (uint32 index = 0; index < 16; ++index)
    {
        for (uint32 component = 0; component < 3; ++component)
        {
            camera_modes.shake_offsets[index][component] = 0;
        }
    }
    follow_camera.ClearMotion();
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        follow_camera.search.visible_point[axis] = 0;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_smoothing.target[axis] = 0;
        camera_smoothing.position[axis] = 0;
        camera_smoothing.velocity[axis] = 0;
    }
    ClearCameraOptions();
    ClearCameraOverride();
    camera_target_yaw = 0;
    camera_target_pitch = 0;
    camera_cur_yaw = 0;
    camera_cur_pitch = 0;
    camera_cur_distance = 0;
    camera_radius_max = 0;
    camera_radius_min = 0;
    camera_height_max = 0;
    camera_height_min = 0;
    camera_ox = 0;
    camera_oy = 0;
    camera_oz = 0;
    camera_endpoint_x = 0;
    camera_endpoint_y = 0;
    camera_endpoint_z = 0;
    camera_reverse = 0;
    pad_packets[0].Clear();
    pad_packets[1].Clear();
    pad_snapshot[0].Clear();
    pad_snapshot[1].Clear();
    pad_type[0] = 0;
    pad_type[1] = 0;
    pad_missing_count = 0;
    pad_auxiliary = 0;
    ClearMappedControls();
    ClearRawControls();
    ClearScriptedControls();
    pad_prev_buttons[0] = 0;
    pad_prev_buttons[1] = 0;
    replay_active = 0;
    replay_pending = 0;
    replay_auxiliary = 0;
    level_start_flag = 0;
    timer_disp_row = 0;
    level_event_count = 0;
    transition_count = 0;
    checkpoint_variant = 0;
    main_state.Clear();
    transition_remaining = 0;
    transition_duration = 0;
    transition_tint.rgbc = 0;
    transition_fade.rgbc = 0;
    for (uint32 index = 0; index < 6; ++index)
    {
        script_level_vals[index] = 0;
    }
    for (uint32 category = 0; category < 3; ++category)
    {
        level_category_counts[category] = 0;
    }
    paw_coins = 0;
    bonus_coins = 0;
    remote_count = 0;
    level_completion_flags = 0;
    level_item_count = 0;
    lives = 0;
    health_cur = 0;
    health_maximum = 0;
    cur_level = 0;
    prev_level = 0;
    sequence_level_a = 0;
    sequence_level_b = 0;
    session_mode = 0;
    transition_pending = 0;
    play_mode_low = 0;
    play_mode = 0;
    control_layout = 0;
    game_mode = 0;
    for (uint32 component = 0; component < 4; ++component)
    {
        saved_pos[component] = 0;
        target_pos[component] = 0;
    }
    ResetLevelItemMasks();
    ResetLevelMarks();
    for (uint32 index = 0; index < 4; ++index)
    {
        named_flags[index] = 0;
    }
    pad_prev_raw_buttons[0] = 0;
    pad_prev_raw_buttons[1] = 0;
    replay_input.Initialize();
    camera_modes.transition_mode = 0;
    camera_modes.mode_flags = 0;
    camera_modes.hold_frames = 0;
    camera_zoom_idx = 0;
    camera_modes.active_mode = 0;
    movement_camera_yaw = 0;
    ClearCameraShakeAndCycle();
    camera_modes.view_mode = 0;
    camera_matrices.surface_active = 0;
    ClearCameraPresets();
    camera_script_tail = 0;
    ClearCameraParameters();
    camera_modes.ClearPreviousPosition();
    ClearCameraVectors();
    camera_matrices.ClearRotationParameters();
    camera_distance_target = 0;
    path_camera.reference = 0;
    camera_target_res = 0;
    camera_matrices.primary_rot = 0;
    camera_matrices.active_rot = 0;
    camera_secondary_reference = 0;
    frustum.ClearProjectionVectors();
    ClearCameraHistory();
    ClearCameraInputTimers();
    ClearCameraBaseParameters();
    ClearCameraClipBounds();
    ClearCameraCoefficients();
    clock.Clear();
    renderer_lighting_enabled = 0;
}

void TerrainFog::Bind(uint32 allocation, uint32 bytes)
{
    if (allocation == 0 || bytes == 0 || (bytes & 1) != 0 || bytes > sizeof(samples))
        abort();
    address = allocation;
    count = bytes / sizeof(samples[0]);
}

void TerrainFog::Set(uint32 index, uint32 intensity)
{
    if (index >= count)
        abort();
    samples[index] = (sint16)intensity;
}

sint16 TerrainFog::Sample(uint32 index) const
{
    if (index >= count)
        abort();
    return samples[index];
}

uint8 GameProgress::ReadLevelMark(uint32 index) const
{
    return index < reward_level_count ? level_marks[index] : 0;
}

void GameProgress::WriteLevelMark(uint32 index, uint32 value)
{
    if (index < reward_level_count)
        level_marks[index] = (uint8)value;
}

uint32 GameProgress::ReadLevelMarkWord(uint32 index) const
{
    uint32 position = index * 4;
    return (uint32)level_marks[position] | ((uint32)level_marks[position + 1] << 8) | ((uint32)level_marks[position + 2] << 16) | ((uint32)level_marks[position + 3] << 24);
}

void GameProgress::WriteLevelMarkWord(uint32 index, uint32 value)
{
    uint32 position = index * 4;
    for (uint32 byte = 0; byte < 4; ++byte)
    {
        level_marks[position + byte] = (uint8)(value >> (byte * 8));
    }
}

void GameProgress::ResetLevelMarks()
{
    for (uint32 index = 0; index < reward_level_count; ++index)
    {
        level_marks[index] = 0;
    }
}

uint16 &GameProgress::LevelItemMask(uint32 region, uint32 level)
{
    if (region >= 2 || level >= reward_level_count)
        abort();
    return level_item_masks[region * reward_level_count + level];
}

uint16 GameProgress::ReadScriptCoinMask() const
{
    return cur_level < reward_level_count ? level_item_masks[reward_level_count + cur_level] : 0;
}

uint32 GameProgress::ReadLevelItemWord(uint32 region, uint32 index) const
{
    uint32 offset = region * reward_level_count + index * 2;
    return (uint32)level_item_masks[offset] | ((uint32)level_item_masks[offset + 1] << 16);
}

void GameProgress::WriteLevelItemWord(uint32 region, uint32 index, uint32 value)
{
    uint32 offset = region * reward_level_count + index * 2;
    level_item_masks[offset] = (uint16)value;
    level_item_masks[offset + 1] = (uint16)(value >> 16);
}

void GameProgress::ResetLevelItemMasks()
{
    for (uint32 index = 0; index < 2 * reward_level_count; ++index)
    {
        level_item_masks[index] = 0;
    }
}

void GameProgress::ResetLevelEffects(uint32 idle_sound_result)
{
    level_sound_effect.StopPlayback(idle_sound_result);
    level_sound_effect.sound = 2100;
    level_sound_effect.pitch = 4000;
    level_sound_effect.volume = 70;
    level_sound_effect.radius = 32000;
    level_sound_effect.handle = 0;
    level_sound_effect.flags = 1;
    pad_vibration.ResetEffects();
    pad_vibration.ResetMotorState();
}

LevelHeader &LevelBindings::Level() const
{
    if (level_status != ActiveLevel)
        abort();
    return level_res.Header();
}

uint32 GameProgress::AllocateLevelBuffers(LevelHeader &level, LevelReservations &reserved)
{
    FUNCTION_MARKER(0x80023850, "SLUS_008.06");
    uint32 allocation = mempack.Allocate(ObjectPool::state_bytes);
    object_pool.Clear();
    reserved.object_state = allocation;
    allocation = mempack.Allocate(ObjectPool::storage_bytes);
    reserved.object_recs = allocation;
    allocation = mempack.Allocate(LightLists::bytes);
    reserved.lights = allocation;
    mempack.Allocate(8);
    allocation = mempack.Allocate(0x11c20);
    mempack.effect_storage = allocation;
    uint32 count = 500;
    particle_trails.Reserve();
    // retain the original reservation for scratch cursors and ordering table placement
    allocation = mempack.Allocate(0x804);
    uint32 length = level.ordering_bucket_count;
    level_allocations.terrain_visibility.address = allocation;
    level_allocations.terrain_visibility.count = 0;
    ordering_bucket_count = length;
    uint32 bytes = (length + 0x80) << 3;
    uint32 shift = level.depth_bucket_shift;
    depth_bucket_shift = shift;
    allocation = mempack.Allocate(bytes);
    frame_buffers.BindOrderingTables(allocation, bytes);
    frame_buffers.ordering_tables = allocation;
    frame_buffers.active_order_table = allocation + 0x200;
    shift = level.depth_bucket_shift;
    length = ordering_bucket_count;
    bytes = (length + (uint32)(sint32(0x620) >> (shift & 31))) << 1;
    allocation = mempack.Allocate(bytes);
    level_allocations.fog.Bind(allocation, bytes);
    level.depth_buckets = allocation;
    uint32 entries = level_bindings.Level().item_count;
    collectibles.Allocate(entries);
    uint32 version = level.version;
    if (version == 2)
        count = level.n_count;
    uint32 n_bytes = ((count << 1) + count) << 2;
    // keep the reservations that determine packet page addresses and sizes
    mempack.Allocate(n_bytes);
    allocation = mempack.Allocate(count << 3);
    frame_buffers.projection.Bind(allocation, count);
    uint32 depth = mempack.depth;
    uint32 remaining = mempack.Remaining(depth);
    uint32 half = (uint32)(((sint32)remaining) / 2);
    uint32 slots = half - 12;
    if ((sint32)slots < 0)
        slots = half - 9;
    uint32 pool_bytes = (uint32)((sint32)remaining >> 1);
    pool_bytes &= 0xfffffffc;
    slots = (uint32)((sint32)slots >> 2);
    allocation = mempack.Allocate(pool_bytes);
    frame_buffers.packet_pages[0] = allocation;
    allocation = mempack.Allocate(pool_bytes);
    frame_buffers.packet_pages[1] = allocation;
    frame_buffers.packet_capacity_words = slots;
    {
#ifndef NDEBUG
        printf("pmem=%d\n", (sint32)remaining >> 1);
#endif
    }
    FrameBuffers &buffers = frame_buffers;
    buffers.BindPackets(buffers.packet_pages[0], pool_bytes * 2, depth);
    uint32 packet_page0 = buffers.packet_pages[0];
    uint32 packet_page1 = buffers.packet_pages[1];
    buffers.Page(packet_page0).end = packet_page0 + (slots << 2) + 12;
    buffers.Page(packet_page0).next = packet_page0 + 12;
    buffers.Page(packet_page1).end = packet_page1 + (slots << 2) + 12;
    buffers.Page(packet_page1).next = packet_page1 + 12;
    return packet_page1 + 12;
}

uint32 GameProgress::IntersectLinePlane(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *normal, uint32 plane)
{
    return RequireGeometryHandler(line_plane_callback, "line plane")(output, start, end, normal, plane);
}

uint32 GameProgress::FindNearestPoint(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *point)
{
    return RequireGeometryHandler(nearest_point_callback, "nearest point")(output, start, end, point);
}

void GameProgress::ClearScriptedControls()
{
    for (uint32 index = 0; index < 2; ++index)
    {
        scripted_controls[index].Clear();
    }
}

void GameProgress::ClearMappedControls()
{
    const MappedController empty = {};
    mapped_controls[0] = empty;
    mapped_controls[1] = empty;
}

void GameProgress::ClearRawControls()
{
    for (uint32 index = 0; index < 2; ++index)
    {
        raw_controls[index].Clear();
    }
}

void GameControllerRecord::Clear()
{
    held = 0;
    pressed = 0;
    released = 0;
    axis_x = 0;
    axis_y = 0;
}

uint32 GameProgress::HasSavedPosition() const
{
    FUNCTION_MARKER(0x80023a68, "SLUS_008.06");
    uint32 level = this->cur_level;
    if (level - 0x17 >= 4)
        return 0;
    sint32 saved_x = (sint32)(sint16)this->saved_pos[0];
    if (saved_x == 0)
        return 0;
    sint32 saved_y = (sint32)(sint16)this->saved_pos[1];
    return saved_y != 0 ? 1 : 0;
}

uint32 GameProgress::ClearSavedPosition()
{
    FUNCTION_MARKER(0x80023AAC, "SLUS_008.06");
    this->saved_pos[0] = (uint16)(0);
    this->saved_pos[1] = (uint16)(0);
    this->saved_pos[2] = (uint16)(0);
    return LevelBindings::root;
}

uint32 GameProgress::LoadLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80023ac8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_random.Seed(0);
    ResetLevelEffects(0);
    mempack.Push();
    LoadedArchiveFile::LoadLevelTextures(level_vrm, frame);
    mempack.Pop();
    hud.Reset();
    level_res.LoadObject(level_drm, frame);
    level_res.LoadPlacements();
    const LoadedArchiveFile &level_file = level_res.file;
    uint32 level = level_file.address;
    LevelHeader &header = level_code_registry.BindLevel(level_file, level_drm, frame);
    while (level_entry_state == 0)
    {
        WaitForArchiveRead(0xffffffff, frame);
    }
    level_bindings.level_status = LevelBindings::ActiveLevel;
    uint32 shift = header.depth_bucket_shift & 31;
    SetGteDepthScale(0x555 >> shift, 0x400 >> shift);
    if ((sint32)(sint16)session_mode == 2)
    {
        uint32 offset = header.name - level;
        if (offset > level_file.bytes - 9)
            abort();
        memcpy(level_file.data + offset, "credits_", 9);
    }
    level_bindings.Level().item_goal = 50;
    level_bindings.Level().reserved_34 = 10;
    level_bindings.Level().reserved_38 = 3;
    anim_pools.Initialize();
    LevelReservations reserved;
    AllocateLevelBuffers(header, reserved);
    ObjectState &player = player_lifecycle.default_slot.state;
    level_bindings.camera_bound = true;
    uint32 auxiliary = frame_buffers.packet_pages[0];
    script_level_vals[2] = 10000;
    script_level_vals[3] = 4000;
    level_bindings.player = &player_lifecycle.default_slot;
    frame_start_time = 0;
    game_flags = 0;
    pacing.pending = FramePacing::no_page;
    pacing.draw = FramePacing::idle;
    pacing.elapsed_fields = 0;
    pacing.disp_fields = 0;
    pacing.render_frames = 0;
    model_reflection_plane = 0;
    level_load_reset_word = 0;
    script_level_vals[1] = 0;
    transition_effect_color.b = 0;
    transition_effect_color.g = 0;
    transition_effect_color.r = 0;
    respawn_reset_word = (respawn_reset_word & 0xffff0000) | 10;
    sequence_level_a = (uint16)(0);
    frame_buffers.active_packets = auxiliary;
    sequence_level_b = (uint16)(0);
    movement_step = (uint16)(40);
    level_scale = 0x800;
    level_tint.r = (uint8)(0x60);
    level_tint.g = (uint8)(0x60);
    level_tint.b = (uint8)(0xa0);
    nearest_point_callback = &CollisionState::NearestPointOnSegment;
    uint32 mode = cur_level;
    line_plane_callback = &CollisionState::IntersectSegmentPlane;
    transition_count = 0;
    level_event_count = 0;
    intro_sequence.title_logo = 0;
    level_category_counts[0] = 0;
    level_category_counts[1] = 0;
    level_category_counts[2] = 0;
    if (mode != 27 && mode != 20)
    {
        transition_remaining = 100;
        transition_duration = 100;
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        level_load_slots[7 - i] = 0;
    }
    if ((main_flags & 0x2000) != 0)
        cur_level = (uint16)(2);
    uint32 storage = mempack.effect_storage;
    effect_pool.Reset(storage);
    particle_trails.Reset();
    object_pool.Initialize(reserved.object_state, reserved.object_recs, mempack.depth);
    if (level_bindings.Level().version != 2)
    {
        static const uint8 message[] = "\nlevel out of date - gettools, reset and rebuild\n";
        game_text_state.QueueNormalText(message, TextArguments(), 0);
        {
#ifndef NDEBUG
            printf("%s", (const char *)message);
#endif
        }
    }
    level_code_registry.LinkBehaviors(header);
    level_res.LinkLevelResources(header, frame);
    level_code_registry.StartBehaviors(header, frame);
    level_res.StartPlacements(frame);
    uint32 desc = named_res.Get(ResourceFonts);
    game_text_state.BindFont(desc);
    voice_stream.ResetPlayback();
    voice_stream.InitializeLevelVoices();
    voice_stream.ClearPauseCount();
    desc = player.render.resource;
    uint32 private_state = level_res.Resource(desc)->custom_data;
    player.render.private_data = private_state;
    player_lifecycle.InitializeForLevel(frame);
    uint32 player_flags = player.render.flags;
    uint32 private_flags = player.behavior.player.flags;
    player.render.flags = player_flags | 0x800;
    if ((private_flags & 0x2000) == 0)
    {
        memcpy(level_bindings.CostumeName(), "gex_____", 9);
    }
    if ((level_bindings.Level().flags & 2) != 0)
    {
        player.behavior.player.mode = 7;
    }
    else
    {
        object_pool.InsertPlayer();
    }
    InitializeLevelCamera(header, frame);
    sint32 distance = (sint32)frustum.far_distance;
    shift = header.depth_bucket_shift & 31;
    frustum.SetFarDistance((uint32)(distance >> 2) << shift);
    level_allocations.fog.UpdateDepthTable(header);
    uint32 red = header.far_color[0];
    uint32 green = header.far_color[1];
    uint32 blue = header.far_color[2];
    SetFarColor((sint32)red, (sint32)green, (sint32)blue);
    FrameBuffers &buffers = frame_buffers;
    buffers.background.rgbc.r = header.background_color[0];
    buffers.background.rgbc.g = header.background_color[1];
    blue = header.background_color[2];
    POLY_F4 &transition = buffers.effects.transition;
    transition.tag = (transition.tag & 0xffffff) | 0x05000000;
    transition.rgbc.code = 0x28;
    buffers.background.rgbc.b = (uint8)blue;
    transition.rgbc.r = header.background_color[0];
    transition.rgbc.g = header.background_color[1];
    blue = header.background_color[2];
    POLY_F3 &lower = buffers.effects.flash[0];
    POLY_F3 &upper = buffers.effects.flash[1];
    upper.p[2].y = 240;
    lower.p[1].y = 240;
    lower.p[2].y = 240;
    upper.p[1].x = 512;
    upper.p[2].x = 512;
    lower.p[1].x = 512;
    upper.p[0].x = 0;
    upper.p[0].y = 0;
    upper.p[1].y = 0;
    lower.p[0].x = 0;
    lower.p[0].y = 0;
    lower.p[2].x = 0;
    upper.tag = (upper.tag & 0xffffff) | 0x04000000;
    upper.rgbc.code = 0x20;
    lower.tag = (lower.tag & 0xffffff) | 0x04000000;
    lower.rgbc.code = 0x20;
    upper.rgbc.r = 255;
    upper.rgbc.g = 255;
    upper.rgbc.b = 255;
    transition.rgbc.b = (uint8)blue;
    lower.rgbc.r = 255;
    lower.rgbc.g = 255;
    lower.rgbc.b = 255;
    level_allocations.lights.Initialize(reserved.lights, mempack.depth);
    SetLevelAmbientColor(header);
    uint32 level_parameter = header.level_parameter;
    scene_render_disabled = 0;
    scene_reset_word = 0;
    adjusted_level_parameter = level_parameter + 8;
    script_suspension.ResetForLevel();
    script_suspension.ResetScriptAuxiliaryVariables();
    transition_effect_mode = (uint16)(0);
    transition_effect_counter = (uint16)(30);
    transition_effect_duration = (uint16)(30);
    mode = cur_level;
    if (mode - 11 < 5)
        script_suspension.variables[63] = checkpoint_variant;
    mode = cur_level;
    if (mode - 11 < 5 || mode - 20 < 3 || mode >= 23)
        level_entry_state = 0xffffffff;
    mode = cur_level;
    if (mode == 27)
    {
        intro_sequence.Reset();
        pad_vibration.DisableVibration();
    }
    sint32 start = (sint32)level_entry_state;
    uint32 sequence = 0;
    if (start > 0)
    {
        if (start <= 3)
            sequence = header.entry_scripts[start - 1];
        else
        {
            // a script can replace the menu selection with a different word index
            uint32 offset = (uint32)offsetof(LevelHeader, entry_scripts) + ((uint32)start - 1) * 4;
            if (offset > level_file.bytes - 4)
                abort();
            memcpy(&sequence, level_file.data + offset, sizeof(sequence));
        }
    }
    if (sequence == 0)
        sequence = header.start_script;
    if (sequence != 0)
    {
        script_suspension.RunObjectScript(level_bindings.player, sequence + 4, frame);
    }
    game_progress.ClearControllerAuxiliary();
    uint32 res_name = header.cold_model_name;
    uint32 resource = level_res.FindByOptionalName(res_name);
    uint32 cold = level_res.FindByName((const uint8 *)"cold____");
    if (resource != 0 && cold != 0)
        level_res.Resource(cold)->models = level_res.Resource(resource)->models;
    if ((level_bindings.Level().flags & 4) != 0)
    {
        for (uint32 i = 1; i < 12; ++i)
        {
            hud.Disable(i);
        }
        if (cur_level == 255)
            hud.Disable(0);
    }
    if (HasSavedPosition() != 0)
        ClearSavedPosition();
    if (cur_level != 27)
        game_progress.SetCameraBypass(1, 27);
    game_random.Seed(0);
    if (secondary_rng_reset_flag != 0 || replay_active != 0)
        secondary_game_random.Seed(0);
    uint32 flags = system_flags;
    system_flags = flags & 0xfffeffff;
    mode = cur_level;
    uint32 result = mode - 11 < 5 ? 1 : 0;
    if (result != 0)
        result = voice_stream.Request(0x122, 1);
    return result;
}

uint32 GameProgress::RestartLevel(uint32 idle_sound_result, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80024254, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ResetLevelEffects(idle_sound_result);
    audio_state.ResetLevelReverbAndAudio();
    voice_stream.default_key = (uint16)(0xffffffff);
    voice_stream.override_vals[0] = (uint16)(0xffffffff);
    ObjectSlot *player = &player_lifecycle.default_slot;
    player_lifecycle.ResetForLevel(player, level_bindings.Level());
    ResetCameraState(frame);
    sint32 distance = (sint32)frustum.far_distance;
    uint32 shift = level_bindings.Level().depth_bucket_shift;
    uint32 scaled_distance = (uint32)(distance >> 2) << (shift & 31);
    frustum.SetFarDistance(scaled_distance);
    ObjectPool::ForLevel().DestroyNonPlayerObjects(frame);
    LevelPlacement::ResetFlags();
    level_category_counts[0] = 0;
    level_category_counts[1] = 0;
    level_category_counts[2] = 0;
    sint32 count = (sint32)level_bindings.Level().placement_count;
    for (sint32 index = 0; index < count; ++index)
    {
        LevelPlacement &placement = level_res.PlacementAt(index);
        if (placement.resource == 0)
            continue;
        uint32 original_flags = placement.flags;
        placement.flags = original_flags & 0xfffffe7f;
        for (uint32 kind = 0; kind < 3; ++kind)
        {
            uint32 desc = placement.resource;
            const uint8 *name = level_res.Name(level_res.Resource(desc)->name);
            const uint8 *candidate = level_res.Name(level_bindings.Level().category_names[kind]);
            if (memcmp(name, candidate, 8) != 0)
                continue;
            uint32 flags = kind == 0 ? original_flags : placement.flags;
            if ((flags & 0x10) == 0)
                continue;
            uint32 total = level_category_counts[kind];
            level_category_counts[kind] = total + 1;
            break;
        }
    }
    level_code_registry.StopBehaviors(level_bindings.Level(), frame);
    level_res.ResetPlacements(frame);
    uint32 flags = game_flags;
    player = &player_lifecycle.default_slot;
    game_flags = flags & 0xfffff9ff;
    player->state.render.event_flags = player->state.render.event_flags & 0xfdffffff;
    transition_remaining = 80;
    transition_duration = 80;
    flags = game_flags;
    scene_render_disabled = 0;
    game_flags = flags & 0xffffefff;
    level_bindings.Level().ResetScriptCounters(flags & 0xffffefff);
    script_suspension.ResetForLevel();
    uint32 sequence = level_bindings.Level().start_script;
    if (sequence != 0)
    {
        player = &player_lifecycle.default_slot;
        script_suspension.RunObjectScript(player, sequence + 4, frame);
    }
    uint32 mode = cur_level;
    uint32 saved = health_maximum;
    health_cur = (uint16)(saved);
    if (mode - 20 >= 3)
    {
        hud.Show(1, level_item_count);
        hud.Show(2, bonus_coins);
        hud.Show(4, paw_coins);
        hud.Show(3, remote_count);
    }
    shift = level_bindings.Level().depth_bucket_shift & 31;
    SetGteDepthScale(0x555 >> shift, 0x400 >> shift);
    player = &player_lifecycle.default_slot;
    uint32 result = player->state.behavior.player.flags & 0x2000;
    if (result == 0)
        result = costume_state.Apply(player, level_bindings.CostumeName(), frame);
    return game_progress.SetCameraBypass(1, result);
}

void GameProgress::UpdateLevelTransition()
{
    FUNCTION_MARKER(0x80025BA8, "SLUS_008.06");
    bool active = (sint32)transition_remaining >= 2;
    if (active && game_progress.camera_modes.InCinematicMode() != 0)
        active = cur_level == 20 || cur_level == 21;
    if (!active)
    {
        if (transition_remaining == 1)
        {
            ObjectRenderState &actor = ObjectSlot::Checked(level_bindings.player).state.render;
            actor.flags &= 0xfffffeff;
            actor.event_flags &= 0xffffff7f;
            actor.event_flags &= 0xfffffeff;
            actor.event_flags |= 0x40;
            uint32 completed = transition_count;
            transition_remaining = 0;
            ++completed;
            transition_count = completed;
            game_progress.SetCameraBypass(0, completed);
        }
        return;
    }
    ObjectRenderState &actor = ObjectSlot::Checked(level_bindings.player).state.render;
    uint32 duration = transition_duration;
    if (duration == 99)
    {
        actor.flags |= 0x800;
        player_lifecycle.asset.runtime.jump.damage_timer = 0;
        transition_remaining = 0;
        return;
    }
    actor.flags |= 0x100;
    ObjectRenderState &player = player_lifecycle.default_slot.state.render;
    player.event_flags |= 0x180;
    uint32 current = transition_remaining;
    if (current == duration)
    {
        actor.event_flags &= 0xffffffbf;
        actor.flags &= 0xfffff7ff;
        player_lifecycle.asset.runtime.jump.damage_timer = 0;
        player_lifecycle.asset.runtime.models.look_yaw = 0;
    }
    if ((sint32)transition_remaining >= 31)
    {
        uint16 center[3];
        center[0] = (uint16)player.pose.pos.xyz.x;
        center[1] = (uint16)player.pose.pos.xyz.y;
        center[2] = (uint16)((uint16)player.pose.pos.xyz.z + 0x80);
        sint32 count = (sint32)transition_remaining;
        SpawnTransitionParticles((uint32)(count / 10), 0x80, center, 0x80);
        if ((game_flags & 0x10000) == 0 && audio_state.IsEffectPlaying(0x81c) == 0)
            audio_state.PlayEffect(0x81c, 0x5c, 0x40, 0xfffffed4);
    }
    duration = transition_duration;
    current = transition_remaining;
    if ((sint32)current < 10)
    {
        ObjectRenderState &target = ObjectSlot::Checked(level_bindings.player).state.render;
        target.event_flags &= 0xffffff7f;
        target.event_flags &= 0xfffffeff;
    }
    else
    {
        uint32 phase = (sint32)(duration - 10) < (sint32)current ? duration - 10 : current;
        phase -= 10;
        uint32 half = (uint32)((sint32)(duration - 20) / 2);
        sint32 distance = (sint32)(phase - half);
        uint32 amount = distance >= 0 ? half - (uint32)distance : phase;
        uint32 numerator = (amount << 8) - amount;
        uint32 green;
        if (half == 0)
            green = (sint32)numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == 0x80000000 && half == 0xffffffff)
            green = 0x80000000;
        else
            green = (uint32)((sint32)numerator / (sint32)half);
        current = transition_remaining;
        amount = half - current;
        numerator = (amount << 8) - amount;
        uint32 alpha;
        if (half == 0)
            alpha = (sint32)numerator < 0 ? 1 : 0xffffffff;
        else if (numerator == 0x80000000 && half == 0xffffffff)
            alpha = 0x80000000;
        else
            alpha = (uint32)((sint32)numerator / (sint32)half);
        transition_tint.r = (uint8)(0);
        transition_tint.b = (uint8)(0);
        transition_tint.g = (uint8)(green);
        transition_fade.r = (uint8)((sint32)alpha < 0 ? 0 : alpha);
        uint32 value = transition_fade.r;
        transition_fade.g = (uint8)(value);
        transition_fade.b = (uint8)(value);
    }
    if (cur_level - 23u >= 4 && transition_count == 0 && replay_active == 0)
    {
        const LevelDescriptor *level = LevelDescriptor::Find((uint8)cur_level);
        if (level && level->completion_voice_key != -1)
        {
            current = transition_remaining;
            if (current == 10)
                voice_stream.Request((uint32)(sint32)level->completion_voice_key, 0);
            else if (current == 6 && voice_stream.phase != 0)
                transition_remaining = 8;
        }
    }
    if ((sint32)(sint16)play_mode == 0)
    {
        current = transition_remaining;
        uint32 next = current - 1;
        transition_remaining = next;
        if ((sint32)next >= 4)
            transition_remaining = current - 2;
    }
    if ((raw_controls[0].pressed & 0x4080) != 0)
        transition_remaining = 1;
}

void GameProgress::InitializeRenderCallbacks()
{
    FUNCTION_MARKER(0x80025FC4, "SLUS_008.06");
    render_setup_val = 0xcd;
    polygon_renderer = &LevelModel::RenderModelPolygons;
    prim_renderer = &LevelModel::RenderClippedModelFaces;
    terrain_renderer = &TerrainVisibility::RenderTerrainModels;
    scene_renderer = &LevelHeader::RenderSceneMesh;
    line_plane_callback = &CollisionState::IntersectSegmentPlane;
    nearest_point_callback = &CollisionState::NearestPointOnSegment;
}

void GameProgress::PrepareFrameScene()
{
    FUNCTION_MARKER(0x80026090, "SLUS_008.06");
    LightLists &lights = LightLists::ForLevel();
    scene_prepare_stage = 1;
    BeforeFrameLighting();
    lights.frame_word = 0;
    lights.UpdateVisible();
    lights.ApplyToObjects(ObjectPool::ForLevel());
    AfterFrameLighting();
    scene_prepare_stage = 1;
}

void GameProgress::RenderFrameService(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026128, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    QueueFrameOverlay(frame);
    game_text_state.Render();
    uint32 value = frame_service_stage;
    frame_service_count = value + 1;
}

void GameProgress::RenderFrameScene()
{
    FUNCTION_MARKER(0x80026190, "SLUS_008.06");
    const LevelHeader &scene = game_progress.level_bindings.Level();
    uint32 disabled = scene_render_disabled;
    scene_render_stage = 1;
    uint32 value = scene.fog_near;
    near_bucket_depth = value;
    if (disabled == 0)
    {
        PacketPage &page = frame_buffers.Page(frame_buffers.active_packets);
        uint32 order_table = frame_buffers.active_order_table;
        (void)(scene.*RequireGeometryHandler(scene_renderer, "scene renderer"))(page, order_table);
    }
    scene_render_stage = 1;
}

void GameProgress::RenderFrameObjects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800261F0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    background_render_stage = 1;
    const LevelHeader &header = game_progress.level_bindings.Level();
    uint32 red = header.background_far_color[0];
    uint32 green = header.background_far_color[1];
    uint32 blue = header.background_far_color[2];
    uint32 order_table = frame_buffers.active_order_table;
    SetFarColor(red, green, blue);
    DrawActiveObjects(order_table, frame);
    red = header.far_color[0];
    green = header.far_color[1];
    blue = header.far_color[2];
    SetFarColor(red, green, blue);
    background_render_stage = 1;
    object_render_stage = 1;
    ObjectPool::ForLevel().CullDistantObjects(frame);
    object_render_stage = 1;
}

void GameProgress::PrepareFrameLevel()
{
    FUNCTION_MARKER(0x80026280, "SLUS_008.06");
    uint32 level = game_progress.level_bindings.Level().root;
    level_camera_stage = 1;
    level_allocations.terrain_visibility.CollectVisibleTerrain(level);
    level_camera_stage = 1;
}

void GameProgress::RenderFrameTerrain()
{
    FUNCTION_MARKER(0x800262C8, "SLUS_008.06");
    const LevelHeader &scene = level_bindings.Level();
    terrain_render_stage = 1;
    uint32 shift = depth_bucket_shift;
    sint32 depth = (sint32)frustum.far_distance;
    depth >>= shift & 31;
    camera_bucket_depth = depth;
    sint32 limit = (sint32)scene.ordering_bucket_count;
    uint32 order_table = frame_buffers.active_order_table;
    if (limit < depth)
        camera_bucket_depth = limit;
    if ((game_flags & 0x200) == 0)
    {
        const TerrainVisibility &context = level_allocations.terrain_visibility;
        uint32 packets = frame_buffers.active_packets;
        uint32 result = (context.*RequireGeometryHandler(terrain_renderer, "terrain render"))(scene, camera_matrices.projection, packets, order_table);
        packets = frame_buffers.active_packets;
        frame_buffers.Page(packets).next = result;
    }
    terrain_render_stage = 1;
}

void GameProgress::RenderFrameLevelEffects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026384, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    LightLists &lights = LightLists::ForLevel();
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    level_effect_stage = 1;
    lights.ActivateVisibleObjects(terrain, frame);
    level_effect_stage = 1;
}

void GameProgress::RenderFrameOverlay(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800263CC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = game_flags;
    uint32 order_table = frame_buffers.active_order_table;
    overlay_render_stage = 1;
    if ((flags & 0x1000) == 0)
    {
        effect_pool.Draw(order_table, frame);
        particle_trails.Draw(order_table);
    }
    overlay_render_stage = 1;
}

void GameProgress::RenderFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800265AC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    InitializeRenderCallbacks();
    if ((sint32)(sint16)play_mode == 6)
    {
        RenderFrameService(frame);
        LinkBackgroundPacket();
    }
    else
    {
        AnimateFrameTextures();
        PrepareFrameScene();
        frame_buffers.UseOverlayBuckets();
        RenderFrameService(frame);
        frame_buffers.RestoreSceneBuckets();
        RenderFrameTransition();
        RenderFrameScene();
        RenderFrameObjects(frame);
        PrepareFrameLevel();
        RenderFrameTerrain();
        RenderFrameLevelEffects(frame);
        RenderFrameOverlay(frame);
        AfterFrameOverlay();
        UpdateLevelTransition();
        LinkBackgroundPacket();
        RenderFrameScreenEffect();
    }
    render_stage = 1;
}

uint32 GameProgress::RestartLevelIfRequested(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002690C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = game_flags;
    if ((flags & 0x40000) == 0)
        return 0xfffb0000;
    flags &= 0xfffbffff;
    game_flags = flags;
    return RestartLevel(flags, frame);
}

void GameProgress::UpdateFrameClock()
{
    FUNCTION_MARKER(0x80026948, "SLUS_008.06");
    uint32 timestamp = frame_start_time;
    uint32 elapsed = this->clock.ElapsedDrawTime(timestamp);
    frame_elapsed_time = elapsed;
    uint32 low = ReadGameRootCounter(0xf2000000);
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
    frame_buffers.ClearOrderingTable(&frame_buffers.Bucket(table, count), count);
    ordering_table_stage = 1;
}

void GameProgress::UpdateFrameVisualEffects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026C54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 mode = (sint32)(sint16)play_mode;
    visual_effect_update_stage = 1;
    if (mode != 6)
    {
        effect_pool.Update(frame);
        particle_trails.UpdateEmitters();
    }
    visual_effect_update_stage = 1;
}

void GameProgress::UpdateFrameObjectPool(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026CEC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const ObjectPool &pool = ObjectPool::ForLevel();
    object_pool_stage = 1;
    pool.UpdateActiveObjects(frame);
    ObjectPool::ForLevel().RemoveMarkedLevelObjects(frame);
    if ((player_lifecycle.default_slot.state.render.render_flags & 1) == 0)
        player_lifecycle.default_slot.state.render.surface.SetFace(0);
    object_pool_stage = 1;
}

void GameProgress::UpdateFrameSubsystem()
{
    FUNCTION_MARKER(0x80026D54, "SLUS_008.06");
    frame_subsystem_stage = 1;
    frame_buffers.BuildObjectMatrices();
    frame_subsystem_stage = 1;
}

void GameProgress::UpdateFrameObjects(uint32 guest_stack)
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
        col_state.ProcessObjectPairs(ObjectPool::ForLevel(), frame);
        const ObjectPool &pool = ObjectPool::ForLevel();
        uint32 level = game_progress.level_bindings.Level().root;
        col_state.ProcessTerrainObjects(pool, level, frame);
    }
    col_state.UpdateGroundContacts(frame);
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)game_mode != 1)
        player_lifecycle.UpdatePlayerGroundState(frame);
    object_update_stage = 1;
}

void GameProgress::UpdateFrameResources(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026E48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    frame_update_stage = 1;
    ObjectPool::ForLevel().RemoveMarkedLevelObjects(frame);
    frame_update_stage = 1;
}

uint32 GameProgress::UpdateFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026F28, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    BeforeFrameUpdate();
    RestartLevelIfRequested(frame);
    UpdateFrameClock();
    frame_buffers.BeginFrame();
    uint32 flags = game_flags & 0xfeffffff;
    uint32 buffer_idx = render_buffer;
    frame_auxiliary = 0;
    game_flags = flags;
    render_buffer = 1u - buffer_idx;
    ClearScriptedControls();
    player_lifecycle.ProcessPendingMovementAndSequence(frame);
    game_progress.HandleMenuButtons();
    PrepareOrderingTable();
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)session_mode == 0)
    {
        timer_disp_row = 0;
        collectibles.ActivateNearby(frame);
        player_lifecycle.RunPlayerStage(frame);
        UpdateFrameVisualEffects(frame);
        UpdateVisibleStreams();
        UpdateFrameObjectPool(frame);
        voice_stream.UpdateAmbientVoices();
    }
    UpdateFrameSubsystem();
    if ((sint32)(sint16)play_mode != 6 && (sint32)(sint16)session_mode == 0)
    {
        UpdateFrameObjects(frame);
        ObjectPool::ForLevel().CaptureObjectPoses();
        UpdateFrameResources(frame);
        UpdateCameraMatrices(frame);
    }
    game_progress.RunFrameServices(frame);
    intro_sequence.Update(frame);
    AfterIntroUpdate();
    game_progress.ConsumePendingTransition();
    if ((sint32)(sint16)session_mode == 0)
        PresentFrame(frame);
    else
    {
        game_text_state.RestoreQueue();
        render_buffer = 1u - render_buffer;
    }
    AfterFramePresentation();
    uint32 count = pacing.render_frames;
    flags = main_flags & 0xf7ffffff;
    pacing.render_frames = count + 1;
    main_flags = flags;
    pad_vibration.Update();
    uint32 request = game_flags & 0x1000000;
    uint32 result = level_sound_effect.UpdatePlayback(0, request);
    if (result != 0)
    {
        sint32 value = (sint16)level_sound_effect.pitch;
        level_sound_effect.pitch = value == 4000 ? 6000 : 4000;
        result = 6000;
    }
    return result;
}

uint32 GameProgress::SetNamedFlag(GameProgress *game, const uint8 *name, uint32 enabled)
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
                uint32 result = (game ? LevelBindings::root : 0) + ((index >> 5) << 2);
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

uint32 GameProgress::ReadNamedFlag(const uint8 *name, uint32 *val_pointer, uint32 *matched_idx)
{
    FUNCTION_MARKER(0x8002786c, "SLUS_008.06");
    *val_pointer = 0;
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
                *val_pointer = flags & bit;
                if (matched_idx != 0)
                    *matched_idx = index;
                return 1;
            }
        }
        ++index;
    } while (index < 0x27);
    if (matched_idx != 0)
        *matched_idx = index;
    return 0;
}

uint32 GameProgress::SelectTransitionSequence()
{
    FUNCTION_MARKER(0x8002DFD8, "SLUS_008.06");
    if (main_state.movie_pending != 0)
    {
        main_state.movie_pending = 0;
        main_state.current = 6;
        return 6;
    }
    main_state.movie_idx = 0xffffffff;
    if ((uint16)((uint32)replay_active | ((uint32)replay_pending << 8)) != 0)
        return 0x1b;
    uint32 level = prev_level;
    bool sel = false;
    if (level == 0x1b && (sint32)(sint16)sequence_level_a != (sint32)level)
    {
        main_state.movie_idx = 1;
        sel = true;
    }
    if (!sel)
    {
        level = prev_level;
        if (level < 0x0b)
        {
            level = prev_level;
            if (ReadLevelMark(level) != 0)
            {
                main_state.movie_idx = level + 3;
                sel = true;
            }
        }
    }
    if (!sel)
    {
        level = prev_level;
        if (level - 0x14 < 3)
        {
            level = prev_level;
            uint32 flags = level_completion_flags;
            if ((flags & (1u << (level & 31))) != 0)
            {
                main_state.movie_idx = level - 6;
                sel = true;
            }
        }
    }
    if (!sel)
    {
        sint32 previous = (sint32)(sint16)sequence_level_a;
        if (previous == 0x13)
            main_state.movie_idx = 0x11;
        else if (previous == 0x11)
            main_state.movie_idx = 0x12;
        else if (previous == 0x10)
            main_state.movie_idx = 0x13;
        else if (previous == 0x1b)
        {
            main_state.movie_idx = 0x16;
            sequence_level_a = (uint16)(previous);
        }
    }
    uint32 selection = main_state.movie_idx;
    if (selection == 0xffffffff)
        return 0xffffffff;
    uint32 previous = main_state.prev_movie;
    if (selection == previous)
        return previous;
    uint32 seen = seen_sequences;
    if ((seen & (1u << (selection & 31))) != 0)
        return 6;
    selection = main_state.movie_idx;
    main_state.current = 6;
    if (selection == 0x10)
        return 0x10;
    seen = seen_sequences;
    seen_sequences = seen | (1u << (selection & 31));
    selection = main_state.movie_idx;
    main_state.prev_movie = selection;
    return selection;
}

uint32 GameProgress::DisplayTimer(uint32 minutes, uint32 seconds, uint32 ticks)
{
    FUNCTION_MARKER(0x8003a150, "SLUS_008.06");
    uint32 prev_ticks = this->timer_prev_ticks;
    if (ticks != prev_ticks)
    {
        uint32 flags = this->game_flags;
        this->timer_prev_ticks = ticks;
        this->game_flags = flags | 0x1000000;
    }
    if ((sint32)seconds >= 60)
    {
        uint32 whole_minutes = (uint32)((sint32)seconds / 60);
        minutes += whole_minutes;
        seconds -= whole_minutes * 60;
    }
    uint32 row = this->timer_disp_row;
    uint32 position = 0xe6 - row * 40;
    this->timer_disp_row = row + 1;
    game_text_state.QueueLargeDepth(400);
    uint32 y = (uint32)(sint32)(sint16)(position & 0xffff);
    game_text_state.SetLargePosition(0xfffffffe, y);
    char rendered[32];
    int rendered_len = snprintf(rendered, sizeof(rendered), "%d%d", (int)(sint32)minutes, (int)(sint32)(seconds + 100));
    if (rendered_len < 0 || (size_t)rendered_len >= sizeof(rendered))
        abort();
    sint32 phase = (sint32)ticks % 30;
    rendered[1] = phase < 15 ? '.' : ' ';
    game_text_state.QueueFormattedText((const uint8 *)rendered, LargeText, TextArguments(), 0);
    if (phase < 15)
    {
        uint32 dot_y = (uint32)(sint32)(sint16)((position - 15) & 0xffff);
        game_text_state.SetLargePosition(40, dot_y);
        game_text_state.QueueFormattedText((const uint8 *)".", LargeText, TextArguments(), 0);
    }
    return game_text_state.QueueLargeDepth(320);
}

uint32 GameProgress::ScriptCameraButtons() const
{
    FUNCTION_MARKER(0x8004dc44, "SLUS_008.06");
    uint32 flags = camera_control_flags;
    if ((flags & 1) == 0)
        return 0;
    return raw_controls[0].held & 0x300;
}
