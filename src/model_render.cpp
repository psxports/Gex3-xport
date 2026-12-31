#include <stdlib.h>
#include <string.h>

#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "hd.h"

uint32 GameProgress::DrawActiveObjects(uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003420c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    const ObjectPool &pool = ObjectPool::ForLevel();
    uint32 result = pool.state_address;
    uint32 packets = this->frame_buffers.active_packets;
    ActiveObjects active_objects(pool);
    const MATRIX &scene = this->camera_matrices.projection;
    this->rendered_object_count = 0;
    while (active_objects.current)
    {
        ObjectSlot &owner = *active_objects.current;
        ObjectRenderState &actor = owner.state.render;
        result = this->game_flags & 0x400;
        if (result != 0)
        {
            result = actor.event_flags & 0x02000000;
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
        }
        uint32 desc = actor.resource;
        uint32 model = level_res.Resource(desc)->ModelEntry((uint32)actor.model_idx);
        uint32 lower = 0 - (uint32)level_res.Model(model).radius;
        this->frustum.planes[0].LoadGte(0);
        xport_gte_write_data(0, (uint16)actor.pose.pos.xyz.x | ((uint32)(uint16)actor.pose.pos.xyz.y << 16));
        xport_gte_write_data(1, (uint16)actor.pose.pos.xyz.z | ((uint32)actor.pose.frame << 16));
        xport_gte_execute(0x486012);
        uint32 projected[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            projected[axis] = xport_gte_read_data(25 + axis);
        }
        uint32 depth = projected[0];
        uint32 offset = this->frustum.planes[0].origin[0];
        depth -= offset;
        bool visible = false;
        if ((sint32)lower < (sint32)depth)
        {
            uint32 far_limit = this->frustum.far_distance - lower;
            if ((sint32)depth < (sint32)far_limit)
            {
                uint32 component = projected[1];
                offset = this->frustum.planes[0].origin[1];
                if ((sint32)lower < (sint32)(component - offset))
                {
                    component = projected[2];
                    offset = this->frustum.planes[0].origin[2];
                    if ((sint32)lower < (sint32)(component - offset))
                    {
                        this->frustum.planes[1].LoadGte(0);
                        xport_gte_write_data(0, (uint16)actor.pose.pos.xyz.x | ((uint32)(uint16)actor.pose.pos.xyz.y << 16));
                        xport_gte_write_data(1, (uint16)actor.pose.pos.xyz.z | ((uint32)actor.pose.frame << 16));
                        xport_gte_execute(0x486012);
                        uint32 proj_far[3];
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            proj_far[axis] = xport_gte_read_data(25 + axis);
                        }
                        component = proj_far[0];
                        offset = this->frustum.planes[1].origin[0];
                        if ((sint32)lower < (sint32)(component - offset))
                        {
                            component = proj_far[1];
                            offset = this->frustum.planes[1].origin[1];
                            visible = (sint32)lower < (sint32)(component - offset);
                        }
                    }
                }
            }
        }
        uint32 flags = actor.flags;
        actor.flags = visible ? flags | 0x200 : flags & 0xfffffdff;
        if (!visible)
        {
            result = actor.flags & 0x20000000;
            if (result == 0)
            {
                if (!(actor.flags & 0x800) && !actor.matrices.Empty() && (sint32)depth > (sint32)lower && (sint32)depth < (sint32)(this->frustum.far_distance - lower))
                    hd_capture_side(actor, model);
                active_objects.Advance();
                continue;
            }
        }
        bool generic = (actor.flags & 0x800) == 0;
        if (generic)
            generic = !actor.matrices.Empty();
        ObjectDrawHandler draw;
        if (generic)
        {
            desc = actor.resource;
            uint32 signed_depth = (uint32)(sint16)depth;
            model = level_res.ModelResource(desc).SelectDetailModel(actor.model_idx, signed_depth);
            uint32 sequence = level_res.Model(model).tex_anim;
            uint32 time = (uint32)actor.tex_time;
            TextureTrack::AnimateModelTextures(sequence, time, 0, 0);
            actor.SetObjectLightMatrices(0);
            bool skip_draw = (actor.flags & 0x20000000) != 0;
            if (skip_draw)
                skip_draw = (actor.event_flags & 0x40000000) != 0;
            if (!skip_draw)
            {
                hd_capture_actor(actor, level_res.Resource(desc)->ModelEntry((uint32)actor.model_idx));
                bool alternate = actor.surface.Present();
                if (alternate)
                    alternate = (actor.event_flags & 0x00800000) == 0;
                signed_depth = (uint32)(sint16)depth;
                if (alternate)
                    actor.RenderClippedModel(scene, packets, order_table, signed_depth);
                else
                    actor.RenderProjectedModel(scene, packets, order_table, 0, signed_depth, frame, 0);
            }
            if (this->model_reflection_plane != 0)
            {
                bool draw_reflection = (actor.flags & 0x20000000) != 0;
                if (!draw_reflection)
                {
                    desc = actor.resource;
                    draw_reflection = (level_res.Resource(desc)->event_flags & 0x00800000) != 0;
                }
                if (draw_reflection)
                {
                    if (skip_draw)
                        hd_capture_actor(actor, level_res.Resource(desc)->ModelEntry((uint32)actor.model_idx));
                    const ModelReflectionPlane *plane = this->model_reflection_plane;
                    actor.RenderProjectedModel(scene, packets, order_table, plane, 10000, frame, 0);
                }
            }
            if ((actor.event_flags & 0x40) != 0 && (actor.flags & 0x40000000) == 0)
                owner.DrawObjectShadow(scene, packets, order_table, frame);
            draw = owner.draw;
        }
        else
        {
            result = actor.render_flags & 0x400;
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
            draw = owner.draw;
            if (draw == 0)
            {
                result = 0;
                active_objects.Advance();
                continue;
            }
        }
        if (draw != 0)
            draw(scene, owner, packets, order_table, frame);
        result = this->rendered_object_count + 1;
        this->rendered_object_count = result;
        active_objects.Advance();
    }
    return result;
}

// the caller selects either saturated or full translation registers
static void TransformSegmentBasis(const MATRIX &scene, const MATRIX &seg, sint16 (&rows)[3][3])
{
    for (uint32 column = 0; column < 3; ++column)
    {
        xport_gte_write_data(9, (uint16)seg.m[0][column]);
        xport_gte_write_data(10, (uint16)seg.m[1][column]);
        xport_gte_write_data(11, (uint16)seg.m[2][column]);
        xport_gte_execute(0x49e012);
        rows[0][column] = (sint16)xport_gte_read_data(9);
        rows[1][column] = (sint16)xport_gte_read_data(10);
        rows[2][column] = (sint16)xport_gte_read_data(11);
    }
    SetTransMatrix(const_cast<MATRIX *>(&scene));
    uint32 xy = (uint16)seg.t[0] | (uint32)(uint16)seg.t[1] << 16;
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, (uint32)seg.t[2]);
    xport_gte_execute(0x480012);
}

void ComposeModelView(const MATRIX &scene, const MATRIX &seg, MATRIX &result)
{
    SetRotMatrix(const_cast<MATRIX *>(&scene));
    TransformSegmentBasis(scene, seg, result.m);
    result.t[0] = xport_gte_read_data(25);
    result.t[1] = xport_gte_read_data(26);
    result.t[2] = xport_gte_read_data(27);
}

static void LoadModelVertex(const ModelVertex &vertex)
{
    xport_gte_write_data(0, (uint16)vertex.x | (uint32)(uint16)vertex.y << 16);
    xport_gte_write_data(1, (uint16)vertex.z | (uint32)vertex.normal << 16);
}

