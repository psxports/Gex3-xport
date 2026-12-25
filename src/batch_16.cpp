#include "xport.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include <string.h>

uint32 G3Function80016F24(void)
{
    FUNCTION_MARKER(0x80016F24, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags & 0xffffff6f;
    return 1;
}

uint32 G3Function8001727C(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001727C, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x20;
    uint32 player = r_u32(game + 0x50);
    uint32 amount = r_u32(command + 8);
    uint32 state = r_u32(command + 4);
    if (amount != 0)
        G3Function8005A5F4(player, amount, frame);
    game = game_progress.game_root_address;
    costume_state.Apply(player, game, state, frame);
    return 3;
}

uint32 G3Function8005A5F4(uint32 object, uint32 amount, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005A5F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint8 parameters[16];
    for (uint32 pair = 0; pair < 2; ++pair)
    {
        uint32 source = pair << 1;
        uint32 words[2];
        words[0] = game_progress.camera_effect_defaults[source];
        words[0] = game_progress.camera_effect_defaults[source];
        words[1] = game_progress.camera_effect_defaults[source + 1];
        words[1] = game_progress.camera_effect_defaults[source + 1];
        for (uint32 word = 0; word < 2; ++word)
        {
            WriteLe16(parameters + pair * 8 + word * 4, words[word]);
            WriteLe16(parameters + pair * 8 + word * 4 + 2, words[word] >> 16);
        }
    }
    if (amount == 0)
        return 0;
    bool negative = (sint32)amount < 0;
    const uint8 *parameter_view = parameters + (negative ? 0 : 8);
    sint32 numerator = negative ? -720 : 720;
    sint32 step = numerator / (sint32)amount;
    uint32 angle = negative ? 360u : (uint32)-360;
    uint32 result = G3Function8005A700(object, parameter_view, amount, angle, (uint32)step, frame);
    if (result != 0)
    {
        uint32 data = result + 0x104;
        w_u16(data + 0x0e, 1);
        w_u16(data + 0x18, 0x1000);
        w_u16(data + 0x1a, 0);
        w_u16(data + 0x1c, 0);
        numerator = negative ? 1272 : -1272;
        uint32 rate;
        if (step == 0)
            rate = numerator < 0 ? 1u : 0xffffffff;
        else
            rate = (uint32)(numerator / step);
        w_u16(data + 0x1e, rate);
    }
    return result;
}

uint32 G3Function8005A700(uint32 object, const uint8 *parameters, uint32 amount, uint32 angle, uint32 step, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005A700, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 player = player_lifecycle.object_address;
    uint32 player_data = r_u32(player + 0x24);
    uint32 resource_copy = r_u32(player_data + 0xb4);
    uint32 effect_resource = G3FindLevelResourceByNativeName((const uint8 *)"changex_");
    uint32 words[2];
    words[0] = game_progress.camera_effect_defaults[0];
    words[0] = game_progress.camera_effect_defaults[0];
    words[1] = game_progress.camera_effect_defaults[1];
    words[1] = game_progress.camera_effect_defaults[1];
    uint8 default_parameters[8];
    for (uint32 word = 0; word < 2; ++word)
    {
        WriteLe16(default_parameters + word * 4, words[word]);
        WriteLe16(default_parameters + word * 4 + 2, words[word] >> 16);
    }
    if (amount == 0)
        return 0;
    G3Function8005A544(frame);
    if (object == 0)
        return 0;
    uint32 resource = r_u32(object + 0x1c);
    if (resource == 0 || effect_resource == 0)
        return 0;
    uint32 duplicate = G3SpawnResourceObject(object, resource, frame);
    uint32 effect = G3SpawnResourceObject(object, effect_resource, frame);
    if (duplicate == 0 || effect == 0)
        return effect;
    uint32 data = effect + 0x104;
    uint32 flags = r_u32(effect + 0x10);
    w_u32(data, object);
    w_u32(effect + 0x10, flags | 0x400);
    w_u32(data + 4, duplicate);
    w_u16(data + 8, amount);
    w_u16(data + 0x0a, angle);
    uint32 magnitude = (sint32)angle < 0 ? 0u - angle : angle;
    w_u16(data + 0x0e, 0);
    w_u16(data + 0x0c, step);
    const uint8 *parameter_view = parameters == 0 ? default_parameters : parameters;
    uint32 component = ReadLe16(parameter_view);
    w_u16(data + 0x10, component);
    component = ReadLe16(parameter_view + 2);
    w_u16(data + 0x12, component);
    component = ReadLe16(parameter_view + 4);
    w_u16(data + 0x1e, 0);
    w_u16(data + 0x14, component);
    magnitude = (uint32)(sint32)(sint16)(magnitude & 0xffff);
    uint8 displacement[6];
    G3VectorScaleToLength(displacement, magnitude, parameter_view);
    for (uint32 offset = 0; offset < 6; offset += 2)
    {
        uint32 position = r_u16(effect + 0x58 + offset);
        uint32 change = ReadLe16(displacement + offset);
        uint32 value = (sint32)angle < 0 ? position - change : position + change;
        w_u16(effect + 0x58 + offset, value);
    }
    w_u32(duplicate + 0xec, 0);
    component = r_u16(object + 0x6e);
    w_u16(duplicate + 0x6e, component);
    component = r_u16(object + 0x5e);
    w_u16(duplicate + 0x5e, component);
    uint32 source = object + 0x58;
    uint32 high_address = source + 3;
    uint32 high_lane = high_address & 3;
    uint32 low_lane = source & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
    uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
    uint32 packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    component = (uint32)r_s16(object + 0x5c);
    uint32 destination = duplicate + 0x58;
    high_address = destination + 3;
    high_lane = high_address & 3;
    low_lane = destination & 3;
    w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
    w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
    w_u16(duplicate + 0x5c, component);
    for (uint32 word = 0; word < 2; ++word)
    {
        source = object + 0x60 + (word << 2);
        high_address = source + 3;
        high_lane = high_address & 3;
        low_lane = source & 3;
        high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
        words[word] = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        destination = duplicate + 0x60 + (word << 2);
        high_address = destination + 3;
        high_lane = high_address & 3;
        low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    component = r_u16(object + 0xce);
    w_u16(duplicate + 0xce, component);
    flags = r_u32(object + 0x18);
    if ((flags & 0x10) != 0)
    {
        flags = r_u32(duplicate + 0x18);
        w_u32(duplicate + 0x18, flags | 0x10);
    }
    G3Function8005AAAC(effect, parameter_view);
    G3Function8005AB48(effect);
    flags = r_u32(duplicate + 0x10);
    w_u32(duplicate + 0x10, flags | 0x40000000);
    flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x40000000);
    flags = r_u32(duplicate + 0x18);
    w_u32(duplicate + 0x18, flags | 1);
    flags = r_u32(object + 0x18);
    w_u32(object + 0x18, flags | 1);
    w_u32(duplicate + 0xf8, data + 0x20);
    w_u32(object + 0xf8, data + 0x30);
    w_u32(resource_copy + 0x1ec, effect);
    source = r_u32(duplicate + 0x1c);
    destination = resource_copy;
    uint32 end = source + 0x40;
    do
    {
        uint32 block[4];
        for (uint32 word = 0; word < 4; ++word)
            block[word] = r_u32(source + (word << 2));
        for (uint32 word = 0; word < 4; ++word)
            w_u32(destination + (word << 2), block[word]);
        source += 0x10;
        destination += 0x10;
    } while (source != end);
    uint32 last = r_u32(source);
    w_u32(destination, last);
    resource = r_u32(duplicate + 0x1c);
    uint32 extra = r_u32(resource + 0x40);
    uint32 count = (uint32)r_s16(resource + 8);
    if (extra != 0)
        count += (uint32)r_s16(extra);
    uint32 model_copy = resource_copy + 0x44;
    source = r_u32(resource + 0x0c);
    uint32 copy_bytes = count << 2;
    if (model_copy != 0 && (sint32)copy_bytes > 0)
        memcpy(psx_addr(model_copy, copy_bytes), psx_addr(source, copy_bytes), copy_bytes);
    resource = r_u32(duplicate + 0x1c);
    sint32 animation_count = r_s16(resource + 0x0a);
    if (animation_count > 0)
    {
        source = r_u32(resource + 0x10);
        uint32 animation_copy = resource_copy + 0x84;
        uint32 animation_bytes = (uint32)animation_count << 2;
        if (animation_copy != 0)
            memcpy(psx_addr(animation_copy, animation_bytes), psx_addr(source, animation_bytes), animation_bytes);
    }
    w_u32(duplicate + 0x1c, resource_copy);
    w_u32(resource_copy + 0x0c, model_copy);
    resource = r_u32(duplicate + 0x1c);
    animation_count = r_s16(resource + 0x0a);
    uint32 animations = animation_count > 0 ? resource_copy + 0x84 : 0;
    w_u32(resource + 0x10, animations);
    return effect;
}

uint32 G3Function8005A544(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005A544, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x20;
    uint32 player_data = r_u32(player + 0x24);
    uint32 resource_copy = r_u32(player_data + 0xb4);
    uint32 effect = r_u32(resource_copy + 0x1ec);
    if (effect == 0)
        return player_data;
    uint32 owner = r_u32(effect + 0x104);
    uint32 flags = r_u32(owner + 0x10);
    w_u32(owner + 0x10, flags & 0xbfffffff);
    owner = r_u32(effect + 0x104);
    flags = r_u32(owner + 0x18);
    w_u32(owner + 0x18, flags & 0xfffffffe);
    owner = r_u32(effect + 0x104);
    w_u32(owner + 0xf8, 0);
    uint32 duplicate = r_u32(effect + 0x108);
    G3Function8002A9AC(duplicate, frame);
    flags = r_u32(effect + 0x10);
    w_u32(effect + 0x10, flags & 0xfffffbff);
    uint32 result = G3Function8002A9AC(effect, frame);
    w_u32(resource_copy + 0x1ec, 0);
    return result;
}

uint32 G3Function8005AAAC(uint32 object, const uint8 *vector)
{
    FUNCTION_MARKER(0x8005AAAC, "SLUS_008.06");
    uint32 result = 0;
    for (uint32 offset = 0; offset < 6; offset += 2)
    {
        result = (uint32)r_s16(object + 0x10c);
        uint32 component = ReadLe16(vector + offset);
        if ((sint32)result <= 0)
            component = 0u - component;
        w_u16(object + 0x12c + offset, component);
    }
    for (uint32 offset = 0; offset < 6; offset += 2)
    {
        result = (uint32)r_s16(object + 0x10c);
        uint32 component = ReadLe16(vector + offset);
        if ((sint32)result > 0)
            component = 0u - component;
        w_u16(object + 0x13c + offset, component);
    }
    return result;
}

uint32 G3Function8005AB48(uint32 object)
{
    FUNCTION_MARKER(0x8005AB48, "SLUS_008.06");
    uint32 component = 0;
    for (uint32 offset = 0; offset < 6; offset += 2)
    {
        component = r_u16(object + 0x58 + offset);
        w_u16(object + 0x134 + offset, component);
        w_u16(object + 0x124 + offset, component);
    }
    return component;
}

uint32 G3Function80017F40(uint32 context, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80017F40, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x20;
    uint32 target = r_u16(command + 4);
    uint32 position = r_u16(player + 0x58);
    w_u16(frame + 0x10, target - position);
    target = r_u16(command + 6);
    position = r_u16(player + 0x5a);
    w_u16(frame + 0x12, target - position);
    target = r_u16(command + 8);
    position = r_u16(player + 0x5c);
    w_u16(frame + 0x16, 0);
    w_u16(frame + 0x14, target - position);
    G3Function80015B50(context, frame + 0x10, frame);
    return 3;
}

uint32 G3Function80018280(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80018280, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 value = r_u32(command + 4);
    game_progress.level_scale = value;
    return 2;
}

uint32 G3Function80018508(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80018508, "SLUS_008.06");
    uint32 current = r_u32(command + 4);
    if (current == 0)
        return 2;
    uint32 entry = r_u32(current);
    while (entry != 0)
    {
        entry = r_u32(current);
        uint32 flags = r_u8(entry + 0x0c);
        current += 4;
        w_u8(entry + 0x0c, flags | 4);
        entry = r_u32(current);
    }
    return 2;
}

