#include <stdio.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"

#include "font_tables.inc"

typedef char GlyphTriangleSizeCheck[sizeof(POLY_G3) == 28 && sizeof(POLY_FT3) == 32 ? 1 : -1];

struct LargeGlyph
{
    uint8 first;
    uint8 second;
    sint16 offset;
};

static const LargeGlyph large_glyphs[26] = {
    { 99, 44, 5 },
    { 117, 58, -18 },
    { 101, 39, -18 },
    { 97, 94, -18 },
    { 97, 58, -18 },
    { 97, 96, -18 },
    { 66, 255, 0 },
    { 101, 94, -18 },
    { 101, 58, -18 },
    { 101, 96, -18 },
    { 105, 58, -18 },
    { 105, 94, -18 },
    { 105, 96, -18 },
    { 111, 94, -18 },
    { 111, 58, -18 },
    { 111, 96, -18 },
    { 117, 94, -18 },
    { 117, 96, -18 },
    { 121, 58, -18 },
    { 97, 39, -18 },
    { 105, 39, -18 },
    { 111, 39, -18 },
    { 117, 39, -18 },
    { 110, 126, -18 },
    { 81, 255, 0 },
    { 69, 255, 0 },
};

GameTextState game_text_state;

void GameTextState::Clear()
{
    font_resource_address = 0;
    render_mode = 1;
    normal_x = 0;
    normal_y = 0;
    large_x = 0;
    large_y = 0;
    preserve_indent = 0;
    alternate_height = 0;
    command_count = 0;
    saved_command_count = 0;
    texture_page = 0;
    palette = 0;
    texture_origin[0] = 0;
    texture_origin[1] = 0;
    texture_width = 0;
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

static uint32 MapFontCharacter(uint32 character)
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
    case '!': return 0x25;
    case '/': return 0x26;
    case '-': return 0x27;
    case '"': return 0x28;
    case '%': return 0x29;
    case ':': return 0x2a;
    case '(': return 0x2b;
    case ')': return 0x2c;
    case '+': return 0x2d;
    case '=': return 0x2e;
    case '*': return 0x2f;
    case '?': return 0x30;
    case '~': return 0x31;
    case ',': return 0x32;
    case '\'': return 0x33;
    default: return 0x24;
    }
}

uint32 MeasureCharacterAdvance(uint32 mode, uint32 character, uint32 default_width, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x80022eb4, "SLUS_008.06");
    if (operands != 0)
        operands->first_glyph = character;
    if (mode != 0)
        return default_width;
    character &= 0xff;
    if (character == 0x20)
        return default_width;
    uint32 glyph = MapFontCharacter(character);
    if (glyph == 0xffffffff)
        return default_width;
    const uint8 *mapping = g3_font_mapping[glyph];
    uint32 second = mapping[1];
    sint32 first = (sint8)mapping[0];
    uint32 third = mapping[2];
    if (operands != 0)
    {
        operands->second_glyph = second;
        operands->third_glyph = third;
    }
    sint32 first_width = 8;
    if (first >= 0)
        first_width = (sint8)g3_font_metrics[first][2];
    if (operands != 0)
        operands->first_glyph = (uint32)first_width;
    sint32 second_index = (sint8)second;
    sint32 second_width = first_width;
    if (second_index >= 0)
        second_width = (sint8)g3_font_metrics[second_index][2];
    sint32 third_index = (sint8)third;
    sint32 third_width = first_width;
    if (third_index >= 0)
        third_width = (sint8)g3_font_metrics[third_index][2];
    sint32 widest = first_width;
    if (second_width > widest)
        widest = second_width;
    if (third_width > widest)
        widest = third_width;
    return (uint32)(widest + 1);
}

uint32 MeasureTextWidth(const uint8 *text, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x80022fd0, "SLUS_008.06");
    uint32 character = *text;
    uint32 width = 0;
    while (character != 0)
    {
        character = *text;
        if (operands != 0)
            operands->second_glyph = 8;
        uint32 advance = MeasureCharacterAdvance(0, character, 8, operands);
        ++text;
        character = *text;
        width += advance;
    }
    return width;
}

static uint32 HandleTextLineBreak(uint32 character, uint32 *x_pointer, uint32 *y_pointer, uint32 reset_x, uint32 line_height)
{
    FUNCTION_MARKER(0x80022e60, "SLUS_008.06");
    if ((character & 0x7f) != 0x0a)
        return 0;
    *x_pointer = reset_x;
    uint32 y = *y_pointer;
    *y_pointer = y + line_height;
    return 1;
}

static uint32 G3TextCharacter(const uint8 *native_text, uint32 native_offset, uint32 native_length, uint32 text, uint32 ahead)
{
    if (native_text != 0 && (native_length == 0 || (native_offset < native_length && ahead < native_length - native_offset)))
        return native_text[native_offset + ahead];
    return r_u8(text + ahead);
}