uint32 LevelModel::ProjectVertexTriples(ProjectedVertex *vertices, const MATRIX &scene, const MATRIX *matrices) const
{
    FUNCTION_MARKER(0x800194c4, "SLUS_008.06");
    sint32 count = this->seg_count;
    if (count <= 0)
        return 0;
    uint32 lighting_enabled = game_progress.renderer_lighting_enabled;
    uint32 seg = this->segs;
    uint32 remaining = this->vertex_count;
    TransformedNormal *lighting = 0;
    if (lighting_enabled != 0)
        lighting = game_progress.frame_buffers.projection.Normals(this->vertex_count);
    MATRIX base;
    memcpy(&base, &scene, offsetof(MATRIX, t));
    do
    {
        const ModelSegment &range = level_res.Segment(seg);
        sint32 last_index = range.last_vertex;
        if (last_index != -1)
        {
            range.CheckProjectionRange(this->vertex_count, remaining);
            uint32 end = (uint32)last_index;
            uint32 input = (uint32)range.first_vertex;
            SetRotMatrix(&base);
            sint16 rows[3][3];
            TransformSegmentBasis(scene, *matrices, rows);
            uint32 x = xport_gte_read_data(9);
            uint32 y = xport_gte_read_data(10);
            uint32 z = xport_gte_read_data(11);
            xport_gte_write_control(5, x);
            xport_gte_write_control(6, y);
            xport_gte_write_control(7, z);
            LoadRotationRows(rows);
            // the final triple can extend past the vertex list within the file
            uint32 prefetched[6];
            const ModelVertex *grp = level_res.Vertices(this->vertices + input * (uint32)sizeof(ModelVertex), 3);
            memcpy(prefetched, grp, sizeof(prefetched));
            bool bulk = end >= input + 2;
            while (bulk)
            {
                for (uint32 word = 0; word < 6; ++word)
                {
                    xport_gte_write_data(word, prefetched[word]);
                }
                const ModelVertex *previous = grp;
                input += 3;
                xport_gte_execute(0x280030);
                grp = level_res.Vertices(this->vertices + input * (uint32)sizeof(ModelVertex), 3);
                memcpy(prefetched, grp, sizeof(prefetched));
                vertices[0].xy = xport_gte_read_data(12);
                vertices[0].depth = xport_gte_read_data(17);
                vertices[1].xy = xport_gte_read_data(13);
                uint32 flags = xport_gte_read_control(31);
                vertices[1].depth = xport_gte_read_data(18);
                vertices[2].xy = xport_gte_read_data(14);
                vertices[2].depth = xport_gte_read_data(19);
                if (((flags >> 16) & 3) != 0)
                {
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        xport_gte_execute(0x180001);
                        uint32 next_xy = 0;
                        uint32 next_z = 0;
                        if (vertex < 2)
                        {
                            next_xy = xport_gte_read_data(2 + vertex * 2);
                            next_z = xport_gte_read_data(3 + vertex * 2);
                        }
                        uint32 depth = xport_gte_read_data(19);
                        uint32 flags = xport_gte_read_control(31);
                        if (vertex < 2)
                        {
                            xport_gte_write_data(0, next_xy);
                            xport_gte_write_data(1, next_z);
                        }
                        vertices[vertex].depth = depth | (((flags >> 16) & 3) << 30);
                    }
                }
                bulk = end >= input + 2;
                if (lighting_enabled != 0)
                {
                    uint32 indices[3];
                    indices[0] = (uint32)(sint16)previous[0].normal;
                    indices[1] = (uint32)(sint16)previous[1].normal;
                    indices[2] = (uint32)(sint16)previous[2].normal;
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        LoadModelNormal(0, indices[vertex]);
                        xport_gte_execute(0x486012);
                        lighting[vertex].axis[0] = xport_gte_read_data(9);
                        lighting[vertex].axis[1] = xport_gte_read_data(10);
                        lighting[vertex].axis[2] = xport_gte_read_data(11);
                    }
                    lighting += 3;
                }
                vertices += 3;
            }
            if (input <= end)
            {
                xport_gte_write_data(0, prefetched[0]);
                xport_gte_write_data(1, prefetched[1]);
                ++input;
                xport_gte_execute(0x180001);
                vertices[0].xy = xport_gte_read_data(14);
                uint32 depth = xport_gte_read_data(19);
                uint32 flags = xport_gte_read_control(31);
                vertices[0].depth = depth | (((flags >> 16) & 3) << 30);
                ++vertices;
                if (lighting_enabled != 0)
                {
                    uint32 n_idx = (uint32)(sint16)grp[0].normal;
                    LoadModelNormal(0, n_idx);
                    TransformedNormal &normal = *lighting++;
                    xport_gte_execute(0x486012);
                    normal.axis[0] = xport_gte_read_data(9);
                    normal.axis[1] = xport_gte_read_data(10);
                    normal.axis[2] = xport_gte_read_data(11);
                }
                if (input <= end)
                {
                    xport_gte_write_data(0, prefetched[2]);
                    xport_gte_write_data(1, prefetched[3]);
                    xport_gte_execute(0x180001);
                    vertices[0].xy = xport_gte_read_data(14);
                    depth = xport_gte_read_data(19);
                    flags = xport_gte_read_control(31);
                    vertices[0].depth = depth | ((flags & 3) << 30);
                    ++vertices;
                    if (lighting_enabled != 0)
                    {
                        uint32 n_idx = (uint32)(sint16)grp[1].normal;
                        LoadModelNormal(0, n_idx);
                        TransformedNormal &normal = *lighting++;
                        xport_gte_execute(0x486012);
                        normal.axis[0] = xport_gte_read_data(9);
                        normal.axis[1] = xport_gte_read_data(10);
                        normal.axis[2] = xport_gte_read_data(11);
                    }
                }
            }
        }
        ++matrices;
        --count;
        seg += 24;
    } while (count != 0);
    return 0;
}

uint32 EnvironmentMap::SetDisplayEnvironmentMap()
{
    FUNCTION_MARKER(0x80033950, "SLUS_008.06");
    this->right = 0xff;
    this->left = 0;
    this->top = 0;
    this->bottom = 0xef;
    uint32 mode = game_progress.disp_buffer;
    uint32 page = mode != 0 ? 0x112 : 0x102;
    this->weight = 0x1000;
    this->page = (uint16)page;
    this->scale = 0x800;
    return 0x800;
}

void EnvironmentMapping::Configure(uint32 enable)
{
    FUNCTION_MARKER(0x80033a54, "SLUS_008.06");
    if (enable == 0)
    {
        this->enabled = 0;
        return;
    }
    EnvironmentMap &entry = game_progress.level_bindings.Level().Environment(0);
    uint32 right = entry.right;
    uint32 left = entry.left;
    uint32 scale = (uint32)entry.scale;
    uint32 half_width = (uint32)((sint32)(right - left + 1) >> 1);
    uint32 horizontal_product = scale * half_width;
    uint32 bottom = entry.bottom;
    uint32 top = entry.top;
    uint32 half_height = (uint32)((sint32)(bottom - top + 1) >> 1);
    uint32 vertical_product = scale * half_height;
    this->offset_v = top + half_height;
    this->scale_u = (uint32)((sint32)horizontal_product >> 11);
    this->scale_v = (uint32)((sint32)vertical_product >> 11);
    uint32 value = (uint32)(sint16)entry.pal << 16;
    this->pal = value;
    uint32 page = (uint32)(sint16)entry.page;
    this->offset_u = left + half_width;
    this->enabled = 0xff;
    this->page = page << 16;
}

uint32 EnvironmentMap::SetRandomEnvironmentPalette()
{
    FUNCTION_MARKER(0x800339b8, "SLUS_008.06");
    this->left = 0;
    this->top = 0;
    this->right = 0x7f;
    this->bottom = 0x7f;
    uint32 random = game_random.Next();
    this->page = 0x98;
    this->weight = 0x1000;
    this->scale = 0x800;
    uint32 remainder = (uint32)((sint32)random % 24);
    uint32 result = ((remainder + 0x110) << 6) | 0x20;
    this->pal = (uint16)result;
    return result;
}

