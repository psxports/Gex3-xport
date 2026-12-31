#include <stdlib.h>

#include "game_functions.h"
#include "hd.h"
#include "script_suspension.h"
#include "psx.h"
#include "psx_gte.h"

void TerrainVisibility::CollectVisibleTerrain(uint32 level)
{
    FUNCTION_MARKER(0x8005aecc, "SLUS_008.06");
    game_progress.frustum.planes[0].LoadGte(0);
    game_progress.frustum.planes[1].LoadGte(8);
    const sint16 *position = game_progress.camera_aim.position.component;
    xport_gte_write_data(0, (uint16)position[0] | ((uint32)(uint16)position[1] << 16));
    xport_gte_write_data(1, (uint16)position[2] | ((uint32)(uint16)position[3] << 16));
    xport_gte_execute(0x486012);
    uint32 node = level_res.Terrain(level).root;
    uint32 pending[15];
    uint32 pending_count = 0;
    uint32 count = 0;
    uint32 origins[5];
    origins[0] = xport_gte_read_data(25);
    origins[1] = xport_gte_read_data(26);
    origins[2] = xport_gte_read_data(27);
    xport_gte_execute(0x4a6012);
    uint32 limit = game_progress.frustum.far_distance;
    origins[3] = xport_gte_read_data(25);
    origins[4] = xport_gte_read_data(26);
    (void)xport_gte_read_data(27);
    for (;;)
    {
        const TerrainNode &branch = level_res.Node(node);
        uint32 flags = branch.flags;
        bool visible = false;
        if ((flags & 4) == 0)
        {
            uint16 x = (uint16)((branch.minimum.xyz.x + branch.maximum.xyz.x) >> 1);
            uint16 z = (uint16)((branch.minimum.xyz.z + branch.maximum.xyz.z) >> 1);
            uint16 y = (uint16)((branch.maximum.xyz.y + branch.minimum.xyz.y) >> 1);
            xport_gte_write_data(0, x | ((uint32)y << 16));
            xport_gte_write_data(1, z);
            xport_gte_execute(0x486012);
            uint32 radius = branch.radius;
            uint32 origin = origins[0];
            uint32 projected = xport_gte_read_data(25);
            uint32 negative_radius = 0 - radius;
            uint32 distance = projected - origin;
            uint32 upper = limit - negative_radius;
            if ((sint32)(distance - negative_radius) > 0)
            {
                uint32 side = distance - upper;
                origin = origins[1];
                if ((sint32)side < 0)
                {
                    projected = xport_gte_read_data(26);
                    distance = projected - origin;
                    side = distance - negative_radius;
                    origin = origins[2];
                    if ((sint32)side > 0)
                    {
                        projected = xport_gte_read_data(27);
                        distance = projected - origin;
                        if ((sint32)(distance - negative_radius) > 0)
                        {
                            xport_gte_execute(0x4a6012);
                            origin = origins[3];
                            projected = xport_gte_read_data(25);
                            distance = projected - origin;
                            side = distance - negative_radius;
                            origin = origins[4];
                            if ((sint32)side > 0)
                            {
                                projected = xport_gte_read_data(26);
                                distance = projected - origin;
                                visible = (sint32)(distance - negative_radius) > 0;
                            }
                        }
                    }
                }
            }
        }
        if (visible)
        {
            if ((flags & 1) != 0)
            {
                if (pending_count >= sizeof(pending) / sizeof(pending[0]))
                    abort();
                pending[pending_count++] = branch.second_child;
                node = branch.first_child_or_faces;
                continue;
            }
            this->nodes[count++] = node;
            if (count == TerrainVisibility::capacity)
                break;
        }
        if (pending_count == 0)
            break;
        node = pending[--pending_count];
    }
    this->count = count;
}

struct TerrainTexture
{
    uint32 uv[3];
};

typedef char TerrainTextureSize[sizeof(TerrainTexture) == 12 ? 1 : -1];

struct TerrainStream
{
    uint32 flags;
    uint32 frame;
    uint32 center_xy;
    uint32 center_z_radius;
    uint32 reserved;
    uint32 period;
    uint32 samples;
    uint32 entry_count;
    uint32 entries;
};

static TerrainStream *TerrainStreams(const LoadedArchiveFile &file, const TerrainHeader &header)
{
    uint32 offset = header.streams - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || header.stream_count > (file.bytes - offset) / sizeof(TerrainStream))
        abort();
    return (TerrainStream *)(file.data + offset);
}

static void SetTerrainStreamPaused(uint32 target, bool paused)
{
    const LoadedArchiveFile &file = level_res.file;
    if (file.data && target - file.address < file.bytes)
    {
        const TerrainHeader &terrain = level_res.Terrain(level_res.Header().root);
        uint32 delta = target - terrain.streams;
        uint32 index = delta / (uint32)sizeof(TerrainStream);
        if (delta % sizeof(TerrainStream) == 0 && index < terrain.stream_count)
        {
            TerrainStream &stream = TerrainStreams(file, terrain)[index];
            stream.flags = paused ? stream.flags | 2 : stream.flags & 0xfffffffd;
            return;
        }
    }
    abort();
}

uint32 TerrainStreamCommand::Resume(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80016a04, "SLUS_008.06");
    SetTerrainStreamPaused(this->target, false);
    return 2;
}

uint32 TerrainStreamCommand::Pause(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80016a24, "SLUS_008.06");
    SetTerrainStreamPaused(this->target, true);
    return 2;
}

struct TerrainStreamEntry
{
    uint32 vertex;
    uint32 base_xy;
    uint32 base_z_phase;
};

struct TerrainSample
{
    sint16 x, y, z;
};

typedef char TerrainStreamSize[sizeof(TerrainStream) == 36 ? 1 : -1];
typedef char TerrainStreamEntrySize[sizeof(TerrainStreamEntry) == 12 ? 1 : -1];
typedef char TerrainSampleSize[sizeof(TerrainSample) == 6 ? 1 : -1];

struct TerrainMesh
{
    const LevelResourceList &resources;
    const TerrainHeader &header;
    TerrainVertex *vertices;

    void AnimateVisibleStreams(const CameraFrustum &frustum);

    TerrainMesh(const LevelResourceList &level, const TerrainHeader &terrain) : resources(level), header(terrain), vertices(level.TerrainVertices(terrain))
    {
    }

    const TerrainVertex *Vertex(uint32 index) const
    {
        if (index >= header.vertex_count)
            abort();
        return vertices + index;
    }

    uint32 &Color(uint32 base, uint32 index) const
    {
        uint32 offset = base - resources.file.address;
        if (index >= header.color_count || (offset & 3) != 0 || offset > resources.file.bytes || index >= (resources.file.bytes - offset) / sizeof(uint32))
            abort();
        return ((uint32 *)(resources.file.data + offset))[index];
    }

    const TerrainTexture *Texture(const LevelCollisionFace &face) const
    {
        uint32 offset = header.texs + (uint16)face.terrain_sequence - resources.file.address;
        if ((offset & 3) != 0 || offset > resources.file.bytes || resources.file.bytes - offset < sizeof(TerrainTexture))
            abort();
        return (const TerrainTexture *)(resources.file.data + offset);
    }
};

void TerrainMesh::AnimateVisibleStreams(const CameraFrustum &frustum)
{
    FUNCTION_MARKER(0x8005b0f0, "SLUS_008.06");
    const LoadedArchiveFile &file = resources.file;
    uint32 stream_count = header.stream_count;
    uint32 view_x = frustum.planes[0].origin[0];
    if (stream_count == 0)
        return;
    uint32 view_y = frustum.planes[0].origin[1];
    uint32 view_z = frustum.planes[0].origin[2];
    uint32 light_x = frustum.planes[1].origin[0];
    uint32 light_y = frustum.planes[1].origin[1];
    uint32 view_width = frustum.far_distance;
    frustum.planes[0].LoadGte(0);
    frustum.planes[1].LoadGte(8);
    TerrainStream *stream = TerrainStreams(file, header);
    TerrainStream *end = stream + stream_count;
    do
    {
        uint32 flags = stream->flags;
        uint32 packed_radius = stream->center_z_radius;
        if ((flags & 2) == 0)
        {
            uint32 frame = stream->frame;
            xport_gte_write_data(0, stream->center_xy);
            xport_gte_write_data(1, packed_radius & 0xffff);
            uint32 negative_radius = 0 - (uint32)((sint32)packed_radius >> 16);
            ++frame;
            xport_gte_execute(0x486012);
            uint32 period = stream->period;
            uint32 x = xport_gte_read_data(9) - view_x;
            bool visible = (sint32)(x - negative_radius) > 0;
            if (visible)
            {
                uint32 upper = x - (view_width - negative_radius);
                uint32 y = xport_gte_read_data(10);
                visible = (sint32)upper < 0;
                if (visible)
                {
                    y -= view_y;
                    uint32 z = xport_gte_read_data(11);
                    visible = (sint32)(y - negative_radius) > 0;
                    if (visible)
                        visible = (sint32)(z - view_z - negative_radius) > 0;
                }
            }
            if (visible)
            {
                xport_gte_execute(0x4a6012);
                if ((sint32)(frame - period) >= 0)
                    frame -= period;
                stream->frame = frame;
                uint32 x = xport_gte_read_data(9) - light_x;
                uint32 y = xport_gte_read_data(10);
                visible = (sint32)(x - negative_radius) > 0;
                if (visible)
                    visible = (sint32)(y - light_y - negative_radius) > 0;
            }
            if (!visible)
                flags &= 0xfffffffe;
            else
            {
                uint32 color_stream = flags & 4;
                flags |= 1;
                uint32 entry_count = stream->entry_count;
                if (entry_count != 0)
                {
                    uint32 entry_offset = stream->entries - file.address;
                    if ((entry_offset & 3) != 0 || entry_offset > file.bytes || entry_count > (file.bytes - entry_offset) / sizeof(TerrainStreamEntry))
                        abort();
                    const TerrainStreamEntry *entry = (const TerrainStreamEntry *)(file.data + entry_offset);
                    const TerrainStreamEntry *entry_end = entry + entry_count;
                    period = stream->period;
                    uint32 sample_offset = stream->samples - file.address;
                    if ((sample_offset & 1) != 0 || sample_offset > file.bytes || period > (file.bytes - sample_offset) / sizeof(TerrainSample))
                        abort();
                    const TerrainSample *samples = (const TerrainSample *)(file.data + sample_offset);
                    do
                    {
                        uint32 phase = entry->base_z_phase;
                        uint32 base = entry->base_xy;
                        uint32 vertex_offset = entry->vertex - header.vertices;
                        if (vertex_offset % sizeof(TerrainVertex) != 0 || vertex_offset / sizeof(TerrainVertex) >= header.vertex_count)
                            abort();
                        TerrainVertex &destination = vertices[vertex_offset / sizeof(TerrainVertex)];
                        uint32 sample_index = (phase >> 16) + frame;
                        if ((sint32)sample_index >= (sint32)period)
                            sample_index -= period;
                        if (sample_index >= period)
                            abort();
                        const TerrainSample &sample = samples[sample_index];
                        uint32 z = (phase & 0xffff) + (uint32)sample.z;
                        if (color_stream != 0)
                        {
                            if ((sint32)z < 0)
                                z = 0;
                            if ((sint32)z > 255)
                                z = 255;
                            uint32 y = (base >> 16) + (uint32)sample.y;
                            uint32 color_index = destination.color;
                            if ((sint32)y < 0)
                                y = 0;
                            if ((sint32)y > 255)
                                y = 255;
                            uint32 x = (base & 0xffff) + (uint32)sample.x;
                            uint32 &output = Color(header.colors, color_index);
                            uint32 command = output >> 24;
                            if ((sint32)x < 0)
                                x = 0;
                            if ((sint32)x > 255)
                                x = 255;
                            output = (z << 16) | (y << 8) | x | (command << 24);
                        }
                        else
                        {
                            uint32 y = (base >> 16) + (uint32)sample.y;
                            uint32 x = (base & 0xffff) + (uint32)sample.x;
                            // keep the high bits of x in the combined coordinate
                            uint32 xy = x | (y << 16);
                            destination.x = (sint16)xy;
                            destination.y = (sint16)(xy >> 16);
                            destination.z = (sint16)z;
                        }
                        ++entry;
                    } while (entry < entry_end);
                }
            }
        }
        stream->flags = flags;
        ++stream;
    } while (stream < end);
}

