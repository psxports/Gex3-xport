#include "xport.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 G3Function8002BEEC(uint32 object, uint32 sphere, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002BEEC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    G3FillMemory80086094(frame + 0x18, 0, 8);
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 offset = component << 1;
        uint32 center = r_u16(sphere + offset);
        uint32 position = r_u16(object + 0x58 + offset);
        w_u16(frame + 0x18 + offset, center - position);
    }
    uint32 words[2];
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 source = frame + 0x18 + (word << 2);
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
        words[word] = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 word = 0; word < 2; ++word)
    {
        uint32 destination = frame + 0x10 + (word << 2);
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15u << low_lane) & 15);
    }
    uint32 x = (uint32)r_s16(frame + 0x10);
    uint32 xx = x * x;
    uint32 y = (uint32)r_s16(frame + 0x12);
    uint32 yy = y * y;
    uint32 z = (uint32)r_s16(frame + 0x14);
    uint32 zz = z * z;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 index = (uint32)r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models + (index << 2));
    uint32 radius = r_u16(sphere + 6);
    uint32 model_radius = (uint32)level_resources.Model(model).radius;
    radius += model_radius;
    uint32 limit = radius * radius;
    uint32 distance = xx + yy + zz;
    return (sint32)distance < (sint32)limit ? 1 : 0;
}

void G3Function8002BFF0(uint32 context, uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002BFF0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    G3ActiveObjects active_objects(pool);
    const uint32 &object = active_objects.current;
    while (object != 0)
    {
        w_u32(object + 0xd0, 0);
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            uint32 light = r_u32(context + (pass == 0 ? 0x3d4 : 0x298));
            while (light != 0)
            {
                if (G3Function8002BEEC(object, light + 0x0c, frame) != 0)
                {
                    sint32 magnitudes[3];
                    for (uint32 component = 0; component < 3; ++component)
                    {
                        uint32 offset = component << 1;
                        uint32 position = r_u16(object + 0x58 + offset);
                        uint32 center = r_u16(light + (pass == 0 ? 0x14 : 0x0c) + offset);
                        uint32 difference = position - center;
                        w_u16(frame + 0x10 + offset, difference);
                        sint32 narrowed = (sint16)difference;
                        uint32 magnitude = narrowed < 0 ? 0u - (uint32)narrowed : (uint32)narrowed;
                        magnitudes[component] = (sint16)magnitude;
                    }
                    for (uint32 i = 1; i < 3; ++i)
                    {
                        for (uint32 j = i; j != 0 && magnitudes[j] < magnitudes[j - 1]; --j)
                        {
                            sint32 temporary = magnitudes[j];
                            magnitudes[j] = magnitudes[j - 1];
                            magnitudes[j - 1] = temporary;
                        }
                    }
                    uint32 weighted = (uint32)magnitudes[2] * 30u + (uint32)magnitudes[1] * 12u + (uint32)magnitudes[0] * 9u;
                    if ((sint32)weighted < 0)
                        weighted += 7;
                    sint32 length = (sint32)weighted >> 3;
                    if (length != 0)
                    {
                        uint32 normalized[3];
                        for (uint32 component = 0; component < 3; ++component)
                        {
                            uint32 numerator = (uint32)r_s16(frame + 0x10 + (component << 1)) << 14;
                            normalized[component] = (uint32)((sint64)(sint32)numerator / length);
                        }
                        for (uint32 component = 0; component < 3; ++component)
                            w_u16(frame + 0x10 + (component << 1), normalized[component]);
                    }
                    uint32 dot = 0;
                    bool accepted = true;
                    if (pass == 0)
                    {
                        uint32 products = 0;
                        for (uint32 component = 0; component < 3; ++component)
                        {
                            uint32 direction = (uint32)r_s16(frame + 0x10 + (component << 1));
                            uint32 axis = (uint32)r_s16(light + 0x1a + (component << 1));
                            products += direction * axis;
                        }
                        uint32 threshold = (uint32)r_s16(light + 0x20);
                        dot = (uint32)((sint32)products >> 12);
                        accepted = (sint32)dot >= (sint32)threshold;
                    }
                    if (accepted)
                    {
                        w_u32(object + 0xd0, light);
                        uint32 direction = r_u16(frame + 0x10);
                        w_u16(object + 0xd4, 0u - direction);
                        direction = r_u16(frame + 0x12);
                        w_u16(object + 0xd6, 0u - direction);
                        direction = r_u16(frame + 0x14);
                        if (pass == 0)
                        {
                            w_u16(object + 0xd8, 0u - direction);
                            uint32 threshold = (uint32)r_s16(light + 0x20);
                            uint32 scale = (uint32)r_s16(light + 0x22);
                            uint32 intensity = (dot - threshold) * scale;
                            w_u16(object + 0xda, (sint32)intensity < 0x1001 ? intensity : 0x1000);
                        }
                        else
                        {
                            w_u16(object + 0xda, 0x1000);
                            w_u16(object + 0xd8, 0u - direction);
                        }
                    }
                }
                light = r_u32(light + 4);
            }
        }
        active_objects.Advance();
    }
}