void ObjectRenderState::SetObjectLightMatrices(MATRIX *prop_matrix) const
{
    FUNCTION_MARKER(0x8002b168, "SLUS_008.06");
    if (!prop_matrix && this->matrices.Empty())
        return;
    uint32 desc = this->resource;
    if ((level_res.Resource(desc)->event_flags & 0x00400000) != 0)
        return;
    if ((level_res.Resource(desc)->flags & 0x40) != 0)
        return;
    const LevelLighting &lights = game_progress.level_bindings.Level().Lighting();
    uint32 scale = game_progress.level_scale;
    uint32 index = (uint32)this->light_idx;
    uint32 scale_vector[3];
    scale_vector[2] = scale;
    scale_vector[1] = scale;
    scale_vector[0] = scale;
    MATRIX color_matrix = {0};
    bool custom = this->light_src != 0;
    ObjectLighting &row = lights.Row(index);
    MATRIX light_matrix;
    if (custom)
    {
        MATRIX src_matrix = {0};
        for (uint32 component = 0; component < 6; ++component)
        {
            uint32 value = (uint16)row.direction.m[component / 3][component % 3];
            src_matrix.m[component / 3][component % 3] = (sint16)value;
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = (uint32)this->light_dir.component[axis];
            uint32 factor = (uint32)this->light_intensity;
            uint32 product = component * factor;
            src_matrix.m[2][axis] = (sint16)((sint32)product >> 12);
        }
        for (uint32 column = 0; column < 2; ++column)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 value = (uint16)row.color.m[axis][column];
                color_matrix.m[axis][column] = (sint16)value;
            }
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = this->light_src->color[axis];
            color_matrix.m[axis][2] = (sint16)(value << 4);
        }
        SegmentMatrixSlot seg_matrices = this->matrices;
        MulMatrix0(&src_matrix, prop_matrix != 0 ? prop_matrix : game_progress.frame_buffers.MatrixSpan(seg_matrices), &light_matrix);
        SetLightMatrix(&light_matrix);
        if ((this->flags & 0x200000) != 0)
            ScaleRotationColumns(color_matrix, scale_vector);
        SetColorMatrix(&color_matrix);
    }
    else
    {
        SegmentMatrixSlot seg_matrices = this->matrices;
        MulMatrix0(&row.direction, prop_matrix != 0 ? prop_matrix : game_progress.frame_buffers.MatrixSpan(seg_matrices), &light_matrix);
        SetLightMatrix(&light_matrix);
        if ((this->flags & 0x200000) != 0)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value = (uint16)row.color.m[axis][column];
                    color_matrix.m[axis][column] = (sint16)value;
                }
            }
            ScaleRotationColumns(color_matrix, scale_vector);
            SetColorMatrix(&color_matrix);
        }
        else
            SetColorMatrix(&row.color);
    }
}

uint32 ObjectRenderState::RenderProjectedModel(const MATRIX &scene, uint32 packets, uint32 order_table, const ModelReflectionPlane *plane, uint32 depth, uint32 guest_stack, MATRIX *prop_matrix)
{
    FUNCTION_MARKER(0x80033ba8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 desc = this->resource;
    depth = (uint32)((sint32)(depth << 16) >> 16);
    uint32 model = level_res.ModelResource(desc).SelectDetailModel(this->model_idx, depth);
    uint32 cur_desc = this->resource;
    uint32 desc_flags = level_res.ModelResource(cur_desc).render_flags;
    SegmentMatrixSlot seg_matrices = this->matrices;
    if ((desc_flags & 0x10) != 0)
        level_res.Model(model).SelectModelTexturePage();
    game_progress.transition_fade.code = (uint8)(0);
    game_progress.environment_mapping.Configure(0);
    if ((level_res.Resource(desc)->event_flags & 0x00400000) != 0)
    {
        game_progress.pal_mode = 1;
    }
    uint32 animated = level_res.Resource(desc)->anims;
    const LevelModel &geometry = level_res.Model(model);
    uint32 vertex_count = geometry.vertex_count;
    uint32 source = geometry.vertices;
    animated = animated != 0 ? 1 : 0;
    // an unanimated prop borrows a single parent segment
    if (prop_matrix && geometry.seg_count > 1)
        abort();
    const MATRIX *transforms = prop_matrix;
    if (!transforms && geometry.seg_count > 0)
        transforms = game_progress.frame_buffers.MatrixSpan(seg_matrices, (uint32)geometry.seg_count);
    ProjectedVertex *proj_vertices = vertex_count < 0x72 ? geometry_workspace.model.projected : game_progress.frame_buffers.projection.Vertices(vertex_count);
    bool lighting = this->layer > 0;
    if (!lighting)
        lighting = (this->render_flags & 0x20) != 0;
    uint32 mode = game_progress.main_flags;
    game_progress.renderer_lighting_enabled = lighting ? 1 : 0;
    if ((mode & 0x800) != 0 || plane != 0)
    {
        geometry.ProjectModelSegments(level_res.Vertices(source, vertex_count), proj_vertices, scene, transforms, plane, animated);
    }
    else
    {
        geometry.ProjectVertexTriples(proj_vertices, scene, transforms);
    }
    do
    {
        if (plane != 0)
        {
            uint32 displacement = game_progress.script_level_vals[1];
            game_progress.reverse_winding = 1;
            if (displacement == 0)
            {
                PolygonHandler target = game_progress.polygon_renderer;
                uint32 cursor = (geometry.*RequireGeometryHandler(target, "polygon renderer"))(proj_vertices, packets, order_table, frame);
                game_progress.frame_buffers.Page(packets).next = cursor;
            }
            else
            {
                game_progress.frustum.planes[0].LoadGte(0);
                xport_gte_write_data(0, (uint16)this->pose.pos.xyz.x | ((uint32)(uint16)this->pose.pos.xyz.y << 16));
                xport_gte_write_data(1, (uint16)this->pose.pos.xyz.z | ((uint32)this->pose.frame << 16));
                xport_gte_execute(0x486012);
                uint32 projected[3];
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    projected[axis] = xport_gte_read_data(25 + axis);
                }
                uint32 distance = projected[0];
                uint32 near_offset = game_progress.frustum.planes[0].origin[0];
                distance -= near_offset;
                displacement = game_progress.script_level_vals[1];
                uint32 radius = (uint32)level_res.Model(model).radius;
                uint32 far_limit = game_progress.frustum.far_distance;
                if ((sint32)(distance + displacement) < (sint32)(far_limit - radius))
                {
                    uint32 quarter = (uint32)((sint32)displacement >> 2);
                    uint32 adjusted_order = order_table + (quarter << 2);
                    uint32 prev_order = game_progress.ordering_bucket_count;
                    PolygonHandler target = game_progress.polygon_renderer;
                    game_progress.ordering_bucket_count = prev_order - quarter;
                    uint32 cursor = (geometry.*RequireGeometryHandler(target, "polygon renderer"))(proj_vertices, packets, adjusted_order, frame);
                    game_progress.frame_buffers.Page(packets).next = cursor;
                    game_progress.ordering_bucket_count = prev_order;
                }
            }
            game_progress.reverse_winding = 0;
            break;
        }
        if ((this->event_flags & 0x80) != 0)
        {
            uint32 red = game_progress.transition_tint.r;
            uint32 green = game_progress.transition_tint.g;
            uint32 blue = game_progress.transition_tint.b;
            uint32 cursor = geometry.DrawModelEdges(proj_vertices, packets, order_table, red, green, blue);
            game_progress.frame_buffers.Page(packets).next = cursor;
        }
        cur_desc = this->resource;
        bool fade = (level_res.ModelResource(cur_desc).render_flags & 2) != 0;
        if (!fade)
            fade = (this->render_flags & 0x1000) != 0;
        uint32 fade_flags = 0;
        if (fade)
        {
            fade_flags = this->render_flags;
            fade = (fade_flags & 0x20) == 0;
        }
        if (fade)
        {
            uint32 draw_a;
            if ((fade_flags & 0x1000) != 0)
            {
                if (this->fade_remaining == 0)
                {
                    draw_a = 255;
                    if (this->fade_dir != 0)
                        this->render_flags = fade_flags & 0xffffefff;
                    else
                    {
                        LevelPlacement *owner = this->placement;
                        draw_a = 0;
                        if (owner != 0)
                        {
                            LevelPlacement::Checked(owner).flags |= 0x80;
                        }
                        uint32 object_flags = this->flags;
                        this->flags = (object_flags & 0xfffffbff) | 0x30;
                    }
                }
                else
                {
                    uint32 direction = this->fade_dir;
                    draw_a = this->alpha;
                    uint32 delta = this->fade_delta;
                    this->alpha = (uint8)(direction == 0 ? draw_a - delta : draw_a + delta);
                    uint32 remaining = this->fade_remaining;
                    this->fade_remaining = (uint8)(remaining - 1);
                }
            }
            else
            {
                uint32 object_x = (uint32)this->pose.pos.xyz.x;
                uint32 camera_x = (uint32)game_progress.camera_aim.position.xyz.x;
                uint32 dx = object_x - camera_x;
                uint32 x_sq = dx * dx;
                uint32 object_y = (uint32)this->pose.pos.xyz.y;
                uint32 camera_y = (uint32)game_progress.camera_aim.position.xyz.y;
                uint32 dy = object_y - camera_y;
                uint32 y_square = dy * dy;
                uint32 camera_z = (uint32)game_progress.camera_aim.position.xyz.z;
                uint32 object_z = (uint32)this->pose.pos.xyz.z;
                uint32 dz = object_z - camera_z;
                uint32 root = FixedSquareRoot12(x_sq + y_square + dz * dz);
                cur_desc = this->resource;
                sint32 limit = level_res.Resource(cur_desc)->activation_radius;
                sint32 distance = (sint32)root >> 6;
                sint32 quarter = (limit < 0 ? limit + 3 : limit) >> 2;
                sint32 start = limit - quarter;
                draw_a = 255;
                if (limit < distance)
                    draw_a = 0xffffffff;
                else if (distance >= start)
                {
                    uint32 delta = (uint32)(distance - start);
                    uint32 numerator = (delta << 8) - delta;
                    uint32 quotient;
                    if (quarter == 0)
                        quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
                    else
                        quotient = (uint32)((sint64)(sint32)numerator / (sint64)quarter);
                    draw_a = 255 - quotient;
                }
            }
            if (draw_a != 255)
            {
                if ((sint32)draw_a >= 0)
                {
                    uint32 cursor = geometry.DrawTintedModelFaces(proj_vertices, packets, order_table, draw_a, draw_a, draw_a);
                    game_progress.frame_buffers.Page(packets).next = cursor;
                }
                break;
            }
        }
        else
        {
            if ((this->event_flags & 0x100) != 0)
            {
                uint32 red = game_progress.transition_fade.r;
                uint32 green = game_progress.transition_fade.g;
                uint32 blue = game_progress.transition_fade.b;
                uint32 cursor = geometry.DrawTintedModelFaces(proj_vertices, packets, order_table, red, green, blue);
                game_progress.frame_buffers.Page(packets).next = cursor;
                break;
            }
            sint32 environment_layer = this->layer;
            bool setup_lighting = environment_layer > 0;
            if (!setup_lighting)
                setup_lighting = (this->render_flags & 0x20) != 0;
            if (setup_lighting)
            {
                if ((this->render_flags & 0x20) != 0)
                    game_progress.level_bindings.Level().Environment(0).SetRandomEnvironmentPalette();
                else
                {
                    uint32 available = game_progress.level_bindings.Level().environment_count;
                    if ((sint32)available < environment_layer)
                        game_progress.level_bindings.Level().Environment(0).SetDisplayEnvironmentMap();
                    else
                    {
                        const LevelHeader &header = game_progress.level_bindings.Level();
                        header.Environment(0) = header.Environment((uint32)environment_layer);
                    }
                }
                game_progress.environment_mapping.Configure(1);
                if ((this->render_flags & 0x30) != 0)
                {
                    uint32 cursor = geometry.DrawEnvironmentMappedFaces(proj_vertices, packets, order_table);
                    game_progress.frame_buffers.Page(packets).next = cursor;
                    break;
                }
            }
        }
        PolygonHandler target = game_progress.polygon_renderer;
        uint32 cursor = (geometry.*RequireGeometryHandler(target, "polygon renderer"))(proj_vertices, packets, order_table, frame);
        game_progress.frame_buffers.Page(packets).next = cursor;
    } while (false);
    game_progress.pal_mode = 0;
    return LevelBindings::root;
}

