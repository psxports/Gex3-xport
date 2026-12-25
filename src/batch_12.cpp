#include "psx.h"
#include "xport.h"
#include "game_functions.h"

uint32 G3Function8003420C(uint32 game, uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003420c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 result = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    uint32 camera_address = r_u32(game + 0x4c);
    uint32 vertices = game_progress.frame_buffers.vertices;
    uint32 packets = game_progress.frame_buffers.active_packets;
    G3ActiveObjects active_objects(result);
    const uint32 &object = active_objects.current;
    const uint8 *camera = (const uint8 *)psx_addr(camera_address, 0x8c);
    uint32 scene = ReadLe32(camera + 0x78);
    game_progress.rendered_object_count = 0;
    while (object != 0)
    {
        result = game_progress.game_flags & 0x400;
        if (result != 0)
        {
            result = r_u32(object + 0x14) & 0x02000000;
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
        }
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 model_index = (uint32)r_s16(object + 0xa2);
        uint32 models = level_resources.Resource(descriptor)->models;
        uint32 model = r_u32(models + (model_index << 2));
        uint32 lower = 0 - (uint32)level_resources.Model(model).radius;
        uint32 first = ReadLe32(camera + 0x20);
        uint32 second = ReadLe32(camera + 0x24);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        first = ReadLe32(camera + 0x28);
        second = ReadLe32(camera + 0x2c);
        uint32 third = ReadLe32(camera + 0x30);
        xport_gte_write_control(2, first);
        xport_gte_write_control(3, second);
        xport_gte_write_control(4, third);
        xport_gte_write_data(0, r_u32(object + 0x58));
        xport_gte_write_data(1, r_u32(object + 0x5c));
        xport_gte_execute(0x486012);
        uint32 projected[3];
        for (uint32 axis = 0; axis < 3; ++axis)
            projected[axis] = xport_gte_read_data(25 + axis);
        uint32 depth = projected[0];
        uint32 offset = ReadLe32(camera + 0x60);
        depth -= offset;
        bool visible = false;
        if ((sint32)lower < (sint32)depth)
        {
            uint32 far_limit = ReadLe32(camera + 0x88) - lower;
            if ((sint32)depth < (sint32)far_limit)
            {
                uint32 component = projected[1];
                offset = ReadLe32(camera + 0x64);
                if ((sint32)lower < (sint32)(component - offset))
                {
                    component = projected[2];
                    offset = ReadLe32(camera + 0x68);
                    if ((sint32)lower < (sint32)(component - offset))
                    {
                        first = ReadLe32(camera + 0x40);
                        second = ReadLe32(camera + 0x44);
                        xport_gte_write_control(0, first);
                        xport_gte_write_control(1, second);
                        first = ReadLe32(camera + 0x48);
                        second = ReadLe32(camera + 0x4c);
                        third = ReadLe32(camera + 0x50);
                        xport_gte_write_control(2, first);
                        xport_gte_write_control(3, second);
                        xport_gte_write_control(4, third);
                        xport_gte_write_data(0, r_u32(object + 0x58));
                        xport_gte_write_data(1, r_u32(object + 0x5c));
                        xport_gte_execute(0x486012);
                        uint32 projected_far[3];
                        for (uint32 axis = 0; axis < 3; ++axis)
                            projected_far[axis] = xport_gte_read_data(25 + axis);
                        component = projected_far[0];
                        offset = ReadLe32(camera + 0x6c);
                        if ((sint32)lower < (sint32)(component - offset))
                        {
                            component = projected_far[1];
                            offset = ReadLe32(camera + 0x70);
                            visible = (sint32)lower < (sint32)(component - offset);
                        }
                    }
                }
            }
        }
        uint32 flags = r_u32(object + 0x10);
        w_u32(object + 0x10, visible ? flags | 0x200 : flags & 0xfffffdff);
        if (!visible)
        {
            result = r_u32(object + 0x10) & 0x20000000;
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
        }
        bool generic = (r_u32(object + 0x10) & 0x800) == 0;
        if (generic)
            generic = r_u32(object + 0x30) != 0;
        bool callback = false;
        if (generic)
        {
            descriptor = r_u32(object + 0x1c);
            uint32 signed_depth = (uint32)(sint16)depth;
            model = G3SelectDetailModel(object, level_resources.ModelResource(descriptor), signed_depth);
            uint32 sequence = level_resources.Model(model).texture_animation;
            uint32 time = (uint32)r_s16(object + 0x9e);
            AnimateModelTextures(sequence, time, 0, 0);
            G3Function8002B168(object, frame);
            bool skip_draw = (r_u32(object + 0x10) & 0x20000000) != 0;
            if (skip_draw)
                skip_draw = (r_u32(object + 0x14) & 0x40000000) != 0;
            if (!skip_draw)
            {
                bool alternate = r_u32(object + 0xf8) != 0;
                if (alternate)
                    alternate = (r_u32(object + 0x14) & 0x00800000) == 0;
                signed_depth = (uint32)(sint16)depth;
                if (alternate)
                    G3Function80034BD0(object, scene, vertices, packets, order_table, 0, signed_depth, frame);
                else
                    G3Function80033BA8(object, (const uint8 *)psx_addr(scene, 32), vertices, packets, order_table, 0, signed_depth, frame);
            }
            uint32 current_game = game_progress.game_root_address;
            uint32 overlay = r_u32(current_game + 0x6788);
            if (overlay != 0)
            {
                bool draw_overlay = (r_u32(object + 0x10) & 0x20000000) != 0;
                if (!draw_overlay)
                {
                    descriptor = r_u32(object + 0x1c);
                    draw_overlay = (level_resources.Resource(descriptor)->event_flags & 0x00800000) != 0;
                }
                if (draw_overlay)
                {
                    overlay = r_u32(current_game + 0x6788);
                    G3Function80033BA8(object, (const uint8 *)psx_addr(scene, 32), vertices, packets, order_table, overlay, 10000, frame);
                }
            }
            if ((r_u32(object + 0x14) & 0x40) != 0 && (r_u32(object + 0x10) & 0x40000000) == 0)
                G3Function8002B4B8(scene, object, packets, order_table, frame);
            callback = r_u32(object + 0xf0) != 0;
        }
        else
        {
            result = r_u32(object + 0x18) & 0x400;
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
            result = r_u32(object + 0xf0);
            if (result == 0)
            {
                active_objects.Advance();
                continue;
            }
            callback = true;
        }
        if (callback)
        {
            uint32 target = r_u32(object + 0xf0);
            G3DispatchObjectRender(target, scene, object, vertices, packets, order_table, frame);
        }
        result = game_progress.rendered_object_count + 1;
        game_progress.rendered_object_count = result;
        active_objects.Advance();
    }
    return result;
}

uint32 G3Function80034BD0(uint32 object, uint32 scene, uint32 vertices, uint32 packets, uint32 order_table, uint32 overlay, uint32 depth, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80034bd0, "SLUS_008.06");
    uint32 frame = guest_stack - 0xa8;
    uint32 descriptor = r_u32(object + 0x1c);
    depth = (uint32)((sint32)(depth << 16) >> 16);
    uint32 model = G3SelectDetailModel(object, level_resources.ModelResource(descriptor), depth);
    sint32 layer = r_s16(object + 0xce);
    uint32 flags = r_u32(object + 0x18);
    uint32 matrices = r_u32(object + 0x30);
    uint32 model_vertices = level_resources.Model(model).vertices;
    game_progress.renderer_lighting_enabled = layer > 0 ? 1 : 0;
    uint32 position;
    uint8 surface_normal[6];
    if ((flags & 1) != 0)
    {
        position = r_u32(object + 0xf8);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = r_u16(position + 8 + axis * 2);
            WriteLe16(surface_normal + axis * 2, value);
        }
    }
    else
    {
        uint32 game = game_progress.game_root_address;
        uint32 level = r_u32(game + 0x48);
        uint32 attachment = r_u32(object + 0xf8);
        uint32 terrain = level_resources.Header(level).root;
        uint32 vertex_index = r_u16(attachment);
        uint32 normal_index = (uint32)r_s16(attachment + 8);
        uint32 terrain_vertices = r_u32(terrain + 0x30);
        uint32 normals = r_u32(terrain + 0x40);
        position = terrain_vertices + (vertex_index << 3);
        collision_state.DecodeNormal(normal_index, normals, surface_normal);
    }
    MATRIX surface_matrix;
    BuildSurfaceViewMatrix((uint8 *)&surface_matrix, surface_normal, (const uint8 *)psx_addr(position, 6));
    WriteLe16((uint8 *)&surface_matrix + 18, r_u16(frame + 0x2a));
    MATRIX inverse_matrix;
    G3Function800313E0((uint8 *)&inverse_matrix, (const uint8 *)&surface_matrix, frame);
    uint32 first = r_u32(scene);
    uint32 second = r_u32(scene + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = r_u32(scene + 8);
    second = r_u32(scene + 0xc);
    uint32 third = r_u32(scene + 0x10);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    MATRIX projection_matrix;
    for (uint32 column = 0; column < 3; ++column)
    {
        first = ReadLe16((const uint8 *)&inverse_matrix + column * 2);
        second = ReadLe16((const uint8 *)&inverse_matrix + 6 + column * 2);
        third = ReadLe16((const uint8 *)&inverse_matrix + 12 + column * 2);
        xport_gte_write_data(9, first);
        xport_gte_write_data(10, second);
        xport_gte_write_data(11, third);
        xport_gte_execute(0x49e012);
        first = xport_gte_read_data(9);
        second = xport_gte_read_data(10);
        third = xport_gte_read_data(11);
        WriteLe16((uint8 *)&projection_matrix + 0 + column * 2, first);
        WriteLe16((uint8 *)&projection_matrix + 6 + column * 2, second);
        WriteLe16((uint8 *)&projection_matrix + 12 + column * 2, third);
    }
    first = r_u32(scene + 0x14);
    second = r_u32(scene + 0x18);
    xport_gte_write_control(5, first);
    third = r_u32(scene + 0x1c);
    xport_gte_write_control(6, second);
    xport_gte_write_control(7, third);
    uint32 y = ReadLe16((const uint8 *)&inverse_matrix + 24);
    uint32 x = ReadLe16((const uint8 *)&inverse_matrix + 20);
    xport_gte_write_data(0, x | (y << 16));
    xport_gte_write_data(1, ReadLe32((const uint8 *)&inverse_matrix + 28));
    xport_gte_execute(0x480012);
    for (uint32 axis = 0; axis < 3; ++axis)
        WriteLe32((uint8 *)&projection_matrix + 20 + axis * 4, xport_gte_read_data(25 + axis));
    uint32 model_vertex_bytes = (uint32)level_resources.Model(model).vertex_count << 3;
    const uint8 *model_vertex_view = (const uint8 *)psx_addr(model_vertices, model_vertex_bytes);
    G3Function80034730(model_vertex_view, (uint8 *)psx_addr(vertices, model_vertex_bytes), (const uint8 *)psx_addr(model, 28), (const uint8 *)&surface_matrix, matrices);
    if (game_progress.renderer_lighting_enabled != 0)
    {
        G3Function8003499C(model_vertex_view, (const uint8 *)psx_addr(model, 28), (const uint8 *)psx_addr(scene, 32), matrices);
    }
    G3Function80033A54(0);
    uint32 faces = (uint32)level_resources.Model(model).face_count;
    uint32 limit = r_u32(packets + 8);
    uint32 cursor = r_u32(packets + 4);
    if (cursor + faces * 48 >= limit)
        return 0;
    flags = r_u32(object + 0x10);
    uint32 game = game_progress.game_root_address;
    uint32 lighting = game_progress.renderer_lighting_enabled;
    game_progress.clip_background = ((flags >> 30) ^ 1) & 1;
    if (lighting != 0)
    {
        uint32 level = r_u32(game + 0x48);
        layer = r_s16(object + 0xce);
        uint32 available = r_u32(level + 0xf8);
        if ((sint32)available < layer)
            G3Function80033950();
        else if (layer > 0)
        {
            uint32 table = r_u32(level + 0xf4);
            uint32 selected = table + (uint32)layer * 20;
            uint32 words[4];
            for (uint32 word = 0; word < 4; ++word)
                words[word] = r_u32(selected + word * 4);
            for (uint32 word = 0; word < 4; ++word)
                w_u32(table + word * 4, words[word]);
            uint32 last = r_u32(selected + 0x10);
            w_u32(table + 0x10, last);
        }
        G3Function80033A54(1);
        game = game_progress.game_root_address;
    }
    G3PrimitiveRenderer target = game_progress.primitive_renderer;
    WriteLe16((uint8 *)&projection_matrix + 18, 0);
    uint32 result = target.Render((const uint8 *)psx_addr(model, 28), (const uint8 *)psx_addr(object, 0x1c), (const uint8 *)psx_addr(vertices, model_vertex_bytes), (const uint8 *)&projection_matrix, packets, order_table);
    w_u32(packets + 4, result);
    return result;
}

