#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"
#include "script_suspension.h"

typedef char ScreenBlendSizeCheck[sizeof(ScreenBlendPacket) == 28 && sizeof(POLY_F4) == 24 ? 1 : -1];

uint32 FrameBuffers::DrawPauseBackdrop()
{
    FUNCTION_MARKER(0x80012d38, "SLUS_008.06");
    uint32 pool = this->active_packets;
    uint32 order = this->active_order_table + 0x190;
    return SubmitScreenBlend(0, 0, 0, 0, pool, order);
}

uint32 FrameBuffers::SubmitSolidQuad(const RGBC &color, uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 x2, uint32 y2, uint32 x3, uint32 y3, uint32 pool, uint32 order)
{
    FUNCTION_MARKER(0x8001E140, "SLUS_008.06");
    uint32 end = this->Page(pool).end;
    uint32 packet = this->Page(pool).next;
    if (packet >= end - 0x30)
        return 0;
    uint32 rgb = color.rgbc;
    POLY_F4 *quad = this->Packets<POLY_F4>(packet);
    quad->p[0].x = (sint16)x0;
    quad->p[0].y = (sint16)y0;
    quad->p[1].x = (sint16)x1;
    quad->p[1].y = (sint16)y1;
    quad->p[2].x = (sint16)x2;
    quad->p[2].y = (sint16)y2;
    quad->p[3].x = (sint16)x3;
    quad->p[3].y = (sint16)y3;
    quad->rgbc.rgbc = rgb;
    quad->rgbc.code = 0x28;
    uint32 link = this->Bucket(order);
    quad->tag = (link & 0xffffff) | 0x05000000;
    this->Bucket(order) = this->PacketLink(packet);
    uint32 next = this->Page(pool).next + 0x18;
    uint32 count = this->Page(pool).count + 1;
    this->Page(pool).next = next;
    this->Page(pool).count = count;
    return next;
}

uint32 FrameBuffers::SubmitScreenBlend(uint32 red, uint32 green, uint32 blue, uint32 blend, uint32 pool, uint32 order)
{
    FUNCTION_MARKER(0x8001E25C, "SLUS_008.06");
    uint32 end = this->Page(pool).end;
    uint32 packet = this->Page(pool).next;
    if (packet >= end - 0x30)
        return 0;
    uint32 mode = (uint32)((sint32)(blend << 16) >> 11) | 0xe1000208;
    ScreenBlendPacket *quad = this->Packets<ScreenBlendPacket>(packet);
    quad->mode = mode;
    quad->rgbc.code = 0x2a;
    quad->rgbc.r = (uint8)red;
    quad->rgbc.g = (uint8)green;
    quad->rgbc.b = (uint8)blue;
    quad->p[0].x = 0;
    quad->p[0].y = 0;
    quad->p[1].x = 512;
    quad->p[1].y = 0;
    quad->p[2].x = 0;
    quad->p[2].y = 240;
    quad->p[3].x = 512;
    quad->p[3].y = 240;
    uint32 link = this->Bucket(order);
    quad->tag = (link & 0xffffff) | 0x06000000;
    this->Bucket(order) = this->PacketLink(packet);
    uint32 next = this->Page(pool).next + 0x1c;
    uint32 count = this->Page(pool).count + 1;
    this->Page(pool).next = next;
    this->Page(pool).count = count;
    return next;
}

uint32 FrameBuffers::DrawResultsFade(uint32 phase)
{
    FUNCTION_MARKER(0x8006CC04, "SLUS_008.06");
    uint32 scaled = (phase << 8) - phase;
    if ((sint32)scaled < 0)
        scaled += 7;
    uint32 rgb = (uint32)((sint32)(scaled << 13) >> 16);
    uint32 pool = this->active_packets;
    uint32 order = this->active_order_table + 4;
    return SubmitScreenBlend(rgb, rgb, rgb, 2, pool, order);
}