void GameProgress::UpdateVisibleStreams()
{
    FUNCTION_MARKER(0x80026cac, "SLUS_008.06");
    stream_anim_stage = 1;
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    TerrainMesh mesh(level_res, terrain);
    mesh.AnimateVisibleStreams(frustum);
    stream_anim_stage = 1;
}

struct TerrainRenderState
{
    uint32 depth_shift;
    uint32 depth_limit;
    uint32 fog_start;
    uint32 overlay_start;
    const TerrainFog *fog;
    const LevelSurfaceMaterial *materials;
    const EnvironmentMap *environment;
    uint32 packet_cursor;
    uint32 packet_limit;
    uint32 model_entry;
    uint32 model_end;
    uint32 colors;

    void RenderTerrainFaces(const TerrainNode &leaf, const TerrainMesh &mesh, uint32 order_table, uint32 return_site);
};

struct TrianglePacketState
{
    uint32 packet_cursor;
    uint32 v0_g;
    uint32 edge_extent;
    uint32 v1_r;
    uint32 projection;
    uint32 face_flags;
    uint32 bound;
    uint32 address_mask;
    uint32 depth_offset;
    uint32 colors;

    uint32 SubmitTerrainTriangle(const TerrainRenderState &render, uint32 flag_mask, uint32 packet_tag, uint32 order_table, TerrainScratch &scratch, uint32 return_site);
};

struct SplitVertex
{
    uint32 xy;
    uint32 z;
    uint32 uv;
    uint32 color;
};

static uint32 AverageEdgeColor(const SplitVertex &v0, const SplitVertex &v1, uint32 command)
{
    uint32 color = command & 0xff000000;
    for (uint32 shift = 0; shift < 24; shift += 8)
    {
        uint32 component = (v0.color >> shift & 0xff) + (v1.color >> shift & 0xff);
        color |= (component >> 1) << shift;
    }
    return color;
}

static void AverageSplitEdge(SplitVertex &edge, const SplitVertex &v0, const SplitVertex &v1, uint32 attributes, uint32 command)
{
    sint32 x = ((sint16)v0.xy + (sint16)v1.xy) >> 1;
    sint32 y = ((sint16)(v0.xy >> 16) + (sint16)(v1.xy >> 16)) >> 1;
    edge.xy = (uint16)x | (uint32)y << 16;
    edge.z = (uint16)(((sint16)v0.z + (sint16)v1.z) >> 1);
    uint32 u = ((v0.uv & 0xff) + (v1.uv & 0xff)) >> 1;
    uint32 v = ((v0.uv >> 8 & 0xff) + (v1.uv >> 8 & 0xff)) >> 1;
    edge.uv = attributes & 0xffff0000 | v << 8 | u;
    edge.color = AverageEdgeColor(v0, v1, command);
}

struct ClipTexture
{
    uint16 pal;
    uint16 page;
};

struct ClipPosition
{
    uint32 x;
    uint32 y;
    uint32 z;
};

static void BisectClipEdge(SplitVertex &edge, const SplitVertex &v0, const SplitVertex &v1, uint32 command)
{
    // clipping rounds negative midpoints toward zero
    sint32 x = ((sint16)v0.xy + (sint16)v1.xy) / 2;
    sint32 y = ((sint16)(v0.xy >> 16) + (sint16)(v1.xy >> 16)) / 2;
    edge.xy = (uint16)x | (uint32)y << 16;
    edge.z = (uint16)(((sint16)v0.z + (sint16)v1.z) / 2);
    edge.color = AverageEdgeColor(v0, v1, command);
}

struct TerrainPacket
{
    uint32 *tag;
    POINT_CT *points;

    void Bind(FrameBuffers &buffers, uint32 address, bool quad)
    {
        if (quad)
        {
            POLY_GT4 *packet = buffers.Packets<POLY_GT4>(address);
            tag = &packet->tag;
            points = packet->p;
        }
        else
        {
            POLY_GT3 *packet = buffers.Packets<POLY_GT3>(address);
            tag = &packet->tag;
            points = packet->p;
        }
    }
};

template <int Points>
struct TerrainShadePacket
{
    uint32 tag;
    uint32 mode;
    POINT_C points[Points];
};

struct TerrainShade
{
    uint32 *tag;
    uint32 *mode;
    POINT_C *points;

    void Bind(FrameBuffers &buffers, uint32 address, bool quad)
    {
        if (quad)
        {
            typedef TerrainShadePacket<4> QuadShadePacket;
            QuadShadePacket *packet = buffers.Packets<QuadShadePacket>(address);
            tag = &packet->tag;
            mode = &packet->mode;
            points = packet->points;
        }
        else
        {
            typedef TerrainShadePacket<3> TriangleShadePacket;
            TriangleShadePacket *packet = buffers.Packets<TriangleShadePacket>(address);
            tag = &packet->tag;
            mode = &packet->mode;
            points = packet->points;
        }
    }
};

typedef char TerrainTextureSizes[sizeof(POLY_GT3) == 40 && sizeof(POLY_GT4) == 52 && sizeof(POLY_FT3) == 32 ? 1 : -1];
typedef char TerrainShadeSizes[sizeof(TerrainShadePacket<3>) == 32 && sizeof(TerrainShadePacket<4>) == 40 ? 1 : -1];

