#include <stdlib.h>
#include "game_functions.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "psx.h"
#include <ctype.h>
#include <string.h>
#include <stdio.h>


uint32 G3Lowercase800894BC(uint32 character)
{
    return (uint32)(sint32)(sint8)tolower((unsigned char)character);
}



uint32 G3FillMemory80086094(uint32 destination, uint32 value, uint32 bytes)
{
    if (destination == 0 || (sint32)bytes <= 0)
        return 0;
    memset(psx_addr(destination, bytes), (int)(value & 0xff), bytes);
    return destination;
}




uint32 G3SdkPrint80085E84(uint32 format)
{
    if (format == 0)
        return 0;
    uint32 bytes = 0;
    while (r_u8(format + bytes) != 0)
        ++bytes;
    {
#ifndef NDEBUG
    fputs((const char *)psx_addr(format, bytes + 1), stdout);
#endif
    }
    return 0;
}

uint32 G3PrintCameraDiagnostic(uint32 rotation, uint32 tilt, uint32 relative_x, uint32 guest_stack)
{
    sint32 camera_y = r_s32(guest_stack + 0x10);
    sint32 camera_z = r_s32(guest_stack + 0x14);
    sint32 camera_height = r_s32(guest_stack + 0x18);
    sint32 player_x = r_s32(guest_stack + 0x1c);
    sint32 player_y = r_s32(guest_stack + 0x20);
    sint32 player_z = r_s32(guest_stack + 0x24);
    sint32 player_height = r_s32(guest_stack + 0x28);
    const char *format = "rotZ %04d tilt %04d  cam %02d,%02d,%02d(%02d)  gex %02d,%02d,%02d(%02d)\n";
    char text[256];
    sint32 count = sprintf(text, format, (sint32)rotation, (sint32)tilt, (sint32)relative_x, camera_y, camera_z, camera_height, player_x, player_y, player_z, player_height);
    {
#ifndef NDEBUG
    fputs(text, stdout);
#endif
    }
    // Original prnt counts converted characters and excludes literal text
    return (uint32)(count - 32);
}

