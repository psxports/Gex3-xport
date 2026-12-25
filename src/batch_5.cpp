#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "controller_input.h"


uint32 G3Function800740B0(uint32 object)
{
    FUNCTION_MARKER(0x800740b0, "SLUS_008.06");
    w_u32(object + 0x128, 3);
    return 3;
}

uint32 G3Function8007C734(uint32 object)
{
    FUNCTION_MARKER(0x8007c734, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 extension = r_u32(descriptor + 0x1c);
    w_u32(object + 0x114, 200);
    uint32 flags = r_u32(object + 0x10);
    uint32 parent = r_u32(object + 0x2c);
    uint32 result = flags | 0x480;
    w_u32(object + 0x10, result);
    if (parent == 0)
        return result;
    for (uint32 copy = 0; copy < 2; ++copy)
    {
        uint32 source = copy == 0 ? parent + 0x58 : object + 0x58;
        uint32 destination = copy == 0 ? object + 0x120 : object + 0x88;
        uint32 upper = r_u32((source + 3) & ~uint32(3));
        uint32 lower = r_u32(source & ~uint32(3));
        uint32 shift = (source & 3) << 3;
        uint32 value = shift == 0 ? lower : (upper << (32 - shift)) | (lower >> shift);
        uint32 tail = (uint32)(sint32)r_s16(source + 4);
        uint32 high_address = destination + 3;
        uint32 high_byte = high_address & 3;
        uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
        uint32 previous = r_u32(high_address & ~uint32(3));
        w_u32(high_address & ~uint32(3), (previous & preserve) | (value >> ((3 - high_byte) << 3)));
        uint32 low_byte = destination & 3;
        preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
        previous = r_u32(destination & ~uint32(3));
        w_u32(destination & ~uint32(3), (previous & preserve) | (value << (low_byte << 3)));
        w_u16(destination + 4, tail);
    }
    descriptor = r_u32(object + 0x1c);
    uint32 data = r_u32(descriptor + 12);
    data = r_u32(data);
    uint32 motion = r_u32(data + 0x30);
    if (motion != 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x100000);
        w_u32(object + 0x128, 2);
        uint32 duration = extension != 0 ? r_u32(extension) : 240;
        w_u32(object + 0x10c, duration);
    }
    parent = r_u32(object + 0x2c);
    w_u32(object + 0x20, 0);
    result = r_u32(parent + 0x28);
    w_u32(object + 0x12c, result);
    return result;
}

uint32 G3Function80063BB4(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80063bb4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        G3Function80063C10(object);
        return 1;
    }
    if (message == 2)
    {
        G3Function80063C2C(object, frame);
        return 1;
    }
    return 0;
}

uint32 G3Function80063C10(uint32 object)
{
    FUNCTION_MARKER(0x80063c10, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x10);
    w_u16(object + 0x9e, 0);
    uint32 result = flags | 0x100080;
    w_u32(object + 0x10, result);
    return result;
}

uint32 G3Function80063C2C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80063c2c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 counter = r_u16(object + 0x9e) + 1;
    w_u16(object + 0x9e, counter);
    uint32 result = (uint32)(sint32)(sint16)(counter & 0xffff);
    if (result == 12)
        return G3Function8002A9AC(object, frame);
    return result;
}

uint32 G3Function8002A9AC(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a9ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = r_u32(object + 0x10);
    uint32 properties = r_u32(object + 0x18);
    w_u32(object + 0x10, (flags | 0x10) & 0xfffffbff);
    if ((properties & 0x200) == 0)
        G3Function8003772C(object, frame);
    uint32 game = game_progress.game_root_address;
    uint32 state = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    return G3MarkObjectForRemoval(state, object);
}

uint32 G3Function8003772C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003772c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return G3Function8003742C(object, frame);
}

uint32 G3Function8006B8CC(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b8cc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (message != 2)
        return 0;
    G3Function8006BBF4(object, frame);
    return 1;
}

uint32 G3Function80076450(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80076450, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3Function8007657C(object, frame);
        return 1;
    case 2:
        G3Function8007662C(object, game, frame);
        return 1;
    case 3:
        G3Function80076B64(object, game, frame);
        return 1;
    case 5:
        G3Function80076568(payload);
        return 1;
    case 8:
        G3Function800769D0(object, payload, frame);
        return 1;
    default:
        return 0;
    }
}

uint32 G3Function8005A2C8(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005a2c8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (message != 2)
        return 0;
    G3Function8005A308(object, frame);
    return 1;
}

uint32 G3Function80076568(uint32 object)
{
    FUNCTION_MARKER(0x80076568, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x18);
    uint32 result = flags & 0xfffff7ff;
    w_u32(object + 0x18, result);
    return result;
}