uint32 G3Function800388C8(uint32 contact, uint8 *output, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800388C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    sint32 type = r_s16(contact + 6);
    if (type == 1)
        return 0;
    if (type == 3)
    {
        uint32 face = r_u32(contact + 0x0c);
        uint32 flags = r_u16(face + 6);
        if ((flags & 0x0f) != 8)
        {
            uint32 level = r_u32(game + 0x48);
            uint32 terrain = r_u32(level);
            uint32 index = (uint32)r_s16(face + 8);
            uint32 normals = r_u32(terrain + 0x40);
            collision_state.DecodeNormal(index, normals, output);
            return 1;
        }
        type = r_s16(contact + 6);
    }
    if (type == 2)
    {
        uint32 face = r_u32(contact + 0x0c);
        uint32 flags = r_u16(face + 6);
        if ((flags & 0x0f) != 8)
        {
            uint32 object = r_u32(contact + 0x14);
            uint32 descriptor = r_u32(object + 0x1c);
            uint32 model_index = (uint32)r_s16(object + 0xa2);
            uint32 models = r_u32(descriptor + 0x0c);
            uint32 model = r_u32(models + (model_index << 2));
            uint32 index = (uint32)r_s16(face + 8);
            uint32 normals = r_u32(model + 0x10);
            SVECTOR local_normal;
            collision_state.DecodeNormal(index, normals, (uint8 *)&local_normal);
            uint32 matrix = r_u32(object + 0x30);
            WriteLe16((uint8 *)&local_normal + 6, r_u16(frame + 0x16));
            ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), &local_normal, (SVECTOR *)output);
            return 1;
        }
    }
    uint32 packed_type = r_u32(contact + 4);
    if (packed_type != 0x00050001)
        return 0;
    uint32 object = r_u32(contact + 0x14);
    uint32 matrix = r_u32(object + 0x30);
    ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), (SVECTOR *)psx_addr(contact + 0x18, 8), (SVECTOR *)output);
    return 1;
}

uint32 G3Function80038D80(uint32 position, const uint8 *target, uint32 threshold, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80038D80, "SLUS_008.06");
    uint32 next = ReadLe16(target);
    uint32 current = r_u16(position);
    uint32 difference = next - current;
    uint32 x = (uint32)(sint32)(sint16)difference;
    uint32 xx = x * x;
    uint32 frame = guest_stack - 0x10;
    w_u16(frame, difference);
    next = ReadLe16(target + 2);
    current = r_u16(position + 2);
    difference = next - current;
    uint32 y = (uint32)(sint32)(sint16)difference;
    uint32 yy = y * y;
    w_u16(frame + 2, difference);
    current = r_u16(position + 4);
    next = ReadLe16(target + 4);
    difference = next - current;
    w_u16(frame + 4, difference);
    uint32 z_term = (uint32)((sint32)(difference << 16) >> 15);
    uint32 metric = xx + yy + z_term;
    bool near = (sint32)threshold >= (sint32)metric;
    for (uint32 copy = near ? 1 : 0; copy < 2; ++copy)
    {
        const uint8 *source = copy == 0 ? (const uint8 *)psx_addr(position, 6) : target;
        uint32 destination = copy == 0 ? frame + 8 : position;
        uint32 packed = ReadLe16(source) | ((uint32)ReadLe16(source + 2) << 16);
        uint32 z = (uint32)(sint32)(sint16)ReadLe16(source + 4);
        uint32 high_address = destination + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = destination & 3;
        w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
        w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15u << low_lane) & 15);
        w_u16(destination + 4, z);
    }
    if (near)
        return 1;
    do
    {
        for (uint32 component = 0; component < 3; ++component)
        {
            uint32 offset = component << 1;
            uint32 value = (uint32)r_s16(position + offset);
            uint32 original = (uint32)r_s16(frame + 8 + offset);
            uint32 sum = value + original;
            w_u16(position + offset, (uint32)((sint32)sum >> 1));
        }
        next = r_u16(frame + 8);
        current = r_u16(position);
        difference = next - current;
        x = (uint32)(sint32)(sint16)difference;
        xx = x * x;
        w_u16(frame, difference);
        next = r_u16(frame + 0x0a);
        current = r_u16(position + 2);
        difference = next - current;
        y = (uint32)(sint32)(sint16)difference;
        yy = y * y;
        w_u16(frame + 2, difference);
        current = r_u16(position + 4);
        next = r_u16(frame + 0x0c);
        difference = next - current;
        w_u16(frame + 4, difference);
        z_term = (uint32)((sint32)(difference << 16) >> 15);
        metric = xx + yy + z_term;
    } while ((sint32)threshold < (sint32)metric);
    return 0;
}

uint8 *G3Function800314D0(uint8 *output, const uint8 *matrix, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800314D0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 scale0 = G3Function80031474(matrix, 0, frame);
    uint32 scale1 = G3Function80031474(matrix, 1, frame);
    uint32 scale2 = G3Function80031474(matrix, 2, frame);
    VECTOR factors;
    factors.vx = scale0 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale0) : 0;
    factors.vy = scale1 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale1) : 0;
    factors.vz = scale2 != 0 ? (sint32)((sint64)0x01000000 / (sint32)scale2) : 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 offset = 0x14 + (component << 2);
        uint32 value = ReadLe32(matrix + offset);
        WriteLe32(output + offset, value);
    }
    for (uint32 word = 0; word < 5; ++word)
    {
        uint32 offset = word << 2;
        uint32 value = ReadLe32(matrix + offset);
        WriteLe32(output + offset, value);
    }
    ScaleMatrixL((MATRIX *)output, &factors);
    return output;
}

