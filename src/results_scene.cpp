#include <stdio.h>
#include <string.h>
#include "results_scene.h"
#include "game_functions.h"
#include "psx.h"
#include "level_selection.h"

void G3ResultsSceneState::Initialize()
{
    Clear();
    static const uint32 initial_results_positions[13] = {
        8, 0xfffffec0u, 0xfffffd80u, 0xfffffc40u, 0x140, 0,
        0xfffffec0u, 0, 0x280, 0x140, 0, 0, 0x3c0
    };
    for (uint32 i = 0; i < 13; ++i) positions[i] = initial_results_positions[i];
    effect_origin[0] = 0;
    effect_origin[1] = 0x5dc;
    static const uint8 initial_results_text[20] = { '%', 'd', 0, 0, '/', ' ', '1', '0', '0', 0, 0, 0, '%', 's', '%', 'd', 0, 0, 0, 0 };
    for (uint32 i = 0; i < 20; ++i) text[i] = initial_results_text[i];
}

uint32 G3ResultsSceneState::CreateSingleIcon(SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CCC0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = G3Function8006C634();
    position->vy = 208;
    position->vx = 0;
    position->vz = 1333;
    uint32 result = CreateObject(resource, position, 0, frame);
    objects[4] = result;
    return result;
}

uint32 G3ResultsSceneState::CreateBonusIcons(SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CE84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 first = G3FindLevelResourceByNativeName((const uint8 *)"coinpaw_");
    uint32 second = G3FindLevelResourceByNativeName((const uint8 *)"coinbon_");
    position->vz = 4000;
    position->vy = 640;
    position->vx = 480;
    uint32 result = CreateObject(first, position, 0, frame);
    objects[4] = result;
    position->vx = -480;
    result = CreateObject(second, position, 0, frame);
    objects[5] = result;
    return result;
}

uint32 G3ResultsSceneState::CreateLevelIcons(uint32 game, SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CD64, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 level = game_progress.current_level;
    uint32 category = G3Function80039010(level);
    uint32 resource = G3Function8006C634();
    uint32 offset = (category - 1) << 2;
    position->vy = -480;
    position->vz = 4000;
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 address = 0x800a01a0 + offset;
        uint32 x = address >= 0x800a019c && address < 0x800a01d0
            ? (uint16)positions[(address - 0x800a019c) >> 2]
            : r_u16(address);
        position->vx = (sint16)x;
        uint32 model = SelectModel(game, index);
        uint32 created = CreateObject(resource, position, model, frame);
        objects[index] = created;
        offset += 12;
    }
    return 0;
}


void G3ResultsSceneState::RotateObjects(void)
{
    FUNCTION_MARKER(0x8006D3F8, "SLUS_008.06");
    for (uint32 offset = 8; offset < 32; offset += 4)
    {
        uint32 object = objects[(offset - 8) >> 2];
        if (object != 0)
        {
            uint32 angle = r_u16(object + 0x64);
            w_u16(object + 0x64, angle + 64);
        }
    }
}

uint32 G3ResultsSceneState::SpawnRewardEffect(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006D188, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    uint32 resource = G3FindLevelResourceByNativeName((const uint8 *)"remrfx__");
    if (resource == 0)
        return 0;
    uint32 models = r_u32(resource + 0x0c);
    uint32 model = r_u32(models);
    uint32 first_word = effect_origin[0];
    uint32 second_word = effect_origin[1];
    SVECTOR origin;
    origin.vx = (sint16)first_word;
    origin.vy = (sint16)(first_word >> 16);
    origin.vz = (sint16)second_word;
    origin.pad = (sint16)(second_word >> 16);
    uint32 camera = r_u32(game + 0x4c);
    uint32 matrix = r_u32(camera + 0x80);
    SetRotMatrix((MATRIX *)psx_addr(matrix, 20));
    camera = r_u32(game + 0x4c);
    matrix = r_u32(camera + 0x80);
    SetTransMatrix((MATRIX *)psx_addr(matrix, 32));
    VECTOR transformed;
    RotTrans(&origin, &transformed, 0);
    uint32 pool = game_progress.effect_pool_address;
    uint32 x = (uint16)transformed.vx;
    uint32 y = (uint16)transformed.vy;
    uint32 z = (uint16)transformed.vz;
    SVECTOR position;
    position.vx = (sint16)x;
    position.vy = (sint16)y;
    position.vz = (sint16)z;
    position.pad = 0;
    uint32 effect = SpawnEffectPair((const uint8 *)&position, model, pool, 30);
    if (effect == 0)
        return 0;
    sint32 random = (sint32)game_random.Next();
    w_u16(frame + 0x18, 15 - random % 30);
    random = (sint32)game_random.Next();
    w_u16(frame + 0x1a, 15 - random % 30);
    random = (sint32)game_random.Next();
    uint32 remainder = (uint32)(random % 20);
    x = r_s16(frame + 0x18);
    y = r_s16(frame + 0x1a);
    z = 10u - remainder;
    w_u16(frame + 0x1c, z);
    SetEffectPairVelocity(effect, x, y, (uint32)(sint32)(sint16)z, remainder);
    random = (sint32)game_random.Next();
    x = 15u - (uint32)(random % 30);
    random = (sint32)game_random.Next();
    y = 15u - (uint32)(random % 30);
    random = (sint32)game_random.Next();
    remainder = (uint32)(random % 30);
    return SetEffectPairAcceleration(effect, x, y, 15u - remainder, remainder);
}