uint32 G3Function8001D770(uint32 model, uint32 vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8001d770, "SLUS_008.06");
    uint32 face = r_u32(model + 0x14);
    uint32 cursor = r_u32(packets + 4);
    uint32 count = (uint32)r_s16(model + 4);
    uint32 end = face + count * 12;
    uint32 source = r_u32(model + 8);
    if (face >= end)
        return cursor;
    uint32 saved_half_red = (red & 0xff) >> 1;
    uint32 saved_half_green = (green & 0xff) >> 1;
    uint32 saved_half_blue = (blue & 0xff) >> 1;
    do
    {
        if (r_u32(packets + 8) - 0x60 < cursor)
            return cursor;
        uint32 vertex0 = vertices + (r_u16(face) << 3);
        uint32 vertex1 = vertices + (r_u16(face + 2) << 3);
        uint32 vertex2 = vertices + (r_u16(face + 4) << 3);
        uint32 depth1 = r_u32(vertex1 + 4);
        uint32 depth0 = r_u32(vertex0 + 4);
        uint32 depth2 = r_u32(vertex2 + 4);
        uint32 sum = depth0 + depth1 + depth2;
        sint32 average = (sint32)sum / 3;
        uint32 flags = r_u8(face + 7);
        uint32 game = game_progress.game_root_address;
        uint32 shift = game_progress.depth_bucket_shift;
        uint32 bucket = (uint32)(average >> (shift & 31));
        // Capture the semantic texture field under the proposed separate-storage contract
        uint32 texture = r_u32(face + 8);
        if ((flags & 2) != 0)
            bucket += (uint32)r_s8(texture + 0xb) * 2;
        uint32 limit = game_progress.ordering_bucket_count;
        if ((sint32)bucket < (sint32)limit && (sint32)bucket >= 0)
        {
            uint32 screen0 = r_u32(vertex0);
            uint32 screen1 = r_u32(vertex1);
            uint32 screen2 = r_u32(vertex2);
            xport_gte_write_data(12, screen0);
            xport_gte_write_data(14, screen2);
            xport_gte_write_data(13, screen1);
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            game = game_progress.game_root_address;
            bool reversed = game_progress.reverse_winding != 0;
            sint32 area = (sint32)area_word;
            if ((!reversed && area < 0) || (reversed && area > 0))
            {
                flags = r_u8(face + 7);
                uint32 bytes;
                uint32 tag;
                if ((flags & 1) == 0)
                {
                    bool textured = (flags & 2) != 0;
                    w_u8(cursor + 3, textured ? 7 : 4);
                    w_u8(cursor + 7, textured ? 0x24 : 0x20);
                    w_u32(cursor + 8, xport_gte_read_data(12));
                    w_u32(cursor + (textured ? 0x10 : 0xc), xport_gte_read_data(13));
                    w_u32(cursor + (textured ? 0x18 : 0x10), xport_gte_read_data(14));
                    if ((r_u8(face + 7) & 8) != 0)
                        w_u32(cursor + 4, r_u32(textured ? texture + 0xc : face + 8));
                    else
                    {
                        uint32 normal_index = r_u8(face + 6);
                        uint32 normal = 0x80098838 + (normal_index << 3);
                        xport_gte_write_data(0, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index]) : r_u32(normal));
                        xport_gte_write_data(1, normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index] + 4) : r_u32(normal + 4));
                        xport_gte_write_data(6, r_u32(textured ? texture + 0xc : face + 8));
                        game = game_progress.game_root_address;
                        xport_gte_write_data(8, game_progress.projection_light_parameter);
                        xport_gte_execute(0xe80413);
                        w_u32(cursor + 4, xport_gte_read_data(22));
                    }
                    uint32 scaled_red = r_u8(cursor + 4) * red;
                    uint32 scaled_green = r_u8(cursor + 5) * green;
                    uint32 scaled_blue = r_u8(cursor + 6) * blue;
                    w_u8(cursor + 4, scaled_red >> 8);
                    w_u8(cursor + 5, scaled_green >> 8);
                    w_u8(cursor + 6, scaled_blue >> 8);
                    if (textured)
                    {
                        w_u32(cursor + 0xc, r_u32(texture));
                        w_u32(cursor + 0x14, r_u32(texture + 4));
                        uint32 uv2 = r_u32(texture + 8);
                        uint32 command = r_u8(cursor + 7) | 2;
                        uint32 page = (r_u16(cursor + 0x16) & 0xff9f) | 0x20;
                        w_u16(cursor + 0x16, page);
                        w_u8(cursor + 7, command);
                        w_u32(cursor + 0x1c, uv2);
                        w_u8(cursor + 7, r_u8(cursor + 7) & 0xfe);
                        bytes = 0x20;
                        tag = 0x07000000;
                    }
                    else
                    {
                        bytes = 0x14;
                        tag = 0x04000000;
                    }
                }
                else
                {
                    bool textured = (flags & 2) != 0;
                    w_u8(cursor + 3, textured ? 9 : 6);
                    w_u8(cursor + 7, textured ? 0x34 : 0x30);
                    if (!textured)
                        w_u32(cursor + 4, 0xe1000228);
                    w_u32(cursor + (textured ? 8 : 0xc), xport_gte_read_data(12));
                    w_u32(cursor + 0x14, xport_gte_read_data(13));
                    w_u32(cursor + (textured ? 0x20 : 0x1c), xport_gte_read_data(14));
                    uint32 normal_index0 = r_u16(source + (r_u16(face) << 3) + 6);
                    uint32 normal_index1 = r_u16(source + (r_u16(face + 2) << 3) + 6);
                    uint32 normal_index2 = r_u16(source + (r_u16(face + 4) << 3) + 6);
                    uint32 normal0 = 0x80098838 + (normal_index0 << 3);
                    uint32 normal1 = 0x80098838 + (normal_index1 << 3);
                    uint32 normal2 = 0x80098838 + (normal_index2 << 3);
                    xport_gte_write_data(0, normal_index0 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index0]) : r_u32(normal0));
                    xport_gte_write_data(1, normal_index0 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index0] + 4) : r_u32(normal0 + 4));
                    xport_gte_write_data(2, normal_index1 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index1]) : r_u32(normal1));
                    xport_gte_write_data(3, normal_index1 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index1] + 4) : r_u32(normal1 + 4));
                    xport_gte_write_data(4, normal_index2 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index2]) : r_u32(normal2));
                    xport_gte_write_data(5, normal_index2 < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index2] + 4) : r_u32(normal2 + 4));
                    xport_gte_write_data(6, r_u32(textured ? texture + 0xc : face + 8));
                    xport_gte_execute(0x118043f);
                    w_u32(cursor + (textured ? 4 : 8), xport_gte_read_data(20));
                    w_u32(cursor + 0x10, xport_gte_read_data(21));
                    w_u32(cursor + (textured ? 0x1c : 0x18), xport_gte_read_data(22));
                    if (textured)
                    {
                        uint32 saved_red0 = r_u8(cursor + 4) * red;
                        uint32 green0 = r_u8(cursor + 5) * green;
                        uint32 blue0 = r_u8(cursor + 6) * blue;
                        uint32 red1 = r_u8(cursor + 0x10) * red;
                        uint32 green1 = r_u8(cursor + 0x11) * green;
                        uint32 saved_blue1 = r_u8(cursor + 0x12) * blue;
                        uint32 red2 = r_u8(cursor + 0x1c) * red;
                        uint32 command = r_u8(cursor + 7) | 2;
                        uint32 green2_byte = r_u8(cursor + 0x1d);
                        w_u32(cursor + 0xc, r_u32(texture));
                        w_u32(cursor + 0x18, r_u32(texture + 4));
                        uint32 uv2 = r_u32(texture + 8);
                        uint32 page = r_u16(cursor + 0x1a);
                        w_u8(cursor + 7, command & 0xfe);
                        uint32 green2 = green2_byte * green;
                        w_u32(cursor + 0x24, uv2);
                        w_u16(cursor + 0x1a, (page & 0xff9f) | 0x20);
                        w_u8(cursor + 4, saved_red0 >> 8);
                        w_u8(cursor + 5, green0 >> 8);
                        uint32 blue2 = r_u8(cursor + 0x1e) * blue;
                        w_u8(cursor + 6, blue0 >> 8);
                        w_u8(cursor + 0x10, red1 >> 8);
                        w_u8(cursor + 0x11, green1 >> 8);
                        w_u8(cursor + 0x12, saved_blue1 >> 8);
                        w_u8(cursor + 0x1c, red2 >> 8);
                        w_u8(cursor + 0x1d, green2 >> 8);
                        w_u8(cursor + 0x1e, blue2 >> 8);
                        bytes = 0x28;
                        tag = 0x09000000;
                    }
                    else
                    {
                        uint32 red0 = r_u8(cursor + 8) * red;
                        uint32 green0 = r_u8(cursor + 9) * green;
                        uint32 blue0 = r_u8(cursor + 0xa) * blue;
                        uint32 red1 = r_u8(cursor + 0x10) * red;
                        uint32 green1 = r_u8(cursor + 0x11) * green;
                        uint32 blue1 = r_u8(cursor + 0x12) * blue;
                        uint32 red2 = r_u8(cursor + 0x18) * red;
                        uint32 green2_byte = r_u8(cursor + 0x19);
                        uint32 command = r_u8(cursor + 0xb) | 2;
                        w_u8(cursor + 0xb, command);
                        w_u8(cursor + 8, red0 >> 8);
                        w_u8(cursor + 9, green0 >> 8);
                        uint32 blue2_byte = r_u8(cursor + 0x1a);
                        uint32 green2 = green2_byte * green;
                        w_u8(cursor + 0xa, blue0 >> 8);
                        uint32 blue2 = blue2_byte * blue;
                        w_u8(cursor + 0x10, red1 >> 8);
                        w_u8(cursor + 0x11, green1 >> 8);
                        w_u8(cursor + 0x12, blue1 >> 8);
                        w_u8(cursor + 0x18, red2 >> 8);
                        w_u8(cursor + 0x19, green2 >> 8);
                        w_u8(cursor + 0x1a, blue2 >> 8);
                        bytes = 0x20;
                        tag = 0x07000000;
                    }
                }
                uint32 order = order_table + (bucket << 2);
                uint32 next = r_u32(order);
                w_u32(cursor, (next & 0xffffff) | tag);
                w_u32(order, cursor & 0xffffff);
                uint32 packet_count = r_u32(packets);
                cursor += bytes;
                w_u32(packets, packet_count + 1);
                if ((r_u8(face + 7) & 2) == 0)
                {
                    w_u32(cursor + 4, 0xe1000248);
                    w_u32(cursor + 0xc, xport_gte_read_data(12));
                    w_u32(cursor + 0x10, xport_gte_read_data(13));
                    w_u32(cursor + 0x14, xport_gte_read_data(14));
                    uint32 half_red = saved_half_red;
                    w_u8(cursor + 8, half_red);
                    uint32 half_green = saved_half_green;
                    w_u8(cursor + 9, half_green);
                    uint32 half_blue = saved_half_blue;
                    w_u8(cursor + 0xb, 0x22);
                    w_u8(cursor + 0xa, half_blue);
                    next = r_u32(order);
                    w_u32(cursor, (next & 0xffffff) | 0x05000000);
                    w_u32(order, cursor & 0xffffff);
                    packet_count = r_u32(packets);
                    cursor += 0x18;
                }
                else
                {
                    w_u8(cursor + 3, 7);
                    w_u8(cursor + 7, 0x24);
                    w_u32(cursor + 8, xport_gte_read_data(12));
                    w_u32(cursor + 0x10, xport_gte_read_data(13));
                    w_u32(cursor + 0x18, xport_gte_read_data(14));
                    w_u16(cursor + 0x1e, r_u8(texture + 0xa));
                    w_u32(cursor + 0xc, r_u32(texture));
                    w_u32(cursor + 0x14, r_u32(texture + 4));
                    w_u32(cursor + 0x1c, r_u32(texture + 8));
                    game = game_progress.game_root_address;
                    uint32 page = r_u16(cursor + 0x16);
                    uint32 player = r_u32(game + 0x48);
                    uint32 lighting = r_u32(player + 0xf4);
                    uint32 palette = r_u16(lighting + 0x16);
                    uint32 half_red = saved_half_red;
                    uint32 command = r_u8(cursor + 7);
                    w_u8(cursor + 4, half_red);
                    uint32 half_green = saved_half_green;
                    w_u8(cursor + 5, half_green);
                    uint32 half_blue = saved_half_blue;
                    w_u16(cursor + 0x16, (page & 0xff9f) | 0x40);
                    w_u8(cursor + 7, (command | 2) & 0xfe);
                    w_u16(cursor + 0xe, palette);
                    w_u8(cursor + 6, half_blue);
                    next = r_u32(order);
                    w_u32(cursor, (next & 0xffffff) | 0x07000000);
                    w_u32(order, cursor & 0xffffff);
                    packet_count = r_u32(packets);
                    cursor += 0x20;
                }
                w_u32(packets, packet_count + 1);
            }
        }
        face += 12;
    } while (face < end);
    return cursor;
}

