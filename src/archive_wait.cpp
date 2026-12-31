#include <stdio.h>
#include <string.h>
#include <limits.h>

#include "xport.h"
#include "psx_gpu.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "level_code_registry.h"
#include "archive_queue.h"

uint32 GameProgress::WaitForArchiveRead(uint32 request, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002c830, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 flags = this->game_flags;
    this->game_flags = flags | 0x8000;
    bool had_level = this->level_bindings.level_status != LevelBindings::NoLevel;
    FrameBuffers &buffers = this->frame_buffers;
    uint32 saved_count = this->ordering_bucket_count;
    if (had_level)
    {
        if (!game_text_state.UsingLoadingFont())
        {
            game_text_state.UseLoadingFont();
            buffers.BindLoadingPages();
            this->level_entry_state = 0;
            buffers.SetBackgroundColor(0, 0, 0);
        }
    }
    bool waiting = true;
    if (request != 0xffffffff)
        waiting = archive_queue.RequestStatus(request) != 0;
    while (waiting)
    {
        waiting = false;
        if (request != 0xffffffff)
        {
            archive_queue.Pump();
            waiting = archive_queue.RequestStatus(request) != 0;
        }
        had_level = this->level_bindings.level_status != LevelBindings::NoLevel;
        if (!had_level || !game_text_state.UsingLoadingFont())
        {
            this->level_entry_state = 0xffffffff;
        }
        else
        {
            uint32 index = this->render_buffer;
            this->ordering_bucket_count = FrameBuffers::loading_buckets;
            index = 1 - index;
            uint32 loading_table = FrameBuffers::loading_table_base + index * FrameBuffers::loading_table_bytes;
            uint32 last_bucket = loading_table + FrameBuffers::loading_table_bytes - 4;
            this->render_buffer = index;
            buffers.active_order_table = loading_table;
            buffers.SelectPacketPage(index);
            uint32 prev_level = this->prev_level;
            bool draw_text = prev_level - 0x17 >= 4;
            if (!draw_text)
            {
                uint32 cur_level = this->cur_level;
                draw_text = cur_level - 0x17 < 4 || cur_level == 0x1b;
                if (!draw_text)
                    draw_text = this->level_entry_state != 0;
            }
            if (draw_text)
            {
                uint32 mode = this->lives;
                game_text_state.QueueLargeDepth(0x140);
                game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(mode == 0 ? 0x43 : 0x25), 0x78, 0, 0, 0);
            }
            uint32 *table = &buffers.Bucket(loading_table, FrameBuffers::loading_buckets);
            buffers.ClearOrderingTable(table, FrameBuffers::loading_buckets);
            (uint32) DrawSync(0);
            uint32 frames = this->pacing.render_frames;
            if (frames - 1 < 2)
            {
                prev_level = this->prev_level;
                bool special_transition = false;
                bool show_level = true;
                if (prev_level - 0x17 < 4)
                {
                    uint32 cur_level = this->cur_level;
                    if (cur_level - 0x17 >= 4)
                    {
                        show_level = false;
                        if (cur_level != 0x1b)
                        {
                            this->DrawLevelObjectives(frame);
                            special_transition = true;
                        }
                    }
                }
                if (show_level)
                {
                    uint32 cur_level = this->cur_level;
                    if (cur_level != 0x1b && this->lives != 0)
                    {
                        cur_level = this->cur_level;
                        uint32 text_address;
                        const uint8 *text = LevelDescriptor::Title(cur_level, &text_address);
                        game_text_state.QueueCenteredText(text, text_address, 0xa0, 0, 0, 0);
                    }
                }
                if (!special_transition)
                {
                    this->level_entry_state = 0xffffffff;
                }
                buffers.background.h = 0x100;
            }
            else if (frames >= 3)
            {
                prev_level = this->prev_level;
                bool special_transition = false;
                if (prev_level - 0x17 < 4)
                {
                    uint32 cur_level = this->cur_level;
                    if (cur_level - 0x17 >= 4 && cur_level != 0x1b && this->level_entry_state == 0)
                    {
                        buffers.background.h = 2;
                        level_selection.Update(0, 0, frame);
                        special_transition = true;
                    }
                }
                if (!special_transition)
                {
                    sint32 status = (sint32)this->level_entry_state;
                    if (status > 0)
                    {
                        buffers.background.h = 0x100;
                        buffers.background.w = 0x200;
                    }
                    else
                        buffers.background.h = 0xa0;
                }
            }
            index = this->render_buffer;
            buffers.background.p[0].y = (sint16)(index << 8);
            uint32 &head = buffers.Bucket(last_bucket);
            buffers.background.tag = (head & 0x00ffffff) | 0x03000000;
            head = FrameBuffers::fill_link;
            game_text_state.Render();
            index = this->render_buffer;
            PutDrawEnv(&buffers.DrawPage(index));
            DrawOTag(&buffers.Bucket(last_bucket));
            DrawSync(0);
            this->disp_buffer = index;
            buffers.ShowPage(index);
            psx_native_poll_events();
            if (gpu_present())
                xport_present_complete();
            frames = this->pacing.render_frames;
            this->pacing.render_frames = frames + 1;
        }
    }
    (uint32) DrawSync(0);
    this->ordering_bucket_count = saved_count;
    buffers.background.h = 0xf0;
    flags = this->game_flags & 0xffff7fff;
    this->game_flags = flags;
    return flags;
}