static void G3TextProcess(uint32 text, const uint8 *native_text, uint32 mode, uint32 arguments, uint32 incoming_third_glyph, uint32 guest_stack, G3TextMeasureOperands *operands, uint32 native_length = 0, const uint8 *native_argument = 0, const uint32 *numbers = 0)
{
    if (operands != 0)
    {
        operands->first_glyph = mode;
        operands->second_glyph = arguments;
        operands->third_glyph = incoming_third_glyph;
    }
    uint32 native_offset = 0;
    uint32 line_reset = 0;
    uint32 color = 0;
    uint32 flags = 0;
    (void)guest_stack;
    if (text == 0 && native_text == 0)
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
        x_pointer = &game_text_state.large_x;
        y_pointer = &game_text_state.large_y;
        uint32 saved_mode = game_text_state.render_mode;
        uint32 reset_x = *x_pointer;
        flags = saved_mode == 0 ? 1 : 3;
        line_reset = reset_x;
    }
    else
    {
        default_width = 8;
        sint32 alternate_height = (sint16)game_text_state.alternate_height;
        line_height = alternate_height == 0 ? 0x0c : 0x12;
        x_pointer = &game_text_state.normal_x;
        y_pointer = &game_text_state.normal_y;
        uint32 reset_x = *x_pointer;
        initial_x = reset_x;
        line_reset = reset_x;
    }
    if (operands != 0)
    {
        operands->first_glyph = line_height;
        operands->second_glyph = default_width;
        if (mode == 0)
            operands->third_glyph = initial_x;
    }
    uint32 character = G3TextCharacter(native_text, native_offset, native_length, text, 0);
    if (character == 0)
        return;

    do
    {
        switch (character)
        {
        case '%':
        {
            if (operands != 0)
                operands->first_glyph = 0x8009d650;
            ++text;
            if (native_text != 0) ++native_offset;
            uint32 specifier = G3TextCharacter(native_text, native_offset, native_length, text, 0);
            if (specifier == 's')
            {
                arguments += 4;
                uint32 string = r_u32(arguments - 4);
                uint32 string_offset = 0;
                uint32 next = native_argument != 0 ? native_argument[string_offset] : r_u8(string);
                while (next != 0)
                {
                    uint32 current_mode = mode;
                    uint32 handled = 0;
                    if (current_mode != 0)
                    {
                        next = native_argument != 0 ? native_argument[string_offset] : r_u8(string);
                        uint32 reset_x = line_reset;
                        uint32 height = line_height;

                        handled = HandleTextLineBreak(next, x_pointer, y_pointer, reset_x, height);
                        if (operands != 0)
                            operands->third_glyph = reset_x;
                    }
                    if (handled == 0)
                    {
                        next = native_argument != 0 ? native_argument[string_offset] : r_u8(string);

                        uint32 x = *x_pointer;
                        uint32 y = *y_pointer;
                        game_text_state.Enqueue(next, x, y, color & 0xff, flags);
                        if (operands != 0)
                            operands->third_glyph = color & 0xff;
                    }
                    current_mode = mode;
                    next = native_argument != 0 ? native_argument[string_offset] : r_u8(string);
                    if (operands != 0)
                        operands->second_glyph = default_width;
                    uint32 advance = MeasureCharacterAdvance(current_mode, next, default_width, operands);
                    uint32 x = *x_pointer;
                    ++string;
                    ++string_offset;
                    *x_pointer = x + advance;
                    next = native_argument != 0 ? native_argument[string_offset] : r_u8(string);
                }
                native_argument = 0;
            }
            else if (specifier == 'd' || specifier == 'x')
            {
                uint32 format = specifier == 'd' ? 0x8009d650 : 0x8009d654;
                if (operands != 0)
                    operands->first_glyph = format;
                arguments += 4;
                uint32 value = numbers != 0 ? *numbers++ : r_u32(arguments - 4);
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
                    game_text_state.Enqueue(next, x, y, color & 0xff, flags);
                    if (operands != 0)
                        operands->third_glyph = color & 0xff;
                    uint32 current_mode = mode;
                    next = (uint8)*string;
                    if (operands != 0)
                        operands->second_glyph = default_width;
                    uint32 advance = MeasureCharacterAdvance(current_mode, next, default_width, operands);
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
                game_text_state.Enqueue(0x25, x, y, color & 0xff, flags);
                if (operands != 0)
                    operands->third_glyph = color & 0xff;
                uint32 current_mode = mode;
                uint32 current = G3TextCharacter(native_text, native_offset, native_length, text, 0);
                if (operands != 0)
                    operands->second_glyph = default_width;
                uint32 advance = MeasureCharacterAdvance(current_mode, current, default_width, operands);
                x = *x_pointer;
                *x_pointer = x + advance;
            }
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        case 0x0a:
        {
            sint32 preserve_indent = (sint16)game_text_state.preserve_indent;
            if (preserve_indent != 0)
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
            if (native_text != 0) ++native_offset;
            break;
        }
        case '@':
        {
            uint32 rows = G3TextCharacter(native_text, native_offset, native_length, text, 1);
            uint32 columns = G3TextCharacter(native_text, native_offset, native_length, text, 2);
            uint32 current = G3TextCharacter(native_text, native_offset, native_length, text, 0);

            uint32 x = *x_pointer;
            uint32 y = *y_pointer;
            rows -= 0x40;
            columns -= 0x40;
            game_text_state.Enqueue(current, x, y, 0, flags);
            current = G3TextCharacter(native_text, native_offset, native_length, text, 0);
            text += 2;
            if (native_text != 0) native_offset += 2;

            game_text_state.Enqueue(current, columns & 0xff, rows & 0xff, 0, flags);
            if (operands != 0)
            {
                operands->first_glyph = columns & 0xff;
                operands->second_glyph = rows & 0xff;
                operands->third_glyph = 0;
            }
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        case '#':
        {
            uint32 digit = G3TextCharacter(native_text, native_offset, native_length, text, 1);
            ++text;
            if (native_text != 0) ++native_offset;
            color = digit - 0x30;
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        case '$':
        {
            uint32 current_mode = mode;
            if (current_mode != 0)
            {
                line_reset = 0x28;
                *x_pointer = 0x28;
                *y_pointer = 0x1e;
                G3Function80021AAC();
                if (operands != 0)
                {
                    operands->first_glyph = 0x140;
                    operands->second_glyph = 0;
                    operands->third_glyph = 0;
                }
            }
            else
            {
                line_reset = 0x0a;
                *x_pointer = 0x0a;
                *y_pointer = 0x10;
            }
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        case ' ':
        case '_':
        case 9:
        {
            uint32 current = character;
            if (character != 9)
                current = G3TextCharacter(native_text, native_offset, native_length, text, 0);
            uint32 x = *x_pointer;
            uint32 advance = (current == 9 ? default_width << 2 : default_width);
            *x_pointer = x + advance;
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        default:
        {
            uint32 current = G3TextCharacter(native_text, native_offset, native_length, text, 0);

            uint32 x = *x_pointer;
            uint32 y = *y_pointer;
            game_text_state.Enqueue(current, x, y, color & 0xff, flags);
            if (operands != 0)
                operands->third_glyph = color & 0xff;
            uint32 current_mode = mode;
            current = G3TextCharacter(native_text, native_offset, native_length, text, 0);
            if (operands != 0)
                operands->second_glyph = default_width;
            uint32 advance = MeasureCharacterAdvance(current_mode, current, default_width, operands);
            x = *x_pointer;
            *x_pointer = x + advance;
            ++text;
            if (native_text != 0) ++native_offset;
            break;
        }
        }
        character = G3TextCharacter(native_text, native_offset, native_length, text, 0);
    } while (character != 0);
}

void G3Function80023030(const uint8 *text, uint32 text_address, uint32 mode, uint32 arguments, uint32 incoming_third_glyph, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x80023030, "SLUS_008.06");
    G3TextProcess(text_address, text, mode, arguments, incoming_third_glyph, guest_stack, operands);
}

void PrintDiagnostic(const char *text, G3TextMeasureOperands &operands)
{
    const uint32 numbers[3] = { operands.first_glyph, operands.second_glyph, operands.third_glyph };
    G3TextProcess(0, (const uint8 *)text, 0, 0, operands.third_glyph, 0, &operands, 0, 0, numbers);
}

void G3TextPrintNarrowNative(const uint8 *text, uint32 native_length, uint32 original_address, uint32 argument_1, uint32 argument_2, uint32 argument_3, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    w_u32(guest_stack, original_address);
    w_u32(guest_stack + 4, argument_1);
    w_u32(guest_stack + 8, argument_2);
    w_u32(guest_stack + 0x0c, argument_3);
    uint32 frame = guest_stack - 0x18;
    w_u32(frame + 0x18, original_address);
    G3TextProcess(original_address, text, 0, frame + 0x1c, argument_3, frame, operands, native_length);
}

void G3TextPrintWideNative(const uint8 *text, uint32 original_address, uint32 argument_1, uint32 argument_2, uint32 argument_3, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    w_u32(guest_stack, original_address);
    w_u32(guest_stack + 4, argument_1);
    w_u32(guest_stack + 8, argument_2);
    w_u32(guest_stack + 0x0c, argument_3);
    uint32 frame = guest_stack - 0x18;
    w_u32(frame + 0x18, original_address);
    G3TextProcess(original_address, text, 1, frame + 0x1c, argument_3, frame, operands);
}

void G3TextPrintWideNativeString(const uint8 *text, uint32 original_address, const uint8 *string, uint32 string_address, uint32 argument_2, uint32 argument_3, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    w_u32(guest_stack, original_address);
    w_u32(guest_stack + 4, string_address);
    w_u32(guest_stack + 8, argument_2);
    w_u32(guest_stack + 0x0c, argument_3);
    uint32 frame = guest_stack - 0x18;
    w_u32(frame + 0x18, original_address);
    G3TextProcess(original_address, text, 1, frame + 0x1c, argument_3, frame, operands, 0, string);
}

void G3Function80020CBC(const uint8 *text, uint32 text_address, uint32 argument_1, uint32 argument_2, uint32 argument_3, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x80020cbc, "SLUS_008.06");
    w_u32(guest_stack, text_address);
    w_u32(guest_stack + 4, argument_1);
    w_u32(guest_stack + 8, argument_2);
    w_u32(guest_stack + 0x0c, argument_3);
    uint32 frame = guest_stack - 0x18;
    w_u32(frame + 0x18, text_address);
    G3Function80023030(text, text_address, 0, frame + 0x1c, argument_3, frame, operands);
}

typedef char GlyphQuadSizeCheck[sizeof(POLY_FT4) == 40 ? 1 : -1];

static uint32 DrawTextRectangle(uint32 x, uint32 y, uint32 mode)
{
    FUNCTION_MARKER(0x800213a8, "SLUS_008.06");
    uint32 texture_x = (uint32)(sint32)(sint16)game_text_state.texture_origin[0];
    uint32 texture_y = (uint32)(sint32)(sint16)game_text_state.texture_origin[1];
    texture_x += 0x0d;
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 limit = r_u32(buffer + 8);
    uint32 packet = r_u32(buffer + 4);
    texture_y += 2;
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
        sint32 alternate_height = (sint16)game_text_state.alternate_height;
        vertical_scale = alternate_height == 0 ? 0x0c : 0x12;
    }
    uint32 width = (y & 0xff) * horizontal_scale;
    POLY_FT4 *quad = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
    ((uint8 *)&quad->tag)[3] = 9;
    quad->rgbc.code = 0x2f;
    uint32 rows = (uint32)((sint32)y >> 8);
    quad->p[0].uv.u = (uint8)(texture_x);
    quad->p[0].uv.v = (uint8)(texture_y);
    quad->p[1].uv.u = (uint8)(texture_x);
    quad->p[1].uv.v = (uint8)(texture_y);
    quad->p[2].uv.u = (uint8)(texture_x);
    quad->p[2].uv.v = (uint8)(texture_y);
    quad->p[3].uv.u = (uint8)(texture_x);
    quad->p[3].uv.v = (uint8)(texture_y);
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
    uint32 texture_page = game_text_state.texture_page;
    quad->p[1].attr = (uint16)(texture_page);
    uint32 palette = game_text_state.palette;
    quad->p[0].attr = (uint16)(palette);
    uint32 tag = r_u32(order_table);
    quad->tag = (tag & 0x00ffffff) | 0x09000000;
    w_u32(order_table, packet & 0x00ffffff);
    buffer = game_progress.frame_buffers.active_packets;
    w_u32(buffer + 4, packet + sizeof(POLY_FT4));
    return buffer;
}

static uint32 DrawFontGlyph(uint32 glyph, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80020fcc, "SLUS_008.06");
    const uint8 *metric = g3_font_metrics[glyph];
    uint32 glyph_u = metric[0];
    uint32 texture_u = game_text_state.texture_origin[0];
    uint32 glyph_v = metric[1];
    sint32 width = (sint8)metric[2];
    sint32 height = (sint8)metric[3];
    uint32 u = (uint32)(sint32)(sint8)glyph_u + texture_u;
    if (width < 0)
        width = -width;
    if (height < 0)
        height = -height;
    uint32 texture_v = game_text_state.texture_origin[1];
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 v = (uint32)(sint32)(sint8)glyph_v + texture_v;
    uint32 packet = r_u32(buffer + 4);
    POLY_FT4 *quad = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
    ((uint8 *)&quad->tag)[3] = 9;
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
    uint32 texture_page = game_text_state.texture_page;
    quad->p[1].attr = (uint16)(texture_page);
    uint32 palette = game_text_state.palette;
    quad->p[0].attr = (uint16)(palette);
    uint32 tag = r_u32(order_table);
    quad->tag = (tag & 0x00ffffff) | 0x09000000;
    w_u32(order_table, packet & 0x00ffffff);
    buffer = game_progress.frame_buffers.active_packets;
    w_u32(buffer + 4, packet + sizeof(POLY_FT4));
    return buffer;
}

