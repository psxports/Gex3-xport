#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static void CopyFragmentTransform(uint32 owner, uint32 matrix)
{
    for (uint32 group = 0; group < 2; ++group)
    {
        uint32 words[4];
        for (uint32 i = 0; i < 4; ++i)
        {
            words[i] = r_u32(matrix + group * 16 + i * 4);
        }
        for (uint32 i = 0; i < 4; ++i)
        {
            w_u32(owner + 0x0c + group * 16 + i * 4, words[i]);
        }
    }
}

uint32 InitializeObjectFrameMaterial(uint32 effect, uint32 face, uint32 model, uint32 object)
{
    FUNCTION_MARKER(0x80041764, "SLUS_008.06");
    uint32 result;
    if ((r_u8(face + 7) & 2) != 0)
    {
        w_u32(effect + 0x0c, (r_u32(effect + 0x0c) | 1) & 0xfffffffb);
        uint32 table = r_u32(model + 0x1c);
        if (table == 0)
            w_u32(effect + 8, r_u32(face + 8));
        else
        {
            uint32 texture = r_u32(face + 8);
            w_u32(effect + 8, texture);
            sint32 count = r_s32(table);
            uint32 record = table + 4;
            for (sint32 i = 0; i < count; ++i)
            {
                if (r_u32(record) == texture)
                {
                    uint32 divisor = r_u32(record + 8);
                    uint32 tick = (uint32)r_s16(object + 0x9e);
                    uint32 quotient = divisor == 0 ? uint32(0xffffffff) : tick / divisor;
                    uint32 frames = r_u32(record + 4);
                    uint32 index = frames == 0 ? quotient : quotient % frames;
                    uint32 base = r_u32(face + 8);
                    w_u32(effect + 8, base + (index << 4) + 0x10);
                    break;
                }
                record += 0x0c;
            }
        }
        uint32 texture = r_u32(effect + 8);
        result = (r_u32(texture + 0x0c) & 0x03ffffff) | 0x24000000;
    }
    else
    {
        w_u32(effect + 0x0c, r_u32(effect + 0x0c) & 0xfffffffa);
        result = (r_u32(face + 8) & 0x03ffffff) | 0x20000000;
    }
    w_u32(effect + 0x18, result);
    return result;
}

