#include <string.h>

#include "xport.h"
#include "psx.h"
#include "psx_gpu.h"
#include "game_functions.h"

GeometryWorkspace geometry_workspace;

void SetGteDepthScale(uint32 zsf3, uint32 zsf4)
{
    FUNCTION_MARKER(0x8001946c, "SLUS_008.06");
    xport_gte_write_control(29, zsf3);
    xport_gte_write_control(30, zsf4);
}

struct BlendedModelTriangle
{
    uint32 tag;
    uint32 mode;
    POINT_C points[3];
};

typedef char ModelPacketSizes[sizeof(POLY_F3) == 20 && sizeof(POLY_FT3) == 32 && sizeof(POLY_G3) == 28 && sizeof(POLY_GT3) == 40 && sizeof(BlendedModelTriangle) == 32 ? 1 : -1];

void ModelTrianglePacket::Bind(uint32 address, bool textured, bool smooth, uint32 blend_mode)
{
    FrameBuffers &buffers = game_progress.frame_buffers;
    if (smooth && textured)
    {
        POLY_GT3 &triangle = *buffers.Packets<POLY_GT3>(address);
        tag = &triangle.tag;
        bytes = sizeof(triangle);
        for (uint32 i = 0; i < 3; ++i)
        {
            colors[i] = &triangle.p[i].rgbc;
            poss[i] = &triangle.p[i].xy;
            uv[i] = &triangle.p[i].uv_attr;
            attributes[i] = &triangle.p[i].attr;
        }
    }
    else if (textured)
    {
        POLY_FT3 &triangle = *buffers.Packets<POLY_FT3>(address);
        tag = &triangle.tag;
        bytes = sizeof(triangle);
        colors[0] = &triangle.rgbc;
        for (uint32 i = 0; i < 3; ++i)
        {
            poss[i] = &triangle.p[i].xy;
            uv[i] = &triangle.p[i].uv_attr;
            attributes[i] = &triangle.p[i].attr;
        }
    }
    else if (smooth)
    {
        POINT_C *points;
        if (blend_mode)
        {
            BlendedModelTriangle &triangle = *buffers.Packets<BlendedModelTriangle>(address);
            tag = &triangle.tag;
            bytes = sizeof(triangle);
            triangle.mode = blend_mode;
            points = triangle.points;
        }
        else
        {
            POLY_G3 &triangle = *buffers.Packets<POLY_G3>(address);
            tag = &triangle.tag;
            bytes = sizeof(triangle);
            points = triangle.p;
        }
        for (uint32 i = 0; i < 3; ++i)
        {
            colors[i] = &points[i].rgbc;
            poss[i] = &points[i].xy;
        }
    }
    else
    {
        POLY_F3 &triangle = *buffers.Packets<POLY_F3>(address);
        tag = &triangle.tag;
        bytes = sizeof(triangle);
        colors[0] = &triangle.rgbc;
        for (uint32 i = 0; i < 3; ++i)
        {
            poss[i] = &triangle.p[i];
        }
    }
}

void ModelTrianglePacket::Link(uint32 address, uint32 bucket_address, bool replace_len)
{
    uint32 &bucket = game_progress.frame_buffers.Bucket(bucket_address);
    uint32 length = (bytes / 4 - 1) << 24;
    *tag = (replace_len ? bucket & 0xffffff : bucket) | length;
    bucket = game_progress.frame_buffers.PacketLink(address);
}

typedef char FrameMatrixSize[sizeof(MATRIX) == 32 ? 1 : -1];

static const uint32 matrix_base = LevelBindings::root + FrameBuffers::matrix_offset;

SegmentMatrixSlot SegmentMatrixSlot::FromToken(uint32 value)
{
    SegmentMatrixSlot slot;
    uint32 offset = value - matrix_base;
    slot.bound = offset % sizeof(MATRIX) == 0 && offset <= FrameBuffers::matrix_capacity * sizeof(MATRIX);
    if (slot.bound)
        slot.index = offset / sizeof(MATRIX);
    else
        slot.token = value;
    return slot;
}

uint32 SegmentMatrixSlot::Token() const
{
    return bound ? matrix_base + index * (uint32)sizeof(MATRIX) : token;
}

SegmentMatrixSlot SegmentMatrixSlot::Advance(sint32 slots) const
{
    if (bound)
    {
        uint32 next = index + (uint32)slots;
        if (next <= FrameBuffers::matrix_capacity)
        {
            SegmentMatrixSlot result;
            result.index = next;
            result.bound = true;
            return result;
        }
    }
    return FromToken(Token() + (uint32)slots * (uint32)sizeof(MATRIX));
}

bool SegmentMatrixSlot::Beyond(const SegmentMatrixSlot &limit) const
{
    if (bound && limit.bound)
        return index > limit.index;
    return Token() > limit.Token();
}

MATRIX *FrameBuffers::MatrixSpan(SegmentMatrixSlot first_slot, uint32 count)
{
    if (!first_slot.bound || first_slot.index > matrix_capacity || count > matrix_capacity - first_slot.index)
        abort();
    return seg_matrices + first_slot.index;
}