uint32 DrawFontCharacter(uint32 character, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x800210f4, "SLUS_008.06");
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 limit = r_u32(buffer + 8);
    uint32 packet = r_u32(buffer + 4);
    if (limit - 0x30 < packet)
        return 1;
    uint32 mapped = MapFontCharacter(character & 0xff);
    const uint8 *mapping = g3_font_mapping[mapped];
    uint32 second_raw = mapping[1];
    uint32 third_raw = mapping[2];
    sint32 first_index = (sint8)mapping[0];
    uint32 first_raw = mapping[0];
    sint32 first_width = 8;
    if (first_index >= 0)
    {
        first_width = (sint8)g3_font_metrics[first_index][2];
        if (first_width < 0)
            first_width = -first_width;
    }
    sint32 second_index = (sint8)second_raw;
    sint32 second_width = first_width;
    if (second_index >= 0)
    {
        second_width = (sint8)g3_font_metrics[second_index][2];
        if (second_width < 0)
            second_width = -second_width;
    }
    sint32 third_index = (sint8)third_raw;
    sint32 third_width = first_width;
    if (third_index >= 0)
    {
        third_width = (sint8)g3_font_metrics[third_index][2];
        if (third_width < 0)
            third_width = -third_width;
    }
    sint32 widest = first_width;
    if (second_width > widest)
        widest = second_width;
    if (third_width > widest)
        widest = third_width;
    first_index = (sint8)first_raw;
    sint32 first_height = 0x0c;
    if (first_index >= 0)
    {
        first_height = (sint8)g3_font_metrics[first_index][3];
        if (first_height < 0)
            first_height = -first_height;
    }
    if (first_index >= 0)
        DrawFontGlyph((uint32)first_index, x + ((uint32)(widest - first_width) >> 1), y);
    uint32 second_x;
    if ((character & 0xff) == 0x71)
    {
        uint32 metric_raw = g3_font_metrics[second_index][2];
        sint32 metric = (sint8)metric_raw;
        sint32 half = (metric + (metric < 0 ? 1 : 0)) >> 1;
        second_x = x + (uint32)widest - (uint32)half - 2;
    }
    else
        second_x = x + ((uint32)(widest - second_width) >> 1);
    uint32 second_y = y;
    if ((character & 0xff) == 0x41)
        second_y += 2;
    if ((character & 0xff) == 0x27)
        y += 3;
    if (second_index >= 0)
        DrawFontGlyph((uint32)second_index, second_x, second_y);
    if (third_index >= 0)
        return DrawFontGlyph((uint32)third_index, x + ((uint32)(widest - third_width) >> 1), y - (uint32)first_height - 1);
    return third_raw << 24;
}