uint32 G3Function80033950(void)
{
    FUNCTION_MARKER(0x80033950, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 entry = r_u32(level + 0xf4);
    w_u8(entry + 4, 0xff);
    w_u8(entry, 0);
    w_u8(entry + 1, 0);
    w_u8(entry + 5, 0xef);
    game = game_progress.game_root_address;
    uint32 mode = game_progress.display_buffer;
    uint32 page = mode != 0 ? 0x112 : 0x102;
    w_u16(entry + 0x10, 0x1000);
    w_u16(entry + 6, page);
    w_u16(entry + 0x12, 0x800);
    return 0x800;
}

void G3Function80033A54(uint32 enabled)
{
    FUNCTION_MARKER(0x80033a54, "SLUS_008.06");
    if (enabled == 0)
    {
        game_progress.environment_mapping.enabled = 0;
        return;
    }
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 entry = r_u32(level + 0xf4);
    uint32 right = r_u8(entry + 4);
    uint32 left = r_u8(entry);
    uint32 scale = (uint32)r_s16(entry + 0x12);
    uint32 half_width = (uint32)((sint32)(right - left + 1) >> 1);
    uint32 horizontal_product = scale * half_width;
    uint32 bottom = r_u8(entry + 5);
    uint32 top = r_u8(entry + 1);
    uint32 half_height = (uint32)((sint32)(bottom - top + 1) >> 1);
    uint32 vertical_product = scale * half_height;
    game_progress.environment_mapping.offset_v = top + half_height;
    game_progress.environment_mapping.scale_u = (uint32)((sint32)horizontal_product >> 11);
    game_progress.environment_mapping.scale_v = (uint32)((sint32)vertical_product >> 11);
    uint32 value = (uint32)r_s16(entry + 2) << 16;
    game_progress.environment_mapping.palette = value;
    uint32 page = (uint32)r_s16(entry + 6);
    const uint8 *normals = game_progress.level_allocations.normal_buffer;
    game_progress.environment_mapping.offset_u = left + half_width;
    game_progress.environment_mapping.normals = normals;
    game_progress.environment_mapping.enabled = 0xff;
    game_progress.environment_mapping.page = page << 16;
}

uint32 G3Function80033BA8(uint32 object, const uint8 *scene, uint32 vertices, uint32 packets, uint32 order_table, uint32 overlay, uint32 depth, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80033ba8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 descriptor = r_u32(object + 0x1c);
    depth = (uint32)((sint32)(depth << 16) >> 16);
    uint32 model = G3SelectDetailModel(object, level_resources.ModelResource(descriptor), depth);
    uint32 current_descriptor = r_u32(object + 0x1c);
    uint32 descriptor_flags = level_resources.ModelResource(current_descriptor).render_flags;
    uint32 matrices = r_u32(object + 0x30);
    if ((descriptor_flags & 0x10) != 0)
        G3Function80033B18(descriptor, model);
    uint32 game = game_progress.game_root_address;
    game_progress.transition_fade[3] = (uint8)(0);
    G3Function80033A54(0);
    if ((level_resources.Resource(descriptor)->event_flags & 0x00400000) != 0)
    {
        game = game_progress.game_root_address;
        game_progress.palette_mode = 1;
    }
    uint32 animated = level_resources.Resource(descriptor)->animations;
    uint32 vertex_count = level_resources.Model(model).vertex_count;
    uint32 source = level_resources.Model(model).vertices;
    animated = animated != 0 ? 1 : 0;
    if (vertex_count < 0x72)
        vertices = 0x1f80006c;
    bool lighting = r_s16(object + 0xce) > 0;
    if (!lighting)
        lighting = (r_u32(object + 0x18) & 0x20) != 0;
    game = game_progress.game_root_address;
    uint32 mode = game_progress.main_flags;
    game_progress.renderer_lighting_enabled = lighting ? 1 : 0;
    if ((mode & 0x800) != 0 || overlay != 0)
    {
        G3ProjectModelSegments((const uint8 *)psx_addr(source, vertex_count * 8), (uint8 *)psx_addr(vertices, vertex_count * 8), level_resources.Model(model), scene, matrices, overlay != 0 ? (const uint8 *)psx_addr(overlay, 8) : 0, animated);
    }
    else
    {
        G3Function800194C4(source, vertices, model, scene, matrices, frame);
    }
    do
    {
        if (overlay != 0)
        {
            game = game_progress.game_root_address;
            uint32 displacement = game_progress.script_level_values[1];
            game_progress.reverse_winding = 1;
            if (displacement == 0)
            {
                G3PolygonRenderer target = game_progress.polygon_renderer;
                uint32 cursor = target.Render(model, vertices, packets, order_table, frame);
                w_u32(packets + 4, cursor);
            }
            else
            {
                uint32 camera = r_u32(game + 0x4c);
                uint32 first = r_u32(camera + 0x20);
                uint32 second = r_u32(camera + 0x24);
                xport_gte_write_control(0, first);
                xport_gte_write_control(1, second);
                first = r_u32(camera + 0x28);
                second = r_u32(camera + 0x2c);
                uint32 third = r_u32(camera + 0x30);
                xport_gte_write_control(2, first);
                xport_gte_write_control(3, second);
                xport_gte_write_control(4, third);
                xport_gte_write_data(0, r_u32(object + 0x58));
                xport_gte_write_data(1, r_u32(object + 0x5c));
                xport_gte_execute(0x486012);
                uint32 projected[3];
                for (uint32 axis = 0; axis < 3; ++axis)
                    projected[axis] = xport_gte_read_data(25 + axis);
                game = game_progress.game_root_address;
                camera = r_u32(game + 0x4c);
                uint32 distance = projected[0];
                uint32 near_offset = r_u32(camera + 0x60);
                distance -= near_offset;
                displacement = game_progress.script_level_values[1];
                camera = r_u32(game + 0x4c);
                uint32 radius = (uint32)level_resources.Model(model).radius;
                uint32 far_limit = r_u32(camera + 0x88);
                if ((sint32)(distance + displacement) < (sint32)(far_limit - radius))
                {
                    uint32 quarter = (uint32)((sint32)displacement >> 2);
                    uint32 adjusted_order = order_table + (quarter << 2);
                    uint32 previous_order = game_progress.ordering_bucket_count;
                    G3PolygonRenderer target = game_progress.polygon_renderer;
                    game_progress.ordering_bucket_count = previous_order - quarter;
                    uint32 cursor = target.Render(model, vertices, packets, adjusted_order, frame);
                    game = game_progress.game_root_address;
                    w_u32(packets + 4, cursor);
                    game_progress.ordering_bucket_count = previous_order;
                }
            }
            game = game_progress.game_root_address;
            game_progress.reverse_winding = 0;
            break;
        }
        if ((r_u32(object + 0x14) & 0x80) != 0)
        {
            game = game_progress.game_root_address;
            uint32 red = game_progress.transition_tint[0];
            uint32 green = game_progress.transition_tint[1];
            uint32 blue = game_progress.transition_tint[2];
            uint32 cursor = G3Function8001D544(model, vertices, packets, order_table, red, green, blue);
            w_u32(packets + 4, cursor);
        }
        current_descriptor = r_u32(object + 0x1c);
        bool fade = (level_resources.ModelResource(current_descriptor).render_flags & 2) != 0;
        if (!fade)
            fade = (r_u32(object + 0x18) & 0x1000) != 0;
        uint32 fade_flags = 0;
        if (fade)
        {
            fade_flags = r_u32(object + 0x18);
            fade = (fade_flags & 0x20) == 0;
        }
        if (fade)
        {
            game = game_progress.game_root_address;
            uint32 camera = r_u32(game + 0x4c);
            uint32 alpha;
            if ((fade_flags & 0x1000) != 0)
            {
                if (r_u8(object + 0x93) == 0)
                {
                    alpha = 255;
                    if (r_u8(object + 0x91) != 0)
                        w_u32(object + 0x18, fade_flags & 0xffffefff);
                    else
                    {
                        uint32 owner = r_u32(object + 0x20);
                        alpha = 0;
                        if (owner != 0)
                        {
                            uint32 flags = r_u32(owner + 0x18);
                            w_u32(owner + 0x18, flags | 0x80);
                        }
                        uint32 flags = r_u32(object + 0x10);
                        w_u32(object + 0x10, (flags & 0xfffffbff) | 0x30);
                    }
                }
                else
                {
                    uint32 direction = r_u8(object + 0x91);
                    alpha = r_u8(object + 0x90);
                    uint32 delta = r_u8(object + 0x92);
                    w_u8(object + 0x90, direction == 0 ? alpha - delta : alpha + delta);
                    uint32 remaining = r_u8(object + 0x93);
                    w_u8(object + 0x93, remaining - 1);
                }
            }
            else
            {
                uint32 object_x = (uint32)r_s16(object + 0x58);
                uint32 camera_x = (uint32)r_s16(camera);
                uint32 dx = object_x - camera_x;
                uint32 x_square = dx * dx;
                uint32 object_y = (uint32)r_s16(object + 0x5a);
                uint32 camera_y = (uint32)r_s16(camera + 2);
                uint32 dy = object_y - camera_y;
                uint32 y_square = dy * dy;
                uint32 camera_z = (uint32)r_s16(camera + 4);
                uint32 object_z = (uint32)r_s16(object + 0x5c);
                uint32 dz = object_z - camera_z;
                uint32 root = G3SquareRoot12(x_square + y_square + dz * dz);
                current_descriptor = r_u32(object + 0x1c);
                sint32 limit = r_s16(current_descriptor + 0x16);
                sint32 distance = (sint32)root >> 6;
                sint32 quarter = (limit < 0 ? limit + 3 : limit) >> 2;
                sint32 start = limit - quarter;
                alpha = 255;
                if (limit < distance)
                    alpha = 0xffffffff;
                else if (distance >= start)
                {
                    uint32 delta = (uint32)(distance - start);
                    uint32 numerator = (delta << 8) - delta;
                    uint32 quotient;
                    if (quarter == 0)
                        quotient = (sint32)numerator < 0 ? 1 : 0xffffffff;
                    else
                        quotient = (uint32)((sint64)(sint32)numerator / (sint64)quarter);
                    alpha = 255 - quotient;
                }
            }
            if (alpha != 255)
            {
                if ((sint32)alpha >= 0)
                {
                    uint32 cursor = G3Function8001D770(model, vertices, packets, order_table, alpha, alpha, alpha);
                    w_u32(packets + 4, cursor);
                }
                break;
            }
        }
        else
        {
            if ((r_u32(object + 0x14) & 0x100) != 0)
            {
                game = game_progress.game_root_address;
                uint32 red = game_progress.transition_fade[0];
                uint32 green = game_progress.transition_fade[1];
                uint32 blue = game_progress.transition_fade[2];
                uint32 cursor = G3Function8001D770(model, vertices, packets, order_table, red, green, blue);
                w_u32(packets + 4, cursor);
                break;
            }
            sint32 layer = r_s16(object + 0xce);
            bool setup_lighting = layer > 0;
            if (!setup_lighting)
                setup_lighting = (r_u32(object + 0x18) & 0x20) != 0;
            if (setup_lighting)
            {
                if ((r_u32(object + 0x18) & 0x20) != 0)
                    G3Function800339B8(frame);
                else
                {
                    game = game_progress.game_root_address;
                    uint32 level = r_u32(game + 0x48);
                    uint32 available = r_u32(level + 0xf8);
                    if ((sint32)available < layer)
                        G3Function80033950();
                    else
                    {
                        uint32 table = r_u32(level + 0xf4);
                        uint32 selected = table + (uint32)layer * 20;
                        uint32 words[4];
                        for (uint32 word = 0; word < 4; ++word)
                            words[word] = r_u32(selected + word * 4);
                        for (uint32 word = 0; word < 4; ++word)
                            w_u32(table + word * 4, words[word]);
                        uint32 last = r_u32(selected + 0x10);
                        w_u32(table + 0x10, last);
                    }
                }
                G3Function80033A54(1);
                if ((r_u32(object + 0x18) & 0x30) != 0)
                {
                    uint32 cursor = DrawEnvironmentMappedFaces(model, vertices, packets, order_table);
                    w_u32(packets + 4, cursor);
                    break;
                }
            }
        }
        game = game_progress.game_root_address;
        G3PolygonRenderer target = game_progress.polygon_renderer;
        uint32 cursor = target.Render(model, vertices, packets, order_table, frame);
        w_u32(packets + 4, cursor);
    } while (false);
    game = game_progress.game_root_address;
    game_progress.palette_mode = 0;
    return game;
}

uint32 G3Function80033B18(uint32 descriptor, uint32 model)
{
    FUNCTION_MARKER(0x80033b18, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 face = level_resources.Model(model).faces;
    uint32 mode = game_progress.display_buffer;
    uint32 count = (uint32)level_resources.Model(model).face_count;
    uint32 page_bit = mode != 0 ? 0x10 : 0;
    uint32 end = face + count * 12;
    while (face < end)
    {
        if ((r_u8(face + 7) & 2) != 0)
        {
            uint32 texture = r_u32(face + 8);
            uint32 page = r_u16(texture + 6);
            if ((page & 15) < 5)
                w_u16(texture + 6, (page & 0xffffffef) | page_bit);
        }
        face += 12;
    }
    return 0;
}

uint32 G3Function800339B8(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800339b8, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 entry = r_u32(level + 0xf4);
    w_u8(entry, 0);
    w_u8(entry + 1, 0);
    w_u8(entry + 4, 0x7f);
    w_u8(entry + 5, 0x7f);
    uint32 random = game_random.Next();
    w_u16(entry + 6, 0x98);
    w_u16(entry + 0x10, 0x1000);
    w_u16(entry + 0x12, 0x800);
    uint32 remainder = (uint32)((sint32)random % 24);
    uint32 result = ((remainder + 0x110) << 6) | 0x20;
    w_u16(entry + 2, result);
    return result;
}

void G3Function8002B168(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002b168, "SLUS_008.06");
    uint32 frame = guest_stack - 0x90;
    if (r_u32(object + 0x30) == 0)
        return;
    uint32 descriptor = r_u32(object + 0x1c);
    if ((level_resources.Resource(descriptor)->event_flags & 0x00400000) != 0)
        return;
    if ((r_u32(descriptor) & 0x40) != 0)
        return;
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 lights = r_u32(level + 4);
    uint32 scale = game_progress.level_scale;
    uint32 index = (uint32)r_s16(object + 0x8e);
    uint32 table = r_u32(lights + 8);
    uint32 scale_vector[3];
    scale_vector[2] = scale;
    scale_vector[1] = scale;
    scale_vector[0] = scale;
    MATRIX color_matrix;
    bool custom = r_u32(object + 0xd0) != 0;
    uint32 row = table + (index << 6);
    MATRIX light_matrix;
    if (custom)
    {
        MATRIX source_matrix;
        for (uint32 component = 0; component < 6; ++component)
        {
            uint32 value = r_u16(row + component * 2);
            WriteLe16((uint8 *)&source_matrix + component * 2, value);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = (uint32)r_s16(object + 0xd4 + axis * 2);
            uint32 factor = (uint32)r_s16(object + 0xda);
            uint32 product = component * factor;
            WriteLe16((uint8 *)&source_matrix + 12 + axis * 2, (uint32)((sint32)product >> 12));
        }
        for (uint32 column = 0; column < 2; ++column)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 value = r_u16(row + 0x20 + column * 2 + axis * 6);
                WriteLe16((uint8 *)&color_matrix + column * 2 + axis * 6, value);
            }
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 attachment = r_u32(object + 0xd0);
            uint32 value = r_u8(attachment + 8 + axis);
            WriteLe16((uint8 *)&color_matrix + 4 + axis * 6, value << 4);
        }
        uint32 matrices = r_u32(object + 0x30);
        WriteLe16((uint8 *)&source_matrix + 18, r_u16(frame + 0x42));
        MulMatrix0(&source_matrix, (MATRIX *)psx_addr(matrices, 20), &light_matrix);
        SetLightMatrix(&light_matrix);
        if ((r_u32(object + 0x10) & 0x200000) != 0)
            G3Function8005ADF0((uint8 *)&color_matrix, (const uint8 *)scale_vector);
        WriteLe16((uint8 *)&color_matrix + 18, r_u16(frame + 0x62));
        SetColorMatrix(&color_matrix);
    }
    else
    {
        uint32 matrices = r_u32(object + 0x30);
        MulMatrix0((MATRIX *)psx_addr(row, 20), (MATRIX *)psx_addr(matrices, 20), &light_matrix);
        SetLightMatrix(&light_matrix);
        if ((r_u32(object + 0x10) & 0x200000) != 0)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value = r_u16(row + 0x20 + column * 2 + axis * 6);
                    WriteLe16((uint8 *)&color_matrix + column * 2 + axis * 6, value);
                }
            }
            G3Function8005ADF0((uint8 *)&color_matrix, (const uint8 *)scale_vector);
            WriteLe16((uint8 *)&color_matrix + 18, r_u16(frame + 0x62));
            SetColorMatrix(&color_matrix);
        }
        else
            SetColorMatrix((MATRIX *)psx_addr(row + 0x20, 20));
    }
}

