#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include <string.h>

uint32 GameControllerVibration::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800812a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    for (uint32 controller = 0; controller < 2; ++controller)
    {
        uint32 port = this->PortByte(controller);
        w_u16(frame + 0x18, port);
        uint32 supported = (uint32)PadInfoMode((sint32)port, 2, 0);
        uint32 force = 0;

        if (supported != 0)
        {
            this->active[controller] = 1;
            uint32 state = (uint32)PadGetState((sint32)port);
            uint32 motor = 0;
            uint32 total = 0;
            w_u16(frame + 0x20, state);
            for (uint32 slot = 0; slot < 4; ++slot)
            {
                uint32 effect = 0x800a2a9c + controller * 0xd0 + slot * 0x34;
                if ((r_u16(effect + 6) & 5) != 1)
                    continue;
                uint32 timer = r_u16(effect + 0xc) - 1;
                for (;;)
                {
                    w_u16(effect + 0xc, timer);
                    if ((sint32)(timer << 16) >= 0)
                        break;
                    uint32 command = r_u32(effect + 0x18);
                    uint32 opcode = r_u8(command);
                    switch (opcode)
                    {
                    case 0:
                        w_u16(effect, 1);
                        break;
                    case 1:
                        w_u16(effect, 0);
                        break;
                    case 2:
                    {
                        uint32 flags = r_u16(effect + 6);
                        w_u16(effect + 6, flags & 0xfff7);
                        uint32 amplitude = r_u8(command + 1) << 6;
                        w_u16(effect + 2, amplitude);
                        break;
                    }
                    case 3:
                    {
                        sint32 duration = r_s16(command + 4);
                        sint32 speed = r_s16(effect + 0xa);
                        sint32 product = duration * speed;
                        uint32 target = r_u8(command + 1) << 6;
                        uint32 scaled = (uint32)(product >> 12);
                        sint32 steps = (sint32)(scaled << 16) >> 16;
                        if (steps > 0)
                        {
                            uint32 current = r_u16(effect + 2);
                            uint32 difference = target - current;
                            sint32 delta = (sint32)(difference << 16) >> 16;
                            uint32 increment = (uint32)(delta / steps);
                            w_u16(effect + 0xe, target);
                            w_u16(effect + 0x12, scaled);
                            w_u16(effect + 0x10, increment);
                        }
                        else
                            w_u16(effect + 2, target);
                        uint32 flags = r_u16(effect + 6);
                        w_u16(effect + 6, flags | 8);
                        break;
                    }
                    case 4:
                        force = 1;
                        break;
                    default:
                        break;
                    }
                    uint32 command_end = r_u32(effect + 0x1c);
                    command += 6;
                    if (command >= command_end)
                    {
                        if ((r_u16(effect + 6) & 2) == 0)
                        {
                            w_u16(effect + 6, 0);
                            break;
                        }
                        command = r_u32(effect + 0x14);
                    }
                    sint32 duration = r_s16(command + 2);
                    sint32 speed = r_s16(effect + 0xa);
                    sint32 product = duration * speed;
                    w_u32(effect + 0x18, command);
                    timer = (uint32)(product >> 12);
                    w_u16(effect + 0xc, timer);
                    --timer;
                }
                if ((r_u16(effect + 6) & 8) != 0)
                {
                    uint32 remaining = r_u16(effect + 0x12) - 1;
                    w_u16(effect + 0x12, remaining);
                    if ((sint32)(remaining << 16) <= 0)
                    {
                        uint32 flags = r_u16(effect + 6);
                        uint32 target = r_u16(effect + 0xe);
                        w_u16(effect + 6, flags & 0xfff7);
                        w_u16(effect + 2, target);
                    }
                    else
                    {
                        uint32 current = r_u16(effect + 2);
                        uint32 increment = r_u16(effect + 0x10);
                        w_u16(effect + 2, current + increment);
                    }
                }
                uint32 amplitude;
                if ((r_u16(effect + 6) & 0x10) != 0)
                {
                    uint32 value = (uint32)r_s16(effect + 8);
                    uint32 outer = (uint32)r_s16(effect + 0x2e);
                    uint32 inner = (uint32)r_s16(effect + 0x30);
                    w_u32(frame + 0x10, value);
                    uint32 origin = r_u32(effect + 0x24);
                    uint32 position = r_u32(effect + 0x20);
                    w_u32(frame + 0x28, motor);
                    const uint8 *origin_view = (const uint8 *)psx_addr(origin, 6);
                    const uint8 *position_view = (const uint8 *)psx_addr(position, 6);
                    amplitude = G3Function80081194(origin_view, position_view, outer, inner, frame);
                    motor = r_u32(frame + 0x28);
                }
                else
                    amplitude = r_u16(effect + 8);
                sint32 enabled = r_s16(effect);
                if (enabled != 0 && (sint32)(amplitude << 16) > 0)
                    motor = 1;
                sint32 strength = r_s16(effect + 2);
                sint32 scale = (sint32)(amplitude << 16) >> 16;
                total += (uint32)((strength * scale) >> 12);
                if ((total & 0xffff) >= 0x3fc1)
                    total = 0x3fc0;
            }
            if (force != 0)
                total = 0x3fc0;
            uint8 *output = this->motor_output[controller];
            if (this->enabled != 0)
            {
                output[0] = (uint8)motor;
                output[1] = (uint8)(total >> 6);
            }
            else
            {
                output[1] = 0;
                output[0] = 0;
            }
            sint32 state_code = (sint32)(r_u16(frame + 0x20) << 16) >> 16;
            if (state_code == 1)
                output[2] = 0;
            if (output[2] == 0)
            {
                uint32 saved_port = r_u16(frame + 0x18);
                PadSetAct((sint32)saved_port, output, 2);
                if (state_code == 2)
                    output[2] = 1;
                if (state_code == 6 && PadSetActAlign((sint32)saved_port, this->motor_alignment) != 0)
                    output[2] = 1;
            }
        }
        else if (this->active[controller] != 0)
        {
            for (uint32 slot = 0; slot < 4; ++slot)
                w_u16(0x800a2a9c + controller * 0xd0 + slot * 0x34 + 6, 0);
            this->active[controller] = 0;
        }
    }
    uint32 mode = (uint32)PadInfoMode(0, 3, 0);
    uint32 previous = this->previous_mode;
    if (mode != previous)
    {
        this->previous_mode = mode;
        this->ResetMotorState();
    }
    return 1;
}