uint32 G3Function80018558(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80018558, "SLUS_008.06");
    uint32 current = r_u32(command + 4);
    uint32 entry = r_u32(current);
    while (entry != 0)
    {
        entry = r_u32(current);
        uint32 flags = r_u8(entry + 0x0c);
        current += 4;
        w_u8(entry + 0x0c, flags & 0xfb);
        entry = r_u32(current);
    }
    return 2;
}

uint32 G3Function800185A0(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x800185A0, "SLUS_008.06");
    uint32 placement = r_u32(command + 4);
    uint32 object;
    if (placement == 0)
        object = player_lifecycle.object_address;
    else
    {
        object = level_resources.Placement(placement).object;
        if (object == 0)
            return 3;
    }
    uint32 value = r_u8(command + 8);
    w_u16(object + 0x8e, value);
    return 3;
}

uint32 G3Function800185E4(uint32 object, uint32 command)
{
    FUNCTION_MARKER(0x800185E4, "SLUS_008.06");
    uint32 value = r_u32(command + 4);
    w_u16(object + 0xce, (sint32)value < 0 ? 0 : value);
    return 2;
}

uint32 G3Function8001887C(uint32 object, uint32 command)
{
    FUNCTION_MARKER(0x8001887C, "SLUS_008.06");
    uint32 resource = r_u32(object + 0x1c);
    uint32 animation = r_u16(command + 4);
    uint32 key = r_u16(command + 6);
    if (resource != 0)
    {
        uint32 animations = r_u32(resource + 0x10);
        if (animations != 0)
        {
            sint32 count = r_s16(resource + 0x0a);
            sint32 index = (sint16)animation;
            if (index < count)
            {
                uint32 entry = r_u32(animations + ((uint32)index << 2));
                sint32 keys = r_s16(entry + 2);
                if ((sint16)key < keys)
                {
                    w_u16(object + 0x6e, animation);
                    w_u16(object + 0x5e, key);
                }
            }
        }
    }
    return 2;
}

