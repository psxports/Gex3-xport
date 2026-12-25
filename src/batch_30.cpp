#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 G3Function800245E8(uint32 selection, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800245e8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 root;
    uint32 name;
    if (selection != 0)
    {
        root = level_selection.cave_root_address;
        name = level_selection.cave_name_address;
    }
    else
    {
        game_progress.ClearSavedPosition();
        root = level_selection.fly_root_address;
        name = level_selection.fly_name_address;
    }
    uint32 game = game_progress.game_root_address;
    return G3Function80027644(level_selection.TransitionString(root), level_selection.TransitionString(name), game, frame);
}

void G3Function80028524(void)
{
    FUNCTION_MARKER(0x80028524, "SLUS_008.06");
    PadStopCom();
}

void G3Function8002E218(void)
{
    FUNCTION_MARKER(0x8002e218, "SLUS_008.06");
}

void G3Function8002ED54(void)
{
    FUNCTION_MARKER(0x8002ed54, "SLUS_008.06");
    DrawSyncCallback(0);
    VSyncCallback(0);
    CdSyncCallback(0);
    CdReadyCallback(0);
    G3EnterCritical8008A05C();
    game_progress.clock.Stop();
    G3ExitCritical8008A03C();
}

uint32 G3Function8002FDE4(uint32 vector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002fde4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 first = r_u32(vector);
    uint32 square = first * first;
    uint32 second = r_u32(vector + 4);
    uint32 value = (square + second * second) << 4;
    uint32 result = G3FixedSquareRoot(value, 4);
    return (uint32)((sint32)(result + 8) >> 4);
}

uint32 ApproximatePointDistance(uint32 left, uint32 right)
{
    FUNCTION_MARKER(0x8002fe30, "SLUS_008.06");
    uint32 displacement[3];
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 first = (uint32)r_s16(left + component * 2);
        uint32 second = (uint32)r_s16(right + component * 2);
        displacement[component] = first - second;
    }
    return ApproximateDisplacementLength(displacement);
}

uint32 G3Function8002FE88(uint32 left, uint32 right, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002fe88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 first = (uint32)r_s16(left + component * 2);
        uint32 second = (uint32)r_s16(right + component * 2);
        w_u32(frame + 0x10 + component * 4, first - second);
    }
    return G3Function8002FD3C(frame + 0x10);
}

uint32 G3Function80036168(uint32 object)
{
    FUNCTION_MARKER(0x80036168, "SLUS_008.06");
    uint32 flags = r_u16(object + 6);
    if (((0x1040104 >> (flags & 0x1f)) & 1) != 0)
        return 1;
    if ((flags & 1) == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 table = r_u32(level + 0xf0);
    return r_u32(table + ((flags & 0x1e0) >> 1)) & 1;
}

void G3Function800361D4(void)
{
    FUNCTION_MARKER(0x800361d4, "SLUS_008.06");
}

uint32 G3Function800361DC(uint32 object, uint32 animation, uint32 frame_value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800361dc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function80037348(object, animation, frame_value, frame);
    return 1;
}

uint32 G3Function80037348(uint32 object, uint32 animation, uint32 frame_value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037348, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (object == 0)
        return 0xffffffff;
    uint32 resource = r_u32(object + 0x1c);
    sint32 limit = r_s16(resource + 0xa);
    if ((sint32)animation >= limit)
        return 0xffffffff;
    uint32 result = animation & 0xffff;
    w_u16(object + 0x6e, animation);
    uint32 flags = r_u32(object + 0x14);
    w_u32(object + 0x14, flags & 0xffffffef);
    G3Function80037258(object, frame_value, 0, frame);
    return result;
}

uint32 G3Function80037258(uint32 object, uint32 requested, uint32 repeat, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037258, "SLUS_008.06");
    if (object == 0)
        return 0xffffffff;
    uint32 result = requested;
    uint32 length = G3Function800371B8(object);
    if (requested == 0xffffffff || length == 0xffffffff)
        return result;
    uint32 current = (uint32)r_s16(object + 0x5e);
    if (current == requested && requested == length - 1)
    {
        uint32 flags = r_u32(object + 0x14);
        w_u32(object + 0x14, flags | 0x10);
    }
    if ((sint32)requested >= (sint32)length)
    {
        uint32 flags = r_u32(object + 0x14);
        result = length - 1;
        w_u32(object + 0x14, flags | 0x10);
    }
    if (repeat != 0)
    {
        uint32 flags = r_u32(object + 0x14);
        if ((flags & 0x10) != 0)
        {
            w_u32(object + 0x14, flags & 0xffffffef);
            result = 0;
            requested = 0;
        }
    }
    if ((sint32)requested < (sint32)length)
        w_u16(object + 0x5e, result);
    return result;
}