uint32 ObjectRenderState::RenderClippedModel(const MATRIX &scene, uint32 packets, uint32 order_table, uint32 depth)
{
    FUNCTION_MARKER(0x80034bd0, "SLUS_008.06");
    uint32 desc = this->resource;
    depth = (uint32)((sint32)(depth << 16) >> 16);
    uint32 model = level_res.ModelResource(desc).SelectDetailModel(this->model_idx, depth);
    sint32 environment_layer = this->layer;
    uint32 object_flags = this->render_flags;
    SegmentMatrixSlot seg_matrices = this->matrices;
    uint32 model_vertices = level_res.Model(model).vertices;
    game_progress.renderer_lighting_enabled = environment_layer > 0 ? 1 : 0;
    sint16 position[3];
    sint16 clip_n[3];
    if ((object_flags & 1) != 0)
    {
        const CostumeChangePlane *plane = this->surface.plane;
        if (plane)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                position[axis] = plane->position.component[axis];
                clip_n[axis] = plane->normal.component[axis];
            }
        }
        else
        {
            // terrain contact shares the attachment field during a costume change
            const LoadedArchiveFile &file = level_res.file;
            uint32 offset = this->surface.face - file.address;
            if (!file.data || offset > file.bytes || file.bytes - offset < 14)
                abort();
            memcpy(position, file.data + offset, sizeof(position));
            memcpy(clip_n, file.data + offset + 8, sizeof(clip_n));
        }
    }
    else
    {
        const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
        const LevelCollisionFace &face = level_res.CollisionFace(this->surface.face);
        uint32 vertex_idx = (uint16)face.indices[0];
        if (vertex_idx >= terrain.vertex_count)
            abort();
        const TerrainVertex &vertex = level_res.TerrainVertices(terrain)[vertex_idx];
        position[0] = vertex.x;
        position[1] = vertex.y;
        position[2] = vertex.z;
        col_state.DecodeNormal(face.normal, level_res.Normals(terrain.ns, terrain.n_count), clip_n);
    }
    MATRIX surface_matrix;
    SetMatrixScaleFlag(surface_matrix, 0);
    BuildSurfaceViewMatrix(surface_matrix, clip_n, position);
    hd_clip_actor(*this, surface_matrix);
    MATRIX inverse_matrix;
    InvertTransform(inverse_matrix, surface_matrix);
    MATRIX proj_matrix;
    ComposeModelView(scene, inverse_matrix, proj_matrix);
    uint32 vertex_count = level_res.Model(model).vertex_count;
    ProjectedVertex *transformed = game_progress.frame_buffers.projection.Vertices(vertex_count);
    const ModelVertex *model_vertex_view = level_res.Vertices(model_vertices, vertex_count);
    const LevelModel &geometry = level_res.Model(model);
    const MATRIX *transforms = geometry.seg_count > 0 ? game_progress.frame_buffers.MatrixSpan(seg_matrices, (uint32)geometry.seg_count) : 0;
    geometry.TransformSegmentVertices(model_vertex_view, transformed, surface_matrix, transforms);
    if (game_progress.renderer_lighting_enabled != 0)
    {
        geometry.TransformSegmentNormals(model_vertex_view, scene, transforms);
    }
    game_progress.environment_mapping.Configure(0);
    uint32 faces = (uint32)geometry.face_count;
    uint32 limit = game_progress.frame_buffers.Page(packets).end;
    uint32 cursor = game_progress.frame_buffers.Page(packets).next;
    if (cursor + faces * 48 >= limit)
        return 0;
    object_flags = this->flags;
    uint32 lighting = game_progress.renderer_lighting_enabled;
    game_progress.clip_background = ((object_flags >> 30) ^ 1) & 1;
    if (lighting != 0)
    {
        environment_layer = this->layer;
        uint32 available = game_progress.level_bindings.Level().environment_count;
        if ((sint32)available < environment_layer)
            game_progress.level_bindings.Level().Environment(0).SetDisplayEnvironmentMap();
        else if (environment_layer > 0)
        {
            const LevelHeader &header = game_progress.level_bindings.Level();
            header.Environment(0) = header.Environment((uint32)environment_layer);
        }
        game_progress.environment_mapping.Configure(1);
    }
    PrimitiveHandler target = game_progress.prim_renderer;
    SetMatrixScaleFlag(proj_matrix, 0);
    uint32 result = (geometry.*RequireGeometryHandler(target, "primitive renderer"))(this->render_flags, transformed, proj_matrix, packets, order_table);
    game_progress.frame_buffers.Page(packets).next = result;
    return result;
}