typedef char OrderingTerminatorSize[sizeof(OrderingTerminator) == 40 && offsetof(OrderingTerminator, copy_tag) == 20 ? 1 : -1];

void FrameBuffers::Clear()
{
    ReleaseBuffers();
    const FrameBuffers empty = {};
    *this = empty;
    // the original chain ends with a two-pixel VRAM copy followed by four NOPs
    const OrderingTerminator initial = {
        0x04ffffff, {0, 0, 0, 0},
         0, 0x80000000, 0, 0, 0x00010002
    };
    terminator = initial;
    if (!gpu_register_packet_range_at(&terminator, sizeof(terminator), end_link) || !gpu_register_packet_range_at(&background, sizeof(background), fill_link) || !gpu_register_packet_range_at(&effects, sizeof(effects), transition_link) || !gpu_register_packet_range_at(pause_tags, sizeof(pause_tags), pause_link))
        abort();
}

uint32 &FrameBuffers::PacketTag(uint32 link)
{
    uint32 dma = link & 0xffffff;
    switch (dma)
    {
        case pause_link:
            return pause_tags[0];
        case pause_link + 4:
            return pause_tags[1];
        case fill_link:
            return background.tag;
        case transition_link:
            return effects.transition.tag;
        case flash_link:
            return effects.flash[0].tag;
        case flash_link + sizeof(POLY_F3):
            return effects.flash[1].tag;
        case copy_link:
            return terminator.copy_tag;
        case end_link:
            return terminator.end_tag;
    }
    if (dma & 3)
        abort();
    if (dma - order_link_base < order_bytes)
        return order_storage[(dma - order_link_base) / 4];
    if (dma - packet_link_base < packet_bytes)
        return packet_storage[(dma - packet_link_base) / 4];
    abort();
}

static uint32 *AllocateGpuWords(uint32 bytes)
{
    if (!bytes || bytes & 3)
        abort();
    uint32 *words = (uint32 *)gpu_packet_alloc(bytes);
    if (!words)
        abort();
    memset(words, 0, bytes);
    return words;
}

void FrameBuffers::BindPackets(uint32 address, uint32 bytes, uint32 depth)
{
    gpu_packet_free(packet_storage);
    packet_storage = AllocateGpuWords(bytes);
    packet_link_base = gpu_packet_link((uintptr)packet_storage);
    packet_base = address;
    packet_bytes = bytes;
    allocation_depth = depth;
}

void FrameBuffers::BindOrderingTables(uint32 address, uint32 bytes)
{
    gpu_packet_free(order_storage);
    order_storage = AllocateGpuWords(bytes);
    order_link_base = gpu_packet_link((uintptr)order_storage);
    order_base = address;
    order_bytes = bytes;
}

void ProjectionWorkspace::Bind(uint32 allocation, uint32 entries)
{
    if (!allocation || entries == 0 || entries > capacity)
        abort();
    count = entries;
}

ProjectedVertex *ProjectionWorkspace::Vertices(uint32 entries)
{
    if (!count || entries > count)
        abort();
    return vertices;
}

TransformedNormal *ProjectionWorkspace::Normals(uint32 entries)
{
    if (!count || entries > count)
        abort();
    return ns;
}

void FrameBuffers::ReleaseBuffers()
{
    projection.count = 0;
    gpu_packet_free(packet_storage);
    packet_storage = 0;
    packet_link_base = 0;
    gpu_packet_free(order_storage);
    order_storage = 0;
    order_link_base = 0;
    packet_bytes = 0;
    order_bytes = 0;
    allocation_depth = 0;
}

uint32 &FrameBuffers::Bucket(uint32 address, uint32 count) const
{
    uint32 offset = address - order_base;
    if (!order_storage || (offset & 3) != 0 || offset >= order_bytes || !count || count > (order_bytes - offset) / sizeof(uint32))
        abort();
    return order_storage[offset / 4];
}

void FrameBuffers::BindLoadingPages()
{
    // the loading screen uses the higher packet page first
    const uint32 packet_start = 0x801ec000;
    const uint32 page_bytes = 0x8000;
    const uint32 page_limit = page_bytes - 0x24;
    packet_pages[0] = packet_start + page_bytes;
    packet_pages[1] = packet_start;
    BindPackets(packet_start, 2 * page_bytes, 0);
    BindOrderingTables(loading_table_base, 2 * loading_table_bytes);
    Page(packet_pages[0]).end = packet_pages[0] + page_limit;
    Page(packet_pages[1]).end = packet_pages[1] + page_limit;
}

void FrameBuffers::SelectPacketPage(uint32 page)
{
    active_packets = packet_pages[PageIndex(page)];
    PacketPage &sel = Page(active_packets);
    sel.next = active_packets + 12;
    sel.count = 0;
}

uint32 FrameBuffers::MeasurePacketBytes()
{
    FUNCTION_MARKER(0x800126f4, "SLUS_008.06");
    used_packet_bytes = Page(active_packets).next - 12 - active_packets;
    return used_packet_bytes;
}