static uint32 DrawGlyphFaces(uint32 primitives, uint32 buffer, uint32 object, uint32 order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80021acc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    uint32 packet = r_u32(buffer + 4);
    uint32 first_index = (uint32)(sint32)r_s16(primitives + 4);
    const uint32 glyph_color = 0x20007af8;
    uint32 list = r_u32(object + 0x14);
    uint32 vertices = r_u32(object + 8);
    uint32 cursor = list + (((first_index << 1) + first_index) << 2);
    uint32 last_index = (uint32)(sint32)r_s16(primitives + 6);
    uint32 game = game_progress.game_root_address;
    uint32 last = list + (((last_index << 1) + last_index) << 2);
    uint32 game_flags = game_progress.game_flags;
    bool textured = false;
    uint32 environment_index = 0;
    if ((game_flags & 0x8000) == 0 && game_text_state.render_mode != 0)
    {
        uint32 level = r_u32(game + 0x48);
        sint32 count = r_s32(level + 0xf8);
        if (count >= 2)
        {
            environment_index = 2;
            textured = true;
        }
        else if (count > 0)
        {
            environment_index = 1;
            textured = true;
        }
    }
    uint32 descriptor = 0;
    uint32 scale = 0;
    uint32 weight = 0;
    uint32 inverse_weight = 0;
    uint32 half_width = 0;
    uint32 half_height = 0;
    uint32 center_x = 0;
    uint32 center_y = 0;
    if (textured)
    {
        game = game_progress.game_root_address;
        uint32 level = r_u32(game + 0x48);
        uint32 environments = r_u32(level + 0xf4);
        descriptor = environments + (((environment_index << 2) + environment_index) << 2);
        scale = (uint32)(sint32)r_s16(descriptor + 0x12);
        weight = (uint32)(sint32)r_s16(descriptor + 0x10);
        uint32 right = r_u8(descriptor + 4);
        uint32 left = r_u8(descriptor);
        uint32 top = r_u8(descriptor + 1);
        inverse_weight = 0x1000 - weight;
        uint32 width = right - left + 1;
        half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
        uint32 bottom = r_u8(descriptor + 5);
        center_x = left + half_width;
        uint32 height = bottom - top + 1;
        half_height = (uint32)((sint32)(height + (height >> 31)) >> 1);
        center_y = top + half_height;
    }
    if (last < cursor)
        return packet;
    uint32 indices = cursor + 4;
    do
    {
        uint32 limit = r_u32(buffer + 8);
        if (limit - 0xc0 < packet)
            return packet;
        uint32 first = r_u16(cursor);
        uint32 second = r_u16(indices - 2);
        uint32 third = r_u16(indices);
        uint32 positions[3] = { vertices + (first << 3), vertices + (second << 3), vertices + (third << 3) };
        for (uint32 vertex = 0; vertex < 3; ++vertex)
        {
            uint32 packed_xy = r_u32(positions[vertex]);
            xport_gte_write_data(vertex << 1, packed_xy);
            uint32 packed_z = r_u32(positions[vertex] + 4);
            xport_gte_write_data((vertex << 1) + 1, packed_z);
        }
        xport_gte_execute(0x280030);
        xport_gte_execute(0x1400006);
        sint32 orientation = (sint32)xport_gte_read_data(24);
        if (orientation < 0)
        {
            if (textured)
            {
                POLY_FT3 *triangle = (POLY_FT3 *)psx_addr(packet, sizeof(POLY_FT3));
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                triangle->rgbc.rgbc = 0x24808080;
                uint16 normals[3][3];
                uint32 transformed[3][3];
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    for (uint32 component = 0; component < 3; ++component)
                    {
                        uint32 index_address = vertex == 0 ? cursor : indices + ((vertex - 1) << 1) - 2;
                        uint32 index = r_u16(index_address);
                        uint32 normal_index = r_u16(vertices + (index << 3) + 6);
                        uint32 normal_address = 0x80098838 + (normal_index << 3) + (component << 1);
                        uint32 normal = normal_index < 244 ? (uint32)(sint32)g3_normal_vectors[normal_index][component] : (uint32)(sint32)r_s16(normal_address);
                        uint32 first_product = weight * normal;
                        uint32 material_index = r_u8(indices + 2);
                        uint32 material_address = 0x80098838 + (material_index << 3) + (component << 1);
                        uint32 material = material_index < 244 ? (uint32)(sint32)g3_normal_vectors[material_index][component] : (uint32)(sint32)r_s16(material_address);
                        uint32 mixed = first_product + inverse_weight * material;
                        if ((sint32)mixed < 0)
                            mixed += 0x0fff;
                        uint32 value = (uint32)((sint32)mixed >> 12);
                        normals[vertex][component] = (uint16)value;
                    }
                }
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    uint32 packed_xy = normals[vertex][0] | ((uint32)normals[vertex][1] << 16);
                    xport_gte_write_data(0, packed_xy);
                    uint32 padding = r_u16(frame + 0x36 + (vertex << 3));
                    uint32 packed_z = normals[vertex][2] | (padding << 16);
                    xport_gte_write_data(1, packed_z);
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
                uint32 palette = r_u16(descriptor + 2);
                triangle->p[0].attr = (uint16)palette;
                uint32 texture_page = r_u16(descriptor + 6);
                ((uint8 *)&triangle->tag)[3] = 7;
                triangle->rgbc.code = 0x24;
                triangle->p[1].attr = (uint16)texture_page;
                uint32 tag = r_u32(order_table);
                triangle->tag = (tag & 0x00ffffff) | 0x07000000;
                w_u32(order_table, packet & 0x00ffffff);
                uint32 count = r_u32(buffer);
                packet += 0x20;
                w_u32(buffer, count + 1);
            }
            else
            {
                POLY_G3 *triangle = (POLY_G3 *)psx_addr(packet, sizeof(POLY_G3));
                triangle->p[0].xy.xy = xport_gte_read_data(12);
                triangle->p[1].xy.xy = xport_gte_read_data(13);
                triangle->p[2].xy.xy = xport_gte_read_data(14);
                first = r_u16(cursor);
                uint32 first_normal = r_u16(vertices + (first << 3) + 6);
                second = r_u16(indices - 2);
                uint32 second_normal = r_u16(vertices + (second << 3) + 6);
                third = r_u16(indices);
                uint32 third_normal = r_u16(vertices + (third << 3) + 6);
                uint32 normals[3] = { 0x80098838 + (first_normal << 3), 0x80098838 + (second_normal << 3), 0x80098838 + (third_normal << 3) };
                uint32 normal_indices[3] = { first_normal, second_normal, third_normal };
                for (uint32 vertex = 0; vertex < 3; ++vertex)
                {
                    uint32 normal_index = normal_indices[vertex];
                    uint32 packed_xy = normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index]) : r_u32(normals[vertex]);
                    xport_gte_write_data(vertex << 1, packed_xy);
                    uint32 packed_z = normal_index < 244 ? ReadLe32((const uint8 *)g3_normal_vectors[normal_index] + 4) : r_u32(normals[vertex] + 4);
                    xport_gte_write_data((vertex << 1) + 1, packed_z);
                }
                xport_gte_write_data(6, glyph_color);
                xport_gte_write_data(8, 0);
                xport_gte_execute(0x0f80416);
                triangle->p[0].rgbc.rgbc = xport_gte_read_data(20);
                triangle->p[1].rgbc.rgbc = xport_gte_read_data(21);
                triangle->p[2].rgbc.rgbc = xport_gte_read_data(22);
                ((uint8 *)&triangle->tag)[3] = 6;
                triangle->p[0].rgbc.code = 0x30;
                uint32 tag = r_u32(order_table);
                triangle->tag = (tag & 0x00ffffff) | 0x06000000;
                w_u32(order_table, packet & 0x00ffffff);
                uint32 count = r_u32(buffer);
                packet += 0x1c;
                w_u32(buffer, count + 1);
            }
        }
        cursor += 0x0c;
        indices += 0x0c;
    } while (last >= cursor);
    return packet;
}

