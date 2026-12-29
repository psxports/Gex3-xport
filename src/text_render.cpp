#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "font_tables.inc"

typedef char GlyphTriangleSizeCheck[sizeof(POLY_G3) == 28 && sizeof(POLY_FT3) == 32 ? 1 : -1];

struct LargeGlyph
{
    uint8 base_glyph;
    uint8 accent_glyph;
    sint16 offset;
};

static const LargeGlyph large_glyphs[26] = {
    {99,  44,  5  },
    {117, 58,  -18},
    {101, 39,  -18},
    {97,  94,  -18},
    {97,  58,  -18},
    {97,  96,  -18},
    {66,  255, 0  },
    {101, 94,  -18},
    {101, 58,  -18},
    {101, 96,  -18},
    {105, 58,  -18},
    {105, 94,  -18},
    {105, 96,  -18},
    {111, 94,  -18},
    {111, 58,  -18},
    {111, 96,  -18},
    {117, 94,  -18},
    {117, 96,  -18},
    {121, 58,  -18},
    {97,  39,  -18},
    {105, 39,  -18},
    {111, 39,  -18},
    {117, 39,  -18},
    {110, 126, -18},
    {81,  255, 0  },
    {69,  255, 0  },
};

GameTextState game_text_state;

void GameTextState::SetRenderMode(uint32 value)
{
    FUNCTION_MARKER(0x800209f8, "SLUS_008.06");
    this->render_mode = value;
}

void GameTextState::Clear()
{
    glyph_font.token = 0;
    glyph_font.ready = false;
    render_mode = 1;
    normal_x = 0;
    normal_y = 0;
    large_x = 0;
    large_y = 0;
    preserve_indent = 0;
    alternate_height = 0;
    command_count = 0;
    saved_command_count = 0;
    tex_page = 0;
    pal = 0;
    tex_origin[0] = 0;
    tex_origin[1] = 0;
    tex_width = 0;
    ordering_depth = 0;
    large_depth = 320;
    for (uint32 index = 0; index < 512; ++index)
    {
        commands[index].x = 0;
        commands[index].y = 0;
        commands[index].command = 0;
        commands[index].option = 0;
        commands[index].flags = 0;
        commands[index].reserved = 0;
    }
}

void GameTextState::Initialize(void)
{
    FUNCTION_MARKER(0x80020a04, "SLUS_008.06");
    this->normal_x = 10;
    this->normal_y = 16;
    this->large_x = 40;
    this->large_y = 30;
    this->command_count = 0;
    this->saved_command_count = 0;
    this->ordering_depth = (uint16)(0);
    this->preserve_indent = (uint16)(0);
    this->alternate_height = (uint16)(0);
}

uint32 GameTextState::SelectFontTexture(uint32 name)
{
    FUNCTION_MARKER(0x80020a44, "SLUS_008.06");
    uint32 resource = name != 0 ? level_res.FindByOptionalName(name) : named_res.Get(ResourceDbgfont);
    if (resource == 0)
        return 0;
    const LevelModel &model = level_res.Model(level_res.Resource(resource)->ModelEntry(0));
    const ModelFace &face = *level_res.Faces(model.faces, 1);
    const ModelTextureFrame &texture = level_res.ModelTexture(face.material);
    tex_page = (uint16)(texture.uv[1] >> 16);
    pal = (uint16)(texture.uv[0] >> 16);
    uint16 right = 0;
    tex_origin[0] = 255;
    tex_origin[1] = 255;
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        uint8 u = (uint8)texture.uv[corner];
        uint8 v = (uint8)(texture.uv[corner] >> 8);
        if (u < tex_origin[0])
            tex_origin[0] = u;
        if (v < tex_origin[1])
            tex_origin[1] = v;
        if (u > right)
            right = u;
    }
    tex_width = (uint16)(right - tex_origin[0]);
    return tex_width;
}

void PrintDiagnostic(const char *text, const char *value)
{
    game_text_state.QueueNormalText((const uint8 *)text, TextArguments(0, 0, 0, (const uint8 *)value), 0);
}

void PrintDiagnostic(const char *text, TextFormatOperands &operands)
{
    TextArguments args(operands.fmt_arg0, operands.fmt_arg1, operands.fmt_arg2);
    game_text_state.QueueNormalText((const uint8 *)text, args, &operands);
}

typedef char GlyphQuadSizeCheck[sizeof(POLY_FT4) == 40 ? 1 : -1];

uint32 GameTextState::Enqueue(uint32 command, uint32 x, uint32 y, uint32 option, uint32 enabled)
{
    FUNCTION_MARKER(0x80020c48, "SLUS_008.06");
    uint32 count = this->command_count;
    uint32 offset = count << 3;
    if (count >= 0x1ff)
        return offset;
    GameTextCommand *entry = &this->commands[count];
    if ((command & 0xff) == 0x40)
    {
        entry->x = (uint16)(x & 0xff);
        entry->y = (uint16)(y & 0xff);
        entry->command = (uint8)command;
    }
    else
    {
        entry->x = (uint16)x;
        entry->y = (uint16)y;
        entry->command = (uint8)command;
        entry->option = (uint8)option;
        entry->flags = (uint8)enabled;
    }
    count = this->command_count;
    ++count;
    this->command_count = count;
    return count;
}

void GameTextState::QueueNormalText(const uint8 *text, const TextArguments &args, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x80020cbc, "SLUS_008.06");
    QueueFormattedText(text, NormalText, args, operands);
}

uint32 GameTextState::DrawCommand(GameTextCommand *entry)
{
    FUNCTION_MARKER(0x80020d2c, "SLUS_008.06");
    uint32 flags = entry->flags;
    uint32 character = entry->command;
    uint32 x = (uint32)(sint32)(sint16)entry->x;
    uint32 y = (uint32)(sint32)(sint16)entry->y;
    uint32 saved_mode = this->render_mode;
    if ((flags & 1) == 0 || this->glyph_font.token == 0)
        return DrawFontCharacter(character, x, y);
    this->render_mode = (flags >> 1) & 1;
    uint32 letter = (character - 0x41) & 0xff;
    uint32 result;
    if (letter >= 0x1a)
    {
        uint32 color = entry->option;
        result = DrawLargeGlyph(character, x, y, color);
    }
    else if (letter == 0)
    {
        uint32 glyph = large_glyphs[0].base_glyph;
        uint32 height = (uint32)(sint32)large_glyphs[0].offset;
        uint32 color = entry->option;
        DrawLargeGlyph(glyph, x, y - height, color);
        glyph = large_glyphs[0].accent_glyph;
        height = (uint32)(sint32)large_glyphs[0].offset;
        color = entry->option;
        result = DrawLargeGlyph(glyph, x, y + 0x0f - height, color);
    }
    else
    {
        const LargeGlyph &mapping = large_glyphs[letter];
        uint32 glyph = mapping.base_glyph;
        uint32 color = entry->option;
        DrawLargeGlyph(glyph, x, y, color);
        sint32 accent_idx = (sint8)mapping.accent_glyph;
        if (accent_idx < 0)
            result = (uint32)accent_idx;
        else
        {
            glyph = mapping.accent_glyph;
            uint32 height = (uint32)(sint32)mapping.offset;
            color = entry->option;
            result = DrawLargeGlyph(glyph, x, y + height, color);
        }
    }
    this->render_mode = saved_mode;
    return result;
}