uint32 TerrainScratch::ClipTerrainTriangle(const SplitVertex &v0, const SplitVertex &v1, const SplitVertex &v2, const ClipTexture &texture, PacketPage &page, uint32 order_table, uint32 level)
{
    FUNCTION_MARKER(0x8001eb54, "SLUS_008.06");
    const SplitVertex *vertices[3] = {&v0, &v1, &v2};
    ClipPosition transformed[3];
    uint32 screen[4];
    uint32 bias = this->depth_bias;
    bias <<= 4;
    for (uint32 index = 0; index < 3; ++index)
    {
        const SplitVertex &vertex = *vertices[index];
        xport_gte_write_data(0, vertex.xy);
        xport_gte_write_data(1, vertex.z);
        xport_gte_execute(0x480012);
        transformed[index].x = xport_gte_read_data(25);
        transformed[index].y = xport_gte_read_data(26);
        transformed[index].z = xport_gte_read_data(27);
    }
    if ((sint32)transformed[0].z < 320 && (sint32)transformed[1].z < 320 && (sint32)transformed[2].z < 320)
        return 2;
    sint32 maximum_depth = 320;
    uint32 packet = page.next;
    POLY_GT4 &output = *game_progress.frame_buffers.Packets<POLY_GT4>(packet);
    uint32 count = 0;
    uint32 common_outcode = 0xffff;

    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 next = index + 1;
        if (next >= 3)
            next = 0;
        bool visible = (sint32)transformed[index].z >= 320;
        bool next_visible = (sint32)transformed[next].z >= 320;
        if (visible)
        {
            const SplitVertex &vertex = *vertices[index];
            xport_gte_write_data(0, vertex.xy);
            xport_gte_write_data(1, vertex.z);
            xport_gte_execute(0x180001);
            output.p[count].uv_attr = vertex.uv;
            output.p[count].rgbc.rgbc = vertex.color;
            output.p[count].xy.xy = xport_gte_read_data(14);
            screen[count] = xport_gte_read_data(14);
            uint32 depth = xport_gte_read_data(19) + bias;
            if (maximum_depth < (sint32)depth)
                maximum_depth = (sint32)depth;
            sint32 x = output.p[count].xy.x;
            sint32 y = output.p[count].xy.y;
            uint32 outcode = (uint32)x >> 31;
            if (y < 0)
                outcode |= 2;
            if (x >= 513)
                outcode |= 4;
            if (y >= 241)
                outcode |= 8;
            common_outcode &= outcode;
            ++count;
        }
        if (visible != next_visible)
        {
            uint32 cur_z = transformed[index].z;
            uint32 next_z = transformed[next].z;
            uint32 numerator = (cur_z - 320) << 12;
            uint32 denominator = cur_z - next_z;
            uint32 quotient;
            if (denominator == 0)
                quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
            else if (numerator == 0x80000000 && denominator == 0xffffffff)
                quotient = 0x80000000;
            else
                quotient = (uint32)((sint32)numerator / (sint32)denominator);
            uint32 next_x = transformed[next].x;
            uint32 cur_x = transformed[index].x;
            uint32 weight = (sint32)quotient < 0 ? 0 - quotient : quotient;
            uint32 product = (next_x - cur_x) * weight;
            uint32 complement = 0x1000 - weight;
            if ((sint32)product < 0)
                product += 0xfff;
            uint32 projected = cur_x + (uint32)((sint32)product >> 12) + 0x100;
            if ((sint32)projected >= 1024)
                projected = 1023;
            if ((sint32)projected < -1023)
                projected = (uint32)-1023;
            output.p[count].xy.x = (sint16)projected;
            uint32 next_y = transformed[next].y;
            uint32 cur_y = transformed[index].y;
            product = (next_y - cur_y) * weight;
            if ((sint32)product < 0)
                product += 0xfff;
            projected = cur_y + (uint32)((sint32)product >> 12) + 0x78;
            if ((sint32)projected >= 1024)
                projected = 1023;
            if ((sint32)projected < -1023)
                projected = (uint32)-1023;
            output.p[count].xy.y = (sint16)projected;
            for (uint32 attribute = 0; attribute < 2; ++attribute)
            {
                uint32 channels = attribute == 0 ? 2 : 3;
                uint32 samples[3];
                uint32 sample = attribute == 0 ? vertices[index]->uv : vertices[index]->color;
                xport_gte_write_data(8, complement);
                for (uint32 channel = 0; channel < channels; ++channel)
                {
                    samples[channel] = (sample >> (channel * 8)) & 0xff;
                }
                for (uint32 channel = 0; channel < channels; ++channel)
                {
                    xport_gte_write_data(9 + channel, samples[channel]);
                }
                xport_gte_execute(0x198003d);
                xport_gte_write_data(8, weight);
                sample = attribute == 0 ? vertices[next]->uv : vertices[next]->color;
                for (uint32 channel = 0; channel < channels; ++channel)
                {
                    samples[channel] = (sample >> (channel * 8)) & 0xff;
                }
                for (uint32 channel = 0; channel < channels; ++channel)
                {
                    xport_gte_write_data(9 + channel, samples[channel]);
                }
                xport_gte_execute(0x1a8003e);
                for (uint32 channel = 0; channel < channels; ++channel)
                {
                    samples[channel] = xport_gte_read_data(9 + channel);
                }
                if (attribute == 0)
                {
                    output.p[count].uv.u = (uint8)samples[0];
                    output.p[count].uv.v = (uint8)samples[1];
                }
                else
                {
                    output.p[count].rgbc.r = (uint8)samples[0];
                    output.p[count].rgbc.g = (uint8)samples[1];
                    output.p[count].rgbc.b = (uint8)samples[2];
                }
            }
            screen[count] = output.p[count].xy.xy;
            sint32 x = output.p[count].xy.x;
            sint32 y = output.p[count].xy.y;
            uint32 outcode = (uint32)x >> 31;
            if (y < 0)
                outcode |= 2;
            if (x >= 513)
                outcode |= 4;
            if (y >= 241)
                outcode |= 8;
            common_outcode &= outcode;
            ++count;
        }
    }
    if (common_outcode != 0)
        return 2;
    uint32 shift = game_progress.depth_bucket_shift;
    sint32 depth_limit = (sint32)game_progress.ordering_bucket_count;
    maximum_depth >>= shift & 31;
    if (maximum_depth >= depth_limit)
        return 2;
    if ((sint32)level <= 0)
    {
        bool subdiv = false;
        for (uint32 index = 0; index < count; ++index)
        {
            uint32 next = index + 1;
            if (next >= count)
                next = 0;
            sint32 current = (sint16)screen[index];
            sint32 adjacent = (sint16)screen[next];
            sint32 difference = current - adjacent;
            if (difference < 0)
                difference = -difference;
            if (difference >= 1024)
            {
                subdiv = true;
                break;
            }
            current = (sint16)(screen[index] >> 16);
            adjacent = (sint16)(screen[next] >> 16);
            difference = current - adjacent;
            if (difference < 0)
                difference = -difference;
            if (difference >= 512)
            {
                subdiv = true;
                break;
            }
        }
        if (!subdiv && count == 4)
        {
            sint32 current = (sint16)screen[3];
            sint32 adjacent = (sint16)screen[1];
            sint32 difference = current - adjacent;
            if (difference < 0)
                difference = -difference;
            if (difference >= 1024)
                subdiv = true;
            else
            {
                current = (sint16)(screen[3] >> 16);
                adjacent = (sint16)(screen[1] >> 16);
                difference = current - adjacent;
                if (difference < 0)
                    difference = -difference;
                subdiv = difference >= 512;
            }
        }
        if (subdiv)
        {
            if (level == 0xffffffff)
                return 4;
            xport_gte_write_data(0, v0.xy);
            xport_gte_write_data(1, v0.z);
            xport_gte_write_data(2, v1.xy);
            xport_gte_write_data(3, v1.z);
            xport_gte_write_data(4, v2.xy);
            xport_gte_write_data(5, v2.z);
            output.p[0].uv_attr = v0.uv;
            output.p[1].uv_attr = v1.uv;
            output.p[2].uv_attr = v2.uv;
            SubdivideTerrainTriangle(packet, order_table, 1, &texture);
            return 1;
        }
    }
    uint32 packet_size;
    uint32 tag;
    if (count == 3)
    {
        uint32 color = v0.color;
        uint32 command = (uint32)((sint32)color >> 24);
        output.p[0].rgbc.code = (uint8)command;
        if ((command & 0x34) != 0x34 || (output.p[0].rgbc.code & 0xcb) >= 4)
        {
            output.tag = (output.tag & 0xffffff) | (9u << 24);
            output.p[0].rgbc.code = 0x34;
        }
        packet_size = 0x28;
        tag = 0x09000000;
    }
    else if (count == 4)
    {
        uint32 color = v0.color;
        POINT_CT saved_corner2 = output.p[2];
        uint32 command = (uint32)((sint32)color >> 24) | 8;
        output.p[0].rgbc.code = (uint8)command;
        output.p[2] = output.p[3];
        output.p[3] = saved_corner2;
        if ((command & 0x3c) != 0x3c || (output.p[0].rgbc.code & 0xc3) >= 4)
        {
            output.tag = (output.tag & 0xffffff) | (12u << 24);
            output.p[0].rgbc.code = 0x3c;
        }
        packet_size = 0x34;
        tag = 0x0c000000;
    }
    else
        return 2;
    output.p[0].attr = texture.pal;
    output.p[1].attr = texture.page;
    uint32 entry = order_table + ((uint32)maximum_depth << 2);
    uint32 &bucket = game_progress.frame_buffers.Bucket(entry);
    output.tag = (bucket & 0xffffff) | tag;
    bucket = game_progress.frame_buffers.PacketLink(packet);
    page.next += packet_size;
    ++page.count;
    return 1;
}

uint32 TerrainScratch::SubdivideTerrainTriangle(uint32 packet, uint32 order_table, uint32 level, const ClipTexture *inherited)
{
    FUNCTION_MARKER(0x8001f3bc, "SLUS_008.06");
    FrameBuffers &buffers = game_progress.frame_buffers;
    PacketPage &page = buffers.Page(buffers.active_packets);
    POLY_GT3 &input = *buffers.Packets<POLY_GT3>(packet);
    SplitVertex vertices[6];
    page.next = packet;
    ClipTexture texture;
    if (level == 1)
        texture = *inherited;
    else
    {
        texture.pal = input.p[0].attr;
        texture.page = input.p[1].attr;
    }
    for (uint32 word = 0; word < 6; ++word)
    {
        uint32 packed_coord = xport_gte_read_data(word);
        if ((word & 1) != 0)
            vertices[word / 2].z = packed_coord;
        else
            vertices[word / 2].xy = packed_coord;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        vertices[i].uv = input.p[i].uv_attr;
        vertices[i].color = input.p[i].rgbc.rgbc;
    }
    if ((sint32)level < 0)
    {
        const POLY_GT3 saved = input;
        uint32 result = ClipTerrainTriangle(vertices[0], vertices[1], vertices[2], texture, page, order_table, level);
        if (result == 1)
            return page.next;
        input = saved;
        level = 0;
    }
    uint32 *midpoint_uv = level == 1 ? this->nested_midpoint_uv : this->midpoint_uv;
    ++level;
    for (uint32 edge = 0; edge < 3; ++edge)
    {
        const SplitVertex &left = vertices[edge];
        const SplitVertex &right = vertices[(edge + 1) % 3];
        SplitVertex &midpoint = vertices[3 + edge];
        BisectClipEdge(midpoint, left, right, vertices[0].color);
        // only the two low bytes are replaced in each scratch word
        uint32 u = ((left.uv & 0xff) + (right.uv & 0xff)) >> 1;
        uint32 v = (((left.uv >> 8) & 0xff) + ((right.uv >> 8) & 0xff)) >> 1;
        midpoint_uv[edge] = (midpoint_uv[edge] & 0xffff0000) | (v << 8) | u;
        midpoint.uv = midpoint_uv[edge];
    }
    uint32 result = ClipTerrainTriangle(vertices[0], vertices[3], vertices[5], texture, page, order_table, level);
    result |= ClipTerrainTriangle(vertices[5], vertices[4], vertices[2], texture, page, order_table, level);
    result |= ClipTerrainTriangle(vertices[3], vertices[4], vertices[5], texture, page, order_table, level);
    result |= ClipTerrainTriangle(vertices[3], vertices[1], vertices[4], texture, page, order_table, level);
    if ((result & 5) == 4)
        return 0;
    return page.next;
}

