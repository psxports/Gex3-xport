#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "audio_clock.h"
#include "save_slots.h"
#include "psx.h"

struct ClipState
{
    uint32 sel[3];
    uint32 original[3];
    uint32 depth_shift;
    uint32 order_limit;
    uint32 instance_overlay;
    uint32 face_overlay;
    const ClipTextureWork *coords;
    const EnvironmentMapping *overlay_settings;

    uint32 SubmitClippedTriangle(uint32 packet, uint32 order_table, uint32 face_flags, uint32 material, const ModelTextureFrame *texture, uint32 blend, const ClipUVPair &uv0, const ClipUVPair &uv1, const ClipUVPair &uv2) const;
};

uint32 ClipState::SubmitClippedTriangle(uint32 packet, uint32 order_table, uint32 face_flags, uint32 material, const ModelTextureFrame *texture, uint32 blend, const ClipUVPair &uv0, const ClipUVPair &uv1, const ClipUVPair &uv2) const
{
    FUNCTION_MARKER(0x800199b0, "SLUS_008.06");
    uint32 depth, shift, limit;
    uint32 packed_uv0, packed_uv1, packed_uv2;
    uint32 tex_color, use_overlay, overlay_attribute;
    uint32 n_index0, n_index1, n_index2;
    ModelTrianglePacket output;
    if ((xport_gte_read_control(31) & 0x60000) != 0)
        return packet;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) >= 0)
        return packet;
    if ((face_flags & 4) != 0)
    {
        xport_gte_execute(0x158002d);
        depth = xport_gte_read_data(7);
    }
    else
    {
        uint32 depth0 = xport_gte_read_data(17);
        uint32 max_depth01 = xport_gte_read_data(18);
        uint32 depth2 = xport_gte_read_data(19);
        if ((sint32)depth0 >= (sint32)max_depth01)
            max_depth01 = depth0;
        shift = this->depth_shift;
        depth = (uint32)((sint32)depth2 >> (shift & 31));
        if ((sint32)max_depth01 >= (sint32)depth2)
            depth = (uint32)((sint32)max_depth01 >> (shift & 31));
    }
    if ((face_flags & 2) != 0)
    {
        uint32 depth_bias = (uint32)texture->DepthBias();
        depth += depth_bias << 1;
    }
    limit = this->order_limit;
    depth <<= 2;
    if ((sint32)depth < 0 || (sint32)depth >= (sint32)limit)
        return packet;
    bool overlay = this->instance_overlay != 0;
    output.Bind(packet, overlay || (face_flags & 2) != 0, !overlay && (face_flags & 1) != 0, blend ? 0xe1000268 : 0);
    if (overlay)
    {
        output.colors[0]->rgbc = 0x80808080;
        output.poss[0]->xy = xport_gte_read_data(12);
        output.poss[1]->xy = xport_gte_read_data(13);
        output.poss[2]->xy = xport_gte_read_data(14);
        uint32 overlay_uv = this->coords->overlay.edge[0].packed;
        overlay_attribute = this->overlay_settings->pal;
        *output.uv[0] = overlay_uv | overlay_attribute;
        overlay_uv = this->coords->overlay.edge[1].packed;
        overlay_attribute = this->overlay_settings->page;
        *output.uv[1] = overlay_uv | overlay_attribute;
        overlay_uv = this->coords->overlay.edge[2].packed;
        *output.uv[2] = overlay_uv;
        output.Link(packet, order_table + depth, true);
        output.colors[0]->code |= (uint8)blend;
        return packet + output.bytes;
    }
    if ((face_flags & 1) != 0)
        goto gouraud;
    if ((face_flags & 2) != 0)
        goto textured_flat;
    output.poss[0]->xy = xport_gte_read_data(12);
    output.poss[1]->xy = xport_gte_read_data(13);
    output.poss[2]->xy = xport_gte_read_data(14);
    if ((face_flags & 8) != 0)
    {
        output.colors[0]->rgbc = material;
        output.colors[0]->code |= (uint8)blend;
        output.Link(packet, order_table + depth, true);
        return packet + output.bytes;
    }
    n_index0 = this->sel[0];
    LoadModelNormal(0, n_index0);
    xport_gte_write_data(6, material);
    xport_gte_execute(0xe80413);
    goto link_flat_color;
textured_flat:
    output.poss[0]->xy = xport_gte_read_data(12);
    output.poss[1]->xy = xport_gte_read_data(13);
    output.poss[2]->xy = xport_gte_read_data(14);
    if ((face_flags & 8) != 0)
    {
        tex_color = texture->color;
        xport_gte_write_data(22, tex_color);
    }
    else
    {
        n_index0 = this->sel[0];
        LoadModelNormal(0, n_index0);
        tex_color = texture->color;
        xport_gte_write_data(6, tex_color);
        xport_gte_execute(0xe80413);
    }
    use_overlay = this->face_overlay;
    if (use_overlay != 0)
    {
        if ((face_flags & 0x20) != 0)
        {
            packed_uv0 = uv0.base->packed;
            packed_uv1 = uv1.base->packed;
            packed_uv2 = uv2.base->packed;
            *output.uv[0] = packed_uv0;
            *output.uv[1] = packed_uv1;
            *output.uv[2] = packed_uv2;
            output.Link(packet, order_table + depth, true);
            output.colors[0]->rgbc = xport_gte_read_data(22);
            output.colors[0]->code |= (uint8)blend;
            packet += output.bytes;
            output.Bind(packet, true, false);
            output.poss[0]->xy = xport_gte_read_data(12);
            output.poss[1]->xy = xport_gte_read_data(13);
            output.poss[2]->xy = xport_gte_read_data(14);
        }
        packed_uv0 = uv0.overlay->packed;
        overlay_attribute = this->overlay_settings->pal;
        packed_uv0 |= overlay_attribute;
        packed_uv1 = uv1.overlay->packed;
        overlay_attribute = this->overlay_settings->page;
        packed_uv1 |= overlay_attribute;
        packed_uv2 = uv2.overlay->packed;
    }
    else
    {
        packed_uv0 = uv0.base->packed;
        packed_uv1 = uv1.base->packed;
        packed_uv2 = uv2.base->packed;
    }
    *output.uv[0] = packed_uv0;
    *output.uv[1] = packed_uv1;
    *output.uv[2] = packed_uv2;
