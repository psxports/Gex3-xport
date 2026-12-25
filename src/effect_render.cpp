#include "xport.h"
#include "psx.h"
#include "game_functions.h"

typedef char EffectPacketSizeCheck[sizeof(POLY_F3) == 20 && sizeof(LINE_F3) == 24 &&
                                   sizeof(POLY_G3) == 28 && sizeof(POLY_FT3) == 32 && sizeof(POLY_FT4) == 40 ? 1 : -1];

void DrawEffectPool(uint32 owner, uint32 game, uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80042acc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 context = game_progress.frame_buffers.active_packets;
    uint32 effect = r_u32(owner + 0x11c14);
    uint32 camera = r_u32(game + 0x4c);
    uint32 packet = r_u32(context + 4);
    uint32 view = r_u32(camera + 0x78);
    while (effect != 0)
    {
        uint32 limit = r_u32(context + 8);
        if (packet + 0x28 >= limit)
            break;
        uint32 flags = r_u32(effect + 0xc);
        uint32 next = r_u32(effect + 4);
        if ((flags & 0x10) == 0)
        {
            if ((flags & 0x20) != 0)
            {
                UpdateTransformedEffect(effect, owner, frame);
                if ((r_u32(effect + 0xc) & 0x10) != 0)
                {
                    effect = next;
                    continue;
                }
            }
            do
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 storage = r_u32(effect + 0x14);
                    uint32 position = (uint32)r_s16(effect + 0x1c + axis * 2);
                    w_u32(storage + 0x20 + axis * 4, position);
                }
                uint32 first = r_u32(view);
                uint32 second = r_u32(view + 4);
                xport_gte_write_control(0, first);
                xport_gte_write_control(1, second);
                first = r_u32(view + 8);
                second = r_u32(view + 0xc);
                uint32 third = r_u32(view + 0x10);
                xport_gte_write_control(2, first);
                xport_gte_write_control(3, second);
                xport_gte_write_control(4, third);
                for (uint32 column = 0; column < 3; ++column)
                {
                    uint32 storage = r_u32(effect + 0x14) + 0xc + column * 2;
                    first = r_u16(storage);
                    second = r_u16(storage + 6);
                    third = r_u16(storage + 0xc);
                    xport_gte_write_data(9, first);
                    xport_gte_write_data(10, second);
                    xport_gte_write_data(11, third);
                    xport_gte_execute(0x49e012);
                    first = xport_gte_read_data(9);
                    second = xport_gte_read_data(10);
                    third = xport_gte_read_data(11);
                    w_u16(0x1f800000 + column * 2, first);
                    w_u16(0x1f800006 + column * 2, second);
                    w_u16(0x1f80000c + column * 2, third);
                }
                first = r_u32(view + 0x14);
                second = r_u32(view + 0x18);
                xport_gte_write_control(5, first);
                third = r_u32(view + 0x1c);
                xport_gte_write_control(6, second);
                xport_gte_write_control(7, third);
                uint32 storage = r_u32(effect + 0x14) + 0x20;
                second = r_u16(storage + 4);
                first = r_u16(storage);
                xport_gte_write_data(0, first | (second << 16));
                xport_gte_write_data(1, r_u32(storage + 8));
                xport_gte_execute(0x480012);
                w_u32(0x1f800014, xport_gte_read_data(25));
                w_u32(0x1f800018, xport_gte_read_data(26));
                w_u32(0x1f80001c, xport_gte_read_data(27));
                first = r_u32(0x1f800000);
                second = r_u32(0x1f800004);
                xport_gte_write_control(0, first);
                xport_gte_write_control(1, second);
                first = r_u32(0x1f800008);
                second = r_u32(0x1f80000c);
                third = r_u32(0x1f800010);
                xport_gte_write_control(2, first);
                xport_gte_write_control(3, second);
                xport_gte_write_control(4, third);
                first = r_u32(0x1f800014);
                second = r_u32(0x1f800018);
                xport_gte_write_control(5, first);
                third = r_u32(0x1f80001c);
                xport_gte_write_control(6, second);
                xport_gte_write_control(7, third);
                flags = r_u32(effect + 0xc);
                uint16 scaled[3][3];
                if ((flags & 0x12000) != 0)
                {
                    uint32 scale_offset = (flags & 0x2000) != 0 ? 0x26 : 0x28;
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        sint32 coordinate = r_s16(effect + 0x24 + vertex * 8);
                        sint32 scale = r_s16(effect + scale_offset);
                        scaled[vertex][0] = (uint16)((coordinate * scale) >> 12);
                    }
                    if ((flags & 0x2000) != 0)
                    {
                        for (uint32 vertex = 0; vertex < 2; ++vertex)
                        {
                            sint32 coordinate = r_s16(effect + 0x28 + vertex * 8);
                            sint32 scale = r_s16(effect + 0x36);
                            scaled[vertex][2] = (uint16)((coordinate * scale) >> 12);
                        }
                        sint32 coordinate = r_s16(effect + 0x38);
                        sint32 scale = r_s16(effect + 0x36);
                        sint32 product = coordinate * scale;
                        scaled[0][1] = 0;
                        scaled[1][1] = 0;
                        scaled[2][1] = 0;
                        scaled[2][2] = (uint16)(product >> 12);
                    }
                    else
                    {
                        for (uint32 vertex = 0; vertex < 2; ++vertex)
                        {
                            sint32 coordinate = r_s16(effect + 0x26 + vertex * 8);
                            sint32 scale = r_s16(effect + 0x38);
                            scaled[vertex][1] = (uint16)((coordinate * scale) >> 12);
                        }
                        sint32 coordinate = r_s16(effect + 0x36);
                        sint32 scale = r_s16(effect + 0x38);
                        sint32 product = coordinate * scale;
                        scaled[0][2] = 0;
                        scaled[1][2] = 0;
                        scaled[2][2] = 0;
                        scaled[2][1] = (uint16)(product >> 12);
                    }
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        xport_gte_write_data(vertex * 2, scaled[vertex][0] | ((uint32)scaled[vertex][1] << 16));
                        uint32 pad = r_u16(frame + 0x16 + vertex * 8);
                        xport_gte_write_data(vertex * 2 + 1, scaled[vertex][2] | (pad << 16));
                    }
                }
                else
                {
                    for (uint32 vertex = 0; vertex < 3; ++vertex)
                    {
                        xport_gte_write_data(vertex * 2, r_u32(effect + 0x24 + vertex * 8));
                        xport_gte_write_data(vertex * 2 + 1, r_u32(effect + 0x28 + vertex * 8));
                    }
                }
                xport_gte_execute(0x280030);
                flags = r_u32(effect + 0xc);
                uint32 packet_size;
                uint32 tag;
                uint32 *header;
                uint32 link_depth;
                if ((flags & 1) != 0)
                {
                    uint32 texture = effect + 0x60;
                    if ((flags & 0x804) == 0)
                        texture = r_u32(effect + 8);
                    sint32 depth;
                    if ((r_u32(effect + 0xc) & 0x4000) != 0)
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
                    if ((r_u32(effect + 0xc) & 0x8000) != 0)
                        depth = (sint32)((uint32)depth - 0x14);
                    if (depth <= 0)
                        break;
                    if (depth >= (sint32)game_progress.ordering_bucket_count)
                        break;
                    if ((r_u32(effect + 0xc) & 8) != 0)
                    {
                        POLY_FT4 *quad = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
                        header = &quad->tag;
                        quad->p[0].xy.xy = xport_gte_read_data(12);
                        quad->p[1].xy.xy = xport_gte_read_data(13);
                        quad->p[2].xy.xy = xport_gte_read_data(14);
                        flags = r_u32(effect + 0xc);
                        if ((flags & 0x12000) != 0)
                        {
                            sint32 x = r_s16(effect + 0x3c);
                            uint16 scaled_x;
                            uint16 scaled_y = 0;
                            uint16 scaled_z = 0;
                            if ((flags & 0x2000) != 0)
                            {
                                scaled_x = (uint16)((x * r_s16(effect + 0x26)) >> 12);
                                sint32 z = r_s16(effect + 0x40);
                                scaled_z = (uint16)((z * r_s16(effect + 0x36)) >> 12);
                            }
                            else
                            {
                                scaled_x = (uint16)((x * r_s16(effect + 0x28)) >> 12);
                                sint32 y = r_s16(effect + 0x3e);
                                scaled_y = (uint16)((y * r_s16(effect + 0x38)) >> 12);
                            }
                            xport_gte_write_data(0, scaled_x | ((uint32)scaled_y << 16));
                            uint32 pad = r_u16(frame + 0x16);
                            xport_gte_write_data(1, scaled_z | (pad << 16));
                        }
                        else
                        {
                            xport_gte_write_data(0, r_u32(effect + 0x3c));
                            xport_gte_write_data(1, r_u32(effect + 0x40));
                        }
                        xport_gte_execute(0x180001);
                        uint32 u0 = r_u8(texture);
                        uint32 u1 = r_u8(texture + 4);
                        uint32 min_u = r_u8(texture + 8);
                        if (u0 < u1)
                        {
                            if (u0 < min_u)
                                min_u = u0;
                        }
                        else
                        {
                            if (u1 < min_u)
                                min_u = u1;
                            u0 = r_u8(texture);
                            u1 = r_u8(texture + 4);
                        }
                        uint32 max_u = r_u8(texture + 8);
                        uint32 larger_u = u1 < u0 ? u0 : u1;
                        if (max_u < larger_u)
                            max_u = larger_u;
                        uint32 v0 = r_u8(texture + 1);
                        uint32 v1 = r_u8(texture + 5);
                        uint32 min_v = r_u8(texture + 9);
                        uint32 smaller_v = v0 < v1 ? v0 : v1;
                        if (smaller_v < min_v)
                            min_v = smaller_v;
                        v0 = r_u8(texture + 1);
                        v1 = r_u8(texture + 5);
                        uint32 max_v = r_u8(texture + 9);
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
                        quad->p[0].attr = r_u16(texture + 2);
                        quad->p[1].attr = r_u16(texture + 6);
                        quad->p[3].xy.xy = xport_gte_read_data(14);
                        if ((r_u32(effect + 0xc) & 0x1000) != 0)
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
                        quad->rgbc.rgbc = r_u32(effect + 0x18);
                        link_depth = (uint32)depth;
                        packet_size = 0x28;
                        tag = 0x09000000;
                    }
                    else
                    {
                        POLY_FT3 *triangle = (POLY_FT3 *)psx_addr(packet, sizeof(POLY_FT3));
                        header = &triangle->tag;
                        triangle->p[0].xy.xy = xport_gte_read_data(12);
                        triangle->p[1].xy.xy = xport_gte_read_data(13);
                        triangle->p[2].xy.xy = xport_gte_read_data(14);
                        triangle->p[0].uv_attr = r_u32(texture);
                        triangle->p[1].uv_attr = r_u32(texture + 4);
                        triangle->p[2].uv_attr = r_u32(texture + 8);
                        if ((r_u32(effect + 0xc) & 0x1000) != 0)
                        {
                            uint32 u0 = r_u8(texture);
                            uint32 u1 = r_u8(texture + 4);
                            uint32 min_u;
                            if (u0 < u1 && u0 < r_u8(texture + 8))
                                min_u = r_u8(texture);
                            else
                            {
                                if (u0 >= u1 && u1 < r_u8(texture + 8))
                                    min_u = r_u8(texture + 4);
                                else
                                    min_u = r_u8(texture + 8);
                                u0 = r_u8(texture);
                                u1 = r_u8(texture + 4);
                            }
                            uint32 max_u;
                            if (u1 < u0)
                            {
                                if (r_u8(texture + 8) < u0)
                                    max_u = r_u8(texture);
                                else
                                    max_u = r_u8(texture + 8);
                            }
                            else
                            {
                                if (r_u8(texture + 8) < u1)
                                    max_u = r_u8(texture + 4);
                                else
                                    max_u = r_u8(texture + 8);
                            }
                            uint32 value = r_u8(texture) == min_u ? max_u : min_u;
                            triangle->p[0].uv.u = (uint8)(value);
                            value = r_u8(texture + 4) == min_u ? max_u : min_u;
                            triangle->p[1].uv.u = (uint8)(value);
                            value = r_u8(texture + 8) == min_u ? max_u : min_u;
                            triangle->p[2].uv.u = (uint8)(value);
                        }
                        triangle->rgbc.rgbc = r_u32(effect + 0x18);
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
                    if ((r_u32(effect + 0xc) & 0x20000) != 0)
                    {
                        LINE_F3 *line = (LINE_F3 *)psx_addr(packet, sizeof(LINE_F3));
                        header = &line->tag;
                        line->p[0].xy = xport_gte_read_data(12);
                        line->p[1].xy = xport_gte_read_data(13);
                        line->p[2].xy = xport_gte_read_data(14);
                        line->rgbc.rgbc = r_u32(effect + 0x18);
                        line->rgbc.code = 0x48;
                        link_depth = (uint32)depth;
                        line->pad = 0x55555555;
                        packet_size = sizeof(LINE_F3);
                        tag = 0x05000000;
                    }
                    else
                    {
                        uint32 color = r_u32(effect + 0x18);
                        if ((color & 0x30000000) == 0x30000000)
                        {
                            POLY_G3 *triangle = (POLY_G3 *)psx_addr(packet, sizeof(POLY_G3));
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
                            POLY_F3 *triangle = (POLY_F3 *)psx_addr(packet, sizeof(POLY_F3));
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
                uint32 entry = order_table + (link_depth << 2);
                uint32 previous = r_u32(entry);
                *header = (previous & 0xffffff) | tag;
                w_u32(entry, packet & 0xffffff);
                uint32 count = r_u32(context);
                packet += packet_size;
                w_u32(context, count + 1);
            } while (false);
        }
        flags = r_u32(effect + 0xc);
        w_u32(effect + 0xc, flags & 0xfffedfff);
        effect = next;
    }
    w_u32(context + 4, packet);
}