uint32 G3ResultsSceneState::Render(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006d4d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 flags = r_u32(object + 0x10);
    uint32 level = game_progress.current_level;
    w_u32(object + 0x10, flags | 0x800);
    G3TextMeasureOperands operands;
    DrawHeading(game, frame, &operands);
    if (level - 0xb >= 5 && level - 0x14 >= 3)
    {
        G3Function80022E30(0xd8, 0x8f);
        uint32 current_game = game_progress.game_root_address;
        uint32 count = game_progress.level_item_count;
        G3TextPrintNarrowNative(text, 20, 0x800a01fc, count, operands.second_glyph, operands.third_glyph, frame, &operands);
        G3Function80022E30(0xf6, 0x8f);
        G3TextPrintNarrowNative(text + 4, 16, 0x800a0200, 0x8f, operands.second_glyph, operands.third_glyph, frame, &operands);
        HudSprite icon = {};
        icon.original_address = frame + 0x10;
        icon.resource_index = 0xffffffff;
        icon.scale_x = 0x1000;
        icon.scale_y = 0x1000;
        icon.y = 0x79;
        icon.x = 0x100;
        icon.mirror = 1;
        uint32 resource = named_resources.Get(G3ResourceCoinfly);
        icon.face = 0;
        icon.translucent = 0;
        uint32 previous_animation = animation;
        animation = (uint16)(previous_animation + 1);
        icon.time = (uint32)(sint32)(sint16)previous_animation;
        icon.DrawResource(resource, 0, 0);
        icon.mirror = 0;
        icon.face = 1;
        icon.DrawResource(resource, &operands.second_glyph, &operands.third_glyph);
        G3Function80022E30(0x139, 0xbe);
        current_game = game_progress.game_root_address;
        count = game_progress.item_count_a;
        G3TextPrintNarrowNative(text, 20, 0x800a01fc, count, operands.second_glyph, operands.third_glyph, frame, &operands);
        G3Function80022E30(0xbf, 0xbe);
        current_game = game_progress.game_root_address;
        count = game_progress.item_count_b;
        G3TextPrintNarrowNative(text, 20, 0x800a01fc, count, operands.second_glyph, operands.third_glyph, frame, 0);
    }
    RotateObjects();
    SpawnRewardEffect(game, frame);
    G3Function8006D4C8();
    return G3Function80023448(G3NativeText(0xb2), G3OriginalTextAddress(0xb2), 0xd4, 0, 0, frame, 0);
}


uint32 G3ResultsSceneState::CreateObject(uint32 resource, SVECTOR *position, uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CA8C, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x38;
    uint32 camera = r_u32(game + 0x4c);
    uint32 matrix = r_u32(camera + 0x80);
    SetRotMatrix((MATRIX *)psx_addr(matrix, 20));
    game = game_progress.game_root_address;
    camera = r_u32(game + 0x4c);
    matrix = r_u32(camera + 0x80);
    SetTransMatrix((MATRIX *)psx_addr(matrix, 32));
    VECTOR transformed;
    RotTrans(position, &transformed, 0);
    uint32 player = player_lifecycle.object_address;
    uint32 created = G3SpawnResourceObject(player, resource, frame);
    if (created != 0)
    {
        uint32 handler = G3FindLevelBehaviorByName((const uint8 *)"generic");
        w_u32(created + 0xec, handler);
        w_u16(created + 0x68, 4096);
        w_u16(created + 0x6a, 4096);
        w_u16(created + 0x6c, 4096);
        uint32 flags = r_u32(created + 0x10);
        w_u32(created + 0x10, flags | 0x00100000);
        uint32 component = (uint16)transformed.vx;
        game = game_progress.game_root_address;
        w_u16(created + 0x58, component);
        component = (uint16)transformed.vy;
        w_u16(created + 0x5a, component);
        component = (uint16)transformed.vz;
        w_u16(created + 0x5c, component);
        camera = r_u32(game + 0x4c);
        uint32 angle = r_u16(camera + 0x0a);
        w_u16(created + 0x62, 0);
        w_u16(created + 0x60, 0u - angle);
        uint32 random = game_random.Next();
        w_u16(created + 0x64, random & 0x7ff);
        flags = r_u32(created + 0x14);
        w_u16(created + 0xa2, model);
        w_u32(created + 0x14, flags & 0xffffffbf);
    }
    return created;
}