uint32 G3AirpodEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_62");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 22)
        return 0;
    switch (index)
    {
    case 0:
        G3AirpodInitialize(object, frame);
        return 1;
    case 1:
        G3AirpodUpdate(object, frame);
        return 1;
    case 2:
        G3AirpodCollide(object);
        return 1;
    case 3:
    case 6:
    case 10:
    case 19:
    case 21:
        G3Function8003A114((uint8 *)psx_addr(object + 0x104, 4), 0);
        return 1;
    default:
        return 0;
    }
}

void G3AirpodConfigure(uint32 object, uint32 commands, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000088, "G3L_62");
    uint32 frame = guest_stack - 0x30;
    uint32 state = object + 0x104;
    w_u32(guest_stack + 4, commands);
    if (commands == 0)
        return;
    while (G3Function80085DFC(frame + 0x34, frame + 0x10, frame + 0x14, frame + 0x18) != 0)
    {
        uint32 kind = r_u16(frame + 0x10);
        uint32 index = (uint32)((sint32)((kind - 10) << 16) >> 16);
        if (index >= 45)
            continue;
        switch (index)
        {
        case 43:
        {
            sint32 bytes = r_s16(frame + 0x18);
            uint32 points = r_u32(frame + 0x14);
            w_u32(state + 0x14, points);
            w_u16(state + 0x1c, (uint32)(bytes / 6));
            break;
        }
        case 0:
        case 4:
        {
            uint32 data = r_u32(frame + 0x14);
            uint32 value = (uint32)r_s16(data) << 12;
            sint64 product = (sint64)(sint32)value * 0x51eb851f;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 quotient = (uint32)((sint32)high >> 5) - (uint32)((sint32)value >> 31);
            if (index == 0)
                w_u16(state + 0x1e, quotient);
            else
                w_u32(state + 0x10, quotient);
            break;
        }
        case 1:
        case 2:
        case 3:
        case 44:
        {
            uint32 data = r_u32(frame + 0x14);
            uint32 offset = index == 1 ? 0x20 : index == 2 ? 0x22 : index == 3 ? 0x24 : 0x2a;
            w_u16(state + offset, r_u16(data));
            break;
        }
        case 5:
        {
            uint32 data = r_u32(frame + 0x14);
            uint32 value = (uint32)r_s16(data) << 8;
            sint64 product = (sint64)(sint32)value * (sint32)0x88888889;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + value;
            uint32 quotient = (uint32)((sint32)sum >> 5) - (uint32)((sint32)value >> 31);
            w_u16(state + 0x28, quotient);
            break;
        }
        default:
            continue;
        }
    }
}

void G3AirpodInitialize(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000023c, "G3L_62");
    uint32 frame = guest_stack - 0x20;
    uint32 state = object + 0x104;
    w_u16(state + 0x1e, 0x400);
    w_u16(state + 0x22, 5);
    w_u16(state + 0x24, 30);
    w_u32(state + 0x10, 0x800);
    w_u16(state + 0x28, 0xaa);
    w_u16(state + 0x1c, 0);
    w_u16(state + 0x20, 0);
    w_u16(state + 0x26, 0);
    w_u16(state + 0x2a, 10);
    uint32 resource = r_u32(object + 0x1c);
    uint32 commands = r_u32(resource + 0x1c);
    G3AirpodConfigure(object, commands, frame);
    commands = r_u32(object + 0x28);
    G3AirpodConfigure(object, commands, frame);
    w_u16(state + 0x2c, 0);
    w_u32(object + 0x104, 0);
    w_u16(state + 4, 0x90f);
    w_u16(state + 0xa, 100);
    w_u16(state + 8, 0);
    w_u16(state + 6, 0x157c);
    w_u16(state + 0xc, 0);
}