link_flat_color:
    output.Link(packet, order_table + depth, true);
    output.colors[0]->rgbc = xport_gte_read_data(22);
    output.colors[0]->code |= (uint8)blend;
    return packet + output.bytes;
gouraud:
    if ((face_flags & 2) != 0)
        goto textured_gouraud;
    output.poss[0]->xy = xport_gte_read_data(12);
    output.poss[1]->xy = xport_gte_read_data(13);
    output.poss[2]->xy = xport_gte_read_data(14);
    n_index0 = this->sel[0];
    n_index1 = this->sel[1];
    n_index2 = this->sel[2];
    LoadModelNormal(0, n_index0);
    LoadModelNormal(1, n_index1);
    LoadModelNormal(2, n_index2);
    xport_gte_write_data(6, material);
    xport_gte_execute(0xf80416);
    output.Link(packet, order_table + depth, true);
    output.colors[0]->rgbc = xport_gte_read_data(20);
    output.colors[1]->rgbc = xport_gte_read_data(21);
    output.colors[2]->rgbc = xport_gte_read_data(22);
    output.colors[0]->code |= (uint8)blend;
    return packet + output.bytes;
textured_gouraud:
    output.poss[0]->xy = xport_gte_read_data(12);
    output.poss[1]->xy = xport_gte_read_data(13);
    output.poss[2]->xy = xport_gte_read_data(14);
    n_index0 = this->sel[0];
    n_index1 = this->sel[1];
    n_index2 = this->sel[2];
    LoadModelNormal(0, n_index0);
    LoadModelNormal(1, n_index1);
    LoadModelNormal(2, n_index2);
    tex_color = texture->color;
    xport_gte_write_data(6, tex_color);
    xport_gte_execute(0xf80416);
    use_overlay = this->face_overlay;
    if (use_overlay != 0)
    {
        if ((face_flags & 0x20) != 0)
        {
            packed_uv0 = uv0.base->packed;
            packed_uv1 = uv1.base->packed;
            packed_uv2 = uv2.base->packed;
            *output.uv[0] = packed_uv0;
            *output.uv[1] = packed_uv1;
            *output.uv[2] = packed_uv2;
            output.colors[0]->rgbc = xport_gte_read_data(20);
            output.colors[1]->rgbc = xport_gte_read_data(21);
            output.colors[2]->rgbc = xport_gte_read_data(22);
            output.colors[0]->code |= (uint8)blend;
            output.Link(packet, order_table + depth, true);
            packet += output.bytes;
            output.Bind(packet, true, true);
            output.poss[0]->xy = xport_gte_read_data(12);
            output.poss[1]->xy = xport_gte_read_data(13);
            output.poss[2]->xy = xport_gte_read_data(14);
        }
        packed_uv0 = uv0.overlay->packed;
        overlay_attribute = this->overlay_settings->pal;
        packed_uv0 = (packed_uv0 & 0xffff) | overlay_attribute;
        packed_uv1 = uv1.overlay->packed;
        overlay_attribute = this->overlay_settings->page;
        packed_uv1 = (packed_uv1 & 0xffff) | overlay_attribute;
        packed_uv2 = uv2.overlay->packed;
    }
    else
    {
        packed_uv0 = uv0.base->packed;
        packed_uv1 = uv1.base->packed;
        packed_uv2 = uv2.base->packed;
    }
    *output.uv[0] = packed_uv0;
    *output.uv[1] = packed_uv1;
    *output.uv[2] = packed_uv2;
    output.colors[0]->rgbc = xport_gte_read_data(20);
    output.colors[1]->rgbc = xport_gte_read_data(21);
    output.colors[2]->rgbc = xport_gte_read_data(22);
    output.colors[0]->code |= (uint8)blend;
    output.Link(packet, order_table + depth, true);
    return packet + output.bytes;
}

/* Native clipping helpers preserve the original ordered scalar accesses */
static uint32 ClipDivide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0)
        xport_mips_break(7);
    if (denominator == 0xffffffff && numerator == 0x80000000)
        xport_mips_break(6);
    return (uint32)((sint64)(sint32)numerator / (sint32)denominator);
}

static void InterpolateClipPosition(const ProjectedVertex &vertex0, const ProjectedVertex &vertex1, ProjectedVertex &intersection)
{
    uint32 depth0 = ((sint16)vertex0.depth);
    uint32 depth1 = ((sint16)vertex1.depth);
    uint32 start = ((sint16)vertex0.xy);
    uint32 end = ((sint16)vertex1.xy);
    uint32 denominator = depth0 - depth1;
    uint32 product = (end - start) * depth0;
    intersection.xy = (uint16)(start + ClipDivide(product, denominator));
    start = ((sint16)(vertex0.xy >> 16));
    end = ((sint16)(vertex1.xy >> 16));
    product = (end - start) * depth0;
    intersection.xy |= (start + ClipDivide(product, denominator)) << 16;
}