uint32 PlayerLifecycle::DrawPlayerCountdownBar()
{
    FUNCTION_MARKER(0x8007c4ac, "SLUS_008.06");
    static const RGBC bar_color = {0xff};
    static const RGBC background = {0};
    sint32 count = this->asset.runtime.travel.air + 1;
    sint32 denominator = this->asset.runtime.profiles.air_capacity;
    sint32 numerator = count * 120;
    uint32 quotient = denominator == 0 ? (numerator < 0 ? 1 : 0xffffffff) : (uint32)(numerator / denominator);
    uint32 top = (uint32)((sint32)((0xb4 - quotient) << 16) >> 16);
    uint32 pool = game_progress.frame_buffers.active_packets;
    uint32 order = game_progress.frame_buffers.active_order_table + 8;
    game_progress.frame_buffers.SubmitSolidQuad(bar_color, 0x1e0, top, 0x1e8, top, 0x1e0, 0xb4, 0x1e8, 0xb4, pool, order);
    pool = game_progress.frame_buffers.active_packets;
    order = game_progress.frame_buffers.active_order_table + 8;
    return game_progress.frame_buffers.SubmitSolidQuad(background, 0x1e0, 0x3c, 0x1e8, 0x3c, 0x1e0, 0xb4, 0x1e8, 0xb4, pool, order);
}

struct TintStrip
{
    SPRT spr;
    uint32 mode_tag;
    uint32 mode;
};

typedef char TintStripSizeCheck[sizeof(TintStrip) == 28 ? 1 : -1];

uint32 GameProgress::StartScriptTransition(const ScreenTransitionCommand &args)
{
    FUNCTION_MARKER(0x80017D80, "SLUS_008.06");
    transition_effect_counter = (uint16)args.duration;
    uint32 duration = (uint32)args.duration;
    if ((sint32)duration < 0)
        duration = 0u - duration;
    transition_effect_duration = (uint16)duration;
    transition_effect_mode = args.mode;
    return 2;
}

uint32 GameProgress::SetScriptTransitionColor(const LevelColorCommand &args)
{
    FUNCTION_MARKER(0x80018034, "SLUS_008.06");
    transition_effect_color.r = args.rgb[0];
    transition_effect_color.g = args.rgb[1];
    transition_effect_color.b = args.rgb[2];
    return 2;
}

uint32 GameProgress::SetScriptLevelTint(const LevelColorCommand &args)
{
    FUNCTION_MARKER(0x8001823c, "SLUS_008.06");
    level_tint.r = args.rgb[0];
    level_tint.g = args.rgb[1];
    level_tint.b = args.rgb[2];
    return 2;
}

uint32 GameProgress::DrawIrisTransition(uint32 radius, uint32 pool, uint32 order_table)
{
    FUNCTION_MARKER(0x8001E340, "SLUS_008.06");
    sint16 edge_x[33];
    sint16 edge_y[33];
    sint16 arc_x[65];
    sint16 arc_y[65];
    for (uint32 index = 0; index != 33; ++index)
    {
        edge_x[index] = (sint16)(index << 4);
        edge_y[index] = (sint16)((index * 15) / 2);
    }
    sint32 signed_radius = (sint32)(radius << 16) >> 16;
    for (uint32 index = 0; index != 65; ++index)
    {
        uint32 value = FixedCosine(2048 - index * 32);
        sint32 component = (sint32)(value << 16) >> 16;
        uint32 product = (uint32)component * (uint32)signed_radius;
        sint32 scaled = (sint32)(product << 9) / 320;
        arc_x[index] = (sint16)((uint32)(scaled >> 12) + 256);
        value = 0 - FixedSine(1024 + index * 32);
        component = (sint32)(value << 16) >> 16;
        product = (uint32)component * (uint32)signed_radius;
        arc_y[index] = (sint16)((uint32)((sint32)product >> 12) + 120);
    }
    for (uint32 index = 0; index != 32; ++index)
    {
        uint32 x0 = edge_x[index];
        uint32 x1 = edge_x[index + 1];
        const RGBC &color = this->transition_effect_color;
        uint32 x2 = arc_x[index + 16];
        uint32 mirror = index <= 16 ? 16 - index : index - 16;
        uint32 y2 = arc_y[mirror];
        uint32 x3 = arc_x[index + 17];
        mirror = index <= 15 ? 15 - index : index - 15;
        uint32 y3 = arc_y[mirror];
        this->frame_buffers.SubmitSolidQuad(color, x0, 0, x1, 0, x2, y2, x3, y3, pool, order_table);
    }
    for (uint32 index = 0; index != 32; ++index)
    {
        const RGBC &color = this->transition_effect_color;
        uint32 x0 = arc_x[index + 16];
        uint32 mirror = index < 16 ? index + 48 : 80 - index;
        uint32 y0 = arc_y[mirror];
        uint32 x1 = arc_x[index + 17];
        mirror = index >= 15 ? index - 15 : 15 - index;
        uint32 y1 = arc_y[64 - mirror];
        uint32 x2 = edge_x[index];
        uint32 x3 = edge_x[index + 1];
        this->frame_buffers.SubmitSolidQuad(color, x0, y0, x1, y1, x2, 240, x3, 240, pool, order_table);
    }
    for (uint32 index = 0; index != 32; ++index)
    {
        const RGBC &color = this->transition_effect_color;
        uint32 y0 = edge_y[index];
        uint32 mirror = index <= 16 ? 16 - index : index - 16;
        uint32 x1 = arc_x[mirror];
        uint32 y1 = arc_y[index + 16];
        uint32 y2 = edge_y[index + 1];
        mirror = index <= 15 ? 15 - index : index - 15;
        uint32 x3 = arc_x[mirror];
        uint32 y3 = arc_y[index + 17];
        this->frame_buffers.SubmitSolidQuad(color, 0, y0, x1, y1, 0, y2, x3, y3, pool, order_table);
    }
    for (uint32 index = 0; index != 32; ++index)
    {
        const RGBC &color = this->transition_effect_color;
        uint32 mirror = index < 16 ? index + 48 : 80 - index;
        uint32 x0 = arc_x[mirror];
        uint32 y0 = arc_y[index + 16];
        uint32 y1 = edge_y[index];
        mirror = index >= 15 ? index - 15 : 15 - index;
        uint32 x2 = arc_x[64 - mirror];
        uint32 y2 = arc_y[index + 17];
        uint32 y3 = edge_y[index + 1];
        this->frame_buffers.SubmitSolidQuad(color, x0, y0, 512, y1, x2, y2, 512, y3, pool, order_table);
    }
    return 0;
}

