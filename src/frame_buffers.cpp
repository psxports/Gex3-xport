#include "xport.h"
#include "psx.h"
#include "game_functions.h"

void FrameBuffers::Clear()
{
    const FrameBuffers empty = {};
    *this = empty;
    // these packets are linked directly into the GPU ordering table
    background = (TILE *)psx_addr(fill_address, sizeof(TILE));
    effects = (BackgroundPackets *)psx_addr(transition_address, sizeof(BackgroundPackets));
}

void FrameBuffers::SelectPacketPage(uint32 page)
{
    active_packets = packet_pages[page];
    w_u32(active_packets + 4, active_packets + 12);
    w_u32(active_packets, 0);
}

uint32 FrameBuffers::BeginFrame()
{
    FUNCTION_MARKER(0x800269A0, "SLUS_008.06");
    uint32 page = game_progress.render_buffer;
    uint32 matrices = game_progress.game_root_address + page * 0x3200;
    matrix_cursor = matrices + 0x158;
    matrix_limit = matrices + 0x3338;
    SelectPacketPage(page);
    return active_packets;
}

uint32 FrameBuffers::MeasurePacketBytes()
{
    FUNCTION_MARKER(0x800126f4, "SLUS_008.06");
    used_packet_bytes = r_u32(active_packets + 4) - 12 - active_packets;
    return used_packet_bytes;
}

uint32 FrameBuffers::UseOverlayBuckets()
{
    FUNCTION_MARKER(0x80027F5C, "SLUS_008.06");
    active_order_table -= 0x200;
    return active_order_table;
}

uint32 FrameBuffers::RestoreSceneBuckets()
{
    FUNCTION_MARKER(0x80027F7C, "SLUS_008.06");
    active_order_table += 0x200;
    return active_order_table;
}

static uint32 RelocatePacketLinks(uint32 owner, uint32 offset)
{
    FUNCTION_MARKER(0x80027c48, "SLUS_008.06");
    uint32 packet = r_u32(owner + 4);
    uint32 result = r_u32(packet);
    uint32 sentinel = owner & 0xffffff;
    uint32 next = result & 0xffffff;
    while (next != sentinel)
    {
        uint32 adjusted = next + offset;
        uint32 header = r_u32(packet);
        w_u32(packet, (header & 0xff000000) | (adjusted & 0xffffff));
        result = r_u32(adjusted);
        packet = adjusted;
        next = result & 0xffffff;
    }
    return result;
}

static uint32 CompactOrderingTable(uint32 owner, uint32 current, uint32 stop)
{
    FUNCTION_MARKER(0x80027b4c, "SLUS_008.06");
    G3Function800866D8(owner, 2);
    uint32 boundary = (r_u32(owner) & 0xffffff) | 0x80000000;
    uint32 tail = owner + 4;
    bool gap = true;
    while (current != boundary)
    {
        if (current == stop)
            break;
        uint32 header = r_u32(current);
        if ((header & 0xff000000) != 0)
        {
            if (gap)
            {
                uint32 previous = r_u32(tail);
                w_u32(tail, (previous & 0xff000000) | (current & 0xffffff));
            }
            gap = false;
            tail = current;
        }
        else
            gap = true;
        current = (r_u32(current) & 0xffffff) | 0x80000000;
    }
    uint32 result = owner & 0xffffff;
    uint32 header = r_u32(tail);
    w_u32(tail, (header & 0xff000000) | result);
    return result;
}

uint32 FrameBuffers::CapturePauseFrame()
{
    FUNCTION_MARKER(0x80027ca4, "SLUS_008.06");
    uint32 page = 1 - game_progress.render_buffer;
    uint32 result = game_progress.game_flags & 0x400000;
    if (result != 0)
        return result;
    (uint32)DrawSync(0);
    uint32 first = packet_pages[0];
    uint32 second = packet_pages[1];
    saved_packet_pages[0] = first;
    saved_packet_pages[1] = second;
    uint32 count = game_progress.ordering_bucket_count;
    uint32 table = ordering_tables;
    table += (page * (count + 0x80)) << 2;
    CompactOrderingTable(game_progress.game_root_address + 0x40, table + (count << 2) + 0x1fc, table + 0x200);
    uint32 words;
    if (page == 0)
    {
        uint32 end = r_u32(second + 4);
        words = (uint32)((sint32)(end - 0xc - second) >> 2);
        memmovePSX(first + 0xc, second + 0xc, (sint32)(words << 2));
        RelocatePacketLinks(game_progress.game_root_address + 0x40, first - second);
    }
    else
    {
        uint32 end = r_u32(first + 4);
        words = (uint32)((sint32)(end - 0xc - first) >> 2);
    }
    first += (words << 2) + 0xc;
    packet_pages[0] = first;
    uint32 size = packet_capacity_words;
    uint32 offset = (uint32)((sint32)((size << 1) - words) >> 1);
    offset = (offset << 2) - 0x24;
    second = first + offset;
    packet_pages[1] = second;
    w_u32(first + 8, second);
    w_u32(first + 4, first + 0xc);
    w_u32(first, 0);
    w_u32(second + 8, second + offset);
    w_u32(second + 4, second + 0xc);
    w_u32(second, 0);
    uint32 selected = packet_pages[page];
    active_packets = selected;
    result = game_progress.game_flags | 0x400000;
    game_progress.game_flags = result;
    return result;
}

uint32 FrameBuffers::ReleasePauseFrame()
{
    FUNCTION_MARKER(0x80027e6c, "SLUS_008.06");
    uint32 result = game_progress.game_flags & 0x400000;
    if (result == 0)
        return 0;
    (uint32)DrawSync(0);
    G3Function800866D8(game_progress.game_root_address + 0x40, 2);
    uint32 first = saved_packet_pages[0];
    uint32 second = saved_packet_pages[1];
    packet_pages[0] = first;
    packet_pages[1] = second;
    w_u32(second, 0);
    w_u32(first, 0);
    uint32 size = packet_capacity_words;
    w_u32(first + 8, first + (size << 2) + 0xc);
    w_u32(first + 4, first + 0xc);
    w_u32(second + 8, second + (size << 2) + 0xc);
    w_u32(second + 4, second + 0xc);
    uint32 page = 1 - game_progress.render_buffer;
    uint32 flags = game_progress.game_flags;
    result = packet_pages[page];
    game_progress.game_flags = flags & 0xffbfffff;
    active_packets = result;
    return result;
}
