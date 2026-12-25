#include <string.h>
#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"







#include "costume_state.h"




#include "level_selection.h"
#include "voice_stream.h"
#include <string.h>







static bool G3ValidLevelTransition(const uint8 *root, const uint8 *name)
{
    size_t root_length = strlen((const char *)root);
    if (root_length >= 0x30)
        return false;
    if (root_length != 0 && root[root_length - 1] == '0')
        --root_length;
    if (!G3LevelPathFits(root_length, strlen((const char *)name)))
        return false;
    uint32 level = G3FindLevelIndexNative(name);
    return !(level - 23 < 4 && root_length >= 8 && level_selection.cave_root_address == 0x8009d67c);
}

uint32 G3Function80027644(const uint8 *root, uint8 *name, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027644, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 result = (sint32)(sint16)game_progress.session_mode;
    if (result != 0)
        return result;
    if (root == 0 || name == 0)
        return 0xffffffff;
    if (!G3ValidLevelTransition(root, name))
        return 0xffffffff;
    uint32 flags = game_progress.game_flags;
    uint32 object = r_u32(game + 0x50);
    game_progress.game_flags = flags | 1;
    G3Function8006F620(object, game, frame);
    audio_state.ResetLevelAudio();
    if (!G3ValidLevelTransition(root, name))
        return 0xffffffff;
    uint8 root_name[0x30];
    uint32 length = 0;
    do
    {
        root_name[length] = root[length];
    } while (root_name[length++] != 0);
    --length;
    if (length != 0 && root_name[length - 1] == '0')
        root_name[--length] = 0;
    uint32 level = G3LoadLevel80027348(root_name, name, game, frame);
    uint32 mode = (sint32)(sint16)game_progress.session_mode;
    if (mode == 0)
    {
        uint32 previous = game_progress.current_level;
        game_progress.current_level = (uint16)(level);
        game_progress.previous_level = (uint16)(previous);
    }
    game_progress.transition_pending = (uint16)(1);
    uint8 *cursor = name;
    while (*cursor != 0)
    {
        uint32 converted = G3Lowercase800894BC(*cursor);
        *cursor++ = (uint8)converted;
    }
    uint32 comparison = (uint32)strcmp((const char *)name, "map8");
    game_progress.session_mode = (uint16)(comparison == 0 ? 2 : 1);
    result = ((level - 23) & 0xffff) < 4;
    if (result != 0)
    {
        uint32 destination = level_selection.cave_root_address;
        if (destination == 0x8009d67c && length >= 8)
            return 0xffffffff;
        if (destination != 0)
        {
            if (level_selection.TouchesTransitionStrings(destination, length + 1))
            {
                uint8 *target = level_selection.TransitionSpan(destination, length + 1);
                if (target == 0) return 0xffffffff;
                for (uint32 index = 0; index <= length; ++index)
                    target[index] = root_name[index];
            }
            else
            {
                for (uint32 index = 0; index <= length; ++index)
                    w_u8(destination + index, root_name[index]);
            }
        }
        destination = level_selection.cave_name_address;
        if (destination == 0)
            return 0;
        size_t bytes = strlen((const char *)name) + 1;
        uint8 *target = level_selection.TransitionSpan(destination, (uint32)bytes);
        if (target == 0) return 0xffffffff;
        if (target != name)
            strcpy((char *)target, (const char *)name);
        return destination;
    }
    return result;
}

uint32 G3Function8006F620(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006F620, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 data = r_u32(object + 0x24);
    uint32 linked = r_u32(data + 0x17c);
    if (linked != 0)
    {
        G3Function800740B0(linked);
        w_u32(data + 0x17c, 0);
        uint32 count = game_progress.health_current;
        sint32 limit = (sint32)(sint16)game_progress.health_maximum;
        uint32 next = count + 1;
        game_progress.health_current = (uint16)(next);
        bool clamp = limit < (sint32)(sint16)next;
        uint32 raw_limit = game_progress.health_maximum;
        if (clamp)
            game_progress.health_current = (uint16)(raw_limit);
        G3Function8007446C(game);
    }
    uint32 active = r_u32(data + 0x174);
    if (active != 0)
    {
        G3Function800737E4(object, game, frame);
        G3Function8007446C(game);
    }
    return costume_state.Apply(object, game, 0, frame);
}