uint32 GameTextState::MapFontCharacter(uint32 character)
{
    FUNCTION_MARKER(0x80020e74, "SLUS_008.06");
    character &= 0xff;
    if (((character - 0x61) & 0xff) < 0x1a)
        return character - 0x61;
    if (((character - 0x30) & 0xff) < 0x0a)
        return character - 0x16;
    if (((character - 0x41) & 0xff) < 0x1a)
        return character - 0x0d;
    switch (character)
    {
        case '!':
            return 0x25;
        case '/':
            return 0x26;
        case '-':
            return 0x27;
        case '"':
            return 0x28;
        case '%':
            return 0x29;
        case ':':
            return 0x2a;
        case '(':
            return 0x2b;
        case ')':
            return 0x2c;
        case '+':
            return 0x2d;
        case '=':
            return 0x2e;
        case '*':
            return 0x2f;
        case '?':
            return 0x30;
        case '~':
            return 0x31;
        case ',':
            return 0x32;
        case '\'':
            return 0x33;
        default:
            return 0x24;
    }
}

uint32 GameTextState::DrawFontGlyph(uint32 glyph, uint32 x, uint32 y) const
{
    FUNCTION_MARKER(0x80020fcc, "SLUS_008.06");
    const uint8 *metric = font_metrics[glyph];
    uint32 glyph_u = metric[0];
    uint32 tex_u = this->tex_origin[0];
    uint32 glyph_v = metric[1];
    sint32 width = (sint8)metric[2];
    sint32 height = (sint8)metric[3];
    uint32 u = (uint32)(sint32)(sint8)glyph_u + tex_u;
    if (width < 0)
        width = -width;
    if (height < 0)
        height = -height;
    uint32 tex_v = this->tex_origin[1];
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 v = (uint32)(sint32)(sint8)glyph_v + tex_v;
    uint32 packet = game_progress.frame_buffers.Page(buffer).next;
    POLY_FT4 *quad = game_progress.frame_buffers.Packets<POLY_FT4>(packet);
    setlen(quad, 9);
    quad->rgbc.code = 0x2d;
    uint32 right_u = u + (uint32)width;
    quad->p[0].uv.v = (uint8)(v);
    quad->p[1].uv.v = (uint8)(v);
    uint32 bottom_v = v + (uint32)height;
    uint32 top = y - ((uint32)height - 0x0c);
    uint32 right = x + (uint32)width;
    uint32 bottom = y + 0x0c;
    quad->p[0].uv.u = (uint8)(u);
    quad->p[1].uv.u = (uint8)(right_u);
    quad->p[2].uv.u = (uint8)(u);
    quad->p[2].uv.v = (uint8)(bottom_v);
    quad->p[3].uv.u = (uint8)(right_u);
    quad->p[3].uv.v = (uint8)(bottom_v);
    quad->p[0].xy.x = (sint16)(x);
    quad->p[0].xy.y = (sint16)(top);
    quad->p[1].xy.x = (sint16)(right);
    quad->p[1].xy.y = (sint16)(top);
    quad->p[2].xy.x = (sint16)(x);
    quad->p[2].xy.y = (sint16)(bottom);
    quad->p[3].xy.x = (sint16)(right);
    quad->p[3].xy.y = (sint16)(bottom);
    uint32 page = this->tex_page;
    quad->p[1].attr = (uint16)(page);
    uint32 clut = this->pal;
    quad->p[0].attr = (uint16)(clut);
    uint32 tag = game_progress.frame_buffers.Bucket(order_table);
    quad->tag = (tag & 0x00ffffff) | 0x09000000;
    game_progress.frame_buffers.Bucket(order_table) = game_progress.frame_buffers.PacketLink(packet);
    buffer = game_progress.frame_buffers.active_packets;
    game_progress.frame_buffers.Page(buffer).next = packet + sizeof(POLY_FT4);
    return buffer;
}

uint32 GameTextState::DrawFontCharacter(uint32 character, uint32 x, uint32 y) const
{
    FUNCTION_MARKER(0x800210f4, "SLUS_008.06");
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 limit = game_progress.frame_buffers.Page(buffer).end;
    uint32 packet = game_progress.frame_buffers.Page(buffer).next;
    if (limit - 0x30 < packet)
        return 1;
    uint32 mapped = MapFontCharacter(character & 0xff);
    const uint8 *mapping = font_mapping[mapped];
    uint32 glyph_byte1 = mapping[1];
    uint32 glyph_byte2 = mapping[2];
    sint32 glyph_idx0 = (sint8)mapping[0];
    uint32 glyph_byte0 = mapping[0];
    sint32 glyph_width0 = 8;
    if (glyph_idx0 >= 0)
    {
        glyph_width0 = (sint8)font_metrics[glyph_idx0][2];
        if (glyph_width0 < 0)
            glyph_width0 = -glyph_width0;
    }
    sint32 glyph_idx1 = (sint8)glyph_byte1;
    sint32 glyph_width1 = glyph_width0;
    if (glyph_idx1 >= 0)
    {
        glyph_width1 = (sint8)font_metrics[glyph_idx1][2];
        if (glyph_width1 < 0)
            glyph_width1 = -glyph_width1;
    }
    sint32 glyph_idx2 = (sint8)glyph_byte2;
    sint32 glyph_width2 = glyph_width0;
    if (glyph_idx2 >= 0)
    {
        glyph_width2 = (sint8)font_metrics[glyph_idx2][2];
        if (glyph_width2 < 0)
            glyph_width2 = -glyph_width2;
    }
    sint32 widest = glyph_width0;
    if (glyph_width1 > widest)
        widest = glyph_width1;
    if (glyph_width2 > widest)
        widest = glyph_width2;
    glyph_idx0 = (sint8)glyph_byte0;
    sint32 glyph_height0 = 0x0c;
    if (glyph_idx0 >= 0)
    {
        glyph_height0 = (sint8)font_metrics[glyph_idx0][3];
        if (glyph_height0 < 0)
            glyph_height0 = -glyph_height0;
    }
    if (glyph_idx0 >= 0)
        DrawFontGlyph((uint32)glyph_idx0, x + ((uint32)(widest - glyph_width0) >> 1), y);
    uint32 glyph1_x;
    if ((character & 0xff) == 0x71)
    {
        uint32 metric_raw = font_metrics[glyph_idx1][2];
        sint32 metric = (sint8)metric_raw;
        sint32 half = (metric + (metric < 0 ? 1 : 0)) >> 1;
        glyph1_x = x + (uint32)widest - (uint32)half - 2;
    }
    else
        glyph1_x = x + ((uint32)(widest - glyph_width1) >> 1);
    uint32 glyph1_y = y;
    if ((character & 0xff) == 0x41)
        glyph1_y += 2;
    if ((character & 0xff) == 0x27)
        y += 3;
    if (glyph_idx1 >= 0)
        DrawFontGlyph((uint32)glyph_idx1, glyph1_x, glyph1_y);
    if (glyph_idx2 >= 0)
        return DrawFontGlyph((uint32)glyph_idx2, x + ((uint32)(widest - glyph_width2) >> 1), y - (uint32)glyph_height0 - 1);
    return glyph_byte2 << 24;
}

