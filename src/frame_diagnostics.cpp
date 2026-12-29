#include <stdlib.h>
#include <stdio.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

struct FrameCounter
{
    const char *label;
    uint32 GameProgress::*value;
};

static const FrameCounter frame_counters[21] = {
    {"total",       &GameProgress::frame_elapsed_time        },
    {"inst draw",   &GameProgress::background_render_stage   },
    {"terrain drw", &GameProgress::terrain_render_stage      },
    {"collision",   &GameProgress::object_update_stage       },
    {"transfrms",   &GameProgress::frame_subsystem_stage     },
    {"camera",      &GameProgress::camera_stage              },
    {"player",      &GameProgress::player_stage              },
    {"fx calc",     &GameProgress::visual_effect_update_stage},
    {"inst script", &GameProgress::object_pool_stage         },
    {"bg draw",     &GameProgress::scene_render_stage        },
    {"bsp",         &GameProgress::level_camera_stage        },
    {"intros",      &GameProgress::level_effect_stage        },
    {"fx draw",     &GameProgress::overlay_render_stage      },
    {"debug",       &GameProgress::frame_service_count       },
    {"icln",        &GameProgress::frame_update_stage        },
    {"icl2",        &GameProgress::object_render_stage       },
    {"vm",          &GameProgress::stream_anim_stage         },
    {"anit",        &GameProgress::tex_anim_stage            },
    {"light",       &GameProgress::scene_prepare_stage       },
    {"waterfx",     &GameProgress::scr_effect_stage          },
    {"clear ot",    &GameProgress::ordering_table_stage      },
};

void GameProgress::InitializeFrameDiagnostics()
{
    for (uint32 index = 0; index < 21; ++index)
    {
        frame_snapshots[index] = 0xffffffff;
    }
}

uint32 AudioState::SnapshotVoiceStatus(uint8 (&output)[24])
{
    FUNCTION_MARKER(0x80049778, "SLUS_008.06");
    const AudioMixer &mix = Mixer();
    for (uint32 index = 0; index < 24; ++index)
    {
        output[index] = mix.status[index];
    }
    return MixerToken();
}

const AudioVoice *AudioState::VoiceRecord(uint32 voice)
{
    FUNCTION_MARKER(0x800497ec, "SLUS_008.06");
    return &Mixer().voices[voice & 0xffff];
}

uint32 GameProgress::QueueFrameOverlay(uint32 guest_stack)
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
        IgnoreOverlayCallback1();
        IgnoreOverlayCallback2();
        IgnoreOverlayCallback3();
        IgnoreOverlayCallback4();
        IgnoreOverlayCallback5();
        IgnoreOverlayCallback6();
        IgnoreOverlayCallback7();
        IgnoreOverlayCallback8();
        mode = (sint32)(sint16)play_mode;
    }
    if (mode == 0)
        return DrawFrameDiagnostics(frame);
    sint32 state = (sint32)(sint16)game_mode;
    if (state == 1 || mode == 6 || mode == 4)
        return DrawFrameDiagnostics(frame);
    return 4;
}