uint32 GameProgress::SubmitTransitionDrawArea(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 pool, uint32 order_table)
{
    FUNCTION_MARKER(0x8001E7F4, "SLUS_008.06");
    uint32 end = this->frame_buffers.Page(pool).end;
    uint32 packet = this->frame_buffers.Page(pool).next;
    if (packet >= end - 0x30)
        return 0;
    uint32 index = this->render_buffer;
    uint32 origin = (uint16)this->frame_buffers.DrawPage(index).clip.x;
    PSX_RECT area;
    area.x = (sint16)(origin + x0);
    index = this->render_buffer;
    origin = (uint16)this->frame_buffers.DrawPage(index).clip.y;
    area.w = (sint16)(x1 - x0);
    area.h = (sint16)(y1 - y0);
    area.y = (sint16)(origin + y0);
    hd_wipe(x0, y0, x1, y1);
    DR_AREA *draw_area = this->frame_buffers.Packets<DR_AREA>(packet);
    SetDrawArea(draw_area, &area);
    uint32 count = this->ordering_bucket_count;
    uint32 link = this->frame_buffers.Bucket(order_table + (count << 2) - 4);
    draw_area->tag = (link & 0xffffff) | 0x02000000;
    count = this->ordering_bucket_count;
    this->frame_buffers.Bucket(order_table + (count << 2) - 4) = this->frame_buffers.PacketLink(packet);
    uint32 next = this->frame_buffers.Page(pool).next + 0xc;
    uint32 used = this->frame_buffers.Page(pool).count + 1;
    this->frame_buffers.Page(pool).next = next;
    this->frame_buffers.Page(pool).count = used;
    return next;
}