static uint32 DrawLargeGlyph(uint32 character, uint32 x, uint32 y, uint32 color, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80022408, "SLUS_008.06");
    uint32 frame = guest_stack - 0x128;
    uint32 object = 0;
    bool bounce = false;
    static const uint8 bounce_offsets[5] = { 4, 2, 1, 1, 0 };
    uint32 font = game_text_state.font_resource_address;
    uint32 angles = r_u32(font + 0x1c);
    if (angles == 0)
        return font;
    MATRIX screen_transform;
    WriteLe16((uint8 *)&screen_transform + 10, 0xf000);
    WriteLe16((uint8 *)&screen_transform + 0, 0x1000);
    WriteLe16((uint8 *)&screen_transform + 0, 0x1999);
    WriteLe16((uint8 *)&screen_transform + 2, 0);
    WriteLe16((uint8 *)&screen_transform + 4, 0);
    WriteLe16((uint8 *)&screen_transform + 6, 0);
    WriteLe16((uint8 *)&screen_transform + 8, 0);
    WriteLe16((uint8 *)&screen_transform + 12, 0);
    WriteLe16((uint8 *)&screen_transform + 14, 0x1000);
    WriteLe16((uint8 *)&screen_transform + 16, 0);
    WriteLe32((uint8 *)&screen_transform + 20, 0);
    WriteLe32((uint8 *)&screen_transform + 24, 0);
    WriteLe32((uint8 *)&screen_transform + 28, 0);
    WriteLe16((uint8 *)&screen_transform + 2, 0);
    WriteLe16((uint8 *)&screen_transform + 4, 0);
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
        case '!': glyph = 0x24; break;
        case ',': glyph = 0x25; break;
        case '*':
        case '+': glyph = 0x27; break;
        case '?': glyph = 0x28; break;
        case ':': glyph = 0x29; break;
        case '^': glyph = 0x2a; break;
        case '\'': glyph = 0x2b; break;
        case '`': glyph = 0x2c; break;
        case '~': glyph = 0x2d; break;
        case 'Q': glyph = 0x2e; break;
        case 'E': glyph = 0x2f; break;
        case 'B':
