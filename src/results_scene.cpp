#include <stdio.h>
#include <string.h>

#include "object_pool.h"
#include "results_scene.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "psx.h"
#include "level_selection.h"

static void AfterResultsCounters(void)
{
    FUNCTION_MARKER(0x8006d4c8, "SLUS_008.06");
}

void ResultsSceneState::Initialize()
{
    Clear();
    static const uint32 initial_results_poss[13] = {8, 0xfffffec0u, 0xfffffd80u, 0xfffffc40u, 0x140, 0, 0xfffffec0u, 0, 0x280, 0x140, 0, 0, 0x3c0};
    for (uint32 i = 0; i < 13; ++i)
    {
        poss[i] = initial_results_poss[i];
    }
    effect_origin.vx = 0;
    effect_origin.vy = 0;
    effect_origin.vz = 0x5dc;
    effect_origin.pad = 0;
    static const uint8 initial_results_text[20] = {'%', 'd', 0, 0, '/', ' ', '1', '0', '0', 0, 0, 0, '%', 's', '%', 'd', 0, 0, 0, 0};
    for (uint32 i = 0; i < 20; ++i)
    {
        text[i] = initial_results_text[i];
    }
}

ObjectSlot *ResultsSceneState::CreateObject(uint32 resource, SVECTOR *position, uint32 model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CA8C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    SetRotMatrix(&game_progress.camera_matrices.inverse);
    SetTransMatrix(&game_progress.camera_matrices.inverse);
    VECTOR transformed;
    RotTrans(position, &transformed, 0);
    ObjectSlot *created = ObjectPool::SpawnResourceObject(&player_lifecycle.default_slot, resource, frame);
    if (created != 0)
    {
        ObjectEventHandler handler = level_code_registry.FindBehavior((const uint8 *)"generic");
        ObjectRenderState &actor = created->state.render;
        actor.event_handler = handler;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            actor.pose.scale.component[axis] = 4096;
        }
        actor.flags |= 0x00100000;
        actor.pose.pos.xyz.x = (sint16)transformed.vx;
        actor.pose.pos.xyz.y = (sint16)transformed.vy;
        actor.pose.pos.xyz.z = (sint16)transformed.vz;
        uint32 angle = (uint16)game_progress.camera_aim.angles.euler.y;
        actor.pose.angles.euler.y = 0;
        actor.pose.angles.euler.x = (sint16)(0u - angle);
        uint32 random = game_random.Next();
        actor.pose.angles.euler.z = (sint16)(random & 0x7ff);
        uint32 flags = actor.event_flags;
        actor.model_idx = (sint16)model;
        actor.event_flags = flags & 0xffffffbf;
    }
    return created;
}

void ResultsSceneState::HideLevelObjects()
{
    FUNCTION_MARKER(0x8006CC88, "SLUS_008.06");
    ActiveObjects active_objects(object_pool);
    while (active_objects.current)
    {
        active_objects.current->state.render.flags |= 0x800;
        active_objects.Advance();
    }
}

ObjectSlot *ResultsSceneState::CreateSingleIcon(SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CCC0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = game_progress.FindRewardResource();
    position->vy = 208;
    position->vx = 0;
    position->vz = 1333;
    ObjectSlot *result = CreateObject(resource, position, 0, frame);
    icons[4] = result;
    return result;
}

uint32 ResultsSceneState::SelectModel(uint32 index)
{
    FUNCTION_MARKER(0x8006CD18, "SLUS_008.06");
    uint32 level = game_progress.cur_level;
    if ((sint32)index >= 3)
    {
        uint32 flags = game_progress.level_completion_flags;
        return (flags & (1u << (level & 31))) == 0;
    }
    uint32 flags = game_progress.ReadLevelMark(level);
    uint32 shift = index & 31;
    uint32 sel = flags & (1u << shift);
    return 1u - (uint32)((sint32)sel >> shift);
}