uint32 G3Function8008018C(uint32 object, uint32 game, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008018c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    G3Function8007F3C0(object, game, state, frame);
    uint32 object_flags = r_u32(object + 0x10);
    uint32 controls = (object_flags & 0x100) != 0 ? 0x800a0d28 : game + 0x70;
    uint32 motion = r_u32(object + 0x154);
    uint32 flags = r_u32(object + 0x14);
    uint32 selector = 0;
    motion >>= 1;
    w_u32(object + 0x14, flags | 0x40);
    while (motion != 0)
    {
        motion >>= 1;
        ++selector;
    }
    if (selector < 0x20)
    {
        uint32 target = r_u32(0x8009a178 + selector * 4);
        if (target != 0)
            G3DispatchPlayerUpdate(target, object, game, state, controls, frame);
    }
    if ((r_u16(state + 0xce) & 1) != 0 && (r_u32(object + 0x154) & 0x260088) == 0)
        w_u32(object + 0x10c, 0);
    motion = r_u32(object + 0x154);
    if ((motion & 0xf2410000) == 0)
    {
        if (motion != 0x8000)
            G3Function8008004C(object, game, state, controls);
        if ((r_u16(state + 0xce) & 1) != 0)
            G3Function8007FE80(object, game, state);
        G3Function8007FA24(object, game, state, frame);
        uint32 angle = r_u16(state + 0xc6);
        w_u16(object + 0x64, angle);
    }
    if ((r_u32(object + 0x154) & 0xf2400000) == 0)
    {
        G3Function8007F214(object);
        G3Function8007205C(object, game, state, frame);
    }
    if (r_u32(object + 0x150) == 1)
    {
        uint32 contact = player_lifecycle.contact_workspace_address;
        uint32 previous = r_u32(contact + 0xc);
        w_u32(contact + 0x10, previous);
    }
    else
    {
        uint32 contact = player_lifecycle.contact_workspace_address;
        w_u32(contact + 0x10, 0);
        w_u32(contact + 0xc, 0);
    }
    uint32 contact = player_lifecycle.contact_workspace_address;
    uint32 normal[2];
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 source = contact + 0x14 + index * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
        normal[index] = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 destination = contact + 0x1c + index * 4;
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        w_masked_u32(high_address & 0xfffffffc, normal[index] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        uint32 low_lane = destination & 3;
        w_masked_u32(destination & 0xfffffffc, normal[index] << (low_lane * 8), (15 << low_lane) & 15);
    }
    flags = r_u16(state + 0xce);
    w_u16(state + 0xce, (flags & 1) != 0 ? flags | 0x100 : flags & 0xfeff);
    if ((r_u32(object + 0x154) & 0x01028613) != 0)
    {
        uint32 orientation = r_u32(state);
        w_u16(orientation + 2, 0);
    }
    uint32 orientation = r_u32(state);
    uint32 current_game = game_progress.game_root_address;
    w_u16(orientation + 8, 0);
    orientation = r_u32(state);
    w_u16(orientation, 0);
    if ((game_progress.game_flags & 0x10) == 0 && (r_u32(object + 0x128) & 0x20000000) != 0)
    {
        G3Function8006C610(current_game);
        current_game = game_progress.game_root_address;
        uint32 value = game_progress.lives;
        game_progress.hud.Show(0, value);
        current_game = game_progress.game_root_address;
        G3Function8007446C(current_game);
        flags = r_u32(object + 0x128);
        w_u32(object + 0x128, flags & 0xdfffffff);
    }
    if ((game_progress.script_flags & 0x2000) != 0 && (r_u32(controls + 4) & 0x8000) != 0 && voice_stream.CanPlay() != 0 && voice_stream.active == 0)
    {
        uint32 key = voice_stream.debug_row;
        uint32 text = voice_stream.RowOffset(key);
        uint32 length = (uint32)(sint16)voice_stream.rows[text];
        uint32 line = voice_stream.debug_line;
        if (line == length)
        {
            uint32 next = key + 1;
            voice_stream.debug_line = 0;
            voice_stream.debug_row = next;
            if (next == 0x126)
                voice_stream.debug_row = 0;
        }
        key = voice_stream.debug_row;
        line = voice_stream.debug_line;
        voice_stream.active = (uint8)(1);
        voice_stream.StartEntry(key, line, frame);
        line = voice_stream.debug_line;
        voice_stream.current_key = (uint32)(0xffffffff);
        voice_stream.mode = (uint8)(0);
        voice_stream.debug_line = line + 1;
    }
    G3Function8007E270(object, game, state, frame);
    uint32 result = r_u32(object + 0x134) & 0x20;
    if (result != 0)
        return particle_trails.UpdateAnimation(object, state);
    return result;
}

void G3Function80012DA0(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012da0, "SLUS_008.06");
    game_text_state.Render(guest_stack - 0x18);
}

uint32 G3Function80012954(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012954, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    uint32 object = G3Function8006C914(game, frame);
    game = game_progress.game_root_address;
    uint32 level = game_progress.current_level;
    uint32 result = level - 20;
    if (level - 11 >= 5)
    {
        result = result < 3 ? 1 : 0;
        if (result == 0)
            return result;
    }
    if (object == 0)
        return result;
    result = r_u32(object + 0xec);
    if (result != 0)
        result = G3DispatchStateEvent(result, object, game, 0x7ee, 0, frame);
    return result;
}

uint32 G3Function800129CC(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800129cc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    G3Function80027118(game, frame);
    game = game_progress.game_root_address;
    uint32 flags = game_progress.main_flags;
    game_progress.game_mode = (uint16)(0);
    game_progress.main_flags = flags ^ 0x40000;
    return game;
}

uint32 G3Function80012830(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012830, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = 0;
    do
    {
        uint32 index = debug_menu_state.selected_row;
        const char *text = debug_menu_state.current_menu->rows[index].text;
        uint32 comparison = (uint32)strcmp(text, debug_sequence_choices[count].name);
        ++count;
        if (comparison == 0)
        {
            uint32 selected = debug_sequence_choices[count - 1].level;
            game_progress.main_state.choice = selected;
            break;
        }
    } while (count < 3);
    game_progress.main_state.pending = 1;
    G3Function80027584(0x17, frame);
    uint32 game = game_progress.game_root_address;
    game_progress.play_mode = (uint16)(0);
    return game;
}

