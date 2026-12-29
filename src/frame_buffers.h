#ifndef FRAME_BUFFERS_H
#define FRAME_BUFFERS_H

#include <stddef.h>
#include <stdlib.h>

#include "game_vectors.h"
#include "xport.h"
#include "psx.h"
#include "collision_state.h"

struct ProjectedVertex
{
    uint32 xy;
    uint32 depth;
};

typedef char ProjectionMatrixSize[sizeof(MATRIX) == 32 ? 1 : -1];
typedef char ProjectedVertexSize[sizeof(ProjectedVertex) == 8 ? 1 : -1];

struct SplitVertex;
struct ClipTexture;
struct PacketPage;

// shared PsyQ scratch at byte 0x88 overlaps animation, projection and collision work
struct TerrainScratch
{
    uint32 model_entry;
    uint32 reserved_8c[2];
    uint32 packet_limit;
    uint32 reserved_98[2];
    uint32 model_end;
    uint32 return_site;
    uint32 reserved_a8[9];
    uint32 depth_bias;
    uint32 reserved_d0[3];
    uint32 packet_cursor;

    union
    {
        uint32 v0_g;
        uint32 screen0;
    };

    union
    {
        uint32 edge_extent;
        uint32 screen1;
    };

    union
    {
        uint32 v1_r;
        uint32 strip_color1;
    };

    uint32 projection;
    uint32 face_flags;

    union
    {
        uint32 bound;
        uint32 strip_color2;
    };

    uint32 address_mask;

    union
    {
        uint32 depth_offset;
        uint32 vertex2_addr;
    };

    uint32 continuation;
    uint32 colors;
    uint32 reserved_108[83];
    uint32 midpoint_uv[3];
    uint32 reserved_260[51];
    uint32 nested_midpoint_uv[3];

    uint32 ClipTerrainTriangle(const SplitVertex &v0, const SplitVertex &v1, const SplitVertex &v2, const ClipTexture &texture, PacketPage &page, uint32 order_table, uint32 level);
    uint32 SubdivideTerrainTriangle(uint32 packet, uint32 order_table, uint32 level, const ClipTexture *inherited = 0);
};

typedef char TerrainScratchLayout[offsetof(TerrainScratch, packet_limit) == 0x0c && offsetof(TerrainScratch, model_end) == 0x18 && offsetof(TerrainScratch, depth_bias) == 0x44 && offsetof(TerrainScratch, packet_cursor) == 0x54 && offsetof(TerrainScratch, colors) == 0x7c && offsetof(TerrainScratch, midpoint_uv) == 0x1cc && offsetof(TerrainScratch, nested_midpoint_uv) == 0x2a4 && sizeof(TerrainScratch) == 0x2b0 && 0x88 + sizeof(TerrainScratch) <= 0x400 ? 1 : -1];

union PackedGeometryVector
{
    sint16 component[4];
    uint32 packed[2];
};

union GeometryMatrix
{
    MATRIX matrix;
    uint32 packed[8];
};

struct NearestPointWork
{
    MATRIX basis;
    PackedGeometryVector direction;
    uint32 reserved_28[2];
    uint32 products[3];
};

struct PlaneDistanceWork
{
    Vector3s start;
    Vector3s delta;
    uint32 products[3];
};

struct VisibilityWork
{
    uint32 projected[2][3];
    Vector3s camera;
};

struct SegmentWork
{
    uint32 reserved[0x90 / 4];
    PackedGeometryVector translation;
    MATRIX parent;
    uint32 reserved_b8[0x38 / 4];
    MATRIX transforms[24];
};

struct ShadowWork
{
    uint32 reserved[0x6c / 4];
    GeometryMatrix identity;
    ProjectedVertex projected[110];
};

union ClipCoordinate
{
    uint32 packed;

    struct
    {
        UV uv;
        uint16 attribute;
    } parts;
};

struct ClipTextureLayer
{
    ClipCoordinate edge[3];
    uint32 reserved[3];
    ClipCoordinate vertex[3];
};

struct ClipUVPair
{
    ClipCoordinate *base;
    ClipCoordinate *overlay;
};

struct ClipTextureWork
{
    ClipTextureLayer base;
    uint32 reserved[3];
    ClipTextureLayer overlay;

    ClipUVPair Edge(uint32 index)
    {
        ClipUVPair result = {&base.edge[index], &overlay.edge[index]};
        return result;
    }

    ClipUVPair Vertex(uint32 index)
    {
        ClipUVPair result = {&base.vertex[index], &overlay.vertex[index]};
        return result;
    }
};

