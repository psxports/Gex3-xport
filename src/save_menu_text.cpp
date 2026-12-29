#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static uint32 RemoveColons(char *text)
{
    FUNCTION_MARKER(0x8006a72c, "SLUS_008.06");
    uint32 value = (uint8)*text;
    char *source = text;
    char *destination = text;
    while (value != 0)
    {
        value = (uint8)*source;
        if (value != 0x3a)
        {
            *destination = (char)value;
            ++destination;
        }
        ++source;
        value = (uint8)*source;
    }
    *destination = 0;
    return value;
}

static uint32 RemoveParentheticalText(char *text, char **text_end, char **src_end)
{
    FUNCTION_MARKER(0x8006a774, "SLUS_008.06");
    bool inside = false;
    char *destination = text;
    uint32 value = (uint8)*destination;
    char *source = destination;
    while (value != 0)
    {
        value = (uint8)*source;
        if (value == 0x28)
        {
            inside = true;
            if (text < destination && (uint8)destination[-1] == 0x20)
                --destination;
        }
        else if (value == 0x29)
        {
            inside = false;
        }
        else if (!inside)
        {
            *destination = (char)value;
            ++destination;
        }
        ++source;
        value = (uint8)*source;
    }
    *destination = 0;
    if (text_end != 0)
        *text_end = destination;
    if (src_end != 0)
        *src_end = source;
    return value;
}

uint32 SaveMenuLayout::QueueHeadingLine(uint32 y, const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x8006a6c4, "SLUS_008.06");
    TextFormatOperands measured;
    measured.fmt_arg0 = y;
    measured.fmt_arg1 = text_address;
    measured.fmt_arg2 = incoming_fmt_arg2;
    uint32 width = GameTextState::MeasureTextWidth(text, &measured);
    uint32 centered = (0x200 - width) << 15;
    uint32 x = (uint32)((sint32)centered >> 16);
    uint32 signed_y = (uint32)((sint32)(y << 16) >> 16);
    game_text_state.SetNormalPosition(x, signed_y);
    game_text_state.QueueNormalText(text, TextArguments(signed_y, measured.fmt_arg1, measured.fmt_arg2), operands);
    return width;
}

uint32 SaveMenuLayout::QueueWrappedRow(uint32 y, char *text, uint32 text_address, uint32 sel, uint32 size, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006a824, "SLUS_008.06");
    uint32 frame = guest_stack - 0x90;
    uint32 length = (uint32)strlen(text);
    if ((sint32)length > 16)
    {
        char *split = text + 16;
        while (text < split)
        {
            uint32 character = (uint8)*split;
            if (character == 0x20)
            {
                *split = 0;
                uint32 lines = QueueWrappedRow(y, text, text_address, sel, size, frame);
                ++split;
                uint32 remaining = QueueWrappedRow(y + 0x20, split, text_address + (uint32)(split - text), sel, size, frame);
                split[-1] = (char)character;
                return lines + remaining;
            }
            --split;
        }
    }
    game_text_state.QueueLargeDepth((uint32)(sint32)(sint16)size);
    char *native_text = text;
    char *native_text_end, *native_src_end;
    RemoveParentheticalText(native_text, &native_text_end, &native_src_end);
    uint32 text_end = text_address + (uint32)(native_text_end - native_text);
    uint32 src_end = text_address + (uint32)(native_src_end - native_text);
    length = (uint32)strlen(text);
    if (sel != 0)
    {
        char *highlighted = (char *)calloc((size_t)length + 36, 1);
        if (highlighted == 0)
            abort();
        highlighted[0] = '#';
        highlighted[1] = '2';
        memcpy(highlighted + 2, native_text, length + 1);
        uint32 width = (length - 1) * 42;
        uint32 centered = (uint32)((sint32)(0x200 - width) >> 1);
        uint32 signed_x = (uint32)(sint32)(sint16)centered;
        uint32 signed_y = (uint32)(sint32)(sint16)y;
        game_text_state.SetLargePosition(signed_x, signed_y);
        uint32 unused_fill_count = frame + 0x3b == 0 ? 33 : 0;
        game_text_state.QueueFormattedText((const uint8 *)highlighted, LargeText, TextArguments(signed_y, unused_fill_count, src_end), 0);
        free(highlighted);
    }
    else
    {
        game_text_state.SetRenderMode(0);
        game_text_state.QueueCenteredLargeText((const uint8 *)text, y, text_end, src_end, 0);
        game_text_state.SetRenderMode(1);
    }
    return 1;
}