uint32 GameTextState::DrawTextRectangle(uint32 x, uint32 y, uint32 mode) const
{
    FUNCTION_MARKER(0x800213a8, "SLUS_008.06");
    uint32 tex_x = (uint32)(sint32)(sint16)this->tex_origin[0];
    uint32 tex_y = (uint32)(sint32)(sint16)this->tex_origin[1];
    tex_x += 0x0d;
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 limit = game_progress.frame_buffers.Page(buffer).end;
    uint32 packet = game_progress.frame_buffers.Page(buffer).next;
    tex_y += 2;
    if (limit - 0x30 < packet)
        return 1;
    uint32 top = (uint32)((sint32)x >> 8);
    uint32 left = x & 0xff;
    uint32 horizontal_scale;
    uint32 vertical_scale;
    if (mode != 0)
    {
        horizontal_scale = 0x2a;
        vertical_scale = 0x1e;
    }
    else
    {
        top += 3;
        horizontal_scale = 8;
        sint32 use_tall_rows = (sint16)this->alternate_height;
        vertical_scale = use_tall_rows == 0 ? 0x0c : 0x12;
    }
    uint32 width = (y & 0xff) * horizontal_scale;
    POLY_FT4 *quad = game_progress.frame_buffers.Packets<POLY_FT4>(packet);
    setlen(quad, 9);
    quad->rgbc.code = 0x2f;
    uint32 rows = (uint32)((sint32)y >> 8);
    quad->p[0].uv.u = (uint8)(tex_x);
    quad->p[0].uv.v = (uint8)(tex_y);
    quad->p[1].uv.u = (uint8)(tex_x);
    quad->p[1].uv.v = (uint8)(tex_y);
    quad->p[2].uv.u = (uint8)(tex_x);
    quad->p[2].uv.v = (uint8)(tex_y);
    quad->p[3].uv.u = (uint8)(tex_x);
    quad->p[3].uv.v = (uint8)(tex_y);
    quad->p[0].xy.x = (sint16)(left);
    quad->p[0].xy.y = (sint16)(top);
    quad->p[1].xy.y = (sint16)(top);
    quad->p[2].xy.x = (sint16)(left);
    uint32 right = left + (width << 1);
    quad->p[1].xy.x = (sint16)(right);
    quad->p[3].xy.x = (sint16)(right);
    uint32 bottom = top + rows * vertical_scale;
    quad->p[2].xy.y = (sint16)(bottom);
    quad->p[3].xy.y = (sint16)(bottom);
    uint32 page = this->tex_page;
    quad->p[1].attr = (uint16)(page);
    uint32 clut = this->pal;
    quad->p[0].attr = (uint16)(clut);
    uint32 tag = game_progress.frame_buffers.Bucket(order_table);
    quad->tag = (tag & 0x00ffffff) | 0x09000000;
    game_progress.frame_buffers.Bucket(order_table) = game_progress.frame_buffers.PacketLink(packet);
    buffer = game_progress.frame_buffers.active_packets;
    game_progress.frame_buffers.Page(buffer).next = packet + sizeof(POLY_FT4);
    return buffer;
}

uint32 GameTextState::QueueLargeDepth(uint32 depth)
{
    FUNCTION_MARKER(0x80021a74, "SLUS_008.06");
    uint32 signed_depth = (uint32)(sint32)(sint16)(depth & 0xffff);
    return this->Enqueue(0x7c, signed_depth, 0, 0, 1);
}

uint32 GameTextState::QueueDefaultLargeDepth(void)
{
    FUNCTION_MARKER(0x80021aac, "SLUS_008.06");
    return this->QueueLargeDepth(0x140);
}