uint32 G3Function800192D8(uint32 entries, uint32 mask)
{
    FUNCTION_MARKER(0x800192D8, "SLUS_008.06");
    while (entries != 0)
    {
        uint32 flags = r_u32(entries);
        if (flags == 0)
            return 0;
        if ((flags & mask) != 0)
        {
            uint32 sequence = r_u32(entries + 4);
            return sequence != 0 ? sequence + 4 : 0;
        }
        entries += 8;
    }
    return 0;
}

uint32 G3Function8001932C(uint32 mask, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001932C, "SLUS_008.06");
    if (mask == 0)
        return 0;
    uint32 result = 0;
    uint32 placement = r_u32(object + 0x20);
    if (placement != 0)
    {
        uint32 entries = level_resources.Placement(placement).event_sequences;
        if (entries != 0)
            result = G3Function800192D8(entries, mask);
    }
    if (result != 0)
        return result;
    uint32 resource = r_u32(object + 0x1c);
    uint32 flags = level_resources.Resource(resource)->event_flags;
    bool search = (flags & 0x203fc000) != 0;
    if (!search)
    {
        uint32 secondary = r_u32(resource + 0x3c);
        search = (secondary & 0x200) != 0 || (flags & 0x40000000) != 0;
    }
    if (search)
    {
        resource = r_u32(object + 0x1c);
        uint32 entries = r_u32(resource + 0x38);
        if (entries != 0)
            return G3Function800192D8(entries, mask);
    }
    return 0;
}