void G3Function800271C0(void)
{
    FUNCTION_MARKER(0x800271C0, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    if (player != 0)
    {
        uint32 descriptor = r_u32(player + 0x1c);
        w_u32(player + 0xa4, 0);
        uint32 data = r_u32(descriptor + 0x1c);
        uint32 state = r_u32(data);
        w_u16(state + 0x10, 0);
    }
}


uint32 G3Function80080610(uint32 object, uint32 game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080610, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event == 1)
    {
        w_u32(object + 0x114, 0);
        return 1;
    }
    if (event == 2)
    {
        G3Function800806A8(object, game, frame);
        return 1;
    }
    if (event == 3)
    {
        if ((r_u32(object + 0x10) & 2) == 0)
            G3Function8008082C(object, game, frame);
        return 1;
    }
    return 0;
}

uint32 G3Function80081C84(uint32 object, uint32 game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081C84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (event == 1)
    {
        G3Function80081E90(object);
        return 1;
    }
    if (event == 2)
    {
        uint32 camera = r_u32(game + 0x4c);
        (void)camera;
        if (G3Function8004DACC() == 0)
            G3Function80081FAC(object, game, frame);
        return 1;
    }
    return 0;
}

uint32 G3Function800836B0(uint32 object, uint32 game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800836B0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event != 2)
        return 0;
    G3Function800837A8(object, game, frame);
    return 1;
}

uint32 G3Function800837A8(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800837A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 owner = r_u32(object + 0x128);
    uint32 matrices = r_u32(owner + 0x30);
    if (matrices != 0)
    {
        uint32 index = (uint32)r_s16(object + 0x134);
        uint32 position = r_u16(matrices + (index << 5) + 0x14);
        owner = r_u32(object + 0x128);
        w_u16(object + 0x58, position);
        index = (uint32)r_s16(object + 0x134);
        matrices = r_u32(owner + 0x30);
        position = r_u16(matrices + (index << 5) + 0x18);
        owner = r_u32(object + 0x128);
        w_u16(object + 0x5a, position);
        index = (uint32)r_s16(object + 0x134);
        matrices = r_u32(owner + 0x30);
        position = r_u16(matrices + (index << 5) + 0x1c);
        uint32 height = r_u16(object + 0x130);
        w_u16(object + 0x5c, position + height);
    }
    uint32 rotation = r_u16(object + 0x64);
    w_u16(object + 0x64, rotation + 0x60);
    uint32 counter = r_u16(object + 0x136) - 1;
    w_u16(object + 0x136, counter);
    if ((sint16)counter == -1)
        return G3Function8002A9AC(object, frame);
    uint32 placement = r_u32(object + 0x12c);
    if (placement != 0 && (level_resources.Placement(placement).flags & 8) == 0)
        return G3Function8002A9AC(object, frame);
    owner = r_u32(object + 0x128);
    uint32 player = r_u32(game + 0x50);
    if (owner == player)
    {
        uint32 state = r_u16(owner + 0x6e);
        if (state != 0x28)
        {
            uint32 mode = r_u32(owner + 0x154);
            if (mode != 0x40000000)
                return G3Function8002A9AC(object, frame);
        }
    }
    uint32 flags = r_u32(object + 0x10) & 0xfffff7ff;
    w_u32(object + 0x10, flags);
    return flags;
}

uint32 G3Function800806A8(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800806A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    UpdateObjectPath(object, object + 0x104, game, frame);
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"remrfx__");
    if (resource == 0)
        return 1;
    if (r_s16(object + 0xa2) == 1)
        return 1;
    uint32 models = r_u32(resource + 0x0c);
    uint32 model = r_u32(models);
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    uint32 z = r_u16(object + 0x5c);
    uint32 pool = game_progress.effect_pool_address;
    SVECTOR position;
    position.vx = (sint16)x;
    position.vy = (sint16)y;
    position.vz = (sint16)(z + 0x60);
    position.pad = 0;
    uint32 effect = SpawnEffectPair((const uint8 *)&position, model, pool, 30);
    if (effect == 0)
        return 0;
    sint32 random = (sint32)game_random.Next();
    w_u16(frame + 0x18, 15 - random % 30);
    random = (sint32)game_random.Next();
    w_u16(frame + 0x1a, 15 - random % 30);
    random = (sint32)game_random.Next();
    x = (uint32)r_s16(frame + 0x18);
    y = (uint32)r_s16(frame + 0x1a);
    z = (uint32)(random % 40 + 10);
    w_u16(frame + 0x1c, z);
    uint32 result = SetEffectPairVelocity(effect, x, y, (uint32)(sint32)(sint16)z, z);
    return SetEffectPairAcceleration(effect, 0, 0, 0xfffffffe, result);
}

uint32 G3Function8008082C(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008082C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 result = r_u32(object + 0x114);
    if (result != 0)
        return result;
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 name = r_u32(descriptor + 0x24);
    uint32 reference = r_u32(0x800a0330);
    uint32 name_word = r_u32(name);
    if (name_word == reference)
    {
        name_word = r_u32(name + 4);
        reference = r_u32(0x800a0334);
        if (name_word == reference)
        {
            w_u32(object + 0x114, 1);
            G3Function800193F8(0x40000, object, frame);
            return G3Function8002A9AC(object, frame);
        }
    }
    result = G3Function8006C6B4(game, 0, frame);
    if (result == 0)
        return 0;
    uint32 placement = r_u32(object + 0x20);
    if (placement != 0)
    {
        uint32 ordinal = G3PlacementResourceOrdinal(placement);
        uint32 level = game_progress.current_level;
        uint32 bits = game_progress.ReadLevelMark(game, level);
        game_progress.WriteLevelMark(game, level, bits | (1u << (ordinal & 31)));
    }
    w_u32(object + 0x114, 1);
    uint32 previous_count = game_progress.item_count_c;
    uint32 count = previous_count + 1;
    game_progress.item_count_c = count;
    game_progress.hud.Show(3, count);
    G3Function800193F8(0x40000, object, frame);
    G3Function8002A9AC(object, frame);
    uint32 flags = game_progress.level_completion_flags;
    return G3Function8006C774(game, previous_count, flags, frame);
}