uint32 InitializeFaceFragment(uint32 effect, uint32 callback, uint32 owner, uint32 object, uint32 model, const G3FaceInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x80041a14, "SLUS_008.06");
    uint32 face = arguments.face;
    uint32 coordinate = r_u16(owner + 0x20);
    uint32 first_index = r_u16(face);
    uint32 second_index = r_u16(face + 2);
    uint32 third_index = r_u16(face + 4);
    w_u16(effect + 0x1c, coordinate);
    w_u16(effect + 0x1e, r_u16(owner + 0x24));
    w_u16(effect + 0x20, r_u16(owner + 0x28));
    uint32 vertices = arguments.vertices;
    uint32 vertex = vertices + (first_index << 3);
    w_u16(effect + 0x24, r_u16(vertex));
    w_u16(effect + 0x26, r_u16(vertex + 2));
    w_u16(effect + 0x28, r_u16(vertex + 4));
    vertex = vertices + (second_index << 3);
    w_u16(effect + 0x2c, r_u16(vertex));
    w_u16(effect + 0x2e, r_u16(vertex + 2));
    w_u16(effect + 0x30, r_u16(vertex + 4));
    vertex = vertices + (third_index << 3);
    w_u16(effect + 0x34, r_u16(vertex));
    w_u16(effect + 0x36, r_u16(vertex + 2));
    coordinate = r_u16(vertex + 4);
    const sint16 *origin = arguments.origin;
    const sint16 *velocity = arguments.velocity;
    const sint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    w_u16(effect + 0x38, coordinate);
    if ((r_u32(object + 0x10) & 0x80) != 0)
    {
        InitializeObjectFrameMaterial(effect, face, model, object);
    }
    else
        InitializeEffectMaterial(effect, face, model);
    w_u32(effect + 0x10, callback != 0 ? callback : 0x8004197c);
    w_u32(effect + 0x14, owner);
    uint32 z;
    if (origin != 0)
    {
        if (velocity != 0)
        {
            sint32 x = r_s16(effect + 0x24);
            sint32 base_x = origin[0];
            uint32 add_x = (uint16)velocity[0];
            sint32 y = r_s16(effect + 0x26);
            w_u16(effect + 0x4c, add_x + (uint32)((x - base_x) >> 2));
            sint32 base_y = origin[1];
            uint32 add_y = (uint16)velocity[1];
            sint32 last = r_s16(effect + 0x28);
            w_u16(effect + 0x4e, add_y + (uint32)((y - base_y) >> 2));
            sint32 base_z = origin[2];
            uint32 add_z = (uint16)velocity[2];
            z = add_z + (uint32)((last - base_z) >> 2);
        }
        else
        {
            for (uint32 i = 0; i < 2; ++i)
            {
                sint32 value = r_s16(effect + 0x24 + i * 2);
                sint32 base = origin[i];
                w_u16(effect + 0x4c + i * 2, (uint32)((value - base) >> 2));
            }
            sint32 value = r_s16(effect + 0x28);
            sint32 base = origin[2];
            z = (uint32)((value - base) >> 2);
        }
    }
    else if (velocity != 0)
    {
        uint32 x = r_u16(effect + 0x24);
        uint32 add_x = (uint16)velocity[0];
        uint32 y = r_u16(effect + 0x26);
        w_u16(effect + 0x4c, add_x + (uint32)((sint32)(x << 16) >> 18));
        uint32 add_y = (uint16)velocity[1];
        uint32 last = r_u16(effect + 0x28);
        w_u16(effect + 0x4e, add_y + (uint32)((sint32)(y << 16) >> 18));
        uint32 add_z = (uint16)velocity[2];
        z = add_z + (uint32)((sint32)(last << 16) >> 18);
    }
    else
    {
        uint32 x = r_u16(effect + 0x24);
        uint32 y = r_u16(effect + 0x26);
        w_u16(effect + 0x4c, (uint32)((sint32)(x << 16) >> 18));
        uint32 last = r_u16(effect + 0x28);
        w_u16(effect + 0x4e, (uint32)((sint32)(y << 16) >> 18));
        z = (uint32)((sint32)(last << 16) >> 18) + 0x32;
    }
    w_u16(effect + 0x50, z);
    uint32 result;
    if (acceleration != 0)
    {
        w_u16(effect + 0x52, (uint16)acceleration[0]);
        w_u16(effect + 0x54, (uint16)acceleration[1]);
        result = (uint16)acceleration[2];
        w_u16(effect + 0x56, result);
    }
    else
    {
        result = 0xfffffffd;
        w_u16(effect + 0x52, 0);
        w_u16(effect + 0x54, 0);
        w_u16(effect + 0x56, result);
    }
    w_u16(effect + 0x22, lifetime);
    return result;
}

uint32 RandomizeEffectRotation(uint32 effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045920, "SLUS_008.06");
    uint32 random = game_random.Next();
    w_u8(effect + 0x49, (random & 0x3f) - 0x10);
    random = game_random.Next();
    uint32 value = (random & 0x3f) - 0x10;
    w_u16(effect + 0x4a, (uint32)((sint32)(value << 24) >> 24));
    random = game_random.Next();
    uint32 owner = r_u32(effect + 0x14);
    w_u8(effect + 0x4b, (random & 0x3f) - 0x10);
    w_u32(effect + 0x0c, r_u32(effect + 0x0c) | 0x80);
    SetIdentityRotation((uint8 *)psx_addr(owner + 0x0c, 18));
    random = game_random.Next();
    owner = r_u32(effect + 0x14);
    RotateMatrixRowsX(random & 0xfff, (uint8 *)psx_addr(owner + 0x0c, 18));
    random = game_random.Next();
    owner = r_u32(effect + 0x14);
    RotateMatrixRowsY(random & 0xfff, (uint8 *)psx_addr(owner + 0x0c, 18));
    random = game_random.Next();
    owner = r_u32(effect + 0x14);
    return RotateMatrixRowsZ(random & 0xfff, (uint8 *)psx_addr(owner + 0x0c, 12));
}