uint32 GameTextState::DrawGlyphFaces(const GlyphMesh &mesh, uint32 buffer, uint32 order_table) const
{
    FUNCTION_MARKER(0x80021acc, "SLUS_008.06");
    uint32 packet = game_progress.frame_buffers.Page(buffer).next;
    const uint32 glyph_color = 0x20007af8;
    uint32 game_flags = game_progress.game_flags;
    bool textured = false;
    uint32 environment_idx = 0;
    if ((game_flags & 0x8000) == 0 && this->render_mode != 0)
    {
        sint32 count = (sint32)game_progress.level_bindings.Level().environment_count;
        if (count >= 2)
        {
            environment_idx = 2;
            textured = true;
        }
        else if (count > 0)
        {
            environment_idx = 1;
            textured = true;
        }
    }
    const EnvironmentMap *desc = 0;
    uint32 scale = 0;
    uint32 weight = 0;
    uint32 inverse_weight = 0;
    uint32 half_width = 0;
    uint32 half_height = 0;
    uint32 center_x = 0;
    uint32 center_y = 0;
    if (textured)
    {
        desc = &game_progress.level_bindings.Level().Environment(environment_idx);
        scale = (uint32)(sint32)desc->scale;
        weight = (uint32)(sint32)desc->weight;
        uint32 right = desc->right;
        uint32 left = desc->left;
        uint32 top = desc->top;
        inverse_weight = 0x1000 - weight;
        uint32 width = right - left + 1;
        half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
        uint32 bottom = desc->bottom;
        center_x = left + half_width;
        uint32 height = bottom - top + 1;
        half_height = (uint32)((sint32)(height + (height >> 31)) >> 1);
        center_y = top + half_height;
    }
    for (uint32 index = 0; index < mesh.face_count; ++index)
    {
        uint32 limit = game_progress.frame_buffers.Page(buffer).end;
        if (limit - 0xc0 < packet)
            return packet;
        const ModelFace &face = mesh.faces[index];
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            const ModelVertex &point = mesh.vertices[face.indices[vertex]];
            uint32 packed_xy = (uint16)point.x | ((uint32)(uint16)point.y << 16);
            xport_gte_write_data(vertex << 1, packed_xy);
            uint32 packed_z = (uint16)point.z | ((uint32)point.normal << 16);
            xport_gte_write_data((vertex << 1) + 1, packed_z);
        }
        xport_gte_execute(0x280030);
        xport_gte_execute(0x1400006);
        sint32 orientation = (sint32)xport_gte_read_data(24);
        if (orientation < 0)
        {
            if (textured)
            {
                POLY_FT3 *triangle = game_progress.frame_buffers.Packets<POLY_FT3>(packet);
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                triangle->rgbc.rgbc = 0x24808080;
                uint16 ns[3][3];
                uint32 transformed[3][3];
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    for (uint32 component = 0; component < 3; ++component)
                    {
                        uint32 n_idx = mesh.vertices[face.indices[vertex]].normal;
                        uint32 normal = (uint32)(sint32)ModelNormal(n_idx)[component];
                        uint32 first_product = weight * normal;
                        uint32 material_idx = face.normal;
                        uint32 material = (uint32)(sint32)ModelNormal(material_idx)[component];
                        uint32 mixed = first_product + inverse_weight * material;
                        if ((sint32)mixed < 0)
                            mixed += 0x0fff;
                        uint32 value = (uint32)((sint32)mixed >> 12);
                        ns[vertex][component] = (uint16)value;
                    }
                }
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    uint32 packed_xy = ns[vertex][0] | ((uint32)ns[vertex][1] << 16);
                    xport_gte_write_data(0, packed_xy);
                    xport_gte_write_data(1, ns[vertex][2]);
                    xport_gte_execute(0x486012);
                    transformed[vertex][0] = xport_gte_read_data(25);
                    transformed[vertex][1] = xport_gte_read_data(26);
                    transformed[vertex][2] = xport_gte_read_data(27);
                }
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    for (uint32 component = 0; component < 2; ++component)
                    {
                        uint32 value = transformed[vertex][component];
                        uint32 product = scale * value;
                        if ((sint32)product < 0)
                            product += 0x0fff;
                        uint32 first_shift = (uint32)((sint32)product >> 12);
                        uint32 half_span = component == 0 ? half_width : half_height;
                        product = first_shift * half_span;
                        if ((sint32)product < 0)
                            product += 0x0fff;
                        uint32 second_shift = (uint32)((sint32)product >> 12);
                        uint32 center = component == 0 ? center_x : center_y;
                        if (component == 0)
                            triangle->p[vertex].uv.u = (uint8)(center + second_shift);
                        else
                            triangle->p[vertex].uv.v = (uint8)(center + second_shift);
                    }
                }
                uint32 clut = desc->pal;
                triangle->p[0].attr = (uint16)clut;
                uint32 page = desc->page;
                setlen(triangle, 7);
                triangle->rgbc.code = 0x24;
                triangle->p[1].attr = (uint16)page;
                uint32 tag = game_progress.frame_buffers.Bucket(order_table);
                triangle->tag = (tag & 0x00ffffff) | 0x07000000;
                game_progress.frame_buffers.Bucket(order_table) = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(buffer).count;
                packet += 0x20;
                game_progress.frame_buffers.Page(buffer).count = count + 1;
            }
            else
            {
                POLY_G3 *triangle = game_progress.frame_buffers.Packets<POLY_G3>(packet);
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    LoadModelNormal(vertex, mesh.vertices[face.indices[vertex]].normal);
                }
                xport_gte_write_data(6, glyph_color);
                xport_gte_write_data(8, 0);
                xport_gte_execute(0x0f80416);
                triangle->p[0].rgbc.rgbc = xport_gte_read_data(20);
                triangle->p[1].rgbc.rgbc = xport_gte_read_data(21);
                triangle->p[2].rgbc.rgbc = xport_gte_read_data(22);
                setlen(triangle, 6);
                triangle->p[0].rgbc.code = 0x30;
                uint32 tag = game_progress.frame_buffers.Bucket(order_table);
                triangle->tag = (tag & 0x00ffffff) | 0x06000000;
                game_progress.frame_buffers.Bucket(order_table) = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(buffer).count;
                packet += 0x1c;
                game_progress.frame_buffers.Page(buffer).count = count + 1;
            }
        }
    }
    return packet;
}