uint32 G3Function8006C6B4(uint32 game, uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006C6B4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = G3Function8006C634();
    if (resource == 0)
        return 0;
    uint32 owner = r_u32(game + 0x50);
    uint32 object = G3SpawnResourceObject(owner, resource, frame);
    LevelCodeBinding binding;
    uint32 callback = G3FindLevelBehaviorByName((const uint8 *)"reward__", &binding);
    if (object == 0)
        return 0;
    if (callback != 0)
    {
        uint32 current_game = game_progress.game_root_address;
        w_u32(object + 0xec, callback);
        if (binding.native_event != 0 || binding.native_module_event != 0)
            binding.Invoke(object, current_game, 1, 0, frame);
        else
            G3DispatchStateEvent(callback, object, current_game, 1, 0, frame);
        w_u16(object + 0xa2, model);
        return object;
    }
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, ((flags | 0x10) & 0xfffffbff) | 0x20);
    return 0;
}

uint32 G3Function8006C774(uint32 game, uint32 previous_count, uint32 previous_flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006C774, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    bool awarded = false;
    uint32 count = game_progress.item_count_c;
    if (count != previous_count && count == 5)
    {
        game_progress.SetNamedFlag(game, (const uint8 *)"boskey1_", 1);
        w_u32(0x80096004, 99);
        awarded = true;
    }
    uint32 level = game_progress.current_level;
    uint32 result = 1;
    if (level - 20 < 3)
    {
        level = game_progress.current_level;
        uint32 bit = 1u << (level & 31);
        result = previous_flags & bit;
        if (result == 0)
        {
            uint32 flags = game_progress.level_completion_flags;
            result = 20;
            if ((flags & bit) != 0)
            {
                if (level == 20)
                {
                    game_progress.SetNamedFlag(game, (const uint8 *)"dor2opn_", 1);
                    game_progress.SetNamedFlag(game, (const uint8 *)"dor2cin_", 1);
                }
                level = game_progress.current_level;
                result = 22;
                if (level == 21)
                {
                    game_progress.SetNamedFlag(game, (const uint8 *)"dor3opn_", 1);
                    game_progress.SetNamedFlag(game, (const uint8 *)"dor3cin_", 1);
                    level = game_progress.current_level;
                    result = 22;
                }
                if (level == 22)
                {
                    game_progress.SetNamedFlag(game, (const uint8 *)"dor4opn_", 1);
                    result = game_progress.SetNamedFlag(game, (const uint8 *)"dor4cin_", 1);
                }
            }
        }
    }
    if (awarded)
    {
        level = game_progress.current_level;
        result = level - 23 < 4;
        if (result != 0)
        {
            uint32 level_data = r_u32(game + 0x48);
            result = r_u32(level_data + 0xc0);
            if (result != 0)
            {
                G3Function80027118(game, frame);
                level_data = r_u32(game + 0x48);
                uint32 sequence = r_u32(level_data + 0xc0);
                uint32 player = r_u32(game + 0x50);
                return script_suspension.RunObjectScript(player, sequence + 4, frame);
            }
        }
    }
    return result;
}

uint32 G3Function80081E90(uint32 object)
{
    FUNCTION_MARKER(0x80081E90, "SLUS_008.06");
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 result = named_resources.Get(G3ResourceSpitpowi);
    uint32 properties = r_u32(descriptor + 0x1c);
    G3NamedResourceSlot index = G3ResourceGxspit;
    if (descriptor == result)
    {
        result = 1;
        w_u32(object + 0x11c, 1);
        index = G3ResourceGxspiti;
    }
    else
    {
        result = named_resources.Get(G3ResourceSpitpowf);
        if (descriptor == result)
        {
            result = 2;
            w_u32(object + 0x11c, 2);
            index = G3ResourceGxspitf;
        }
        else
            w_u32(object + 0x11c, 0);
    }
    result = G3Function80085CAC(object + 0x104, properties, (const uint8 *)"velocity", 100, result);
    result = G3Function80085CAC(object + 0x10c, properties, (const uint8 *)"offsetXY", 256, result);
    result = G3Function80085CAC(object + 0x110, properties, (const uint8 *)"range___", 8000, result);
    G3Function80085CAC(object + 0x118, properties, (const uint8 *)"time____", 2700, result);
    w_u32(object + 0x114, 0);
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x10, flags | 0x800);
    descriptor = r_u32(object + 0x1c);
    named_resources.Set(G3ResourceSpitpowrSlot29, descriptor);
    result = named_resources.Get(index);
    named_resources.Set(G3ResourceAmmo, result);
    return result;
}