void G3AirpodUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002ec, "G3L_62");
    uint32 frame = guest_stack - 0x40;
    uint32 state = object + 0x104;
    if (r_s16(state + 0x2c) != 0)
    {
        uint32 ratio = r_u32(state + 0x18);
        uint32 sound = (uint32)((sint32)(ratio * 400) >> 12) - 200;
        w_u16(state + 8, sound);
        G3Function80039F5C(0, (uint8 *)psx_addr(state, 14), (sint32)ratio < 0x1000 ? 1 : 0, frame);
        w_u16(state + 0x2c, 0);
    }
    else
        G3Function80039F5C(0, (uint8 *)psx_addr(state, 14), 0, frame);
    uint32 phase = r_u16(state + 0x26);
    uint32 increment = r_u16(state + 0x28);
    uint32 sum = phase + increment;
    sint32 emissions = (sint32)(sum << 16) >> 24;
    sint32 points_count = r_s16(state + 0x1c);
    w_u16(state + 0x26, sum & 0xff);
    if (points_count == 0 || emissions <= 0)
        return;
    const uint16 velocity[3] = {0, 0, r_u16(state + 0x20)};
    const uint16 acceleration[3] = {0, 0, r_u16(state + 0x22)};
    do
    {
        --emissions;
        uint16 particle_position[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 count = r_s16(state + 0x1c);
            sint32 choice = count == 0 ? random : random % count;
            uint32 points = r_u32(state + 0x14);
            particle_position[axis] = r_u16(points + (uint32)choice * 6 + axis * 2);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            particle_position[axis] = (uint16)(particle_position[axis] + r_u16(object + 0x58 + axis * 2));
        }
        uint32 factor = (uint32)r_s16(state + 0x1e);
        uint32 lifetime = (uint32)r_s16(state + 0x24);
        uint32 scale = r_u32(state + 0x10);
        SpawnAirpodParticle(particle_position, velocity, acceleration, factor, lifetime, scale, frame);
    } while (emissions != 0);
}

void G3AirpodCollide(uint32 object)
{
    FUNCTION_MARKER(0x000004d0, "G3L_62");
    uint32 state = object + 0x104;
    uint32 player = player_lifecycle.object_address;
    uint32 contact = r_u32(object + 0xb0);
    uint32 resource = r_u32(player + 0x1c);
    sint32 type = r_s16(contact + 4);
    uint32 player_data = r_u32(resource + 0x1c);
    if (type != 1)
        return;
    uint32 air = r_u16(player_data + 0x252);
    uint32 gain = r_u16(state + 0x2a);
    air += gain;
    w_u16(player_data + 0x252, air);
    sint32 maximum = r_s16(player_data + 0xb0);
    uint32 maximum_bits = r_u16(player_data + 0xb0);
    if (maximum < ((sint32)(air << 16) >> 16))
        w_u16(player_data + 0x252, maximum_bits);
    uint32 current = (uint32)r_s16(player_data + 0x252);
    sint32 denominator = r_s16(player_data + 0xb0);
    uint32 numerator = current << 12;
    uint32 ratio = denominator == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / denominator);
    w_u16(state + 0x2c, (uint32)type);
    w_u32(state + 0x18, ratio);
}

uint32 G3AlfredEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_57");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3AlfredInitialize(object, frame);
        return 1;
    case 2:
        G3AlfredUpdate(object, frame);
        return 1;
    case 3:
        G3AlfredCollide(object, frame);
        return 1;
    case 8:
    case 9:
    case 2020:
        w_u16(object + 0x11c, 1);
        w_u16(object + 0x120, 0);
        return 1;
    default:
        return 0;
    }
}

void G3AlfredConfigure(uint32 object, uint32 commands, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000000b0, "G3L_57");
    uint32 frame = guest_stack - 0x28;
    uint32 state = object + 0x104;
    w_u32(guest_stack + 4, commands);
    if (commands == 0)
        return;
    while (G3Function80085DFC(frame + 0x2c, frame + 0x10, frame + 0x14, frame + 0x18) != 0)
    {
        sint32 kind = r_s16(frame + 0x10);
        if (kind == 0x31)
        {
            uint32 data = r_u32(frame + 0x14);
            uint32 angle = (uint32)r_s16(data) << 12;
            sint64 product = (sint64)(sint32)angle * (sint32)0x91a2b3c5;
            uint32 high = (uint32)((uint64)product >> 32);
            uint32 sum = high + angle;
            uint32 quotient = (uint32)((sint32)sum >> 11) - (uint32)((sint32)angle >> 31);
            w_u16(state + 0x16, quotient);
        }
        else if (kind == 0xa9)
        {
            uint32 data = r_u32(frame + 0x14);
            w_u16(state + 0x14, r_u16(data));
        }
        else if (kind == 0x25)
        {
            uint32 data = r_u32(frame + 0x14);
            w_u32(state, r_u32(data));
        }
    }
}

void G3AlfredInitialize(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000018c, "G3L_57");
    uint32 frame = guest_stack - 0x20;
    uint32 state = object + 0x104;
    w_u16(state + 0x14, 0);
    w_u16(state + 0x16, 0x5b);
    uint32 resource = r_u32(object + 0x1c);
    w_u32(object + 0x104, 0);
    uint32 commands = r_u32(resource + 0x1c);
    G3AlfredConfigure(object, commands, frame);
    commands = r_u32(object + 0x28);
    G3AlfredConfigure(object, commands, frame);
    w_u32(object + 0x150, 0);
    w_u16(object + 0x6e, 0);
    w_u16(object + 0x5e, 0);
    w_u16(state + 0xa, 14);
    w_u16(state + 8, 0);
    w_u16(state + 6, 0);
    w_u16(state + 4, 0);
    w_u16(state + 0x12, 0xffff);
    w_u16(state + 0x18, 0);
    resource = r_u32(object + 0x1c);
    uint32 models = r_u32(resource + 0xc);
    uint32 model = r_u32(models);
    G3Function80039834(model);
    uint32 flags = r_u32(object + 0x10);
    w_u16(object + 0x9e, 0);
    w_u32(object + 0x10, flags | 0x80);
}

void G3AlfredFacePlayer(uint32 object, uint32 distance_squared, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000023c, "G3L_57");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x30;
    uint32 coordinate = r_u16(object + 0x58);
    uint32 target = r_u16(player + 0x58);
    uint32 delta_x = target - coordinate;
    sint32 x = (sint16)delta_x;
    uint32 square_x = (uint32)(x * x);
    w_u16(frame + 0x10, delta_x);
    target = r_u16(player + 0x5a);
    coordinate = r_u16(object + 0x5a);
    uint32 delta_y = target - coordinate;
    sint32 y = (sint16)delta_y;
    uint32 square_y = (uint32)(y * y);
    w_u16(frame + 0x12, delta_y);
    target = r_u16(player + 0x5c);
    coordinate = r_u16(object + 0x5c);
    uint32 delta_z = target - coordinate;
    sint32 z = (sint16)delta_z;
    uint32 square_z = (uint32)(z * z);
    uint32 state = object + 0x104;
    w_u16(frame + 0x14, delta_z);
    uint32 squared = square_x + square_y + square_z;
    uint32 angle = G3AngleFromXY((uint32)y, (uint32)x);
    uint32 rotated = (angle + 0x400) << 16;
    uint32 step = (uint32)r_s16(state + 0x16);
    G3Function80038AA8(object + 0x64, (uint32)((sint32)rotated >> 16), step);
    if (distance_squared != 0)
        w_u32(distance_squared, squared);
}