uint32 G3Function800371B8(uint32 object)
{
    FUNCTION_MARKER(0x800371b8, "SLUS_008.06");
    if (object == 0)
        return 0xffffffff;
    uint32 resource = r_u32(object + 0x1c);
    if (resource == 0)
        return 0xffffffff;
    uint32 animation = r_u16(object + 0x6e);
    sint32 limit = r_s16(resource + 0xa);
    if ((sint32)animation >= limit)
        return 0xffffffff;
    uint32 table = r_u32(resource + 0x10);
    if (table == 0)
        return 0xffffffff;
    uint32 data = r_u32(table + (animation << 2));
    return (uint32)r_s16(data + 2);
}

uint32 G3Function80037210(uint32 object)
{
    FUNCTION_MARKER(0x80037210, "SLUS_008.06");
    if (object == 0)
        return 0xffffffff;
    uint32 next = (uint32)r_s16(object + 0x5e) + 1;
    uint32 length = G3Function800371B8(object);
    return (sint32)next < (sint32)length ? next : length - 1;
}

uint32 G3Function800373AC(uint32 object, uint32 repeat, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800373ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (object == 0)
        return 0xffffffff;
    uint32 next = G3Function80037210(object);
    G3Function80037258(object, next, repeat, frame);
    uint32 resource = r_u32(object + 0x1c);
    uint32 flags = r_u32(resource + 0x30);
    if ((flags & 0x2000) != 0)
        G3Function8003E314(object, frame);
    return next;
}

uint32 G3Function80038864(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038864, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = r_u32(object + 0x18);
    w_u32(object + 0x18, flags | 0x200);
    uint32 carry = G3Function800376A4(object, frame);
    uint32 linked = r_u32(object + 0x20);
    if (linked != 0)
    {
        carry = r_u32(linked + 0x18) | 0x10;
        w_u32(linked + 0x18, carry);
    }
    collectibles.Scatter(object, carry, frame);
    return G3Function800376D8(object, frame);
}

uint32 G3Function80036908(uint32 value, uint32 angle)
{
    FUNCTION_MARKER(0x80036908, "SLUS_008.06");
    sint32 signed_angle = (sint16)angle;
    if (signed_angle == 0)
        return (uint32)(sint32)(sint16)value;
    if (signed_angle < 0)
        signed_angle = -signed_angle;
    signed_angle = (sint16)signed_angle;
    if (signed_angle >= 0x401)
        return 0;
    sint32 divisor = (sint32)G3Function8005B590((uint32)signed_angle);
    sint32 numerator = (sint32)(value << 16) >> 4;
    sint32 quotient = divisor == 0 ? (numerator < 0 ? 1 : -1) : numerator / divisor;
    return (uint32)quotient * (uint32)quotient;
}