uint32 G3Function8006DAF4(void)
{
    FUNCTION_MARKER(0x8006DAF4, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 data = r_u32(player + 0x24);
    uint32 result = 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 destination = r_u32(data + 0xfc + (component << 2) + index * 12);
            result = r_u32(data + 0xf0 + (component << 2));
            w_u32(destination, result);
        }
    }
    return result;
}

uint32 G3Function80043C68(uint32 old_value, uint32 new_value, uint32 model)
{
    FUNCTION_MARKER(0x80043C68, "SLUS_008.06");
    uint32 count = r_s16(model + 4);
    uint32 records = r_u32(model + 0x14);
    uint32 end = records + (((count << 1) + count) << 2);
    uint32 value_address = records + 8;
    while (records < end)
    {
        uint32 old_entry = 0x8009df80 + (old_value << 5);
        uint32 old_end = old_entry + 32;
        uint32 new_entry = 0x8009df80 + (new_value << 5);
        while (old_entry < old_end)
        {
            uint32 value = r_u32(value_address);
            uint32 expected = r_u32(old_entry);
            if (value == expected)
            {
                uint32 replacement = r_u32(new_entry);
                w_u32(value_address, replacement);
                break;
            }
            old_entry += 4;
            new_entry += 4;
        }
        records += 12;
        value_address += 12;
    }
    return 0;
}

void G3Function80043CF8(uint32 object, uint32 old_value, uint32 new_value, uint32 guest_stack, uint32 *return_value)
{
    FUNCTION_MARKER(0x80043CF8, "SLUS_008.06");
    uint32 data = r_u32(object + 0x24);
    uint32 current = r_s16(data + 0x262);
    if (current != old_value)
        return;
    uint32 model = r_u32(data + 0x1a4);
    w_u16(data + 0x262, new_value);
    if (model != 0)
    {
        uint32 result = G3Function80043C68(current, new_value, model);
        if (return_value != 0)
            *return_value = result;
    }
    model = r_u32(data + 0x1a8);
    if (model != 0)
    {
        uint32 result = G3Function80043C68(current, new_value, model);
        if (return_value != 0)
            *return_value = result;
    }
    model = r_u32(data + 0x1ac);
    if (model != 0)
    {
        uint32 result = G3Function80043C68(current, new_value, model);
        if (return_value != 0)
            *return_value = result;
    }
}

void G3Function80039834(uint32 model)
{
    FUNCTION_MARKER(0x80039834, "SLUS_008.06");
    uint32 records = r_u32(model + 0x1c);
    uint32 cursor = records + 4;
    if (records == 0)
        return;
    sint32 count = r_s32(records);
    if (count <= 0)
        return;
    uint32 index = 0;
    do
    {
        w_u32(cursor + 8, 1);
        ++index;
        count = r_s32(records);
        cursor += 12;
    } while ((sint32)(sint16)index < count);
}

uint32 G3Function800775C8(uint32 object, uint32 game)
{
    FUNCTION_MARKER(0x800775C8, "SLUS_008.06");
    uint32 player = r_u32(game + 0x50);
    uint32 flags = r_u32(object + 0x10);
    uint32 data = r_u32(player + 0x24);
    uint32 result = flags & 0xfffffbff;
    w_u32(object + 0x10, result);
    w_u32(data + 0x174, 0);
    w_u16(data + 0x178, 0);
    w_u16(data + 0x122, 0);
    w_u16(data + 0x1d6, 0);
    return result;
}

uint32 G3Function80081E08(uint32 linked, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081E08, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 state = r_u32(linked + 0x11c);
    uint32 selection = state == 1 ? 4 : state == 2 ? 1 : 3;
    game_progress.hud.Hide(8);
    G3Function800775C8(linked, game);
    uint32 player = player_lifecycle.object_address;
    G3Function80043CF8(player, selection, 0, frame, 0);
    return G3Function8002A9AC(linked, frame);
}