uint32 G3AlfredSpeechFrame(uint32 object)
{
    FUNCTION_MARKER(0x0000031c, "G3L_57");
    uint32 mode = voice_stream.phase;
    uint32 count = voice_stream.buffer[4];
    uint32 state = object + 0x104;
    if (mode != 3 || voice_stream.mode != 2 || count == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    w_u32(object + 0xa4, object + 0x108);
    uint32 now = game_progress.elapsed_fields;
    uint32 start = voice_stream.started_field;
    uint32 index = ((now - start) >> 1) + 1;
    if ((sint32)index < 0)
        index = 0;
    if ((sint32)index >= (sint32)count)
        index = count - 1;
    uint32 glyph = voice_stream.buffer[5 + index];
    w_u16(state + 4, glyph << 2);
    return 1;
}

void G3AlfredUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003b4, "G3L_57");
    uint32 frame = guest_stack - 0x28;
    uint32 mode = r_u32(object + 0x150);
    uint32 state = object + 0x104;
    if (mode == 0)
    {
        G3AlfredFacePlayer(object, frame + 0x10, frame);
        G3Function80029F0C(object, 0xffffffff, frame);
        if (r_s16(state + 0x18) == 0)
            return;
        if (voice_stream.CanPlay() != 0)
        {
            w_u32(object + 0x150, 1);
            w_u16(object + 0x6e, 0);
            w_u16(object + 0x5e, 0);
            uint32 key = (uint32)r_s16(state + 0x14);
            voice_stream.Request(key, 2, frame);
            w_u16(state + 0x1a, 0);
            return;
        }
        if (r_s16(state + 0x1c) == 0)
        {
            uint32 script = r_u32(object + 0x104);
            if (script != 0)
                script_suspension.RunObjectScript(object, script + 4, frame);
        }
        uint32 timer = r_u16(state + 0x1c) + 1;
        w_u16(state + 0x1c, timer);
        if ((sint16)timer >= 31)
            w_u16(state + 0x18, 0);
    }
    else if (mode == 1)
    {
        G3AlfredFacePlayer(object, 0, frame);
        G3Function80029F0C(object, 0xffffffff, frame);
        uint32 speaking = G3AlfredSpeechFrame(object);
        sint32 previous = r_s16(state + 0x1a);
        if (previous != 0)
        {
            if (speaking == 0)
            {
                w_u32(object + 0x150, 0);
                w_u16(state + 4, 0);
                w_u16(state + 0x18, 0);
            }
        }
        else if (speaking != 0)
        {
            uint32 script = r_u32(object + 0x104);
            if (script != 0)
                script_suspension.RunObjectScript(object, script + 4, frame);
        }
        w_u16(state + 0x1a, speaking);
    }
}

void G3AlfredCollide(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000524, "G3L_57");
    uint32 frame = guest_stack - 0x28;
    uint32 state = object + 0x104;
    uint32 contact = r_u32(object + 0xb0);
    uint32 other = r_u32(contact + 0x14);
    G3Function8003C548(contact, frame + 0x10, frame + 0x11);
    if (r_s16(state + 0x18) != 0)
        return;
    if (other != player_lifecycle.object_address)
        return;
    uint32 second_type = r_u8(frame + 0x11);
    if (second_type - 6 >= 4)
        return;
    uint32 first_type = r_u8(frame + 0x10);
    if (first_type == 9 || first_type - 3 < 3)
    {
        w_u16(state + 0x18, 1);
        w_u16(state + 0x1c, 0);
    }
}

uint32 G3AllwhackEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_55");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 8) return 0;
    switch (index)
    {
    case 4: G3AllwhackCommit(payload); return 1;
    case 0: G3AllwhackInitialize(object, game); return 1;
    case 1: G3AllwhackUpdate(object, frame); return 1;
    case 7: G3AllwhackHit(object, payload, frame); return 1;
    case 2: G3AllwhackCollide(object, frame); return 1;
    default: return 0;
    }
}

void G3AllwhackSetState(uint32 object, uint32 mode, uint32 at_end)
{
    FUNCTION_MARKER(0x000000a4, "G3L_55");
    uint32 state = object + 0x104;
    w_u32(object + 0x150, (sint32)mode < 2 ? mode : 0);
    uint32 actual_mode = r_u32(object + 0x150);
    uint32 animation = 0xffffffff;
    if (actual_mode == 0)
    {
        animation = r_u16(state + 4);
        w_u16(object + 0x6e, animation);
    }
    else if (actual_mode == 1)
    {
        animation = r_u16(state + 6);
        w_u16(object + 0x6e, animation);
        sint32 kind = r_s16(state);
        if (kind == 0 || kind == 4)
        {
            w_u32(object + 0x148, 0);
            w_u32(object + 0x14c, 0xffffffff);
        }
        else if (kind == 6) w_u32(object + 0x148, 0);
    }
    uint32 enabled = (~(uint32)(sint32)(sint16)animation) >> 31;
    w_u32(state + 8, enabled);
    uint32 descriptor = r_u32(object + 0x1c);
    if (r_s16(descriptor + 0xa) > 0)
    {
        uint32 frame = 0;
        if (enabled != 0 && at_end != 0)
        {
            uint32 index = r_u16(object + 0x6e);
            uint32 table = r_u32(descriptor + 0x10);
            uint32 sequence = r_u32(table + index * 4);
            frame = r_u16(sequence + 2) - 1;
        }
        w_u16(object + 0x5e, frame);
    }
}