uint32 G3Function80039C48(uint32 object, uint32 radius, uint32 output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039c48, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint16 end_point[4];
    uint16 start_point[4];
    for (uint32 index = 0; index < 8; ++index)
        ((uint8 *)end_point)[index] = r_u8(object + 0x58 + index);
    for (uint32 index = 0; index < 4; ++index)
        start_point[index] = end_point[index];
    if (output != 0)
        for (uint32 index = 0; index < 8; ++index)
            w_u8(output + index, ((uint8 *)end_point)[index]);
    sint32 signed_radius = (sint16)radius;
    uint32 span = signed_radius < 0x80 ? 0x80 : (uint32)signed_radius;
    start_point[2] = (uint16)((sint16)start_point[2] + span);
    end_point[2] = (uint16)((sint16)end_point[2] - span);
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 terrain = r_u32(level);
    uint32 polygon = G3Function800622EC(terrain, (uint8 *)end_point, (const uint8 *)start_point, object, frame);
    uint32 end_height = end_point[2];
    uint32 object_height = r_u16(object + 0x5c);
    sint32 difference = (sint16)(end_height - object_height);
    if (difference < 0)
        difference = -difference;
    if (signed_radius < difference || polygon == 0)
        return 0;
    if (G3Function80036168(polygon) != 0)
        return 0;
    if (output != 0)
        for (uint32 index = 0; index < 8; ++index)
            w_u8(output + index, ((uint8 *)end_point)[index]);
    return 1;
}

uint32 G3Function8003D6F0(uint32 object, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003d6f0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = r_u32(object + 0x14);
    if ((flags & 0x400) == 0)
        return 0;
    w_u32(object + 0x14, flags & 0xfffffbff);
    w_u16(object + 0x4e, 4);
    uint32 variance = r_u8(data + 7);
    uint32 volume = r_u8(data + 6);
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        sint32 divisor = (sint32)(r_u8(data + 7) << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        uint32 offset = r_u8(data + 7);
        volume += offset - (uint32)remainder;
    }
    variance = r_u16(data + 0xa);
    uint32 pitch = r_u16(data + 8);
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        uint32 offset = r_u16(data + 0xa);
        sint32 divisor = (sint32)(offset << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        pitch += offset - (uint32)remainder;
    }
    uint32 radius = (uint32)r_s16(data + 4);
    uint32 sound = r_u16(data + 2);
    w_u32(frame + 0x10, radius);
    return G3Function8003E518(object, sound, (uint32)(sint32)(sint16)pitch, (uint32)(sint32)(sint16)volume, frame);
}

uint32 G3Function8003D7F4(uint32 object, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003d7f4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = r_u32(object + 0x14);
    if ((flags & 0x400000) == 0)
        return 0;
    w_u32(object + 0x14, flags & 0xffbfffff);
    w_u16(object + 0x4e, 4);
    uint32 variance = r_u8(data + 7);
    uint32 volume = r_u8(data + 6);
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        sint32 divisor = (sint32)(r_u8(data + 7) << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        uint32 offset = r_u8(data + 7);
        volume += offset - (uint32)remainder;
    }
    variance = r_u16(data + 0xa);
    uint32 pitch = r_u16(data + 8);
    if (variance != 0)
    {
        sint32 random = (sint32)secondary_game_random.Next();
        uint32 offset = r_u16(data + 0xa);
        sint32 divisor = (sint32)(offset << 1);
        sint32 remainder = divisor == 0 ? random : random % divisor;
        pitch += offset - (uint32)remainder;
    }
    uint32 radius = (uint32)r_s16(data + 4);
    uint32 sound = r_u16(data + 2);
    w_u32(frame + 0x10, radius);
    return G3Function8003E518(object, sound, (uint32)(sint32)(sint16)pitch, (uint32)(sint32)(sint16)volume, frame);
}

void G3Function8003E30C(void)
{
    FUNCTION_MARKER(0x8003e30c, "SLUS_008.06");
}

void G3Function8003EB28(void)
{
    FUNCTION_MARKER(0x8003eb28, "SLUS_008.06");
}

uint32 G3Function8003ECE0(void)
{
    FUNCTION_MARKER(0x8003ece0, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    game_progress.sound.active = (uint8)(0);
    return audio_state.Shutdown();
}

uint32 G3Function8003EEAC(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003eeac, "SLUS_008.06");
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    audio_state.ClearBankReverb();
    return audio_state.PauseVoices();
}