uint32 G3Function8003E518(uint32 object, uint32 sound, uint32 pitch, uint32 volume, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003E518, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 raw_radius = r_u32(frame + 0x48);
    if ((volume << 16) == 0)
        return 0;
    uint32 game = game_progress.game_root_address;
    uint32 camera = r_u32(game + 0x4c);
    uint32 mode = G3Function8004DABC(camera, frame);
    bool camera_relative = false;
    if (mode == 5)
    {
        game = game_progress.game_root_address;
        uint32 flags = game_progress.game_flags;
        camera_relative = (flags & 0x10) != 0;
    }
    uint32 radius;
    uint32 dx;
    uint32 dy;
    uint32 dz;
    if (camera_relative)
    {
        radius = (uint32)((sint32)(raw_radius << 16) >> 15);
        uint32 x = r_s16(object + 0x58);
        uint32 listener_x = r_s16(camera);
        uint32 y = r_s16(object + 0x5a);
        uint32 listener_y = r_s16(camera + 2);
        dx = x - listener_x;
        uint32 z = r_s16(object + 0x5c);
        uint32 listener_z = r_s16(camera + 4);
        dy = y - listener_y;
        dz = z - listener_z;
    }
    else
    {
        game = game_progress.game_root_address;
        radius = (uint32)(sint32)(sint16)raw_radius;
        uint32 listener = r_u32(game + 0x50);
        uint32 x = r_s16(object + 0x58);
        uint32 listener_x = r_s16(listener + 0x58);
        uint32 y = r_s16(object + 0x5a);
        dx = x - listener_x;
        uint32 listener_y = r_s16(listener + 0x5a);
        uint32 z = r_s16(object + 0x5c);
        uint32 listener_z = r_s16(listener + 0x5c);
        dy = y - listener_y;
        dz = z - listener_z;
    }
    uint32 squares = dx * dx + dy * dy + dz * dz;
    uint32 distance = G3FixedSquareRoot(squares, 0);
    if ((sint32)radius < (sint32)distance)
        return 0;
    uint32 angle = G3AngleFromXY(dy, dx);
    uint32 divisor = (uint32)((sint64)(sint32)radius / (sint32)(sint16)volume);
    uint32 numerator = radius - distance;
    uint32 gain = divisor == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffff) : (uint32)((sint64)(sint32)numerator / (sint32)divisor);
    uint32 heading = r_u16(camera + 0x1c);
    uint32 relative = heading - angle + 0x1c00;
    uint32 quadrant = (relative & 0xfff) >> 10;
    uint32 fraction = relative & 0x3ff;
    if ((sint32)(sint16)gain >= 128)
        gain = 127;
    uint32 pan;
    switch (quadrant)
    {
    case 0:
        pan = 63 - (fraction >> 4);
        pitch = pitch - 15 + (fraction >> 6);
        break;
    case 1:
        pan = fraction >> 4;
        pitch += fraction >> 6;
        break;
    case 2:
        pan = (fraction >> 4) | 64;
        pitch = pitch + 15 - (fraction >> 6);
        break;
    default:
        pan = 127 - (fraction >> 4);
        pitch -= fraction >> 6;
        break;
    }
    numerator = distance << 8;
    uint32 attenuation = radius == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffff) : (uint32)((sint64)(sint32)numerator / (sint32)radius);
    uint32 signed_pan = (uint32)(sint32)(sint16)pan;
    if ((sint32)signed_pan < 64)
    {
        uint32 product = (63 - signed_pan) * attenuation;
        pan = 63 - (uint32)((sint32)product >> 8);
    }
    else
    {
        uint32 product = (signed_pan - 64) * attenuation;
        pan = (uint32)((sint32)product >> 8) + 64;
    }
    return G3Function8003F1C4(sound & 0xffff, gain & 0xffff, pan & 0xffff, (uint32)(sint32)(sint16)pitch);
}

uint32 G3Function800726FC(uint32 object, uint32 game, uint32 data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800726FC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 owner = player_lifecycle.contact_workspace_address;
    G3Function800509E0((const uint8 *)psx_addr(owner + 0x1c, 6), game, frame);
    uint32 matrix = r_u32(data);
    w_u16(matrix + 8, 0);
    matrix = r_u32(data);
    w_u16(matrix, 0);
    matrix = r_u32(data);
    w_u16(matrix + 2, 0);
    w_u32(object + 0x154, 0x01000000);
    w_u16(object + 0x60, 0);
    w_u16(object + 0x62, 0);
    w_u32(object + 0x150, 0);
    w_u16(object + 0x6e, 38);
    w_u16(object + 0x5e, 0);
    for (uint32 index = 0; index < 8; ++index)
        w_u32(0x80099fb4 + index * 0x34 + 0x0c, 0);
    owner = player_lifecycle.contact_workspace_address;
    w_u32(owner + 0x10, 0);
    w_u32(owner + 0x0c, 0);
    return owner;
}