static void ClipUV(const ProjectedVertex &vertex0, const ProjectedVertex &vertex1, const UV &uv0, const UV &uv1, UV &intersection_uv)
{
    uint32 depth0 = ((sint16)vertex0.depth);
    uint32 depth1 = ((sint16)vertex1.depth);
    uint32 denominator = depth0 - depth1;
    uint32 start = uv0.u;
    uint32 end = uv1.u;
    uint32 product = (end - start) * depth0;
    intersection_uv.u = (uint8)(start + ClipDivide(product, denominator));
    start = uv0.v;
    end = uv1.v;
    product = (end - start) * depth0;
    intersection_uv.v = (uint8)(start + ClipDivide(product, denominator));
}

static void ClipProject(const ProjectedVertex &vertex0, const ProjectedVertex &vertex1, uint32 depth1, const ProjectedVertex &vertex2)
{
    xport_gte_write_data(0, vertex0.xy);
    xport_gte_write_data(1, vertex0.depth);
    xport_gte_write_data(2, vertex1.xy);
    xport_gte_write_data(3, depth1);
    xport_gte_write_data(4, vertex2.xy);
    xport_gte_write_data(5, vertex2.depth);
    xport_gte_execute(0x280030);
}

static void ClipNormals(const ModelFace *face, const ModelVertex *vertices, uint32 flags, uint32 corner0, uint32 corner1, uint32 corner2, uint32 all_flat, ClipState &ns)
{
    if ((flags & 1) != 0)
    {
        uint32 index0 = face->indices[0];
        uint32 index1 = face->indices[1];
        uint32 index2 = face->indices[2];
        uint32 normal0 = vertices[index0].normal;
        uint32 normal1 = vertices[index1].normal;
        uint32 normal2 = vertices[index2].normal;
        ns.original[0] = normal0;
        ns.original[1] = normal1;
        ns.original[2] = normal2;
        ns.sel[0] = corner0 == 0 ? normal0 : corner0 == 1 ? normal1 : normal2;
        ns.sel[1] = corner1 == 0 ? normal0 : corner1 == 1 ? normal1 : normal2;
        ns.sel[2] = corner2 == 0 ? normal0 : corner2 == 1 ? normal1 : normal2;
    }
    else
    {
        uint32 normal = face->normal;
        ns.sel[0] = normal;
        if (all_flat != 0)
        {
            ns.sel[1] = normal;
            ns.sel[2] = normal;
        }
    }
}