uint32 TrianglePacketState::SubmitTerrainTriangle(const TerrainRenderState &render, uint32 flag_mask, uint32 packet_tag, uint32 order_table, TerrainScratch &scratch, uint32 return_site)
{
    FUNCTION_MARKER(0x80084c68, "SLUS_008.06");
    uint32 flags = xport_gte_read_control(31);
    this->bound = 0x1000000;
    if ((flags & flag_mask) == 0)
    {
        xport_gte_execute(0x1400006);
        this->bound = 0x1000200;
        uint32 scr_xy0 = xport_gte_read_data(12);
        this->projection = xport_gte_read_data(13);
        uint32 scr_xy2 = xport_gte_read_data(14);
        uint32 outside = scr_xy0 & this->projection & scr_xy2 & 0x80008000;
        uint32 remaining_xy0 = this->bound - scr_xy0;
        if (outside != 0)
            return 0;
        outside = remaining_xy0 & 0x80008000;
        this->projection = this->bound - this->projection;
        outside &= this->projection;
        uint32 remaining_xy2 = this->bound - scr_xy2;
        if ((outside & remaining_xy2) != 0)
            return 0;
        uint32 facing = xport_gte_read_data(24);
        if ((this->face_flags & 0x400) != 0)
            facing = 0u - facing;
        if ((sint32)facing >= 0)
            return 1;
        uint32 max_depth01 = xport_gte_read_data(17);
        uint32 depth1 = xport_gte_read_data(18);
        this->projection = xport_gte_read_data(19);
        uint32 shift = render.depth_shift;
        if ((sint32)depth1 >= (sint32)max_depth01)
            max_depth01 = depth1;
        if ((sint32)max_depth01 >= (sint32)this->projection)
            this->projection = max_depth01;
        this->projection >>= shift & 31;
        this->depth_offset = this->projection << 2;
        uint32 bias = (uint32)(sint8)scratch.depth_bias;
        this->projection = render.depth_limit;
        this->depth_offset += bias << 4;
        if ((sint32)this->depth_offset >= (sint32)this->projection || (sint32)this->depth_offset < 0)
            return 0;
        this->projection = xport_gte_read_data(12);
        this->bound = xport_gte_read_data(13);
        uint32 edge_xy2 = xport_gte_read_data(14);
        uint32 y0 = (uint32)((sint32)this->projection >> 16);
        uint32 y1 = (uint32)((sint32)this->bound >> 16);
        uint32 y2 = (uint32)((sint32)edge_xy2 >> 16);
        uint32 difference01 = y0 - y1;
        uint32 difference21 = y2 - y1;
        uint32 difference02 = y0 - y2;
        this->edge_extent = difference01 + 0x1ff;
        this->projection <<= 16;
        if ((sint32)this->edge_extent < 0)
            goto fallback;
        this->edge_extent = difference01 - 0x1ff;
        this->bound <<= 16;
        if ((sint32)this->edge_extent > 0)
            goto fallback;
        this->edge_extent = difference02 + 0x1ff;
        uint32 edge_x2 = edge_xy2 << 16;
        if ((sint32)this->edge_extent < 0)
            goto fallback;
        this->edge_extent = difference02 - 0x1ff;
        this->projection = (uint32)((sint32)this->projection >> 16);
        if ((sint32)this->edge_extent > 0)
            goto fallback;
        this->edge_extent = difference21 + 0x1ff;
        this->bound = (uint32)((sint32)this->bound >> 16);
        if ((sint32)this->edge_extent < 0)
            goto fallback;
        this->edge_extent = difference21 - 0x1ff;
        edge_x2 = (uint32)((sint32)edge_x2 >> 16);
        if ((sint32)this->edge_extent > 0)
            goto fallback;
        difference01 = this->projection - this->bound;
        this->edge_extent = difference01 + 0x3ff;
        difference02 = this->projection - edge_x2;
        if ((sint32)this->edge_extent < 0)
            goto fallback;
        this->edge_extent = difference01 - 0x3ff;
        difference21 = edge_x2 - this->bound;
        if ((sint32)this->edge_extent > 0)
            goto fallback;
        this->edge_extent = difference02 + 0x3ff;
        bool rejected = (sint32)this->edge_extent < 0;
        this->edge_extent = difference02 - 0x3ff;
        if (rejected)
            goto fallback;
        rejected = (sint32)this->edge_extent > 0;
        this->edge_extent = difference21 + 0x3ff;
        if (rejected)
            goto fallback;
        rejected = (sint32)this->edge_extent < 0;
        this->edge_extent = difference21 - 0x3ff;
        if (rejected || (sint32)this->edge_extent > 0)
            goto fallback;
        uint32 order = order_table + this->depth_offset;
        uint32 &bucket = game_progress.frame_buffers.Bucket(order);
        POLY_GT3 &packet = *game_progress.frame_buffers.Packets<POLY_GT3>(this->packet_cursor);
        uint32 prev_ot_link = bucket;
        uint32 link = game_progress.frame_buffers.PacketLink(this->packet_cursor) & this->address_mask;
        bucket = link;
        packet.tag = prev_ot_link | packet_tag;
        packet.p[0].xy.xy = xport_gte_read_data(12);
        packet.p[1].xy.xy = xport_gte_read_data(13);
        packet.p[2].xy.xy = xport_gte_read_data(14);
        this->packet_cursor += 0x28;
        return 0;
    }
fallback:
    scratch.packet_cursor = this->packet_cursor;
    scratch.v0_g = this->v0_g;
    scratch.edge_extent = this->edge_extent;
    scratch.v1_r = this->v1_r;
    scratch.projection = this->projection;
    scratch.face_flags = this->face_flags;
    scratch.bound = this->bound;
    scratch.address_mask = this->address_mask;
    scratch.depth_offset = this->depth_offset;
    scratch.continuation = return_site;
    scratch.colors = this->colors;
    uint32 replacement = scratch.SubdivideTerrainTriangle(this->packet_cursor, order_table, 0);
    this->packet_cursor = scratch.packet_cursor;
    this->v0_g = scratch.v0_g;
    this->edge_extent = scratch.edge_extent;
    this->v1_r = scratch.v1_r;
    this->projection = scratch.projection;
    this->face_flags = scratch.face_flags;
    this->bound = scratch.bound;
    this->address_mask = scratch.address_mask;
    this->depth_offset = scratch.depth_offset;
    (void)scratch.continuation;
    this->colors = scratch.colors;
    if (replacement == 0)
        return 1;
    this->packet_cursor = replacement;
    return 0;
}