uint32 GameTextState::DrawLargeGlyph(uint32 character, uint32 x, uint32 y, uint32 color) const
{
    FUNCTION_MARKER(0x80022408, "SLUS_008.06");
    bool bounce = false;
    static const uint8 bounce_offsets[5] = {4, 2, 1, 1, 0};
    uint32 font = this->glyph_font.token;
    if (!glyph_font.ready)
        return font;
    MATRIX scr_transform;
    memset(&scr_transform, 0, sizeof(scr_transform));
    scr_transform.m[0][0] = 0x1999;
    scr_transform.m[1][2] = -0x1000;
    scr_transform.m[2][1] = 0x1000;
    character &= 0xff;
    uint32 glyph;
    if (((character - 0x30) & 0xff) < 0x0a)
        glyph = character - 0x30;
    else if (((character - 0x61) & 0xff) < 0x1a)
        glyph = character - 0x57;
    else
    {
        switch (character)
        {
            case '!':
                glyph = 0x24;
                break;
            case ',':
                glyph = 0x25;
                break;
            case '*':
            case '+':
                glyph = 0x27;
                break;
            case '?':
                glyph = 0x28;
                break;
            case ':':
                glyph = 0x29;
                break;
            case '^':
                glyph = 0x2a;
                break;
            case '\'':
                glyph = 0x2b;
                break;
            case '`':
                glyph = 0x2c;
                break;
            case '~':
                glyph = 0x2d;
                break;
            case 'Q':
                glyph = 0x2e;
                break;
            case 'E':
                glyph = 0x2f;
                break;
            case 'B':
#ifndef NDEBUG
                fputs("B used in 3D String!\n", stdout);
#endif
                glyph = 0x26;
                break;
            default:
                glyph = 0x26;
                break;
        }
    }
    uint16 rotation[3];
    rotation[0] = (uint16)(0);
    uint32 angle = glyph_font.angles[glyph];
    rotation[2] = (uint16)(0);
    rotation[1] = (uint16)(angle);
    if (character == 0x2d)
    {
        glyph = 1;
        rotation[1] = (uint16)(0x400);
        rotation[2] = (uint16)(0);
    }
    uint32 frames = game_progress.pacing.render_frames;
    uint32 phase = frames + (uint32)((sint32)y >> 1);
    uint32 phase_idx = phase & 0x7f;
    color &= 0xff;
    if (color == 1)
    {
        rotation[0] = (uint16)(0xff9c);
        uint32 step = (phase_idx << 5) & 0x7ff;
        angle = rotation[1];
        if (step < 0x200)
            angle += step;
        else if (step < 0x600)
            angle -= step - 0x400;
        else if (step < 0x0a00)
            angle = angle - 0x800 + step;
        else if (step < 0x0e00)
            angle -= step - 0x0c00;
        else
            angle += step;
        rotation[1] = (uint16)(angle);
        bounce = true;
    }
    else if (color == 2)
    {
        uint32 oscillation = phase_idx << 7;
        uint32 cosine = FixedCosine(oscillation);
        uint32 scaled = cosine * 150;
        uint32 old_angle = rotation[0];
        rotation[0] = (uint16)(old_angle + (uint32)((sint32)scaled >> 12));
        uint32 sine = FixedSine(oscillation);
        scaled = sine * 150;
        old_angle = rotation[1];
        rotation[1] = (uint16)(old_angle + (uint32)((sint32)scaled >> 12));
    }
    else
        rotation[0] = (uint16)(0xff9c);
    uint32 half_phase = (uint32)((sint32)phase >> 1);
    if (bounce)
    {
        uint32 index = (half_phase & 4) != 0 ? 8 - (half_phase & 7) : half_phase & 7;
        uint32 offset = bounce_offsets[index];
        y += offset;
    }
    MATRIX placement;
    memset(&placement, 0, sizeof(placement));
    memcpy(placement.m, psx_identity_matrix.m, sizeof(placement.m));
    uint32 depth = this->large_depth;
    placement.t[0] = (sint32)((x - 0x100) * 5);
    placement.t[1] = (sint32)((y - 0x78) * 5);
    placement.t[2] = (sint32)(depth * 5);
    MATRIX glyph_matrix;
    MATRIX intermediate;
    // clear the upper half of the fifth packed GTE rotation word
    memset(&glyph_matrix, 0, sizeof(glyph_matrix));
    BuildRotationMatrix(rotation[0], rotation[1], rotation[2], glyph_matrix);
    MATRIX glyph_light;
    memset(&glyph_light, 0, sizeof(glyph_light));
    memcpy(glyph_light.m, glyph_matrix.m, sizeof(glyph_light.m));
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        MATRIX *matrix = pass == 0 ? &scr_transform : &placement;
        const MATRIX &input = pass == 0 ? glyph_matrix : intermediate;
        MATRIX &output = pass == 0 ? intermediate : glyph_matrix;
        SetRotMatrix(matrix);
        for (uint32 column = 0; column < 3; ++column)
        {
            uint32 basis_x = (uint16)input.m[0][column];
            uint32 basis_y = (uint16)input.m[1][column];
            uint32 basis_z = (uint16)input.m[2][column];
            xport_gte_write_data(9, basis_x);
            xport_gte_write_data(10, basis_y);
            xport_gte_write_data(11, basis_z);
            xport_gte_execute(0x49e012);
            basis_x = xport_gte_read_data(9);
            basis_y = xport_gte_read_data(10);
            basis_z = xport_gte_read_data(11);
            output.m[0][column] = (sint16)(uint16)basis_x;
            output.m[1][column] = (sint16)(uint16)basis_y;
            output.m[2][column] = (sint16)(uint16)basis_z;
        }
        SetTransMatrix(matrix);
        uint32 vector_y = (uint16)input.t[1];
        uint32 vector_x = (uint16)input.t[0];
        xport_gte_write_data(0, vector_x | (vector_y << 16));
        uint32 vector_z = (uint32)input.t[2];
        xport_gte_write_data(1, vector_z);
        xport_gte_execute(0x480012);
        output.t[0] = (sint32)xport_gte_read_data(25);
        output.t[1] = (sint32)xport_gte_read_data(26);
        output.t[2] = (sint32)xport_gte_read_data(27);
    }
    MATRIX light_basis;
    memset(&light_basis, 0, sizeof(light_basis));
    light_basis.m[0][0] = 0x093c;
    light_basis.m[0][1] = -0x093c;
    light_basis.m[0][2] = 0x093c;
    light_basis.m[2][0] = -0x03e8;
    light_basis.m[2][2] = -0x0898;
    MATRIX colors;
    memset(&colors, 0, sizeof(colors));
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            colors.m[row][column] = 0x0fff;
        }
    }
    MulMatrix0(&light_basis, &glyph_light, &glyph_light);
    SetLightMatrix(&glyph_light);
    SetColorMatrix(&colors);
    SetRotMatrix(&glyph_matrix);
    SetTransMatrix(&glyph_matrix);
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 result = DrawGlyphFaces(*glyph_font.glyphs[glyph], buffer, order_table);
    buffer = game_progress.frame_buffers.active_packets;
    game_progress.frame_buffers.Page(buffer).next = result;
    return result;
}

uint32 GameTextState::RenderNormal()
{
    FUNCTION_MARKER(0x80022be4, "SLUS_008.06");
    uint32 count = this->command_count;
    this->normal_x = 0x0a;
    this->normal_y = 0x10;
    if (count == 0 || count > 0x1ff)
        return 0x10;
    uint32 index = count - 1;
    if ((sint32)index < 0)
        return 0x10;
    uint32 result = index << 3;
    do
    {
        GameTextCommand *entry = &this->commands[index];
        uint32 command = entry->command;
        if (command != 0x20)
        {
            if (command == 0x40)
            {
                --index;
                if (index == 0xffffffff)
                    break;
                uint32 prev_y = (uint32)(sint32)(sint16)entry[-1].y;
                uint32 prev_x = (uint32)(sint32)(sint16)entry[-1].x;
                uint32 cur_y = (uint32)(sint32)(sint16)entry->y;
                uint32 x = prev_x + (prev_y << 8);
                uint32 cur_x = (uint32)(sint32)(sint16)entry->x;
                uint32 y = cur_x + (cur_y << 8);
                DrawTextRectangle(x, y, 0);
            }
            else if ((entry->flags & 1) == 0)
                DrawCommand(entry);
        }
        --index;
        result = index << 3;
    } while ((sint32)index >= 0);
    return result;
}