#ifndef NDEBUG
            fputs("B used in 3D String!\n", stdout);
#endif
            glyph = 0x26;
            break;
        default: glyph = 0x26; break;
        }
    }
    uint8 rotation[6];
    WriteLe16(rotation, 0);
    uint32 angle = r_u16(angles + (glyph << 1));
    WriteLe16(rotation + 4, 0);
    WriteLe16(rotation + 2, angle);
    if (character == 0x2d)
    {
        glyph = 1;
        WriteLe16(rotation + 2, 0x400);
        WriteLe16(rotation + 4, 0);
    }
    uint32 frames = game_progress.render_frames;
    uint32 phase = frames + (uint32)((sint32)y >> 1);
    uint32 phase_index = phase & 0x7f;
    color &= 0xff;
    if (color == 1)
    {
        WriteLe16(rotation + 0, 0xff9c);
        uint32 step = (phase_index << 5) & 0x7ff;
        angle = ReadLe16(rotation + 2);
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
        WriteLe16(rotation + 2, angle);
        bounce = true;
    }
    else if (color == 2)
    {
        uint32 oscillation = phase_index << 7;
        uint32 cosine = G3Function8005B470(oscillation);
        uint32 scaled = cosine * 150;
        uint32 old_angle = ReadLe16(rotation + 0);
        WriteLe16(rotation + 0, old_angle + (uint32)((sint32)scaled >> 12));
        uint32 sine = G3Function8005B590(oscillation);
        scaled = sine * 150;
        old_angle = ReadLe16(rotation + 2);
        WriteLe16(rotation + 2, old_angle + (uint32)((sint32)scaled >> 12));
    }
    else
        WriteLe16(rotation + 0, 0xff9c);
    uint32 half_phase = (uint32)((sint32)phase >> 1);
    if (bounce)
    {
        uint32 index = (half_phase & 4) != 0 ? 8 - (half_phase & 7) : half_phase & 7;
        uint32 offset = bounce_offsets[index];
        y += offset;
    }
    MATRIX placement;
    SetIdentityRotation((uint8 *)&placement);
    uint32 depth = game_text_state.large_depth;
    WriteLe32((uint8 *)&placement + 20, x - 0x100);
    WriteLe32((uint8 *)&placement + 24, y - 0x78);
    WriteLe32((uint8 *)&placement + 28, depth);
    for (uint32 index = 0; index < 3; ++index)
    {
        uint8 *address = (uint8 *)&placement + 20 + (index << 2);
        uint32 value = ReadLe32(address);
        WriteLe32(address, value * 5);
    }
    MATRIX glyph_matrix;
    MATRIX intermediate;
    WriteLe32((uint8 *)&glyph_matrix + 28, 0);
    WriteLe32((uint8 *)&glyph_matrix + 24, 0);
    WriteLe32((uint8 *)&glyph_matrix + 20, 0);
    WriteLe16((uint8 *)&glyph_matrix + 18, r_u16(frame + 0x8a));
    BuildRotationMatrix(rotation, (uint8 *)&glyph_matrix);
    uint32 rotation_0 = ReadLe32((const uint8 *)&glyph_matrix);
    uint32 rotation_1 = ReadLe32((const uint8 *)&glyph_matrix + 4);
    uint32 rotation_2 = ReadLe32((const uint8 *)&glyph_matrix + 8);
    uint32 rotation_3 = ReadLe32((const uint8 *)&glyph_matrix + 12);
    uint32 rotation_4 = ReadLe32((const uint8 *)&glyph_matrix + 16);
    MATRIX glyph_light;
    WriteLe32((uint8 *)&glyph_light, rotation_0);
    WriteLe32((uint8 *)&glyph_light + 4, rotation_1);
    WriteLe32((uint8 *)&glyph_light + 8, rotation_2);
    WriteLe32((uint8 *)&glyph_light + 12, rotation_3);
    WriteLe32((uint8 *)&glyph_light + 16, rotation_4);
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        MATRIX *matrix = pass == 0 ? &screen_transform : &placement;
        uint8 *input = (uint8 *)(pass == 0 ? &glyph_matrix : &intermediate);
        uint8 *output = (uint8 *)(pass == 0 ? &intermediate : &glyph_matrix);
        WriteLe16((uint8 *)matrix + 18, r_u16(frame + (pass == 0 ? 0x2a : 0xaa)));
        SetRotMatrix(matrix);
        for (uint32 column = 0; column < 3; ++column)
        {
            uint32 offset = column << 1;
            uint32 first = ReadLe16(input + offset);
            uint32 second = ReadLe16(input + offset + 6);
            uint32 third = ReadLe16(input + offset + 0x0c);
            xport_gte_write_data(9, first);
            xport_gte_write_data(10, second);
            xport_gte_write_data(11, third);
            xport_gte_execute(0x49e012);
            first = xport_gte_read_data(9);
            second = xport_gte_read_data(10);
            third = xport_gte_read_data(11);
            WriteLe16(output + offset, first);
            WriteLe16(output + offset + 6, second);
            WriteLe16(output + offset + 0x0c, third);
        }
        SetTransMatrix(matrix);
        uint8 *vector = input + 20;
        uint8 *transformed = output + 20;
        uint32 vector_y = ReadLe16(vector + 4);
        uint32 vector_x = ReadLe16(vector);
        xport_gte_write_data(0, vector_x | (vector_y << 16));
        uint32 vector_z = ReadLe32(vector + 8);
        xport_gte_write_data(1, vector_z);
        xport_gte_execute(0x480012);
        WriteLe32(transformed, xport_gte_read_data(25));
        WriteLe32(transformed + 4, xport_gte_read_data(26));
        WriteLe32(transformed + 8, xport_gte_read_data(27));
    }
    uint32 result = glyph << 16;
    sint32 signed_glyph = (sint16)(glyph & 0xffff);
    if (signed_glyph >= 0)
    {
        font = game_text_state.font_resource_address;
        sint32 count = r_s16(font + 8);
        result = (uint32)signed_glyph << 2;
        if (signed_glyph < count)
        {
            uint32 table = r_u32(font + 0x0c);
            result += table;
            object = r_u32(result);
        }
    }
    if (object != 0)
    {
        MATRIX light_basis;
        WriteLe16((uint8 *)&light_basis + 2, 0xf6c4);
        WriteLe16((uint8 *)&light_basis + 12, 0xfc18);
        WriteLe16((uint8 *)&light_basis + 16, 0xf768);
        WriteLe16((uint8 *)&light_basis, 0x093c);
        WriteLe16((uint8 *)&light_basis + 4, 0x093c);
        WriteLe16((uint8 *)&light_basis + 6, 0);
        WriteLe16((uint8 *)&light_basis + 8, 0);
        WriteLe16((uint8 *)&light_basis + 10, 0);
        WriteLe16((uint8 *)&light_basis + 14, 0);
        MATRIX colors;
        for (uint32 index = 0; index < 9; ++index)
            WriteLe16((uint8 *)&colors + (index << 1), 0x0fff);
        WriteLe16((uint8 *)&light_basis + 18, r_u16(frame + 0xf2));
        MulMatrix0(&light_basis, &glyph_light, &glyph_light);
        SetLightMatrix(&glyph_light);
        WriteLe16((uint8 *)&colors + 18, r_u16(frame + 0xd2));
        SetColorMatrix(&colors);
        SetRotMatrix(&glyph_matrix);
        SetTransMatrix(&glyph_matrix);
        uint32 primitives = r_u32(object + 0x18);
        uint32 buffer = game_progress.frame_buffers.active_packets;
        uint32 order_table = game_progress.frame_buffers.active_order_table;
        result = DrawGlyphFaces(primitives, buffer, object, order_table, frame);
        buffer = game_progress.frame_buffers.active_packets;
        w_u32(buffer + 4, result);
    }
    return result;
}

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