uint32 G3Function800193F8(uint32 mask, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800193f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 sequence = G3Function8001932C(mask, object, frame);
    if (sequence != 0)
        script_suspension.RunObjectScript(object, sequence, frame);
    return sequence;
}

uint32 G3Function80065D54(uint32 object, uint32 game, uint32 message, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065d54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (object == 0)
        return 1;
    uint32 extension = object + 0x104;
    uint32 descriptor = r_u32(object + 0x28);
    if (descriptor == 0)
        return 1;
    switch (message)
    {
    case 1:
        G3Function80066978(object, game, extension, descriptor, frame);
        return 1;
    case 2:
        G3Function80066AE8(object, game, extension, descriptor, frame);
        return 1;
    case 4:
    case 7:
        G3Function80066958(object, extension, frame);
        return 1;
    case 0x7e5:
        G3Function80066D68(object, game, extension, descriptor, frame);
        return 1;
    default:
        return 0;
    }
}

uint32 G3Function80066958(uint32 object, uint32 extension, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80066958, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return G3Function8006688C(object, extension, frame);
}







uint32 GameControllerVibration::ResetEffects(void)
{
    FUNCTION_MARKER(0x800810fc, "SLUS_008.06");
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        this->active[bank] = 0;
        uint32 offset = bank * 0xd0;
        for (uint32 slot = 0; slot < 4; ++slot)
        {
            w_u16(0x800a2aa2 + offset, 0);
            offset += 0x34;
        }
    }
    return 1;
}

uint32 GameControllerVibration::ResetMotorState(void)
{
    FUNCTION_MARKER(0x80081154, "SLUS_008.06");
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        this->active[bank] = 0;
        this->motor_output[bank][2] = 0;
        this->motor_output[bank][1] = 0;
        this->motor_output[bank][0] = 0;
    }
    return 1;
}

uint32 G3Function8008095C(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008095c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
    case 1:
        G3Function800809E4(object, game, frame);
        return 1;
    case 2:
        G3Function80080A58(object, game, frame);
        return 1;
    case 0x7ee:
        G3Function80080FC8(object);
        return 1;
    default:
        return 0;
    }
}

uint32 G3Function800809E4(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800809e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    w_u32(object + 0x104, 0);
    w_u32(object + 0x108, 0);
    w_u32(object + 0x10c, 0);
    w_u32(object + 0x110, 0);
    w_u32(object + 0x114, 0);
    w_u32(frame + 0x10, 0x7ff8);
    G3Function8003E518(object, 0x81c, 90, 125, frame);
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x80);
    return G3Function80080A58(object, game, frame);
}

uint32 G3Function80080FC8(uint32 object)
{
    FUNCTION_MARKER(0x80080fc8, "SLUS_008.06");
    w_u32(object + 0x114, 1);
    return 1;
}






uint32 G3Function80043E70(uint32 object, uint32 use_first)
{
    FUNCTION_MARKER(0x80043e70, "SLUS_008.06");
    uint32 state = r_u32(object + 0x24);
    uint32 model = r_u32(state + 0x1a0);
    uint32 count = (uint32)(sint32)r_s16(model + 4);
    uint32 cursor = r_u32(model + 0x14);
    uint32 other = named_resources.Get(G3ResourceGexeyes);
    uint32 end = cursor + count * uint32(12);
    if (other != 0)
    {
        uint32 chain = r_u32(other + 12);
        uint32 second = r_u32(chain + 4);
        uint32 alternate = r_u32(second + 0x14);
        uint32 first = r_u32(chain);
        uint32 source = r_u32(first + 0x14);
        if (cursor >= end)
            return source;
        uint32 destination = cursor + 8;
        source += 8;
        do
        {
            uint32 destination_flags = r_u8(destination - 1);
            uint32 source_flags = r_u8(source - 1);
            if ((destination_flags & 0xf3) == (source_flags & 0xf3))
            {
                uint32 value = use_first != 0 ? r_u32(source) : r_u32(alternate + 8);
                w_u32(destination, value);
                source += 12;
                alternate += 12;
            }
            cursor += 12;
            destination += 12;
        } while (cursor < end);
        return 0;
    }
    if (cursor >= end)
        return 0;
    uint32 destination = cursor + 8;
    do
    {
        uint32 flags = r_u8(destination - 1);
        if ((flags & 2) != 0)
        {
            w_u8(destination - 1, 1);
            w_u32(destination, 0x30ffffff);
        }
        cursor += 12;
        destination += 12;
    } while (cursor < end);
    return 0;
}

uint32 G3Function80056064(void)
{
    FUNCTION_MARKER(0x80056064, "SLUS_008.06");
    G3FillMemory80086094(0x800a2494, 0, 248);
    game_progress.ClearCameraMotion();
    game_progress.ClearCameraOverride();
    game_progress.ClearCameraOptions();
    uint32 enabled = game_progress.camera_tracking_preference;
    G3Function80056044(enabled);
    game_progress.camera_turn_scale = (uint32)(2340);
    return 2340;
}