typedef char ClipTextureLayout[sizeof(ClipCoordinate) == 4 && offsetof(ClipCoordinate, parts.attribute) == 2 && offsetof(ClipTextureLayer, vertex) == 0x18 && offsetof(ClipTextureWork, overlay) == 0x30 && sizeof(ClipTextureWork) == 0x54 ? 1 : -1];

// views overlap because later passes can consume untouched lanes from earlier ones
union GeometryWorkspace
{
    CollisionWorkspace col;
    MATRIX effect;
    NearestPointWork nearest;
    MATRIX plane_basis;
    PlaneDistanceWork plane;
    VisibilityWork visibility;
    Vector3s camera_target;
    Vector3s camera_delta;
    uint32 projection[3];
    uint32 distance[3];
    SegmentWork segs;
    ShadowWork shadow;

    struct
    {
        uint32 reserved[0x64 / 4];

        union
        {
            uint32 polygon_stack;
            ClipTextureWork texture;
        };
    } clipping;

    struct
    {
        uint32 reserved[0x88 / 4];
        TerrainScratch faces;
    } terrain;

    struct
    {
        uint32 reserved[0x90 / 4];
        MATRIX parent;
    } attachment;

    struct
    {
        uint16 reserved[0x6a / 2];
        uint16 clipped_y;
        ProjectedVertex projected[113];
    } model;
};

typedef char GeometryWorkspaceLayout[offsetof(MATRIX, t) == 0x14 && sizeof(GeometryMatrix) == 32 && offsetof(NearestPointWork, direction) == 0x20 && offsetof(NearestPointWork, products) == 0x30 && offsetof(PlaneDistanceWork, products) == 0xc && offsetof(VisibilityWork, camera) == 0x18 && offsetof(SegmentWork, translation) == 0x90 && offsetof(SegmentWork, parent) == 0x98 && offsetof(SegmentWork, transforms) == 0xf0 && offsetof(ShadowWork, projected) == 0x8c && offsetof(GeometryWorkspace, clipping.texture) == 0x64 && offsetof(GeometryWorkspace, model.projected) == 0x6c && offsetof(GeometryWorkspace, terrain.faces) == 0x88 && offsetof(GeometryWorkspace, attachment.parent) == 0x90 && sizeof(GeometryWorkspace) <= 0x400 ? 1 : -1];

extern GeometryWorkspace geometry_workspace;

struct TransformedNormal
{
    uint32 axis[3];
};

struct ProjectionWorkspace
{
    // largest version 2 reservation in the level headers
    static const uint32 capacity = 782;
    uint32 count;
    ProjectedVertex vertices[capacity];
    TransformedNormal ns[capacity];

    void Bind(uint32 allocation, uint32 entries);
    ProjectedVertex *Vertices(uint32 entries);
    TransformedNormal *Normals(uint32 entries);
};

struct OrderingTerminator
{
    uint32 end_tag;
    uint32 nop[4];
    uint32 copy_tag;
    uint32 command;
    uint32 source;
    uint32 destination;
    uint32 dimensions;
};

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

struct PacketPage
{
    uint32 count;
    uint32 next;
    uint32 end;
};

typedef char PacketPageHeaderSize[sizeof(PacketPage) == 12 ? 1 : -1];

struct ModelTrianglePacket
{
    uint32 *tag;
    RGBC *colors[3];
    XY *poss[3];
    uint32 *uv[3];
    uint16 *attributes[3];
    uint32 bytes;

    void Bind(uint32 address, bool textured, bool smooth, uint32 blend_mode = 0);
    void Link(uint32 address, uint32 bucket_address, bool replace_len);
};

struct SegmentMatrixSlot
{
    // scripts can supply an unresolved value and read it back before use
    union
    {
        uint32 token;
        uint32 index;
    };

    bool bound;

    static SegmentMatrixSlot FromToken(uint32 value);

    bool Empty() const
    {
        return !bound && token == 0;
    }

    void Clear()
    {
        token = 0;
        bound = false;
    }

    uint32 Token() const;
    SegmentMatrixSlot Advance(sint32 slots) const;
    bool Beyond(const SegmentMatrixSlot &limit) const;
};

struct FrameBuffers
{
    // the two pages share a GPU allocation that is repartitioned during pause
    uint32 *packet_storage;
    uint32 packet_base;
    uint32 packet_bytes;
    uint32 packet_link_base;
    uint32 *order_storage;
    uint32 order_base;
    uint32 order_bytes;
    uint32 order_link_base;
    uint32 allocation_depth;