uint32 G3Function80085CAC(uint32 destination, uint32 properties, const uint8 *key, uint32 fallback, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80085CAC, "SLUS_008.06");
    uint32 result = incoming_v0;
    bool found = false;
    if (properties == 0)
    {
        w_u32(destination, fallback);
        return result;
    }
    for (;;)
    {
        uint32 word = r_u32(properties);
        uint32 terminator = G3PropertyEndFirst;
        result = 0x800a04ac;
        if (word == terminator)
        {
            word = r_u32(properties + 4);
            result = G3PropertyEndSecond;
            if (word == result)
            {
                if (!found)
                    w_u32(destination, fallback);
                return result;
            }
        }
        if (found)
            return result;
        word = r_u32(properties);
        result = ReadLe32(key);
        if (word == result)
        {
            word = r_u32(properties + 4);
            result = ReadLe32(key + 4);
            if (word == result)
            {
                result = r_u32(properties + 8);
                found = true;
                w_u32(destination, result);
            }
        }
        properties += 12;
    }
}

uint32 G3Function80081FAC(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081FAC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    w_u32(frame + 0x68, object);
    w_u32(frame + 0x6c, game);
    uint32 player = r_u32(game + 0x50);
    uint32 flags = r_u32(player + 0x10);
    uint32 selected_controls = 0x800a0d28;
    uint32 data = r_u32(player + 0x24);
    if ((flags & 0x100) == 0)
        selected_controls = game + 0x70;
    object = r_u32(frame + 0x68);
    uint32 state = object + 0x104;
    uint32 timer = r_u32(state + 0x14);
    uint32 seconds = (uint32)((sint32)timer / 30);
    object = r_u32(frame + 0x68);
    flags = r_u32(object + 0x10);
    game = r_u32(frame + 0x6c);
    uint32 camera = r_u32(game + 0x4c);
    w_u32(frame + 0x34, camera);
    if ((flags & 0x20) == 0 && ((sint32)timer >= 300 || (timer & 4) != 0))
        game_progress.DisplayTimer(0, seconds, timer, frame);
    uint32 current_game = game_progress.game_root_address;
    flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x1000000;
    bool camera_mode = false;
    if (r_u32(player + 0x150) == 6)
    {
        game = r_u32(frame + 0x6c);
        camera = r_u32(game + 0x4c);
        camera_mode = G3Function8004DB2C(camera, frame) != 0;
    }
    if (camera_mode)
        game_progress.hud.Show(8, 0);
    else
        game_progress.hud.Hide(8);
    if (r_u32(state + 0x10) == 0)
    {
        bool launch = false;
        if (r_u32(player + 0x150) == 6)
        {
            uint32 input = selected_controls;
            launch = (r_u32(input + 4) & 0x40) != 0;
        }
        if (!launch)
        {
            if (r_u16(player + 0x6e) == 0x22 && r_s16(player + 0x5e) >= 6 && r_u32(data + 0x17c) == 0)
                launch = true;
            else
                launch = r_s16(data + 0x25e) == 6;
        }
        if (launch)
        {
            uint32 resource = named_resources.Get(G3ResourceAmmo);
            if (resource != 0 && r_u32(player + 0x30) != 0)
            {
                object = r_u32(frame + 0x68);
                uint32 projectile = G3SpawnResourceObject(object, resource, frame);
                uint32 matrices = r_u32(player + 0x30);
                w_u32(frame + 0x38, matrices + 0x1c0);
                if (projectile != 0)
                {
                    w_u32(state + 0x10, 19);
                    flags = r_u32(projectile + 0x10);
                    w_u32(projectile + 0x10, flags | 0x480);
                    uint32 mode = r_u32(player + 0x150);
                    uint32 pitch = 0;
                    uint32 yaw;
                    uint32 velocity_z;
                    if (mode - 1 < 3)
                    {
                        matrices = r_u32(player + 0x30);
                        uint32 direction_y = 0u - (uint32)r_s16(matrices + 8);
                        uint32 direction_x = 0u - (uint32)r_s16(matrices + 2);
                        yaw = G3Atan2(direction_y, direction_x);
                        matrices = r_u32(player + 0x30);
                        uint32 direction_z = 0u - (uint32)r_s16(matrices + 0x0e);
                        uint32 angle = G3Atan2(0x1000, direction_z);
                        matrices = r_u32(player + 0x30);
                        direction_x = 0u - (uint32)r_s16(matrices + 2);
                        uint32 speed = r_u32(state);
                        w_u32(projectile + 0x104, (uint32)((sint32)(direction_x * speed) >> 12));
                        matrices = r_u32(player + 0x30);
                        direction_y = 0u - (uint32)r_s16(matrices + 8);
                        speed = r_u32(state);
                        w_u32(projectile + 0x108, (uint32)((sint32)(direction_y * speed) >> 12));
                        matrices = r_u32(player + 0x30);
                        direction_z = 0u - (uint32)r_s16(matrices + 0x0e);
                        speed = r_u32(state);
                        velocity_z = direction_z * speed;
                        pitch = 0u - (angle + 0xc00);
                    }
                    else
                    {
                        yaw = r_u16(player + 0x64) - 0x400;
                        if (mode == 6)
                        {
                            camera = r_u32(frame + 0x34);
                            uint32 camera_yaw = r_u16(camera + 0x1c);
                            pitch = r_u16(camera + 0x18);
                            yaw = camera_yaw + 0x400;
                        }
                        else
                        {
                            uint32 player_reference = r_u32(player + 0xa4);
                            uint32 state_reference = r_u32(data);
                            if (player_reference != state_reference)
                            {
                                uint32 offset_yaw;
                                if (mode == 0)
                                {
                                    uint32 offset_pitch = (uint32)r_s16(data + 0x22c);
                                    uint32 triple_pitch = offset_pitch * 3u;
                                    offset_yaw = (uint32)r_s16(data + 0x22e);
                                    pitch = triple_pitch >> 2;
                                    offset_yaw = (uint32)((sint32)(offset_yaw * 3u) >> 2);
                                }
                                else
                                {
                                    offset_yaw = r_u16(data + 0x22e);
                                    pitch = r_u16(data + 0x22c);
                                }
                                yaw = offset_yaw + yaw;
                            }
                        }
                        uint32 signed_pitch = (uint32)(sint32)(sint16)pitch;
                        uint32 cosine_pitch = G3Function8005B470(signed_pitch);
                        uint32 signed_yaw = (uint32)(sint32)(sint16)yaw;
                        uint32 cosine_yaw = G3Function8005B470(signed_yaw);
                        uint32 speed = r_u32(state);
                        uint32 horizontal = (uint32)((sint32)(speed * cosine_pitch) >> 12);
                        w_u32(projectile + 0x104, (uint32)((sint32)(horizontal * cosine_yaw) >> 12));
                        cosine_pitch = G3Function8005B470(signed_pitch);
                        uint32 sine_yaw = G3Function8005B590(signed_yaw);
                        speed = r_u32(state);
                        horizontal = (uint32)((sint32)(speed * cosine_pitch) >> 12);
                        w_u32(projectile + 0x108, (uint32)((sint32)(horizontal * sine_yaw) >> 12));
                        uint32 sine_pitch = G3Function8005B590(signed_pitch);
                        speed = r_u32(state);
                        velocity_z = speed * sine_pitch;
                    }
                    w_u32(projectile + 0x10c, (uint32)((sint32)velocity_z >> 12));
                    mode = r_u32(player + 0x150);
                    if (mode == 0 || mode == 2 || mode == 3 || mode == 1)
                    {
                        uint32 origin = r_u32(frame + 0x38);
                        uint32 coordinate = r_u16(origin + 0x14);
                        w_u16(projectile + 0x58, coordinate);
                        coordinate = r_u16(origin + 0x18);
                        w_u16(projectile + 0x5a, coordinate);
                        coordinate = r_u16(origin + 0x1c);
                        w_u16(projectile + 0x5c, coordinate);
                        if (r_u32(player + 0x150) == 1)
                        {
                            uint32 velocity_x = r_u32(projectile + 0x104);
                            uint32 x = r_u16(projectile + 0x58);
                            uint32 velocity_y = r_u32(projectile + 0x108);
                            w_u16(projectile + 0x58, x + (velocity_x << 1));
                            uint32 y = r_u16(projectile + 0x5a);
                            velocity_z = r_u32(projectile + 0x10c);
                            w_u16(projectile + 0x5a, y + (velocity_y << 1));
                            uint32 z = r_u16(projectile + 0x5c);
                            w_u16(projectile + 0x5c, z + (velocity_z << 1));
                        }
                        else
                        {
                            uint32 signed_yaw = (uint32)(sint32)(sint16)yaw;
                            uint32 cosine = G3Function8005B470(signed_yaw);
                            uint32 offset = r_u32(state + 8);
                            uint32 x = r_u16(projectile + 0x58);
                            uint32 delta = (uint32)((sint32)(offset * cosine) >> 12);
                            w_u16(projectile + 0x58, x + delta);
                            uint32 sine = G3Function8005B590(signed_yaw);
                            offset = r_u32(state + 8);
                            uint32 y = r_u16(projectile + 0x5a);
                            delta = (uint32)((sint32)(offset * sine) >> 12);
                            w_u16(projectile + 0x5a, y + delta);
                        }
                    }
                    else
                    {
                        camera = r_u32(frame + 0x34);
                        G3Function80052310(camera, projectile + 0x58);
                    }
                    MATRIX local_matrix;
                    WriteLe32((uint8 *)&local_matrix + 16, 0x1000);
                    WriteLe32((uint8 *)&local_matrix + 8, 0x1000);
                    WriteLe32((uint8 *)&local_matrix, 0x1000);
                    WriteLe32((uint8 *)&local_matrix + 12, 0);
                    WriteLe32((uint8 *)&local_matrix + 4, 0);
                    RotateMatrixRowsX((uint32)(sint32)(sint16)pitch, (uint8 *)&local_matrix);
                    uint32 angle = (uint32)(sint32)(sint16)yaw - 0x400;
                    RotateMatrixRowsZ(angle, (uint8 *)&local_matrix);
                    G3MatrixToAngles((const uint8 *)&local_matrix, (uint8 *)psx_addr(projectile + 0x60, 8), 0x15);
                    uint32 distance = r_u32(state + 0x0c);
                    uint32 speed = r_u32(state);
                    uint32 lifetime;
                    if (speed == 0)
                        lifetime = (sint32)distance < 0 ? 1u : 0xffffffff;
                    else if (distance == 0x80000000 && speed == 0xffffffff)
                        lifetime = 0x80000000;
                    else
                        lifetime = (uint32)((sint32)distance / (sint32)speed);
                    w_u32(projectile + 0x128, lifetime);
                    uint32 launches = r_u32(player + 0x138);
                    w_u32(player + 0x138, launches + 1);
                }
            }
        }
    }
    uint32 player_state = r_u16(player + 0x6e);
    bool decrement_counter = false;
    if (player_state != 0x22)
    {
        uint32 input = selected_controls;
        if ((r_u32(input + 4) & 0x40) != 0 && r_s16(data + 0x25e) == 0)
        {
            decrement_counter = r_u32(state + 0x10) != 0;
            if (!decrement_counter && player_state != 0x30)
                w_u16(data + 0x260, 6);
        }
    }
    if (!decrement_counter)
        decrement_counter = r_u32(state + 0x10) != 0;
    if (decrement_counter)
    {
        if (r_u32(player + 0x150) == 6)
        {
            uint32 counter = r_u32(state + 0x10);
            w_u32(state + 0x10, counter - 1);
        }
        else if (r_u16(player + 0x6e) == 0x22 && r_s16(player + 0x5e) < 6)
            w_u32(state + 0x10, 0);
        uint32 counter = r_u32(state + 0x10);
        if (counter != 0 && r_u32(player + 0x150) != 6 && r_u16(player + 0x6e) != 0x22)
            w_u32(state + 0x10, counter - 1);
    }
    timer = r_u32(state + 0x14) - 1;
    w_u32(state + 0x14, timer);
    if (timer == 0)
    {
        uint32 private_state = r_u32(player + 0x24);
        (void)private_state;
        object = r_u32(frame + 0x68);
        game = r_u32(frame + 0x6c);
        return G3Function80081E08(object, game, frame);
    }
    return timer;
}

