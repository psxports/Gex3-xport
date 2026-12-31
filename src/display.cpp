#include "xport.h"
#include "psx_gpu.h"
#include "hd.h"
#include "game_functions.h"

typedef char DisplayPageSizeCheck[sizeof(DISPENV) == 20 && sizeof(DRAWENV) == 92 ? 1 : -1];
typedef char BackgroundPacketSizeCheck[sizeof(TILE) == 16 && sizeof(POLY_F4) == 24 && sizeof(POLY_F3) == 20 && sizeof(BackgroundPackets) == 64 ? 1 : -1];

void FrameBuffers::ShowPage(uint32 page)
{
    PutDispEnv(&disp_pages[PageIndex(page)]);
}

void FrameBuffers::SetBackgroundColor(uint8 red, uint8 green, uint8 blue)
{
    background.rgbc.r = red;
    background.rgbc.g = green;
    background.rgbc.b = blue;
}

void FrameBuffers::ResetDisplayPages()
{
    FUNCTION_MARKER(0x800128D4, "SLUS_008.06");
    SetDefDispEnv(&disp_pages[0], 0, 0, 512, 240);
    SetDefDispEnv(&disp_pages[1], 0, 256, 512, 240);
}

void FrameBuffers::ApplyRenderPage()
{
    FUNCTION_MARKER(0x800266B4, "SLUS_008.06");
    PutDrawEnv(&DrawPage(game_progress.render_buffer));
}

uint32 FrameBuffers::PresentDisplay()
{
    FUNCTION_MARKER(0x8002daec, "SLUS_008.06");
    PutDrawEnv(&DrawPage(game_progress.disp_buffer));
    DrawPrim(&clear_tile);
    (uint32) DrawSync(0);
    ShowPage(game_progress.disp_buffer);
    SetDispMask(1);
    return 3;
}

uint32 FrameBuffers::InitializeDisplay(uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x8002db7c, "SLUS_008.06");
    ResetGraph(0);
    SetGraphDebug(0);
    SetDefDrawEnv(&draw_pages[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDispEnv(&disp_pages[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDrawEnv(&draw_pages[1], 0, 256, (sint32)width, (sint32)height);
    SetDefDispEnv(&disp_pages[1], 0, 256, (sint32)width, (sint32)height);
    draw_pages[1].dtd = 1;
    draw_pages[0].dtd = 1;
    draw_pages[1].dfe = 1;
    draw_pages[0].dfe = 1;
    draw_pages[1].isbg = 0;
    draw_pages[0].isbg = 0;
    background.tag = (background.tag & 0xffffff) | 0x03000000;
    background.rgbc.code = 2;
    background.p[0].x = 0;
    background.p[0].y = 0;
    background.w = 512;
    background.h = 240;
    SetBackgroundColor(0, 0, 0);
    clear_tile.tag = 0x03000000;
    clear_tile.rgbc.rgbc = 0x60000000;
    clear_tile.p[0].xy = 0;
    clear_tile.w = 512;
    clear_tile.h = 240;
    return PresentDisplay();
}

uint32 ScreenBlendPacket::SetFade(uint32 blend, const PSX_RECT &bounds)
{
    FUNCTION_MARKER(0x8001E1E8, "SLUS_008.06");
    tag = 0x06000000;
    mode = (blend << 5) | 0xe1000208;
    rgbc.rgbc = 0x2a000000;
    p[2].x = bounds.x;
    p[0].x = bounds.x;
    p[1].y = bounds.y;
    p[0].y = bounds.y;
    p[3].x = bounds.w;
    p[1].x = bounds.w;
    p[2].y = bounds.h;
    p[3].y = bounds.h;
    return (uint16)bounds.h;
}

uint32 FrameBuffers::ClearScreenBuffers()
{
    FUNCTION_MARKER(0x8002DE24, "SLUS_008.06");
    PSX_RECT clear_rect;
    clear_rect.x = 0;
    clear_rect.y = 0;
    clear_rect.w = 512;
    clear_rect.h = 512;
    (uint32) DrawSync(0);
    return (uint32)ClearImage(&clear_rect, 0, 0, 0);
}

uint32 FrameBuffers::FadeScreen()
{
    FUNCTION_MARKER(0x8002DE88, "SLUS_008.06");
    PSX_RECT move_rect;
    move_rect.x = 0;
    move_rect.y = 0;
    move_rect.w = 512;
    move_rect.h = 256;
    ScreenBlendPacket packet;
    packet.SetFade(2, move_rect);
    packet.rgbc.b = 0x10;
    packet.rgbc.g = 0x10;
    packet.rgbc.r = 0x10;
    uint32 buffer = game_progress.render_buffer;
    move_rect.y = buffer != 0 ? 0x100 : 0;
    MoveImage(&move_rect, 0, (sint32)((1u - buffer) << 8));
    game_text_state.Render();
    uint64 first_field = xport_frame();
    for (uint32 iteration = 0; iteration < 17;)
    {
        if (xport_frame() - first_field >= iteration)
        {
            buffer ^= 1;
            PutDrawEnv(&DrawPage(buffer));
            uint32 disp = game_progress.disp_buffer;
            game_progress.disp_buffer = 1u - disp;
            DrawPrim(&packet);
            (uint32) DrawSync(0);
            disp = game_progress.disp_buffer;
            ShowPage(disp);
            ++iteration;
        }
        psx_native_poll_events();
        if (hd_camera.enabled && hd_camera.valid)
        {
            if (!hd_present(hd_camera.output, 1.0f, (17 - iteration) / 17.0f))
                break;
        }
        else
        {
            if (!gpu_present())
                break;
            xport_present_complete();
        }
    }
    uint32 result = ClearScreenBuffers();
    game_progress.render_buffer = buffer;
    return result;
}

void FrameBuffers::LinkFlash(uint32 order_table)
{
    POLY_F3 &flash0 = effects.flash[0];
    POLY_F3 &flash1 = effects.flash[1];
    uint32 &bucket = Bucket(order_table);
    flash1.tag = (bucket & 0xffffff) | 0x04000000;
    uint32 flash1_link = flash_link + sizeof(POLY_F3);
    bucket = flash1_link;
    flash0.tag = 0x04000000 | flash1_link;
    bucket = flash_link;
    flash1.rgbc.code |= 2;
    flash0.rgbc.code |= 2;
}

void GameProgress::SubmitFrame()
{
    FUNCTION_MARKER(0x80026794, "SLUS_008.06");
    uint32 order_table = frame_buffers.active_order_table;
    uint32 start = (uint32)xport_frame();
    disp_buffer = render_buffer;
    frame_buffers.MeasurePacketBytes();
    uint32 flags = game_flags;
    if ((flags & 2) != 0)
    {
        game_flags = flags & 0xfffffffd;
        frame_buffers.LinkFlash(order_table);
    }
    if ((sint32)(sint16)play_mode == 6)
        DrawOTag(&frame_buffers.pause_tags[1]);
    uint32 count = ordering_bucket_count;
    uint32 table = frame_buffers.active_order_table;
    hd_overlay_begin();
    DrawOTag(&frame_buffers.Bucket(table + (count << 2) - 4));
    hd_overlay_end();
    DrawSync(0);
    pacing.draw_elapsed = (uint32)xport_frame() - start;
    frame_buffers.ShowPage(disp_buffer);
}

void GameProgress::PresentFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800268B8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    RenderFrame(frame);
    frame_buffers.ApplyRenderPage();
    SubmitFrame();
}