struct ModelOutline
{
    uint32 tag;
    uint32 mode;
    RGBC color;
    XY points[4];
    uint32 terminator;
};

typedef char ModelOutlineSize[sizeof(ModelOutline) == 32 ? 1 : -1];

uint32 LevelModel::DrawEnvironmentMappedFaces(const ProjectedVertex *vertices, uint32 packets, uint32 order_table) const
{
    FUNCTION_MARKER(0x8001D180, "SLUS_008.06");
    uint32 packet = game_progress.frame_buffers.Page(packets).next;
    const EnvironmentMap &texture = game_progress.level_bindings.Level().Environment(0);
    uint32 face_address = this->faces;
    sint32 right = texture.right;
    sint32 left = texture.left;
    sint32 top = texture.top;
    sint32 half_width = (right - left + 1) / 2;
    sint32 bottom = texture.bottom;
    uint32 center_u = (uint32)(left + half_width);
    sint32 half_height = (bottom - top + 1) / 2;
    uint32 count = (uint32)this->face_count;
    const ModelFace *face = level_res.Faces(face_address, count);
    const ModelFace *end = face + count;
    uint32 center_v = (uint32)(top + half_height);
    while (face < end)
    {
        const ProjectedVertex &v0 = vertices[face->indices[0]];
        const ProjectedVertex &v1 = vertices[face->indices[1]];
        uint32 v2_idx = face->indices[2];
        uint32 xy0 = v0.xy;
        uint32 xy1 = v1.xy;
        const ProjectedVertex &v2 = vertices[v2_idx];
        uint32 xy2 = v2.xy;
        xport_gte_write_data(12, xy0);
        xport_gte_write_data(14, xy2);
        xport_gte_write_data(13, xy1);
        xport_gte_execute(0x1400006);
        uint32 area_word = xport_gte_read_data(24);
        uint32 winding = game_progress.reverse_winding;
        sint32 area = (sint32)area_word;
        if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
        {
            uint32 depth0 = v0.depth;
            uint32 depth1 = v1.depth;
            uint32 depth2 = v2.depth;
            uint32 depth_sum = depth0 + depth1 + depth2;
            uint32 shift = game_progress.depth_bucket_shift;
            sint32 limit = (sint32)game_progress.ordering_bucket_count;
            sint32 depth = (sint32)depth_sum / 3 >> (shift & 31);
            if (depth < limit && depth >= 0)
            {
                if (game_progress.frame_buffers.Page(packets).end - 0x30 < packet)
                    return packet;
                POLY_FT3 *triangle = game_progress.frame_buffers.Packets<POLY_FT3>(packet);
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                triangle->rgbc.rgbc = 0x80808080;
                setlen(triangle, 7);
                triangle->rgbc.code = 0x24;
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    uint32 index = face->indices[vertex];
                    const TransformedNormal *ns = game_progress.frame_buffers.projection.Normals(this->vertex_count);
                    uint32 product = ns[index].axis[0] * (uint32)half_width;
                    triangle->p[vertex].uv.u = (uint8)(center_u + (uint32)((sint32)product >> 13));
                    index = face->indices[vertex];
                    product = ns[index].axis[1] * (uint32)half_height;
                    triangle->p[vertex].uv.v = (uint8)(center_v + (uint32)((sint32)product >> 13));
                }
                triangle->p[0].attr = texture.pal;
                triangle->p[1].attr = texture.page;
                uint32 order = order_table + ((uint32)depth << 2);
                uint32 previous = game_progress.frame_buffers.Bucket(order);
                triangle->tag = (previous & 0xffffff) | 0x07000000;
                game_progress.frame_buffers.Bucket(order) = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(packets).count;
                packet += sizeof(POLY_FT3);
                game_progress.frame_buffers.Page(packets).count = count + 1;
            }
        }
        ++face;
    }
    return packet;
}

uint32 LevelModel::DrawModelEdges(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue) const
{
    FUNCTION_MARKER(0x8001D544, "SLUS_008.06");
    uint32 face_address = this->faces;
    uint32 packet = game_progress.frame_buffers.Page(packets).next;
    uint32 count = (uint32)this->face_count;
    const ModelFace *face = level_res.Faces(face_address, count);
    const ModelFace *end = face + count;
    uint32 color = (red & 0xff) | ((green & 0xff) << 8) | ((blue & 0xff) << 16) | 0x4e000000;
    while (face < end)
    {
        if (game_progress.frame_buffers.Page(packets).end - 0x30 < packet)
            break;
        const ProjectedVertex &v0 = vertices[face->indices[0]];
        const ProjectedVertex &v1 = vertices[face->indices[1]];
        uint32 v2_idx = face->indices[2];
        uint32 depth1 = v1.depth;
        const ProjectedVertex &v2 = vertices[v2_idx];
        uint32 depth_sum = v0.depth;
        uint32 depth2 = v2.depth;
        depth_sum += depth1;
        depth_sum += depth2;
        uint32 flags = face->flags;
        uint32 shift = game_progress.depth_bucket_shift;
        uint32 depth = (uint32)((sint32)depth_sum / 3 >> (shift & 31));
        if ((flags & 2) != 0)
        {
            depth += (uint32)level_res.ModelTexture(face->material).DepthBias() * 2;
        }
        if ((sint32)depth < (sint32)game_progress.ordering_bucket_count && (sint32)depth >= 0)
        {
            uint32 xy0 = v0.xy;
            uint32 xy1 = v1.xy;
            uint32 xy2 = v2.xy;
            xport_gte_write_data(12, xy0);
            xport_gte_write_data(14, xy2);
            xport_gte_write_data(13, xy1);
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            uint32 winding = game_progress.reverse_winding;
            sint32 area = (sint32)area_word;
            if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
            {
                FrameBuffers &buffers = game_progress.frame_buffers;
                ModelOutline &outline = *buffers.Packets<ModelOutline>(packet);
                outline.terminator = 0x55555555;
                outline.mode = 0xe1000228;
                outline.color.rgbc = color;
                outline.points[0].xy = xport_gte_read_data(12);
                outline.points[1].xy = xport_gte_read_data(13);
                outline.points[2].xy = xport_gte_read_data(14);
                uint32 order = order_table + (depth << 2);
                outline.points[3] = outline.points[0];
                uint32 &bucket = buffers.Bucket(order);
                outline.tag = (bucket & 0xffffff) | 0x07000000;
                bucket = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(packets).count;
                packet += 0x20;
                game_progress.frame_buffers.Page(packets).count = count + 1;
            }
        }
        ++face;
    }
    return packet;
}

uint32 ModelReflectionPlane::Reflect(MATRIX &destination, const MATRIX &source) const
{
    FUNCTION_MARKER(0x800331A8, "SLUS_008.06");
    MATRIX reflection = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            sint32 row_n = normal.component[row];
            sint32 column_n = normal.component[column];
            uint32 doubled = (uint32)((row_n * column_n) >> 12) << 1;
            reflection.m[row][column] = (sint16)((row == column ? 0x1000u : 0u) - doubled);
        }
    }
    MulMatrix0(&reflection, (MATRIX *)&source, &destination);
    uint32 sum = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sum += (uint32)source.t[axis] * (uint32)normal.component[axis];
    }
    uint32 distance = ((uint32)offset << 1) - (uint32)((sint32)sum >> 12);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 product = distance * (uint32)normal.component[axis];
        uint32 delta = (uint32)((sint32)product >> 11);
        result = (uint32)source.t[axis] + delta;
        destination.t[axis] = (sint32)result;
    }
    return result;
}

