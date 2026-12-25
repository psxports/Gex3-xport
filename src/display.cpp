#include "level_code_registry.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

typedef char DisplayPageSizeCheck[sizeof(DISPENV) == 20 && sizeof(DRAWENV) == 92 ? 1 : -1];
typedef char BackgroundPacketSizeCheck[sizeof(TILE) == 16 && sizeof(POLY_F4) == 24 &&
                                       sizeof(POLY_F3) == 20 && sizeof(BackgroundPackets) == 64 ? 1 : -1];

DRAWENV &FrameBuffers::DrawPage(uint32 page)
{
    uint32 offset = page * 92u;
    if (offset == 0 || offset == 92)
        return draw_pages[offset / 92];
    // preserve external draw environments selected by script writes
    return *(DRAWENV *)psx_addr(draw_base + offset, sizeof(DRAWENV));
}

void FrameBuffers::ShowDisplay(uint32 address)
{
    if (address == display_base)
        PutDispEnv(&display_pages[0]);
    else if (address == display_base + 20)
        PutDispEnv(&display_pages[1]);
    else
        PutDispEnv((DISPENV *)psx_addr(address, sizeof(DISPENV)));
}

void FrameBuffers::SetBackgroundColor(uint8 red, uint8 green, uint8 blue)
{
    background->rgbc.r = red;
    background->rgbc.g = green;
    background->rgbc.b = blue;
}

uint32 FrameBuffers::PresentDisplay()
{
    FUNCTION_MARKER(0x8002daec, "SLUS_008.06");
    PutDrawEnv(&DrawPage(game_progress.display_buffer));
    DrawPrim(&clear_tile);
    (uint32)DrawSync(0);
    ShowDisplay(display_base + game_progress.display_buffer * 20u);
    SetDispMask(1);
    return 3;
}