uint8 *G3Function8005ADF0(uint8 *matrix, const uint8 *scale)
{
    FUNCTION_MARKER(0x8005adf0, "SLUS_008.06");
    uint32 first_word = ReadLe32(matrix);
    uint32 second_word = ReadLe32(matrix + 4);
    uint32 third_word = ReadLe32(matrix + 8);
    uint32 fourth_word = ReadLe32(matrix + 0xc);
    xport_gte_write_data(8, ReadLe32(scale));
    xport_gte_write_data(9, (uint32)((sint32)(first_word << 16) >> 16));
    xport_gte_write_data(10, (uint32)((sint32)second_word >> 16));
    xport_gte_write_data(11, (uint32)((sint32)(fourth_word << 16) >> 16));
    xport_gte_execute(0x198003d);
    uint32 first_x = xport_gte_read_data(9);
    uint32 first_y = xport_gte_read_data(10);
    uint32 first_z = xport_gte_read_data(11);
    xport_gte_write_data(8, ReadLe32(scale + 4));
    xport_gte_write_data(9, (uint32)((sint32)first_word >> 16));
    xport_gte_write_data(10, (uint32)((sint32)(third_word << 16) >> 16));
    xport_gte_write_data(11, (uint32)((sint32)fourth_word >> 16));
    WriteLe16(matrix, first_x);
    xport_gte_execute(0x198003d);
    uint32 last = (uint32)(sint16)ReadLe16(matrix + 0x10);
    WriteLe16(matrix + 6, first_y);
    WriteLe16(matrix + 0xc, first_z);
    uint32 second_x = xport_gte_read_data(9);
    uint32 second_y = xport_gte_read_data(10);
    uint32 second_z = xport_gte_read_data(11);
    xport_gte_write_data(8, ReadLe32(scale + 8));
    xport_gte_write_data(9, (uint32)((sint32)(second_word << 16) >> 16));
    xport_gte_write_data(10, (uint32)((sint32)third_word >> 16));
    xport_gte_write_data(11, last);
    WriteLe16(matrix + 2, second_x);
    xport_gte_execute(0x198003d);
    WriteLe16(matrix + 8, second_y);
    WriteLe16(matrix + 0xe, second_z);
    uint32 third_x = xport_gte_read_data(9);
    uint32 third_y = xport_gte_read_data(10);
    uint32 third_z = xport_gte_read_data(11);
    WriteLe16(matrix + 4, third_x);
    WriteLe16(matrix + 0xa, third_y);
    WriteLe16(matrix + 0x10, third_z);
    return matrix;
}