uint32 ObjectSlot::DrawObjectShadow(const MATRIX &projection, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002B4B8, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x88;
    uint32 shadow;
    if (this == &player_lifecycle.default_slot)
        shadow = named_res.Get(ResourceShadow);
    else if ((level_res.Resource(actor.resource)->flags & 0x200) != 0)
        shadow = named_res.Get(ResourceShadow3);
    else
        shadow = named_res.Get(ResourceShadow2);
    if (shadow == 0)
        return 0x800a0000;
    if (actor.ground_pos.xyz.x == 0 && actor.ground_pos.xyz.y == 0 && actor.ground_pos.xyz.z == 0)
        return 0;
    sint32 height = actor.pose.pos.xyz.z;
    sint32 ground = actor.ground_pos.xyz.z;
    uint32 model = level_res.Resource(shadow)->LevelModelAddress(0);
    if (height - 0x500 >= ground)
    {
        if ((level_res.Resource(actor.resource)->flags & 0x400) == 0)
            return 0;
        if (height - this->state.behavior.shadow_scale.height >= ground)
            return 0;
    }
    uint32 normal_y = (uint32)actor.surface_n.xyz.y;
    uint32 normal_z = (uint32)actor.surface_n.xyz.z;
    uint32 angle = Atan2(normal_y, normal_z);
    uint16 rotation[3];
    rotation[0] = (uint16)(0u - angle);
    uint32 normal_x = (uint32)actor.surface_n.xyz.x;
    uint32 squared = normal_x * normal_x;
    uint32 root = FixedSquareRoot12((uint32)((sint32)(0x01000000u - squared) >> 12));
    normal_x = (uint32)actor.surface_n.xyz.x;
    angle = Atan2(normal_x, root);
    rotation[1] = (uint16)(angle);
    rotation[2] = (uint16)((uint16)actor.pose.angles.euler.z);
    MATRIX shadow_orientation;
    BuildRotationMatrix(rotation[0], rotation[1], rotation[2], shadow_orientation);
    shadow_orientation.t[0] = actor.ground_pos.xyz.x;
    shadow_orientation.t[1] = actor.ground_pos.xyz.y;
    shadow_orientation.t[2] = actor.ground_pos.xyz.z;
    MATRIX transform;
    ComposeModelView(projection, shadow_orientation, transform);
    uint32 scale;
    if (this == &player_lifecycle.default_slot)
    {
        uint32 desc = actor.resource;
        uint32 sel = level_res.Resource(desc)->ModelEntry((uint32)actor.model_idx);
        sint32 radius = level_res.Model(sel).radius;
        uint32 base = (uint32)((radius * 0x1000) / 480);
        sint32 object_height = actor.pose.pos.xyz.z;
        sint32 ground_height = actor.ground_pos.xyz.z;
        sint32 attenuation = ((object_height - ground_height) * 0x1000) / 1280;
        uint32 product = base * (0x1000u - (uint32)attenuation);
        scale = (uint32)((sint32)product >> 12);
    }
    else
    {
        uint32 desc = actor.resource;
        if ((level_res.Resource(desc)->flags & 0x400) != 0)
        {
            sint32 object_height = actor.pose.pos.xyz.z;
            sint32 ground_height = actor.ground_pos.xyz.z;
            sint32 divisor = this->state.behavior.shadow_scale.height;
            sint32 numerator = (object_height - ground_height) * 0x1000;
            uint32 quotient = divisor == 0 ? (numerator < 0 ? 1u : 0xffffffffu) : (uint32)(numerator / divisor);
            uint32 tripled = quotient + (quotient << 1);
            uint32 attenuated = 0x1000u - (uint32)((sint32)tripled >> 2);
            uint32 weight = (uint32)this->state.behavior.shadow_scale.radius;
            uint32 product = attenuated * weight;
            scale = (uint32)((sint32)product >> 7);
        }
        else
        {
            uint32 sel = level_res.Resource(desc)->ModelEntry((uint32)actor.model_idx);
            uint32 radius = (uint32)level_res.Model(sel).radius << 12;
            uint32 base = radius / 240;
            sint32 object_height = actor.pose.pos.xyz.z;
            sint32 ground_height = actor.ground_pos.xyz.z;
            sint32 attenuation = ((object_height - ground_height) * 0x1000) / 1280;
            uint32 product = base * (0x1000u - (uint32)attenuation);
            scale = product >> 12;
        }
    }
    uint32 scales[3];
    scales[2] = scale;
    scales[1] = scale;
    scales[0] = scale;
    if ((level_res.ModelResource(actor.resource).render_flags & 0x800) != 0)
    {
        uint32 x = scales[0];
        uint32 z = scales[2];
        scales[0] = (uint32)((sint32)x >> 1);
        uint32 y = scales[1];
        scales[2] = (uint32)((sint32)z >> 1);
        scales[1] = (uint32)((sint32)y >> 1);
    }
    ScaleRotationColumns(transform, scales);
    geometry_workspace.shadow.identity.packed[4] = 0x1000;
    geometry_workspace.shadow.identity.packed[2] = 0x1000;
    geometry_workspace.shadow.identity.packed[3] = 0;
    geometry_workspace.shadow.identity.packed[1] = 0;
    geometry_workspace.shadow.identity.packed[7] = 0;
    geometry_workspace.shadow.identity.packed[6] = 0;
    geometry_workspace.shadow.identity.packed[5] = 0;
    const LevelModel &shadow_model = level_res.Model(model);
    geometry_workspace.shadow.identity.packed[0] = 0x1000;
    hd_shadow(actor, (float)shadow_model.radius * (sint32)scales[0] / 4096.0f);
    if (shadow_model.vertex_count > 110)
        abort();
    ProjectedVertex *projected = geometry_workspace.shadow.projected;
    shadow_model.ProjectVertexTriples(projected, geometry_workspace.shadow.identity.matrix, &transform);
    PolygonHandler target = game_progress.polygon_renderer;
    uint32 result = (shadow_model.*RequireGeometryHandler(target, "polygon renderer"))(projected, packets, order_table, frame);
    game_progress.frame_buffers.Page(packets).next = result;
    return result;
}

struct ModelTint
{
    uint32 tag;
    uint32 mode;
    RGBC color;
    XY points[3];
};

typedef char ModelTintSize[sizeof(ModelTint) == 24 ? 1 : -1];