uint32 G3ResultsSceneState::SelectModel(uint32 game, uint32 index)
{
    FUNCTION_MARKER(0x8006CD18, "SLUS_008.06");
    uint32 level = game_progress.current_level;
    if ((sint32)index >= 3)
    {
        uint32 flags = game_progress.level_completion_flags;
        return (flags & (1u << (level & 31))) == 0;
    }
    uint32 flags = game_progress.ReadLevelMark(game, level);
    uint32 shift = index & 31;
    uint32 selected = flags & (1u << shift);
    return 1u - (uint32)((sint32)selected >> shift);
}

uint32 G3ResultsSceneState::DrawHeading(uint32 game, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    FUNCTION_MARKER(0x8006D020, "SLUS_008.06");
    uint32 frame = guest_stack - 0x78;
    uint32 level = game_progress.current_level;
    char heading[128];
    G3Function80021A74(604);
    G3Function800234A0((const uint8 *)"#2congratulations!", (uint32)-35, 0, 0, frame, 0);
    if (level - 11 < 5)
    {
        static const char message[] = "bonus bonanza complete";
        memcpy(heading, message, sizeof(message));
    }
    else if (level - 20 < 3)
    {
        uint32 token = G3LevelTitleToken(level);
        const char *name = (const char *)G3NativeText(token);
        snprintf(heading, sizeof(heading), "%s complete", name);
    }
    else if (level - 16 < 4)
    {
        static const char message[] = "secret level complete";
        memcpy(heading, message, sizeof(message));
    }
    else
    {
        uint32 count = 0;
        uint32 bits = game_progress.ReadLevelMark(game, level);
        uint32 category = G3Function80039010(level);
        while (bits != 0)
        {
            if ((bits & 1) != 0)
                ++count;
            bits >>= 1;
        }
        uint32 current_level = game_progress.current_level;
        uint32 flags = game_progress.level_completion_flags;
        if ((flags & (1u << (current_level & 31))) != 0)
            ++count;
        snprintf(heading, sizeof(heading), "%d of %d remotes found", (int)(sint32)count, (int)(sint32)(category + 1));
    }
    return G3Function80023448((const uint8 *)heading, frame + 0x10, 86, 0, 0, frame, operands);
}


uint32 G3ResultsSceneState::SetUp(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CF20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 camera = r_u32(game + 0x4c);
    uint32 level = game_progress.current_level;
    G3Function80013CDC(camera, 8, frame);
    game_progress.hud.HideAll();
    Clear();
    uint32 list = game_progress.level_allocations.state;
    HideLevelObjects(list);
    uint32 flags = game_progress.game_flags;
    uint32 storage = game_progress.mempack.shared_owner;
    game_progress.game_flags = flags | 0x200;
    ResetEffectPool(storage);
    game_progress.scene_render_disabled = 1;
    w_u32(game + 0x6788, 0);
    game_progress.frame_buffers.background->rgbc.b = 64;
    game_progress.frame_buffers.background->rgbc.r = 0;
    game_progress.frame_buffers.background->rgbc.g = 0;
    SVECTOR position = { 0, 0, 0, 0 };
    if (level - 11 < 5 || level - 20 < 3)
        CreateSingleIcon(&position, frame);
    else
    {
        CreateLevelIcons(game, &position, frame);
        CreateBonusIcons(&position, frame);
    }
    return audio_state.ResetLevelAudio();
}

void G3ResultsSceneState::HideLevelObjects(uint32 list)
{
    FUNCTION_MARKER(0x8006CC88, "SLUS_008.06");
    G3ActiveObjects active_objects(list);
    const uint32 &object = active_objects.current;
    while (object != 0)
    {
        uint32 flags = r_u32(object + 0x10);
        w_u32(object + 0x10, flags | 0x800);
        active_objects.Advance();
    }
}