uint32 G3Function80052514(const uint8 *origin, uint32 radius, uint32 angle, const uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052514, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    uint16 direction[3];
    uint16 visible_point[3];
    uint16 near_offset[3];
    uint16 far_offset[3];
    sint32 signed_angle = (sint32)(angle << 16) >> 16;
    if (signed_angle != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 target = ((uint32)output[axis * 2] | ((uint32)output[axis * 2 + 1] << 8));
            uint32 start = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
            direction[axis] = (uint16)(target - start);
        }
        G3VectorRotateXY((uint8 *)direction, (uint32)signed_angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 rotated = direction[axis];
            uint32 start = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
            visible_point[axis] = (uint16)(rotated + start);
        }
    }
    else
    {
        uint32 x = (uint32)output[0] | ((uint32)output[1] << 8);
        uint32 y = (uint32)output[2] | ((uint32)output[3] << 8);
        uint32 z = (uint32)output[4] | ((uint32)output[5] << 8);
        visible_point[0] = (uint16)(x);
        visible_point[1] = (uint16)(y);
        visible_point[2] = (uint16)(z);
    }
    uint32 first_hit = 0;
    uint32 second_hit = 0;
    uint32 disabled = game_progress.camera_height_offset;
    if (disabled == 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 target = visible_point[axis];
            uint32 start = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
            direction[axis] = (uint16)(target - start);
        }
        uint32 signed_radius = (uint32)((sint32)(radius << 16) >> 16);
        G3VectorScaleToLength((uint8 *)near_offset, signed_radius, (const uint8 *)direction);
        G3VectorScaleToLength((uint8 *)far_offset, 250, (const uint8 *)direction);
        uint16 starts[2][4];
        uint16 ends[2][4];
        G3Function80052454((uint8 *)starts[0], 0xfffffc00, (const uint8 *)near_offset, origin);
        G3Function80052454((uint8 *)starts[1], 0x400, (const uint8 *)near_offset, origin);
        G3Function80052454((uint8 *)ends[0], 0xfffffc00, (const uint8 *)far_offset, (const uint8 *)visible_point);
        G3Function80052454((uint8 *)ends[1], 0x400, (const uint8 *)far_offset, (const uint8 *)visible_point);
        uint32 game = game_progress.game_root_address;
        uint16 original_points[2][3];
        for (uint32 side = 0; side < 2; ++side)
            for (uint32 axis = 0; axis < 3; ++axis)
                original_points[side][axis] = (uint16)ends[side][axis];
        uint32 world_owner = r_u32(game + 0x48);
        uint32 world = r_u32(world_owner);
        first_hit = G3Function8006238C(world, (uint8 *)ends[0], (const uint8 *)starts[0], 1, 0, 0x1d529e8, frame);
        game = game_progress.game_root_address;
        world_owner = r_u32(game + 0x48);
        world = r_u32(world_owner);
        second_hit = G3Function8006238C(world, (uint8 *)ends[1], (const uint8 *)starts[1], 1, 0, 0x1d529e8, frame);
        uint32 hits[2] = {first_hit, second_hit};
        for (uint32 side = 0; side < 2; ++side)
        {
            if (hits[side] != 0)
            {
                uint32 difference[3];
                uint32 squared = 0;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 current = ends[side][axis];
                    uint32 previous = original_points[side][axis];
                    difference[axis] = current - previous;
                    sint32 delta = (sint32)(difference[axis] << 16) >> 16;
                    squared += (uint32)(delta * delta);
                }
                if ((sint32)squared <= 0xf423)
                    hits[side] = 0;
            }
        }
        first_hit = hits[0];
        second_hit = hits[1];
    }
    if (first_hit == 0 && second_hit == 0)
    {
        uint32 x = visible_point[0];
        uint32 y = visible_point[1];
        uint32 z = visible_point[2];
        game_progress.camera_search.visible_point[0] = (uint16)x;
        game_progress.camera_search.visible_point[1] = (uint16)y;
        game_progress.camera_search.visible_point[2] = (uint16)z;
        return 0;
    }
    if (first_hit != 0)
        return second_hit != 0 ? 3 : 1;
    return 2;
}

uint32 G3Function800528F4(const uint8 *origin, uint32 start_angle, uint32 target_angle, uint32 start_radius, uint32 target_radius, uint32 height, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800528f4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint16 point[4] = {0, 0, 0, 0};
    uint16 previous[4] = {0, 0, 0, 0};
    uint16 radial[3];
    uint32 difference = (target_angle - start_angle) & 0xfff;
    uint16 current_height = (uint16)height;
    sint32 signed_difference = difference < 0x800 ? (sint32)difference : (sint32)difference - 0x1000;
    if (signed_difference == 0)
        return 1;
    sint32 angle_step = signed_difference < 0 ? -128 : 128;
    sint32 distance = signed_difference < 0 ? -signed_difference : signed_difference;
    sint32 steps = distance / 128 + 1;
    sint32 radius_delta = ((sint32)(target_radius << 16) >> 16) - ((sint32)(start_radius << 16) >> 16);
    uint16 radius_step = (uint16)(radius_delta / steps);
    uint32 count = 0;
    uint32 current_angle = start_angle;
    uint32 current_radius = start_radius;
    sint32 initial_angle = (sint32)(start_angle << 16) >> 16;
    do
    {
        sint32 angle = (sint32)(current_angle << 16) >> 16;
        radial[0] = (uint16)current_radius;
        radial[1] = 0;
        radial[2] = current_height;
        G3VectorRotateXY((uint8 *)radial, (uint32)angle);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = radial[axis];
            uint32 base = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
            point[axis] = (uint16)(component + base);
        }
        if (angle != initial_angle)
        {
            uint32 game = game_progress.game_root_address;
            uint32 owner = r_u32(game + 0x48);
            uint32 world = r_u32(owner);
            if (G3Function80062358(world, (uint8 *)point, (const uint8 *)previous, 0, frame) != 0)
                return 0;
        }
        else
        {
            for (uint32 axis = 0; axis < 4; ++axis)
                previous[axis] = point[axis];
        }
        ++count;
        current_angle += (uint32)angle_step;
        {
            for (uint32 axis = 0; axis < 4; ++axis)
                previous[axis] = point[axis];
        }
        current_radius += radius_step;
    } while (((sint32)(count << 16) >> 16) <= steps);
    return 1;
}





