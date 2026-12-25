#include <stdio.h>
#include <stdlib.h>
#include "xport.h"
#include "psx.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "level_selection.h"
#include "voice_stream.h"
#include "audio_clock.h"

uint32 G3Function80021AAC(void)
{
    FUNCTION_MARKER(0x80021aac, "SLUS_008.06");
    return G3Function80021A74(0x140);
}

void BuildRotationMatrix(const uint8 *rotation, uint8 *matrix)
{
    FUNCTION_MARKER(0x8005bd00, "SLUS_008.06");
    uint32 packed = ReadLe16(rotation) | ((uint32)ReadLe16(rotation + 2) << 16);
    uint32 angle_z = (uint32)(sint32)(sint16)ReadLe16(rotation + 4);
    uint32 angle_y = packed >> 16;
    uint32 angle_x = packed & 0xffff;
    uint32 zero_mask = 0;
    if (angle_y == 0)
        zero_mask = 2;
    if (angle_x == 0)
        zero_mask |= 1;
    if (angle_z == 0)
        zero_mask |= 4;
    if (zero_mask == 0)
    {
        G3AnglePair x_pair = G3Function8005B6B0(angle_x);
        G3AnglePair y_pair = G3Function8005B6B0(angle_y);
        G3AnglePair z_pair = G3Function8005B6B0(angle_z);
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, z_pair.cosine);
        xport_gte_write_data(11, z_pair.sine);
        xport_gte_write_data(8, x_pair.cosine);
        uint32 first_product = y_pair.cosine * z_pair.cosine;
        xport_gte_execute(0x198003d);
        WriteLe16(matrix + 4, (uint16)(y_pair.sine));
        uint32 first_y = xport_gte_read_data(10);
        uint32 first_x = xport_gte_read_data(9);
        uint32 first_z = xport_gte_read_data(11);
        WriteLe16(matrix + 0x10, (uint16)(first_x));
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, z_pair.cosine);
        xport_gte_write_data(11, z_pair.sine);
        xport_gte_write_data(8, x_pair.sine);
        uint32 second_product = y_pair.cosine * z_pair.sine;
        xport_gte_execute(0x198003d);
        WriteLe16(matrix, (uint16)((uint32)((sint32)first_product >> 12)));
        uint32 second_x = xport_gte_read_data(9);
        uint32 second_y = xport_gte_read_data(10);
        uint32 second_z = xport_gte_read_data(11);
        WriteLe16(matrix + 0x0a, (uint16)(0 - second_x));
        xport_gte_write_data(9, first_y);
        xport_gte_write_data(10, first_z);
        xport_gte_write_data(11, second_y);
        xport_gte_write_data(8, y_pair.sine);
        uint32 third_product = second_z * y_pair.sine;
        xport_gte_execute(0x198003d);
        WriteLe16(matrix + 2, (uint16)(0 - (uint32)((sint32)second_product >> 12)));
        uint32 third_x = xport_gte_read_data(9);
        uint32 third_y = xport_gte_read_data(10);
        uint32 third_z = xport_gte_read_data(11);
        uint32 product_shift = (uint32)((sint32)third_product >> 12);
        WriteLe16(matrix + 6, (uint16)(third_z + first_z));
        WriteLe16(matrix + 0x0c, (uint16)(second_z - third_x));
        WriteLe16(matrix + 8, (uint16)(first_y - product_shift));
        WriteLe16(matrix + 0x0e, (uint16)(third_y + second_y));
        return;
    }
    if (zero_mask == 1 || zero_mask == 2)
    {
        G3AnglePair first = G3Function8005B6B0(zero_mask == 1 ? angle_y : angle_x);
        G3AnglePair second = G3Function8005B6B0(angle_z);
        xport_gte_write_control(2, first.sine & 0xffff);
        xport_gte_write_control(0, first.cosine & 0xffff);
        xport_gte_write_control(4, first.cosine & 0xffff);
        xport_gte_write_control(1, 0);
        xport_gte_write_control(3, 0);
        xport_gte_write_data(9, second.cosine);
        xport_gte_write_data(10, second.cosine);
        xport_gte_write_data(11, second.sine);
        uint32 product = first.sine * second.sine;
        xport_gte_execute(0x49e012);
        if (zero_mask == 1)
        {
            WriteLe32(matrix + 4, (first.sine & 0xffff) | (second.sine << 16));
            WriteLe32(matrix + 8, second.cosine & 0xffff);
            WriteLe32(matrix + 0x10, first.cosine & 0xffff);
            uint32 product_shift = (uint32)((sint32)product >> 12);
            uint32 ir_x = xport_gte_read_data(9);
            uint32 ir_y = xport_gte_read_data(10);
            uint32 ir_z = xport_gte_read_data(11);
            uint32 first_word = (ir_x & 0xffff) | ((0 - ir_z) << 16);
            uint32 last_word = (product_shift << 16) | ((0 - ir_y) & 0xffff);
            WriteLe32(matrix, first_word);
            WriteLe32(matrix + 0x0c, last_word);
        }
        else
        {
            WriteLe32(matrix, ((0 - second.sine) << 16) | (second.cosine & 0xffff));
            uint32 product_shift = (uint32)((sint32)product >> 12);
            uint32 ir_z = xport_gte_read_data(11);
            WriteLe32(matrix + 4, ir_z << 16);
            uint32 ir_x = xport_gte_read_data(9);
            WriteLe32(matrix + 8, ((0 - first.sine) << 16) | (ir_x & 0xffff));
            uint32 ir_y = xport_gte_read_data(10);
            WriteLe32(matrix + 0x0c, (product_shift & 0xffff) | (ir_y << 16));
            WriteLe32(matrix + 0x10, first.cosine & 0xffff);
        }
        return;
    }
    if (zero_mask == 4)
    {
        G3AnglePair y_pair = G3Function8005B6B0(angle_y);
        uint32 saved_cosine = y_pair.cosine & 0xffff;
        G3AnglePair x_pair = G3Function8005B6B0(angle_x);
        xport_gte_write_control(0, x_pair.cosine & 0xffff);
        xport_gte_write_control(4, x_pair.cosine & 0xffff);
        uint32 masked_sine = x_pair.sine & 0xffff;
        xport_gte_write_control(2, masked_sine);
        xport_gte_write_control(1, 0);
        xport_gte_write_control(3, 0);
        xport_gte_write_data(9, y_pair.cosine);
        xport_gte_write_data(10, y_pair.cosine);
        xport_gte_write_data(11, y_pair.sine);
        uint32 product = y_pair.sine * x_pair.sine;
        xport_gte_execute(0x49e012);
        WriteLe32(matrix, saved_cosine);
        uint32 product_shift = (uint32)((sint32)product >> 12);
        WriteLe32(matrix + 4, (product_shift << 16) | (y_pair.sine & 0xffff));
        uint32 ir_y = xport_gte_read_data(10);
        WriteLe32(matrix + 8, (x_pair.cosine & 0xffff) | ((0 - ir_y) << 16));
        uint32 ir_z = xport_gte_read_data(11);
        WriteLe32(matrix + 0x0c, ((0 - ir_z) & 0xffff) | (masked_sine << 16));
        uint32 ir_x = xport_gte_read_data(9);
        WriteLe32(matrix + 0x10, ir_x & 0xffff);
        return;
    }
    if (zero_mask == 3)
    {
        WriteLe32(matrix + 0x0c, 0);
        G3AnglePair pair = G3Function8005B6B0(angle_z);
        WriteLe32(matrix + 4, pair.sine << 16);
        WriteLe32(matrix + 0x10, 0x1000);
        uint32 masked_cosine = pair.cosine & 0xffff;
        WriteLe32(matrix + 8, masked_cosine);
        WriteLe32(matrix, masked_cosine | ((0 - pair.sine) << 16));
        return;
    }
    if (zero_mask == 6)
    {
        WriteLe32(matrix + 4, 0);
        G3AnglePair pair = G3Function8005B6B0(angle_x);
        WriteLe32(matrix + 0x0c, pair.sine << 16);
        WriteLe32(matrix, 0x1000);
        uint32 masked_cosine = pair.cosine & 0xffff;
        WriteLe32(matrix + 0x10, masked_cosine);
        WriteLe32(matrix + 8, masked_cosine | ((0 - pair.sine) << 16));
        return;
    }
    if (zero_mask == 5)
    {
        G3AnglePair pair = G3Function8005B6B0(angle_y);
        WriteLe32(matrix + 8, 0x1000);
        uint32 masked_sine = pair.sine & 0xffff;
        uint32 masked_cosine = pair.cosine & 0xffff;
        WriteLe32(matrix + 4, masked_sine);
        WriteLe32(matrix, masked_cosine);
        WriteLe32(matrix + 0x10, masked_cosine);
        WriteLe32(matrix + 0x0c, (0 - pair.sine) & 0xffff);
        return;
    }
    WriteLe32(matrix, 0x1000);
    WriteLe32(matrix + 4, 0);
    WriteLe32(matrix + 8, 0x1000);
    WriteLe32(matrix + 0x0c, 0);
    WriteLe32(matrix + 0x10, 0x1000);
}