uint32 G3Function8001D544(uint32 model, uint32 vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8001D544, "SLUS_008.06");
    uint32 face = level_resources.Model(model).faces;
    uint32 packet = r_u32(packets + 4);
    uint32 end = face + (uint32)level_resources.Model(model).face_count * 12;
    uint32 color = (red & 0xff) | ((green & 0xff) << 8) | ((blue & 0xff) << 16) | 0x4e000000;
    while (face < end)
    {
        if (r_u32(packets + 8) - 0x30 < packet)
            break;
        uint32 first = vertices + ((uint32)r_u16(face) << 3);
        uint32 second = vertices + ((uint32)r_u16(face + 2) << 3);
        uint32 third_index = r_u16(face + 4);
        uint32 second_depth = r_u32(second + 4);
        uint32 third = vertices + (third_index << 3);
        uint32 sum = r_u32(first + 4);
        uint32 third_depth = r_u32(third + 4);
        sum += second_depth;
        sum += third_depth;
        uint32 game = game_progress.game_root_address;
        uint32 flags = r_u8(face + 7);
        uint32 shift = game_progress.depth_bucket_shift;
        uint32 depth = (uint32)((sint32)sum / 3 >> (shift & 31));
        if ((flags & 2) != 0)
        {
            uint32 texture = r_u32(face + 8);
            depth += (uint32)r_s8(texture + 0xb) * 2;
        }
        if ((sint32)depth < (sint32)game_progress.ordering_bucket_count && (sint32)depth >= 0)
        {
            uint32 first_xy = r_u32(first);
            uint32 second_xy = r_u32(second);
            uint32 third_xy = r_u32(third);
            xport_gte_write_data(12, first_xy);
            xport_gte_write_data(14, third_xy);
            xport_gte_write_data(13, second_xy);
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            uint32 winding = game_progress.reverse_winding;
            sint32 area = (sint32)area_word;
            if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
            {
                w_u32(packet + 0x1c, 0x55555555);
                w_u32(packet + 4, 0xe1000228);
                w_u32(packet + 8, color);
                w_u32(packet + 0xc, xport_gte_read_data(12));
                w_u32(packet + 0x10, xport_gte_read_data(13));
                w_u32(packet + 0x14, xport_gte_read_data(14));
                uint32 order = order_table + (depth << 2);
                uint32 repeated_xy = r_u32(packet + 0xc);
                w_u32(packet + 0x18, repeated_xy);
                uint32 previous = r_u32(order);
                w_u32(packet, (previous & 0xffffff) | 0x07000000);
                w_u32(order, packet & 0xffffff);
                uint32 count = r_u32(packets);
                packet += 0x20;
                w_u32(packets, count + 1);
            }
        }
        face += 12;
    }
    return packet;
}

uint32 DrawEnvironmentMappedFaces(uint32 model, uint32 vertices, uint32 packets, uint32 order_table)
{
    FUNCTION_MARKER(0x8001D180, "SLUS_008.06");
    uint32 scene = r_u32(game_progress.game_root_address + 0x48);
    uint32 packet = r_u32(packets + 4);
    uint32 texture = r_u32(scene + 0xf4);
    uint32 face = level_resources.Model(model).faces;
    sint32 right = r_u8(texture + 4);
    sint32 left = r_u8(texture);
    sint32 top = r_u8(texture + 1);
    sint32 half_width = (right - left + 1) / 2;
    sint32 bottom = r_u8(texture + 5);
    uint32 center_u = (uint32)(left + half_width);
    sint32 half_height = (bottom - top + 1) / 2;
    uint32 end = face + (uint32)level_resources.Model(model).face_count * 12;
    uint32 center_v = (uint32)(top + half_height);
    while (face < end)
    {
        uint32 first = vertices + ((uint32)r_u16(face) << 3);
        uint32 second = vertices + ((uint32)r_u16(face + 2) << 3);
        uint32 third_index = r_u16(face + 4);
        uint32 first_xy = r_u32(first);
        uint32 second_xy = r_u32(second);
        uint32 third = vertices + (third_index << 3);
        uint32 third_xy = r_u32(third);
        xport_gte_write_data(12, first_xy);
        xport_gte_write_data(14, third_xy);
        xport_gte_write_data(13, second_xy);
        xport_gte_execute(0x1400006);
        uint32 area_word = xport_gte_read_data(24);
        uint32 winding = game_progress.reverse_winding;
        sint32 area = (sint32)area_word;
        if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
        {
            uint32 first_depth = r_u32(first + 4);
            uint32 second_depth = r_u32(second + 4);
            uint32 third_depth = r_u32(third + 4);
            uint32 sum = first_depth + second_depth + third_depth;
            uint32 shift = game_progress.depth_bucket_shift;
            sint32 limit = (sint32)game_progress.ordering_bucket_count;
            sint32 depth = (sint32)sum / 3 >> (shift & 31);
            if (depth < limit && depth >= 0)
            {
                if (r_u32(packets + 8) - 0x30 < packet)
                    return packet;
                POLY_FT3 *triangle = (POLY_FT3 *)psx_addr(packet, sizeof(POLY_FT3));
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                triangle->rgbc.rgbc = 0x80808080;
                ((uint8 *)&triangle->tag)[3] = 7;
                triangle->rgbc.code = 0x24;
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    uint32 index = r_u16(face + vertex * 2);
                    const uint8 *normal = game_progress.level_allocations.normal_buffer + index * 12;
                    uint32 product = ReadLe32(normal) * (uint32)half_width;
                    triangle->p[vertex].uv.u = (uint8)(center_u + (uint32)((sint32)product >> 13));
                    index = r_u16(face + vertex * 2);
                    normal = game_progress.level_allocations.normal_buffer + index * 12;
                    product = ReadLe32(normal + 4) * (uint32)half_height;
                    triangle->p[vertex].uv.v = (uint8)(center_v + (uint32)((sint32)product >> 13));
                }
                triangle->p[0].attr = r_u16(texture + 2);
                triangle->p[1].attr = r_u16(texture + 6);
                uint32 order = order_table + ((uint32)depth << 2);
                uint32 previous = r_u32(order);
                triangle->tag = (previous & 0xffffff) | 0x07000000;
                w_u32(order, packet & 0xffffff);
                uint32 count = r_u32(packets);
                packet += sizeof(POLY_FT3);
                w_u32(packets, count + 1);
            }
        }
        face += 12;
    }
    return packet;
}

uint32 G3Function800331A8(uint8 *destination, const uint8 *matrix, const uint8 *plane)
{
    FUNCTION_MARKER(0x800331A8, "SLUS_008.06");
    MATRIX reflection = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            sint32 first = (sint16)ReadLe16(plane + row * 2);
            sint32 second = row == column ? first : (sint16)ReadLe16(plane + column * 2);
            uint32 doubled = (uint32)((first * second) >> 12) << 1;
            WriteLe16((uint8 *)&reflection + (row * 3 + column) * 2, (row == column ? 0x1000u : 0u) - doubled);
        }
    }
    MulMatrix0(&reflection, (MATRIX *)matrix, (MATRIX *)destination);
    uint32 normal_x = (uint32)(sint16)ReadLe16(plane);
    uint32 first_product = ReadLe32(matrix + 0x14) * normal_x;
    uint32 normal_y = (uint32)(sint16)ReadLe16(plane + 2);
    uint32 second_product = ReadLe32(matrix + 0x18) * normal_y;
    uint32 normal_z = (uint32)(sint16)ReadLe16(plane + 4);
    uint32 third_product = ReadLe32(matrix + 0x1c) * normal_z;
    uint32 sum = first_product + second_product + third_product;
    uint32 distance = (uint32)(sint16)ReadLe16(plane + 6) << 1;
    distance -= (uint32)((sint32)sum >> 12);
    uint32 product = distance * normal_x;
    uint32 delta_x = (uint32)((sint32)product >> 11);
    product = distance * (uint32)(sint16)ReadLe16(plane + 2);
    uint32 delta_y = (uint32)((sint32)product >> 11);
    product = distance * (uint32)(sint16)ReadLe16(plane + 4);
    uint32 delta_z = (uint32)((sint32)product >> 11);
    WriteLe32(destination + 0x14, ReadLe32(matrix + 0x14) + delta_x);
    uint32 translation = ReadLe32(matrix + 0x18);
    uint32 delta = delta_y;
    WriteLe32(destination + 0x18, translation + delta);
    translation = ReadLe32(matrix + 0x1c);
    delta = delta_z;
    uint32 result = translation + delta;
    WriteLe32(destination + 0x1c, result);
    return result;
}