uint32 G3Function800536AC(const uint8 *position, const uint8 *state, G3CameraTrackingInput *bounds, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800536ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint16 target_point[3];
    uint16 override_delta[3];
    uint16 relative[3];
    uint16 correction[3];
    uint32 game = game_progress.game_root_address;
    delta[0] = (uint8)(0);
    delta[1] = (uint8)((0) >> 8);
    delta[2] = (uint8)(0);
    delta[3] = (uint8)((0) >> 8);
    delta[4] = (uint8)(0);
    delta[5] = (uint8)((0) >> 8);
    override_delta[0] = 0;
    override_delta[1] = 0;
    override_delta[2] = 0;
    uint32 controls = game + 0x70;
    bounds->ApplyRotation(position, state, delta, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        uint32 change = ((uint32)delta[axis * 2] | ((uint32)delta[axis * 2 + 1] << 8));
        target_point[axis] = (uint16)(current + change);
    }
    if (game_progress.camera_input_override != 0 && bounds->CheckOverride(state, (const uint8 *)target_point, frame) != 0)
    {
        G3Function80053E00(position, state, bounds->target, (uint8 *)override_delta, frame);
        uint32 x = ((uint32)position[0] | ((uint32)position[1] << 8));
        uint32 change_x = override_delta[0];
        uint32 change_y = override_delta[1];
        target_point[0] = (uint16)(x + change_x);
        uint32 y = ((uint32)position[2] | ((uint32)position[3] << 8));
        target_point[1] = (uint16)(y + change_y);
        uint32 z = ((uint32)position[4] | ((uint32)position[5] << 8));
        uint32 change_z = override_delta[2];
        target_point[2] = (uint16)(z + change_z);
        delta[0] = (uint8)(change_x);
        delta[1] = (uint8)((change_x) >> 8);
        change_y = override_delta[1];
        delta[2] = (uint8)(change_y);
        delta[3] = (uint8)((change_y) >> 8);
        change_z = override_delta[2];
        delta[4] = (uint8)(change_z);
        delta[5] = (uint8)((change_z) >> 8);
    }
    uint32 options = game_progress.camera_options;
    uint32 result = options & 0x100;
    if ((options & 1) != 0)
        return result;
    if (result != 0)
    {
        result = r_u32(controls) & 2;
        if (result != 0)
            return result;
    }
    uint32 flags = game_progress.camera_motion_flags;
    bool active = (flags & 0x40) != 0;
    if (!active)
        active = game_progress.camera_motion_speed != 0;
    if (!active)
    {
        game_progress.camera_motion_flags = flags & 0xffffca1f;
        uint32 query = G3Function80052B10(0, (const uint8 *)target_point, frame);
        sint32 side = (sint32)(query << 16) >> 16;
        if (side == 0)
            return game_progress.CancelCameraSearch();
        if (side == 3)
        {
            flags = game_progress.camera_motion_flags;
            game_progress.camera_motion_flags = flags | 0x800;
        }
        if ((sint16)((uint32)delta[0] | ((uint32)delta[1] << 8)) == 0 && (sint16)((uint32)delta[2] | ((uint32)delta[3] << 8)) == 0 && (sint16)((uint32)delta[4] | ((uint32)delta[5] << 8)) == 0)
            return game_progress.camera_search.Begin((uint32)side);
        uint32 x = ((uint32)delta[0] | ((uint32)delta[1] << 8));
        uint32 y = ((uint32)delta[2] | ((uint32)delta[3] << 8));
        delta[0] = (uint8)((uint32)((sint32)(x << 16) >> 17));
        delta[1] = (uint8)(((uint32)((sint32)(x << 16) >> 17)) >> 8);
        uint32 z = ((uint32)delta[4] | ((uint32)delta[5] << 8));
        delta[2] = (uint8)((uint32)((sint32)(y << 16) >> 17));
        delta[3] = (uint8)(((uint32)((sint32)(y << 16) >> 17)) >> 8);
        delta[4] = (uint8)((uint32)((sint32)(z << 16) >> 17));
        delta[5] = (uint8)(((uint32)((sint32)(z << 16) >> 17)) >> 8);
        result = bounds->flags & 0xffffffc3;
        bounds->flags = result;
        return result;
    }
    if ((options & 0x400) != 0)
    {
        result = game_progress.camera_target_moving;
        if (result == 0)
            return result;
    }
    uint32 query = G3Function80052B10(0, (const uint8 *)target_point, frame);
    sint32 side = (sint32)(query << 16) >> 16;
    if (side == 3)
    {
        flags = game_progress.camera_motion_flags;
        game_progress.camera_motion_flags = flags | 0x800;
    }
    if (side == 0)
    {
        game_progress.camera_motion_speed = (uint32)(0);
        return game_progress.CancelCameraSearch();
    }
    uint32 count = game_progress.camera_search.count;
    flags = game_progress.camera_motion_flags;
    game_progress.camera_search.count = count + 1;
    if ((flags & 0x40) != 0)
    {
        game_progress.camera_search.Advance();
        sint32 search_angle = (sint16)game_progress.camera_search.angle;
        query = G3Function80052B10((uint32)search_angle, (const uint8 *)target_point, frame);
        if ((query << 16) == 0)
        {
            uint32 object = game_progress.camera_tracking.object_address;
            uint32 handler = r_u32(object + 0xec);
            if (handler != 0)
            {
                uint32 current_game = game_progress.game_root_address;
                G3DispatchStateEvent(handler, object, current_game, 0x7e8, frame + 0x30, frame);
            }
            game_progress.camera_search.SetTarget(state, position, (const uint8 *)psx_addr(frame + 0x30, 6), frame);
            flags = game_progress.camera_motion_flags;
            game_progress.camera_motion_flags = flags & 0xffffffbf;
        }
    }
    uint32 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        uint32 center = ((uint32)state[axis * 2] | ((uint32)state[axis * 2 + 1] << 8));
        difference[axis] = current - center;
        relative[axis] = (uint16)(difference[axis]);
    }
    uint32 x_bits = (uint32)((sint32)(difference[0] << 16) >> 16);
    uint32 y_bits = (uint32)((sint32)(difference[1] << 16) >> 16);
    uint32 current_angle = G3AngleFromXY(y_bits, x_bits);
    uint32 desired = (uint16)game_progress.camera_search.desired;
    uint32 difference_angle = (desired - current_angle) & 0xfff;
    sint32 turn = difference_angle < 0x800 ? (sint32)difference_angle : (sint32)difference_angle - 0x1000;
    sint32 magnitude = turn < 0 ? -turn : turn;
    sint32 old_speed = (sint16)game_progress.camera_motion_speed;
    uint32 step_bits = G3Function80064680((uint32)magnitude, (uint32)old_speed, 2);
    sint32 step = (sint32)(step_bits << 16) >> 16;
    uint32 speed = game_progress.camera_motion_speed + (uint32)step;
    game_progress.camera_motion_speed = (uint32)(speed);
    if ((sint32)speed < -20)
        speed = (uint32)-20;
    if ((sint32)speed >= 21)
        speed = 20;
    game_progress.camera_motion_speed = (uint32)(speed);
    if (step == 0)
    {
        uint32 absolute = (sint32)speed < 0 ? 0 - speed : speed;
        result = (sint32)absolute < 10 ? 1 : 0;
        if (result != 0)
            return result;
    }
    flags = game_progress.camera_motion_flags;
    result = flags & 0x2000;
    if ((flags & 0xc00) == 0xc00 || result != 0)
        return result;
    uint32 rotation = (uint16)game_progress.camera_motion_speed;
    if (turn > 0)
    {
        game_progress.camera_motion_flags = flags | 0x10;
        rotation = 0 - rotation;
    }
    else
        game_progress.camera_motion_flags = flags | 8;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 point = target_point[axis];
        uint32 center = ((uint32)state[axis * 2] | ((uint32)state[axis * 2 + 1] << 8));
        relative[axis] = (uint16)(point - center);
    }
    uint32 signed_rotation = (uint32)((sint32)(rotation << 16) >> 16);
    G3VectorRotateXY((uint8 *)relative, signed_rotation);
    uint32 x = relative[0];
    uint32 center_x = ((uint32)state[0] | ((uint32)state[1] << 8));
    uint32 y = relative[1];
    uint32 rotated_x = x + center_x;
    target_point[0] = (uint16)rotated_x;
    uint32 center_y = ((uint32)state[2] | ((uint32)state[3] << 8));
    uint32 z = relative[2];
    uint32 rotated_y = y + center_y;
    target_point[1] = (uint16)rotated_y;
    uint32 center_z = ((uint32)state[4] | ((uint32)state[5] << 8));
    uint32 rotated_z = z + center_z;
    target_point[2] = (uint16)rotated_z;
    uint32 old_x = ((uint32)position[0] | ((uint32)position[1] << 8));
    uint32 change_x = rotated_x - old_x;
    correction[0] = (uint16)change_x;
    uint32 old_y = ((uint32)position[2] | ((uint32)position[3] << 8));
    uint32 change_y = rotated_y - old_y;
    correction[1] = (uint16)change_y;
    uint32 old_z = ((uint32)position[4] | ((uint32)position[5] << 8));
    uint32 change_z = rotated_z - old_z;
    correction[2] = (uint16)change_z;
    uint32 previous = ((uint32)delta[0] | ((uint32)delta[1] << 8));
    delta[0] = (uint8)(previous + change_x);
    delta[1] = (uint8)((previous + change_x) >> 8);
    previous = ((uint32)delta[2] | ((uint32)delta[3] << 8));
    change_y = correction[1];
    delta[2] = (uint8)(previous + change_y);
    delta[3] = (uint8)((previous + change_y) >> 8);
    previous = ((uint32)delta[4] | ((uint32)delta[5] << 8));
    change_z = correction[2];
    result = previous + change_z;
    delta[4] = (uint8)(result);
    delta[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3Function80053E00(const uint8 *position, const uint8 *pivot, const uint16 *state, uint8 *output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80053e00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint16 relative[3];
    output[0] = 0;
    output[1] = 0;
    output[2] = 0;
    output[3] = 0;
    output[4] = 0;
    output[5] = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 target = ((uint32)pivot[axis * 2] | ((uint32)pivot[axis * 2 + 1] << 8));
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        relative[axis] = (uint16)(target - current);
    }
    uint32 length = G3VectorLength((const uint8 *)relative);
    if ((sint32)length < 801)
    {
        uint32 result = game_progress.camera_tracking_input.flags | 1;
        game_progress.camera_tracking_input.flags = (uint32)(result);
        return result;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 target = state[axis];
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        relative[axis] = (uint16)(target - current);
    }
    length = G3VectorLength((const uint8 *)relative);
    if ((sint32)length < 0)
        length = 0;
    uint32 result = (sint32)length < 61 ? 1 : 0;
    if (result == 0)
        length = 60;
    if (length == 0)
        return result;
    G3VectorScaleToLength((uint8 *)relative, length, (const uint8 *)relative);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = relative[axis];
        output[axis * 2] = (uint8)result;
        output[axis * 2 + 1] = (uint8)(result >> 8);
    }
    return result;
}