uint32 GameProgress::DrawFrameDiagnostics(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011fa0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    TextFormatOperands operands = {};
    if ((main_flags & 0x04000004) != 0)
    {
        PrintDiagnostic("$", operands);
        operands.fmt_arg2 = LevelBindings::root;
        if ((main_flags & 4) != 0)
        {
            uint32 idle = pacing.disp_wait;
            if (idle != 0)
            {
                uint32 numerator = idle * 100;
                sint64 product = (sint64)(sint32)numerator * 0x7dd493ad;
                operands.fmt_arg2 = (uint32)((uint64)product >> 32);
                operands.fmt_arg0 = (uint32)((sint32)numerator / 33333);
                PrintDiagnostic(" idle %d pct\n", operands);
            }
            else
                PrintDiagnostic(" idle zero\n", operands);
            operands.fmt_arg2 = LevelBindings::root;
            operands.fmt_arg0 = pacing.draw_elapsed;
            PrintDiagnostic(" draw %d\n", operands);
            operands.fmt_arg2 = LevelBindings::root;
            operands.fmt_arg0 = render_stage;
            PrintDiagnostic(" calc %d\n", operands);
            operands.fmt_arg0 = mempack.last_allocation_size;
            PrintDiagnostic(" pmem %d\n", operands);
            operands.fmt_arg2 = LevelBindings::root;
            operands.fmt_arg0 = frame_buffers.used_packet_bytes;
            PrintDiagnostic(" used %d\n", operands);
            operands.fmt_arg2 = LevelBindings::root;
        }
        if ((main_flags & 0x04000000) != 0)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            operands.fmt_arg0 = (uint32)player->state.render.pose.pos.xyz.x;
            PrintDiagnostic(" gexx %d\n", operands);
            player = &player_lifecycle.default_slot;
            operands.fmt_arg0 = (uint32)player->state.render.pose.pos.xyz.y;
            PrintDiagnostic(" gexy %d\n", operands);
            player = &player_lifecycle.default_slot;
            operands.fmt_arg0 = (uint32)player->state.render.pose.pos.xyz.z;
            PrintDiagnostic(" gexz %d\n", operands);
        }
    }
    if ((main_flags & 0x02000000) != 0)
    {
        PrintDiagnostic("$\n\n\n\n\n\n\n\n\n\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = game_progress.level_bindings.Level().fog_near;
        PrintDiagnostic(" fogn %d\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = game_progress.level_bindings.Level().fog_far;
        PrintDiagnostic(" fogf %d\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = game_progress.frustum.far_distance;
        PrintDiagnostic(" farp %d\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg1 = game_progress.level_bindings.overlay_distance;
        operands.fmt_arg0 = game_progress.level_bindings.Level().blend;
        PrintDiagnostic(" blnd %d %d\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        uint32 buckets = ordering_bucket_count;
        uint32 shift = depth_bucket_shift;
        operands.fmt_arg0 = buckets << (shift & 31);
        PrintDiagnostic(" otsz %d\n", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = depth_bucket_shift;
        PrintDiagnostic(" otsh %d\n", operands);
    }
    if ((main_flags & 0x10000000) != 0)
    {
        PrintDiagnostic("$@QE\n", operands);
        uint32 index = 0;
        do
        {
            uint32 queued = audio_state.ReadSequenceVariable(index & 0xffff);
            operands.fmt_arg0 = (uint32)(sint16)index;
            operands.fmt_arg1 = queued & 0xffff;
            PrintDiagnostic("  v%d=%d\n", operands);
            ++index;
        } while ((sint16)index < 16);
    }
    if ((main_flags & 0x20000000) != 0)
    {
        uint8 voice_status[24];
        audio_state.SnapshotVoiceStatus(voice_status);
        for (uint32 grp = 0; grp < 2; ++grp)
        {
            for (uint32 page = 0; page < 3; ++page)
            {
                PrintDiagnostic("$", operands);
                if (grp == 1)
                    PrintDiagnostic("\n\n\n\n\n\n\n\n\n", operands);
                if (page == 1)
                    PrintDiagnostic("                     ", operands);
                if (page == 2)
                    PrintDiagnostic("                                          ", operands);
                PrintDiagnostic(grp != 0 ? "    sl   chn   nte \n" : "    id   pri   vol \n", operands);
                for (uint32 row = 0; row < 4; ++row)
                {
                    PrintDiagnostic("$", operands);
                    PrintDiagnostic(grp != 0 ? "\n\n\n\n\n\n\n\n\n\n" : "\n", operands);
                    for (uint32 column = 0; column < 8; ++column)
                    {
                        PrintDiagnostic(" ", operands);
                        if (page == 1)
                            PrintDiagnostic("                     ", operands);
                        if (page == 2)
                            PrintDiagnostic("                                          ", operands);
                        if (row == 1)
                            PrintDiagnostic("   ", operands);
                        operands.fmt_arg2 = 3;
                        if (row == 2)
                        {
                            PrintDiagnostic("        ", operands);
                            operands.fmt_arg2 = 3;
                        }
                        if (row == 3)
                            PrintDiagnostic("              ", operands);
                        uint32 index = column + (page << 3);
                        const AudioVoice *voice = audio_state.VoiceRecord(index & 0xffff);
                        uint32 active = voice_status[index];
                        bool visible = active != 0;
                        if (visible)
                        {
                            uint32 owner = voice->handle;
                            visible = grp == 0 ? owner != 0 : owner == 0;
                        }
                        if (!visible)
                            PrintDiagnostic(".", operands);
                        else
                        {
                            if (row == 0)
                            {
                                operands.fmt_arg0 = voice_status[index];
                                PrintDiagnostic("%d", operands);
                            }
                            if (row == 1)
                            {
                                operands.fmt_arg0 = grp == 0 ? (uint16)voice->handle : voice->owner >> 4;
                                PrintDiagnostic("%x", operands);
                            }
                            operands.fmt_arg2 = 3;
                            if (row == 2)
                            {
                                operands.fmt_arg0 = grp == 0 ? voice->priority : voice->owner & 15;
                                PrintDiagnostic("%d", operands);
                                operands.fmt_arg2 = 3;
                            }
                            if (row == 3)
                            {
                                operands.fmt_arg0 = grp == 0 ? voice->volume : voice->note;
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
        for (uint32 grp = 0; grp < 2; ++grp)
        {
            uint32 start = grp == 0 ? 0 : 11;
            uint32 limit = grp == 0 ? 11 : 21;
            operands.fmt_arg2 = limit;
            PrintDiagnostic("$\n\t", operands);
            operands.fmt_arg2 = limit;
            for (uint32 index = start; index < limit; ++index)
            {
                if (grp == 1)
                    PrintDiagnostic("\t\t\t\t\t\t  ", operands);
                PrintDiagnostic(frame_counters[index].label, operands);
                PrintDiagnostic("\n\t", operands);
                operands.fmt_arg2 = limit;
            }
            PrintDiagnostic("$\n\t", operands);
            operands.fmt_arg2 = limit;
            for (uint32 index = start; index < limit; ++index)
            {
                if (grp == 1)
                    PrintDiagnostic("\t\t\t\t\t\t", operands);
                operands.fmt_arg0 = this->*frame_counters[index].value;
                frame_snapshots[index] = operands.fmt_arg0;
                PrintDiagnostic("\t\t\t\t%d\n\t", operands);
                operands.fmt_arg2 = limit;
            }
        }
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = rendered_object_count;
        PrintDiagnostic("\n\tinstances  %d", operands);
        operands.fmt_arg2 = LevelBindings::root;
        operands.fmt_arg0 = ObjectPool::ForLevel().active_count + 1;
        PrintDiagnostic("/%d\n", operands);
    }
    return hud.Draw(frame);
}

uint32 GameProgress::PrintCameraDiagnostic() const
{
    FUNCTION_MARKER(0x800563a0, "SLUS_008.06");
    if ((this->camera_options & 0x80) == 0)
        return 0;
    const CameraAim &camera = this->camera_aim;
    const ObjectRenderState &player = player_lifecycle.default_slot.state.render;
    sint32 camera_delta[3];
    sint32 player_delta[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera_delta[axis] = (sint32)camera.position.component[axis] - (sint16)this->camera_modes.prev_pos[axis];
        player_delta[axis] = (sint32)player.pose.pos.component[axis] - player.prev_pose.pos.component[axis];
    }
    const char *format = "rotZ %04d tilt %04d  cam %02d,%02d,%02d(%02d)  gex %02d,%02d,%02d(%02d)\n";
    char text[256];
    sint32 count = sprintf(text, format, (int)camera.target_angles.euler.z, (int)camera.target_angles.euler.x, (int)camera_delta[0], (int)camera_delta[1], (int)camera_delta[2], (int)camera.position.xyz.z, (int)player_delta[0], (int)player_delta[1], (int)player_delta[2], (int)player.pose.pos.xyz.z);
#ifndef NDEBUG
    fputs(text, stdout);
#endif
    // the original count excludes literal text
    return (uint32)(count - 32);
}

void GameProgress::FlushConsole()
{
    FUNCTION_MARKER(0x80094f54, "SLUS_008.06");
    if ((sint32)console_count <= 0)
        return;
    if (console_count > sizeof(console_words))
        abort();
    writePSX(1, console_words, console_count);
    console_count = 0;
}
