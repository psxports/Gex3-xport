#include "xport.h"
#include "psx.h"
#include "game_functions.h"

struct FrameCounter
{
    const char *label;
    uint32 GameProgress::*value;
};

static const FrameCounter frame_counters[21] =
{
    { "total", &GameProgress::frame_elapsed_time },
    { "inst draw", &GameProgress::background_render_stage },
    { "terrain drw", &GameProgress::terrain_render_stage },
    { "collision", &GameProgress::object_update_stage },
    { "transfrms", &GameProgress::frame_subsystem_stage },
    { "camera", &GameProgress::camera_stage },
    { "player", &GameProgress::player_stage },
    { "fx calc", &GameProgress::visual_effect_update_stage },
    { "inst script", &GameProgress::object_pool_stage },
    { "bg draw", &GameProgress::scene_render_stage },
    { "bsp", &GameProgress::level_camera_stage },
    { "intros", &GameProgress::level_effect_stage },
    { "fx draw", &GameProgress::overlay_render_stage },
    { "debug", &GameProgress::frame_service_count },
    { "icln", &GameProgress::frame_update_stage },
    { "icl2", &GameProgress::object_render_stage },
    { "vm", &GameProgress::stream_animation_stage },
    { "anit", &GameProgress::texture_animation_stage },
    { "light", &GameProgress::scene_prepare_stage },
    { "waterfx", &GameProgress::screen_effect_stage },
    { "clear ot", &GameProgress::ordering_table_stage },
};

void GameProgress::InitializeFrameDiagnostics()
{
    for (uint32 index = 0; index < 21; ++index)
    {
        frame_snapshots[index] = 0xffffffff;
    }
}

uint32 G3AudioState::SnapshotVoiceStatus(uint8 (&output)[24])
{
    FUNCTION_MARKER(0x80049778, "SLUS_008.06");
    const G3AudioMixer &mix = Mixer();
    for (uint32 index = 0; index < 24; ++index)
    {
        output[index] = mix.status[index];
    }
    return buffer_address;
}

const G3AudioVoice *G3AudioState::VoiceRecord(uint32 voice)
{
    FUNCTION_MARKER(0x800497ec, "SLUS_008.06");
    return &Mixer().voices[voice & 0xffff];
}