uint32 G3Function800509E0(const uint8 *vector, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800509E0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 saved = game_progress.camera_primary_matrix_address;
    uint32 words[2];
    words[0] = r_masked_u32(0x8009ea64, 15);
    words[0] = r_masked_u32(0x8009ea64, 15);
    words[1] = r_masked_u32(0x8009ea68, 15);
    words[1] = r_masked_u32(0x8009ea68, 15);
    uint8 reference[8];
    for (uint32 index = 0; index < 2; ++index)
        WriteLe32(reference + (index << 2), words[index]);
    game_progress.camera_matrix_active = 0;
    uint32 angle = G3Function8002F540(reference, vector, frame);
    game_progress.UpdateCameraMatrixScale((uint32)(sint32)(sint16)angle, frame);
    G3InitializeCameraRotation(game_progress.camera_matrix_vectors[1]);
    return SetIdentityRotation((uint8 *)psx_addr(saved, 18));
}



uint32 G3Function8002F540(const uint8 *first, const uint8 *second, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002F540, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 left = (sint16)ReadLe16(first);
    uint32 right = (sint16)ReadLe16(second);
    uint32 product_x = left * right;
    if (left == right)
    {
        left = (sint16)ReadLe16(first + 2);
        right = (sint16)ReadLe16(second + 2);
        if (left == right)
        {
            left = (sint16)ReadLe16(first + 4);
            right = (sint16)ReadLe16(second + 4);
            if (left == right)
                return 0;
        }
        left = (sint16)ReadLe16(first);
        right = (sint16)ReadLe16(second);
        product_x = left * right;
    }
    left = (sint16)ReadLe16(first + 2);
    right = (sint16)ReadLe16(second + 2);
    uint32 product_y = left * right;
    left = (sint16)ReadLe16(first + 4);
    right = (sint16)ReadLe16(second + 4);
    uint32 product_z = left * right;
    uint32 rounded = product_x + product_y + product_z + 2048;
    sint32 dot = (sint32)rounded >> 12;
    if (dot > 4096)
        dot = 4096;
    if (dot < -4096)
        dot = -4096;
    uint32 square = (uint32)dot * (uint32)dot;
    uint32 remainder = 4096u - (uint32)((sint32)square >> 12);
    uint32 root = G3SquareRoot12(remainder);
    uint32 angle = G3AngleFromXY(root, (uint32)dot);
    return (uint32)(sint32)(sint16)angle;
}



uint8 *G3SplitLevelName(uint8 *root, uint8 *name, uint32 text, const uint8 *native_text)
{
    FUNCTION_MARKER(0x800274d8, "SLUS_008.06");
    uint32 character = native_text != 0 ? *native_text : r_u8(text);
    uint32 index = 0;
    while (character != 0 && index < 13)
    {
        name[index] = 0;
        root[index] = 0;
        character = native_text != 0 ? *native_text : r_u8(text);
        if (character == 32 || character == 9 || character == 10 || character == 95)
            break;
        if (character - 48u < 10)
            name[index] = (uint8)character;
        else
        {
            root[index] = (uint8)character;
            character = native_text != 0 ? *native_text : r_u8(text);
            name[index] = (uint8)character;
        }
        text += 1;
        if (native_text != 0) ++native_text;
        character = native_text != 0 ? *native_text : r_u8(text);
        index += 1;
    }
    root[index] = 0;
    name[index] = 0;
    return name + index;
}

uint32 G3Function80012720(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012720, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 index = debug_menu_state.selected_row;
    const uint8 *text = (const uint8 *)debug_menu_state.current_menu->rows[index].text;
    uint8 root[16];
    uint8 name[16];
    G3SplitLevelName(root, name, 0, text);
    uint32 game = game_progress.game_root_address;
    G3Function80027644(root, name, game, frame);
    game = game_progress.game_root_address;
    game_progress.play_mode = (uint16)(0);
    return game;
}

uint32 G3Function80027584(uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027584, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint8 root[16];
    uint8 name[16];
    G3SplitLevelName(root, name, 0, G3LevelName(state));
    uint32 game = game_progress.game_root_address;
    return G3Function80027644(root, name, game, frame);
}

uint32 G3Function8001278C(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001278C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = 0;
    do
    {
        uint32 index = debug_menu_state.selected_row;
        const char *text = debug_menu_state.current_menu->rows[index].text;
        uint32 comparison = (uint32)strcmp(text, debug_level_choices[count].name);
        count += 1;
        if (comparison == 0)
        {
            uint32 level = debug_level_choices[count - 1].level;
            game_progress.main_state.choice = level;
            break;
        }
    } while (count < 13);
    game_progress.main_state.pending = 1;
    G3Function80027584(0x17, frame);
    uint32 game = game_progress.game_root_address;
    game_progress.play_mode = (uint16)(0);
    return game;
}


