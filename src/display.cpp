#include "xport.h"
#include "psx.h"
#include "game_functions.h"

typedef char DisplayPageSizeCheck[sizeof(DISPENV) == 20 && sizeof(DRAWENV) == 92 ? 1 : -1];
typedef char BackgroundPacketSizeCheck[sizeof(TILE) == 16 && sizeof(POLY_F4) == 24 && sizeof(POLY_F3) == 20 && sizeof(BackgroundPackets) == 64 ? 1 : -1];

void FrameBuffers::ShowPage(uint32 page)
{
    PutDispEnv(&disp_pages[PageIndex(page)]);
}

void FramePacing::ArmDraw()
{
    draw = timing;
}

void FramePacing::QueueDisplay(uint32 index)
{
    uint32 page = index & 0x3fffffff;
    if (page >= 2)
        abort();
    pending = page == 0 ? first_page : second_page;
}

void FramePacing::ShowPage(FrameBuffers &buffers, Page page)
{
    if (page != first_page && page != second_page)
        abort();
    buffers.ShowPage(page == first_page ? 0 : 1);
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
    VSync(0);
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
    for (uint32 iteration = 0; iteration < 17; ++iteration)
    {
        buffer ^= 1;
        PutDrawEnv(&DrawPage(buffer));
        uint32 disp = game_progress.disp_buffer;
        game_progress.disp_buffer = 1u - disp;
        DrawPrim(&packet);
        (uint32) DrawSync(0);
        VSync(0);
        disp = game_progress.disp_buffer;
        ShowPage(disp);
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

static bool FramePending(bool pending)
{
    FUNCTION_MARKER(0x800194b8, "SLUS_008.06");
    return pending;
}

static void BeforeFrameSubmission(void)
{
    FUNCTION_MARKER(0x8002678C, "SLUS_008.06");
}

void FramePacing::PollDraw() const
{
    while (FramePending(draw != idle))
    {
        psx_native_poll_events();
    }
}

void FramePacing::PollDisplay() const
{
    while (FramePending(pending != no_page))
    {
        psx_native_poll_events();
    }
}

void GameProgress::WaitDrawCompletion()
{
    FUNCTION_MARKER(0x80026680, "SLUS_008.06");
    pacing.PollDraw();
}

void GameProgress::WaitDisplay()
{
    FUNCTION_MARKER(0x800266F8, "SLUS_008.06");
    uint32 low = ReadGameRootCounter(0xf2000000) & 0xffff;
    uint32 high = this->clock.high;
    uint32 mode = pacing.disp_fields;
    pacing.disp_wait = low | (high << 16);
    if (mode < 2)
        pacing.PollDisplay();
    else
    {
        FramePacing::Page page = pacing.pending;
        if (page != FramePacing::no_page)
        {
            pacing.pending = FramePacing::no_page;
            pacing.disp_fields = 0;
            FramePacing::ShowPage(frame_buffers, page);
        }
    }
    uint32 timestamp = pacing.disp_wait;
    uint32 elapsed = this->clock.ElapsedDrawTime(timestamp);
    pacing.disp_wait = elapsed;
}

void GameProgress::SubmitFrame()
{
    FUNCTION_MARKER(0x80026794, "SLUS_008.06");
    uint32 order_table = frame_buffers.active_order_table;
    uint32 low = ReadGameRootCounter(0xf2000000) & 0xffff;
    (void)ordering_bucket_count;
    pacing.ArmDraw();
    uint32 high = this->clock.high;
    uint32 index = disp_buffer;
    pacing.draw_start = low | (high << 16);
    disp_buffer = 1u - index;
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
    DrawOTag(&frame_buffers.Bucket(table + (count << 2) - 4));
}

void GameProgress::PresentFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800268B8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    RenderFrame(frame);
    WaitDrawCompletion();
    frame_buffers.ApplyRenderPage();
    WaitDisplay();
    BeforeFrameSubmission();
    SubmitFrame();
}

uint32 GameProgress::OnVBlank(void)
{
    FUNCTION_MARKER(0x8002dd34, "SLUS_008.06");
    uint32 frames = pacing.disp_fields;
    pacing.disp_fields = frames + 1;
    uint32 ticks = pacing.elapsed_fields;
    FramePacing::Page page = pacing.pending;
    uint32 result = ticks + 1;
    pacing.elapsed_fields = result;
    if (page != FramePacing::no_page)
    {
        frames = pacing.disp_fields;
        result = frames < 2;
        if (result == 0)
        {
            FramePacing::ShowPage(frame_buffers, page);
            pacing.pending = FramePacing::no_page;
            pacing.disp_fields = 0;
            result = LevelBindings::root;
        }
    }
    return result;
}

uint32 GameProgress::OnDrawComplete(void)
{
    FUNCTION_MARKER(0x8002dda8, "SLUS_008.06");
    if (pacing.draw == FramePacing::idle)
        return 0;
    uint32 elapsed = clock.ElapsedDrawTime(pacing.draw_start);
    pacing.draw_elapsed = elapsed;
    uint32 index = disp_buffer;
    pacing.draw = FramePacing::idle;
    pacing.QueueDisplay(index);
    return index * (uint32)sizeof(DISPENV);
}