uint32 G3ComputeCameraProjection(uint8 *projected, uint8 *length, const uint8 *origin, const uint8 *target, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056c10, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint16 difference[3] = {0, 0, 0};
    uint32 root = G3SquareRoot12(0x16400000);
    uint32 magnitude = (uint32)((sint32)root >> 12);
    uint32 angle = G3AngleFromXY(256, 320);
    uint32 doubled_angle = (uint32)((sint32)(angle << 17) >> 16);
    uint32 sine = G3Function8005B590(doubled_angle);
    uint32 normalized = magnitude;
    if (sine != 0)
    {
        uint32 numerator = magnitude << 12;
        normalized = (uint32)((sint64)(sint32)numerator / (sint32)sine);
    }
    length[0] = (uint8)normalized;
    length[1] = (uint8)(normalized >> 8);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 start = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
        uint32 finish = ((uint32)target[axis * 2] | ((uint32)target[axis * 2 + 1] << 8));
        difference[axis] = (uint16)(start - finish);
    }
    sint32 signed_length = (sint16)((uint32)length[0] | ((uint32)length[1] << 8));
    G3VectorScaleToLength((uint8 *)difference, (uint32)signed_length, (const uint8 *)difference);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = difference[axis];
        uint32 finish = ((uint32)target[axis * 2] | ((uint32)target[axis * 2 + 1] << 8));
        result = component + finish;
        projected[axis * 2] = (uint8)result;
        projected[axis * 2 + 1] = (uint8)(result >> 8);
    }
    return result;
}