void G3AllwhackInitialize(uint32 object, uint32 game)
{
    FUNCTION_MARKER(0x0000019c, "G3L_55");
    uint32 settings = r_u32(object + 0x28);
    uint32 state = object + 0x104;
    if (settings == 0) settings = r_u32(r_u32(object + 0x1c) + 0x1c);
    uint32 placement = r_u32(object + 0x20);
    if (placement != 0)
    {
        uint32 flags = level_resources.Placement(placement).flags;
        if ((flags & 0x800) != 0)
        {
            level_resources.Placement(placement).flags = flags & 0xfffff7ff;
            if (settings != 0) w_u16(settings + 2, 1);
        }
    }
    w_u16(state, settings != 0 ? r_u16(settings) : 0);
    w_u16(state + 2, settings != 0 ? r_u16(settings + 2) : 1);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 minimum = settings != 0 ? r_u16(settings + 4 + axis * 2) : r_u16(object + 0x58 + axis * 2) - 1500;
        w_u16(state + 0xc + axis * 2, minimum);
        uint32 maximum = settings != 0 ? r_u16(settings + 0xa + axis * 2) : r_u16(object + 0x58 + axis * 2) + 1500;
        w_u16(state + 0x12 + axis * 2, maximum);
    }
    sint32 kind = r_s16(state);
    w_u16(state + 4, 0xffff);
    w_u16(state + 6, 0);
    w_u32(state + 0x18, 0);
    w_u32(state + 0x1c, 0);
    w_u32(state + 0x20, 0);
    if (kind == 0 || kind == 2 || kind == 4)
    {
        uint32 count = collectibles.Remaining(object) + 1;
        sint32 adjusted = (sint32)(count + (count >> 31));
        w_u16(state + 2, (uint32)(adjusted >> 1));
    }
    else if (kind == 3 || kind == 5) w_u16(state + 2, collectibles.Remaining(object));
    else if (kind == 7) w_u16(state + 2, (uint16)game_progress.level_category_counts[1]);
    if (settings != 0) w_u16(settings + 2, r_u16(state + 2));
    uint32 unsigned_kind = (uint32)r_s16(state);
    if (unsigned_kind < 9)
    {
        switch (unsigned_kind)
        {
        case 0:
        case 4:
        case 6:
        {
            w_u32(object + 0x148, 0xffffffff);
            uint32 flags = r_u32(object + 0x14);
            w_u32(object + 0x14c, 0);
            w_u32(object + 0x14, flags | 0x20000000);
            break;
        }
        case 1:
        {
            uint32 flags = r_u32(object + 0x10);
            w_u16(object + 0x68, 0x1900);
            w_u16(object + 0x6c, 0x1900);
            w_u32(object + 0x10, flags | 0x400);
            break;
        }
        case 7:
        {
            w_u16(state + 6, 0xffff);
            uint32 descriptor = r_u32(object + 0x1c);
            w_u32(descriptor + 0x30, r_u32(descriptor + 0x30) | 0x8000);
            break;
        }
        case 8: w_u16(state + 4, 0); w_u16(state + 6, 1); break;
        default: break;
        }
    }
    uint32 mode = 0;
    if (r_s16(state + 2) <= 0 && r_s16(state) != 7) mode = 1;
    G3AllwhackSetState(object, mode, mode);
}

uint32 G3AllwhackDistanceXY(uint32 object, uint32 position)
{
    FUNCTION_MARKER(0x00001008, "G3L_55");
    uint32 coordinate = (uint32)r_s16(position);
    uint32 origin = (uint32)r_s16(object + 0x58);
    uint32 x = coordinate - origin;
    coordinate = (uint32)r_s16(position + 2);
    origin = (uint32)r_s16(object + 0x5a);
    uint32 y = coordinate - origin;
    return x * x + y * y;
}

void G3AllwhackCommit(uint32 placement)
{
    FUNCTION_MARKER(0x00001040, "G3L_55");
    uint32 flags = level_resources.Placement(placement).flags;
    if ((flags & 0x400) != 0) level_resources.Placement(placement).flags = (flags & 0xfffffbff) | 0x800;
}

void G3AllwhackBurst8(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000910, "G3L_55");
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 x = (sint32)(x_trig * (uint32)(72)) / 4096;
    uint32 y_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 y = (sint32)(y_trig * (uint32)(72)) / 4096;
    uint32 px = r_u16(object + 0x58);
    uint32 pz = r_u16(object + 0x5c);
    w_u16(object + 0x58, px + (uint32)x);
    uint32 py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz + 525);
    w_u16(object + 0x5a, py + (uint32)y);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffff8);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    w_u16(object + 0x58, r_u16(object + 0x58) - (uint32)x * 2);
    w_u16(object + 0x5a, r_u16(object + 0x5a) - (uint32)y * 2);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffff8);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    px = r_u16(object + 0x58);
    pz = r_u16(object + 0x5c);
    w_u16(object + 0x58, px + (uint32)x);
    py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz - 525);
    w_u16(object + 0x5a, py + (uint32)y);
}

void G3AllwhackBurst2(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000bfc, "G3L_55");
    uint32 frame = guest_stack - 0x48;
    uint32 x_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 x = (sint32)(x_trig * (uint32)(272)) / 4096;
    uint32 y_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 y = (sint32)(y_trig * (uint32)(272)) / 4096;
    uint32 velocity_x = (uint32)(sint32)(sint16)(y / 14);
    uint32 velocity_y = (uint32)(sint32)(sint16)(-x / 14);
    uint32 px = r_u16(object + 0x58);
    uint32 pz = r_u16(object + 0x5c);
    w_u16(object + 0x58, px + (uint32)x);
    uint32 py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz + 136);
    w_u16(object + 0x5a, py + (uint32)y);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffffb);
    w_u32(frame + 0x1c, 100);
    w_u32(frame + 0x20, 100);
    w_u32(frame + 0x24, 100);
    collectibles.Spawn(object, velocity_x, velocity_y, 42, frame);
    w_u16(object + 0x58, r_u16(object + 0x58) - (uint32)x * 2);
    w_u16(object + 0x5a, r_u16(object + 0x5a) - (uint32)y * 2);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffffb);
    w_u32(frame + 0x1c, 100);
    w_u32(frame + 0x20, 100);
    w_u32(frame + 0x24, 100);
    collectibles.Spawn(object, velocity_x, velocity_y, 42, frame);
    px = r_u16(object + 0x58);
    pz = r_u16(object + 0x5c);
    w_u16(object + 0x58, px + (uint32)x);
    py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz - 136);
    w_u16(object + 0x5a, py + (uint32)y);
}

void G3AllwhackBurst0(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a4c, "G3L_55");
    uint32 frame = guest_stack - 0x30;
    w_u16(object + 0x5c, r_u16(object + 0x5c) + 125);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    w_u16(object + 0x5c, r_u16(object + 0x5c) - 250);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    w_u16(object + 0x5c, r_u16(object + 0x5c) + 125);
}

void G3AllwhackBurst4(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ae8, "G3L_55");
    uint32 frame = guest_stack - 0x38;
    uint32 x_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 x = (sint32)(x_trig * (uint32)(-240)) / 4096;
    uint32 y_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 y = (sint32)(y_trig * (uint32)(240)) / 4096;
    w_u16(object + 0x58, r_u16(object + 0x58) + (uint32)x);
    w_u16(object + 0x5a, r_u16(object + 0x5a) + (uint32)y);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    w_u16(object + 0x5c, r_u16(object + 0x5c) - 250);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0);
    w_u32(frame + 0x1c, 0);
    w_u32(frame + 0x20, 0);
    w_u32(frame + 0x24, 0);
    collectibles.Spawn(object, 0, 0, 0, frame);
    uint32 pz = r_u16(object + 0x5c);
    uint32 py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz + 250);
    uint32 px = r_u16(object + 0x58);
    w_u16(object + 0x5a, py - (uint32)y);
    w_u16(object + 0x58, px - (uint32)x);
}