uint32 G3Function80056044(uint32 enabled)
{
    FUNCTION_MARKER(0x80056044, "SLUS_008.06");
    game_progress.camera_tracking_mode = (uint32)(enabled != 0 ? 1 : 0);
    return 1;
}

uint32 G3Function80058298(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80058298, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
    case 0:
        G3Function8005624C(object, frame);
        return 1;
    case 1:
        G3Function800564A4(object, game, frame);
        return 1;
    case 4:
        G3Function80056894(object, game, payload, frame);
        return 1;
    case 6:
        G3Function80056064();
        return 1;
    case 7:
    {
        uint32 mode = game_progress.camera_current_state;
        if (mode == 19)
            return 0;
        return game_progress.CameraTransitionActive();
    }
    case 8:
    case 9:
        return 1;
    case 10:
        G3Function80056934(payload, frame);
        return 1;
    case 11:
        G3Function80057A34(object, game, r_s16(payload + 6), frame);
        return 1;
    case 12:
    case 13:
    {
        sint32 previous = (sint16)game_progress.camera_motion_distance;
        sint32 current = (sint16)game_progress.camera_base_distance;
        uint32 current_bits = game_progress.camera_base_distance;
        if (previous != current)
        {
            game_progress.camera_motion_distance = (uint16)(current_bits);
            G3Function80058798(0xffffffff);
        }
        uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_base_pitch;
        uint32 distance = (uint32)(sint32)(sint16)game_progress.camera_motion_distance;
        uint32 value = G3Function800571F8(angle, distance);
        sint32 saved = (sint16)game_progress.camera_motion_height;
        if (saved == (sint32)(sint16)(value & 0xffff))
            return 1;
        game_progress.camera_motion_height = (uint16)(value);
        G3Function80058798(0xffffffff);
        game_progress.UpdateCameraHeightOffset(object, (const uint8 *)game_progress.camera_follow_position.current);
        return 1;
    }
    case 16:
        G3Function8005617C(object, game, payload, frame);
        return 1;
    case 17:
    {
        uint32 mode = game_progress.camera_transition_mode;
        game_progress.camera_motion_radius = (uint32)(payload);
        game_progress.camera_motion_distance = (uint16)(payload);
        game_progress.camera_motion_radius_previous = (uint32)(payload);
        if (mode == 0)
            G3Function8005617C(object, game, 0, frame);
        return 1;
    }
    case 18:
    {
        uint32 distance = (uint32)(sint32)(sint16)game_progress.camera_motion_distance;
        uint32 angle = (uint32)(sint32)(sint16)(payload & 0xffff);
        uint32 value = G3Function800571F8(angle, distance);
        uint32 mode = game_progress.camera_transition_mode;
        game_progress.camera_motion_height = (uint16)(value);
        if (mode == 0)
            G3Function8005617C(object, game, 0, frame);
        else
        {
            G3Function80058798((sint32)mode < 51 ? uint32(0xffffffff) : uint32(32));
            game_progress.UpdateCameraHeightOffset(object, (const uint8 *)game_progress.camera_follow_position.current);
        }
        return 1;
    }
    case 19:
        game_progress.camera_motion_tilt = (uint32)(payload);
        G3Function8005617C(object, game, 0, frame);
        return 1;
    case 22:
    case 23:
        game_progress.ActivateCameraOverride(object);
        return 1;
    case 24:
    {
        if (payload != 19 && payload != 6)
            return 0;
        uint32 player = player_lifecycle.object_address;
        uint32 state = r_u32(player + 0x150);
        return state == 1 ? 1 : 0;
    }
    case 26:
        G3Function80056044(payload);
        return 1;
    default:
        return 0;
    }
}





uint32 G3Function80058798(uint32 duration)
{
    FUNCTION_MARKER(0x80058798, "SLUS_008.06");
    uint32 value = duration;
    if ((sint32)(duration << 16) <= 0)
        value = r_u16(0x8009edd0);
    game_progress.camera_radius_limit = (uint16)(value);
    uint32 flags = game_progress.camera_motion_flags;
    uint32 result = flags | 0x200;
    game_progress.camera_motion_flags = result;
    return result;
}

uint32 G3Function800571F8(uint32 angle, uint32 distance)
{
    FUNCTION_MARKER(0x800571f8, "SLUS_008.06");
    uint32 signed_angle = (uint32)(sint32)(sint16)(angle & 0xffff);
    uint32 sine = G3Function8005B590(signed_angle);
    uint32 cosine = G3Function8005B470(signed_angle);
    sint32 divisor = (sint16)(cosine & 0xffff);
    if (divisor == 0)
        return (uint32)(sint32)(sint16)(distance & 0xffff);
    sint32 scaled_distance = (sint16)(distance & 0xffff);
    sint32 signed_sine = (sint16)(sine & 0xffff);
    sint32 numerator = -(scaled_distance * signed_sine);
    uint32 quotient = (uint32)(numerator / divisor);
    return (uint32)(sint32)(sint16)(quotient & 0xffff);
}