uint32 G3Function80053C78(const uint8 *position, uint32 object, const uint8 *state, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80053c78, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    delta[3] = 0;
    delta[4] = 0;
    delta[5] = 0;
    uint32 result = game_progress.camera_options & 0x4000;
    bool enabled = false;
    if (result == 0)
    {
        uint32 count = game_progress.camera_search.count;
        sint32 threshold = r_s32(0x8009ead0);
        if ((sint32)count >= threshold)
            enabled = true;
        else
        {
            uint32 flags = game_progress.camera_motion_flags;
            if ((flags & 0x400) != 0)
            {
                threshold = r_s32(0x8009eacc);
                if ((sint32)count >= threshold && (flags & 1) == 0)
                    enabled = true;
            }
        }
        result = game_progress.camera_motion_flags & 0x1000;
        if (result == 0)
            enabled = false;
    }
    if (!enabled)
        return result;
    uint16 target_point[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 base = ((uint32)state[axis * 2] | ((uint32)state[axis * 2 + 1] << 8));
        uint32 offset = game_progress.camera_search.offset[axis];
        target_point[axis] = (uint16)(base + offset);
    }
    uint32 query = G3Function80052B10(0, (const uint8 *)target_point, frame);
    if (query != 0)
    {
        uint32 owner = game_progress.camera_tracking.object_address;
        w_u32(frame + 0x14, 0);
        uint32 source = owner + 0x60;
        w_u32(frame + 0x10, source);
        uint8 target_rotation[8];
        G3Function80054034((uint8 *)target_point, target_rotation, (const uint8 *)target_point, state, (const uint8 *)psx_addr(source, 8), 0, frame);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 target = target_point[axis];
        uint32 current = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        result = target - current;
        delta[axis * 2] = (uint8)result;
        delta[axis * 2 + 1] = (uint8)(result >> 8);
    }
    return result;
}

uint32 G3Function80054034(uint8 *first, uint8 *second, const uint8 *camera, const uint8 *context, const uint8 *source, uint32 mode, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80054034, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    uint16 camera_point[4];
    uint16 ray_origin[3];
    uint16 difference_vector[3];
    uint8 copied[8];
    for (uint32 byte = 0; byte < 8; ++byte)
        copied[byte] = source[byte];
    for (uint32 byte = 0; byte < 8; ++byte)
        second[byte] = copied[byte];
    if (mode != 0)
    {
        uint32 differences[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 current = ((uint32)camera[axis * 2] | ((uint32)camera[axis * 2 + 1] << 8));
            uint32 base = ((uint32)context[axis * 2] | ((uint32)context[axis * 2 + 1] << 8));
            differences[axis] = current - base;
            difference_vector[axis] = (uint16)differences[axis];
        }
        uint32 x = (uint32)((sint32)(differences[0] << 16) >> 16);
        uint32 y = (uint32)((sint32)(differences[1] << 16) >> 16);
        uint32 heading = G3AngleFromXY(y, x) + 0x400;
        uint32 orientation = ((uint32)source[4] | ((uint32)source[5] << 8));
        orientation = (orientation + 0x800) & 0xfff;
        uint32 turn = G3Function80038B48(heading & 0xfff, orientation);
        uint32 signed_turn = (uint32)((sint32)(turn << 16) >> 16);
        G3VectorRotateXY((uint8 *)difference_vector, signed_turn);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 base = ((uint32)context[axis * 2] | ((uint32)context[axis * 2 + 1] << 8));
            uint32 component = difference_vector[axis];
            camera_point[axis] = (uint16)(base + component);
        }
        second[4] = (uint8)(orientation);
        second[5] = (uint8)((uint32)(orientation) >> 8);
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = ((uint32)camera[axis * 2] | ((uint32)camera[axis * 2 + 1] << 8));
            camera_point[axis] = (uint16)component;
        }
        second[0] = (uint8)(0);
        second[1] = (uint8)((uint32)(0) >> 8);
        second[2] = (uint8)(0);
        second[3] = (uint8)((uint32)(0) >> 8);
        second[4] = 0;
        second[5] = 0;
    }
    uint32 x = ((uint32)context[0] | ((uint32)context[1] << 8));
    uint32 game = game_progress.game_root_address;
    ray_origin[0] = (uint16)(x);
    uint32 y = ((uint32)context[2] | ((uint32)context[3] << 8));
    ray_origin[1] = (uint16)(y);
    uint32 z = ((uint32)context[4] | ((uint32)context[5] << 8));
    ray_origin[2] = (uint16)(z);
    uint32 owner = r_u32(game + 0x48);
    uint32 world = r_u32(owner);
    uint32 hit = G3Function80062358(world, (uint8 *)camera_point, (const uint8 *)ray_origin, 0, frame);
    uint8 trace_origin[6];
    for (uint32 byte = 0; byte < 6; ++byte)
        trace_origin[byte] = context[byte];
    uint16 trace_correction[3];
    uint16 correction[3];
    G3CameraTraceProjection(trace_origin, context, (const uint8 *)camera_point, (uint8 *)trace_correction, frame);
    if (trace_correction[0] != 0 || trace_correction[1] != 0 || trace_correction[2] != 0)
    {
        uint16 projection[3];
        uint16 radius;
        G3ComputeCameraProjection((uint8 *)projection, (uint8 *)&radius, context, (const uint8 *)camera_point, frame);
        w_u32(frame + 0x10, frame + 0x30);
        G3Function80056D30((const uint8 *)camera_point, context, (const uint8 *)projection, (const uint8 *)trace_correction, (uint8 *)correction, frame);
        hit = 1;
        uint32 x = camera_point[0];
        uint32 dx = correction[0];
        uint32 dy = correction[1];
        uint32 dz = correction[2];
        camera_point[0] = (uint16)(x + dx);
        uint32 y = camera_point[1];
        uint32 z = camera_point[2];
        camera_point[1] = (uint16)(y + dy);
        camera_point[2] = (uint16)(z + dz);
    }
    G3CalculateCameraBoundsCorrection((const uint8 *)camera_point, (uint8 *)correction);
    if (correction[0] != 0 || correction[1] != 0 || correction[2] != 0)
    {
        uint32 x = camera_point[0];
        uint32 dx = correction[0];
        uint32 dy = correction[1];
        uint32 dz = correction[2];
        camera_point[0] = (uint16)(x + dx);
        uint32 y = camera_point[1];
        uint32 z = camera_point[2];
        camera_point[1] = (uint16)(y + dy);
        camera_point[2] = (uint16)(z + dz);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = camera_point[axis];
        first[axis * 2] = (uint8)component;
        first[axis * 2 + 1] = (uint8)(component >> 8);
    }
    if (hit != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = camera_point[axis];
            uint32 base = ((uint32)context[axis * 2] | ((uint32)context[axis * 2 + 1] << 8));
            difference_vector[axis] = (uint16)(component - base);
        }
        uint32 length = G3VectorLength((const uint8 *)difference_vector);
        if ((sint32)length < 500)
            return 0;
    }
    return 1;
}