void GameTextState::RenderLarge()
{
    FUNCTION_MARKER(0x80022cac, "SLUS_008.06");
    uint32 width = game_progress.frustum.scr_distance;
    if (width != 0x140)
        SetGeomScreen(0x140);
    SetBackColor(0x20, 0x20, 0x20);
    uint32 count = this->command_count;
    this->large_x = 0x28;
    this->large_y = 0x1e;
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        GameTextCommand *entry = this->commands;
        do
        {
            uint32 command = entry->command;
            if (command != 0x20)
            {
                if (command == 0x7c)
                {
                    sint32 value = (sint16)entry->x;
                    this->large_depth = (uint32)value;
                }
                else if (command != 0x40 && (entry->flags & 1) != 0)
                {
                    DrawCommand(entry);
                    entry->command = 0x20;
                }
            }
            ++entry;
            count = this->command_count;
            ++index;
        } while ((sint32)index < (sint32)count && index < 0x1ff);
    }
    width = game_progress.frustum.scr_distance;
    if (width != 0x140)
        SetGeomScreen((sint32)width);
    game_progress.ApplyHalfAmbientColor();
}

void GameTextState::RestoreQueue(void)
{
    FUNCTION_MARKER(0x80022dec, "SLUS_008.06");
    uint32 saved_count = this->saved_command_count;
    this->command_count = saved_count;
}

void GameTextState::Render()
{
    FUNCTION_MARKER(0x80022e00, "SLUS_008.06");
    RenderLarge();
    RenderNormal();
    RestoreQueue();
}

uint32 GameTextState::SetNormalPosition(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80022e30, "SLUS_008.06");
    sint32 signed_x = (sint16)(x & 0xffff);
    if (signed_x > 0)
        this->normal_x = (uint32)signed_x;
    sint32 signed_y = (sint16)(y & 0xffff);
    if (signed_y > 0)
        this->normal_y = (uint32)signed_y;
    return 0x800a0000;
}

uint32 GameTextState::HandleTextLineBreak(uint32 character, uint32 *x_pointer, uint32 *y_pointer, uint32 reset_x, uint32 line_height)
{
    FUNCTION_MARKER(0x80022e60, "SLUS_008.06");
    if ((character & 0x7f) != 0x0a)
        return 0;
    *x_pointer = reset_x;
    uint32 y = *y_pointer;
    *y_pointer = y + line_height;
    return 1;
}

void GameTextState::SetLargePosition(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80022e90, "SLUS_008.06");
    uint32 signed_x = (uint32)(sint32)(sint16)(x & 0xffff);
    uint32 signed_y = (uint32)(sint32)(sint16)(y & 0xffff);
    this->large_x = signed_x;
    this->large_y = signed_y;
}

uint32 GameTextState::MeasureCharacterAdvance(uint32 mode, uint32 character, uint32 default_width, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x80022eb4, "SLUS_008.06");
    if (operands != 0)
        operands->fmt_arg0 = character;
    if (mode != 0)
        return default_width;
    character &= 0xff;
    if (character == 0x20)
        return default_width;
    uint32 glyph = MapFontCharacter(character);
    if (glyph == 0xffffffff)
        return default_width;
    const uint8 *mapping = font_mapping[glyph];
    uint32 glyph_byte1 = mapping[1];
    sint32 glyph_idx0 = (sint8)mapping[0];
    uint32 glyph_byte2 = mapping[2];
    if (operands != 0)
    {
        operands->fmt_arg1 = glyph_byte1;
        operands->fmt_arg2 = glyph_byte2;
    }
    sint32 glyph_width0 = 8;
    if (glyph_idx0 >= 0)
        glyph_width0 = (sint8)font_metrics[glyph_idx0][2];
    if (operands != 0)
        operands->fmt_arg0 = (uint32)glyph_width0;
    sint32 glyph_idx1 = (sint8)glyph_byte1;
    sint32 glyph_width1 = glyph_width0;
    if (glyph_idx1 >= 0)
        glyph_width1 = (sint8)font_metrics[glyph_idx1][2];
    sint32 glyph_idx2 = (sint8)glyph_byte2;
    sint32 glyph_width2 = glyph_width0;
    if (glyph_idx2 >= 0)
        glyph_width2 = (sint8)font_metrics[glyph_idx2][2];
    sint32 widest = glyph_width0;
    if (glyph_width1 > widest)
        widest = glyph_width1;
    if (glyph_width2 > widest)
        widest = glyph_width2;
    return (uint32)(widest + 1);
}

uint32 GameTextState::MeasureTextWidth(const uint8 *text, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x80022fd0, "SLUS_008.06");
    uint32 character = *text;
    uint32 width = 0;
    while (character != 0)
    {
        character = *text;
        if (operands != 0)
            operands->fmt_arg1 = 8;
        uint32 advance = MeasureCharacterAdvance(0, character, 8, operands);
        ++text;
        character = *text;
        width += advance;
    }
    return width;
}