uint32 ResultsSceneState::CreateLevelIcons(SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CD64, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 level = game_progress.cur_level;
    uint32 category = LevelDescriptor::Category(level);
    uint32 resource = game_progress.FindRewardResource();
    position->vy = -480;
    position->vz = 4000;
    for (uint32 index = 0; index < 4; ++index)
    {
        position->vx = (sint16)(uint16)poss[category + index * 3];
        uint32 model = SelectModel(index);
        icons[index] = CreateObject(resource, position, model, frame);
    }
    return 0;
}

ObjectSlot *ResultsSceneState::CreateBonusIcons(SVECTOR *position, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CE84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 paw_res = level_res.FindByName((const uint8 *)"coinpaw_");
    uint32 bonus_coin_res = level_res.FindByName((const uint8 *)"coinbon_");
    position->vz = 4000;
    position->vy = 640;
    position->vx = 480;
    ObjectSlot *result = CreateObject(paw_res, position, 0, frame);
    icons[4] = result;
    position->vx = -480;
    result = CreateObject(bonus_coin_res, position, 0, frame);
    icons[5] = result;
    return result;
}

uint32 ResultsSceneState::SetUp(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006CF20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 level = game_progress.cur_level;
    game_progress.camera_modes.Request(8, frame);
    game_progress.hud.HideAll();
    Clear();
    HideLevelObjects();
    uint32 flags = game_progress.game_flags;
    uint32 storage = game_progress.mempack.effect_storage;
    game_progress.game_flags = flags | 0x200;
    game_progress.effect_pool.Reset(storage);
    game_progress.scene_render_disabled = 1;
    game_progress.model_reflection_plane = 0;
    game_progress.frame_buffers.background.rgbc.b = 64;
    game_progress.frame_buffers.background.rgbc.r = 0;
    game_progress.frame_buffers.background.rgbc.g = 0;
    SVECTOR position = {0, 0, 0, 0};
    if (level - 11 < 5 || level - 20 < 3)
        CreateSingleIcon(&position, frame);
    else
    {
        CreateLevelIcons(&position, frame);
        CreateBonusIcons(&position, frame);
    }
    return audio_state.ResetLevelAudio();
}

uint32 ResultsSceneState::DrawHeading(uint32 guest_stack, TextFormatOperands *operands)
{
    FUNCTION_MARKER(0x8006D020, "SLUS_008.06");
    uint32 frame = guest_stack - 0x78;
    uint32 level = game_progress.cur_level;
    char heading[128];
    game_text_state.QueueLargeDepth(604);
    game_text_state.QueueCenteredLargeText((const uint8 *)"#2congratulations!", (uint32)-35, 0, 0, 0);
    if (level - 11 < 5)
    {
        static const char message[] = "bonus bonanza complete";
        memcpy(heading, message, sizeof(message));
    }
    else if (level - 20 < 3)
    {
        const char *name = (const char *)LevelDescriptor::Title(level);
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
        uint32 bits = game_progress.ReadLevelMark(level);
        uint32 category = LevelDescriptor::Category(level);
        while (bits != 0)
        {
            if ((bits & 1) != 0)
                ++count;
            bits >>= 1;
        }
        uint32 cur_level = game_progress.cur_level;
        uint32 flags = game_progress.level_completion_flags;
        if ((flags & (1u << (cur_level & 31))) != 0)
            ++count;
        snprintf(heading, sizeof(heading), "%d of %d remotes found", (int)(sint32)count, (int)(sint32)(category + 1));
    }
    return game_text_state.QueueCenteredText((const uint8 *)heading, frame + 0x10, 86, 0, 0, operands);
}