void G3AllwhackBurst5(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000da0, "G3L_55");
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 x = (sint32)(x_trig * (uint32)(100)) / 4096;
    uint32 y_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 y = (sint32)(y_trig * (uint32)(-100)) / 4096;
    uint32 velocity_x_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 velocity_x = (sint32)(velocity_x_trig * (uint32)(20)) / 4096;
    uint32 velocity_y_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 velocity_y = (sint32)(velocity_y_trig * (uint32)(-20)) / 4096;
    uint32 px = r_u16(object + 0x58);
    uint32 pz = r_u16(object + 0x5c);
    w_u16(object + 0x58, px + (uint32)x);
    uint32 py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz + 250);
    w_u16(object + 0x5a, py + (uint32)y);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffffb);
    w_u32(frame + 0x1c, 100);
    w_u32(frame + 0x20, 100);
    w_u32(frame + 0x24, 100);
    collectibles.Spawn(object, (uint32)velocity_x, (uint32)velocity_y, 42, frame);
    pz = r_u16(object + 0x5c);
    py = r_u16(object + 0x5a);
    w_u16(object + 0x5c, pz - 250);
    px = r_u16(object + 0x58);
    w_u16(object + 0x5a, py - (uint32)y);
    w_u16(object + 0x58, px - (uint32)x);
}

void G3AllwhackBurst3(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ee0, "G3L_55");
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 x = (sint32)(x_trig * (uint32)(100)) / 4096;
    uint32 y_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 y = (sint32)(y_trig * (uint32)(-100)) / 4096;
    uint32 velocity_x_trig = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 velocity_x = (sint32)(velocity_x_trig * (uint32)(60)) / 4096;
    uint32 velocity_y_trig = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 velocity_y = (sint32)(velocity_y_trig * (uint32)(-60)) / 4096;
    uint32 px = r_u16(object + 0x58);
    uint32 py = r_u16(object + 0x5a);
    w_u16(object + 0x58, px + (uint32)x);
    w_u16(object + 0x5a, py + (uint32)y);
    w_u32(frame + 0x10, 0);
    w_u32(frame + 0x14, 0);
    w_u32(frame + 0x18, 0xfffffffb);
    w_u32(frame + 0x1c, 100);
    w_u32(frame + 0x20, 100);
    w_u32(frame + 0x24, 100);
    collectibles.Spawn(object, (uint32)velocity_x, (uint32)velocity_y, 48, frame);
    px = r_u16(object + 0x58);
    py = r_u16(object + 0x5a);
    w_u16(object + 0x58, px - (uint32)x);
    w_u16(object + 0x5a, py - (uint32)y);
}

void G3AllwhackHit(uint32 object, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007c0, "G3L_55");
    uint32 frame = guest_stack - 0x20;
    sint32 kind = r_s16(object + 0x104);
    uint32 settings = r_u32(object + 0x28);
    uint32 state = object + 0x104;
    if (kind == 7) return;
    if (kind == 6 && payload != 0)
    {
        if (r_u32(object + 0x150) == 1) G3Function80038798(object, 0, 0, frame);
        return;
    }
    if (r_u32(object + 0x150) != 0) return;
    sint32 remaining = r_s16(state + 2);
    uint32 remaining_bits = r_u16(state + 2);
    if (remaining > 0)
    {
        w_u16(state + 2, remaining_bits - 1);
        if (settings != 0) w_u16(settings + 2, r_u16(settings + 2) - 1);
    }
    else if (r_s16(state) != 8) return;
    G3AllwhackSetState(object, 1, 0);
    kind = r_s16(state);
    if (kind == 2) G3AllwhackBurst2(object, frame);
    else if (kind == 0) G3AllwhackBurst0(object, frame);
    else if (kind == 4) G3AllwhackBurst4(object, frame);
    else if (kind == 8) G3AllwhackBurst8(object, frame);
}

void G3AllwhackChildren(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001068, "G3L_55");
    uint32 frame = guest_stack - 0x30;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 settings = r_u32(descriptor + 0x1c);
    uint32 remaining = r_u16(settings + 2);
    uint32 state = object + 0x104;
    w_u16(state + 2, remaining);
    if ((sint16)remaining > 0 && r_u32(state + 0x18) == 0)
    {
        uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"rahstaf_");
        w_u32(frame + 0x10, 0xffffff38);
        w_u32(frame + 0x14, 200);
        w_u32(frame + 0x18, 0xea6);
        G3AllwhackSpawnChild(object, resource, object + 0x11c, 0xfffffc7c, frame);
    }
    if (r_s16(state + 2) >= 2 && r_u32(state + 0x1c) == 0)
    {
        uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"rahstaf_");
        w_u32(frame + 0x10, 0xffffff38);
        w_u32(frame + 0x14, 200);
        w_u32(frame + 0x18, 0x15a);
        G3AllwhackSpawnChild(object, resource, state + 0x1c, 900, frame);
    }
    if (r_s16(state + 2) >= 3 && r_u32(state + 0x20) == 0)
    {
        uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"rahstaf_");
        w_u32(frame + 0x10, 0xffffff38);
        w_u32(frame + 0x14, 280);
        w_u32(frame + 0x18, 0);
        G3AllwhackSpawnChild(object, resource, state + 0x20, 0, frame);
    }
}

void G3AllwhackSpawnChild(uint32 object, uint32 resource, uint32 output, uint32 lateral, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000011a8, "G3L_55");
    uint32 frame = guest_stack - 0x30;
    uint32 forward = r_u32(guest_stack + 0x10);
    uint32 yaw_offset = r_u32(guest_stack + 0x18);
    if (resource == 0) return;
    uint32 child = G3SpawnResourceObject(object, resource, frame);
    w_u32(output, child);
    if (child == 0) return;
    uint32 sine = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 lateral_x = (sint32)(lateral * sine) / 4096;
    uint32 cosine = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 lateral_y = (sint32)(lateral * cosine) / 4096;
    cosine = G3Function8005B590((uint32)r_s16(object + 0x64));
    sint32 forward_x = (sint32)(forward * cosine) / 4096;
    uint32 x = (uint32)lateral_x - (uint32)forward_x;
    sine = G3Function8005B470((uint32)r_s16(object + 0x64));
    sint32 forward_y = (sint32)(forward * sine) / 4096;
    uint32 y = (uint32)lateral_y + (uint32)forward_y;
    w_u16(child + 0x68, 0x1000);
    w_u16(child + 0x6a, 0x1000);
    w_u16(child + 0x6c, 0x1000);
    sint32 heading = r_s16(child + 0x64);
    heading += (sint16)yaw_offset;
    w_u16(child + 0x58, r_u16(child + 0x58) + x);
    uint32 py = r_u16(child + 0x5a);
    uint32 pz = r_u16(child + 0x5c);
    w_u16(child + 0x5a, py + y);
    uint32 height = r_u32(guest_stack + 0x14);
    w_u16(child + 0x5c, pz + height);
    w_u16(child + 0x64, (uint32)(heading % 4096));
}