uint32 G3CameraTraceProjection(const uint8 *output, const uint8 *start, const uint8 *end, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056ea0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint16 difference[3];
    uint16 correction[3];
    uint16 projection[3];
    uint16 target[3];
    uint16 radius_value;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    delta[3] = 0;
    delta[4] = 0;
    delta[5] = 0;
    G3ComputeCameraProjection((uint8 *)projection, (uint8 *)&radius_value, start, end, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 first = ((uint32)output[axis * 2] | ((uint32)output[axis * 2 + 1] << 8));
        uint32 second = ((uint32)end[axis * 2] | ((uint32)end[axis * 2 + 1] << 8));
        difference[axis] = (uint16)(first - second);
    }
    uint32 length = G3VectorLength((const uint8 *)difference);
    if ((sint32)length >= 513)
        G3VectorScaleToLength((uint8 *)difference, 512, (const uint8 *)difference);
    uint32 x = difference[0];
    uint32 base_x = projection[0];
    uint32 y = difference[1];
    uint32 base_y = projection[1];
    target[0] = (uint16)(x + base_x);
    uint32 z = difference[2];
    uint32 base_z = projection[2];
    target[1] = (uint16)(y + base_y);
    uint32 flags = game_progress.camera_control_flags;
    target[2] = (uint16)(z + base_z);
    uint32 mask = (flags & 0x400) != 0 ? 0x1d52be8 : 0x1d529e8;
    uint32 radius = radius_value;
    uint32 game = game_progress.game_root_address;
    game_progress.camera_trace_direction = 0;
    game_progress.camera_trace_turn = 0;
    uint32 owner = r_u32(game + 0x48);
    uint32 world = r_u32(owner);
    G3Function80061078((uint8 *)correction, (const uint8 *)projection, (const uint8 *)target, radius, 0, world, mask, 0, frame);
    uint32 result = 0;
    if (correction[0] != 0 || correction[1] != 0 || correction[2] != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            result = correction[axis];
            delta[axis * 2] = (uint8)result;
            delta[axis * 2 + 1] = (uint8)(result >> 8);
        }
    }
    return result;
}

uint32 G3Function80056D30(const uint8 *point, const uint8 *origin, const uint8 *projected, const uint8 *normal, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80056d30, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint16 difference[3];
    uint16 scaled[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 base = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
        uint32 current = ((uint32)point[axis * 2] | ((uint32)point[axis * 2 + 1] << 8));
        difference[axis] = (uint16)(base - current);
    }
    uint32 length = G3VectorLength((const uint8 *)difference);
    uint32 sum[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 offset = ((uint32)normal[axis * 2] | ((uint32)normal[axis * 2 + 1] << 8));
        uint32 base = ((uint32)projected[axis * 2] | ((uint32)projected[axis * 2 + 1] << 8));
        sum[axis] = offset + base;
        w_u16(frame + 0x28 + axis * 2, sum[axis]);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 base = ((uint32)origin[axis * 2] | ((uint32)origin[axis * 2 + 1] << 8));
        scaled[axis] = (uint16)(sum[axis] - base);
    }
    uint32 signed_length = (uint32)((sint32)(length << 16) >> 16);
    G3VectorScaleToLength((uint8 *)scaled, signed_length, (const uint8 *)scaled);
    uint32 x = scaled[0];
    uint32 base_x = ((uint32)origin[0] | ((uint32)origin[1] << 8));
    uint32 corrected_x = x + base_x;
    uint32 y = scaled[1];
    w_u16(frame + 0x20, corrected_x);
    uint32 base_y = ((uint32)origin[2] | ((uint32)origin[3] << 8));
    w_u16(frame + 0x22, y + base_y);
    uint32 z = scaled[2];
    uint32 base_z = ((uint32)origin[4] | ((uint32)origin[5] << 8));
    w_u16(frame + 0x24, z + base_z);
    uint32 old_x = ((uint32)point[0] | ((uint32)point[0 + 1] << 8));
    delta[0] = (uint8)(corrected_x - old_x);
    delta[1] = (uint8)((corrected_x - old_x) >> 8);
    y = r_u16(frame + 0x22);
    uint32 old_y = ((uint32)point[2] | ((uint32)point[2 + 1] << 8));
    delta[2] = (uint8)(y - old_y);
    delta[3] = (uint8)((y - old_y) >> 8);
    z = r_u16(frame + 0x24);
    uint32 old_z = ((uint32)point[4] | ((uint32)point[4 + 1] << 8));
    uint32 result = z - old_z;
    delta[4] = (uint8)(result);
    delta[5] = (uint8)((result) >> 8);
    return result;
}