uint32 LevelModel::RenderClippedModelFaces(uint32 render_flags, const ProjectedVertex *vertices, const MATRIX &projection, uint32 pool, uint32 order_table) const
{
    FUNCTION_MARKER(0x80019fc8, "SLUS_008.06");
    ClipState ns = {
        {0, 0, 0},
        {0, 0, 0},
        0, 0, 0, 0, 0, 0
    };
    ProjectedVertex intersections[3] = {};
    ClipTextureWork &coords = geometry_workspace.clipping.texture;
    ns.coords = &coords;
    ns.overlay_settings = &game_progress.environment_mapping;
    uint32 face_address = this->faces;
    uint32 count = (uint32)this->face_count;
    const ModelFace *face = level_res.Faces(face_address, count);
    const ModelFace *face_end = face + count;
    uint32 packet_limit = game_progress.frame_buffers.Page(pool).end;
    uint32 packet = game_progress.frame_buffers.Page(pool).next;
    uint32 bucket_shift = game_progress.depth_bucket_shift;
    ns.depth_shift = bucket_shift;
    uint32 bucket_count = game_progress.ordering_bucket_count;
    ns.order_limit = bucket_count << 2;
    ns.instance_overlay = (render_flags & 0x10) >> 4;
    uint32 background = game_progress.clip_background;
    uint32 original_vertices_address = this->vertices;
    const ModelVertex *original_vertices = level_res.Vertices(original_vertices_address, this->vertex_count);
    SetRotMatrix(const_cast<MATRIX *>(&projection));
    SetTransMatrix(const_cast<MATRIX *>(&projection));
    uint32 packed_uv0, packed_uv1, packed_uv2;
    uint32 saved_attribute0, saved_attribute1, saved_n;
    while (face < face_end)
    {
        if (packet >= packet_limit)
            break;
        uint32 flags = face->flags;
        uint32 material = face->material;
        const ModelTextureFrame *texture = (flags & 2) != 0 ? &level_res.ModelTexture(material) : 0;
        uint32 index0 = face->indices[0];
        uint32 index1 = face->indices[1];
        uint32 index2 = face->indices[2];
        const ProjectedVertex &vertex0 = vertices[index0];
        const ProjectedVertex &vertex1 = vertices[index1];
        const ProjectedVertex &vertex2 = vertices[index2];
        sint32 z0 = (sint16)vertex0.depth;
        sint32 z1 = (sint16)vertex1.depth;
        sint32 z2 = (sint16)vertex2.depth;
        uint32 mask = (z0 > 0 ? 1 : 0) | (z1 > 0 ? 2 : 0) | (z2 > 0 ? 4 : 0);
        uint32 overlay_flags = ns.instance_overlay;
        overlay_flags |= flags & 0x10;
        ns.face_overlay = overlay_flags;
        if (overlay_flags != 0)
        {
            overlay_flags &= ns.overlay_settings->enabled;
            ns.face_overlay = overlay_flags;
            if (overlay_flags != 0)
            {
                const TransformedNormal *mapping = game_progress.frame_buffers.projection.Normals(this->vertex_count);
                uint32 u_offset = ns.overlay_settings->offset_u;
                uint32 u_scale = ns.overlay_settings->scale_u;
                uint32 v_scale = ns.overlay_settings->scale_v;
                uint32 v_offset = ns.overlay_settings->offset_v;
                for (uint32 vertex_idx = 0; vertex_idx < 3; ++vertex_idx)
                {
                    uint32 index = vertex_idx == 0 ? index0 : vertex_idx == 1 ? index1 : index2;
                    uint32 u = mapping[index].axis[0];
                    uint32 v = mapping[index].axis[1];
                    u *= u_scale;
                    u = ((uint32)((sint32)u >> 13) + u_offset) & 0xff;
                    v *= v_scale;
                    v = ((uint32)((sint32)v >> 13) + v_offset) & 0xff;
                    uint32 overlay_uv = u | (v << 8);
                    coords.overlay.vertex[vertex_idx].packed = overlay_uv;
                    coords.overlay.edge[vertex_idx].packed = overlay_uv;
                }
            }
        }
        uint32 clip_case, blend = 0;
        switch (mask)
        {
            case 0:
                if (background == 0)
                {
                    ++face;
                    continue;
                }
                blend = 2;
                clip_case = 0;
                break;
            case 7:
                clip_case = 0;
                break;
            case 1:
                clip_case = 1;
                break;
            case 2:
                clip_case = 2;
                break;
            case 3:
                clip_case = 3;
                break;
            case 4:
                clip_case = 4;
                break;
            case 5:
                clip_case = 5;
                break;
            case 6:
                clip_case = 6;
                break;
            default:
                // The visibility mask has three bits
                abort();
        }
        if (clip_case == 0)
        {
            ClipProject(vertex0, vertex1, vertex1.depth, vertex2);
            if ((flags & 2) != 0)
            {
                packed_uv0 = texture->uv[0];
                packed_uv1 = texture->uv[1];
                packed_uv2 = texture->uv[2];
                coords.base.vertex[0].packed = packed_uv0;
                coords.base.vertex[1].packed = packed_uv1;
                coords.base.vertex[2].packed = packed_uv2;
            }
            ClipNormals(face, original_vertices, flags, 0, 1, 2, 0, ns);
            packet = ns.SubmitClippedTriangle(packet, order_table, flags, material, texture, blend, coords.Vertex(0), coords.Vertex(1), coords.Vertex(2));
            ++face;
            continue;
        }
        const ProjectedVertex *edge0_first, *edge0_second;
        ClipUVPair edge0_uv;
        ProjectedVertex *edge0_pos;
        const ProjectedVertex *edge1_first, *edge1_second;
        ClipUVPair edge1_uv;
        ProjectedVertex *edge1_pos;
        ClipUVPair uv0, uv1, uv2;
        uint32 normal0, normal1, normal2;
        switch (clip_case)
        {
            case 1:
                edge0_first = &vertex0;
                edge0_second = &vertex1;
                edge0_pos = &intersections[1];
                edge1_first = &vertex0;
                edge1_second = &vertex2;
                edge1_pos = &intersections[2];
                edge0_uv = coords.Edge(1);
                edge1_uv = coords.Edge(2);
                uv0 = coords.Vertex(0);
                uv1 = edge0_uv;
                uv2 = edge1_uv;
                normal0 = 0;
                normal1 = 1;
                normal2 = 2;
                break;
            case 2:
                edge0_first = &vertex1;
                edge0_second = &vertex0;
                edge0_pos = &intersections[0];
                edge1_first = &vertex1;
                edge1_second = &vertex2;
                edge1_pos = &intersections[2];
                edge0_uv = coords.Edge(0);
                edge1_uv = coords.Edge(2);
                uv0 = coords.Vertex(1);
                uv1 = edge1_uv;
                uv2 = edge0_uv;
                normal0 = 1;
                normal1 = 2;
                normal2 = 0;
                break;
            case 3:
                edge0_first = &vertex1;
                edge0_second = &vertex2;
                edge0_pos = &intersections[1];
                edge1_first = &vertex0;
                edge1_second = &vertex2;
                edge1_pos = &intersections[0];
                edge0_uv = coords.Edge(1);
                edge1_uv = coords.Edge(0);
                uv0 = coords.Vertex(0);
                uv1 = coords.Vertex(1);
                uv2 = edge0_uv;
                normal0 = 0;
                normal1 = 1;
                normal2 = 1;
                break;
            case 4:
                edge0_first = &vertex2;
                edge0_second = &vertex0;
                edge0_pos = &intersections[0];
                edge1_first = &vertex2;
                edge1_second = &vertex1;
                edge1_pos = &intersections[1];
                edge0_uv = coords.Edge(0);
                edge1_uv = coords.Edge(1);
                uv0 = coords.Vertex(2);
                uv1 = edge0_uv;
                uv2 = edge1_uv;
                normal0 = 2;
                normal1 = 0;
                normal2 = 1;
                break;
            case 5:
                edge0_first = &vertex0;
                edge0_second = &vertex1;
                edge0_pos = &intersections[0];
                edge1_first = &vertex2;
                edge1_second = &vertex1;
                edge1_pos = &intersections[2];
                edge0_uv = coords.Edge(0);
                edge1_uv = coords.Edge(2);
                uv0 = coords.Vertex(2);
                uv1 = coords.Vertex(0);
                uv2 = edge0_uv;
                normal0 = 2;
                normal1 = 0;
                normal2 = 0;
                break;
            default:
                edge0_first = &vertex2;
                edge0_second = &vertex0;
                edge0_pos = &intersections[2];
                edge1_first = &vertex1;
                edge1_second = &vertex0;
                edge1_pos = &intersections[1];
                edge0_uv = coords.Edge(2);
                edge1_uv = coords.Edge(1);
                uv0 = coords.Vertex(1);
                uv1 = coords.Vertex(2);
                uv2 = edge0_uv;
                normal0 = 1;
                normal1 = 2;
                normal2 = 2;
                break;
        }
        InterpolateClipPosition(*edge0_first, *edge0_second, *edge0_pos);
        InterpolateClipPosition(*edge1_first, *edge1_second, *edge1_pos);
        if (clip_case == 1)
            ClipProject(vertex0, intersections[1], intersections[1].depth, intersections[2]);
        else if (clip_case == 2)
            ClipProject(vertex1, intersections[2], intersections[2].depth, intersections[0]);
        else if (clip_case == 3)
            ClipProject(vertex0, vertex1, vertex1.depth, intersections[1]);
        else if (clip_case == 4)
            ClipProject(vertex2, intersections[0], intersections[0].depth, intersections[1]);
        else if (clip_case == 5)
            ClipProject(vertex2, vertex0, vertex0.depth, intersections[0]);
        else
            ClipProject(vertex1, vertex2, vertex2.depth, intersections[2]);
        if ((flags & 2) != 0)
        {
            packed_uv0 = texture->uv[0];
            packed_uv1 = texture->uv[1];
            packed_uv2 = texture->uv[2];
            coords.base.vertex[0].packed = packed_uv0;
            coords.base.vertex[1].packed = packed_uv1;
            if (clip_case == 1)
                coords.base.edge[1].parts.attribute = (uint16)(packed_uv1 >> 16);
            coords.base.vertex[2].packed = packed_uv2;
            if (clip_case == 2)
            {
                coords.base.vertex[1].parts.attribute = (uint16)(packed_uv0 >> 16);
                coords.base.edge[2].parts.attribute = (uint16)(packed_uv1 >> 16);
            }
            else if (clip_case == 4)
            {
                coords.base.vertex[2].parts.attribute = (uint16)(packed_uv0 >> 16);
                coords.base.edge[0].parts.attribute = (uint16)(packed_uv1 >> 16);
            }
            else if (clip_case == 5)
            {
                coords.base.vertex[2].parts.attribute = (uint16)(packed_uv0 >> 16);
                coords.base.vertex[0].parts.attribute = (uint16)(packed_uv1 >> 16);
            }
            else if (clip_case == 6)
            {
                coords.base.vertex[1].parts.attribute = (uint16)(packed_uv0 >> 16);
                coords.base.vertex[2].parts.attribute = (uint16)(packed_uv1 >> 16);
            }
            uint32 first_uv0, second_uv0, first_uv1, second_uv1;
            switch (clip_case)
            {
                case 1:
                    first_uv0 = 0;
                    second_uv0 = 1;
                    first_uv1 = 0;
                    second_uv1 = 2;
                    break;
                case 2:
                    first_uv0 = 1;
                    second_uv0 = 0;
                    first_uv1 = 1;
                    second_uv1 = 2;
                    break;
                case 3:
                    first_uv0 = 1;
                    second_uv0 = 2;
                    first_uv1 = 0;
                    second_uv1 = 2;
                    break;
                case 4:
                    first_uv0 = 2;
                    second_uv0 = 0;
                    first_uv1 = 2;
                    second_uv1 = 1;
                    break;
                case 5:
                    first_uv0 = 0;
                    second_uv0 = 1;
                    first_uv1 = 2;
                    second_uv1 = 1;
                    break;
                default:
                    first_uv0 = 2;
                    second_uv0 = 0;
                    first_uv1 = 1;
                    second_uv1 = 0;
                    break;
            }
            ClipUV(*edge0_first, *edge0_second, coords.base.vertex[first_uv0].parts.uv, coords.base.vertex[second_uv0].parts.uv, edge0_uv.base->parts.uv);
            ClipUV(*edge1_first, *edge1_second, coords.base.vertex[first_uv1].parts.uv, coords.base.vertex[second_uv1].parts.uv, edge1_uv.base->parts.uv);
            if (ns.face_overlay != 0)
            {
                ClipUV(*edge0_first, *edge0_second, coords.overlay.vertex[first_uv0].parts.uv, coords.overlay.vertex[second_uv0].parts.uv, edge0_uv.overlay->parts.uv);
                ClipUV(*edge1_first, *edge1_second, coords.overlay.vertex[first_uv1].parts.uv, coords.overlay.vertex[second_uv1].parts.uv, edge1_uv.overlay->parts.uv);
            }
        }
        ClipNormals(face, original_vertices, flags, normal0, normal1, normal2, 1, ns);
        packet = ns.SubmitClippedTriangle(packet, order_table, flags, material, texture, 0, uv0, uv1, uv2);
        uint32 one_front = clip_case == 1 || clip_case == 2 || clip_case == 4;
        if (one_front != 0 && background == 0)
        {
            ++face;
            continue;
        }
        blend = one_front != 0 ? 2 : 0;
        switch (clip_case)
        {
            case 1:
                ClipProject(intersections[1], vertex1, vertex1.depth, intersections[2]);
                saved_attribute0 = coords.base.vertex[0].parts.attribute;
                saved_n = ns.sel[1];
                uv0 = coords.Edge(1);
                uv1 = coords.Vertex(1);
                uv2 = coords.Edge(2);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                ns.sel[0] = saved_n;
                break;
            case 2:
                ClipProject(intersections[2], vertex2, vertex2.depth, intersections[0]);
                saved_attribute0 = coords.base.vertex[1].parts.attribute;
                saved_attribute1 = coords.base.edge[2].parts.attribute;
                saved_n = ns.sel[1];
                uv0 = coords.Edge(2);
                uv1 = coords.Vertex(2);
                uv2 = coords.Edge(0);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[0] = saved_n;
                break;
            case 3:
                ClipProject(vertex0, intersections[1], intersections[1].depth, intersections[0]);
                saved_attribute0 = coords.base.vertex[1].parts.attribute;
                saved_n = ns.sel[0];
                uv0 = coords.Vertex(0);
                uv1 = coords.Edge(1);
                uv2 = coords.Edge(0);
                uv1.base->parts.attribute = (uint16)saved_attribute0;
                ns.sel[2] = saved_n;
                break;
            case 4:
                ClipProject(intersections[0], vertex0, vertex0.depth, intersections[1]);
                saved_attribute0 = coords.base.vertex[2].parts.attribute;
                saved_attribute1 = coords.base.edge[0].parts.attribute;
                saved_n = ns.sel[1];
                uv0 = coords.Edge(0);
                uv1 = coords.Vertex(0);
                uv2 = coords.Edge(1);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[0] = saved_n;
                break;
            case 5:
                ClipProject(vertex2, intersections[0], intersections[0].depth, intersections[2]);
                saved_attribute0 = coords.base.vertex[2].parts.attribute;
                saved_attribute1 = coords.base.vertex[0].parts.attribute;
                saved_n = ns.sel[0];
                uv0 = coords.Vertex(2);
                uv1 = coords.Edge(0);
                uv2 = coords.Edge(2);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[2] = saved_n;
                break;
            default:
                ClipProject(vertex1, intersections[2], intersections[1].depth, intersections[1]);
                saved_attribute0 = coords.base.vertex[1].parts.attribute;
                saved_attribute1 = coords.base.vertex[2].parts.attribute;
                saved_n = ns.sel[0];
                uv0 = coords.Vertex(1);
                uv1 = coords.Edge(2);
                uv2 = coords.Edge(1);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[2] = saved_n;
                break;
        }
        packet = ns.SubmitClippedTriangle(packet, order_table, flags, material, texture, blend, uv0, uv1, uv2);
        if (one_front == 0 && background == 0)
        {
            ++face;
            continue;
        }
        switch (clip_case)
        {
            case 1:
                ClipProject(intersections[2], vertex1, vertex1.depth, vertex2);
                saved_attribute0 = coords.base.vertex[0].parts.attribute;
                saved_n = ns.sel[2];
                uv0 = coords.Edge(2);
                uv1 = coords.Vertex(1);
                uv2 = coords.Vertex(2);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                ns.sel[0] = saved_n;
                break;
            case 2:
                ClipProject(intersections[0], vertex2, vertex2.depth, vertex0);
                saved_attribute0 = coords.base.edge[2].parts.attribute;
                saved_attribute1 = coords.base.vertex[2].parts.attribute;
                saved_n = ns.sel[2];
                uv0 = coords.Edge(0);
                uv1 = coords.Vertex(2);
                uv2 = coords.Vertex(0);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[0] = saved_n;
                break;
            case 3:
                ClipProject(intersections[0], intersections[1], intersections[1].depth, vertex2);
                saved_attribute0 = coords.base.vertex[0].parts.attribute;
                saved_attribute1 = coords.base.vertex[1].parts.attribute;
                saved_n = (flags & 1) != 0 ? ns.original[2] : 0;
                uv0 = coords.Edge(0);
                uv1 = coords.Edge(1);
                uv2 = coords.Vertex(2);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[2] = saved_n;
                break;
            case 4:
                ClipProject(intersections[1], vertex0, vertex0.depth, vertex1);
                saved_attribute0 = coords.base.edge[0].parts.attribute;
                saved_attribute1 = coords.base.vertex[0].parts.attribute;
                saved_n = ns.sel[2];
                uv0 = coords.Edge(1);
                uv1 = coords.Vertex(0);
                uv2 = coords.Vertex(1);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[0] = saved_n;
                break;
            case 5:
                ClipProject(intersections[2], intersections[0], intersections[0].depth, vertex1);
                saved_attribute0 = coords.base.vertex[2].parts.attribute;
                saved_attribute1 = coords.base.edge[0].parts.attribute;
                saved_n = (flags & 1) != 0 ? ns.original[1] : 0;
                uv0 = coords.Edge(2);
                uv1 = coords.Edge(0);
                uv2 = coords.Vertex(1);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[2] = saved_n;
                break;
            default:
                ClipProject(intersections[1], intersections[2], intersections[2].depth, vertex0);
                saved_attribute0 = coords.base.vertex[1].parts.attribute;
                saved_attribute1 = coords.base.edge[2].parts.attribute;
                saved_n = (flags & 1) != 0 ? ns.original[0] : 0;
                uv0 = coords.Edge(1);
                uv1 = coords.Edge(2);
                uv2 = coords.Vertex(0);
                uv0.base->parts.attribute = (uint16)saved_attribute0;
                uv1.base->parts.attribute = (uint16)saved_attribute1;
                ns.sel[2] = saved_n;
                break;
        }
        packet = ns.SubmitClippedTriangle(packet, order_table, flags, material, texture, 2, uv0, uv1, uv2);
        ++face;
    }
    return packet;
}