uint32 G3Function8003EEE4(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003eee4, "SLUS_008.06");
    while (SpuIsTransferCompleted(0) == 0)
    {
    }
    audio_state.EnableBankReverb();
    return audio_state.ResumeVoices();
}

uint32 G3Function8003EF64(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ef64, "SLUS_008.06");
    audio_state.ResetLevelAudio();
    return audio_state.EnableBankReverb();
}

uint32 G3Function8003DA70(uint32 object, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003da70, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 flags = r_u32(object + 0x14);
    uint32 selector = (flags >> 18) & 1;
    if ((flags & 0x10000) != 0)
    {
        uint32 handle = r_u32(object + 0x50);
        if (G3Function8003F0A8(handle) != 0)
        {
            handle = r_u32(object + 0x50);
            if (G3Function8003F088(handle) == 0)
                return 0;
            flags = r_u32(object + 0x14);
            if ((flags & 0x8000) == 0)
            {
                uint32 result = flags | 0x8000;
                w_u32(object + 0x14, result);
                return result;
            }
            w_u32(object + 0x14, flags & 0xffff7fff);
            uint32 pitch = (uint32)r_s16(data + 0xe + selector * 2);
            uint32 radius = (uint32)r_s16(data + 6 + selector * 2);
            uint32 volume = r_u8(data + 0xa + selector);
            w_u32(frame + 0x10, radius);
            handle = r_u32(object + 0x50);
            uint32 result = G3Function8003E7E4(object, handle, pitch, volume, frame);
            if (result != 0)
                return result;
            handle = r_u32(object + 0x50);
            G3Function8003F18C(handle);
        }
        flags = r_u32(object + 0x14);
        uint32 result = flags & 0xfffcffff;
        w_u32(object + 0x14, result);
        return result;
    }
    if ((flags & 0x20000) == 0)
    {
        w_u32(object + 0x14, flags | 0x20000);
        uint32 delay = r_u8(data + 0xc + selector);
        w_u32(object + 0x54, delay);
        return delay;
    }
    if ((flags & 0x1000) == 0)
        return 0;
    uint32 delay = r_u32(object + 0x54);
    if (delay != 0)
    {
        uint32 result = delay - 1;
        w_u32(object + 0x54, result);
        return result;
    }
    uint32 sound = r_u16(data + 2 + selector * 2);
    uint32 pitch = (uint32)r_s16(data + 0xe + selector * 2);
    uint32 volume = r_u8(data + 0xa + selector);
    uint32 radius = (uint32)r_s16(data + 6 + selector * 2);
    w_u32(frame + 0x10, radius);
    uint32 result = G3Function8003E518(object, sound, pitch, volume, frame);
    w_u32(object + 0x50, result);
    if (result != 0)
    {
        flags = r_u32(object + 0x14);
        result = ((flags | 0x10000) & 0xffffefff) ^ 0x40000;
        w_u32(object + 0x14, result);
    }
    return result;
}