uint32 SpawnModelFragments(uint32 object, const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, const G3FaceSpawnArguments &arguments, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800425cc, "SLUS_008.06");
    uint32 frame = guest_stack - 0xc0;
    uint32 flags = arguments.flags;
    uint32 pool = arguments.pool;
    uint16 slot_index = 0;
    uint32 descriptor = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 models = r_u32(descriptor + 0x0c);
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    uint32 vertices = r_u32(model + 8);
    uint32 face = r_u32(model + 0x14);
    uint32 storage_slots[20] = {0};
    sint32 face_count = r_s16(model + 4);
    sint32 divisor = r_s16(model + 6);
    uint32 quotient = divisor == 0 ? (face_count < 0 ? 1 : uint32(0xffffffff)) : (uint32)(face_count / divisor);
    uint32 counter = 0;
    uint32 current_object = object;
    uint32 matrix = r_u32(current_object + 0x34);
    uint32 threshold_bits = quotient + 1;
    uint32 owner = AllocateEffectTransform(pool);
    if (owner == 0)
        return owner;
    CopyFragmentTransform(owner, matrix);
    face_count = r_s16(model + 4);
    uint32 end = face + (uint32)face_count * 12;
    uint32 result = face < end;
    if (result == 0)
        return result;
    uint32 scatter = flags & 8;
    do
    {
        sint32 threshold = (sint32)threshold_bits;
        if ((sint32)counter >= threshold)
        {
            owner = AllocateEffectTransform(pool);
            counter = 0;
            if (owner != 0)
            {
                CopyFragmentTransform(owner, matrix);
            }
            else
                face = end;
            matrix += 0x20;
        }
        if (owner != 0)
        {
            uint32 effect = AllocateEffect(pool);
            if (effect == 0)
                face = end;
            else
            {
                G3FaceInitializer initializer = arguments.initializer;
                uint32 callback = arguments.callback;
                current_object = object;
                G3FaceInitializeArguments initialize = {face, vertices, origin, velocity, acceleration, 0x1e};
                if (initializer != 0)
                    initializer(effect, callback, owner, current_object, initialize, frame);
                else
                    InitializeFaceFragment(effect, callback, owner, current_object, model, initialize);
                InsertListNodeAfter(pool + 0x11c10, effect);
                if (scatter != 0)
                {
                    RandomizeEffectRotation(effect, frame);
                    sint32 index = (sint16)slot_index;
                    bool have_matrix = true;
                    if (storage_slots[index] == 0)
                    {
                        uint32 allocation = AllocateEffectTransform(pool);
                        storage_slots[index] = allocation;
                        have_matrix = allocation != 0;
                    }
                    if (have_matrix)
                    {
                        owner = storage_slots[index];
                        CopyFragmentTransform(owner, matrix);
                        slot_index = (uint16)((index + 1) % 20);
                    }
                }
            }
        }
        face += 0x0c;
        result = face < end;
        ++counter;
    } while (result != 0);
    return result;
}

uint32 SpawnModelFragmentsWithMotion(uint32 object, const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, uint32 pool, G3FaceInitializer initializer, uint32 callback, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004297c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    G3FaceSpawnArguments arguments = {pool, initializer, callback, 0};
    return SpawnModelFragments(object, origin, velocity, acceleration, arguments, frame);
}

uint32 EmitModelFragments(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037c08, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 pool = game_progress.effect_pool_address;
    static const sint16 velocity[3] = {-2, -2, -2};
    return SpawnModelFragmentsWithMotion(object, 0, velocity, 0, pool, 0, 0, frame);
}

uint32 ScatterModelFragments(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80037c6c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 pool = game_progress.effect_pool_address;
    G3FaceSpawnArguments arguments = {pool, 0, 0x80041de0, 8};
    return SpawnModelFragments(object, 0, 0, 0, arguments, frame);
}
