#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"

typedef char EffectPacketSizeCheck[sizeof(POLY_F3) == 20 && sizeof(LINE_F3) == 24 && sizeof(POLY_G3) == 28 && sizeof(POLY_FT3) == 32 && sizeof(POLY_FT4) == 40 ? 1 : -1];

void EffectPool::Draw(uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80042acc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 context = game_progress.frame_buffers.active_packets;
    hd_effect_boundary(true);
    EffectListNode *node = active_effects.next;
    uint32 packet = game_progress.frame_buffers.Page(context).next;
    const MATRIX &view = game_progress.camera_matrices.projection;
    while (node != 0)
    {
        uint32 limit = game_progress.frame_buffers.Page(context).end;
        if (packet + 0x28 >= limit)
            break;
        EffectState &effect_state = *node->effect;
        uint32 flags = effect_state.flags;
        EffectListNode *next = node->next;
        if ((flags & 0x10) == 0)
        {
            if ((flags & 0x20) != 0)
            {
                EffectState::UpdateTransformedEffect(effect_state, frame);
                if ((effect_state.flags & 0x10) != 0)
                {
                    node = next;
                    continue;
                }
            }
            do
            {
                MATRIX &matrix = effect_state.transform->matrix;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    matrix.t[axis] = (sint16)effect_state.position[axis];
                }
                MATRIX &projected = geometry_workspace.effect;
                ComposeModelView(view, matrix, projected);
                SetRotMatrix(&projected);
                SetTransMatrix(&projected);
                flags = effect_state.flags;
                uint16 scaled[4][3];
                uint32 uv[4] = {};
                if ((flags & 0x12000) != 0)
                {
                    uint32 scale_axis = (flags & 0x2000) != 0 ? 1 : 2;
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        sint32 coord = (sint16)effect_state.vertices[vertex].coord[0];
                        sint32 scale = (sint16)effect_state.vertices[0].coord[scale_axis];
                        scaled[vertex][0] = (uint16)((coord * scale) >> 12);
                    }
                    if ((flags & 0x2000) != 0)
                    {
                        for (uint32 vertex = 0; vertex < 2; ++vertex)
                        {
                            sint32 coord = (sint16)effect_state.vertices[vertex].coord[2];
                            sint32 scale = (sint16)effect_state.vertices[2].coord[1];
                            scaled[vertex][2] = (uint16)((coord * scale) >> 12);
                        }
                        sint32 coord = (sint16)effect_state.vertices[2].coord[2];
                        sint32 scale = (sint16)effect_state.vertices[2].coord[1];
                        sint32 product = coord * scale;
                        scaled[0][1] = 0;
                        scaled[1][1] = 0;
                        scaled[2][1] = 0;
                        scaled[2][2] = (uint16)(product >> 12);
                    }
                    else
                    {
                        for (uint32 vertex = 0; vertex < 2; ++vertex)
                        {
                            sint32 coord = (sint16)effect_state.vertices[vertex].coord[1];
                            sint32 scale = (sint16)effect_state.vertices[2].coord[2];
                            scaled[vertex][1] = (uint16)((coord * scale) >> 12);
                        }
                        sint32 coord = (sint16)effect_state.vertices[2].coord[1];
                        sint32 scale = (sint16)effect_state.vertices[2].coord[2];
                        sint32 product = coord * scale;
                        scaled[0][2] = 0;
                        scaled[1][2] = 0;
                        scaled[2][2] = 0;
                        scaled[2][1] = (uint16)(product >> 12);
                    }
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        xport_gte_write_data(vertex * 2, scaled[vertex][0] | ((uint32)scaled[vertex][1] << 16));
                        xport_gte_write_data(vertex * 2 + 1, scaled[vertex][2]);
                    }
                }
                else
                {
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            scaled[vertex][axis] = effect_state.vertices[vertex].coord[axis];
                        }
                        xport_gte_write_data(vertex * 2, effect_state.vertices[vertex].PackedXY());
                        xport_gte_write_data(vertex * 2 + 1, effect_state.vertices[vertex].PackedZ());
                    }
                }
                xport_gte_execute(0x280030);
                flags = effect_state.flags;
                uint32 packet_size;
                uint32 tag;
                uint32 *header;
                uint32 link_depth;
                if ((flags & 1) != 0)
                {
                    sint32 depth;
                    if ((effect_state.flags & 0x4000) != 0)
                    {
                        sint32 depth0 = (sint32)xport_gte_read_data(17);
                        sint32 depth1 = (sint32)xport_gte_read_data(18);
                        sint32 depth2 = (sint32)xport_gte_read_data(19);
                        uint32 shift = game_progress.depth_bucket_shift;
                        sint32 maximum = depth1 < depth0 ? depth0 : depth1;
                        depth = (depth2 < maximum ? maximum : depth2) >> (shift & 31);
                    }
                    else
                    {
                        depth = (sint32)xport_gte_read_data(19);
                        depth >>= game_progress.depth_bucket_shift & 31;
                    }
                    if ((effect_state.flags & 0x8000) != 0)
                        depth = (sint32)((uint32)depth - 0x14);
                    if (depth <= 0)
                        break;
                    if (depth >= (sint32)game_progress.ordering_bucket_count)
                        break;
                    const ModelTextureFrame &texture = (flags & 0x804) != 0 ? effect_state.animated_tex : effect_state.Texture();
                    if ((effect_state.flags & 8) != 0)
                    {
                        POLY_FT4 *quad = game_progress.frame_buffers.Packets<POLY_FT4>(packet);
                        header = &quad->tag;
                        quad->p[0].xy.xy = xport_gte_read_data(12);
                        quad->p[1].xy.xy = xport_gte_read_data(13);
                        quad->p[2].xy.xy = xport_gte_read_data(14);
                        flags = effect_state.flags;
                        if ((flags & 0x12000) != 0)
                        {
                            sint32 x = (sint16)effect_state.vertices[3].coord[0];
                            uint16 scaled_x;
                            uint16 scaled_y = 0;
                            uint16 scaled_z = 0;
                            if ((flags & 0x2000) != 0)
                            {
                                scaled_x = (uint16)((x * (sint16)effect_state.vertices[0].coord[1]) >> 12);
                                sint32 z = (sint16)effect_state.vertices[3].coord[2];
                                scaled_z = (uint16)((z * (sint16)effect_state.vertices[2].coord[1]) >> 12);
                            }
                            else
                            {
                                scaled_x = (uint16)((x * (sint16)effect_state.vertices[0].coord[2]) >> 12);
                                sint32 y = (sint16)effect_state.vertices[3].coord[1];
                                scaled_y = (uint16)((y * (sint16)effect_state.vertices[2].coord[2]) >> 12);
                            }
                            scaled[3][0] = scaled_x;
                            scaled[3][1] = scaled_y;
                            scaled[3][2] = scaled_z;
                            xport_gte_write_data(0, scaled_x | ((uint32)scaled_y << 16));
                            xport_gte_write_data(1, scaled_z);
                        }
                        else
                        {
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                scaled[3][axis] = effect_state.vertices[3].coord[axis];
                            }
                            xport_gte_write_data(0, effect_state.vertices[3].PackedXY());
                            xport_gte_write_data(1, effect_state.vertices[3].PackedZ());
                        }
                        xport_gte_execute(0x180001);
                        uint32 u0 = (uint8)texture.uv[0];
                        uint32 u1 = (uint8)texture.uv[1];
                        uint32 min_u = (uint8)texture.uv[2];
                        if (u0 < u1)
                        {
                            if (u0 < min_u)
                                min_u = u0;
                        }
                        else
                        {
                            if (u1 < min_u)
                                min_u = u1;
                            u0 = (uint8)texture.uv[0];
                            u1 = (uint8)texture.uv[1];
                        }
                        uint32 max_u = (uint8)texture.uv[2];
                        uint32 larger_u = u1 < u0 ? u0 : u1;
                        if (max_u < larger_u)
                            max_u = larger_u;
                        uint32 v0 = (uint8)(texture.uv[0] >> 8);
                        uint32 v1 = (uint8)(texture.uv[1] >> 8);
                        uint32 min_v = (uint8)(texture.uv[2] >> 8);
                        uint32 smaller_v = v0 < v1 ? v0 : v1;
                        if (smaller_v < min_v)
                            min_v = smaller_v;
                        v0 = (uint8)(texture.uv[0] >> 8);
                        v1 = (uint8)(texture.uv[1] >> 8);
                        uint32 max_v = (uint8)(texture.uv[2] >> 8);
                        uint32 larger_v = v1 < v0 ? v0 : v1;
                        if (max_v < larger_v)
                            max_v = larger_v;
                        quad->p[0].uv.u = (uint8)(min_u);
                        quad->p[0].uv.v = (uint8)(min_v);
                        quad->p[1].uv.u = (uint8)(max_u);
                        quad->p[1].uv.v = (uint8)(min_v);
                        quad->p[2].uv.u = (uint8)(min_u);
                        quad->p[2].uv.v = (uint8)(max_v);
                        quad->p[3].uv.u = (uint8)(max_u);
                        quad->p[3].uv.v = (uint8)(max_v);
                        quad->p[0].attr = (uint16)(texture.uv[0] >> 16);
                        quad->p[1].attr = (uint16)(texture.uv[1] >> 16);
                        quad->p[3].xy.xy = xport_gte_read_data(14);
                        if ((effect_state.flags & 0x1000) != 0)
                        {
                            uint32 left0 = quad->p[0].uv.u;
                            uint32 right0 = quad->p[1].uv.u;
                            uint32 left1 = quad->p[2].uv.u;
                            left0 ^= right0;
                            uint32 right1 = quad->p[3].uv.u;
                            quad->p[0].uv.u = (uint8)(left0);
                            left0 ^= right0;
                            left1 ^= right1;
                            quad->p[2].uv.u = (uint8)(left1);
                            left1 ^= right1;
                            right0 = quad->p[0].uv.u;
                            right1 = quad->p[2].uv.u;
                            quad->p[1].uv.u = (uint8)(left0);
                            quad->p[3].uv.u = (uint8)(left1);
                            quad->p[0].uv.u = (uint8)(right0 ^ left0);
                            quad->p[2].uv.u = (uint8)(right1 ^ left1);
                        }
                        for (uint32 v = 0; v < 4; ++v)
                        {
                            uv[v] = quad->p[v].uv.u | (quad->p[v].uv.v << 8);
                        }
                        uv[0] |= texture.uv[0] & 0xffff0000;
                        uv[1] |= texture.uv[1] & 0xffff0000;
                        quad->rgbc.rgbc = effect_state.color_command;
                        link_depth = (uint32)depth;
                        packet_size = 0x28;
                        tag = 0x09000000;
                    }
                    else
                    {
                        POLY_FT3 *triangle = game_progress.frame_buffers.Packets<POLY_FT3>(packet);
                        header = &triangle->tag;
                        triangle->p[0].xy.xy = xport_gte_read_data(12);
                        triangle->p[1].xy.xy = xport_gte_read_data(13);
                        triangle->p[2].xy.xy = xport_gte_read_data(14);
                        triangle->p[0].uv_attr = texture.uv[0];
                        triangle->p[1].uv_attr = texture.uv[1];
                        triangle->p[2].uv_attr = texture.uv[2];
                        if ((effect_state.flags & 0x1000) != 0)
                        {
                            uint32 u0 = (uint8)texture.uv[0];
                            uint32 u1 = (uint8)texture.uv[1];
                            uint32 min_u;
                            if (u0 < u1 && u0 < (uint8)texture.uv[2])
                                min_u = (uint8)texture.uv[0];
                            else
                            {
                                if (u0 >= u1 && u1 < (uint8)texture.uv[2])
                                    min_u = (uint8)texture.uv[1];
                                else
                                    min_u = (uint8)texture.uv[2];
                                u0 = (uint8)texture.uv[0];
                                u1 = (uint8)texture.uv[1];
                            }
                            uint32 max_u;
                            if (u1 < u0)
                            {
                                if ((uint8)texture.uv[2] < u0)
                                    max_u = (uint8)texture.uv[0];
                                else
                                    max_u = (uint8)texture.uv[2];
                            }
                            else
                            {
                                if ((uint8)texture.uv[2] < u1)
                                    max_u = (uint8)texture.uv[1];
                                else
                                    max_u = (uint8)texture.uv[2];
                            }
                            uint32 value = (uint8)texture.uv[0] == min_u ? max_u : min_u;
                            triangle->p[0].uv.u = (uint8)(value);
                            value = (uint8)texture.uv[1] == min_u ? max_u : min_u;
                            triangle->p[1].uv.u = (uint8)(value);
                            value = (uint8)texture.uv[2] == min_u ? max_u : min_u;
                            triangle->p[2].uv.u = (uint8)(value);
                        }
                        for (uint32 v = 0; v < 3; ++v)
                        {
                            uv[v] = triangle->p[v].uv_attr;
                        }
                        triangle->rgbc.rgbc = effect_state.color_command;
                        link_depth = (uint32)depth;
                        packet_size = 0x20;
                        tag = 0x07000000;
                    }
                }
                else
                {
                    sint32 depth = (sint32)xport_gte_read_data(19);
                    depth >>= game_progress.depth_bucket_shift & 31;
                    if (depth <= 0)
                        break;
                    if (depth >= (sint32)game_progress.ordering_bucket_count)
                        break;
                    if ((effect_state.flags & 0x20000) != 0)
                    {
                        LINE_F3 *line = game_progress.frame_buffers.Packets<LINE_F3>(packet);
                        header = &line->tag;
                        line->p[0].xy = xport_gte_read_data(12);
                        line->p[1].xy = xport_gte_read_data(13);
                        line->p[2].xy = xport_gte_read_data(14);
                        line->rgbc.rgbc = effect_state.color_command;
                        line->rgbc.code = 0x48;
                        link_depth = (uint32)depth;
                        line->pad = 0x55555555;
                        packet_size = sizeof(LINE_F3);
                        tag = 0x05000000;
                    }
                    else
                    {
                        uint32 color = effect_state.color_command;
                        if ((color & 0x30000000) == 0x30000000)
                        {
                            POLY_G3 *triangle = game_progress.frame_buffers.Packets<POLY_G3>(packet);
                            header = &triangle->tag;
                            triangle->p[0].rgbc.rgbc = color;
                            triangle->p[0].xy.xy = xport_gte_read_data(12);
                            triangle->p[1].xy.xy = xport_gte_read_data(13);
                            triangle->p[2].xy.xy = xport_gte_read_data(14);
                            packet_size = sizeof(POLY_G3);
                            tag = 0x06000000;
                        }
                        else
                        {
                            POLY_F3 *triangle = game_progress.frame_buffers.Packets<POLY_F3>(packet);
                            header = &triangle->tag;
                            triangle->rgbc.rgbc = color;
                            triangle->p[0].xy = xport_gte_read_data(12);
                            triangle->p[1].xy = xport_gte_read_data(13);
                            triangle->p[2].xy = xport_gte_read_data(14);
                            packet_size = sizeof(POLY_F3);
                            tag = 0x04000000;
                        }
                        link_depth = (uint32)depth;
                    }
                }
                if ((flags & 1) || !(flags & 0x20000))
                    hd_effect((uint32)(&effect_state - effects), matrix, scaled, (flags & 1) ? uv : 0, (flags & 9) == 9 ? 4 : 3, effect_state.color_command, link_depth);
                uint32 entry = order_table + (link_depth << 2);
                uint32 previous = game_progress.frame_buffers.Bucket(entry);
                *header = (previous & 0xffffff) | tag;
                game_progress.frame_buffers.Bucket(entry) = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(context).count;
                packet += packet_size;
                game_progress.frame_buffers.Page(context).count = count + 1;
            } while (false);
        }
        flags = effect_state.flags;
        effect_state.flags = flags & 0xfffedfff;
        node = next;
    }
    game_progress.frame_buffers.Page(context).next = packet;
    hd_effect_boundary(false);
}