uint32 FrameBuffers::BeginFrame()
{
    FUNCTION_MARKER(0x800269A0, "SLUS_008.06");
    uint32 page = PageIndex(game_progress.render_buffer);
    matrix_cursor.index = page * matrices_per_page;
    matrix_cursor.bound = true;
    matrix_limit = matrix_cursor.Advance(matrices_per_page - 1);
    SelectPacketPage(page);
    return active_packets;
}

uint32 FrameBuffers::CompactOrderingTable(uint32 current, uint32 stop)
{
    FUNCTION_MARKER(0x80027b4c, "SLUS_008.06");
    ClearOrderingTable(pause_tags, 2);
    current = gpu_packet_link((uintptr)&Bucket(current));
    stop = gpu_packet_link((uintptr)&Bucket(stop));
    uint32 boundary = pause_tags[0] & 0xffffff;
    uint32 *tail = &pause_tags[1];
    bool gap = true;
    while (current != boundary)
    {
        if (current == stop)
            break;
        uint32 &header = PacketTag(current);
        if ((header & 0xff000000) != 0)
        {
            if (gap)
                *tail = (*tail & 0xff000000) | (current & 0xffffff);
            gap = false;
            tail = &header;
        }
        else
            gap = true;
        current = header & 0xffffff;
    }
    *tail = (*tail & 0xff000000) | pause_link;
    return pause_link;
}

uint32 FrameBuffers::RelocatePacketLinks(uint32 offset)
{
    FUNCTION_MARKER(0x80027c48, "SLUS_008.06");
    uint32 *tag = &PacketTag(pause_tags[1]);
    uint32 result = *tag;
    uint32 next = result & 0xffffff;
    while (next != pause_link)
    {
        uint32 adjusted = next + offset;
        *tag = (*tag & 0xff000000) | (adjusted & 0xffffff);
        tag = &PacketTag(adjusted);
        result = *tag;
        next = result & 0xffffff;
    }
    return result;
}

uint32 FrameBuffers::CapturePauseFrame()
{
    FUNCTION_MARKER(0x80027ca4, "SLUS_008.06");
    uint32 page = 1 - game_progress.render_buffer;
    uint32 result = game_progress.game_flags & 0x400000;
    if (result != 0)
        return result;
    (uint32) DrawSync(0);
    uint32 packet_page0 = packet_pages[0];
    uint32 packet_page1 = packet_pages[1];
    saved_packet_pages[0] = packet_page0;
    saved_packet_pages[1] = packet_page1;
    uint32 count = game_progress.ordering_bucket_count;
    uint32 table = ordering_tables;
    table += (page * (count + 0x80)) << 2;
    CompactOrderingTable(table + (count << 2) + 0x1fc, table + 0x200);
    uint32 words;
    if (page == 0)
    {
        uint32 end = Page(packet_page1).next;
        words = (uint32)((sint32)(end - 0xc - packet_page1) >> 2);
        memmove(Packets<uint32>(packet_page0 + 12, words), Packets<uint32>(packet_page1 + 12, words), words << 2);
        RelocatePacketLinks(packet_page0 - packet_page1);
    }
    else
    {
        uint32 end = Page(packet_page0).next;
        words = (uint32)((sint32)(end - 0xc - packet_page0) >> 2);
    }
    packet_page0 += (words << 2) + 0xc;
    packet_pages[0] = packet_page0;
    uint32 size = packet_capacity_words;
    uint32 offset = (uint32)((sint32)((size << 1) - words) >> 1);
    offset = (offset << 2) - 0x24;
    packet_page1 = packet_page0 + offset;
    packet_pages[1] = packet_page1;
    Page(packet_page0).end = packet_page1;
    Page(packet_page0).next = packet_page0 + 0xc;
    Page(packet_page0).count = 0;
    Page(packet_page1).end = packet_page1 + offset;
    Page(packet_page1).next = packet_page1 + 0xc;
    Page(packet_page1).count = 0;
    uint32 sel = packet_pages[PageIndex(page)];
    active_packets = sel;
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
    (uint32) DrawSync(0);
    ClearOrderingTable(pause_tags, 2);
    uint32 packet_page0 = saved_packet_pages[0];
    uint32 packet_page1 = saved_packet_pages[1];
    packet_pages[0] = packet_page0;
    packet_pages[1] = packet_page1;
    Page(packet_page1).count = 0;
    Page(packet_page0).count = 0;
    uint32 size = packet_capacity_words;
    Page(packet_page0).end = packet_page0 + (size << 2) + 0xc;
    Page(packet_page0).next = packet_page0 + 0xc;
    Page(packet_page1).end = packet_page1 + (size << 2) + 0xc;
    Page(packet_page1).next = packet_page1 + 0xc;
    uint32 page = 1 - game_progress.render_buffer;
    uint32 flags = game_progress.game_flags;
    result = packet_pages[PageIndex(page)];
    game_progress.game_flags = flags & 0xffbfffff;
    active_packets = result;
    return result;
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

void FrameBuffers::ClearOrderingTable(uint32 *table, uint32 count)
{
    ClearOTagR(table, (sint32)count);
    terminator.copy_tag = 0x04000000 | end_link;
    table[0] = copy_link;
}