uint32 G3UpdateCameraTrace(uint32 object, const uint8 *state, const uint8 *position, uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057040, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    delta[0] = 0;
    delta[1] = 0;
    delta[2] = 0;
    delta[3] = 0;
    delta[4] = 0;
    delta[5] = 0;
    uint32 result = game_progress.camera_options & 2;
    if (result != 0)
        return result;
    G3CameraTraceProjection((const uint8 *)psx_addr(object, 6), state, position, delta, frame);
    if ((sint16)((uint32)delta[0] | ((uint32)delta[1] << 8)) == 0 && (sint16)((uint32)delta[2] | ((uint32)delta[3] << 8)) == 0 && (sint16)((uint32)delta[4] | ((uint32)delta[5] << 8)) == 0)
        return 0;
    uint32 difference[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 current = r_u16(object + axis * 2);
        uint32 base = ((uint32)position[axis * 2] | ((uint32)position[axis * 2 + 1] << 8));
        difference[axis] = current - base;
    }
    uint16 trace_delta[3];
    for (uint32 axis = 0; axis < 3; ++axis)
        trace_delta[axis] = (uint16)((uint32)delta[axis * 2] | ((uint32)delta[axis * 2 + 1] << 8));
    sint32 x = (sint32)(difference[0] << 16) >> 16;
    sint32 y = (sint32)(difference[1] << 16) >> 16;
    uint32 toward = G3AngleFromXY((uint32)-y, (uint32)-x);
    sint32 delta_y = (sint16)trace_delta[1];
    sint32 delta_x = (sint16)trace_delta[0];
    uint32 away = G3AngleFromXY((uint32)delta_y, (uint32)delta_x);
    uint32 signed_toward = (uint32)((sint32)(toward << 16) >> 16);
    uint32 signed_away = (uint32)((sint32)(away << 16) >> 16);
    uint32 angle = G3Function80038B48(signed_toward, signed_away) & 0xfff;
    game_progress.camera_trace_direction = (uint16)angle;
    if (angle >= 0x800)
        game_progress.camera_trace_direction = (uint16)(angle - 0x1000);
    delta_y = (sint16)((uint32)delta[2] | ((uint32)delta[3] << 8));
    delta_x = (sint16)((uint32)delta[0] | ((uint32)delta[1] << 8));
    away = G3AngleFromXY((uint32)-delta_y, (uint32)-delta_x);
    signed_away = (uint32)((sint32)(away << 16) >> 16);
    angle = G3Function80038B48(signed_toward, signed_away) & 0xfff;
    game_progress.camera_trace_turn = (uint16)angle;
    if (angle >= 0x800)
        game_progress.camera_trace_turn = (uint16)(angle - 0x1000);
    uint32 flags = game_progress.camera_motion_flags;
    uint32 extra = collision_state.multiple_groups;
    game_progress.camera_motion_flags = flags | 2;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ((uint32)delta[axis * 2] | ((uint32)delta[axis * 2 + 1] << 8));
        game_progress.camera_trace_delta[axis] = (uint16)component;
    }
    result = flags | 6;
    if (extra != 0)
        game_progress.camera_motion_flags = result;
    return result;
}

uint32 G3Function8005FC70(uint8 *output, const uint8 *start, const uint8 *end, const uint8 *normal)
{
    FUNCTION_MARKER(0x8005fc70, "SLUS_008.06");
    uint32 x = ((uint32)end[0] | ((uint32)end[0 + 1] << 8));
    uint32 base_x = ((uint32)start[0] | ((uint32)start[0 + 1] << 8));
    uint32 dx = x - base_x;
    w_u16(0x1f800020, dx);
    uint32 y = ((uint32)end[2] | ((uint32)end[2 + 1] << 8));
    uint32 base_y = ((uint32)start[2] | ((uint32)start[2 + 1] << 8));
    uint32 dy = y - base_y;
    w_u16(0x1f800022, dy);
    uint32 z = ((uint32)end[4] | ((uint32)end[4 + 1] << 8));
    uint32 base_z = ((uint32)start[4] | ((uint32)start[4 + 1] << 8));
    w_u16(0x1f800000, dx);
    w_u16(0x1f800002, dy);
    uint32 dz = z - base_z;
    w_u16(0x1f800024, dz);
    w_u16(0x1f800004, dz);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ((uint32)start[axis * 2] | ((uint32)start[axis * 2 + 1] << 8));
        w_u16(0x1f800006 + axis * 2, component);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = ((uint32)normal[axis * 2] | ((uint32)normal[axis * 2 + 1] << 8));
        w_u16(0x1f80000c + axis * 2, component);
    }
    uint32 direction_xy = r_u32(0x1f800020);
    uint32 direction_z_pad = r_u32(0x1f800024);
    VECTOR products = RotatePackedVector((const uint8 *)psx_addr(0x1f800000, 18), direction_xy, direction_z_pad);
    w_u32(0x1f800030, products.vx);
    w_u32(0x1f800034, products.vy);
    w_u32(0x1f800038, products.vz);
    uint32 first = r_u32(0x1f800034);
    uint32 second = r_u32(0x1f800038);
    uint32 denominator = r_u32(0x1f800030);
    uint32 factor = (first - second) << 12;
    if (denominator != 0)
    {
        uint32 numerator = 0 - factor;
        factor = (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    }
    if ((sint32)factor <= 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = ((uint32)start[axis * 2] | ((uint32)start[axis * 2 + 1] << 8));
            output[axis * 2] = (uint8)component;
            output[axis * 2 + 1] = (uint8)(component >> 8);
        }
    }
    else if ((sint32)factor >= 4096)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = ((uint32)end[axis * 2] | ((uint32)end[axis * 2 + 1] << 8));
            output[axis * 2] = (uint8)component;
            output[axis * 2 + 1] = (uint8)(component >> 8);
        }
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 component;
            if (axis == 0)
                component = r_s16(0x1f800020);
            else
            {
                uint32 raw = r_u16(0x1f800020 + axis * 2);
                component = (sint32)(raw << 16) >> 16;
            }
            uint32 product = (uint32)component * factor;
            uint32 base = ((uint32)start[axis * 2] | ((uint32)start[axis * 2 + 1] << 8));
            uint32 value = base + (uint32)((sint32)product >> 12);
            output[axis * 2] = (uint8)value;
            output[axis * 2 + 1] = (uint8)(value >> 8);
        }
    }
    return factor;
}