void G3ProjectModelSegments(const uint8 *source, uint8 *vertices, const G3LevelModel &model, const uint8 *scene, uint32 matrices, const uint8 *overlay, uint32 first_segment)
{
    FUNCTION_MARKER(0x800333F4, "SLUS_008.06");
    uint8 *normal_output = game_progress.level_allocations.normal_buffer;
    uint32 records = model.segments;
    uint32 segment = first_segment;
    uint32 record_offset = segment * 24;
    if ((sint32)segment < model.segment_count)
    {
        uint8 rotated_matrix[20] = {0};
        uint32 record = records + record_offset + 0xa;
        do
        {
            uint32 current_record = model.segments + record_offset;
            if (r_s16(current_record + 0xa) != -1)
            {
                uint32 start_index = (uint32)r_s16(record - 2);
                uint32 end_index = (uint32)r_s16(record);
                const uint8 *vertex = source + (start_index << 3);
                const uint8 *end = source + (end_index << 3);
                uint32 matrix = matrices + (segment << 5);
                MATRIX reflected_matrix;
                const uint8 *matrix_view;
                bool reflected = overlay != 0;
                if (reflected)
                {
                    G3Function800331A8((uint8 *)&reflected_matrix, (const uint8 *)psx_addr(matrix, 32), overlay);
                    matrix_view = (const uint8 *)&reflected_matrix;
                }
                else
                    matrix_view = (const uint8 *)psx_addr(matrix, 32);
                uint32 control0 = ReadLe32(scene);
                uint32 control1 = ReadLe32(scene + 4);
                xport_gte_write_control(0, control0);
                xport_gte_write_control(1, control1);
                uint32 control2 = ReadLe32(scene + 8);
                uint32 control3 = ReadLe32(scene + 0xc);
                uint32 control4 = ReadLe32(scene + 0x10);
                xport_gte_write_control(2, control2);
                xport_gte_write_control(3, control3);
                xport_gte_write_control(4, control4);
                for (uint32 column = 0; column < 3; ++column)
                {
                    const uint8 *input = matrix_view + column * 2;
                    uint32 x = ReadLe16(input);
                    uint32 y = ReadLe16(input + 6);
                    uint32 z = ReadLe16(input + 0xc);
                    xport_gte_write_data(9, x);
                    xport_gte_write_data(10, y);
                    xport_gte_write_data(11, z);
                    xport_gte_execute(0x49e012);
                    x = xport_gte_read_data(9);
                    y = xport_gte_read_data(10);
                    z = xport_gte_read_data(11);
                    uint8 *output = rotated_matrix + column * 2;
                    WriteLe16(output, x);
                    WriteLe16(output + 6, y);
                    WriteLe16(output + 0xc, z);
                }
                uint32 translation_x = ReadLe32(scene + 0x14);
                uint32 translation_y = ReadLe32(scene + 0x18);
                xport_gte_write_control(5, translation_x);
                uint32 translation_z = ReadLe32(scene + 0x1c);
                xport_gte_write_control(6, translation_y);
                xport_gte_write_control(7, translation_z);
                uint32 packed_y = ReadLe16(matrix_view + 0x18) << 16;
                uint32 packed_x = ReadLe16(matrix_view + 0x14);
                xport_gte_write_data(0, packed_x | packed_y);
                xport_gte_write_data(1, ReadLe32(matrix_view + 0x1c));
                xport_gte_execute(0x480012);
                translation_x = xport_gte_read_data(25);
                translation_y = xport_gte_read_data(26);
                translation_z = xport_gte_read_data(27);
                control0 = ReadLe32(rotated_matrix + 0x000);
                control1 = ReadLe32(rotated_matrix + 0x004);
                xport_gte_write_control(0, control0);
                xport_gte_write_control(1, control1);
                control2 = ReadLe32(rotated_matrix + 0x008);
                control3 = ReadLe32(rotated_matrix + 0x00c);
                control4 = ReadLe32(rotated_matrix + 0x010);
                xport_gte_write_control(2, control2);
                xport_gte_write_control(3, control3);
                xport_gte_write_control(4, control4);
                xport_gte_write_control(5, translation_x);
                xport_gte_write_control(6, translation_y);
                xport_gte_write_control(7, translation_z);
                while (vertex <= end)
                {
                    xport_gte_write_data(0, ReadLe32(vertex));
                    xport_gte_write_data(1, ReadLe32(vertex + 4));
                    xport_gte_execute(0x180001);
                    WriteLe32(vertices, xport_gte_read_data(14));
                    uint32 flags = xport_gte_read_control(31);
                    uint32 depth = xport_gte_read_data(19);
                    if (flags != 0)
                    {
                        flags = (uint32)((sint32)flags >> 16);
                        depth |= flags << 30;
                    }
                    uint32 lighting = game_progress.renderer_lighting_enabled;
                    WriteLe32(vertices + 4, depth);
                    if (lighting != 0)
                    {
                        uint32 normal_index = ReadLe16(vertex + 6);
                        uint32 normal = 0x80098838 + (normal_index << 3);
                        xport_gte_write_data(0, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index]) : r_u32(normal));
                        xport_gte_write_data(1, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index] + 4) : r_u32(normal + 4));
                        xport_gte_execute(0x486012);
                        WriteLe32(normal_output, xport_gte_read_data(25));
                        WriteLe32(normal_output + 4, xport_gte_read_data(26));
                        WriteLe32(normal_output + 8, xport_gte_read_data(27));
                        normal_output += 12;
                    }
                    vertex += 8;
                    vertices += 8;
                }
            }
            record += 24;
            sint32 count = model.segment_count;
            ++segment;
            record_offset += 24;
            if ((sint32)segment >= count)
                break;
        } while (true);
    }
    game_progress.projection_light_parameter = xport_gte_read_data(8);
}

uint32 G3Function8002B4B8(uint32 scene, uint32 object, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002B4B8, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x88;
    uint32 shadow;
    if (object == player)
        shadow = named_resources.Get(G3ResourceShadow);
    else if ((r_u32(r_u32(object + 0x1c)) & 0x200) != 0)
        shadow = named_resources.Get(G3ResourceShadow3);
    else
        shadow = named_resources.Get(G3ResourceShadow2);
    if (shadow == 0)
        return 0x800a0000;
    if (r_u32(object + 0xdc) == 0 && r_s16(object + 0xe0) == 0)
        return 0;
    sint32 height = r_s16(object + 0x5c);
    sint32 ground = r_s16(object + 0xe0);
    uint32 shadow_models = level_resources.Resource(shadow)->models;
    uint32 model = r_u32(shadow_models);
    if (height - 0x500 >= ground)
    {
        if ((r_u32(r_u32(object + 0x1c)) & 0x400) == 0)
            return 0;
        if (height - r_s16(object + 0x14c) >= ground)
            return 0;
    }
    uint32 normal_y = (uint32)r_s16(object + 0xb6);
    uint32 normal_z = (uint32)r_s16(object + 0xb8);
    uint32 angle = G3Atan2(normal_y, normal_z);
    uint8 rotation[6];
    WriteLe16(rotation, 0u - angle);
    uint32 normal_x = (uint32)r_s16(object + 0xb4);
    uint32 squared = normal_x * normal_x;
    uint32 root = G3SquareRoot12((uint32)((sint32)(0x01000000u - squared) >> 12));
    normal_x = (uint32)r_s16(object + 0xb4);
    angle = G3Atan2(normal_x, root);
    WriteLe16(rotation + 2, angle);
    WriteLe16(rotation + 4, r_u16(object + 0x64));
    MATRIX shadow_orientation;
    BuildRotationMatrix(rotation, (uint8 *)&shadow_orientation);
    WriteLe32((uint8 *)&shadow_orientation + 20, (uint32)r_s16(object + 0xdc));
    WriteLe32((uint8 *)&shadow_orientation + 24, (uint32)r_s16(object + 0xde));
    WriteLe32((uint8 *)&shadow_orientation + 28, (uint32)r_s16(object + 0xe0));
    uint32 control0 = r_u32(scene);
    uint32 control1 = r_u32(scene + 4);
    xport_gte_write_control(0, control0);
    xport_gte_write_control(1, control1);
    uint32 control2 = r_u32(scene + 8);
    uint32 control3 = r_u32(scene + 0xc);
    uint32 control4 = r_u32(scene + 0x10);
    xport_gte_write_control(2, control2);
    xport_gte_write_control(3, control3);
    xport_gte_write_control(4, control4);
    for (uint32 column = 0; column < 3; ++column)
    {
        const uint8 *input = (const uint8 *)&shadow_orientation + column * 2;
        uint32 x = ReadLe16(input);
        uint32 y = ReadLe16(input + 6);
        uint32 z = ReadLe16(input + 0xc);
        xport_gte_write_data(9, x);
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0x49e012);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
        uint32 output = frame + 0x40 + column * 2;
        w_u16(output, x);
        w_u16(output + 6, y);
        w_u16(output + 0xc, z);
    }
    uint32 translation_x = r_u32(scene + 0x14);
    uint32 translation_y = r_u32(scene + 0x18);
    xport_gte_write_control(5, translation_x);
    uint32 translation_z = r_u32(scene + 0x1c);
    xport_gte_write_control(6, translation_y);
    xport_gte_write_control(7, translation_z);
    uint32 packed_y = ReadLe16((const uint8 *)&shadow_orientation + 24) << 16;
    uint32 packed_x = ReadLe16((const uint8 *)&shadow_orientation + 20);
    xport_gte_write_data(0, packed_x | packed_y);
    xport_gte_write_data(1, ReadLe32((const uint8 *)&shadow_orientation + 28));
    xport_gte_execute(0x480012);
    w_u32(frame + 0x54, xport_gte_read_data(25));
    w_u32(frame + 0x58, xport_gte_read_data(26));
    w_u32(frame + 0x5c, xport_gte_read_data(27));
    uint32 scale;
    if (object == player_lifecycle.object_address)
    {
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 index = (uint32)r_s16(object + 0xa2);
        uint32 models = level_resources.Resource(descriptor)->models;
        uint32 selected = r_u32(models + (index << 2));
        sint32 radius = level_resources.Model(selected).radius;
        uint32 base = (uint32)((radius * 0x1000) / 480);
        sint32 object_height = r_s16(object + 0x5c);
        sint32 ground_height = r_s16(object + 0xe0);
        sint32 attenuation = ((object_height - ground_height) * 0x1000) / 1280;
        uint32 product = base * (0x1000u - (uint32)attenuation);
        scale = (uint32)((sint32)product >> 12);
    }
    else
    {
        uint32 descriptor = r_u32(object + 0x1c);
        if ((r_u32(descriptor) & 0x400) != 0)
        {
            sint32 object_height = r_s16(object + 0x5c);
            sint32 ground_height = r_s16(object + 0xe0);
            sint32 divisor = r_s16(object + 0x14c);
            sint32 numerator = (object_height - ground_height) * 0x1000;
            uint32 quotient = divisor == 0 ? (numerator < 0 ? 1u : 0xffffffffu) : (uint32)(numerator / divisor);
            uint32 tripled = quotient + (quotient << 1);
            uint32 attenuated = 0x1000u - (uint32)((sint32)tripled >> 2);
            uint32 weight = (uint32)r_s16(object + 0x14e);
            uint32 product = attenuated * weight;
            scale = (uint32)((sint32)product >> 7);
        }
        else
        {
            uint32 index = (uint32)r_s16(object + 0xa2);
            uint32 models = level_resources.Resource(descriptor)->models;
            uint32 selected = r_u32(models + (index << 2));
            uint32 radius = (uint32)level_resources.Model(selected).radius << 12;
            uint32 base = radius / 240;
            sint32 object_height = r_s16(object + 0x5c);
            sint32 ground_height = r_s16(object + 0xe0);
            sint32 attenuation = ((object_height - ground_height) * 0x1000) / 1280;
            uint32 product = base * (0x1000u - (uint32)attenuation);
            scale = product >> 12;
        }
    }
    uint32 scales[3];
    scales[2] = scale;
    scales[1] = scale;
    scales[0] = scale;
    if ((r_u32(r_u32(object + 0x1c) + 0x3c) & 0x800) != 0)
    {
        uint32 x = scales[0];
        uint32 z = scales[2];
        scales[0] = (uint32)((sint32)x >> 1);
        uint32 y = scales[1];
        scales[2] = (uint32)((sint32)z >> 1);
        scales[1] = (uint32)((sint32)y >> 1);
    }
    G3Function8005ADF0((uint8 *)psx_addr(frame + 0x40, 18), (const uint8 *)scales);
    w_u32(0x1f80007c, 0x1000);
    w_u32(0x1f800074, 0x1000);
    w_u32(0x1f800078, 0);
    w_u32(0x1f800070, 0);
    w_u32(0x1f800088, 0);
    w_u32(0x1f800084, 0);
    w_u32(0x1f800080, 0);
    uint32 source = level_resources.Model(model).vertices;
    w_u32(0x1f80006c, 0x1000);
    G3Function800194C4(source, 0x1f80008c, model, (const uint8 *)psx_addr(0x1f80006c, 32), frame + 0x40, frame);
    uint32 game = game_progress.game_root_address;
    G3PolygonRenderer target = game_progress.polygon_renderer;
    uint32 result = target.Render(model, 0x1f80008c, packets, order_table, frame);
    w_u32(packets + 4, result);
    return result;
}