void G3Function8005BD00(const uint8 *rotation, uint32 matrix)
{
    uint32 bytes = ReadLe16(rotation) != 0 && ReadLe16(rotation + 2) != 0 && ReadLe16(rotation + 4) != 0 ? 18 : 20;
    BuildRotationMatrix(rotation, (uint8 *)psx_addr(matrix, bytes));
}

void G3Function80022E90(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80022e90, "SLUS_008.06");
    uint32 signed_x = (uint32)(sint32)(sint16)(x & 0xffff);
    uint32 signed_y = (uint32)(sint32)(sint16)(y & 0xffff);
    game_text_state.large_x = signed_x;
    game_text_state.large_y = signed_y;
}

const uint8 *G3Function80038F18(uint32 level, uint32 count_pointer, uint32 *text_address)
{
    FUNCTION_MARKER(0x80038f18, "SLUS_008.06");
    if (count_pointer != 0)
        w_u32(count_pointer, 0x1c);
    if (level >= 0x1c)
        level = 0;
    uint32 token = (uint32)(sint32)G3LevelTitleToken(level);
    if (text_address != 0)
        *text_address = G3OriginalTextAddress(token);
    return G3NativeText(token);
}

uint32 G3Function80039010(uint32 level)
{
    FUNCTION_MARKER(0x80039010, "SLUS_008.06");
    if (level >= 0x1c)
        level = 0;
    return (uint32)(sint32)(sint16)G3LevelCategory(level);
}

uint32 G3Function8003F128(uint32 sound, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8003f128, "SLUS_008.06");
    sound &= 0xffff;
    if (sound == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    if (game_progress.sound.active == 0)
        return 0;
    uint32 enabled = game_progress.sound.enabled_a;
    if (operands != 0)
        operands->first_glyph = 0x5a;
    if (enabled == 0)
        return 0;
    uint32 handle = audio_state.EnqueueSound(sound, 0x5a, 0x40, 0);
    if (operands != 0)
    {
        operands->second_glyph = 0x40;
        operands->third_glyph = handle;
    }
    return handle;
}