uint32 G3Function8002B428(uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002B428, "SLUS_008.06");
    uint32 color = r_u32(level + 4);
    uint32 red = r_u8(color);
    uint32 green = r_u8(color + 1);
    uint32 blue = r_u8(color + 2);
    SetBackColor((sint32)(red >> 1), (sint32)(green >> 1), (sint32)(blue >> 1));
    uint32 high_address = color + 3;
    uint32 high_lane = high_address & 3;
    uint32 low_lane = color & 3;
    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
    uint32 low = r_masked_u32(color & 0xfffffffc, (15u << low_lane) & 15);
    uint32 packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    w_masked_u32(0x800a0d38, packed, 15);
    w_masked_u32(0x800a0d38, packed, 15);
    return packed;
}

uint32 G3Function80045C44(uint32 destination, uint32 source, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045C44, "SLUS_008.06");
    uint32 first = r_u32(source + 4);
    while (first != 0)
    {
        uint32 node = r_u32(source + 4);
        UnlinkListNode(node);
        InsertListNodeAfter(destination, node);
        first = r_u32(source + 4);
    }
    return 0;
}

uint32 G3Function8002BD74(uint32 camera, uint32 scene, uint32 active, uint32 inactive, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002BD74, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    G3FillMemory80086094(frame + 0x10, 0, 8);
    uint32 node = r_u32(active + 4);
    while (node != 0)
    {
        uint32 next = r_u32(node + 4);
        if (G3Function8003A4B8(node + 0x0c, camera, frame) == 0)
        {
            UnlinkListNode(node);
            uint32 flags = r_u8(node + 0x0b);
            w_u8(node + 0x0b, flags & 0xef);
            if ((flags & 0x20) != 0)
                InsertListNodeAfter(frame + 0x10, node);
        }
        node = next;
    }
    node = r_u32(inactive + 4);
    while (node != 0)
    {
        uint32 flags = r_u8(node + 0x0b);
        uint32 next = r_u32(node + 4);
        if ((flags & 0x20) != 0 && G3Function8003A4B8(node + 0x0c, camera, frame) != 0)
        {
            UnlinkListNode(node);
            InsertListNodeAfter(active, node);
            flags = r_u8(node + 0x0b);
            w_u8(node + 0x0b, flags | 0x10);
        }
        node = next;
    }
    return G3Function80045C44(inactive, frame + 0x10, frame);
}

void G3Function8002BE94(uint32 camera, uint32 scene, uint32 context, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002BE94, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3Function8002BD74(camera, scene, context + 0x3d0, context + 0x3c0, frame);
    G3Function8002BD74(camera, scene, context + 0x294, context + 0x284, frame);
}

uint32 G3Function8003A4B8(uint32 point, uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A4B8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        uint32 matrix = camera + 0x20 + (pass << 5);
        uint32 control0 = r_u32(matrix);
        uint32 control1 = r_u32(matrix + 4);
        xport_gte_write_control(0, control0);
        xport_gte_write_control(1, control1);
        uint32 control2 = r_u32(matrix + 8);
        uint32 control3 = r_u32(matrix + 0x0c);
        uint32 control4 = r_u32(matrix + 0x10);
        xport_gte_write_control(2, control2);
        xport_gte_write_control(3, control3);
        xport_gte_write_control(4, control4);
        xport_gte_write_data(0, r_u32(point));
        xport_gte_write_data(1, r_u32(point + 4));
        xport_gte_execute(0x486012);
        uint32 output = frame + (pass << 4);
        w_u32(output, xport_gte_read_data(25));
        w_u32(output + 4, xport_gte_read_data(26));
        w_u32(output + 8, xport_gte_read_data(27));
        if (pass == 0)
        {
            uint32 x = r_u32(frame);
            uint32 origin = r_u32(camera + 0x60);
            x -= origin;
            w_u32(frame, x);
            uint32 radius = r_u16(point + 6);
            uint32 lower = 0u - radius;
            if ((sint32)lower >= (sint32)x)
                return 0;
            uint32 upper = r_u32(camera + 0x88);
            upper += radius;
            if ((sint32)x >= (sint32)upper)
                return 0;
            uint32 y = r_u32(frame + 4);
            origin = r_u32(camera + 0x64);
            if ((sint32)lower >= (sint32)(y - origin))
                return 0;
            uint32 z = r_u32(frame + 8);
            origin = r_u32(camera + 0x68);
            if ((sint32)lower >= (sint32)(z - origin))
                return 0;
        }
        else
        {
            uint32 x = r_u32(frame + 0x10);
            uint32 origin = r_u32(camera + 0x6c);
            uint32 radius = r_u16(point + 6);
            uint32 lower = 0u - radius;
            if ((sint32)lower >= (sint32)(x - origin))
                return 0;
            uint32 y = r_u32(frame + 0x14);
            origin = r_u32(camera + 0x70);
            return (sint32)lower < (sint32)(y - origin) ? 1 : 0;
        }
    }
    return 0;
}

uint32 VectorLength(uint32 x, uint32 y, uint32 z, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x18;
    uint32 xx = x * x;
    uint32 yy = y * y;
    uint32 zz = z * z;
    uint32 squared = xx + yy + zz;
    uint32 root = G3FixedSquareRoot(squared << 4, 4);
    return (uint32)((sint32)(root + 8) >> 4);
}

uint32 G3Function8002FAB0(uint32 vector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002FAB0, "SLUS_008.06");
    uint32 x = r_u32(vector);
    uint32 y = r_u32(vector + 4);
    uint32 z = r_u32(vector + 8);
    return VectorLength(x, y, z, guest_stack);
}