uint32 ResultsSceneState::SpawnRewardEffect()
{
    FUNCTION_MARKER(0x8006D188, "SLUS_008.06");
    uint32 resource = level_res.FindByName((const uint8 *)"remrfx__");
    if (resource == 0)
        return 0;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    SVECTOR origin = effect_origin;
    SetRotMatrix(&game_progress.camera_matrices.inverse);
    SetTransMatrix(&game_progress.camera_matrices.inverse);
    VECTOR transformed;
    RotTrans(&origin, &transformed, 0);
    uint32 x = (uint16)transformed.vx;
    uint32 y = (uint16)transformed.vy;
    uint32 z = (uint16)transformed.vz;
    SVECTOR position;
    position.vx = (sint16)x;
    position.vy = (sint16)y;
    position.vz = (sint16)z;
    position.pad = 0;
    EffectState *effect = game_progress.effect_pool.SpawnPair(position, model, 30);
    if (effect == 0)
        return 0;
    sint32 random = (sint32)game_random.Next();
    x = (uint32)(sint16)(15 - random % 30);
    random = (sint32)game_random.Next();
    y = (uint32)(sint16)(15 - random % 30);
    random = (sint32)game_random.Next();
    uint32 remainder = (uint32)(random % 20);
    z = 10u - remainder;
    EffectPool::SetPairVelocity(effect, x, y, (uint32)(sint32)(sint16)z, remainder);
    random = (sint32)game_random.Next();
    x = 15u - (uint32)(random % 30);
    random = (sint32)game_random.Next();
    y = 15u - (uint32)(random % 30);
    random = (sint32)game_random.Next();
    remainder = (uint32)(random % 30);
    return EffectPool::SetPairAcceleration(effect, x, y, 15u - remainder, remainder);
}

void ResultsSceneState::RotateObjects(void)
{
    FUNCTION_MARKER(0x8006D3F8, "SLUS_008.06");
    for (uint32 index = 0; index < icon_count; ++index)
    {
        ObjectSlot *icon = icons[index];
        if (icon)
        {
            ObjectPose &pose = icon->state.render.pose;
            uint32 angle = (uint16)pose.angles.euler.z;
            pose.angles.euler.z = (sint16)(angle + 64);
        }
    }
}

uint32 ResultsSceneState::Render(ObjectRenderState &actor, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006d4d0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 flags = actor.flags;
    uint32 level = game_progress.cur_level;
    actor.flags = flags | 0x800;
    TextFormatOperands operands;
    DrawHeading(frame, &operands);
    if (level - 0xb >= 5 && level - 0x14 >= 3)
    {
        game_text_state.SetNormalPosition(0xd8, 0x8f);
        uint32 count = game_progress.level_item_count;
        game_text_state.QueueNormalText(text, TextArguments(count, operands.fmt_arg1, operands.fmt_arg2), &operands);
        game_text_state.SetNormalPosition(0xf6, 0x8f);
        game_text_state.QueueNormalText(text + 4, TextArguments(0x8f, operands.fmt_arg1, operands.fmt_arg2), &operands);
        HudSprite icon = {};
        icon.original_address = frame + 0x10;
        icon.scale_x = 0x1000;
        icon.scale_y = 0x1000;
        icon.y = 0x79;
        icon.x = 0x100;
        icon.mirror = 1;
        uint32 resource = named_res.Get(ResourceCoinfly);
        icon.face = 0;
        icon.translucent = 0;
        uint32 prev_anim = animation;
        animation = (uint16)(prev_anim + 1);
        icon.time = (uint32)(sint32)(sint16)prev_anim;
        icon.DrawResource(resource, 0, 0);
        icon.mirror = 0;
        icon.face = 1;
        icon.DrawResource(resource, &operands.fmt_arg1, &operands.fmt_arg2);
        game_text_state.SetNormalPosition(0x139, 0xbe);
        count = game_progress.paw_coins;
        game_text_state.QueueNormalText(text, TextArguments(count, operands.fmt_arg1, operands.fmt_arg2), &operands);
        game_text_state.SetNormalPosition(0xbf, 0xbe);
        count = game_progress.bonus_coins;
        game_text_state.QueueNormalText(text, TextArguments(count, operands.fmt_arg1, operands.fmt_arg2), 0);
    }
    RotateObjects();
    SpawnRewardEffect();
    AfterResultsCounters();
    return game_text_state.QueueCenteredText(GameTextCatalog::Lookup(0xb2), GameTextCatalog::OriginalAddress(0xb2), 0xd4, 0, 0, 0);
}