uint32 G3Function800330E4(uint32 object, uint32 matrices, uint32 model)
{
    FUNCTION_MARKER(0x800330E4, "SLUS_008.06");
    uint32 output = matrices + 0x20;
    uint32 previous = r_u32(object + 0x30);
    w_u32(object + 0x30, output);
    w_u32(object + 0x34, previous);
    for (uint32 group = 0; group < 2; ++group)
    {
        uint32 offset = group * 0x10;
        uint32 first = r_u32(previous - 0x20 + offset);
        uint32 second = r_u32(previous - 0x1c + offset);
        uint32 third = r_u32(previous - 0x18 + offset);
        uint32 fourth = r_u32(previous - 0x14 + offset);
        w_u32(matrices + offset, first);
        w_u32(matrices + offset + 4, second);
        w_u32(matrices + offset + 8, third);
        w_u32(matrices + offset + 0xc, fourth);
    }
    sint32 count = level_resources.Model(model).segment_count;
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    do
    {
        for (uint32 group = 0; group < 2; ++group)
        {
            uint32 offset = group * 0x10;
            uint32 first = r_u32(previous + offset);
            uint32 second = r_u32(previous + offset + 4);
            uint32 third = r_u32(previous + offset + 8);
            uint32 fourth = r_u32(previous + offset + 0xc);
            w_u32(output + offset, first);
            w_u32(output + offset + 4, second);
            w_u32(output + offset + 8, third);
            w_u32(output + offset + 0xc, fourth);
        }
        output += 0x20;
        count = level_resources.Model(model).segment_count;
        ++index;
        previous += 0x20;
    } while ((sint32)index < count);
    return 0;
}

uint32 G3Function80031EAC(uint32 object)
{
    FUNCTION_MARKER(0x80031EAC, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x18);
    uint32 changed = (flags << 1) & 0x80;
    bool different = false;
    for (uint32 offset = 0; offset < 24; offset += 4)
    {
        uint32 current = r_u32(object + 0x58 + offset);
        uint32 previous = r_u32(object + 0x70 + offset);
        if (current != previous)
        {
            different = true;
            break;
        }
    }
    if (different || r_u32(object + 0x30) == 0 || (flags & 0x100) != 0)
        changed |= 0x40;
    uint32 result = (flags & 0xfffffe3f) | changed;
    w_u32(object + 0x18, result);
    return result;
}

uint32 G3Function800315E8(uint32 object, uint32 matrices, uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800315E8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 scaled = 0;
    uint32 segment = level_resources.Model(model).segments;
    uint32 previous = r_u32(object + 0x30);
    sint32 rotation_z = r_s16(object + 0x64);
    w_u32(object + 0x30, matrices);
    w_u32(object + 0x34, previous);
    if (rotation_z != 0 || r_u32(object + 0x60) != 0)
        G3Function8005BD00((const uint8 *)psx_addr(object + 0x60, 6), 0x1f800090);
    else
    {
        w_u32(0x1f8000a0, 0x1000);
        w_u32(0x1f800098, 0x1000);
        w_u32(0x1f800090, 0x1000);
        w_u32(0x1f80009c, 0);
        w_u32(0x1f800094, 0);
    }
    if (r_u32(object + 0x68) != 0x10001000 || r_s16(object + 0x6c) != 0x1000)
    {
        scaled = 1;
        w_u32(0x1f800028, (uint32)r_s16(object + 0x68));
        w_u32(0x1f80002c, (uint32)r_s16(object + 0x6a));
        w_u32(0x1f800030, (uint32)r_s16(object + 0x6c));
        G3Function8005ADF0((uint8 *)psx_addr(0x1f800090, 18), (const uint8 *)psx_addr(0x1f800028, 12));
    }
    w_u32(0x1f8000a4, (uint32)r_s16(object + 0x58));
    w_u32(0x1f8000a8, (uint32)r_s16(object + 0x5a));
    w_u32(0x1f8000ac, (uint32)r_s16(object + 0x5c));
    sint32 count = level_resources.Model(model).segment_count;
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    do
    {
        if (r_s16(segment + 6) != -1 || r_u32(segment + 0x14) != 0)
        {
            if ((r_u32(segment) & 3) != 0)
            {
                w_u32(frame + 0x10, scaled);
                G3Function80031A14(segment, matrices, 0x1f800090, object, scaled);
            }
            else
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 offset = group * 0x10;
                    uint32 first = r_u32(0x1f800090 + offset);
                    uint32 second = r_u32(0x1f800094 + offset);
                    uint32 third = r_u32(0x1f800098 + offset);
                    uint32 fourth = r_u32(0x1f80009c + offset);
                    w_u32(matrices + offset, first);
                    w_u32(matrices + offset + 4, second);
                    w_u32(matrices + offset + 8, third);
                    w_u32(matrices + offset + 0xc, fourth);
                }
            }
            w_u16(matrices + 0x12, scaled);
        }
        matrices += 0x20;
        count = level_resources.Model(model).segment_count;
        ++index;
        segment += 0x18;
    } while ((sint32)index < count);
    return 0;
}

uint32 G3Function800317F0(uint32 object, uint32 matrices, uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800317F0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    bool prepared = false;
    w_u16(frame + 0x18, 0);
    w_u32(frame + 0x54, model);
    uint32 segment = level_resources.Model(model).segments;
    uint32 previous = r_u32(object + 0x30);
    w_u32(object + 0x30, matrices);
    w_u32(object + 0x34, previous);
    uint32 current_model = r_u32(frame + 0x54);
    sint32 count = level_resources.Model(current_model).segment_count;
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    do
    {
        if (r_s16(segment + 6) != -1 || r_u32(segment + 0x14) != 0)
        {
            if ((r_u32(segment) & 3) != 0)
            {
                if (!prepared)
                {
                    if (r_s16(object + 0x64) != 0 || r_u32(object + 0x60) != 0)
                        G3Function8005BD00((const uint8 *)psx_addr(object + 0x60, 6), 0x1f800098);
                    else
                    {
                        w_u32(0x1f8000a8, 0x1000);
                        w_u32(0x1f8000a0, 0x1000);
                        w_u32(0x1f800098, 0x1000);
                        w_u32(0x1f8000a4, 0);
                        w_u32(0x1f80009c, 0);
                    }
                    if (r_u32(object + 0x68) != 0x10001000 || r_s16(object + 0x6c) != 0x1000)
                    {
                        uint32 scale_x = (uint32)r_s16(object + 0x68);
                        w_u16(frame + 0x18, 1);
                        w_u32(0x1f800028, scale_x);
                        w_u32(0x1f80002c, (uint32)r_s16(object + 0x6a));
                        w_u32(0x1f800030, (uint32)r_s16(object + 0x6c));
                        G3Function8005ADF0((uint8 *)psx_addr(0x1f800098, 18), (const uint8 *)psx_addr(0x1f800028, 12));
                    }
                    w_u32(0x1f8000ac, (uint32)r_s16(object + 0x58));
                    w_u32(0x1f8000b0, (uint32)r_s16(object + 0x5a));
                    uint32 position_z = (uint32)r_s16(object + 0x5c);
                    prepared = true;
                    w_u32(0x1f8000b4, position_z);
                }
                uint32 scaled = r_u16(frame + 0x18);
                w_u32(frame + 0x10, scaled);
                G3Function80031A14(segment, matrices, 0x1f800098, object, scaled);
                w_u16(matrices + 0x12, r_u16(frame + 0x18));
            }
            else
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 offset = group * 0x10;
                    uint32 first = r_u32(previous + offset);
                    uint32 second = r_u32(previous + offset + 4);
                    uint32 third = r_u32(previous + offset + 8);
                    uint32 fourth = r_u32(previous + offset + 0xc);
                    w_u32(matrices + offset, first);
                    w_u32(matrices + offset + 4, second);
                    w_u32(matrices + offset + 8, third);
                    w_u32(matrices + offset + 0xc, fourth);
                }
            }
        }
        matrices += 0x20;
        previous += 0x20;
        current_model = r_u32(frame + 0x54);
        count = level_resources.Model(current_model).segment_count;
        ++index;
        segment += 0x18;
    } while ((sint32)index < count);
    return 0;
}