uint32 G3Function8003DE64(uint32 object, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003de64, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = r_u32(object + 0x14);
    uint32 request = data + 2;
    if ((flags & 0x2000) != 0)
    {
        uint32 handle = r_u32(object + 0x44);
        if (G3Function8003F0A8(handle) == 0)
        {
            flags = r_u32(object + 0x14);
            w_u32(object + 0x14, flags & 0xffffdfff);
        }
        else
        {
            handle = r_u32(object + 0x44);
            if (G3Function8003F088(handle) != 0)
            {
                flags = r_u32(object + 0x14);
                if ((flags & 0x8000) == 0)
                    w_u32(object + 0x14, flags | 0x8000);
                else
                {
                    w_u32(object + 0x14, flags & 0xffff7fff);
                    uint32 radius = (uint32)r_s16(request + 2);
                    uint32 pitch = (uint32)r_s16(object + 0x4a);
                    uint32 volume = (uint32)r_s16(object + 0x48);
                    w_u32(frame + 0x10, radius);
                    handle = r_u32(object + 0x44);
                    if (G3Function8003E7E4(object, handle, pitch, volume, frame) == 0)
                    {
                        flags = r_u32(object + 0x14);
                        handle = r_u32(object + 0x44);
                        w_u32(object + 0x14, flags & 0xffffdfff);
                        G3Function8003F18C(handle);
                        w_u32(object + 0x44, 0);
                    }
                }
            }
        }
    }
    sint32 timer = r_s16(object + 0x4c);
    uint32 unsigned_timer = r_u16(object + 0x4c);
    uint32 result = unsigned_timer - 1;
    if (timer != 0)
    {
        w_u16(object + 0x4c, result);
        return result;
    }
    uint32 threshold = r_u16(request + 0xc);
    if (threshold >= 0x2711)
    {
        uint32 sound = r_u16(request);
        result = G3Function8003F108(sound);
        threshold = r_u16(request + 0xc) - 0x2710;
        result = (sint32)result < (sint32)threshold ? 1 : 0;
        if (result == 0)
            return result;
    }
    uint32 handle = r_u32(object + 0x44);
    result = G3Function8003F0A8(handle);
    if (result != 0)
        return result;
    uint32 volume = r_u8(request + 4);
    w_u16(object + 0x48, volume);
    if (r_u8(request + 5) != 0)
    {
        result = secondary_game_random.Next();
        uint32 divisor = r_u8(request + 5) << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        uint32 amplitude = r_u8(request + 5);
        volume = r_u16(object + 0x48);
        w_u16(object + 0x48, volume + amplitude - remainder);
    }
    uint32 pitch = r_u16(request + 6);
    w_u16(object + 0x4a, pitch);
    if (r_u16(request + 8) != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = r_u16(request + 8);
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        pitch = r_u16(object + 0x4a);
        w_u16(object + 0x4a, pitch + amplitude - remainder);
    }
    uint32 sound = r_u16(request);
    pitch = (uint32)r_s16(object + 0x4a);
    volume = (uint32)r_s16(object + 0x48);
    uint32 radius = (uint32)r_s16(request + 2);
    w_u32(frame + 0x10, radius);
    result = G3Function8003E518(object, sound, pitch, volume, frame);
    w_u32(object + 0x44, result);
    if (result == 0)
        return result;
    flags = r_u32(object + 0x14);
    w_u32(object + 0x14, flags | 0x2000);
    result = r_u16(request + 0xc);
    uint32 delay = r_u16(request + 0xa);
    if (result != 0)
    {
        result = secondary_game_random.Next();
        uint32 amplitude = r_u16(request + 0xc);
        uint32 divisor = amplitude << 1;
        uint32 remainder = divisor == 0 ? result : (uint32)((sint32)result % (sint32)divisor);
        delay += amplitude - remainder;
    }
    w_u16(object + 0x4c, delay);
    return result;
}

uint32 G3Function8003F004(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003f004, "SLUS_008.06");
    for (uint32 index = 2; index < 4; ++index)
    {
        audio_state.EnableSequenceTicks(index);
    }
    return 0;
}

uint32 G3Function8003F040(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003f040, "SLUS_008.06");
    audio_state.DisableSequenceTicks(1);
    return audio_state.EnqueueStopAll();
}

uint32 G3Function8003F068(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003f068, "SLUS_008.06");
    return audio_state.EnableSequenceTicks(1);
}

uint32 G3Function8003EF8C(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ef8c, "SLUS_008.06");
    for (uint32 index = 2; index < 4; ++index)
    {
        audio_state.DisableSequenceTicks(index);
        if ((audio_state.SequenceStatus(index) & 0xffff) == 1)
        {
            audio_state.StopSequence(index);
            audio_state.StartSequence(index);
        }
    }
    return 0;
}

void G3Function8004D860(uint32 camera, uint32 target)
{
    FUNCTION_MARKER(0x8004d860, "SLUS_008.06");
    game_progress.camera_path_reference = target;
}

void G3Function8004D870(uint32 camera, uint32 target)
{
    FUNCTION_MARKER(0x8004d870, "SLUS_008.06");
    game_progress.camera_secondary_reference = target;
}