uint32 G3Function80027904(uint32 records, uint32 key)
{
    FUNCTION_MARKER(0x80027904, "SLUS_008.06");
    uint32 words = r_u32(records + 8);
    uint32 current = records + 0x0c;
    uint32 end = records + (words << 2);
    if (current >= end)
        return 0;
    do
    {
        uint32 value = r_u32(current);
        if (value == key)
            return current;
        uint32 size = r_u32(current + 8);
        current += size << 2;
    } while (current < end);
    return 0;
}

uint32 G3Function80014F00(uint32 game)
{
    FUNCTION_MARKER(0x80014F00, "SLUS_008.06");
    uint32 flags = game_progress.main_flags;
    if ((flags & 8) != 0)
        return (uint32)(sint16)game_progress.camera_vectors[1][2];
    uint32 resource = r_u32(game + 0x4c);
    return (uint32)r_s16(resource + 0x1c);
}

uint32 G3Function800152A4(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800152A4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = r_u32(command + 4);
    if (placement != 0)
        G3DisablePlacement(placement, frame);
    return 2;
}

uint32 G3Function800152D4(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800152D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = r_u32(command + 4);
    if (placement != 0)
        G3EnablePlacement(placement, frame);
    return 2;
}


uint32 G3Function800153C8(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800153C8, "SLUS_008.06");
    (void)guest_stack;
    uint32 kind = r_u32(command + 4);
    script_suspension.ScheduleCallback(object, kind, 0, 0, command + 8);
    return 0;
}

uint32 G3Function800175B0(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800175B0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 list = r_u32(command + 4);
    sint32 count = r_s32(list);
    uint32 current = list + 4;
    uint32 index = 0;
    if (count > 0)
    {
        do
        {
            uint32 placement = r_u32(current);
            current += 4;
            index += 1;
            G3DisablePlacement(placement, frame);
        } while ((sint32)index < count);
    }
    return 2;
}

uint32 G3Function80017618(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80017618, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 list = r_u32(command + 4);
    sint32 count = r_s32(list);
    uint32 current = list + 4;
    uint32 index = 0;
    if (count > 0)
    {
        do
        {
            uint32 placement = r_u32(current);
            current += 4;
            index += 1;
            G3EnablePlacement(placement, frame);
        } while ((sint32)index < count);
    }
    return 2;
}

uint32 G3Function8001553C(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001553C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = r_u32(command + 4);
    if (placement != 0 || object == 0)
    {
        object = level_resources.Placement(placement).object;
        if (object == 0)
            return 3;
    }
    uint32 target = r_u32(object + 0xec);
    if (target != 0)
    {
        uint32 game = game_progress.game_root_address;
        uint32 payload = r_u32(command + 8);
        G3DispatchStateEvent(target, object, game, 9, payload, frame);
    }
    return 3;
}

uint32 G3Function80015600(uint32 object, uint32 command)
{
    FUNCTION_MARKER(0x80015600, "SLUS_008.06");
    uint32 value = r_u8(command + 4);
    w_u16(object + 0x8e, value);
    return 2;
}

uint32 G3Function800157DC(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800157DC, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x18;
    uint32 state = r_u32(command + 4);
    uint32 camera = r_u32(game + 0x4c);
    G3Function80013CDC(camera, state, frame);
    return 2;
}

uint32 G3Function8001586C(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x8001586C, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 direction = r_u32(command + 4);
    uint32 camera = r_u32(game + 0x4c);
    G3Function80014288(camera, direction);
    return 2;
}

uint32 G3Function800158AC(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800158AC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    uint32 index = r_u32(command + 4);
    uint32 value = r_u32(command + 8);
    uint32 camera = r_u32(game + 0x4c);
    G3Function800140E4(camera, index, value, frame);
    return 3;
}