uint32 GameProgress::DrawFrameDiagnostics(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011fa0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    G3TextMeasureOperands operands = {};
    if ((main_flags & 0x04000004) != 0)
    {
        PrintDiagnostic("$", operands);
        operands.third_glyph = game;
        if ((main_flags & 4) != 0)
        {
            uint32 idle = display_wait_time;
            if (idle != 0)
            {
                uint32 numerator = idle * 100;
                sint64 product = (sint64)(sint32)numerator * 0x7dd493ad;
                operands.third_glyph = (uint32)((uint64)product >> 32);
                operands.first_glyph = (uint32)((sint32)numerator / 33333);
                PrintDiagnostic(" idle %d pct\n", operands);
            }
            else
                PrintDiagnostic(" idle zero\n", operands);
            operands.third_glyph = game;
            operands.first_glyph = draw_elapsed_time;
            PrintDiagnostic(" draw %d\n", operands);
            operands.third_glyph = game;
            operands.first_glyph = render_stage;
            PrintDiagnostic(" calc %d\n", operands);
            operands.first_glyph = mempack.last_allocation_size;
            PrintDiagnostic(" pmem %d\n", operands);
            operands.third_glyph = game;
            operands.first_glyph = frame_buffers.used_packet_bytes;
            PrintDiagnostic(" used %d\n", operands);
            operands.third_glyph = game;
        }
        if ((main_flags & 0x04000000) != 0)
        {
            uint32 player = player_lifecycle.object_address;
            operands.first_glyph = (uint32)r_s16(player + 0x58);
            PrintDiagnostic(" gexx %d\n", operands);
            player = player_lifecycle.object_address;
            operands.first_glyph = (uint32)r_s16(player + 0x5a);
            PrintDiagnostic(" gexy %d\n", operands);
            player = player_lifecycle.object_address;
            operands.first_glyph = (uint32)r_s16(player + 0x5c);
            PrintDiagnostic(" gexz %d\n", operands);
        }
    }
    if ((main_flags & 0x02000000) != 0)
    {
        PrintDiagnostic("$\n\n\n\n\n\n\n\n\n\n", operands);
        operands.third_glyph = game;
        uint32 scene = r_u32(operands.third_glyph + 0x48);
        operands.first_glyph = level_resources.Header(scene).fog_near;
        PrintDiagnostic(" fogn %d\n", operands);
        operands.third_glyph = game;
        scene = r_u32(operands.third_glyph + 0x48);
        operands.first_glyph = level_resources.Header(scene).fog_far;
        PrintDiagnostic(" fogf %d\n", operands);
        operands.third_glyph = game;
        uint32 camera = r_u32(operands.third_glyph + 0x4c);
        operands.first_glyph = r_u32(camera + 0x88);
        PrintDiagnostic(" farp %d\n", operands);
        operands.third_glyph = game;
        scene = r_u32(operands.third_glyph + 0x48);
        operands.second_glyph = r_u32(operands.third_glyph + 8);
        operands.first_glyph = level_resources.Header(scene).blend;
        PrintDiagnostic(" blnd %d %d\n", operands);
        operands.third_glyph = game;
        uint32 buckets = ordering_bucket_count;
        uint32 shift = depth_bucket_shift;
        operands.first_glyph = buckets << (shift & 31);
        PrintDiagnostic(" otsz %d\n", operands);
        operands.third_glyph = game;
        operands.first_glyph = depth_bucket_shift;
        PrintDiagnostic(" otsh %d\n", operands);
    }
    if ((main_flags & 0x10000000) != 0)
    {
        PrintDiagnostic("$@QE\n", operands);
        uint32 index = 0;
        do
        {
            uint32 queued = audio_state.ReadSequenceVariable(index & 0xffff);
            operands.first_glyph = (uint32)(sint16)index;
            operands.second_glyph = queued & 0xffff;
            PrintDiagnostic("  v%d=%d\n", operands);
            ++index;
        } while ((sint16)index < 16);
    }
    if ((main_flags & 0x20000000) != 0)
    {
        uint8 voice_status[24];
        audio_state.SnapshotVoiceStatus(voice_status);
        for (uint32 group = 0; group < 2; ++group)
        {
            for (uint32 page = 0; page < 3; ++page)
            {
                PrintDiagnostic("$", operands);
                if (group == 1)
                    PrintDiagnostic("\n\n\n\n\n\n\n\n\n", operands);
                if (page == 1)
                    PrintDiagnostic("                     ", operands);
                if (page == 2)
                    PrintDiagnostic("                                          ", operands);
                PrintDiagnostic(group != 0 ? "    sl   chn   nte \n" : "    id   pri   vol \n", operands);
                for (uint32 row = 0; row < 4; ++row)
                {
                    PrintDiagnostic("$", operands);
                    PrintDiagnostic(group != 0 ? "\n\n\n\n\n\n\n\n\n\n" : "\n", operands);
                    for (uint32 column = 0; column < 8; ++column)
                    {
                        PrintDiagnostic(" ", operands);
                        if (page == 1)
                            PrintDiagnostic("                     ", operands);
                        if (page == 2)
                            PrintDiagnostic("                                          ", operands);
                        if (row == 1)
                            PrintDiagnostic("   ", operands);
                        operands.third_glyph = 3;
                        if (row == 2)
                        {
                            PrintDiagnostic("        ", operands);
                            operands.third_glyph = 3;
                        }
                        if (row == 3)
                            PrintDiagnostic("              ", operands);
                        uint32 index = column + (page << 3);
                        const G3AudioVoice *voice = audio_state.VoiceRecord(index & 0xffff);
                        uint32 active = voice_status[index];
                        bool visible = active != 0;
                        if (visible)
                        {
                            uint32 owner = voice->handle;
                            visible = group == 0 ? owner != 0 : owner == 0;
                        }
                        if (!visible)
                            PrintDiagnostic(".", operands);
                        else
                        {
                            if (row == 0)
                            {
                                operands.first_glyph = voice_status[index];
                                PrintDiagnostic("%d", operands);
                            }
                            if (row == 1)
                            {
                                operands.first_glyph = group == 0 ? (uint16)voice->handle : voice->owner >> 4;
                                PrintDiagnostic("%x", operands);
                            }
                            operands.third_glyph = 3;
                            if (row == 2)
                            {
                                operands.first_glyph = group == 0 ? voice->priority : voice->owner & 15;
                                PrintDiagnostic("%d", operands);
                                operands.third_glyph = 3;
                            }
                            if (row == 3)
                            {
                                operands.first_glyph = group == 0 ? voice->volume : voice->note;
                                PrintDiagnostic("%d", operands);
                            }
                        }
                        PrintDiagnostic("\n", operands);
                    }
                }
            }
        }
    }
    if ((main_flags & 0x04000006) == 2)
    {
        PrintDiagnostic("$@NY\n", operands);
        for (uint32 group = 0; group < 2; ++group)
        {
            uint32 start = group == 0 ? 0 : 11;
            uint32 limit = group == 0 ? 11 : 21;
            operands.third_glyph = limit;
            PrintDiagnostic("$\n\t", operands);
            operands.third_glyph = limit;
            for (uint32 index = start; index < limit; ++index)
            {
                if (group == 1)
                    PrintDiagnostic("\t\t\t\t\t\t  ", operands);
                PrintDiagnostic(frame_counters[index].label, operands);
                PrintDiagnostic("\n\t", operands);
                operands.third_glyph = limit;
            }
            PrintDiagnostic("$\n\t", operands);
            operands.third_glyph = limit;
            for (uint32 index = start; index < limit; ++index)
            {
                if (group == 1)
                    PrintDiagnostic("\t\t\t\t\t\t", operands);
                operands.first_glyph = this->*frame_counters[index].value;
                frame_snapshots[index] = operands.first_glyph;
                PrintDiagnostic("\t\t\t\t%d\n\t", operands);
                operands.third_glyph = limit;
            }
        }
        operands.third_glyph = game;
        operands.first_glyph = rendered_object_count;
        PrintDiagnostic("\n\tinstances  %d", operands);
        operands.third_glyph = game;
        uint32 pool = operands.third_glyph == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(operands.third_glyph + 0x5c);
        operands.first_glyph = (object_pool.OwnsState(pool) ? object_pool.active_count : r_u32(pool)) + 1;
        PrintDiagnostic("/%d\n", operands);
    }
    return hud.Draw(frame);
}

uint32 GameProgress::QueueFrameOverlay(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011970, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 mode = (sint32)(sint16)play_mode;
    bool callbacks = mode == 0;
    if (!callbacks)
    {
        sint32 state = (sint32)(sint16)game_mode;
        callbacks = state == 1 || mode == 4;
    }
    if (callbacks)
    {
        G3Function800126EC();
        G3Function800126DC();
        G3Function800126BC();
        G3Function800126C4();
        G3Function800126D4();
        G3Function800126CC();
        G3Function80012F94();
        G3Function80012F9C();
        mode = (sint32)(sint16)play_mode;
    }
    if (mode == 0)
        return DrawFrameDiagnostics(game, frame);
    sint32 state = (sint32)(sint16)game_mode;
    if (state == 1 || mode == 6 || mode == 4)
        return DrawFrameDiagnostics(game, frame);
    return 4;
}