uint32 G3Function80052310(uint32 camera, uint32 output)
{
    FUNCTION_MARKER(0x80052310, "SLUS_008.06");
    if (game_progress.camera_current_state != 6 || output == 0)
        return 0;
    uint32 coordinate = r_u16(camera);
    w_u16(output, coordinate);
    coordinate = r_u16(camera + 2);
    w_u16(output + 2, coordinate);
    coordinate = r_u16(camera + 4);
    w_u16(output + 4, coordinate);
    return 1;
}

uint32 G3Function80082648(uint32 object, uint32 selector, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80082648, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 resource = named_resources.Get(G3ResourceIcecube);
    uint32 contact = r_u32(object + 0xb0);
    if (object == 0 || resource == 0)
        return 0;
    uint32 created = G3SpawnResourceObject(object, resource, frame);
    if (created == 0)
        return 0;
    w_u32(created + 0x114, object);
    uint32 placement = r_u32(object + 0x20);
    if (placement != 0 && (level_resources.Placement(placement).flags & 0x4000) != 0)
        selector = 0;
    w_u32(created + 0x118, selector);
    uint32 callback = r_u32(object + 0xec);
    w_u32(created + 0x120, callback);
    uint32 coordinate = (uint32)r_s16(object + 0x5c);
    w_u32(created + 0x124, coordinate);
    uint32 scale = (uint32)r_s16(object + 0x6c);
    w_u32(created + 0x128, scale);
    uint32 mask = G3EnabledCategoryMask(object);
    w_u32(created + 0x12c, mask);
    uint32 created_descriptor = r_u32(created + 0x1c);
    uint32 created_index = (uint32)r_s16(created + 0xa2);
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 created_models = level_resources.Resource(created_descriptor)->models;
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 index = (uint32)r_s16(object + 0xa2);
    uint32 created_model = r_u32(created_models + (created_index << 2));
    uint32 model = r_u32(models + (index << 2));
    uint32 created_extent = (uint32)level_resources.Model(created_model).radius;
    uint32 extent = (uint32)level_resources.Model(model).radius;
    uint32 numerator = created_extent << 12;
    uint32 ratio;
    if (extent == 0)
        ratio = (sint32)numerator < 0 ? 1u : 0xffffffff;
    else
        ratio = (uint32)((sint32)numerator / (sint32)extent);
    if ((sint32)ratio >= 0x1001)
        ratio = 0x1000;
    scale = (uint32)r_s16(object + 0x6c);
    uint32 product = ratio * scale;
    if ((sint32)product < 0)
        product += 0xfff;
    scale = (uint32)((sint32)product >> 12);
    G3Function80039BF4(object, 0, frame);
    uint32 x = (uint32)r_s16(object + 0x58);
    uint32 previous_x = (uint32)r_s16(object + 0x70);
    w_u16(object + 0x68, scale);
    w_u16(object + 0x6a, scale);
    w_u16(object + 0x6c, scale);
    w_u32(created + 0x104, x - previous_x);
    uint32 y = (uint32)r_s16(object + 0x5a);
    uint32 previous_y = (uint32)r_s16(object + 0x72);
    w_u32(created + 0x10c, 100);
    uint32 player = player_lifecycle.object_address;
    w_u32(created + 0x108, y - previous_y);
    y = r_u16(object + 0x5a);
    uint32 player_y = r_u16(player + 0x5a);
    uint32 player_x = r_u16(player + 0x58);
    x = r_u16(object + 0x58);
    uint32 direction_x = 0;
    uint32 direction_y = 0;
    if (contact != 0)
    {
        direction_x = r_u16(contact + 0x28);
        direction_y = r_u16(contact + 0x2a);
    }
    uint32 delta_y = (uint32)(sint32)(sint16)(y - player_y);
    uint32 delta_x = (uint32)(sint32)(sint16)(player_x - x);
    direction_x = (uint32)(sint32)(sint16)direction_x;
    direction_y = (uint32)(sint32)(sint16)direction_y;
    uint32 dot = delta_y * direction_x + delta_x * direction_y;
    w_u32(created + 0x11c, (sint32)dot > 0 ? 100u : 0xffffff9c);
    return created;
}