uint32 G3Function8005624C(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005624c, "SLUS_008.06");
    G3FillMemory80086094(0x800a2494, 0, 248);
    game_progress.ClearCameraMotion();
    uint32 x = game_progress.camera_tracking.position[0];
    uint32 y = game_progress.camera_tracking.position[1];
    uint32 z = game_progress.camera_tracking.position[2];
    uint32 owner = game_progress.camera_tracking.object_address;
    uint16 source_position[3];
    source_position[0] = (uint16)x;
    source_position[1] = (uint16)y;
    source_position[2] = (uint16)z;
    for (uint32 copy = 0; copy < 2; ++copy)
    {
        uint16 *destination = copy == 0 ? game_progress.camera_follow_position.current : game_progress.camera_follow_position.previous;
        for (uint32 axis = 0; axis < 3; ++axis)
            destination[axis] = source_position[axis];
    }
    uint32 source = owner + 0xdc;
    uint32 upper = r_u32((source + 3) & ~uint32(3));
    uint32 lower = r_u32(source & ~uint32(3));
    uint32 shift = (source & 3) << 3;
    uint32 copied = shift == 0 ? lower : (upper << (32 - shift)) | (lower >> shift);
    uint32 tail = (uint32)(sint32)r_s16(source + 4);
    game_progress.camera_previous_position[0] = (uint16)copied;
    game_progress.camera_previous_position[1] = (uint16)(copied >> 16);
    game_progress.camera_previous_position[2] = (uint16)tail;
    G3InitializeCameraSmoothing((const uint8 *)source_position);
    G3WriteSmoothedCameraPosition((uint8 *)game_progress.camera_follow_position.current);
    uint32 distance_bits = game_progress.camera_base_distance;
    uint32 angle = (uint32)(sint32)(sint16)game_progress.camera_base_pitch;
    uint32 value = (uint32)(sint32)r_s16(object + 0x14);
    game_progress.camera_motion_distance = (uint16)(distance_bits);
    uint32 distance = (uint32)(sint32)(sint16)(distance_bits & 0xffff);
    game_progress.camera_motion_tilt = (uint32)(value);
    game_progress.camera_motion_radius = (uint32)(distance);
    game_progress.camera_motion_radius_previous = (uint32)(distance);
    value = r_u16(object + 0x18);
    game_progress.camera_motion_heading = (uint16)(value);
    value = r_u16(object + 0x18);
    game_progress.camera_motion_target_heading = (uint16)(value);
    uint32 projected = G3Function800571F8(angle, distance);
    game_progress.camera_motion_height = (uint16)(projected);
    uint32 height = (uint32)(sint32)(sint16)game_progress.camera_follow_position.current[2];
    uint32 origin = (uint32)(sint32)r_s16(object + 4);
    uint32 offset = origin - ((uint32)(sint32)(sint16)(projected & 0xffff) + height);
    game_progress.camera_height_offset = (uint32)(offset);
    if ((sint32)offset < -200)
        game_progress.camera_height_offset = (uint32)(0xffffff38);
    return 0xffffff38;
}





uint32 G3Function8005617C(uint32 object, uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005617c, "SLUS_008.06");
    uint32 enabled = game_progress.camera_override_active;
    uint32 frame = guest_stack - 0x18;
    if (enabled != 0)
    {
        game_progress.camera_override_active = 0;
        for (uint32 copy = 0; copy < 3; ++copy)
        {
            if (copy == 0)
            {
                game_progress.CopyCameraOverridePosition(object);
                continue;
            }
            if (copy == 1)
            {
                uint32 x = game_progress.camera_tracking.position[0];
                uint32 y = game_progress.camera_tracking.position[1];
                uint32 z = game_progress.camera_tracking.position[2];
                game_progress.camera_follow_position.current[0] = (uint16)x;
                game_progress.camera_follow_position.current[1] = (uint16)y;
                game_progress.camera_follow_position.current[2] = (uint16)z;
            }
            else
                for (uint32 axis = 0; axis < 3; ++axis)
                    game_progress.camera_follow_position.previous[axis] = game_progress.camera_follow_position.current[axis];
        }
    }
    else if (payload == 0)
        G3CalculateCameraTargetPosition((uint8 *)psx_addr(object, 6));
    uint32 value = r_u16(object);
    game_progress.camera_position[0] = (uint16)(value);
    value = r_u16(object + 2);
    game_progress.camera_position[1] = (uint16)(value);
    value = r_u16(object + 4);
    game_progress.camera_position[2] = (uint16)(value);
    return value;
}