void GameTextState::Render(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80022e00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    RenderLarge(frame);
    RenderNormal(frame);
    RestoreQueue();
}

void GameTextState::RestoreQueue(void)
{
    FUNCTION_MARKER(0x80022dec, "SLUS_008.06");
    uint32 saved_count = this->saved_command_count;
    this->command_count = saved_count;
}

uint32 GameTextState::RenderNormal(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80022be4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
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
                uint32 previous_y = (uint32)(sint32)(sint16)entry[-1].y;
                uint32 previous_x = (uint32)(sint32)(sint16)entry[-1].x;
                uint32 current_y = (uint32)(sint32)(sint16)entry->y;
                uint32 x = previous_x + (previous_y << 8);
                uint32 current_x = (uint32)(sint32)(sint16)entry->x;
                uint32 y = current_x + (current_y << 8);
                DrawTextRectangle(x, y, 0);
            }
            else if ((entry->flags & 1) == 0)
                DrawCommand(entry, frame);
        }
        --index;
        result = index << 3;
    } while ((sint32)index >= 0);
    return result;
}

void GameTextState::RenderLarge(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80022cac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 game = game_progress.game_root_address;
    uint32 configuration = r_u32(game + 0x4c);
    uint32 width = r_u32(configuration + 0x90);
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
                    DrawCommand(entry, frame);
                    entry->command = 0x20;
                }
            }
            ++entry;
            count = this->command_count;
            ++index;
        } while ((sint32)index < (sint32)count && index < 0x1ff);
    }
    game = game_progress.game_root_address;
    configuration = r_u32(game + 0x4c);
    width = r_u32(configuration + 0x90);
    if (width != 0x140)
        SetGeomScreen((sint32)width);
    G3Function8002B484();
}