uint32 G3Function80084E1C(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80084E1C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 configuration = 0;
    if (object != 0)
        configuration = r_u32(object + 0x28);
    if (configuration == 0)
        return 1;
    if (event == 1)
    {
        G3Function8008504C(object, game, configuration, payload, frame);
        return 1;
    }
    if (event == 2)
    {
        G3Function80085340(object, game, configuration, payload, frame);
        return 1;
    }
    if (event == 4 || event == 7)
    {
        G3Function80084FC8(object, frame);
        return 1;
    }
    if (event == 2021)
        return G3Function800858C8(object, game, configuration, frame);
    return 0;
}

uint32 G3Function80084FC8(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80084FC8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 first = r_u32(object + 0x128);
    uint32 second = r_u32(object + 0x12c);
    uint32 third = r_u32(object + 0x130);
    uint32 result = first;
    if (first != 0)
    {
        uint32 flags = r_u32(first + 0x10);
        w_u32(first + 0x10, flags & 0xfffffbff);
        result = G3Function8002A9AC(first, frame);
    }
    if (second != 0)
    {
        uint32 flags = r_u32(second + 0x10);
        w_u32(second + 0x10, flags & 0xfffffbff);
        result = G3Function8002A9AC(second, frame);
    }
    if (third != 0)
    {
        uint32 flags = r_u32(third + 0x10);
        w_u32(third + 0x10, flags & 0xfffffbff);
        result = G3Function8002A9AC(third, frame);
    }
    return result;
}