void G3Function80031A14(uint32 segment, uint32 matrix, uint32 parent_matrix, uint32 object, uint32 scaled)
{
    FUNCTION_MARKER(0x80031A14, "SLUS_008.06");
    if (r_s16(segment + 0x10) != 0 || r_u32(segment + 0xc) != 0)
    {
        uint32 control0 = r_u32(parent_matrix);
        uint32 control1 = r_u32(parent_matrix + 4);
        xport_gte_write_control(0, control0);
        xport_gte_write_control(1, control1);
        uint32 control2 = r_u32(parent_matrix + 8);
        uint32 control3 = r_u32(parent_matrix + 0xc);
        uint32 control4 = r_u32(parent_matrix + 0x10);
        xport_gte_write_control(2, control2);
        xport_gte_write_control(3, control3);
        xport_gte_write_control(4, control4);
        xport_gte_write_data(0, r_u32(segment + 0xc));
        xport_gte_write_data(1, r_u32(segment + 0x10));
        xport_gte_execute(0x486012);
        uint32 x = xport_gte_read_data(9);
        uint32 y = xport_gte_read_data(10);
        uint32 z = xport_gte_read_data(11);
        w_u16(0x1f800008, x);
        w_u16(0x1f80000a, y);
        w_u16(0x1f80000c, z);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = r_u16(0x1f800008 + axis * 2);
            uint32 position = r_u16(object + 0x58 + axis * 2);
            w_u16(0x1f800008 + axis * 2, value + position);
        }
    }
    else
    {
        w_u16(0x1f800008, r_u16(object + 0x58));
        w_u16(0x1f80000a, r_u16(object + 0x5a));
        w_u16(0x1f80000c, r_u16(object + 0x5c));
    }
    uint32 position_x = (uint32)r_s16(0x1f800008);
    uint32 position_y = (uint32)r_s16(0x1f80000a);
    w_u32(0x1f8000e4, position_x);
    uint32 position_z = (uint32)r_s16(0x1f80000c);
    w_u32(0x1f8000e8, position_y);
    w_u32(0x1f8000ec, position_z);
    uint32 flags = r_u32(segment);
    if ((flags & 1) != 0)
    {
        w_u16(0x1f800058, r_u16(parent_matrix + 4));
        uint32 parent_y = r_u16(parent_matrix + 0xa);
        w_u16(0x1f80005a, parent_y);
        uint32 parent_z = r_u16(parent_matrix + 0x10);
        w_u16(0x1f80005c, parent_z);
        uint32 angle = G3Atan2((uint32)((sint32)(parent_y << 16) >> 16), (uint32)((sint32)(parent_z << 16) >> 16));
        uint32 parent_x = (uint32)r_s16(0x1f800058);
        uint32 square = parent_x * parent_x;
        w_u16(0x1f800010, 0u - angle);
        uint32 root = G3SquareRoot12((uint32)((sint32)(0x01000000u - square) >> 12));
        angle = G3Atan2((uint32)r_s16(0x1f800058), root);
        w_u16(0x1f800012, angle);
        w_u16(0x1f800014, 0);
        G3Function8005BD00((const uint8 *)psx_addr(0x1f800010, 6), 0x1f800070);
        TransposeMatrix((MATRIX *)psx_addr(0x1f800070, 18), (MATRIX *)psx_addr(0x1f800038, 18));
        uint32 target_x = r_u16(0x1f800000);
        uint32 origin_x = r_u16(0x1f800008);
        uint32 origin_y = r_u16(0x1f80000a);
        uint32 origin_z = r_u16(0x1f80000c);
        w_u16(0x1f800060, target_x - origin_x);
        uint32 target_y = r_u16(0x1f800002);
        uint32 target_z = r_u16(0x1f800004);
        w_u16(0x1f800062, target_y - origin_y);
        w_u16(0x1f800064, target_z - origin_z);
        uint32 control0 = r_u32(0x1f800038);
        uint32 control1 = r_u32(0x1f80003c);
        xport_gte_write_control(0, control0);
        xport_gte_write_control(1, control1);
        uint32 control2 = r_u32(0x1f800040);
        uint32 control3 = r_u32(0x1f800044);
        uint32 control4 = r_u32(0x1f800048);
        xport_gte_write_control(2, control2);
        xport_gte_write_control(3, control3);
        xport_gte_write_control(4, control4);
        xport_gte_write_data(0, r_u32(0x1f800060));
        xport_gte_write_data(1, r_u32(0x1f800064));
        xport_gte_execute(0x486012);
        uint32 x = xport_gte_read_data(9);
        uint32 y = xport_gte_read_data(10);
        uint32 z = xport_gte_read_data(11);
        w_u16(0x1f800068, x);
        w_u16(0x1f80006a, y);
        w_u16(0x1f80006c, z);
        uint32 turn_y = (uint32)r_s16(0x1f80006a);
        uint32 turn_x = (uint32)r_s16(0x1f800068);
        angle = G3Atan2(turn_y, turn_x);
        w_u16(0x1f800014, angle + 0x400);
        w_u32(0x1f8000e0, 0x1000);
        w_u32(0x1f8000d8, 0x1000);
        w_u32(0x1f8000d0, 0x1000);
        w_u32(0x1f8000dc, 0);
        w_u32(0x1f8000d4, 0);
        if (scaled != 0)
            G3Function8005ADF0((uint8 *)psx_addr(0x1f8000d0, 18), (const uint8 *)psx_addr(0x1f800028, 12));
        angle = (uint32)r_s16(0x1f800014);
        if (angle != 0)
            RotateMatrixRowsZ(angle, (uint8 *)psx_addr(0x1f8000d0, 12));
        angle = (uint32)r_s16(0x1f800012);
        if (angle != 0)
            RotateMatrixRowsY(angle, (uint8 *)psx_addr(0x1f8000d0, 18));
        angle = (uint32)r_s16(0x1f800010);
        if (angle != 0)
            RotateMatrixRowsX(angle, (uint8 *)psx_addr(0x1f8000d0, 18));
    }
    else if ((flags & 2) != 0)
    {
        uint32 origin_x = (uint32)r_s16(0x1f800008);
        uint32 target_x = (uint32)r_s16(0x1f800000);
        uint32 target_y = (uint32)r_s16(0x1f800002);
        w_u32(0x1f800018, target_x - origin_x);
        uint32 origin_y = (uint32)r_s16(0x1f80000a);
        uint32 target_z = (uint32)r_s16(0x1f800004);
        uint32 origin_z = (uint32)r_s16(0x1f80000c);
        w_u32(0x1f80001c, target_y - origin_y);
        w_u32(0x1f800020, target_z - origin_z);
        uint32 length = G3Function8002FD3C(0x1f800018);
        uint32 delta_y = r_u32(0x1f80001c);
        uint32 delta_x = r_u32(0x1f800018);
        uint32 angle = G3Atan2(delta_y, delta_x);
        uint32 delta_z = r_u32(0x1f800020);
        w_u16(0x1f800014, angle + 0x400);
        angle = G3Atan2(length, delta_z);
        w_u16(0x1f800010, angle + 0xc00);
        w_u32(0x1f8000e0, 0x1000);
        w_u32(0x1f8000d8, 0x1000);
        w_u32(0x1f8000d0, 0x1000);
        w_u32(0x1f8000dc, 0);
        w_u32(0x1f8000d4, 0);
        if (scaled != 0)
            G3Function8005ADF0((uint8 *)psx_addr(0x1f8000d0, 18), (const uint8 *)psx_addr(0x1f800028, 12));
        angle = (uint32)r_s16(object + 0x62);
        if (angle != 0)
            RotateMatrixRowsY(angle, (uint8 *)psx_addr(0x1f8000d0, 18));
        angle = (uint32)r_s16(0x1f800010);
        if (angle != 0)
            RotateMatrixRowsX(angle, (uint8 *)psx_addr(0x1f8000d0, 18));
        angle = (uint32)r_s16(0x1f800014);
        if (angle != 0)
            RotateMatrixRowsZ(angle, (uint8 *)psx_addr(0x1f8000d0, 12));
    }
    for (uint32 group = 0; group < 2; ++group)
    {
        uint32 offset = group * 0x10;
        uint32 first = r_u32(0x1f8000d0 + offset);
        uint32 second = r_u32(0x1f8000d4 + offset);
        uint32 third = r_u32(0x1f8000d8 + offset);
        uint32 fourth = r_u32(0x1f8000dc + offset);
        w_u32(matrix + offset, first);
        w_u32(matrix + offset + 4, second);
        w_u32(matrix + offset + 8, third);
        w_u32(matrix + offset + 0xc, fourth);
    }
}

uint32 G3Function8002FD3C(uint32 vector)
{
    FUNCTION_MARKER(0x8002FD3C, "SLUS_008.06");
    uint32 first = r_u32(vector);
    uint32 second = r_u32(vector + 4);
    if ((sint32)first < 0)
        first = 0u - first;
    if ((sint32)second < 0)
        second = 0u - second;
    if ((sint32)second < (sint32)first)
    {
        uint32 temporary = first;
        first = second;
        second = temporary;
    }
    uint32 weighted = second * 30 + first * 12;
    return (uint32)((sint32)weighted >> 5);
}