uint32 G3Function8002FB10(const uint8 *vector)
{
    FUNCTION_MARKER(0x8002FB10, "SLUS_008.06");
    uint32 x = (uint32)(sint16)ReadLe16(vector);
    uint32 z = (uint32)(sint16)ReadLe16(vector + 4);
    if ((sint32)x < 0)
        x = 0u - x;
    uint32 y = (uint32)(sint16)ReadLe16(vector + 2);
    if ((sint32)z < 0)
        z = 0u - z;
    if ((sint32)y < 0)
        y = 0u - y;
    if (x > y)
    {
        uint32 swap = x;
        x = y;
        y = swap;
    }
    if (y > z)
    {
        uint32 swap = y;
        y = z;
        z = swap;
    }
    if (x > y)
    {
        uint32 swap = x;
        x = y;
        y = swap;
    }
    uint32 weighted = z * 30 + y * 12 + x * 9;
    return (uint32)((sint32)weighted >> 5);
}



uint32 G3Function8003774C(uint32 object, uint32 game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003774C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event != 2)
        return 0;
    G3Function80037F5C(object, game, frame);
    return 1;
}

uint32 G3Function80038A4C(uint32 value_pointer, uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x80038A4C, "SLUS_008.06");
    uint32 value = r_u16(value_pointer);
    sint32 difference = (sint16)((target - value) & 0xffff);
    sint32 signed_step = (sint16)(step & 0xffff);
    if (difference < -signed_step)
    {
        w_u16(value_pointer, value - step);
        return 0;
    }
    if (signed_step < difference)
    {
        w_u16(value_pointer, value + step);
        return 0;
    }
    w_u16(value_pointer, target);
    return 1;
}

uint32 G3Function8003A618(uint32 leaf, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A618, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 count = (uint32)r_s16(leaf + 0x0c);
    uint32 current = r_u32(leaf + 8);
    uint32 end = current + (count << 2);
    while (current < end)
    {
        uint32 placement = r_u32(current);
        uint32 flags = level_resources.Placement(placement).flags;
        if ((flags & 0x98) == 0 && level_resources.Placement(placement).resource != 0)
        {
            uint32 component = level_resources.Placement(placement).position[0];
            w_u16(frame + 0x10, component);
            placement = r_u32(current);
            component = level_resources.Placement(placement).position[1];
            w_u16(frame + 0x12, component);
            placement = r_u32(current);
            component = level_resources.Placement(placement).position[2];
            w_u16(frame + 0x14, component);
            placement = r_u32(current);
            uint32 descriptor = level_resources.Placement(placement).resource;
            uint32 models = level_resources.Resource(descriptor)->models;
            uint32 model = r_u32(models);
            uint32 camera = game_progress.visibility_camera_address;
            uint32 radius = (uint16)level_resources.Model(model).radius;
            w_u16(frame + 0x16, radius);
            if (G3Function8003A4B8(frame + 0x10, camera, frame) != 0)
            {
                placement = r_u32(current);
                camera = game_progress.visibility_camera_address;
                G3SpawnNearbyPlacements(placement, camera, frame);
            }
        }
        current += 4;
    }
    count = (uint32)r_s16(leaf + 0x14);
    current = r_u32(leaf + 0x10);
    end = current + (count << 2);
    while (current < end)
    {
        uint32 light = r_u32(current);
        uint32 flags = r_u8(light + 0x0b);
        if ((flags & 0x10) == 0 && (flags & 0xc0) != 0)
        {
            uint32 context = game_progress.visibility_context_address;
            uint32 anchor = context + ((flags & 0x40) != 0 ? 0x294 : 0x3d0);
            InsertListNodeAfter(anchor, light);
            light = r_u32(current);
            flags = r_u8(light + 0x0b);
            w_u8(light + 0x0b, flags | 0x10);
        }
        current += 4;
    }
    return 0;
}