void GameTextState::QueueFormattedText(const uint8 *text, TextSize mode, const TextArguments &args, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x80023030, "SLUS_008.06");
    uint32 argument = 0;
    uint32 line_reset = 0;
    uint32 color = 0;
    uint32 flags = 0;
    if (!text)
        return;
    uint32 *x_pointer;
    uint32 *y_pointer;
    uint32 default_width;
    uint32 line_height;
    uint32 initial_x = 0;
    if (mode != 0)
    {
        default_width = 0x2a;
        line_height = 0x26;
        x_pointer = &this->large_x;
        y_pointer = &this->large_y;
        uint32 saved_mode = this->render_mode;
        uint32 reset_x = *x_pointer;
        flags = saved_mode == 0 ? 1 : 3;
        line_reset = reset_x;
    }
    else
    {
        default_width = 8;
        sint32 tall_rows = (sint16)this->alternate_height;
        line_height = tall_rows == 0 ? 0x0c : 0x12;
        x_pointer = &this->normal_x;
        y_pointer = &this->normal_y;
        uint32 reset_x = *x_pointer;
        initial_x = reset_x;
        line_reset = reset_x;
    }
    if (operands != 0)
    {
        operands->fmt_arg0 = line_height;
        operands->fmt_arg1 = default_width;
        operands->fmt_arg2 = mode == NormalText ? initial_x : args.numbers[2];
    }
    uint32 character = text[0];
    if (character == 0)
        return;

    do
    {
        switch (character)
        {
            case '%':
            {
                if (operands != 0)
                    operands->fmt_arg0 = 0x8009d650;
                ++text;
                uint32 specifier = text[0];
                if (!specifier)
                    abort();
                if (specifier == 's')
                {
                    if (argument != 0 || !args.string)
                        abort();
                    ++argument;
                    const uint8 *string = args.string;
                    uint32 next = *string;
                    while (next != 0)
                    {
                        uint32 cur_mode = mode;
                        uint32 handled = 0;
                        if (cur_mode != 0)
                        {
                            uint32 reset_x = line_reset;
                            uint32 height = line_height;

                            handled = HandleTextLineBreak(next, x_pointer, y_pointer, reset_x, height);
                            if (operands != 0)
                                operands->fmt_arg2 = reset_x;
                        }
                        if (handled == 0)
                        {
                            uint32 x = *x_pointer;
                            uint32 y = *y_pointer;
                            this->Enqueue(next, x, y, color & 0xff, flags);
                            if (operands != 0)
                                operands->fmt_arg2 = color & 0xff;
                        }
                        if (operands != 0)
                            operands->fmt_arg1 = default_width;
                        uint32 advance = MeasureCharacterAdvance(cur_mode, next, default_width, operands);
                        uint32 x = *x_pointer;
                        ++string;
                        *x_pointer = x + advance;
                        next = *string;
                    }
                }
                else if (specifier == 'd' || specifier == 'x')
                {
                    uint32 format = specifier == 'd' ? 0x8009d650 : 0x8009d654;
                    if (operands != 0)
                        operands->fmt_arg0 = format;
                    if (argument >= 3)
                        abort();
                    uint32 value = args.numbers[argument++];
                    char number[12];
                    if (specifier == 'd')
                        snprintf(number, 12, "%d", (int)(sint32)value);
                    else
                        snprintf(number, 12, "%x", (unsigned int)value);
                    const char *string = number;
                    uint32 next = (uint8)*string;
                    while (next != 0)
                    {
                        next = (uint8)*string;

                        uint32 x = *x_pointer;
                        uint32 y = *y_pointer;
                        this->Enqueue(next, x, y, color & 0xff, flags);
                        if (operands != 0)
                            operands->fmt_arg2 = color & 0xff;
                        uint32 cur_mode = mode;
                        next = (uint8)*string;
                        if (operands != 0)
                            operands->fmt_arg1 = default_width;
                        uint32 advance = MeasureCharacterAdvance(cur_mode, next, default_width, operands);
                        x = *x_pointer;
                        ++string;
                        *x_pointer = x + advance;
                        next = (uint8)*string;
                    }
                }
                else if (specifier == '%')
                {
                    uint32 x = *x_pointer;
                    uint32 y = *y_pointer;
                    this->Enqueue(0x25, x, y, color & 0xff, flags);
                    if (operands != 0)
                        operands->fmt_arg2 = color & 0xff;
                    uint32 cur_mode = mode;
                    uint32 current = text[0];
                    if (operands != 0)
                        operands->fmt_arg1 = default_width;
                    uint32 advance = MeasureCharacterAdvance(cur_mode, current, default_width, operands);
                    x = *x_pointer;
                    *x_pointer = x + advance;
                }
                ++text;
                break;
            }
            case 0x0a:
            {
                sint32 keep_indent = (sint16)this->preserve_indent;
                if (keep_indent != 0)
                {
                    uint32 reset_x = line_reset;
                    *x_pointer = reset_x;
                }
                else
                    *x_pointer = character;
                uint32 y = *y_pointer;
                uint32 height = line_height;
                *y_pointer = y + height;
                ++text;
                break;
            }
            case '@':
            {
                if (!text[1] || !text[2])
                    abort();
                uint32 rows = text[1];
                uint32 columns = text[2];
                uint32 current = text[0];

                uint32 x = *x_pointer;
                uint32 y = *y_pointer;
                rows -= 0x40;
                columns -= 0x40;
                this->Enqueue(current, x, y, 0, flags);
                current = text[0];
                text += 2;

                this->Enqueue(current, columns & 0xff, rows & 0xff, 0, flags);
                if (operands != 0)
                {
                    operands->fmt_arg0 = columns & 0xff;
                    operands->fmt_arg1 = rows & 0xff;
                    operands->fmt_arg2 = 0;
                }
                ++text;
                break;
            }
            case '#':
            {
                uint32 digit = text[1];
                if (!digit)
                    abort();
                ++text;
                color = digit - 0x30;
                ++text;
                break;
            }
            case '$':
            {
                uint32 cur_mode = mode;
                if (cur_mode != 0)
                {
                    line_reset = 0x28;
                    *x_pointer = 0x28;
                    *y_pointer = 0x1e;
                    this->QueueDefaultLargeDepth();
                    if (operands != 0)
                    {
                        operands->fmt_arg0 = 0x140;
                        operands->fmt_arg1 = 0;
                        operands->fmt_arg2 = 0;
                    }
                }
                else
                {
                    line_reset = 0x0a;
                    *x_pointer = 0x0a;
                    *y_pointer = 0x10;
                }
                ++text;
                break;
            }
            case ' ':
            case '_':
            case 9:
            {
                uint32 current = character;
                if (character != 9)
                    current = text[0];
                uint32 x = *x_pointer;
                uint32 advance = (current == 9 ? default_width << 2 : default_width);
                *x_pointer = x + advance;
                ++text;
                break;
            }
            default:
            {
                uint32 current = text[0];

                uint32 x = *x_pointer;
                uint32 y = *y_pointer;
                this->Enqueue(current, x, y, color & 0xff, flags);
                if (operands != 0)
                    operands->fmt_arg2 = color & 0xff;
                uint32 cur_mode = mode;
                current = text[0];
                if (operands != 0)
                    operands->fmt_arg1 = default_width;
                uint32 advance = MeasureCharacterAdvance(cur_mode, current, default_width, operands);
                x = *x_pointer;
                *x_pointer = x + advance;
                ++text;
                break;
            }
        }
        character = text[0];
    } while (character != 0);
}