uint32 LevelModel::DrawTintedModelFaces(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue) const
{
    FUNCTION_MARKER(0x8001d770, "SLUS_008.06");
    uint32 face_address = this->faces;
    uint32 cursor = game_progress.frame_buffers.Page(packets).next;
    uint32 count = (uint32)this->face_count;
    const ModelFace *face = level_res.Faces(face_address, count);
    const ModelFace *end = face + count;
    uint32 source = this->vertices;
    if (face >= end)
        return cursor;
    uint32 saved_half_r = (red & 0xff) >> 1;
    uint32 saved_half_g = (green & 0xff) >> 1;
    uint32 saved_half_b = (blue & 0xff) >> 1;
    do
    {
        if (game_progress.frame_buffers.Page(packets).end - 0x60 < cursor)
            return cursor;
        const ProjectedVertex &vertex0 = vertices[face->indices[0]];
        const ProjectedVertex &vertex1 = vertices[face->indices[1]];
        const ProjectedVertex &vertex2 = vertices[face->indices[2]];
        uint32 depth1 = vertex1.depth;
        uint32 depth0 = vertex0.depth;
        uint32 depth2 = vertex2.depth;
        uint32 sum = depth0 + depth1 + depth2;
        sint32 avg = (sint32)sum / 3;
        uint32 flags = face->flags;
        uint32 shift = game_progress.depth_bucket_shift;
        uint32 bucket = (uint32)(avg >> (shift & 31));
        const ModelTextureFrame *texture = 0;
        if ((flags & 2) != 0)
        {
            texture = &level_res.ModelTexture(face->material);
            bucket += (uint32)texture->DepthBias() * 2;
        }
        uint32 limit = game_progress.ordering_bucket_count;
        if ((sint32)bucket < (sint32)limit && (sint32)bucket >= 0)
        {
            uint32 screen0 = vertex0.xy;
            uint32 screen1 = vertex1.xy;
            uint32 screen2 = vertex2.xy;
            xport_gte_write_data(12, screen0);
            xport_gte_write_data(14, screen2);
            xport_gte_write_data(13, screen1);
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            bool reversed = game_progress.reverse_winding != 0;
            sint32 area = (sint32)area_word;
            if ((!reversed && area < 0) || (reversed && area > 0))
            {
                flags = face->flags;
                bool textured = (flags & 2) != 0;
                ModelTrianglePacket output;
                output.Bind(cursor, textured, (flags & 1) != 0, 0xe1000228);
                if ((flags & 1) == 0)
                {
                    output.colors[0]->code = textured ? 0x24 : 0x20;
                    output.poss[0]->xy = xport_gte_read_data(12);
                    output.poss[1]->xy = xport_gte_read_data(13);
                    output.poss[2]->xy = xport_gte_read_data(14);
                    if ((face->flags & 8) != 0)
                        output.colors[0]->rgbc = textured ? texture->color : face->material;
                    else
                    {
                        uint32 n_idx = face->normal;
                        LoadModelNormal(0, n_idx);
                        xport_gte_write_data(6, textured ? texture->color : face->material);
                        xport_gte_write_data(8, game_progress.proj_light_parameter);
                        xport_gte_execute(0xe80413);
                        output.colors[0]->rgbc = xport_gte_read_data(22);
                    }
                    uint32 scaled_r = output.colors[0]->r * red;
                    uint32 scaled_g = output.colors[0]->g * green;
                    uint32 scaled_b = output.colors[0]->b * blue;
                    output.colors[0]->r = (uint8)(scaled_r >> 8);
                    output.colors[0]->g = (uint8)(scaled_g >> 8);
                    output.colors[0]->b = (uint8)(scaled_b >> 8);
                    if (textured)
                    {
                        *output.uv[0] = texture->uv[0];
                        *output.uv[1] = texture->uv[1];
                        uint32 uv2 = texture->uv[2];
                        uint32 command = output.colors[0]->code | 2;
                        uint32 page = (*output.attributes[1] & 0xff9f) | 0x20;
                        *output.attributes[1] = (uint16)page;
                        output.colors[0]->code = (uint8)command;
                        *output.uv[2] = uv2;
                        output.colors[0]->code = (uint8)(output.colors[0]->code & 0xfe);
                    }
                }
                else
                {
                    if (textured)
                        output.colors[0]->code = 0x34;
                    output.poss[0]->xy = xport_gte_read_data(12);
                    output.poss[1]->xy = xport_gte_read_data(13);
                    output.poss[2]->xy = xport_gte_read_data(14);
                    const ModelVertex *original = level_res.Vertices(source, this->vertex_count);
                    uint32 n_index0 = original[face->indices[0]].normal;
                    uint32 n_index1 = original[face->indices[1]].normal;
                    uint32 n_index2 = original[face->indices[2]].normal;
                    LoadModelNormal(0, n_index0);
                    LoadModelNormal(1, n_index1);
                    LoadModelNormal(2, n_index2);
                    xport_gte_write_data(6, textured ? texture->color : face->material);
                    xport_gte_execute(0x118043f);
                    output.colors[0]->rgbc = xport_gte_read_data(20);
                    output.colors[1]->rgbc = xport_gte_read_data(21);
                    output.colors[2]->rgbc = xport_gte_read_data(22);
                    if (textured)
                    {
                        uint32 saved_red0 = output.colors[0]->r * red;
                        uint32 green0 = output.colors[0]->g * green;
                        uint32 blue0 = output.colors[0]->b * blue;
                        uint32 red1 = output.colors[1]->r * red;
                        uint32 green1 = output.colors[1]->g * green;
                        uint32 saved_blue1 = output.colors[1]->b * blue;
                        uint32 red2 = output.colors[2]->r * red;
                        uint32 command = output.colors[0]->code | 2;
                        uint32 green2_byte = output.colors[2]->g;
                        *output.uv[0] = texture->uv[0];
                        *output.uv[1] = texture->uv[1];
                        uint32 uv2 = texture->uv[2];
                        uint32 page = *output.attributes[1];
                        output.colors[0]->code = (uint8)(command & 0xfe);
                        uint32 green2 = green2_byte * green;
                        *output.uv[2] = uv2;
                        *output.attributes[1] = (uint16)((page & 0xff9f) | 0x20);
                        output.colors[0]->r = (uint8)(saved_red0 >> 8);
                        output.colors[0]->g = (uint8)(green0 >> 8);
                        uint32 blue2 = output.colors[2]->b * blue;
                        output.colors[0]->b = (uint8)(blue0 >> 8);
                        output.colors[1]->r = (uint8)(red1 >> 8);
                        output.colors[1]->g = (uint8)(green1 >> 8);
                        output.colors[1]->b = (uint8)(saved_blue1 >> 8);
                        output.colors[2]->r = (uint8)(red2 >> 8);
                        output.colors[2]->g = (uint8)(green2 >> 8);
                        output.colors[2]->b = (uint8)(blue2 >> 8);
                    }
                    else
                    {
                        uint32 red0 = output.colors[0]->r * red;
                        uint32 green0 = output.colors[0]->g * green;
                        uint32 blue0 = output.colors[0]->b * blue;
                        uint32 red1 = output.colors[1]->r * red;
                        uint32 green1 = output.colors[1]->g * green;
                        uint32 blue1 = output.colors[1]->b * blue;
                        uint32 red2 = output.colors[2]->r * red;
                        uint32 green2_byte = output.colors[2]->g;
                        uint32 command = output.colors[0]->code | 2;
                        output.colors[0]->code = (uint8)command;
                        output.colors[0]->r = (uint8)(red0 >> 8);
                        output.colors[0]->g = (uint8)(green0 >> 8);
                        uint32 blue2_byte = output.colors[2]->b;
                        uint32 green2 = green2_byte * green;
                        output.colors[0]->b = (uint8)(blue0 >> 8);
                        uint32 blue2 = blue2_byte * blue;
                        output.colors[1]->r = (uint8)(red1 >> 8);
                        output.colors[1]->g = (uint8)(green1 >> 8);
                        output.colors[1]->b = (uint8)(blue1 >> 8);
                        output.colors[2]->r = (uint8)(red2 >> 8);
                        output.colors[2]->g = (uint8)(green2 >> 8);
                        output.colors[2]->b = (uint8)(blue2 >> 8);
                    }
                }
                uint32 order = order_table + (bucket << 2);
                output.Link(cursor, order, true);
                uint32 packet_count = game_progress.frame_buffers.Page(packets).count;
                cursor += output.bytes;
                game_progress.frame_buffers.Page(packets).count = packet_count + 1;
                if ((face->flags & 2) == 0)
                {
                    FrameBuffers &buffers = game_progress.frame_buffers;
                    ModelTint &tint = *buffers.Packets<ModelTint>(cursor);
                    tint.mode = 0xe1000248;
                    tint.points[0].xy = xport_gte_read_data(12);
                    tint.points[1].xy = xport_gte_read_data(13);
                    tint.points[2].xy = xport_gte_read_data(14);
                    tint.color.r = (uint8)saved_half_r;
                    tint.color.g = (uint8)saved_half_g;
                    tint.color.code = 0x22;
                    tint.color.b = (uint8)saved_half_b;
                    uint32 &entry = buffers.Bucket(order);
                    tint.tag = (entry & 0xffffff) | 0x05000000;
                    entry = game_progress.frame_buffers.PacketLink(cursor);
                    packet_count = buffers.Page(packets).count;
                    cursor += sizeof(tint);
                }
                else
                {
                    output.Bind(cursor, true, false);
                    output.colors[0]->code = 0x24;
                    output.poss[0]->xy = xport_gte_read_data(12);
                    output.poss[1]->xy = xport_gte_read_data(13);
                    output.poss[2]->xy = xport_gte_read_data(14);
                    *output.attributes[2] = (uint8)(texture->uv[2] >> 16);
                    *output.uv[0] = texture->uv[0];
                    *output.uv[1] = texture->uv[1];
                    *output.uv[2] = texture->uv[2];
                    uint32 page = *output.attributes[1];
                    uint32 pal = game_progress.level_bindings.Level().Environment(1).pal;
                    uint32 command = output.colors[0]->code;
                    output.colors[0]->r = (uint8)saved_half_r;
                    output.colors[0]->g = (uint8)saved_half_g;
                    *output.attributes[1] = (uint16)((page & 0xff9f) | 0x40);
                    output.colors[0]->code = (uint8)((command | 2) & 0xfe);
                    *output.attributes[0] = (uint16)pal;
                    output.colors[0]->b = (uint8)saved_half_b;
                    output.Link(cursor, order, true);
                    packet_count = game_progress.frame_buffers.Page(packets).count;
                    cursor += output.bytes;
                }
                game_progress.frame_buffers.Page(packets).count = packet_count + 1;
            }
        }
        ++face;
    } while (face < end);
    return cursor;
}