uint32 FrameBuffers::InitializeDisplay(uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x8002db7c, "SLUS_008.06");
    ResetGraph(0);
    SetGraphDebug(0);
    SetDefDrawEnv(&draw_pages[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDispEnv(&display_pages[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDrawEnv(&draw_pages[1], 0, 256, (sint32)width, (sint32)height);
    SetDefDispEnv(&display_pages[1], 0, 256, (sint32)width, (sint32)height);
    draw_pages[1].dtd = 1;
    draw_pages[0].dtd = 1;
    draw_pages[1].dfe = 1;
    draw_pages[0].dfe = 1;
    draw_pages[1].isbg = 0;
    draw_pages[0].isbg = 0;
    background->tag = (background->tag & 0xffffff) | 0x03000000;
    background->rgbc.code = 2;
    background->p[0].x = 0;
    background->p[0].y = 0;
    background->w = 512;
    background->h = 240;
    SetBackgroundColor(0, 0, 0);
    clear_tile.tag = 0x03000000;
    clear_tile.rgbc.rgbc = 0x60000000;
    clear_tile.p[0].xy = 0;
    clear_tile.w = 512;
    clear_tile.h = 240;
    return PresentDisplay();
}

void FrameBuffers::ResetDisplayPages()
{
    FUNCTION_MARKER(0x800128D4, "SLUS_008.06");
    SetDefDispEnv(&display_pages[0], 0, 0, 512, 240);
    SetDefDispEnv(&display_pages[1], 0, 256, 512, 240);
}

void FrameBuffers::ApplyRenderPage()
{
    FUNCTION_MARKER(0x800266B4, "SLUS_008.06");
    PutDrawEnv(&DrawPage(game_progress.render_buffer));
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

static uint32 ClearScreenBuffers()
{
    FUNCTION_MARKER(0x8002DE24, "SLUS_008.06");
    PSX_RECT clear_rectangle;
    clear_rectangle.x = 0;
    clear_rectangle.y = 0;
    clear_rectangle.w = 512;
    clear_rectangle.h = 512;
    (uint32)DrawSync(0);
    VSync(0);
    return (uint32)ClearImage(&clear_rectangle, 0, 0, 0);
}

uint32 FrameBuffers::FadeScreen(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002DE88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    PSX_RECT move_rectangle;
    move_rectangle.x = 0;
    move_rectangle.y = 0;
    move_rectangle.w = 512;
    move_rectangle.h = 256;
    ScreenBlendPacket packet;
    packet.SetFade(2, move_rectangle);
    packet.rgbc.b = 0x10;
    packet.rgbc.g = 0x10;
    packet.rgbc.r = 0x10;
    uint32 buffer = game_progress.render_buffer;
    move_rectangle.y = buffer != 0 ? 0x100 : 0;
    MoveImage(&move_rectangle, 0, (sint32)((1u - buffer) << 8));
    game_text_state.Render(frame);
    for (uint32 iteration = 0; iteration < 17; ++iteration)
    {
        buffer ^= 1;
        PutDrawEnv(&DrawPage(buffer));
        uint32 display = game_progress.display_buffer;
        game_progress.display_buffer = 1u - display;
        DrawPrim(&packet);
        (uint32)DrawSync(0);
        VSync(0);
        display = game_progress.display_buffer;
        ShowDisplay(display_base + display * 20u);
    }
    uint32 result = ClearScreenBuffers();
    game_progress.render_buffer = buffer;
    return result;
}

void FrameBuffers::LinkFlash(uint32 order_table)
{
    POLY_F3 &first = effects->flash[0];
    POLY_F3 &second = effects->flash[1];
    uint32 link = r_u32(order_table);
    second.tag = (link & 0xffffff) | 0x04000000;
    uint32 second_link = (flash_address + sizeof(POLY_F3)) & 0xffffff;
    w_u32(order_table, second_link);
    first.tag = 0x04000000 | second_link;
    w_u32(order_table, flash_address & 0xffffff);
    second.rgbc.code |= 2;
    first.rgbc.code |= 2;
}

uint32 GameProgress::OnVBlank(void)
{
    FUNCTION_MARKER(0x8002dd34, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frames = display_fields;
    display_fields = frames + 1;
    uint32 ticks = elapsed_fields;
    uint32 environment = frame_buffers.pending_display_environment;
    uint32 result = ticks + 1;
    elapsed_fields = result;
    if (environment != 0)
    {
        frames = display_fields;
        result = frames < 2;
        if (result == 0)
        {
            frame_buffers.ShowDisplay(environment);
            game = game_progress.game_root_address;
            frame_buffers.pending_display_environment = 0;
            display_fields = 0;
            result = game;
        }
    }
    return result;
}

uint32 GameProgress::OnDrawComplete(void)
{
    FUNCTION_MARKER(0x8002dda8, "SLUS_008.06");
    uint32 destination = frame_buffers.draw_time_destination;
    if (destination == 0)
        return 0;
    uint32 timestamp = draw_start_time;
    uint32 elapsed = this->clock.ElapsedDrawTime(timestamp);
    uint32 game = game_root_address;
    destination = frame_buffers.draw_time_destination;
    if (destination == game + 0x6570)
        draw_elapsed_time = elapsed;
    else
    {
        uint32 *field = level_bindings.ScriptField(destination);
        if (field == 0)
            field = ScriptFrameField(destination - game);
        if (field != 0)
            *field = elapsed;
        else if (G3PlayerModelDefaults::Contains(destination) ||
            collectibles.HasScriptWord(destination) || object_pool.ScriptField(destination) != 0 || LevelCodeRegistry::IsBuiltinWord(destination) || G3AudioState::IsAudioWord(destination) || destination == 0x800a3d8c || frame_buffers.IsEnvironmentWord(destination))
            script_suspension.WriteVariable((destination - 0x800a0760) >> 2, elapsed);
        else
            w_u32(destination, elapsed);
    }
    uint32 index = display_buffer;
    frame_buffers.draw_time_destination = 0;
    uint32 offset = ((index << 2) + index) << 2;
    uint32 base = frame_buffers.display_environments;
    frame_buffers.pending_display_environment = base + offset;
    return offset;
}

uint32 ReadPendingFrameValue(uint32 value)
{
    FUNCTION_MARKER(0x800194b8, "SLUS_008.06");
    return value;
}

static void BeforeFrameSubmission(void)
{
    FUNCTION_MARKER(0x8002678C, "SLUS_008.06");
}

void GameProgress::WaitDrawCompletion()
{
    FUNCTION_MARKER(0x80026680, "SLUS_008.06");
    uint32 result;
    do
    {
        uint32 completion = frame_buffers.draw_time_destination;
        result = ReadPendingFrameValue(completion);
        if (result != 0)
            psx_native_poll_events();
    } while (result != 0);
}

void GameProgress::WaitDisplay()
{
    FUNCTION_MARKER(0x800266F8, "SLUS_008.06");
    uint32 low = G3ReadRootCounter800895D4(0xf2000000) & 0xffff;
    uint32 high = this->clock.high;
    uint32 mode = display_fields;
    this->display_wait_time = low | (high << 16);
    if (mode < 2)
    {
        uint32 result;
        do
        {
            uint32 completion = frame_buffers.pending_display_environment;
            result = ReadPendingFrameValue(completion);
            if (result != 0)
                psx_native_poll_events();
        } while (result != 0);
    }
    else
    {
        uint32 environment = frame_buffers.pending_display_environment;
        if (environment != 0)
        {
            frame_buffers.pending_display_environment = 0;
            display_fields = 0;
            frame_buffers.ShowDisplay(environment);
        }
    }
    uint32 timestamp = this->display_wait_time;
    uint32 elapsed = this->clock.ElapsedDrawTime(timestamp);
    this->display_wait_time = elapsed;
}

void GameProgress::SubmitFrame(uint32 game)
{
    FUNCTION_MARKER(0x80026794, "SLUS_008.06");
    uint32 order_table = frame_buffers.active_order_table;
    uint32 low = G3ReadRootCounter800895D4(0xf2000000) & 0xffff;
    (void)ordering_bucket_count;
    frame_buffers.draw_time_destination = game + 0x6570;
    uint32 high = this->clock.high;
    uint32 index = display_buffer;
    draw_start_time = low | (high << 16);
    display_buffer = 1u - index;
    frame_buffers.MeasurePacketBytes();
    uint32 flags = game_flags;
    if ((flags & 2) != 0)
    {
        game_flags = flags & 0xfffffffd;
        frame_buffers.LinkFlash(order_table);
    }
    if ((sint32)(sint16)play_mode == 6)
        G3Function800867E0(game + 0x44);
    uint32 count = ordering_bucket_count;
    uint32 table = frame_buffers.active_order_table;
    G3Function800867E0(table + (count << 2) - 4);
}

void GameProgress::PresentFrame(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800268B8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    RenderFrame(game, frame);
    WaitDrawCompletion();
    frame_buffers.ApplyRenderPage();
    WaitDisplay();
    BeforeFrameSubmission();
    SubmitFrame(game);
}