void G3AllwhackCollide(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001314, "G3L_55");
    uint32 frame = guest_stack - 0x18;
    if (r_s16(object + 0x104) != 7) return;
    if (r_u32(object + 0x150) != 0) return;
    if (r_s16(object + 0x106) < 3) return;
    uint32 descriptor = r_u32(object + 0x1c);
    if ((r_u32(descriptor + 0x30) & 0x8000) == 0) return;
    G3AllwhackSetState(object, 1, 0);
    G3Function800193F8(0x8000, object, frame);
    descriptor = r_u32(object + 0x1c);
    w_u32(descriptor + 0x30, r_u32(descriptor + 0x30) & 0xffff7fff);
}

void G3AllwhackUpdate(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000494, "G3L_55");
    uint32 frame = guest_stack - 0x58;
    uint32 state = object + 0x104;
    uint32 enabled = r_u32(state + 8);
    uint32 settings = r_u32(object + 0x28);
    bool read_mode = true;
    bool skip_animation_effects = false;
    uint32 mode = 0;
    if (enabled != 0)
    {
        uint32 descriptor = r_u32(object + 0x1c);
        uint32 animation = r_u16(object + 0x6e);
        uint32 frame_bits = r_u16(object + 0x5e);
        uint32 animations = r_u32(descriptor + 0x10);
        uint32 sequence = r_u32(animations + animation * 4);
        sint32 old_frame = r_s16(object + 0x5e);
        sint32 length = r_s16(sequence + 2);
        if (old_frame + 1 < length)
        {
            descriptor = r_u32(object + 0x1c);
            w_u16(object + 0x5e, frame_bits + 1);
            if ((r_u32(descriptor + 0x30) & 0x2000) != 0) G3Function8003E314(object, frame);
        }
        else
        {
            mode = r_u32(object + 0x150);
            if (mode == 0)
            {
                if (r_s16(state + 4) < 0) read_mode = false;
                else w_u16(object + 0x5e, 0);
            }
            else if (mode == 1)
            {
                uint32 kind_bits = r_u16(state);
                sint32 kind = (sint16)kind_bits;
                if (kind_bits - 2 < 2 || kind == 5 || kind == 8)
                {
                    G3AllwhackSetState(object, 0, 0);
                    return;
                }
            }
            else skip_animation_effects = true;
        }
    }
    if (!skip_animation_effects)
    {
        if (read_mode) mode = r_u32(object + 0x150);
        if (mode == 1)
        {
            sint32 kind = r_s16(state);
            if (kind == 3)
            {
                if (r_s16(object + 0x5e) == 15) G3AllwhackBurst3(object, frame);
                kind = r_s16(state);
            }
            if (kind == 5 && r_s16(object + 0x5e) == 8) G3AllwhackBurst5(object, frame);
        }
    }
    sint32 kind = r_s16(state);
    if (kind == 1 && r_u32(object + 0x150) == 0)
    {
        uint32 player = player_lifecycle.object_address;
        w_u16(object + 0x68, 0x1000);
        w_u16(object + 0x6c, 0x1000);
        uint32 distance = G3AllwhackDistanceXY(object, player + 0x58);
        if ((sint32)distance < 16000000)
        {
            uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"mummy___");
            uint32 child = G3SpawnResourceObject(object, resource, frame);
            G3AllwhackSetState(object, 1, 0);
            w_u16(settings + 2, 0);
            w_u16(state + 2, 0);
            if (child != 0)
            {
                const uint32 words[2] = {0xfda80000, 0x00000230};
                SVECTOR input_vector;
                SVECTOR transformed;
                MATRIX local_matrix;
                for (uint32 i = 0; i != 2; ++i)
                    WriteLe32((uint8 *)&input_vector + i * 4, words[i]);
                WriteLe16((uint8 *)&local_matrix + 18, r_u16(frame + 0x32));
                BuildRotationMatrix((const uint8 *)psx_addr(object + 0x60, 6), (uint8 *)&local_matrix);
                ApplyMatrixSV(&local_matrix, &input_vector, &transformed);
                for (uint32 axis = 0; axis != 3; ++axis)
                {
                    uint32 coordinate = r_u16(child + 0x58 + axis * 2);
                    uint32 offset = ReadLe16((const uint8 *)&transformed + axis * 2);
                    w_u16(child + 0x58 + axis * 2, coordinate + offset);
                }
                uint32 source = child + 0x58;
                uint32 high_address = source + 3;
                uint32 high_lane = high_address & 3;
                uint32 lane = source & 3;
                uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                uint32 low = r_masked_u32(source & 0xfffffffc, (15u << lane) & 15);
                uint32 keep = lane == 0 ? 0 : 0xffffffff << ((4 - lane) * 8);
                uint32 value = ((high << ((3 - high_lane) * 8)) & keep) | (low >> (lane * 8));
                uint32 last = (uint32)r_s16(child + 0x5c);
                uint32 destination = child + 0x88;
                high_address = destination + 3;
                high_lane = high_address & 3;
                lane = destination & 3;
                w_masked_u32(high_address & 0xfffffffc, value >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                w_masked_u32(destination & 0xfffffffc, value << (lane * 8), (15u << lane) & 15);
                w_u16(child + 0x8c, last);
                w_u16(child + 0x60, 0);
                w_u16(child + 0x62, 0);
                sint32 heading = r_s16(object + 0x64);
                w_u16(child + 0x64, (uint32)(heading % 4096));
                uint32 first = r_u32(state + 0xc);
                uint32 second = r_u32(state + 0x10);
                uint32 third = r_u32(state + 0x14);
                w_u32(child + 0x104, first);
                w_u32(child + 0x108, second);
                w_u32(child + 0x10c, third);
                uint32 placement = r_u32(object + 0x20);
                level_resources.Placement(placement).flags |= 0x400;
            }
        }
        w_u16(object + 0x68, 0x1900);
        w_u16(object + 0x6c, 0x1900);
        kind = r_s16(state);
    }
    if (kind == 7) G3AllwhackChildren(object, frame);
}