void TerrainRenderState::RenderTerrainFaces(const TerrainNode &leaf, const TerrainMesh &mesh, uint32 order_table, uint32 return_site)
{
    FUNCTION_MARKER(0x800838dc, "SLUS_008.06");
    FrameBuffers &buffers = game_progress.frame_buffers;
    TerrainPacket base_packet;
    TerrainPacket overlay;
    TerrainShade shade;
    TerrainScratch &scratch = geometry_workspace.terrain.faces;
    const LevelCollisionFace *face, *face_end;
    const TerrainVertex *vertex0, *vertex1, *vertex2;
    const TerrainTexture *texture;
    uint32 face_flags, middle_color_idx, z_word;
    uint32 vertex2_addr, proj_carry, screen0, screen1, screen2;
    uint32 remaining_xy2, remaining_xy3, shifted_flags, split_depth;
    uint32 max_depth01, tri_depth1, max_depth12, quad_max_depth;
    uint32 quad_rgbc, shade_rgbc, overlay_rgbc, fog_factor;
    uint32 env_pal, overlay_uv0, overlay_uv1, overlay_uv2, overlay_uv3;
    uint32 uv1, uv2, uv3, flat_color, area, flags, carry;
    uint32 depth_work, depth_bucket, shift, table, interpolation;
    uint32 link, prev_ot_link;
    uint32 color_idx, outside_mask, strip_cmd, gte_split_flag;
    uint32 fog_threshold, overlay_threshold, fog_depth, bucket_limit;
    uint32 strip_color0, strip_color1, strip_color2, new_strip_color;
    uint32 scr_xy3, quad_depth0, quad_depth1, quad_depth2, quad_depth3, max_depth012;
    uint32 translucent_rgbc, blend_attr, material_flags, signed_bias;
    uint32 packed_uv0, packed_uv1, packed_uv2;
    uint32 address_mask, continuation, replacement;
    sint32 count;
    bool quad;
    uint32 fog1, fog2, fog3;
    uint32 split_carry = 0;
    bool restart_strip = true;
    uint32 strip_colors[3];
    scratch.return_site = return_site;
    scratch.model_entry = this->model_entry;
    scratch.packet_limit = this->packet_limit;
    scratch.model_end = this->model_end;
    count = (sint8)leaf.face_count;
    if (count == 0)
        goto finish;
    if (count < 0)
        abort();
    face = mesh.resources.TerrainFaces(mesh.header, leaf);
    face_end = face + count;
    address_mask = 0xffffff;
    continuation = return_site;
face_start:
    face_flags = face->material;
    if ((face_flags & 1) != 0)
        goto next_face;
    if ((face_flags & 0x2000) != 0 && face + 1 == face_end)
        abort();
    vertex2 = mesh.Vertex((uint16)face->indices[2]);
    if ((face_flags & 0x200) != 0)
    {
        if (restart_strip)
            goto project_three;
        strip_color2 = strip_colors[2];
        xport_gte_write_data(0, vertex2->PackedXY());
        xport_gte_write_data(1, vertex2->PackedZ());
        strip_color1 = strip_colors[1];
        strip_colors[1] = strip_color2;
        color_idx = vertex2->color;
        xport_gte_execute(0x180001);
        new_strip_color = mesh.Color(this->colors, color_idx);
        strip_colors[0] = strip_color1;
        strip_colors[2] = new_strip_color;
        goto tex_setup;
    }
project_three:
    xport_gte_write_data(4, vertex2->PackedXY());
    xport_gte_write_data(5, vertex2->PackedZ());
    vertex0 = mesh.Vertex((uint16)face->indices[0]);
    xport_gte_write_data(0, vertex0->PackedXY());
    xport_gte_write_data(1, vertex0->PackedZ());
    vertex1 = mesh.Vertex((uint16)face->indices[1]);
    z_word = vertex1->PackedZ();
    xport_gte_write_data(2, vertex1->PackedXY());
    xport_gte_write_data(3, z_word);
    middle_color_idx = z_word >> 16;
    xport_gte_execute(0x280030);
    color_idx = vertex0->color;
    strip_color1 = mesh.Color(this->colors, middle_color_idx);
    strip_color0 = mesh.Color(this->colors, color_idx);
    color_idx = vertex2->color;
    strip_colors[1] = strip_color1;
    strip_color2 = mesh.Color(this->colors, color_idx);
    strip_colors[0] = strip_color0;
    strip_colors[2] = strip_color2;
tex_setup:
    texture = mesh.Texture(*face);
    flags = xport_gte_read_control(31);
    packed_uv0 = texture->uv[0];
    uv1 = texture->uv[1];
    xport_gte_execute(0x1400006);
    base_packet.Bind(buffers, this->packet_cursor, (face_flags & 0x2000) != 0);
    base_packet.points[0].uv_attr = packed_uv0;
    uv2 = texture->uv[2];
    if ((face_flags & 0x2000) != 0)
        goto paired_face;
    quad = false;
    area = xport_gte_read_data(24);
    if ((face_flags & 0x400) != 0)
        area = 0u - area;
    if ((sint32)area >= 0)
    {
        restart_strip = false;
        goto next_face;
    }
    screen0 = xport_gte_read_data(12);
    screen1 = xport_gte_read_data(13);
    screen2 = xport_gte_read_data(14);
    if ((screen0 & screen1 & screen2 & 0x80008000) != 0)
        goto clear_strip;
    outside_mask = (0x1000200 - screen0) & 0x80008000;
    proj_carry = 0x1000200 - screen1;
    remaining_xy2 = 0x1000200 - screen2;
    if ((outside_mask & proj_carry & remaining_xy2) != 0)
        goto clear_strip;
    strip_cmd = (uint32)(sint8)(strip_colors[0] >> 24);
    carry = split_carry;
    split_carry = 0;
    restart_strip = false;
    if ((strip_cmd & 2) != 0)
    {
        shifted_flags = flags >> 12;
        if (carry != 0)
            goto direct_fallback;
        gte_split_flag = shifted_flags & 0x20;
        split_depth = 0x500;
        if (gte_split_flag != 0)
            goto direct_fallback;
        max_depth01 = xport_gte_read_data(17);
        tri_depth1 = xport_gte_read_data(18);
        proj_carry = xport_gte_read_data(19);
        if ((sint32)(max_depth01 - split_depth) < 0 || (sint32)(tri_depth1 - split_depth) < 0 || (sint32)(proj_carry - split_depth) < 0)
            goto direct_fallback;
    }
    else
    {
        area += 20000;
        if (carry != 0)
            goto subdiv;
        shifted_flags = flags >> 12;
        if ((sint32)area < 0)
            goto subdiv;
        gte_split_flag = shifted_flags & 0x20;
        split_depth = 0x500;
        if (gte_split_flag != 0)
            goto subdiv;
        max_depth01 = xport_gte_read_data(17);
        tri_depth1 = xport_gte_read_data(18);
        proj_carry = xport_gte_read_data(19);
        if ((sint32)(max_depth01 - split_depth) < 0 || (sint32)(tri_depth1 - split_depth) < 0 || (sint32)(proj_carry - split_depth) < 0)
            goto subdiv;
    }
    shift = this->depth_shift;
    if ((sint32)tri_depth1 >= (sint32)max_depth01)
        max_depth01 = tri_depth1;
    if ((sint32)max_depth01 >= (sint32)proj_carry)
        proj_carry = max_depth01;
    depth_work = (proj_carry >> (shift & 31)) << 2;
    bucket_limit = this->depth_limit;
    depth_bucket = depth_work + ((uint32)((sint32)uv2 >> 24) << 4);
    if ((sint32)depth_bucket < 0)
        goto next_face;
    base_packet.points[1].uv_attr = uv1;
    if ((sint32)depth_bucket >= (sint32)bucket_limit)
        goto next_face;
    fog_threshold = this->fog_start;
    base_packet.points[2].uv_attr = uv2;
    strip_color2 = strip_colors[2];
    if ((sint32)depth_work >= (sint32)fog_threshold)
        goto fog_triangle;
    strip_color1 = strip_colors[1];
    strip_color0 = strip_colors[0];
    base_packet.points[2].rgbc.rgbc = strip_color2;
    base_packet.points[1].rgbc.rgbc = strip_color1;
    base_packet.points[0].rgbc.rgbc = strip_color0;
    base_packet.points[2].xy.xy = screen2;
    table = order_table + depth_bucket;
    prev_ot_link = buffers.Bucket(table);
    link = buffers.PacketLink(this->packet_cursor) & address_mask;
    buffers.Bucket(table) = link;
    *base_packet.tag = prev_ot_link | 0x9000000;
    base_packet.points[0].xy.xy = screen0;
    base_packet.points[1].xy.xy = screen1;
    this->packet_cursor += 0x28;
    goto next_face;
paired_face:
    quad = true;
    area = xport_gte_read_data(24);
    if ((face_flags & 0x400) != 0)
        area = 0u - area;
    if ((sint32)area >= 0)
    {
        area -= 30;
        restart_strip = true;
        if ((sint32)area >= 0)
            ++face;
        goto next_face;
    }
    area -= 30;
    ++face;
    screen0 = xport_gte_read_data(12);
    screen1 = xport_gte_read_data(13);
    screen2 = xport_gte_read_data(14);
    if (face >= face_end)
        abort();
    vertex2 = mesh.Vertex((uint16)face->indices[2]);
    xport_gte_write_data(0, vertex2->PackedXY());
    xport_gte_write_data(1, vertex2->PackedZ());
    strip_color2 = strip_colors[2];
    strip_color1 = strip_colors[1];
    strip_colors[1] = strip_color2;
    fog2 = xport_gte_read_data(8);
    color_idx = vertex2->color;
    xport_gte_execute(0x180001);
    new_strip_color = mesh.Color(this->colors, color_idx);
    flat_color = strip_colors[0];
    strip_colors[0] = strip_color1;
    strip_colors[2] = new_strip_color;
    uv3 = mesh.Texture(*face)->uv[2];
    scr_xy3 = xport_gte_read_data(14);
    if ((screen0 & screen1 & screen2 & scr_xy3 & 0x80008000) != 0)
        goto clear_strip;
    outside_mask = (0x1000200 - screen0) & 0x80008000;
    proj_carry = 0x1000200 - screen1;
    remaining_xy2 = 0x1000200 - screen2;
    outside_mask &= proj_carry & remaining_xy2;
    remaining_xy3 = 0x1000200 - scr_xy3;
    if ((outside_mask & remaining_xy3) != 0)
        goto clear_strip;
    --face;
    split_carry = 0;
    strip_cmd = (uint32)(sint8)(strip_colors[0] >> 24);
    if ((strip_cmd & 2) != 0)
    {
        flags = xport_gte_read_control(31);
        if (((flags >> 12) & 0x20) != 0)
            goto restore_fallback_colors;
        quad_depth0 = xport_gte_read_data(16);
        quad_depth1 = xport_gte_read_data(17);
        if ((sint32)(quad_depth0 - 0x500) < 0)
            goto restore_fallback_colors;
        quad_depth2 = xport_gte_read_data(18);
        if ((sint32)(quad_depth1 - 0x500) < 0)
            goto restore_fallback_colors;
        quad_depth3 = xport_gte_read_data(19);
        if ((sint32)(quad_depth2 - 0x500) < 0 || (sint32)(quad_depth3 - 0x500) < 0)
            goto restore_fallback_colors;
    }
    else
    {
        area += 20000;
        if ((sint32)area <= 0)
        {
            split_carry = remaining_xy3;
            goto restore_split_colors;
        }
        flags = xport_gte_read_control(31);
        if ((flags & 0x60000) != 0)
            goto next_face;
    }
    ++face;
    max_depth012 = xport_gte_read_data(16);
    max_depth12 = xport_gte_read_data(17);
    quad_depth2 = xport_gte_read_data(18);
    quad_max_depth = xport_gte_read_data(19);
    if ((sint32)quad_depth2 >= (sint32)max_depth12)
        max_depth12 = quad_depth2;
    shift = this->depth_shift;
    if ((sint32)max_depth12 >= (sint32)max_depth012)
        max_depth012 = max_depth12;
    if ((sint32)max_depth012 >= (sint32)quad_max_depth)
        quad_max_depth = max_depth012;
    bucket_limit = this->depth_limit;
    depth_work = (quad_max_depth >> (shift & 31)) << 2;
    depth_bucket = depth_work + ((uint32)((sint32)uv2 >> 24) << 4);
    if ((sint32)depth_bucket < 0 || (sint32)depth_bucket >= (sint32)bucket_limit)
        goto next_face;
    fog_threshold = this->fog_start;
    quad_rgbc = flat_color | 0x8000000;
    if ((sint32)depth_work >= (sint32)fog_threshold)
        goto fog_quad;
    base_packet.points[1].uv_attr = uv1;
    base_packet.points[2].uv_attr = uv2;
    base_packet.points[3].uv_attr = uv3;
    base_packet.points[0].rgbc.rgbc = quad_rgbc;
    strip_color2 = strip_colors[2];
    strip_color1 = strip_colors[1];
    strip_color0 = strip_colors[0];
    base_packet.points[3].rgbc.rgbc = strip_color2;
    base_packet.points[2].rgbc.rgbc = strip_color1;
    base_packet.points[1].rgbc.rgbc = strip_color0;
    base_packet.points[2].xy.xy = screen2;
    table = order_table + depth_bucket;
    prev_ot_link = buffers.Bucket(table);
    link = buffers.PacketLink(this->packet_cursor) & address_mask;
    buffers.Bucket(table) = link;
    *base_packet.tag = prev_ot_link | 0xc000000;
    base_packet.points[0].xy.xy = screen0;
    base_packet.points[1].xy.xy = screen1;
    base_packet.points[3].xy.xy = xport_gte_read_data(14);
    this->packet_cursor += 0x34;
    goto next_face;
fog_triangle:
    xport_gte_write_data(6, strip_colors[2]);
    fog2 = xport_gte_read_data(8);
    table = order_table + depth_bucket;
    xport_gte_execute(0x780010);
    prev_ot_link = buffers.Bucket(table);
    buffers.Bucket(table) = buffers.PacketLink(this->packet_cursor) & address_mask;
    *base_packet.tag = prev_ot_link | 0x9000000;
    base_packet.points[2].rgbc.rgbc = xport_gte_read_data(22);
    shift = this->depth_shift;
    fog_depth = xport_gte_read_data(18);
    interpolation = (uint32)this->fog->Sample(fog_depth >> (shift & 31));
    xport_gte_write_data(6, strip_colors[1]);
    xport_gte_write_data(8, interpolation);
    fog1 = interpolation;
    xport_gte_execute(0x780010);
    base_packet.points[2].xy.xy = screen2;
    base_packet.points[1].xy.xy = screen1;
    fog_depth = xport_gte_read_data(17);
    base_packet.points[1].rgbc.rgbc = xport_gte_read_data(22);
    interpolation = (uint32)this->fog->Sample(fog_depth >> (shift & 31));
    xport_gte_write_data(6, strip_colors[0]);
    xport_gte_write_data(8, interpolation);
    shade_rgbc = 0x32ffffff;
    xport_gte_execute(0x780010);
    base_packet.points[0].xy.xy = screen0;
    overlay_threshold = this->overlay_start;
    depth_work -= overlay_threshold;
    this->packet_cursor += 0x28;
    goto overlay_decision;
fog_quad:
    base_packet.points[2].uv_attr = uv2;
    fog3 = xport_gte_read_data(8);
    xport_gte_write_data(6, strip_colors[2]);
    table = order_table + depth_bucket;
    xport_gte_execute(0x780010);
    prev_ot_link = buffers.Bucket(table);
    buffers.Bucket(table) = buffers.PacketLink(this->packet_cursor) & address_mask;
    *base_packet.tag = prev_ot_link | 0xc000000;
    base_packet.points[3].rgbc.rgbc = xport_gte_read_data(22);
    xport_gte_write_data(8, fog2);
    xport_gte_write_data(6, strip_colors[1]);
    xport_gte_execute(0x780010);
    base_packet.points[0].xy.xy = screen0;
    base_packet.points[2].xy.xy = screen2;
    base_packet.points[1].xy.xy = screen1;
    shift = this->depth_shift;
    fog_depth = xport_gte_read_data(17);
    base_packet.points[2].rgbc.rgbc = xport_gte_read_data(22);
    interpolation = (uint32)this->fog->Sample(fog_depth >> (shift & 31));
    xport_gte_write_data(6, strip_colors[0]);
    xport_gte_write_data(8, interpolation);
    fog1 = interpolation;
    xport_gte_execute(0x780010);
    base_packet.points[3].uv_attr = uv3;
    base_packet.points[3].xy.xy = xport_gte_read_data(14);
    base_packet.points[1].uv_attr = uv1;
    fog_depth = xport_gte_read_data(16);
    base_packet.points[1].rgbc.rgbc = xport_gte_read_data(22);
    interpolation = (uint32)this->fog->Sample(fog_depth >> (shift & 31));
    xport_gte_write_data(6, quad_rgbc);
    xport_gte_write_data(8, interpolation);
    xport_gte_execute(0x780010);
    shade_rgbc = 0x3affffff;
    overlay_threshold = this->overlay_start;
    depth_work -= overlay_threshold;
    this->packet_cursor += 0x34;
overlay_decision:
    if ((sint32)depth_work <= 0)
        goto finish_base_color;
    if ((face_flags & 0x4000) != 0)
        goto textured_overlay;
    xport_gte_write_data(6, shade_rgbc);
    translucent_rgbc = xport_gte_read_data(22) | 0x2000000;
    base_packet.points[0].rgbc.rgbc = translucent_rgbc;
    xport_gte_execute(0x780010);
    blend_attr = ((uv1 >> 16) & 0xff9f) | 0x20;
    base_packet.points[1].attr = (uint16)blend_attr;
    fog_factor = fog1;
    shade.Bind(buffers, this->packet_cursor, quad);
    shade.points[0].xy.xy = screen0;
    if (quad)
        shade.points[3].xy.xy = xport_gte_read_data(14);
    shade.points[0].rgbc.rgbc = xport_gte_read_data(22);
    xport_gte_write_data(8, fog_factor);
    xport_gte_execute(0x780010);
    fog_factor = fog2;
    shade.points[1].xy.xy = screen1;
    *shade.mode = 0xe1000640;
    shade.points[1].rgbc.rgbc = xport_gte_read_data(22);
    xport_gte_write_data(8, fog_factor);
    link = buffers.PacketLink(this->packet_cursor) & address_mask;
    table = order_table + depth_bucket;
    xport_gte_execute(0x780010);
    if (quad)
        fog_factor = fog3;
    prev_ot_link = buffers.Bucket(table);
    buffers.Bucket(table) = link;
    if (quad)
    {
        shade.points[2].rgbc.rgbc = xport_gte_read_data(22);
        xport_gte_write_data(8, fog_factor);
        prev_ot_link |= 0x9000000;
        xport_gte_execute(0x780010);
        *shade.tag = prev_ot_link;
        shade.points[2].xy.xy = screen2;
        shade.points[3].rgbc.rgbc = xport_gte_read_data(22);
        this->packet_cursor += 0x28;
    }
    else
    {
        *shade.tag = prev_ot_link | 0x7000000;
        shade.points[2].xy.xy = screen2;
        shade.points[2].rgbc.rgbc = xport_gte_read_data(22);
        this->packet_cursor += 0x20;
    }
    goto next_face;
textured_overlay:
    material_flags = this->materials[(face->material >> 5) & 15].flags;
    overlay_rgbc = quad ? 0x3e808080 : 0x36808080;
    if ((material_flags & 0x100) == 0)
        goto finish_base_color;
    xport_gte_write_data(6, overlay_rgbc);
    translucent_rgbc = xport_gte_read_data(22) | 0x2000000;
    if (quad)
        xport_gte_execute(0x780010);
    base_packet.points[0].rgbc.rgbc = translucent_rgbc;
    if (!quad)
        xport_gte_execute(0x780010);
    blend_attr = ((uv1 >> 16) & 0xff9f) | 0x20;
    base_packet.points[1].attr = (uint16)blend_attr;
    if (quad)
        blend_attr = (blend_attr & 0xff9f) | 0x40;
    overlay.Bind(buffers, this->packet_cursor, quad);
    overlay.points[0].rgbc.rgbc = xport_gte_read_data(22);
    fog_factor = fog1;
    if (!quad)
        blend_attr = (blend_attr & 0xff9f) | 0x40;
    overlay.points[1].attr = (uint16)blend_attr;
    if (!quad)
        xport_gte_write_data(8, fog_factor);
    overlay.points[0].xy.xy = screen0;
    overlay.points[1].xy.xy = screen1;
    if (quad)
    {
        overlay.points[2].xy.xy = screen2;
        xport_gte_write_data(8, fog_factor);
        overlay_uv0 = (uint32)(sint16)base_packet.points[0].uv.uv;
        xport_gte_execute(0x780010);
        overlay_uv1 = (uint32)(sint16)base_packet.points[1].uv.uv;
        env_pal = (uint32)(sint16)this->environment->pal;
        overlay_uv2 = base_packet.points[2].uv_attr;
        overlay.points[0].uv.uv = (uint16)overlay_uv0;
        overlay.points[1].uv.uv = (uint16)overlay_uv1;
        overlay.points[0].attr = (uint16)env_pal;
        overlay.points[2].uv_attr = overlay_uv2;
        overlay.points[1].rgbc.rgbc = xport_gte_read_data(22);
        fog_factor = fog2;
        xport_gte_write_data(8, fog_factor);
        overlay_uv3 = base_packet.points[3].uv_attr;
        xport_gte_execute(0x780010);
        overlay.points[3].uv_attr = overlay_uv3;
        scr_xy3 = base_packet.points[3].xy.xy;
        overlay.points[2].rgbc.rgbc = xport_gte_read_data(22);
        fog_factor = fog3;
        overlay.points[3].xy.xy = scr_xy3;
        xport_gte_write_data(8, fog_factor);
    }
    else
    {
        xport_gte_execute(0x780010);
        overlay.points[2].xy.xy = screen2;
        overlay_uv0 = (uint32)(sint16)base_packet.points[0].uv.uv;
        overlay_uv1 = (uint32)(sint16)base_packet.points[1].uv.uv;
        env_pal = (uint32)(sint16)this->environment->pal;
        overlay_uv2 = base_packet.points[2].uv_attr;
        overlay.points[1].rgbc.rgbc = xport_gte_read_data(22);
        overlay.points[0].uv.uv = (uint16)overlay_uv0;
        fog_factor = fog2;
        overlay.points[1].uv.uv = (uint16)overlay_uv1;
        xport_gte_write_data(8, fog_factor);
        overlay.points[0].attr = (uint16)env_pal;
        overlay.points[2].uv_attr = overlay_uv2;
    }
    xport_gte_execute(0x780010);
    link = buffers.PacketLink(this->packet_cursor) & address_mask;
    table = order_table + depth_bucket;
    prev_ot_link = buffers.Bucket(table);
    buffers.Bucket(table) = link;
    *overlay.tag = prev_ot_link | (quad ? 0xc000000 : 0x9000000);
    overlay.points[quad ? 3 : 2].rgbc.rgbc = xport_gte_read_data(22);
    this->packet_cursor += quad ? 0x34 : 0x28;
    goto next_face;
finish_base_color:
    base_packet.points[0].rgbc.rgbc = xport_gte_read_data(22);
    goto next_face;
restore_fallback_colors:
    strip_color1 = strip_colors[1];
    strip_color0 = strip_colors[0];
    strip_colors[2] = strip_color1;
    strip_colors[1] = strip_color0;
    strip_colors[0] = flat_color;
    goto direct_fallback;
restore_split_colors:
    strip_color1 = strip_colors[1];
    strip_color0 = strip_colors[0];
    strip_colors[2] = strip_color1;
    strip_colors[1] = strip_color0;
    strip_colors[0] = flat_color;
subdiv:
{
    vertex2 = mesh.Vertex((uint32)face->indices[2]);
    vertex2_addr = mesh.header.vertices + ((uint32)face->indices[2] << 3);
    vertex0 = mesh.Vertex((uint16)face->indices[0]);
    vertex1 = mesh.Vertex((uint16)face->indices[1]);
    SplitVertex vertices[6] = {
        {vertex0->PackedXY(), (uint32)vertex0->z, texture->uv[0], strip_colors[0]},
        {vertex1->PackedXY(), (uint32)vertex1->z, texture->uv[1], strip_colors[1]},
        {vertex2->PackedXY(), (uint32)vertex2->z, texture->uv[2], strip_colors[2]},
    };
    AverageSplitEdge(vertices[3], vertices[0], vertices[1], vertices[1].uv, strip_colors[2]);
    AverageSplitEdge(vertices[4], vertices[1], vertices[2], vertices[1].uv, strip_colors[2]);
    AverageSplitEdge(vertices[5], vertices[0], vertices[2], vertices[0].uv, strip_colors[2]);
    uint32 c0 = strip_colors[0];
    uint32 c1 = strip_colors[1];
    face_flags = (uint32)(sint16)face->material;
    restart_strip = true;
    signed_bias = (uint32)(sint8)(texture->uv[2] >> 24);
    scratch.depth_bias = (scratch.depth_bias & 0xffffff00) | (uint8)signed_bias;
    TrianglePacketState triangle;
    triangle.packet_cursor = this->packet_cursor;
    triangle.v0_g = (c0 >> 8) & 0xff;
    triangle.edge_extent = (c0 >> 16) & 0xff;
    triangle.v1_r = c1 & 0xff;
    triangle.projection = (c1 >> 8) & 0xff;
    triangle.face_flags = face_flags;
    triangle.address_mask = address_mask;
    triangle.depth_offset = vertex2_addr;
    triangle.colors = this->colors;
    uint32 flag_mask = 0x66000;
    static const uint8 parts[7][3] = {
        {0, 3, 5},
        {5, 4, 2},
        {3, 4, 5},
        {3, 1, 4},
        {0, 1, 3},
        {0, 5, 2},
        {4, 1, 2},
    };
    static const uint32 continuations[7] = {0x800846c8, 0x8008472c, 0x8008479c, 0x80084800, 0x80084874, 0x800848dc, 0x80084938};
    for (uint32 part = 0; part < 7; ++part)
    {
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            const SplitVertex &point = vertices[parts[part][vertex]];
            xport_gte_write_data(vertex * 2, point.xy);
            xport_gte_write_data(vertex * 2 + 1, point.z);
        }
        xport_gte_execute(0x280030);
        POLY_GT3 &part_packet = *buffers.Packets<POLY_GT3>(triangle.packet_cursor);
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            part_packet.p[vertex].uv_attr = vertices[parts[part][vertex]].uv;
        }
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            part_packet.p[vertex].rgbc.rgbc = vertices[parts[part][vertex]].color;
        }
        continuation = continuations[part];
        uint32 result = triangle.SubmitTerrainTriangle(*this, flag_mask, 0x9000000, order_table, scratch, continuation);
        this->packet_cursor = triangle.packet_cursor;
        this->colors = triangle.colors;
        address_mask = triangle.address_mask;
        if (part == 1)
        {
            if ((sint32)result > 0)
                goto next_face;
            vertices[3].uv = (vertices[3].uv & 0xffff) | (vertices[0].uv & 0xffff0000);
            vertices[5].uv = (vertices[5].uv & 0xffff) | (vertices[1].uv & 0xffff0000);
        }
        else if (part == 3)
        {
            flag_mask = 0x80000000;
            if ((sint32)result > 0)
                goto next_face;
            signed_bias = (uint32)(sint8)scratch.depth_bias;
            scratch.depth_bias = (scratch.depth_bias & 0xffffff00) | (uint8)(signed_bias + 1);
        }
        else if (part < 4 && (sint32)result > 0)
            goto next_face;
        else if (part == 4)
        {
            vertices[4].uv = (vertices[4].uv & 0xffff) | (vertices[0].uv & 0xffff0000);
        }
    }
    goto next_face;
}
direct_fallback:
    vertex2 = mesh.Vertex((uint32)face->indices[2]);
    face_flags = (uint32)(sint16)face->material;
    signed_bias = (uint32)(sint8)(texture->uv[2] >> 24);
    vertex2_addr = mesh.header.vertices + ((uint32)face->indices[2] << 3);
    vertex0 = mesh.Vertex((uint16)face->indices[0]);
    restart_strip = true;
    vertex1 = mesh.Vertex((uint16)face->indices[1]);
    scratch.depth_bias = signed_bias;
    xport_gte_write_data(0, vertex0->PackedXY());
    xport_gte_write_data(1, vertex0->PackedZ());
    xport_gte_write_data(2, vertex1->PackedXY());
    xport_gte_write_data(3, vertex1->PackedZ());
    xport_gte_write_data(4, vertex2->PackedXY());
    xport_gte_write_data(5, vertex2->PackedZ());
    packed_uv2 = texture->uv[2];
    packed_uv0 = texture->uv[0];
    packed_uv1 = texture->uv[1];
    base_packet.Bind(buffers, this->packet_cursor, false);
    base_packet.points[2].uv_attr = packed_uv2;
    base_packet.points[0].uv_attr = packed_uv0;
    base_packet.points[1].uv_attr = packed_uv1;
    strip_color2 = strip_colors[2];
    strip_color1 = strip_colors[1];
    strip_color0 = strip_colors[0];
    base_packet.points[2].rgbc.rgbc = strip_color2;
    base_packet.points[1].rgbc.rgbc = strip_color1;
    base_packet.points[0].rgbc.rgbc = strip_color0;
    scratch.packet_cursor = this->packet_cursor;
    scratch.screen0 = screen0;
    scratch.screen1 = screen1;
    scratch.strip_color1 = strip_color1;
    scratch.projection = proj_carry;
    scratch.face_flags = face_flags;
    scratch.strip_color2 = strip_color2;
    scratch.address_mask = address_mask;
    scratch.vertex2_addr = vertex2_addr;
    scratch.continuation = continuation;
    scratch.colors = this->colors;
    replacement = scratch.SubdivideTerrainTriangle(this->packet_cursor, order_table, 0xffffffff);
    this->packet_cursor = scratch.packet_cursor;
    screen0 = scratch.screen0;
    screen1 = scratch.screen1;
    strip_color1 = scratch.strip_color1;
    proj_carry = scratch.projection;
    face_flags = scratch.face_flags;
    strip_color2 = scratch.strip_color2;
    address_mask = scratch.address_mask;
    vertex2_addr = scratch.vertex2_addr;
    continuation = scratch.continuation;
    this->colors = scratch.colors;
    if (replacement != 0)
        this->packet_cursor = replacement;
    goto next_face;