uint32 GameTextState::DrawCommand(GameTextCommand *entry, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80020d2c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = entry->flags;
    uint32 character = entry->command;
    uint32 x = (uint32)(sint32)(sint16)entry->x;
    uint32 y = (uint32)(sint32)(sint16)entry->y;
    uint32 saved_mode = game_text_state.render_mode;
    if ((flags & 1) == 0 || game_text_state.font_resource_address == 0)
        return DrawFontCharacter(character, x, y);
    game_text_state.render_mode = (flags >> 1) & 1;
    uint32 letter = (character - 0x41) & 0xff;
    uint32 result;
    if (letter >= 0x1a)
    {
        uint32 color = entry->option;
        result = DrawLargeGlyph(character, x, y, color, frame);
    }
    else if (letter == 0)
    {
        uint32 glyph = large_glyphs[0].first;
        uint32 height = (uint32)(sint32)large_glyphs[0].offset;
        uint32 color = entry->option;
        DrawLargeGlyph(glyph, x, y - height, color, frame);
        glyph = large_glyphs[0].second;
        height = (uint32)(sint32)large_glyphs[0].offset;
        color = entry->option;
        result = DrawLargeGlyph(glyph, x, y + 0x0f - height, color, frame);
    }
    else
    {
        const LargeGlyph &mapping = large_glyphs[letter];
        uint32 glyph = mapping.first;
        uint32 color = entry->option;
        DrawLargeGlyph(glyph, x, y, color, frame);
        sint32 second_glyph = (sint8)mapping.second;
        if (second_glyph < 0)
            result = (uint32)second_glyph;
        else
        {
            glyph = mapping.second;
            uint32 height = (uint32)(sint32)mapping.offset;
            color = entry->option;
            result = DrawLargeGlyph(glyph, x, y + height, color, frame);
        }
    }
    game_text_state.render_mode = saved_mode;
    return result;
}
