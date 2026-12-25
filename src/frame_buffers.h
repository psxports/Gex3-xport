#ifndef G3_FRAME_BUFFERS_H
#define G3_FRAME_BUFFERS_H

#include "xport.h"
#include "psx.h"

struct BackgroundPackets
{
    POLY_F4 transition;
    POLY_F3 flash[2];
};

struct ScreenBlendPacket
{
    uint32 tag;
    uint32 mode;
    RGBC rgbc;
    XY p[4];

    uint32 SetFade(uint32 blend, const PSX_RECT &bounds);
};

struct FrameBuffers
{
    static const uint32 display_base = 0x800a3cac;
    static const uint32 draw_base = 0x800a3cd4;
    static const uint32 fill_address = 0x800a3d94;
    static const uint32 transition_address = 0x800a0c38;
    static const uint32 flash_address = 0x800a0c50;

    DISPENV display_pages[2];
    DRAWENV draw_pages[2];
    TILE clear_tile;
    TILE *background;
    BackgroundPackets *effects;

    bool IsEnvironmentWord(uint32 address) const
    {
        return (address & 3) == 0 && address >= display_base && address < draw_base + sizeof(draw_pages);
    }

    uint32 InitializeDisplay(uint32 width, uint32 height);
    uint32 PresentDisplay();
    void ResetDisplayPages();
    DRAWENV &DrawPage(uint32 page);
    void ShowDisplay(uint32 address);
    void ApplyRenderPage();
    uint32 FadeScreen(uint32 guest_stack);
    void SetBackgroundColor(uint8 red, uint8 green, uint8 blue);
    void LinkFlash(uint32 order_table);
    uint32 packet_pages[2];
    uint32 saved_packet_pages[2];
    uint32 active_packets;
    uint32 packet_capacity_words;
    uint32 pending_display_environment;
    uint32 draw_time_destination;
    uint32 display_environments;
    uint32 used_packet_bytes;
    uint32 ordering_tables;
    uint32 active_order_table;
    uint32 vertices;
    uint32 matrix_cursor;
    uint32 matrix_limit;

    void Clear();
    void SelectPacketPage(uint32 page);
    uint32 BeginFrame();
    uint32 MeasurePacketBytes();
    uint32 UseOverlayBuckets();
    uint32 RestoreSceneBuckets();
    uint32 CapturePauseFrame();
    uint32 ReleasePauseFrame();
};

#endif