uint32 GameProgress::DrawLevelTint(uint32 packets, uint32 order_table)
{
    FUNCTION_MARKER(0x8001e924, "SLUS_008.06");
    static const sint8 wave_offsets[32] = {
        0, 0, -1, -1, -1, -1, -2, -2, -2, -2, -2, -2, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1,
    };
    uint32 color = this->level_tint.rgbc;
    uint32 packet = this->frame_buffers.Page(packets).next;
    uint32 result = color & 0xffffff;
    if (result == 0)
        return 0;
    if ((this->level_tint.r & 1) != 0)
    {
        uint32 red = this->level_tint.r;
        uint32 green = this->level_tint.g;
        uint32 blue = this->level_tint.b;
        uint32 pool = this->frame_buffers.active_packets;
        return this->frame_buffers.SubmitScreenBlend(red, green, blue, 0, pool, order_table);
    }
    uint32 end = this->frame_buffers.Page(packets).end;
    if (packet >= end - 0x2d00)
        return 0;
    sint32 row = 0xec;
    uint32 texture = 0xee00;
    TintStrip *strip = this->frame_buffers.Packets<TintStrip>(packet, (row / 2 + 1) * 2);
    uint32 page = this->render_buffer << 4;
    uint32 green = this->level_tint.g;
    uint32 first_mode = page | 0xe1000100;
    uint32 second_mode = page | 0xe1000104;
    uint32 red = this->level_tint.r;
    uint32 blue = this->level_tint.b;
    uint32 command = red | (green << 8) | (blue << 16) | 0x64000000;
    uint32 index = this->pacing.render_frames & 0x1f;
    do
    {
        uint32 sample = (uint32)(sint32)wave_offsets[index];
        index = (index + 1) & 0x1f;
        uint32 y = (uint32)row << 16;
        row -= 2;
        strip->spr.rgbc.rgbc = command;
        strip->spr.w = 256;
        strip->spr.h = 2;
        strip->spr.p[0].uv_attr = texture;
        strip->spr.p[0].xy.xy = (sample & 0xffff) + y;
        uint32 second_xy = ((sample + 0x100) & 0xffff) + y;
        uint32 link = this->frame_buffers.Bucket(order_table);
        strip->spr.tag = (link & 0xffffff) | 0x04000000;
        uint32 next_link = this->frame_buffers.PacketLink(packet);
        packet += 0x14;
        this->frame_buffers.Bucket(order_table) = next_link;
        strip->mode = first_mode;
        link = this->frame_buffers.Bucket(order_table);
        strip->mode_tag = (link & 0xffffff) | 0x01000000;
        ++strip;
        next_link = this->frame_buffers.PacketLink(packet);
        packet += 8;
        this->frame_buffers.Bucket(order_table) = next_link;
        strip->spr.rgbc.rgbc = command;
        strip->spr.p[0].xy.xy = second_xy;
        strip->spr.w = 256;
        strip->spr.h = 2;
        strip->spr.p[0].uv_attr = texture;
        link = this->frame_buffers.Bucket(order_table);
        texture -= 0x200;
        strip->spr.tag = (link & 0xffffff) | 0x04000000;
        next_link = this->frame_buffers.PacketLink(packet);
        packet += 0x14;
        this->frame_buffers.Bucket(order_table) = next_link;
        strip->mode = second_mode;
        link = this->frame_buffers.Bucket(order_table);
        strip->mode_tag = (link & 0xffffff) | 0x01000000;
        ++strip;
        next_link = this->frame_buffers.PacketLink(packet);
        packet += 8;
        this->frame_buffers.Bucket(order_table) = next_link;
    } while (row >= 0);
    uint32 count = this->frame_buffers.Page(packets).count;
    this->frame_buffers.Page(packets).next = packet;
    result = count + 0x3c0;
    this->frame_buffers.Page(packets).count = result;
    return result;
}

static uint32 TransitionQuotient(uint32 numerator, sint32 divisor)
{
    if (divisor == 0)
        return (sint32)numerator < 0 ? 1 : 0xffffffff;
    return (uint32)((sint64)(sint32)numerator / divisor);
}

static const uint16 shutter_scale[] = {4096, 3072, 2304, 1728, 1296, 972, 729, 546, 410, 307, 230, 172, 129, 97, 72, 54, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41};