clear_strip:
    split_carry = 0;
    restart_strip = false;
next_face:
    ++face;
    if (face < face_end)
        goto face_start;
finish:
    (void)scratch.return_site;
    this->packet_limit = scratch.packet_limit;
    this->model_entry = scratch.model_entry;
    this->model_end = scratch.model_end;
}

uint32 TerrainVisibility::RenderTerrainModels(const LevelHeader &scene, const MATRIX &matrix, uint32 packets, uint32 order_table) const
{
    FUNCTION_MARKER(0x80084a64, "SLUS_008.06");
    const TerrainHeader &terrain = level_res.Terrain(scene.root);
    TerrainMesh mesh(level_res, terrain);
    TerrainRenderState render;
    render.colors = terrain.colors;
    const PacketPage &page = game_progress.frame_buffers.Page(packets);
    render.packet_cursor = page.next;
    render.packet_limit = page.end;
    const LevelBindings &bindings = game_progress.level_bindings;
    SetRotMatrix(const_cast<MATRIX *>(&matrix));
    SetTransMatrix(const_cast<MATRIX *>(&matrix));
    uint32 shift = game_progress.depth_bucket_shift;
    render.depth_shift = shift;
    render.fog_start = (bindings.fog_distance >> (shift & 31)) << 2;
    render.fog = &game_progress.level_allocations.fog;
    if (scene.depth_buckets != render.fog->address)
        abort();
    render.depth_limit = game_progress.camera_bucket_depth << 2;
    render.overlay_start = (bindings.overlay_distance >> (shift & 31)) << 2;
    render.environment = &scene.Environment(1);
    render.materials = scene.SurfaceMaterials();
    if (this->count > TerrainVisibility::capacity)
        abort();
    render.model_entry = this->address + 4;
    render.model_end = render.model_entry + (this->count << 2);
    render.packet_limit -= 0x16c0;
    while (render.model_entry < render.model_end)
    {
        if ((sint32)(render.packet_cursor - render.packet_limit) < 0)
        {
            uint32 offset = render.model_entry - this->address - 4;
            if ((offset & 3) != 0 || (offset >> 2) >= this->count)
                abort();
            const TerrainNode &leaf = level_res.Node(this->nodes[offset >> 2]);
            render.RenderTerrainFaces(leaf, mesh, order_table, 0x80084b98);
        }
        render.model_entry += 4;
    }
    return render.packet_cursor;
}