    uint32 MeasurePacketBytes();
    void ResetDisplayPages();
    uint32 DrawPauseBackdrop();
    uint32 SubmitSolidQuad(const RGBC &color, uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 x2, uint32 y2, uint32 x3, uint32 y3, uint32 pool, uint32 order);
    void BindPackets(uint32 address, uint32 bytes, uint32 depth);
    void BindOrderingTables(uint32 address, uint32 bytes);
    void ReleaseBuffers();
    uint32 &Bucket(uint32 address, uint32 count = 1) const;

    template <class Command>
    Command *Packets(uint32 address, uint32 count = 1) const
    {
        uint32 offset = address - packet_base;
        if (!packet_storage || (offset & 3) != 0 || offset > packet_bytes || count > (packet_bytes - offset) / sizeof(Command))
            abort();
        return (Command *)(packet_storage + offset / 4);
    }

    uint32 PacketLink(uint32 address) const
    {
        uint32 offset = address - packet_base;
        if ((offset & 3) || offset >= packet_bytes)
            abort();
        return packet_link_base + offset;
    }

    PacketPage &Page(uint32 address) const
    {
        return *Packets<PacketPage>(address);
    }

    // fixed DMA links for packets outside the two dynamic GPU ranges
    static const uint32 fill_link = 0x0a3d94;
    static const uint32 transition_link = 0x0a0c38;
    static const uint32 flash_link = transition_link + offsetof(BackgroundPackets, flash);
    static const uint32 end_link = 0x09a3d8;
    static const uint32 copy_link = end_link + offsetof(OrderingTerminator, copy_tag);
    static const uint32 pause_link = 0x0a3df4;

    DISPENV disp_pages[2];
    DRAWENV draw_pages[2];
    TILE clear_tile;
    TILE background;
    BackgroundPackets effects;
    OrderingTerminator terminator;
    uint32 pause_tags[2];

    uint32 SubmitScreenBlend(uint32 red, uint32 green, uint32 blue, uint32 blend, uint32 pool, uint32 order);
    uint32 &PacketTag(uint32 link);
    void ApplyRenderPage();
    uint32 BeginFrame();

    uint32 CompactOrderingTable(uint32 current, uint32 stop);
    uint32 RelocatePacketLinks(uint32 offset);
    uint32 CapturePauseFrame();

    static uint32 PageIndex(uint32 page)
    {
        // word, DISPENV and DRAWENV offsets wrap after 30 index bits
        uint32 index = page & 0x3fffffff;
        if (index >= 2)
            abort();
        return index;
    }

    DRAWENV &DrawPage(uint32 page)
    {
        return draw_pages[PageIndex(page)];
    }

    void ShowPage(uint32 page);
    uint32 ReleasePauseFrame();
    uint32 UseOverlayBuckets();
    uint32 RestoreSceneBuckets();
    uint32 QueueHighlightCopy(uint32 source, uint32 destination, uint32 dimensions, uint32 order_table);
    uint32 MoveSelectionHighlight(uint32 new_row_offset, uint32 old_row_offset, uint32 y, uint32 order_table);
    void SetBackgroundColor(uint8 red, uint8 green, uint8 blue);
    void LinkFlash(uint32 order_table);
    uint32 packet_pages[2];
    uint32 saved_packet_pages[2];
    uint32 active_packets;
    uint32 packet_capacity_words;
    uint32 used_packet_bytes;
    uint32 ordering_tables;
    uint32 active_order_table;
    ProjectionWorkspace projection;
    static const uint32 matrix_offset = 0x158;
    static const uint32 matrices_per_page = 400;
    static const uint32 matrix_capacity = 2 * matrices_per_page;
    MATRIX seg_matrices[matrix_capacity];
    MATRIX *MatrixSpan(SegmentMatrixSlot first_slot, uint32 count = 1);
    SegmentMatrixSlot matrix_cursor;
    SegmentMatrixSlot matrix_limit;

    void Clear();
    static const uint32 loading_table_base = 0x801ccad0;
    static const uint32 loading_buckets = 0xc00;
    static const uint32 loading_table_bytes = loading_buckets * sizeof(uint32);
    void BindLoadingPages();
    void SelectPacketPage(uint32 page);
    uint32 PresentDisplay();
    uint32 InitializeDisplay(uint32 width, uint32 height);
    static uint32 ClearScreenBuffers();
    uint32 FadeScreen();
    void BuildObjectMatrices();
    uint32 DrawResultsFade(uint32 phase);
    void ClearOrderingTable(uint32 *table, uint32 count);
};

#endif