uint32 G3Function800858C8(uint32 object, uint32 game, uint32 configuration, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800858C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 gate = (uint32)r_s16(configuration + 4);
    if (gate != 0 && script_suspension.ReadVariable(gate) == 0)
        return 0;
    if (r_u32(object + 0x154) == 3)
        return 0;
    uint32 level = game_progress.current_level;
    if (level < 28)
    {
        level = game_progress.current_level;
        uint32 ordinal = (uint32)r_s16(configuration);
        uint32 bits = game_progress.ReadLevelMark(game, level);
        if (((bits >> (ordinal & 31)) & 1) == 0)
        {
            uint32 count = game_progress.item_count_c;
            uint32 flags = game_progress.level_completion_flags;
            game_progress.item_count_c = count + 1;
            G3Function8006C774(game, count, flags, frame);
        }
        level = game_progress.current_level;
        ordinal = (uint32)r_s16(configuration);
        bits = game_progress.ReadLevelMark(game, level);
        game_progress.WriteLevelMark(game, level, bits | (1u << (ordinal & 31)));
        ordinal = r_u16(configuration);
        w_u16(game + 0x69ac, ordinal);
    }
    if (r_u32(object + 0x154) != 0)
        return 1;
    uint32 player = r_u32(game + 0x50);
    uint32 linked = r_u32(object + 0x128);
    uint32 data = r_u32(player + 0x24);
    if (linked != 0)
    {
        uint32 pool = game_progress.effect_pool_address;
        uint32 x = (uint32)r_s16(linked + 0x58);
        uint32 z = (uint32)r_s16(linked + 0x5c);
        uint32 y = (uint32)r_s16(linked + 0x5a);
        SpawnWhackBurst(pool, x, y, z + 0x40, frame);
    }
    w_u32(frame + 0x10, 1500);
    G3Function8003E518(object, 0x802, 0xffffff9c, 127, frame);
    w_u32(object + 0x154, 1);
    w_u16(object + 0x9e, 0);
    player = r_u32(game + 0x50);
    uint32 flags = r_u32(player + 0x128);
    w_u32(player + 0x128, flags | 0x2000000);
    w_u32(data + 0x1bc, object);
    player = r_u32(game + 0x50);
    flags = r_u32(player + 0x134);
    w_u32(player + 0x134, flags & 0xffffffbf);
    player = r_u32(game + 0x50);
    flags = r_u32(player + 0x134);
    w_u32(player + 0x134, flags & 0xffffff7f);
    linked = r_u32(object + 0x12c);
    if (linked != 0)
    {
        flags = r_u32(linked + 0x10);
        w_u32(linked + 0x10, flags & 0xfffffbff);
        G3Function8002A9AC(linked, frame);
    }
    return 1;
}





















uint32 G3Function8004F5E4(uint32 object, uint32 game, uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F5E4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    switch (event)
    {
    case 0:
        cinematic_sequences.StartPlayback(frame);
        return 1;
    case 1:
        cinematic_sequences.Update(object, game, frame);
        return 1;
    case 2:
        if (cinematic_sequences.finished == 0)
        {
            uint32 count = game_progress.camera_history_count;
            if (count != 0 && count <= 4)
            {
                --count;
                game_progress.camera_history_count = count;
                game_progress.camera_history[count] = 0;
            }
            cinematic_sequences.FinishPlayback(game, frame);
        }
        return 1;
    case 4:
        cinematic_sequences.ReadPose((uint8 *)psx_addr(payload, 24), frame);
        return 1;
    case 6:
        cinematic_sequences.Reset();
        return 1;
    case 7:
        return 1;
    case 11:
    {
        G3Function80013C54(object, frame);
        uint32 mode = game_progress.camera_current_state;
        G3CameraHandler target = G3CameraStateHandler(mode);
        if (target != 0)
        {
            uint32 current_game = game_progress.game_root_address;
            G3InvokeCameraHandler(target, object, current_game, 11, payload, frame);
        }
        return 1;
    }
    case 24:
        return payload == 19 || payload == 6;
    default:
        return 0;
    }
}