struct SceneVertex
{
    uint32 xy;
    uint32 z_word;
};

struct SceneTriangle
{
    uint16 v0_idx, v1_idx;
    sint16 v2_idx;
    uint16 reserved;
    uint32 material;
};

struct SceneMaterial
{
    uint32 uv[3];
    uint32 command;
};

typedef char SceneVertexSize[sizeof(SceneVertex) == 8 ? 1 : -1];
typedef char SceneTriangleSize[sizeof(SceneTriangle) == 12 ? 1 : -1];
typedef char SceneMaterialSize[sizeof(SceneMaterial) == 16 ? 1 : -1];

struct SceneGeometry
{
    const SceneVertex *vertices;
    const SceneTriangle *triangles;
    const uint32 *colors;

    SceneGeometry(const LoadedArchiveFile &file, const SceneGroup &grp, bool shaded)
    {
        uint32 offset = grp.triangles - file.address;
        if ((offset & 3) != 0 || offset > file.bytes || grp.triangle_count > (file.bytes - offset) / sizeof(SceneTriangle))
            abort();
        triangles = (const SceneTriangle *)(file.data + offset);
        offset = grp.vertices - file.address;
        uint32 stride = sizeof(SceneVertex) + (shaded ? sizeof(uint32) : 0);
        if ((offset & 3) != 0 || offset > file.bytes || grp.vertex_count > (file.bytes - offset) / stride)
            abort();
        vertices = (const SceneVertex *)(file.data + offset);
        colors = shaded ? (const uint32 *)(vertices + grp.vertex_count) : 0;
    }
};