uint32 GameTextState::QueueCenteredText(const uint8 *text, uint32 text_address, uint32 position, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, TextFormatOperands *result_operands)
{
    FUNCTION_MARKER(0x80023448, "SLUS_008.06");
    TextFormatOperands operands;
    operands.fmt_arg0 = position;
    operands.fmt_arg1 = incoming_fmt_arg1;
    operands.fmt_arg2 = incoming_fmt_arg2;
    uint32 width = MeasureTextWidth(text, &operands);
    uint32 centered = 0x100 - (uint32)((sint32)width >> 1);
    uint32 x = (uint32)((sint32)(centered << 16) >> 16);
    uint32 y = (uint32)((sint32)(position << 16) >> 16);
    this->SetNormalPosition(x, y);
    QueueNormalText(text, TextArguments(y, operands.fmt_arg1, operands.fmt_arg2), &operands);
    if (result_operands != 0)
        *result_operands = operands;
    return text_address == 0 ? 0x800a0000 : 0;
}

uint32 GameTextState::QueueCenteredLargeText(const uint8 *text, uint32 position, uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x800234a0, "SLUS_008.06");
    uint32 color = 0;
    TextFormatOperands current;
    current.fmt_arg1 = incoming_fmt_arg1;
    current.fmt_arg2 = incoming_fmt_arg2;
    uint32 text_len = text != 0 ? (uint32)strlen((const char *)text) : 0;
    char *buffer = (char *)calloc((size_t)text_len + 4, 1);
    if (buffer == 0)
        abort();
    if (text != 0)
        memcpy(buffer, text, text_len + 1);
    char *line = buffer;
    uint32 terminator;
    do
    {
        char *end = line;
        while (*end != 0 && *end != '\n')
        {
            ++end;
        }
        terminator = (uint8)*end;
        *end = 0;
        uint32 line_prefix = (uint8)*line;
        char *content = line;
        if (line_prefix == '#')
        {
            color = (uint8)line[1];
            content = line + 2;
        }
        uint32 length = (uint32)strlen(content);
        uint32 spacing = (length - 1) * 42;
        uint32 centered = (0x200 - spacing) << 15;
        uint32 x = (uint32)((sint32)centered >> 16);
        uint32 y = (uint32)((sint32)(position << 16) >> 16);
        this->SetLargePosition(x, y);
        current.fmt_arg0 = y;
        if (color == '1' || color == '2')
        {
            const uint8 *format = (const uint8 *)(color == '1' ? "#1%s" : "#2%s");
            QueueFormattedText(format, LargeText, TextArguments(0, 0, current.fmt_arg2, (const uint8 *)content), &current);
        }
        else if (color == 0)
            QueueFormattedText((const uint8 *)line, LargeText, TextArguments(y, current.fmt_arg1, current.fmt_arg2), &current);
        line = end + 1;
        position += 0x26;
    } while (terminator != 0);
    free(buffer);
    if (operands != 0)
        *operands = current;
    return 0;
}

void GameTextState::BindFont(uint32 resource)
{
    FUNCTION_MARKER(0x8002d814, "SLUS_008.06");
    glyph_font.token = resource;
    glyph_font.ready = false;
    if (!resource)
        return;
    const LevelResource &font = *level_res.Resource(resource);
    if (!font.custom_data)
        return;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = font.custom_data - file.address;
    if (font.model_count != GlyphFont::GlyphCount || !file.data || offset > file.bytes || sizeof(glyph_font.angles) > file.bytes - offset)
        abort();
    memcpy(glyph_font.angles, file.data + offset, sizeof(glyph_font.angles));
    const uint32 *models = level_res.ModelTable(font, GlyphFont::GlyphCount);
    uint32 mesh_count = 0;
    uint32 vertex_count = 0;
    uint32 face_count = 0;
    for (uint32 glyph = 0; glyph < GlyphFont::GlyphCount; ++glyph)
    {
        uint32 alias = 0;
        while (alias < glyph && models[alias] != models[glyph])
        {
            ++alias;
        }
        if (alias < glyph)
        {
            glyph_font.glyphs[glyph] = glyph_font.glyphs[alias];
            continue;
        }
        const LevelModel &model = level_res.Model(models[glyph]);
        if (mesh_count >= GlyphFont::MeshCount || model.seg_count != 1 || model.face_count <= 0 || model.vertex_count == 0 || model.vertex_count > GlyphFont::VertexCount - vertex_count || (uint32)model.face_count > GlyphFont::FaceCount - face_count)
            abort();
        const ModelSegment &seg = level_res.Segment(model.segs);
        if (seg.first_face != 0 || seg.last_face != model.face_count - 1)
            abort();
        const ModelFace *faces = level_res.Faces(model.faces, model.face_count);
        for (sint32 index = 0; index < model.face_count; ++index)
        {
            for (uint32 corner = 0; corner < 3; ++corner)
            {
                if (faces[index].indices[corner] >= model.vertex_count)
                    abort();
            }
        }
        const ModelVertex *vertices = level_res.Vertices(model.vertices, model.vertex_count);
        GlyphMesh &mesh = glyph_font.meshes[mesh_count++];
        memcpy(glyph_font.vertices + vertex_count, vertices, model.vertex_count * sizeof(ModelVertex));
        memcpy(glyph_font.faces + face_count, faces, model.face_count * sizeof(ModelFace));
        mesh.vertices = glyph_font.vertices + vertex_count;
        mesh.faces = glyph_font.faces + face_count;
        mesh.face_count = model.face_count;
        glyph_font.glyphs[glyph] = &mesh;
        vertex_count += model.vertex_count;
        face_count += model.face_count;
    }
    glyph_font.ready = true;
}

struct GameTextEntry
{
    uint32 original_address;
    const char *text;
};

#include "game_text_strings.inc"

const uint8 *GameTextCatalog::Lookup(uint32 token)
{
    if (token >= sizeof(game_text_entries) / sizeof(game_text_entries[0]))
        return 0;
    return (const uint8 *)game_text_entries[token].text;
}

uint32 GameTextCatalog::OriginalAddress(uint32 token)
{
    FUNCTION_MARKER(0x80065d38, "SLUS_008.06");
    if (token >= sizeof(game_text_entries) / sizeof(game_text_entries[0]))
        return 0;
    return game_text_entries[token].original_address;
}

void GameProgress::ApplyHalfAmbientColor(void)
{
    FUNCTION_MARKER(0x8002b484, "SLUS_008.06");
    uint32 packed = this->ambient_color;
    uint32 red = packed & 0xff;
    uint32 green = (packed >> 8) & 0xff;
    uint32 blue = (packed >> 16) & 0xff;
    SetBackColor(red >> 1, green >> 1, blue >> 1);
}