void GameProgress::DrawTransition(uint32 order_table)
{
    FUNCTION_MARKER(0x8002463C, "SLUS_008.06");
    uint32 left = 0;
    uint32 top = 0;
    uint32 right = 0;
    uint32 bottom = 0;
    uint16 scale[4];
    GetCameraScale(scale);
    sint32 initial_count = (sint32)(sint16)this->transition_effect_counter;
    if (initial_count > 0 || initial_count < -1)
    {
        bool opening = initial_count > 0;
        sint32 mode = (sint32)(sint16)this->transition_effect_mode;
        switch (mode)
        {
            case 0:
            {
                uint32 numerator;
                sint32 duration;
                if (opening)
                {
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    uint32 count = (sint32)(sint16)this->transition_effect_counter;
                    numerator = ((uint32)duration - count) * 200;
                }
                else
                {
                    uint32 count = (sint32)(sint16)this->transition_effect_counter;
                    numerator = (0 - count) * 200;
                    duration = (sint32)(sint16)this->transition_effect_duration;
                }
                uint32 radius = (uint32)(sint32)(sint16)TransitionQuotient(numerator, duration);
                uint32 pool = this->frame_buffers.active_packets;
                DrawIrisTransition(radius, pool, order_table);
                break;
            }
            case 1:
            case 2:
            case 3:
            case 4:
            {
                uint32 numerator;
                sint32 duration;
                if (mode == 1 || mode == 3)
                {
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    uint32 count = (sint32)(sint16)this->transition_effect_counter;
                    numerator = opening ? (uint32)duration - count : (uint32)duration + count;
                    numerator *= mode == 1 ? 512 : 240;
                }
                else
                {
                    uint32 count = (sint32)(sint16)this->transition_effect_counter;
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    numerator = (opening ? count : 0 - count) * (mode == 2 ? 512 : 240);
                }
                uint32 boundary = TransitionQuotient(numerator, duration);
                uint32 narrowed = (uint32)(sint32)(sint16)boundary;
                uint32 pool;
                if ((mode == 1 && opening) || (mode == 2 && !opening))
                {
                    left = boundary;
                    right = 512;
                    bottom = 240;
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, narrowed, 0, 512, 0, narrowed, 240, 512, 240, pool, order_table);
                }
                else if ((mode == 2 && opening) || (mode == 1 && !opening))
                {
                    right = boundary;
                    bottom = 240;
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, 0, narrowed, 0, 0, 240, narrowed, 240, pool, order_table);
                }
                else if ((mode == 3 && opening) || (mode == 4 && !opening))
                {
                    top = boundary;
                    right = 512;
                    bottom = 240;
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, narrowed, 512, narrowed, 0, 240, 512, 240, pool, order_table);
                }
                else
                {
                    right = 512;
                    bottom = boundary;
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, 0, 512, 0, 0, narrowed, 512, narrowed, pool, order_table);
                }
                break;
            }
            case 5:
            case 6:
            case 7:
            case 8:
            {
                if (!opening)
                    break;
                sint32 count = (sint32)(sint16)this->transition_effect_counter;
                sint32 duration = (sint32)(sint16)this->transition_effect_duration;
                if (count == duration)
                {
                    uint32 index = this->render_buffer;
                    const PSX_RECT &other = frame_buffers.DrawPage(1 - index).clip;
                    MoveImage(&frame_buffers.DrawPage(index).clip, other.x, other.y);
                    if (mode == 5)
                        duration = (sint32)(sint16)this->transition_effect_duration;
                }
                uint32 numerator;
                if (mode == 5)
                {
                    count = (sint32)(sint16)this->transition_effect_counter;
                    numerator = ((uint32)duration - (uint32)count) << 9;
                }
                else if (mode == 7)
                {
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    count = (sint32)(sint16)this->transition_effect_counter;
                    numerator = ((uint32)duration - (uint32)count) * 240;
                }
                else
                {
                    count = (sint32)(sint16)this->transition_effect_counter;
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    numerator = (uint32)count * (mode == 6 ? 512 : 240);
                }
                uint32 boundary = TransitionQuotient(numerator, duration);
                uint32 narrowed = (uint32)(sint32)(sint16)boundary;
                uint32 pool = this->frame_buffers.active_packets;
                right = 512;
                bottom = 240;
                if (mode == 5)
                {
                    right = boundary;
                    SubmitTransitionDrawArea(0, 0, narrowed, 240, pool, order_table);
                }
                else if (mode == 6)
                {
                    left = boundary;
                    SubmitTransitionDrawArea(narrowed, 0, 512, 240, pool, order_table);
                }
                else if (mode == 7)
                {
                    bottom = boundary;
                    SubmitTransitionDrawArea(0, 0, 512, narrowed, pool, order_table);
                }
                else
                {
                    top = boundary;
                    SubmitTransitionDrawArea(0, narrowed, 512, 240, pool, order_table);
                }
                break;
            }
            case 9:
            {
                uint32 count = (sint32)(sint16)this->transition_effect_counter;
                sint32 duration = (sint32)(sint16)this->transition_effect_duration;
                uint32 mag = (sint32)count < 0 ? 0 - count : count;
                if ((opening ? count : mag) == (uint32)duration)
                {
                    this->transition_effect_counter = (uint16)(opening ? 30 : 0xffffffe2);
                    this->transition_effect_duration = (uint16)(30);
                    if (opening)
                        count = (sint32)(sint16)this->transition_effect_counter;
                }
                right = 512;
                uint32 table_idx = opening ? count : (uint32)(sint32)(sint16)this->transition_effect_counter + 30;
                if (table_idx >= sizeof(shutter_scale) / sizeof(shutter_scale[0]))
                    abort();
                uint32 value = shutter_scale[table_idx];
                scale[1] = (uint16)value;
                uint32 signed_val = (uint32)(sint32)(sint16)value;
                uint32 upper = (uint32)((sint32)((4096 - signed_val) * 15) >> 9);
                uint32 lower = (uint32)((sint32)((signed_val + 4096) * 15) >> 9);
                uint32 pool = this->frame_buffers.active_packets;
                this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, 0, 512, 0, 0, upper, 512, upper, pool, order_table);
                if (opening && (sint32)count >= 15)
                {
                    signed_val = (sint16)scale[1];
                    lower = (uint32)((sint32)((signed_val + 4096) * 15) >> 9);
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, lower, 512, lower, 0, 240, 512, 240, pool, order_table);
                    signed_val = (sint16)scale[1];
                    upper = (uint32)((sint32)((4096 - signed_val) * 15) >> 9);
                    lower = (uint32)((sint32)((signed_val + 4096) * 15) >> 9);
                }
                else
                {
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, lower, 512, lower, 0, 240, 512, 240, pool, order_table);
                }
                top = upper;
                bottom = lower;
                if (opening && (sint32)count < 15)
                    break;
                count = (sint32)(sint16)this->transition_effect_counter;
                if (opening || (sint32)count >= -15)
                {
                    value = shutter_scale[table_idx - 15];
                    scale[0] = (uint16)value;
                    uint32 edge = (uint32)((sint32)(4096 - (uint32)(sint32)(sint16)value) >> 4);
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, upper, edge, upper, 0, lower, edge, lower, pool, order_table);
                    value = (sint16)scale[0];
                    left = (uint32)((sint32)(value + 4096) >> 4);
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, left, upper, 512, upper, left, lower, 512, lower, pool, order_table);
                    if (!opening)
                        count = (sint32)(sint16)this->transition_effect_counter;
                }
                if (!opening && count == 1)
                {
                    value = (sint16)scale[0];
                    left = (uint32)((sint32)(4096 - value) >> 4);
                    right = (uint32)((sint32)(value + 4096) >> 4);
                    pool = this->frame_buffers.active_packets;
                    this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, left, upper, right, upper, left, lower, right, lower, pool, order_table);
                }
                break;
            }
            case 10:
            {
                uint32 count;
                sint32 duration;
                if (opening)
                {
                    count = (sint32)(sint16)this->transition_effect_counter;
                    duration = (sint32)(sint16)this->transition_effect_duration;
                }
                else
                {
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    count = (uint32)duration + (uint32)(sint32)(sint16)this->transition_effect_counter;
                }
                uint32 quotient = TransitionQuotient(count * 255, duration);
                uint32 rgb = (uint32)(sint32)(sint16)quotient;
                uint32 pool = this->frame_buffers.active_packets;
                this->frame_buffers.SubmitScreenBlend(rgb, rgb, rgb, 2, pool, order_table);
                break;
            }
            case 11:
            {
                uint32 count;
                sint32 duration;
                if (opening)
                {
                    count = (sint32)(sint16)this->transition_effect_counter;
                    duration = (sint32)(sint16)this->transition_effect_duration;
                }
                else
                {
                    duration = (sint32)(sint16)this->transition_effect_duration;
                    count = (uint32)duration + (uint32)(sint32)(sint16)this->transition_effect_counter;
                }
                uint32 thickness = TransitionQuotient(count * 45, duration);
                uint32 narrowed = (uint32)(sint32)(sint16)thickness;
                right = 512;
                bottom = 240;
                uint32 pool = this->frame_buffers.active_packets;
                this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, 0, 512, 0, 0, narrowed, 512, narrowed, pool, order_table);
                top = 240 - thickness;
                narrowed = (uint32)(sint32)(sint16)top;
                pool = this->frame_buffers.active_packets;
                this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, narrowed, 512, narrowed, 0, 240, 512, 240, pool, order_table);
                break;
            }
            default:
                break;
        }
        uint32 count = this->transition_effect_counter;
        this->transition_effect_counter = (uint16)(count + (opening ? 0xffffffff : 1));
    }
    else if (initial_count == -1)
    {
        sint32 mode = (sint32)(sint16)this->transition_effect_mode;
        if (mode == 11)
        {
            uint32 pool = this->frame_buffers.active_packets;
            this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, 0, 512, 0, 0, 45, 512, 45, pool, order_table);
        }
        uint32 y = mode == 11 ? 195 : 0;
        uint32 pool = this->frame_buffers.active_packets;
        this->frame_buffers.SubmitSolidQuad(this->transition_effect_color, 0, y, 512, y, 0, 240, 512, 240, pool, order_table);
    }
    else
    {
        scale[2] = (uint16)4096;
        scale[1] = (uint16)4096;
        scale[0] = (uint16)4096;
    }
    SetCameraScale(scale);
    POLY_F4 &transition = frame_buffers.effects.transition;
    transition.p[0].y = (sint16)top;
    transition.p[1].y = (sint16)top;
    transition.p[2].y = (sint16)bottom;
    transition.p[3].y = (sint16)bottom;
    transition.p[1].x = (sint16)right;
    transition.p[3].x = (sint16)right;
    transition.p[0].x = (sint16)left;
    transition.p[2].x = (sint16)left;
}