uint32 G3Function8003A7A8(uint32 root, uint32 camera, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A7A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x428;
    uint32 component = r_u16(camera);
    uint32 stack = frame + 0x10;
    w_u16(0x1f800018, component);
    component = r_u16(camera + 2);
    w_u32(frame + 0x10, stack);
    w_u16(0x1f80001a, component);
    component = r_u16(camera + 4);
    stack = frame + 0x14;
    w_u32(stack, root);
    w_u16(0x1f80001c, component);
    if (root == stack)
        return component;
    for (;;)
    {
        uint32 node = r_u32(stack);
        stack -= 4;
        bool visible = true;
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            uint32 matrix = camera + 0x20 + (pass << 5);
            uint32 control0 = r_u32(matrix);
            uint32 control1 = r_u32(matrix + 4);
            xport_gte_write_control(0, control0);
            xport_gte_write_control(1, control1);
            uint32 control2 = r_u32(matrix + 8);
            uint32 control3 = r_u32(matrix + 0x0c);
            uint32 control4 = r_u32(matrix + 0x10);
            xport_gte_write_control(2, control2);
            xport_gte_write_control(3, control3);
            xport_gte_write_control(4, control4);
            xport_gte_write_data(0, r_u32(node));
            xport_gte_write_data(1, r_u32(node + 4));
            xport_gte_execute(0x486012);
            uint32 output = 0x1f800000 + pass * 0x0c;
            w_u32(output, xport_gte_read_data(25));
            w_u32(output + 4, xport_gte_read_data(26));
            w_u32(output + 8, xport_gte_read_data(27));
            uint32 x = r_u32(output);
            uint32 origin = r_u32(camera + 0x60 + pass * 0x0c);
            if (pass == 0)
            {
                x -= origin;
                w_u32(output, x);
                uint32 radius = r_u16(node + 6);
                uint32 lower = 0u - radius;
                if ((sint32)lower >= (sint32)x)
                {
                    visible = false;
                    break;
                }
                uint32 upper = r_u32(camera + 0x88);
                upper += radius;
                if ((sint32)x >= (sint32)upper)
                {
                    visible = false;
                    break;
                }
                uint32 y = r_u32(output + 4);
                origin = r_u32(camera + 0x64);
                if ((sint32)lower >= (sint32)(y - origin))
                {
                    visible = false;
                    break;
                }
                uint32 z = r_u32(output + 8);
                origin = r_u32(camera + 0x68);
                if ((sint32)lower >= (sint32)(z - origin))
                {
                    visible = false;
                    break;
                }
            }
            else
            {
                uint32 radius = r_u16(node + 6);
                uint32 lower = 0u - radius;
                if ((sint32)lower >= (sint32)(x - origin))
                {
                    visible = false;
                    break;
                }
                uint32 y = r_u32(output + 4);
                origin = r_u32(camera + 0x70);
                if ((sint32)lower >= (sint32)(y - origin))
                {
                    visible = false;
                    break;
                }
            }
        }
        if (visible)
        {
            uint32 flags = r_u16(node + 0x0e);
            if ((flags & 1) != 0)
            {
                uint32 child = r_u32(node + 0x18);
                stack += 4;
                w_u32(stack, child);
                child = r_u32(node + 0x14);
                stack += 4;
                w_u32(stack, child);
            }
            else
                G3Function8003A618(node, frame);
        }
        uint32 result = r_u32(stack);
        if (result == stack)
            return result;
    }
}

uint32 G3Function8003A9C0(uint32 level, uint32 camera, uint32 context, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003A9C0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 root = r_u32(level + 0x4c);
    if (root == 0)
        return 0;
    game_progress.visibility_context_address = context;
    game_progress.visibility_camera_address = camera;
    return G3Function8003A7A8(root, camera, frame);
}

uint32 G3Function80039F5C(uint32 owner, G3SoundEffectView state, uint32 request, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039F5C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 handle = state.Handle();
    bool create = handle == 0 && request != 0;
    if (handle != 0)
    {
        uint32 flags = state.Flags();
        if ((flags & 1) != 0)
        {
            uint32 playing = G3Function8003F0A8(handle);
            create = playing == 0 && request != 0;
            if (!create)
                handle = state.Handle();
        }
        if (!create)
        {
            if (G3Function8003F088(handle) == 0)
                return 0;
            uint32 updated;
            if (owner != 0)
            {
                uint32 radius = (uint32)(sint16)state.Radius();
                uint32 pitch = (uint32)(sint16)state.Pitch();
                uint32 volume = (uint32)(sint16)state.Volume();
                w_u32(frame + 0x10, radius);
                handle = state.Handle();
                updated = G3Function8003E7E4(owner, handle, pitch, volume, frame);
            }
            else
            {
                handle = state.Handle();
                uint32 volume = state.Volume();
                uint32 pitch = (uint32)(sint16)state.Pitch();
                updated = G3Function8003F22C(handle, volume, 0x40, pitch);
            }
            if (updated == 0 || request == 0)
            {
                handle = state.Handle();
                G3Function8003F18C(handle);
                state.SetHandle(0);
            }
            return 0;
        }
    }
    if (!create)
        return 0;
    if (owner != 0)
    {
        uint32 sound = state.Sound();
        uint32 pitch = (uint32)(sint16)state.Pitch();
        uint32 volume = (uint32)(sint16)state.Volume();
        uint32 radius = (uint32)(sint16)state.Radius();
        w_u32(frame + 0x10, radius);
        handle = G3Function8003E518(owner, sound, pitch, volume, frame);
    }
    else
    {
        uint32 sound = state.Sound();
        uint32 volume = state.Volume();
        uint32 pitch = (uint32)(sint16)state.Pitch();
        handle = G3Function8003F1C4(sound, volume, 0x40, pitch);
    }
    state.SetHandle(handle);
    return 1;
}

uint32 G3Function8003E7E4(uint32 object, uint32 handle, uint32 pitch, uint32 volume, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003E7E4, "SLUS_008.06");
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
    return G3Function8003F22C(handle, gain & 0xffff, pan & 0xffff, (uint32)(sint32)(sint16)pitch);
}

uint32 G3Function8002BCA8(uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002BCA8, "SLUS_008.06");
    uint32 current = state + 4;
    uint32 end = state + 0x284;
    w_u32(state + 0x288, 0);
    w_u32(state + 0x284, 0);
    w_u32(state + 0x290, 0);
    w_u32(state + 0x28c, 0);
    w_u32(state + 0x298, 0);
    w_u32(state + 0x294, 0);
    while (current < end)
    {
        InsertListNodeAfter(state + 0x28c, current);
        current += 0x14;
    }
    current = state + 0x2a0;
    end = state + 0x3c0;
    w_u32(state + 0x3c4, 0);
    w_u32(state + 0x3c0, 0);
    w_u32(state + 0x3cc, 0);
    w_u32(state + 0x3c8, 0);
    w_u32(state + 0x3d4, 0);
    w_u32(state + 0x3d0, 0);
    while (current < end)
    {
        InsertListNodeAfter(state + 0x3c8, current);
        current += 0x24;
    }
    w_u32(state + 0x3d8, 0);
    return 0;
}