void LevelModel::ProjectModelSegments(const ModelVertex *source, ProjectedVertex *vertices, const MATRIX &scene, const MATRIX *matrices, const ModelReflectionPlane *plane, uint32 first_seg) const
{
    FUNCTION_MARKER(0x800333F4, "SLUS_008.06");
    uint32 remaining = this->vertex_count;
    TransformedNormal *n_output = game_progress.frame_buffers.projection.Normals(this->vertex_count);
    uint32 records = this->segs;
    uint32 seg = first_seg;
    uint32 rec_offset = seg * 24;
    if ((sint32)seg < this->seg_count)
    {
        uint32 rec = records + rec_offset;
        do
        {
            uint32 cur_rec = this->segs + rec_offset;
            if (level_res.Segment(cur_rec).last_vertex != -1)
            {
                const ModelSegment &range = level_res.Segment(rec);
                range.CheckProjectionRange(this->vertex_count, remaining);
                uint32 start_idx = (uint32)range.first_vertex;
                uint32 end_idx = (uint32)range.last_vertex;
                const ModelVertex *vertex = source + start_idx;
                const ModelVertex *end = source + end_idx;
                const MATRIX &matrix = matrices[seg];
                MATRIX reflected_matrix;
                const MATRIX *seg_matrix = &matrix;
                if (plane != 0)
                {
                    plane->Reflect(reflected_matrix, matrix);
                    seg_matrix = &reflected_matrix;
                }
                MATRIX view;
                ComposeModelView(scene, *seg_matrix, view);
                LoadRotationRows(view.m);
                SetTransMatrix(&view);
                while (vertex <= end)
                {
                    LoadModelVertex(*vertex);
                    xport_gte_execute(0x180001);
                    vertices->xy = xport_gte_read_data(14);
                    uint32 flags = xport_gte_read_control(31);
                    uint32 depth = xport_gte_read_data(19);
                    if (flags != 0)
                    {
                        flags = (uint32)((sint32)flags >> 16);
                        depth |= flags << 30;
                    }
                    uint32 lighting = game_progress.renderer_lighting_enabled;
                    vertices->depth = depth;
                    if (lighting != 0)
                    {
                        uint32 n_idx = vertex->normal;
                        LoadModelNormal(0, n_idx);
                        xport_gte_execute(0x486012);
                        n_output->axis[0] = xport_gte_read_data(25);
                        n_output->axis[1] = xport_gte_read_data(26);
                        n_output->axis[2] = xport_gte_read_data(27);
                        ++n_output;
                    }
                    ++vertex;
                    ++vertices;
                }
            }
            rec += 24;
            sint32 count = this->seg_count;
            ++seg;
            rec_offset += 24;
            if ((sint32)seg >= count)
                break;
        } while (true);
    }
    game_progress.proj_light_parameter = xport_gte_read_data(8);
}

uint32 LevelModel::SelectModelTexturePage() const
{
    FUNCTION_MARKER(0x80033b18, "SLUS_008.06");
    uint32 face_address = this->faces;
    uint32 mode = game_progress.disp_buffer;
    uint32 count = (uint32)this->face_count;
    uint32 page_bit = mode != 0 ? 0x10 : 0;
    const ModelFace *face = level_res.Faces(face_address, count);
    const ModelFace *end = face + count;
    while (face < end)
    {
        if ((face->flags & 2) != 0)
        {
            ModelTextureFrame &texture = level_res.ModelTexture(face->material);
            uint32 page = texture.uv[1] >> 16;
            if ((page & 15) < 5)
                texture.uv[1] = (texture.uv[1] & 0xffefffff) | (page_bit << 16);
        }
        ++face;
    }
    return 0;
}

uint32 LevelModel::TransformSegmentVertices(const ModelVertex *vertices, ProjectedVertex *output, const MATRIX &scene, const MATRIX *matrices) const
{
    FUNCTION_MARKER(0x80034730, "SLUS_008.06");
    sint32 count = this->seg_count;
    uint32 records = this->segs;
    if (count <= 0)
        return (uint32)count;
    uint32 remaining = this->vertex_count;
    uint32 rec = records;
    uint32 offset = 0;
    uint32 index = 0;
    do
    {
        uint32 cur_recs = this->segs;
        sint32 end_idx = level_res.Segment(cur_recs + offset).last_vertex;
        if (end_idx != -1)
        {
            const ModelSegment &range = level_res.Segment(rec);
            range.CheckProjectionRange(this->vertex_count, remaining);
            uint32 start_idx = (uint32)range.first_vertex;
            uint32 last_index = (uint32)range.last_vertex;
            const ModelVertex *vertex = vertices + start_idx;
            const ModelVertex *last = vertices + last_index;
            MATRIX view;
            ComposeModelView(scene, matrices[index], view);
            LoadRotationRows(view.m);
            SetTransMatrix(&view);
            while (last >= vertex)
            {
                LoadModelVertex(*vertex);
                xport_gte_execute(0x480012);
                uint32 transformed[3];
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    transformed[axis] = xport_gte_read_data(25 + axis);
                }
                output->xy = (transformed[0] & 0xffff) | (transformed[1] << 16);
                ++vertex;
                output->depth = (output->depth & 0xffff0000) | (transformed[2] & 0xffff);
                ++output;
            }
        }
        rec += 0x18;
        count = this->seg_count;
        ++index;
        offset += 0x18;
    } while ((sint32)index < count);
    return 0;
}

uint32 LevelModel::TransformSegmentNormals(const ModelVertex *vertices, const MATRIX &scene, const MATRIX *matrices) const
{
    FUNCTION_MARKER(0x8003499c, "SLUS_008.06");
    TransformedNormal *output = game_progress.frame_buffers.projection.Normals(this->vertex_count);
    sint32 count = this->seg_count;
    uint32 records = this->segs;
    if (count <= 0)
        return (uint32)count;
    uint32 remaining = this->vertex_count;
    uint32 rec = records;
    uint32 offset = 0;
    uint32 index = 0;
    do
    {
        uint32 cur_recs = this->segs;
        sint32 end_idx = level_res.Segment(cur_recs + offset).last_vertex;
        if (end_idx != -1)
        {
            const ModelSegment &range = level_res.Segment(rec);
            range.CheckProjectionRange(this->vertex_count, remaining);
            uint32 start_idx = (uint32)range.first_vertex;
            uint32 last_index = (uint32)range.last_vertex;
            const ModelVertex *vertex = vertices + start_idx;
            const ModelVertex *last = vertices + last_index;
            sint16 rows[3][3];
            SetRotMatrix(const_cast<MATRIX *>(&scene));
            TransformSegmentBasis(scene, matrices[index], rows);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                geometry_workspace.effect.t[axis] = (sint32)xport_gte_read_data(25 + axis);
            }
            LoadRotationRows(rows);
            while (last >= vertex)
            {
                uint32 normal = vertex->normal;
                LoadModelNormal(0, normal);
                xport_gte_execute(0x486012);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    output->axis[axis] = xport_gte_read_data(25 + axis);
                }
                ++vertex;
                ++output;
            }
        }
        rec += 0x18;
        count = this->seg_count;
        ++index;
        offset += 0x18;
    } while ((sint32)index < count);
    return 0;
}