static const SceneMaterial &TriangleMaterial(const LoadedArchiveFile &file, const SceneTriangle &triangle)
{
    uint32 offset = triangle.material - file.address;
    if ((offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(SceneMaterial))
        abort();
    return *(const SceneMaterial *)(file.data + offset);
}

uint32 LevelHeader::RenderSceneMesh(PacketPage &page, uint32 ordering_table) const
{
    FUNCTION_MARKER(0x8001ce1c, "SLUS_008.06");
    FrameBuffers &buffers = game_progress.frame_buffers;
    const LoadedArchiveFile &file = level_res.file;
    uint32 packet = page.next;
    uint32 table_bytes = game_progress.ordering_bucket_count << 2;
    uint32 near_distance = game_progress.near_bucket_depth;
    uint32 final_bucket = ordering_table + table_bytes - 4;
    uint32 shift = game_progress.depth_bucket_shift & 31;
    uint32 minimum_depth = ((near_distance - 1000 + 2500) >> shift) << 2;
    uint32 bias = 0x9c >> shift;
    uint32 origins[5];
    sint32 camera_x = game_progress.camera_aim.position.xyz.x;
    sint32 camera_y = game_progress.camera_aim.position.xyz.y;
    uint32 packed_camera = ((uint32)(camera_y >> 4) << 16) | ((uint32)(camera_x >> 4) & 0xffff);
    xport_gte_write_data(0, packed_camera);
    xport_gte_write_data(1, (uint32)(game_progress.camera_aim.position.xyz.z >> 4));
    for (uint32 matrix = 0; matrix < 2; ++matrix)
    {
        game_progress.frustum.planes[matrix].LoadGte(0);
        xport_gte_execute(0x486012);
        origins[matrix * 3] = xport_gte_read_data(25);
        origins[matrix * 3 + 1] = xport_gte_read_data(26);
        if (matrix == 0)
            origins[2] = xport_gte_read_data(27);
    }
    MATRIX &transform = game_progress.camera_matrices.projection;
    SetRotMatrix(&transform);
    xport_gte_write_control(5, (uint32)(transform.t[0] >> 4));
    xport_gte_write_control(6, (uint32)(transform.t[1] >> 4));
    xport_gte_write_control(7, (uint32)(transform.t[2] >> 4));
    game_progress.frustum.planes[0].LoadGte(8);
    game_progress.frustum.planes[1].LoadGte(16);
    if (this->scene_grp_count != 0)
    {
        const SceneGroup *grps = level_res.SceneGroups(this->scene_grps, this->scene_grp_count);
        for (uint32 i = 0; i < this->scene_grp_count; ++i)
        {
            const SceneGroup &grp = grps[i];
            uint32 flags = grp.flags;
            if ((flags & 1) != 0 || grp.triangle_count == 0)
                continue;
            xport_gte_write_data(0, grp.center_xy);
            xport_gte_write_data(1, grp.center_z_radius);
            xport_gte_execute(0x4a6012);
            uint32 origin = origins[0];
            uint32 negative_radius = 0 - (uint32)(sint16)(grp.center_z_radius >> 16);
            uint32 proj_x = xport_gte_read_data(25);
            uint32 proj_y = xport_gte_read_data(26);
            uint32 proj_z = xport_gte_read_data(27);
            uint32 distance = proj_x - origin;
            if ((sint32)negative_radius >= (sint32)distance)
                continue;
            uint32 threshold = near_distance >> 4;
            bool depth_pass = (flags & 2) == 0 || (sint32)(threshold + negative_radius) < (sint32)distance;
            origin = origins[1];
            if (!depth_pass)
                continue;
            bool y_pass = (sint32)negative_radius < (sint32)(proj_y - origin);
            origin = origins[2];
            if (!y_pass)
                continue;
            bool z_pass = (sint32)negative_radius < (sint32)(proj_z - origin);
            xport_gte_execute(0x4c6012);
            if (!z_pass)
                continue;
            origin = origins[3];
            proj_x = xport_gte_read_data(25);
            proj_y = xport_gte_read_data(26);
            bool light_x_pass = (sint32)negative_radius < (sint32)(proj_x - origin);
            origin = origins[4];
            if (!light_x_pass || (sint32)negative_radius >= (sint32)(proj_y - origin))
                continue;
            uint32 mode = (flags & 2) != 0 ? 2 : ((flags & 4) != 0 ? 4 : 0);
            SceneGeometry geometry(file, grp, mode != 0);
            for (uint32 j = 0; j < grp.triangle_count; ++j)
            {
                const SceneTriangle &triangle = geometry.triangles[j];
                uint32 corner2_idx = (uint32)triangle.v2_idx;
                if (triangle.v0_idx >= grp.vertex_count || triangle.v1_idx >= grp.vertex_count || corner2_idx >= grp.vertex_count)
                    abort();
                const SceneVertex &v0 = geometry.vertices[triangle.v0_idx];
                const SceneVertex &v1 = geometry.vertices[triangle.v1_idx];
                const SceneVertex &v2 = geometry.vertices[corner2_idx];
                uint32 color0 = mode != 0 ? geometry.colors[triangle.v0_idx] : 0;
                xport_gte_write_data(0, v0.xy);
                xport_gte_write_data(1, v0.z_word);
                xport_gte_write_data(2, v1.xy);
                xport_gte_write_data(3, v1.z_word);
                xport_gte_write_data(4, v2.xy);
                xport_gte_write_data(5, v2.z_word);
                if (triangle.material == 0)
                    continue;
                xport_gte_execute(0x280030);
                const SceneMaterial &material = TriangleMaterial(file, triangle);
                uint32 tex_y = material.uv[1];
                uint32 tex_x = material.uv[0];
                uint32 tex_z = material.uv[2];
                POLY_FT3 *flat = 0;
                POLY_GT3 *shaded = 0;
                if (mode == 0)
                {
                    flat = buffers.Packets<POLY_FT3>(packet);
                    flat->p[0].uv_attr = tex_x;
                    flat->p[1].uv_attr = tex_y;
                    flat->p[2].uv_attr = tex_z;
                }
                else
                {
                    shaded = buffers.Packets<POLY_GT3>(packet);
                    shaded->p[0].uv_attr = tex_x;
                    shaded->p[1].uv_attr = tex_y;
                    shaded->p[2].uv_attr = tex_z;
                }
                if ((xport_gte_read_control(31) & 0x7e046000) != 0)
                    continue;
                uint32 color1 = 0;
                uint32 color2 = 0;
                uint32 bucket = final_bucket;
                if (mode == 2)
                {
                    xport_gte_execute(0x1400006);
                    color1 = geometry.colors[triangle.v1_idx];
                    if ((sint32)xport_gte_read_data(24) >= 0)
                        continue;
                    xport_gte_execute(0x158002d);
                    uint32 depth = xport_gte_read_data(7);
                    uint32 offset = (depth + bias) << 6;
                    bucket = ordering_table + offset;
                    if ((sint32)offset >= (sint32)table_bytes || (sint32)offset < (sint32)minimum_depth)
                        continue;
                }
                uint32 command = material.command;
                if (mode == 2)
                    color2 = geometry.colors[corner2_idx];
                else if (mode == 4)
                {
                    color1 = geometry.colors[triangle.v1_idx];
                    color2 = geometry.colors[corner2_idx];
                }
                uint32 screen_x = xport_gte_read_data(12);
                uint32 screen_y = xport_gte_read_data(13);
                uint32 scr_z = xport_gte_read_data(14);
                if ((screen_x & screen_y & scr_z & 0x80008000) != 0)
                    continue;
                if (((0x01000200 - screen_y) & (0x01000200 - screen_x) & (0x01000200 - scr_z) & 0x80008000) != 0)
                    continue;
                uint32 &head = buffers.Bucket(bucket);
                if (mode == 0)
                {
                    flat->p[0].xy.xy = screen_x;
                    flat->p[1].xy.xy = screen_y;
                    flat->p[2].xy.xy = scr_z;
                    flat->rgbc.rgbc = command;
                    flat->tag = head | 0x07000000;
                    head = game_progress.frame_buffers.PacketLink(packet);
                    packet += (uint32)sizeof(POLY_FT3);
                }
                else
                {
                    shaded->p[0].xy.xy = screen_x;
                    shaded->p[1].xy.xy = screen_y;
                    shaded->p[2].xy.xy = scr_z;
                    shaded->p[1].rgbc.rgbc = color1;
                    shaded->tag = head | 0x09000000;
                    head = game_progress.frame_buffers.PacketLink(packet);
                    shaded->p[0].rgbc.rgbc = color0 | (command & 0x03000000);
                    shaded->p[2].rgbc.rgbc = color2;
                    packet += (uint32)sizeof(POLY_GT3);
                }
            }
        }
    }
    page.next = packet;
    return 0;
}

static void CaptureTerrain(const TerrainMesh &mesh, uint32 address, uint32 depth)
{
    const TerrainNode &node = mesh.resources.Node(address);
    if ((node.flags & 4) != 0 || depth > 15)
        return;
    if (node.flags & 1)
    {
        CaptureTerrain(mesh, node.first_child_or_faces, depth + 1);
        CaptureTerrain(mesh, node.second_child, depth + 1);
        return;
    }
    hd_leaf(node);
    const LevelCollisionFace *faces = mesh.resources.TerrainFaces(mesh.header, node);
    for (uint32 i = 0; i < node.face_count; ++i)
    {
        const LevelCollisionFace &face = faces[i];
        if (face.material & 1)
            continue;
        const TerrainTexture &texture = *mesh.Texture(face);
        bool paired = (face.material & 0x2000) != 0 && i + 1 < node.face_count;
        HdSurfaceVertex vertices[4];
        uint32 count = paired ? 4 : 3;
        for (uint32 k = 0; k < count; ++k)
        {
            const TerrainVertex &v = *mesh.Vertex((uint16)(k == 3 ? faces[i + 1].indices[2] : face.indices[k]));
            vertices[k].x = v.x;
            vertices[k].y = v.y;
            vertices[k].z = v.z;
            vertices[k].uv = k == 3 ? mesh.Texture(faces[i + 1])->uv[2] : texture.uv[k];
            vertices[k].color = mesh.Color(mesh.header.colors, v.color);
        }
        hd_surface(vertices, count, (face.material & 0x400) != 0, -1);
        if (paired)
            ++i;
    }
}

void hd_capture_world(const GameProgress &game)
{
    const LevelHeader &scene = game.level_bindings.Level();
    if (!game.scene_render_disabled && scene.scene_grp_count)
    {
        const SceneGroup *groups = level_res.SceneGroups(scene.scene_grps, scene.scene_grp_count);
        // the original background bucket prepends every triangle
        for (uint32 i = scene.scene_grp_count; i; --i)
        {
            const SceneGroup &group = groups[i - 1];
            if ((group.flags & 1) || !group.triangle_count)
                continue;
            const SceneGeometry geometry(level_res.file, group, (group.flags & 6) != 0);
            for (uint32 j = group.triangle_count; j; --j)
            {
                const SceneTriangle &face = geometry.triangles[j - 1];
                if (!face.material)
                    continue;
                const SceneMaterial &material = TriangleMaterial(level_res.file, face);
                const uint32 indices[3] = {face.v0_idx, face.v1_idx, (uint32)face.v2_idx};
                HdSurfaceVertex vertices[3];
                for (uint32 k = 0; k < 3; ++k)
                {
                    uint32 index = indices[k];
                    if (index >= group.vertex_count)
                        abort();
                    const SceneVertex &v = geometry.vertices[index];
                    vertices[k].x = (sint16)v.xy;
                    vertices[k].y = (sint16)(v.xy >> 16);
                    vertices[k].z = (sint16)v.z_word;
                    vertices[k].uv = material.uv[k];
                    vertices[k].color = geometry.colors ? geometry.colors[index] | (material.command & 0x03000000) : material.command;
                }
                hd_surface(vertices, 3, false, (group.flags & 2) ? -3 : -2);
            }
        }
    }
    if (!(game.game_flags & 0x200))
    {
        const TerrainHeader &header = level_res.Terrain(scene.root);
        TerrainMesh mesh(level_res, header);
        CaptureTerrain(mesh, header.root, 0);
    }
}