uint32 G3Function8004D9B0(void)
{
    FUNCTION_MARKER(0x8004d9b0, "SLUS_008.06");
    return game_progress.camera_primary_matrix_address;
}

void G3Function8004D9D0(uint32 object, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004d9d0, "SLUS_008.06");
    game_progress.camera_matrix_scale = (uint16)(value);
}

uint32 G3Function8004DAE4(void)
{
    FUNCTION_MARKER(0x8004dae4, "SLUS_008.06");
    uint32 state = game_progress.camera_current_state;
    return state == 6 ? 1 : 0;
}

uint32 G3Function8005820C(uint32 enabled, uint32 value)
{
    FUNCTION_MARKER(0x8005820c, "SLUS_008.06");
    if (enabled != 0)
    {
        uint32 flags = game_progress.camera_flags;
        if ((flags & 1) == 0)
        {
            uint32 saved = (uint16)game_progress.camera_distance_presets[0];
            game_progress.camera_motion_distance = (uint16)(saved);
            G3Function80058798(0xffffffff);
        }
        uint32 previous = game_progress.camera_tracking_mode;
        game_progress.camera_ceiling = (uint16)(value);
        game_progress.camera_ceiling_target = (uint16)(value);
        game_progress.camera_tracking_mode = (uint32)(0);
        uint32 result = previous + 1;
        game_progress.camera_saved_tracking_mode = (uint32)(result);
        return result;
    }
    uint32 previous = game_progress.camera_saved_tracking_mode;
    game_progress.camera_saved_tracking_mode = (uint32)(0);
    uint32 result = previous - 1;
    game_progress.camera_tracking_mode = (uint32)(result);
    return result;
}

uint32 G3Function8005AB7C(uint32 object)
{
    FUNCTION_MARKER(0x8005ab7c, "SLUS_008.06");
    uint8 transformed[6];
    {
        uint32 copied[2];
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 source = object + 0x114 + word * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
            copied[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        WriteLe32(transformed, copied[0]);
        WriteLe16(transformed + 4, copied[1]);
    }
    MATRIX matrices[2];
    BuildDirectionMatrix((uint8 *)&matrices[0], (const uint8 *)psx_addr(object + 0x11c, 6));
    TransposeMatrix(&matrices[0], &matrices[1]);
    uint32 gte_result[3];
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        const uint8 *matrix = (const uint8 *)&matrices[pass];
        uint32 first = ReadLe32(matrix);
        uint32 second = ReadLe32(matrix + 4);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        first = ReadLe32(matrix + 8);
        second = ReadLe32(matrix + 0xc);
        uint32 third = ReadLe16(matrix + 0x10);
        xport_gte_write_control(2, first);
        xport_gte_write_control(3, second);
        xport_gte_write_control(4, third);
        xport_gte_write_data(0, ReadLe32(transformed));
        xport_gte_write_data(1, ReadLe16(transformed + 4));
        xport_gte_execute(0x486012);
        for (uint32 axis = 0; axis < 3; ++axis)
            gte_result[axis] = xport_gte_read_data(25 + axis);
        if (pass == 0)
        {
            first = (uint16)gte_result[0];
            second = (uint16)gte_result[1];
            third = (uint16)gte_result[2];
            WriteLe16(transformed, first);
            WriteLe16(transformed + 2, second);
            WriteLe16(transformed + 4, third);
            uint32 angle = (uint32)r_s16(object + 0x122);
            G3VectorRotateXY(transformed, angle);
        }
    }
    uint32 result = (uint16)gte_result[0];
    w_u16(object + 0x114, result);
    result = (uint16)gte_result[1];
    w_u16(object + 0x116, result);
    result = (uint16)gte_result[2];
    w_u16(object + 0x118, result);
    return result;
}