uint32 G3UpdateObjectExtents(uint32 object)
{
    FUNCTION_MARKER(0x80031F5C, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 index = (uint32)r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models + (index << 2));
    const G3LevelModel &geometry = level_resources.Model(model);
    if (geometry.segment_count == 1)
    {
        uint32 records = geometry.segments;
        if (r_u32(records + 0x1c) == 1 && r_u32(records + 0x24) == 0 && r_u32(records + 0x14) == 0)
        {
            w_u32(object + 0xc8, geometry.half_extent[0] | ((uint32)geometry.half_extent[1] << 16));
            uint32 result = geometry.half_extent[2];
            w_u16(object + 0xcc, result);
            return result;
        }
    }
    uint32 x = (uint32)(sint16)geometry.half_extent[0];
    uint32 y = (uint32)(sint16)geometry.half_extent[1];
    uint32 z = (uint32)(sint16)geometry.half_extent[2];
    if ((x | y | z) == 0 || (r_u32(object + 0x60) == 0 && r_s16(object + 0x64) == 0))
    {
        w_u16(object + 0xc8, x);
        w_u16(object + 0xca, y);
        w_u16(object + 0xcc, z);
        return 0;
    }
    uint32 matrix = r_u32(object + 0x30);
    uint32 control0 = r_u32(matrix);
    uint32 control1 = r_u32(matrix + 4);
    xport_gte_write_control(0, control0);
    xport_gte_write_control(1, control1);
    uint32 control2 = r_u32(matrix + 8);
    uint32 control3 = r_u32(matrix + 0xc);
    uint32 control4 = r_u32(matrix + 0x10);
    xport_gte_write_control(2, control2);
    xport_gte_write_control(3, control3);
    xport_gte_write_control(4, control4);
    w_u16(0x1f800010, x);
    w_u16(0x1f800012, y);
    w_u16(0x1f800014, z);
    xport_gte_write_data(0, r_u32(0x1f800010));
    xport_gte_write_data(1, r_u32(0x1f800014));
    xport_gte_execute(0x486012);
    uint32 extents[3] = {0, 0, 0};
    w_u32(0x1f800018, xport_gte_read_data(25));
    w_u32(0x1f80001c, xport_gte_read_data(26));
    w_u32(0x1f800020, xport_gte_read_data(27));
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        if (corner == 1)
        {
            w_u16(0x1f800012, 0u - y);
            w_u16(0x1f800014, z);
        }
        else
            w_u16(0x1f800014, 0u - z);
        if (corner != 0)
        {
            w_u32(0x1f800018, xport_gte_read_data(25));
            w_u32(0x1f80001c, xport_gte_read_data(26));
            w_u32(0x1f800020, xport_gte_read_data(27));
        }
        xport_gte_write_data(0, r_u32(0x1f800010));
        xport_gte_write_data(1, r_u32(0x1f800014));
        xport_gte_execute(0x486012);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 magnitude = r_u32(0x1f800018 + axis * 4);
            if ((sint32)magnitude < 0)
                magnitude = 0u - magnitude;
            if ((sint32)extents[axis] < (sint32)magnitude)
                extents[axis] = magnitude;
        }
    }
    w_u32(0x1f800018, xport_gte_read_data(25));
    w_u32(0x1f80001c, xport_gte_read_data(26));
    w_u32(0x1f800020, xport_gte_read_data(27));
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 magnitude = r_u32(0x1f800018 + axis * 4);
        if ((sint32)magnitude < 0)
            magnitude = 0u - magnitude;
        result = (sint32)extents[axis] < (sint32)magnitude ? 1u : 0u;
        if (result != 0)
            extents[axis] = magnitude;
    }
    w_u16(object + 0xc8, extents[0]);
    w_u16(object + 0xca, extents[1]);
    w_u16(object + 0xcc, extents[2]);
    return result;
}

void G3Function800322CC(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800322CC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 matrices = game_progress.frame_buffers.matrix_cursor;
    uint32 list = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    uint32 camera = r_u32(game + 0x4c);
    G3ActiveObjects active_objects(list);
    const uint32 &object = active_objects.current;
    w_u16(0x1f800000, r_u16(camera));
    camera = r_u32(game + 0x4c);
    w_u16(0x1f800002, r_u16(camera + 2));
    camera = r_u32(game + 0x4c);
    w_u16(0x1f800004, r_u16(camera + 4));
    while (object != 0)
    {
        G3Function80031EAC(object);
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 index = (uint32)r_s16(object + 0xa2);
        uint32 model_table = level_resources.Resource(descriptor)->models;
        uint32 model = r_u32(model_table + (index << 2));
        uint32 count = (uint32)level_resources.Model(model).segment_count;
        uint32 limit = game_progress.frame_buffers.matrix_limit;
        uint32 required_end = matrices + (count << 5) + 0x20;
        if (limit < required_end)
            w_u32(object + 0x30, 0);
        else
        {
            bool billboard = (r_u32(descriptor) & 0x40) != 0 && count == 1;
            bool animated = false;
            bool recompute = true;
            uint32 rotation = matrices;
            if (billboard)
            {
                uint32 target_x = (uint32)r_s16(0x1f800000);
                uint32 origin_x = (uint32)r_s16(object + 0x58);
                uint32 target_y = (uint32)r_s16(0x1f800002);
                w_u32(0x1f800018, target_x - origin_x);
                uint32 origin_y = (uint32)r_s16(object + 0x5a);
                uint32 target_z = (uint32)r_s16(0x1f800004);
                w_u32(0x1f80001c, target_y - origin_y);
                uint32 origin_z = (uint32)r_s16(object + 0x5c);
                w_u32(0x1f800020, target_z - origin_z);
                uint32 length = G3Function8002FD3C(0x1f800018);
                uint32 dy = r_u32(0x1f80001c);
                uint32 dx = r_u32(0x1f800018);
                uint32 angle = G3Atan2(dy, dx);
                uint32 dz = r_u32(0x1f800020);
                w_u16(0x1f800010, angle + 0x400);
                angle = G3Atan2(length, dz);
                w_u16(0x1f800014, angle + 0xc00);
                w_u16(0x1f800012, 0);
                G3Function8005BD00((const uint8 *)psx_addr(0x1f800010, 6), 0x1f8000f0);
                w_u32(0x1f800104, (uint32)r_s16(object + 0x58));
                w_u32(0x1f800108, (uint32)r_s16(object + 0x5a));
                uint32 z = (uint32)r_s16(object + 0x5c);
                w_u16(0x1f800102, 0);
                w_u32(0x1f80010c, z);
                uint32 previous = r_u32(object + 0x30);
                w_u32(object + 0x30, matrices);
                w_u32(object + 0x34, previous);
                rotation = 0x1f8000f0;
            }
            else
            {
                animated = level_resources.Resource(descriptor)->animations != 0;
                recompute = (r_u32(object + 0x18) & 0x40) != 0;
                if (animated)
                {
                    if (recompute)
                        BuildAnimatedSegmentMatrices(object, descriptor, matrices, model);
                    else
                        G3Function800330E4(object, matrices, model);
                }
                else if (recompute)
                    G3Function800315E8(object, matrices, model, frame);
                else
                    G3Function800317F0(object, matrices, model, frame);
            }
            if (recompute)
            {
                const G3LevelModel &geometry = level_resources.Model(model);
                if ((geometry.center[0] | ((uint32)geometry.center[1] << 16)) != 0 || (sint16)geometry.center[2] != 0)
                {
                    uint32 control0 = r_u32(rotation);
                    uint32 control1 = r_u32(rotation + 4);
                    xport_gte_write_control(0, control0);
                    xport_gte_write_control(1, control1);
                    uint32 control2 = r_u32(rotation + 8);
                    uint32 control3 = r_u32(rotation + 0xc);
                    uint32 control4 = r_u32(rotation + 0x10);
                    xport_gte_write_control(2, control2);
                    xport_gte_write_control(3, control3);
                    xport_gte_write_control(4, control4);
                    xport_gte_write_data(0, (geometry.center[0] | ((uint32)geometry.center[1] << 16)));
                    xport_gte_write_data(1, (geometry.center[2] | ((uint32)(uint16)geometry.radius << 16)));
                    xport_gte_execute(0x486012);
                    uint32 temporary = billboard ? 0x1f800018 : object + 0xbc;
                    w_u32(temporary, xport_gte_read_data(25));
                    w_u32(temporary + 4, xport_gte_read_data(26));
                    w_u32(temporary + 8, xport_gte_read_data(27));
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        uint32 offset = r_u32(temporary + axis * 4);
                        uint32 translation = r_u32(rotation + 0x14 + axis * 4);
                        w_u32(object + 0xbc + axis * 4, offset + translation);
                    }
                }
                else
                {
                    w_u32(object + 0xbc, r_u32(rotation + 0x14));
                    w_u32(object + 0xc0, r_u32(rotation + 0x18));
                    w_u32(object + 0xc4, r_u32(rotation + 0x1c));
                }
            }
            if (billboard)
            {
                for (uint32 group = 0; group < 2; ++group)
                {
                    uint32 offset = group * 0x10;
                    uint32 first = r_u32(0x1f8000f0 + offset);
                    uint32 second = r_u32(0x1f8000f4 + offset);
                    uint32 third = r_u32(0x1f8000f8 + offset);
                    uint32 fourth = r_u32(0x1f8000fc + offset);
                    w_u32(matrices + offset, first);
                    w_u32(matrices + offset + 4, second);
                    w_u32(matrices + offset + 8, third);
                    w_u32(matrices + offset + 0xc, fourth);
                }
                matrices += 0x20;
            }
            else
            {
                uint32 bytes = (uint32)level_resources.Model(model).segment_count << 5;
                if (animated)
                    bytes += 0x20;
                matrices += bytes;
            }
        }
        uint32 changed = r_u32(object + 0x18) & 0xc0;
        if (changed == 0x40)
        {
            if (object != player_lifecycle.object_address)
            {
                descriptor = r_u32(object + 0x1c);
                index = (uint32)r_s16(object + 0xa2);
                model_table = level_resources.Resource(descriptor)->models;
                uint32 selected = r_u32(model_table + (index << 2));
                sint32 z = r_s16(selected + 0x2c);
                sint32 y = r_s16(selected + 0x2a);
                uint32 maximum = r_u16(selected + 0x2c);
                uint32 y_bits = r_u16(selected + 0x2a);
                if (z < y)
                    maximum = y_bits;
                sint32 signed_maximum = (sint32)(maximum << 16) >> 16;
                sint32 x = r_s16(selected + 0x28);
                uint32 x_bits = r_u16(selected + 0x28);
                if (signed_maximum < x)
                    maximum = x_bits;
                signed_maximum = (sint32)(maximum << 16) >> 16;
                uint32 expanded = (uint32)signed_maximum + (uint32)(signed_maximum >> 1);
                w_u16(object + 0xcc, expanded);
                w_u16(object + 0xca, expanded);
                w_u16(object + 0xc8, expanded);
            }
        }
        else if (changed == 0x80)
            G3UpdateObjectExtents(object);
        active_objects.Advance();
    }
    game_progress.frame_buffers.matrix_cursor = matrices;
}