void GameProgress::RenderFrameTransition()
{
    FUNCTION_MARKER(0x8002616C, "SLUS_008.06");
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    DrawTransition(order_table);
}

uint32 GameProgress::LinkBackgroundPacket()
{
    FUNCTION_MARKER(0x80026440, "SLUS_008.06");
    sint32 disp = (sint32)(sint16)this->transition_effect_mode;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 packet_link;
    uint32 *tag;
    uint32 length;
    if (disp < 5 || disp == 11 || (sint32)(sint16)this->transition_effect_counter == 0)
    {
        uint32 index = this->render_buffer;
        frame_buffers.background.p[0].y = (sint16)(index << 8);
        if ((sint32)(sint16)this->play_mode == 6)
            return 6;
        packet_link = FrameBuffers::fill_link;
        tag = &frame_buffers.background.tag;
        length = 0x03000000;
    }
    else
    {
        if ((sint32)(sint16)this->play_mode == 6)
            return 6;
        packet_link = FrameBuffers::transition_link;
        tag = &frame_buffers.effects.transition.tag;
        length = 0x05000000;
    }
    uint32 count = this->ordering_bucket_count;
    uint32 link = game_progress.frame_buffers.Bucket(order_table + (count << 2) - 4);
    *tag = (link & 0xffffff) | length;
    count = this->ordering_bucket_count;
    uint32 result = order_table + (count << 2);
    game_progress.frame_buffers.Bucket(result - 4) = packet_link;
    return result;
}

void GameProgress::RenderFrameScreenEffect()
{
    FUNCTION_MARKER(0x8002651C, "SLUS_008.06");
    scr_effect_stage = 1;
    uint32 flags = game_flags;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    bool render = (flags & 0x80000) != 0;
    if (!render)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        if (player->state.behavior.player.mode == 3)
        {
            sint32 height = game_progress.camera_aim.position.xyz.z;
            sint32 limit = player_lifecycle.asset.runtime.water.surface_height;
            render = height < limit;
        }
    }
    if (render)
    {
        uint32 packets = game_progress.frame_buffers.active_packets;
        DrawLevelTint(packets, order_table);
    }
    scr_effect_stage = 1;
}

uint32 GameProgress::DrawSaveMenuBackdrop()
{
    FUNCTION_MARKER(0x8006ac48, "SLUS_008.06");
    uint32 level = this->cur_level;
    uint32 offset = level == 0x1b ? 2 : 100;
    offset <<= 2;
    uint32 pool = this->frame_buffers.active_packets;
    uint32 order = this->frame_buffers.active_order_table;
    order += offset;
    return this->frame_buffers.SubmitScreenBlend(0, 0, 0, 0, pool, order);
}