uint32 LevelModel::RenderModelPolygons(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80063c6c, "SLUS_008.06");
    geometry_workspace.clipping.polygon_stack = guest_stack;
    uint32 table_bytes = game_progress.ordering_bucket_count;
    uint32 limit = game_progress.frame_buffers.Page(packets).end;
    uint32 winding = game_progress.reverse_winding;
    uint32 pal_mode = game_progress.pal_mode;
    uint32 depth_shift = game_progress.depth_bucket_shift;
    table_bytes <<= 2;
    limit -= 0x30;
    uint32 cursor = game_progress.frame_buffers.Page(packets).next;
    sint32 count = this->face_count;
    uint32 source = this->vertices;
    if (count == 0)
        return cursor;
    const ModelFace *triangle = level_res.Faces(this->faces, (uint32)count);
    const ModelFace *end = triangle + count;
    do
    {
        do
        {
            const uint32 indices[3] = {triangle->indices[0], triangle->indices[1], triangle->indices[2]};
            uint32 n_id = triangle->normal;
            uint32 flags = triangle->flags;
            xport_gte_write_data(12, vertices[indices[0]].xy);
            xport_gte_write_data(13, vertices[indices[1]].xy);
            xport_gte_write_data(14, vertices[indices[2]].xy);
            uint32 third_uv = 0x1000200;
            xport_gte_execute(0x1400006);
            uint32 remaining = cursor - limit;
            if ((sint32)remaining >= 0)
                return cursor;
            uint32 area = xport_gte_read_data(24);
            if (winding != 0)
                area = 0 - area;
            if ((sint32)area >= 0)
                break;
            uint32 scr_first = xport_gte_read_data(12);
            uint32 scr_second = xport_gte_read_data(13);
            uint32 scr_third = xport_gte_read_data(14);
            if ((scr_first & scr_second & scr_third & 0x80008000) != 0)
                break;
            scr_first = 0x1000200 - scr_first;
            scr_second = 0x1000200 - scr_second;
            scr_third = 0x1000200 - scr_third;
            if ((scr_first & scr_second & scr_third & 0x80008000) != 0)
                break;
            uint32 depth_first = vertices[indices[0]].depth;
            uint32 depth_second = vertices[indices[1]].depth;
            if ((depth_first & 0xf0000000) != 0)
                break;
            xport_gte_write_data(17, depth_first & 0xffff);
            uint32 depth_third = vertices[indices[2]].depth;
            if ((depth_second & 0xf0000000) != 0)
                break;
            xport_gte_write_data(18, depth_second & 0xffff);
            if ((depth_third & 0xf0000000) != 0)
                break;
            xport_gte_write_data(19, depth_third & 0xffff);
            uint32 bucket;
            uint32 material;
            if ((flags & 4) != 0)
            {
                xport_gte_execute(0x158002d);
                material = triangle->material;
                bucket = xport_gte_read_data(7) << 2;
            }
            else
            {
                depth_first = xport_gte_read_data(17);
                depth_second = xport_gte_read_data(18);
                depth_third = xport_gte_read_data(19);
                if ((sint32)depth_first >= (sint32)depth_second)
                    depth_second = depth_first;
                if ((sint32)depth_second >= (sint32)depth_third)
                    depth_third = depth_second;
                material = triangle->material;
                bucket = (depth_third >> (depth_shift & 31)) << 2;
            }
            const ModelTextureFrame *texture = (sint32)material <= 0 || (flags & 2) != 0 ? &level_res.ModelTexture(material) : 0;
            if ((sint32)material <= 0)
            {
                third_uv = texture->uv[2];
                bucket += (uint32)((sint32)third_uv >> 24) << 3;
            }
            if ((sint32)bucket < 0 || (sint32)bucket >= (sint32)table_bytes)
                break;
            bool textured = (flags & 2) != 0;
            bool smooth = (flags & 1) != 0;
            if (textured && smooth && pal_mode != 0)
            {
                const uint32 *pal = level_res.VertexColors(*this);
                const uint32 colors[3] = {triangle->indices[0], triangle->indices[1], triangle->indices[2]};
                xport_gte_write_data(6, pal[colors[0]]);
                uint32 command = texture->color;
                xport_gte_execute(0x780010);
                uint32 color_first = xport_gte_read_data(22);
                xport_gte_write_data(6, pal[colors[1]]);
                command &= 0xff000000;
                color_first |= command;
                xport_gte_execute(0x780010);
                uint32 color_second = xport_gte_read_data(22);
                xport_gte_write_data(6, pal[colors[2]]);
                color_second |= command;
                xport_gte_execute(0x780010);
                uint32 color_third = xport_gte_read_data(22) | command;
                xport_gte_write_data(20, color_first);
                xport_gte_write_data(21, color_second);
                xport_gte_write_data(22, color_third);
            }
            else if (textured && (flags & 8) != 0)
            {
                if (smooth)
                {
                    xport_gte_write_data(20, texture->color);
                    xport_gte_write_data(21, texture->color);
                }
                xport_gte_write_data(22, texture->color);
            }
            else
            {
                if (smooth)
                {
                    const ModelVertex *original = level_res.Vertices(source, this->vertex_count);
                    uint32 first_index = (uint32)(sint16)original[indices[0]].normal;
                    uint32 second_index = (uint32)(sint16)original[indices[1]].normal;
                    uint32 third_idx = (uint32)(sint16)original[indices[2]].normal;
                    LoadModelNormal(0, first_index);
                    LoadModelNormal(1, second_index);
                    LoadModelNormal(2, third_idx);
                }
                else
                {
                    LoadModelNormal(0, n_id);
                }
                xport_gte_write_data(6, textured ? texture->color : material);
                xport_gte_execute(smooth ? 0xf80416 : 0xe80413);
            }
            uint32 link = order_table + bucket;
            ModelTrianglePacket output;
            if (!textured)
            {
                output.Bind(cursor, false, smooth);
                output.Link(cursor, link, false);
                output.poss[0]->xy = xport_gte_read_data(12);
                output.poss[1]->xy = xport_gte_read_data(13);
                output.poss[2]->xy = xport_gte_read_data(14);
                if (smooth)
                {
                    output.colors[0]->rgbc = xport_gte_read_data(20);
                    output.colors[1]->rgbc = xport_gte_read_data(21);
                    output.colors[2]->rgbc = xport_gte_read_data(22);
                    cursor += output.bytes;
                }
                else
                {
                    output.colors[0]->rgbc = xport_gte_read_data(22);
                    cursor += output.bytes;
                }
                break;
            }
            uint32 environment_enabled = game_progress.environment_mapping.enabled;
            bool environment = (flags & 0x10) != 0 && environment_enabled != 0;
            if (!environment || (flags & 0x20) != 0)
            {
                output.Bind(cursor, true, smooth);
                uint32 uv_first = texture->uv[0];
                uint32 uv_second = texture->uv[1];
                if (smooth && !environment)
                    *output.uv[2] = third_uv;
                *output.uv[0] = uv_first;
                *output.uv[1] = uv_second;
                if (!smooth || environment)
                    *output.uv[2] = third_uv;
                output.Link(cursor, link, false);
                uint32 color = 0;
                if (environment && !smooth)
                    color = xport_gte_read_data(22);
                output.poss[0]->xy = xport_gte_read_data(12);
                output.poss[1]->xy = xport_gte_read_data(13);
                output.poss[2]->xy = xport_gte_read_data(14);
                if (smooth)
                {
                    if (environment)
                    {
                        color = xport_gte_read_data(20);
                        output.colors[1]->rgbc = xport_gte_read_data(21);
                        output.colors[2]->rgbc = xport_gte_read_data(22);
                        output.colors[0]->rgbc = color;
                    }
                    else
                    {
                        output.colors[0]->rgbc = xport_gte_read_data(20);
                        output.colors[1]->rgbc = xport_gte_read_data(21);
                        output.colors[2]->rgbc = xport_gte_read_data(22);
                    }
                    cursor += output.bytes;
                }
                else
                {
                    if (!environment)
                        color = xport_gte_read_data(22);
                    output.colors[0]->rgbc = color;
                    cursor += output.bytes;
                }
                if (!environment)
                    break;
                xport_gte_write_data(smooth ? 20 : 22, color & (smooth ? 0x34ffffff : 0x24ffffff));
            }
            output.Bind(cursor, true, smooth);
            output.poss[0]->xy = xport_gte_read_data(12);
            output.poss[1]->xy = xport_gte_read_data(13);
            output.poss[2]->xy = xport_gte_read_data(14);
            if (smooth)
            {
                output.colors[0]->rgbc = xport_gte_read_data(20);
                output.colors[1]->rgbc = xport_gte_read_data(21);
                output.colors[2]->rgbc = xport_gte_read_data(22);
            }
            else
                output.colors[0]->rgbc = xport_gte_read_data(22);
            output.Link(cursor, link, false);
            const TransformedNormal *environment_src = game_progress.frame_buffers.projection.Normals(this->vertex_count);
            uint32 offset_u = game_progress.environment_mapping.offset_u;
            uint32 scale_u = game_progress.environment_mapping.scale_u;
            uint32 scale_v = game_progress.environment_mapping.scale_v;
            uint32 offset_v = game_progress.environment_mapping.offset_v;
            uint32 tex_word = game_progress.environment_mapping.pal;
            for (uint32 vertex = 0; vertex < 3; ++vertex)
            {
                const TransformedNormal &coord = environment_src[indices[vertex]];
                uint32 u = coord.axis[0];
                uint32 v = coord.axis[1];
                u = ((uint32)((sint32)(u * scale_u) >> 13) + offset_u) & 0xff;
                v = ((uint32)((sint32)(v * scale_v) >> 13) + offset_v) & 0xff;
                uint32 uv = u | (v << 8);
                if (vertex < 2)
                    uv |= tex_word;
                *output.uv[vertex] = uv;
                if (vertex == 0)
                {
                    tex_word = game_progress.environment_mapping.page;
                    if ((flags & 0xc0) != 0)
                    {
                        tex_word |= (((flags & 0xc0) >> 6) - 1) << 21;
                        output.colors[0]->code = smooth ? 0x36 : 0x26;
                    }
                }
            }
            cursor += output.bytes;
        } while (false);
        ++triangle;
    } while (triangle < end);
    return cursor;
}