uint32 G3Function8005A308(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005a308, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 state = object + 0x104;
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x800);
    uint32 lifetime = r_u16(state + 0xc) - 1;
    w_u16(state + 0xc, lifetime);
    if ((sint32)(lifetime << 16) <= 0)
        return G3Function8005A544(frame);
    uint32 follower = r_u32(state + 4);
    uint32 owner = r_u32(follower + 0x1c);
    sint32 count = r_s16(owner + 0xa);
    if (count > 0)
    {
        uint32 leader = r_u32(object + 0x104);
        uint32 animation = r_u16(leader + 0x6e);
        w_u16(follower + 0x6e, (sint32)animation < count ? animation : 0);
        follower = r_u32(state + 4);
        leader = r_u32(object + 0x104);
        owner = r_u32(follower + 0x1c);
        animation = r_u16(follower + 0x6e);
        uint32 table = r_u32(owner + 0x10);
        uint32 selected = r_u32(table + animation * 4);
        sint32 current = r_s16(leader + 0x5e);
        sint32 frames = r_s16(selected + 2);
        uint32 unsigned_current = r_u16(leader + 0x5e);
        w_u16(follower + 0x5e, current < frames ? unsigned_current : 0);
    }
    follower = r_u32(state + 4);
    uint32 leader = r_u32(state);
    {
        uint32 copied[1];
        for (uint32 word = 0; word < 1; ++word)
        {
            uint32 source = leader + 0x58 + word * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
            copied[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        uint32 height = (uint32)r_s16(leader + 0x5c);
        for (uint32 word = 0; word < 1; ++word)
        {
            uint32 destination = follower + 0x58 + word * 4;
            uint32 high_address = destination + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, copied[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, copied[word] << (low_lane * 8), (0xf << low_lane) & 0xf);
        }
        w_u16(follower + 0x5c, height);
    }
    follower = r_u32(state + 4);
    leader = r_u32(state);
    {
        uint32 copied[2];
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 source = leader + 0x60 + word * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
            copied[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 destination = follower + 0x60 + word * 4;
            uint32 high_address = destination + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, copied[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, copied[word] << (low_lane * 8), (0xf << low_lane) & 0xf);
        }
    }
    if (r_s16(state + 0x1e) != 0)
        G3Function8005AB7C(object);
    if (r_s16(state + 0xe) != 0)
    {
    uint8 offset_vector[8];
    {
        uint32 copied[2];
        for (uint32 word = 0; word < 2; ++word)
        {
            uint32 source = state + 0x10 + word * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
            copied[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        for (uint32 word = 0; word < 2; ++word)
        {
            WriteLe16(offset_vector + word * 4, copied[word]);
            WriteLe16(offset_vector + word * 4 + 2, copied[word] >> 16);
        }
    }
        leader = r_u32(state);
        uint32 angle = (uint32)r_s16(leader + 0x64);
        G3VectorRotateXY(offset_vector, angle);
        G3Function8005AAAC(object, offset_vector);
    }
    uint32 distance = r_u16(state + 0xa);
    uint32 step = r_u16(state + 8);
    sint32 signed_step = r_s16(state + 8);
    w_u16(state + 0xa, distance + step);
    uint32 vector = signed_step > 0 ? state + 0x28 : state + 0x38;
    distance = (uint32)r_s16(state + 0xa);
    uint8 displacement[6];
    G3VectorScaleToLength(displacement, distance, (const uint8 *)psx_addr(vector, 6));
    leader = r_u32(state);
    {
        uint32 copied[1];
        for (uint32 word = 0; word < 1; ++word)
        {
            uint32 source = leader + 0x58 + word * 4;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
            copied[word] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        }
        uint32 height = (uint32)r_s16(leader + 0x5c);
        for (uint32 word = 0; word < 1; ++word)
        {
            uint32 destination = object + 0x58 + word * 4;
            uint32 high_address = destination + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, copied[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, copied[word] << (low_lane * 8), (0xf << low_lane) & 0xf);
        }
        w_u16(object + 0x5c, height);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = r_u16(object + 0x58 + axis * 2);
        uint32 offset = ReadLe16(displacement + axis * 2);
        w_u16(object + 0x58 + axis * 2, position + offset);
    }
    return G3Function8005AB48(object);
}