uint32 G3Function8007E100(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007E100, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 player = r_u32(game + 0x50);
    uint32 data = r_u32(player + 0x24);
    uint32 result = r_u32(data + 0x230);
    if (result != 0)
        return result;
    player = player_lifecycle.object_address;
    uint8 direction[6];
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 offset = component << 1;
        uint32 position = r_u16(object + 0x58 + offset);
        uint32 origin = r_u16(player + 0x58 + offset);
        WriteLe16(direction + offset, position - origin);
    }
    uint32 distance = G3Function8002FB10(direction);
    result = (sint32)distance < 2000 ? 1 : 0;
    if (result != 0)
    {
        w_u32(data + 0x230, object);
        w_u16(data + 0x1b6, 0);
        w_u16(data + 0x22a, 0);
    }
    return result;
}

uint32 G3Function8006F25C(uint32 request)
{
    FUNCTION_MARKER(0x8006F25C, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 data = r_u32(player + 0x24);
    uint32 end = request + 0x20;
    uint32 destination = data + 0x13c;
    do
    {
        uint32 word0 = r_u32(request);
        uint32 word1 = r_u32(request + 4);
        uint32 word2 = r_u32(request + 8);
        uint32 word3 = r_u32(request + 0x0c);
        w_u32(destination, word0);
        w_u32(destination + 4, word1);
        w_u32(destination + 8, word2);
        w_u32(destination + 0x0c, word3);
        request += 0x10;
        destination += 0x10;
    } while (request != end);
    uint32 word0 = r_u32(request);
    uint32 word1 = r_u32(request + 4);
    uint32 word2 = r_u32(request + 8);
    w_u32(destination, word0);
    w_u32(destination + 4, word1);
    w_u32(destination + 8, word2);
    return destination;
}

void G3Function8002B9D4(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002B9D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    G3ActiveObjects active_objects(pool);
    const uint32 &object = active_objects.current;
    while (object != 0)
    {
        uint32 flags = r_u32(object + 0x14);
        bool probe = false;
        if ((flags & 0x40) != 0)
        {
            flags = r_u32(object + 0x10);
            probe = (flags & 0x200) != 0 && (flags & 0x18000000) != 0x08000000;
        }
        if (!probe)
        {
            uint32 player = player_lifecycle.object_address;
            if (object == player && r_u32(object + 0x150) != 7)
                probe = (r_u32(object + 0x128) & 0x1000) == 0;
        }
        if (probe)
        {
            flags = r_u32(object + 0x10);
            if ((flags & 0x10000000) != 0)
            {
                for (uint32 component = 0; component < 3; ++component)
                {
                    uint32 matrix = r_u32(object + 0x30);
                    uint32 position = r_u16(matrix + 0x34 + (component << 2));
                    w_u16(frame + 0x40 + (component << 1), position);
                    w_u16(frame + 0x48 + (component << 1), position);
                }
            }
            else
            {
                for (uint32 point = 0; point < 2; ++point)
                {
                    uint32 source = object + 0x58;
                    uint32 high_address = source + 3;
                    uint32 high_lane = high_address & 3;
                    uint32 low_lane = source & 3;
                    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                    uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
                    uint32 packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
                    uint32 z = (uint32)r_s16(object + 0x5c);
                    uint32 destination = frame + 0x40 + (point << 3);
                    high_address = destination + 3;
                    high_lane = high_address & 3;
                    low_lane = destination & 3;
                    w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                    w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
                    w_u16(destination + 4, z);
                }
            }
            uint32 descriptor = r_u32(object + 0x1c);
            flags = r_u32(descriptor);
            uint32 z = r_u16(frame + 0x44);
            if ((flags & 0x400) != 0)
            {
                uint32 height = r_u16(object + 0x14c);
                z -= height;
            }
            else
                z -= 0x500;
            w_u16(frame + 0x44, z);
            z = r_u16(frame + 0x4c);
            uint32 player = player_lifecycle.object_address;
            w_u16(frame + 0x4c, z + 0x100);
            if (object == player)
            {
                w_u32(frame + 0x34, 0x1f);
                uint32 mode = r_u32(object + 0x150);
                if (mode == 2)
                    w_u16(frame + 0x4c, z + 0x200);
            }
            else
                w_u32(frame + 0x34, 0x17);
            w_u32(frame + 0x24, frame + 0x40);
            w_u32(frame + 0x38, object);
            w_u32(frame + 0x28, frame + 0x48);
            flags = r_u32(object + 0x10);
            uint32 current_game = game_progress.game_root_address;
            w_u32(object + 0x10, flags | 0x40);
            collision_state.QueryObjectBuckets(frame + 0x10, current_game, frame);
            flags = r_u32(object + 0x10) & 0xffffffbf;
            w_u32(object + 0x10, flags);
            uint32 type = r_u32(frame + 0x10);
            if (type != 0)
            {
                if (type == 1)
                {
                    w_u16(object + 0xb4, 0);
                    w_u16(object + 0xb6, 0);
                    w_u16(object + 0xb8, 0x1000);
                }
                else
                {
                    bool special = false;
                    if (type == 3)
                    {
                        uint32 face = r_u32(frame + 0x14);
                        special = (r_u16(face + 6) & 0x801) == 0x800;
                    }
                    if (special)
                        flags |= 0x200000;
                    else
                        flags = r_u32(object + 0x10) & 0xffdfffff;
                    w_u32(object + 0x10, flags);
                    uint32 normal = r_u16(frame + 0x1c);
                    w_u16(object + 0xb4, normal);
                    normal = r_u16(frame + 0x1e);
                    w_u16(object + 0xb6, normal);
                    normal = r_u16(frame + 0x20);
                    w_u16(object + 0xb8, normal);
                }
            }
            player = player_lifecycle.object_address;
            if (object == player)
                G3Function8006F25C(frame + 0x10);
            uint32 source = frame + 0x40;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            uint32 packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            z = (uint32)r_s16(frame + 0x44);
            uint32 destination = object + 0xdc;
            high_address = destination + 3;
            high_lane = high_address & 3;
            low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
            w_u16(object + 0xe0, z);
        }
        flags = r_u32(object + 0x10) & 0xf7ffffff;
        w_u32(object + 0x10, flags);
        active_objects.Advance();
    }
}

void G3Function8002AD3C(uint32 record, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002AD3C, "SLUS_008.06");
    static const uint32 no_remove_0 = 0x65726f6e;
    static const uint32 no_remove_1 = 0x65766f6d;
    static const uint32 yes_remove_0 = 0x72736579;
    static const uint32 yes_remove_1 = 0x766f6d65;
    static const uint32 dude_0 = 0x65647564;
    static const uint32 dude_1 = 0x5f5f5f5f;
    static const uint32 action_0 = 0x69746361;
    static const uint32 action_1 = 0x5f5f6e6f;
    static const uint32 death_0 = 0x74616564;
    static const uint32 birth_0 = 0x74726962;
    static const uint32 death_birth_1 = 0x5f5f5f68;
    uint32 frame = guest_stack - 0x18;
    uint32 token = record + 0x0c;
    uint32 command = r_u32(token);
    uint32 expected = no_remove_0;
    if (command == expected)
    {
        uint32 second = r_u32(token + 4);
        expected = no_remove_1;
        if (second == expected)
        {
            uint32 placement = r_u32(token + 0x0c);
            if (placement != 0)
            {
                uint32 flags = level_resources.Placement(placement).flags;
                uint32 object = level_resources.Placement(placement).object;
                level_resources.Placement(placement).flags = flags | 0x2000;
                if (object != 0)
                {
                    flags = r_u32(object + 0x10);
                    w_u32(object + 0x10, flags | 0x400);
                }
            }
            return;
        }
    }
    command = r_u32(token);
    expected = yes_remove_0;
    if (command == expected)
    {
        uint32 second = r_u32(token + 4);
        expected = yes_remove_1;
        if (second == expected)
        {
            uint32 placement = r_u32(token + 0x0c);
            if (placement != 0)
            {
                uint32 flags = level_resources.Placement(placement).flags;
                uint32 object = level_resources.Placement(placement).object;
                level_resources.Placement(placement).flags = flags & 0xffffdfff;
                if (object != 0)
                {
                    flags = r_u32(object + 0x10);
                    w_u32(object + 0x10, flags & 0xfffffbff);
                }
            }
            return;
        }
    }
    else
        command = r_u32(token);
    expected = dude_0;
    if (command == expected)
    {
        uint32 second = r_u32(token + 4);
        expected = dude_1;
        if (second == expected)
        {
            uint32 placement = r_u32(token + 0x0c);
            if (placement == 0)
                return;
            uint32 object = level_resources.Placement(placement).object;
            if (object == 0)
                return;
            uint32 offset = r_u32(token + 8);
            token += offset << 2;
            command = r_u32(token);
            expected = action_0;
            if (command != expected)
                return;
            second = r_u32(token + 4);
            expected = action_1;
            if (second != expected)
                return;
            uint32 sequence = r_u32(token + 0x0c);
            script_suspension.RunObjectScript(object, sequence + 4, frame);
            return;
        }
    }
    command = r_u32(token);
    expected = death_0;
    if (command == expected)
    {
        uint32 second = r_u32(token + 4);
        expected = death_birth_1;
        if (second == expected)
        {
            uint32 placement = r_u32(token + 0x0c);
            if (placement != 0)
            {
                uint32 flags = level_resources.Placement(placement).flags;
                uint32 object = level_resources.Placement(placement).object;
                level_resources.Placement(placement).flags = flags & 0xffffdfff;
                if (object != 0)
                {
                    flags = r_u32(object + 0x10);
                    w_u32(object + 0x10, flags & 0xfffffbff);
                    object = level_resources.Placement(placement).object;
                    G3Function80038798(object, 0, 0, frame);
                }
            }
            return;
        }
    }
    else
        command = r_u32(token);
    expected = birth_0;
    if (command == expected)
    {
        uint32 second = r_u32(token + 4);
        expected = death_birth_1;
        if (second == expected)
        {
            uint32 placement = r_u32(token + 0x0c);
            if (placement != 0)
            {
                uint32 flags = level_resources.Placement(placement).flags;
                level_resources.Placement(placement).flags = flags & 0xfffffe7f;
                G3SpawnPlacement(placement, frame);
            }
        }
    }
}