uint32 SaveMenuLayout::DrawMenuHeadingLines(const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2)
{
    FUNCTION_MARKER(0x8006a9e4, "SLUS_008.06");
    TextFormatOperands operands;
    operands.fmt_arg2 = incoming_fmt_arg2;
    uint32 maximum = 0;
    uint32 line = 0;
    size_t bytes = strlen((const char *)text) + 1;
    char *buffer = (char *)malloc(bytes);
    if (buffer == 0)
        abort();
    memcpy(buffer, text, bytes);
    char *cur_text = buffer;
    for (;;)
    {
        uint32 terminator = (uint8)*cur_text;
        char *end = cur_text;
        while (terminator != 0 && terminator != 0xa)
        {
            ++end;
            terminator = (uint8)*end;
        }
        *end = 0;
        uint32 step = SaveMenuHeadingStep;
        uint32 advance = line * step;
        uint32 origin = SaveMenuHeadingY;
        uint32 width = QueueHeadingLine(origin + advance, (const uint8 *)cur_text, text_address + (uint32)(cur_text - buffer), operands.fmt_arg2, &operands);
        if ((sint32)maximum < (sint32)width)
            maximum = width;
        cur_text = end + 1;
        if (terminator == 0)
            break;
        *end = (char)terminator;
        ++line;
    }
    free(buffer);
    uint32 step = SaveMenuHeadingStep;
    FinishMenuHeading();
    return step;
}

uint32 SaveMenuLayout::DrawMenuHeading(const uint8 *text, uint32 text_address, uint32 incoming_fmt_arg2)
{
    FUNCTION_MARKER(0x8006aad4, "SLUS_008.06");
    return DrawMenuHeadingLines(text, text_address, incoming_fmt_arg2);
}

uint32 SaveMenuLayout::DrawMenuRowText(uint32 row_pos, const uint8 *text, uint32 sel, uint32 requested_scale, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006ab04, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    this->PageArgument();
    uint32 row_scale = 0x800;
    if ((sint32)requested_scale >= 0x800)
        row_scale = (sint32)requested_scale < 0x1001 ? requested_scale : 0x1000;
    uint32 shrink = ((row_scale - 0x800) << 4) - (row_scale - 0x800);
    shrink <<= 4;
    if ((sint32)shrink < 0)
        shrink += 0x7ff;
    uint32 size = 0x26c - (uint32)((sint32)shrink >> 11);
    uint32 spacing = SaveMenuRowSpacing;
    uint32 row_step = ((spacing << 1) + spacing) << 2;
    uint32 argument = this->PageArgument();
    uint32 product = row_pos * row_step;
    sint64 wide_product = (sint64)(sint32)product * 0x2aaaaaab;
    uint32 scaled = ((row_scale << 2) + row_scale) << 2;
    uint32 origin = SaveMenuRowOrigin;
    uint32 high = (uint32)((uint64)wide_product >> 32);
    uint32 quotient = (uint32)((sint32)high >> 1) - (uint32)((sint32)product >> 31);
    uint32 y = origin + quotient + argument;
    if ((sint32)scaled < 0)
        scaled += 0x7ff;
    y += (uint32)((sint32)scaled >> 11);
    y -= 0x14;
    size_t text_bytes = text != 0 ? strlen((const char *)text) + 1 : 1;
    char *row_text = (char *)malloc(text_bytes);
    if (row_text == 0)
        abort();
    if (text != 0)
        memcpy(row_text, text, text_bytes);
    else
        row_text[0] = 0;
    RemoveColons(row_text);
    uint32 result = QueueWrappedRow(y, row_text, frame + 0x18, sel, size, frame);
    free(row_text);
    return result;
}