uint32 G3Function8004D784(uint32 camera, uint32 game, uint32 delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004D784, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = game_progress.camera_control_flags;
    game_progress.camera_control_flags = flags & 0xfffffdff;
    game_progress.UpdateTrackedCameraPosition(1, frame);
    uint32 state = game_progress.camera_current_state;
    G3CameraHandler target = G3CameraStateHandler(state);
    if (target == 0)
        return 0;
    uint32 result = G3InvokeCameraHandler(target, camera, game, 11, delta, frame);
    if (result == 0)
    {
        for (uint32 offset = 0; offset < 6; offset += 2)
        {
            uint32 component = r_u16(camera + offset);
            uint32 change = r_u16(delta + offset);
            result = component + change;
            w_u16(camera + offset, result);
        }
    }
    return result;
}

uint32 G3Function80015B50(uint32 context, uint32 delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015B50, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 game = game_progress.game_root_address;
    uint32 object = r_u32(game + 0x50);
    uint32 target = r_u32(object + 0xec);
    G3DispatchStateEvent(target, object, game, 13, delta, frame);
    game = game_progress.game_root_address;
    uint32 camera = r_u32(game + 0x4c);
    return G3Function8004D784(camera, game, delta, frame);
}

uint32 G3Function80015CCC(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80015CCC, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 value = r_u32(command + 4);
    uint32 camera = r_u32(game + 0x4c);
    G3Function8004D8B0(camera, value);
    return 2;
}





uint32 G3Function8003EAB0(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003EAB0, "SLUS_008.06");
    uint32 kind = r_u32(command + 4);
    if (kind == 25)
    {
        uint32 sequence = r_u32(command + 8);
        uint32 index = r_u32(command + 0x0c);
        audio_state.PlayScriptSequence(sequence, index);
        return command + 0x10;
    }
    if (kind == 86)
    {
        uint32 index = (uint32)r_s16(command + 8);
        uint32 value = (uint32)r_s16(command + 0x0c);
        audio_state.SetScriptVariable(index, value);
        return command + 0x10;
    }
    return command + 0x0c;
}

uint32 G3Function80015DF0(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015DF0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 value = r_u32(command);
    w_u32(frame + 0x14, value);
    value = r_u32(command + 4);
    w_u32(frame + 0x18, value);
    value = r_u32(command + 8);
    w_u32(frame + 0x1c, value);
    G3Function8003EAB0(frame + 0x10, frame);
    return 3;
}

uint32 G3Function80015F4C(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80015F4C, "SLUS_008.06");
    uint32 count = r_u32(command + 4);
    if ((sint32)count <= 0)
        return 0;
    w_u32(command + 4, count - 1);
    return 2;
}

uint32 G3Function8001609C(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001609C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = r_u32(command + 4);
    if (placement == 0)
    {
        uint32 player = player_lifecycle.object_address;
        uint32 value = script_suspension.saved_player_mode;
        w_u32(player + 0x150, value);
        return 2;
    }
    uint32 flags = level_resources.Placement(placement).flags;
    level_resources.Placement(placement).flags = flags & 0xfffffeff;
    placement = r_u32(command + 4);
    uint32 object = level_resources.Placement(placement).object;
    if (object != 0)
    {
        if ((flags & 0x100) != 0)
        {
            uint32 target = r_u32(object + 0xec);
            if (target != 0)
            {
                uint32 game = game_progress.game_root_address;
                G3DispatchStateEvent(target, object, game, 21, 0, frame);
            }
        }
        flags = r_u32(object + 0x10);
        flags &= 0xff7fffff;
        w_u32(object + 0x10, flags);
        if ((flags & 0x100000) == 0)
        {
            flags = r_u32(object + 0x14);
            if ((flags & 0x10000) == 0)
                w_u32(object + 0x14, flags | 0x1000);
        }
    }
    return 2;
}

uint32 G3Function800168E8(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x800168E8, "SLUS_008.06");
    uint32 target = r_u32(command + 4);
    uint32 flags = r_u16(target);
    w_u16(target, flags | 1);
    return 2;
}

uint32 G3Function80016908(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80016908, "SLUS_008.06");
    uint32 target = r_u32(command + 4);
    uint32 flags = r_u16(target);
    w_u16(target, flags & 0xfffe);
    return 2;
}

uint32 G3Function80016928(uint32 object)
{
    FUNCTION_MARKER(0x80016928, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x18);
    if ((flags & 4) == 0)
    {
        flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x20000000);
    }
    return 1;
}

uint32 G3Function80016954(uint32 object)
{
    FUNCTION_MARKER(0x80016954, "SLUS_008.06");
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags & 0xdfffffff);
    return 1;
}

uint32 G3Function80016970(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80016970, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 value = r_u32(command + 4);
    w_u32(game + 0x6788, value);
    return 2;
}
