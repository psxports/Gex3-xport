#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "voice_stream.h"

bool EndTvSettings::PrerequisiteSet() const
{
    uint32 index = (uint32)prerequisite;
    if (index == 0)
        return false;
    return script_suspension.Variable(index) != 0;
}

uint32 EndTvState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80084E1C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 cfg = 0;
    if (event_slot)
        cfg = ObjectSlot::Checked(event_slot).state.render.custom_data;
    if (cfg == 0)
        return 1;
    EndTvState &tv = ObjectSlot::Checked(event_slot).state.behavior.end_tv;
    if (event == 1)
    {
        tv.Initialize(*event_slot, EndTvSettings::FromLevel(cfg), frame);
        return 1;
    }
    if (event == 2)
    {
        tv.Update(*event_slot, EndTvSettings::FromLevel(cfg), frame);
        return 1;
    }
    if (event == 4 || event == 7)
    {
        tv.ReleaseChildren();
        return 1;
    }
    if (event == 2021)
        return tv.Activate(*event_slot, game, EndTvSettings::FromLevel(cfg), frame);
    return 0;
}

ObjectSlot *EndTvState::SpawnRemote(ObjectSlot &owner, uint32 resource, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80084ed8, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x20;
    LevelPlacement *data = actor.placement;
    uint32 angle = (uint32)(sint16)LevelPlacement::Checked(data).rotation[2];
    uint32 sine = FixedSine(angle);
    uint32 offset = (uint32)((sint32)(sine << 9) >> 12);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    data = actor.placement;
    actor.pose.pos.xyz.x = (sint16)(x + offset);
    angle = (uint32)(sint16)LevelPlacement::Checked(data).rotation[2];
    uint32 cosine = FixedCosine(angle);
    uint32 shifted = 0 - (cosine << 9);
    offset = (uint32)((sint32)shifted >> 12);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + 0x100);
    actor.pose.pos.xyz.y = (sint16)(y + offset);
    ObjectSlot *result = ObjectPool::SpawnResourceObject(&owner, resource, frame);
    data = actor.placement;
    angle = (uint32)(sint16)LevelPlacement::Checked(data).rotation[2];
    sine = FixedSine(angle);
    offset = (uint32)((sint32)(sine << 9) >> 12);
    x = (uint16)actor.pose.pos.xyz.x;
    data = actor.placement;
    actor.pose.pos.xyz.x = (sint16)(x - offset);
    angle = (uint32)(sint16)LevelPlacement::Checked(data).rotation[2];
    cosine = FixedCosine(angle);
    shifted = 0 - (cosine << 9);
    offset = (uint32)((sint32)shifted >> 12);
    y = (uint16)actor.pose.pos.xyz.y;
    z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.y = (sint16)(y - offset);
    actor.pose.pos.xyz.z = (sint16)(z - 0x100);
    return result;
}

uint32 EndTvState::SpawnScreen(ObjectSlot &owner, const EndTvSettings &settings, uint32 resource, uint32 frame)
{
    const ObjectRenderState &actor = owner.state.render;
    const LevelModel &source = level_res.Model(level_res.Resource(actor.resource)->ModelEntry((uint32)actor.model_idx));
    sint32 count = source.face_count;
    uint32 faces = source.faces;
    ObjectSlot *screen = ObjectPool::SpawnResourceObject(&owner, resource, frame);
    if (screen == 0)
    {
        scr_object = 0;
        return 0;
    }
    ObjectRenderState &disp = screen->state.render;
    disp.flags |= 0x80;
    const LevelResource &desc = *level_res.Resource(disp.resource);
    disp.pose.pos.xyz.z = (sint16)((uint16)disp.pose.pos.xyz.z + 0x2a0);
    level_res.Model(desc.ModelEntry(0)).tex_anim = source.tex_anim;
    scr_object = screen;
    disp.flags |= 0x400;
    if (count > 0)
    {
        const ModelFace *materials = level_res.Faces(faces, (uint32)count);
        for (sint32 i = 0; i < count; ++i)
        {
            if ((materials[i].flags & 8) == 0)
                continue;
            const LevelModel &model = level_res.Model(desc.ModelEntry((uint32)disp.model_idx));
            if (count - i < 8 || model.face_count < 8)
                abort();
            ModelFace *destination = level_res.Faces(model.faces, 8);
            for (uint32 face = 0; face < 8; ++face)
            {
                destination[face].material = materials[i + face].material;
            }
            break;
        }
    }
    uint32 collected = game_progress.ReadLevelMark(game_progress.cur_level);
    if (((collected >> ((uint32)settings.ordinal & 31)) & 1) != 0)
        disp.tex_time = 1;
    else
    {
        disp.tex_time = 0;
        disp.pose.scale.xyz.z = 0x200;
        disp.pose.scale.xyz.x = 0x200;
        return 0x200;
    }
    return 1;
}

uint32 EndTvState::ReleaseChildren()
{
    FUNCTION_MARKER(0x80084FC8, "SLUS_008.06");
    ObjectSlot *button = button_object;
    ObjectSlot *remote = remote_object;
    ObjectSlot *screen = scr_object;
    uint32 result = 0;
    if (button != 0)
    {
        ObjectSlot &child = *button;
        child.state.render.flags &= 0xfffffbff;
        result = child.RequestRemoval();
    }
    if (remote != 0)
    {
        ObjectSlot &child = *remote;
        child.state.render.flags &= 0xfffffbff;
        result = child.RequestRemoval();
    }
    if (screen != 0)
    {
        ObjectSlot &child = *screen;
        child.state.render.flags &= 0xfffffbff;
        result = child.RequestRemoval();
    }
    return result;
}

uint32 EndTvState::Initialize(ObjectSlot &owner, EndTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008504c, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 button_res = level_res.FindByName((const uint8 *)"etvbutn_");
    uint32 r_res = level_res.FindByName((const uint8 *)"remred__");
    uint32 scr_res = level_res.FindByName((const uint8 *)"tvscrho_");
    if (settings.prerequisite != 0 && !settings.PrerequisiteSet())
        settings.revealed = 0;
    if (button_res != 0)
    {
        ObjectSlot *button = ObjectPool::SpawnResourceObject(&owner, button_res, frame);
        button_object = button;
        if (button != 0)
            button->state.render.flags |= 0x400;
    }
    if (r_res != 0)
    {
        LevelPlacement *definition = actor.placement;
        if ((LevelPlacement::Checked(definition).flags & 0x100) == 0 && (settings.prerequisite == 0 || settings.revealed != 0))
        {
            ObjectSlot *red = SpawnRemote(owner, r_res, frame);
            remote_object = red;
            if (red != 0)
            {
                red->state.render.flags |= 0x400;
                uint32 level = game_progress.cur_level;
                uint32 shift = (uint32)(sint32)settings.ordinal;
                uint32 collected = game_progress.ReadLevelMark(level);
                if (((collected >> (shift & 31)) & 1) != 0)
                {
                    red->state.render.model_idx = 1;
                }
            }
        }
    }
    if (scr_res != 0)
    {
        LevelPlacement *definition = actor.placement;
        if ((LevelPlacement::Checked(definition).flags & 0x100) == 0)
        {
            SpawnScreen(owner, settings, scr_res, frame);
        }
    }
    uint32 flags = actor.flags;
    this->mode = 0;
    uint32 result = flags | 0x80;
    actor.flags = result;
    return result;
}

uint32 EndTvState::Update(ObjectSlot &owner, EndTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80085340, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x58;
    uint32 mode = 0;
    bool reload_mode = true;
    if (settings.PrerequisiteSet())
    {
        mode = this->mode;
        reload_mode = false;
        if (mode != 3)
        {
            if (remote_object == 0 && mode != 1)
            {
                uint32 resource = level_res.FindByName((const uint8 *)"remred__");
                if (resource != 0)
                {
                    ObjectSlot *red = SpawnRemote(owner, resource, frame);
                    remote_object = red;
                    if (red != 0)
                    {
                        ObjectPose &pose = red->state.render.pose;
                        pose.scale.xyz.x = 1;
                        pose.scale.xyz.y = 1;
                        pose.scale.xyz.z = 1;
                        this->mode = 3;
                        settings.revealed = 1;
                        reveal_frames = 0x10;
                        uint32 level = game_progress.cur_level;
                        uint32 shift = (uint32)(sint32)settings.ordinal;
                        uint32 collected = game_progress.ReadLevelMark(level);
                        if (((collected >> (shift & 31)) & 1) != 0)
                        {
                            red->state.render.model_idx = 1;
                        }
                        ObjectSlot *player = game_progress.level_bindings.player;
                        ObjectSlot::Checked(player).state.render.PlaySpatialSound(0x817, (uint32)-400, 100, 0x5dc);
                    }
                }
                reload_mode = true;
            }
        }
    }
    if (reload_mode)
        mode = this->mode;
    if (mode == 3)
    {
        ObjectSlot *red = remote_object;
        static const sint16 reveal_scale[16] = {0, 426, 852, 1278, 1704, 2130, 2556, 2982, 3408, 3834, 4260, 4686, 5112, 4686, 4260, 4096};
        if (red != 0)
        {
            uint32 remaining = reveal_frames - 1;
            reveal_frames = remaining;
            if ((sint32)remaining <= 0)
                this->mode = 0;
            else if ((sint32)remaining < 16)
            {
                ObjectPose &pose = red->state.render.pose;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    pose.scale.component[axis] = reveal_scale[16 - reveal_frames];
                }
            }
        }
    }
    if (this->mode == 1)
    {
        ObjectSlot *screen = scr_object;
        if (screen != 0)
        {
            ObjectSlot &child = *screen;
            ++child.state.behavior.tv_scr_tick;
            ObjectRenderState &disp = child.state.render;
            uint32 flags = actor.flags;
            actor.flags = flags | 0x80;
            disp.tex_time = 1;
            uint32 phase = scr_phase;
            if (phase == 0)
            {
                sint32 scale = disp.pose.scale.xyz.x;
                uint32 raw_scale = (uint16)disp.pose.scale.xyz.x;
                if (scale + 0x400 < 0x1000)
                    disp.pose.scale.xyz.x = (sint16)(raw_scale + 0x400);
                else
                {
                    disp.pose.scale.xyz.x = (sint16)(0x1000);
                    scr_phase = 1;
                }
            }
            else if (phase == 1)
            {
                sint32 scale = disp.pose.scale.xyz.z;
                uint32 raw_scale = (uint16)disp.pose.scale.xyz.z;
                if (scale + 0x400 < 0x1600)
                    disp.pose.scale.xyz.z = (sint16)(raw_scale + 0x400);
                else
                {
                    disp.pose.scale.xyz.z = (sint16)(0x1600);
                    scr_phase = 2;
                }
            }
            else if (phase == 2)
            {
                sint32 scale = disp.pose.scale.xyz.z;
                uint32 raw_scale = (uint16)disp.pose.scale.xyz.z;
                if (scale - 0x400 >= 0x1001)
                    disp.pose.scale.xyz.z = (sint16)(raw_scale - 0x400);
                else
                {
                    disp.pose.scale.xyz.z = (sint16)(0x1000);
                    scr_phase = phase;
                }
            }
        }
    }
    if (button_object == 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"etvbutn_");
        if (resource != 0)
        {
            ObjectSlot *button = ObjectPool::SpawnResourceObject(&owner, resource, frame);
            button_object = button;
        }
    }
    if (remote_object == 0 && this->mode != 1 && settings.prerequisite == 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"remred__");
        if (resource != 0)
        {
            ObjectSlot *red = SpawnRemote(owner, resource, frame);
            remote_object = red;
            uint32 level = game_progress.cur_level;
            uint32 shift = (uint32)(sint32)settings.ordinal;
            uint32 collected = game_progress.ReadLevelMark(level);
            if (red != 0 && ((collected >> (shift & 31)) & 1) != 0)
                red->state.render.model_idx = 1;
        }
    }
    if (scr_object != 0 || this->mode == 1)
        return 1;
    uint32 scr_res = level_res.FindByName((const uint8 *)"tvscrho_");
    if (scr_res == 0)
        return 0;
    return SpawnScreen(owner, settings, scr_res, frame);
}

uint32 EndTvState::Activate(ObjectSlot &owner, GameProgress *game, const EndTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800858C8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    if (settings.prerequisite != 0 && !settings.PrerequisiteSet())
        return 0;
    if (this->mode == 3)
        return 0;
    uint32 level = game_progress.cur_level;
    if (level < GameProgress::reward_level_count)
    {
        uint32 ordinal = (uint32)settings.ordinal;
        uint32 bits = game_progress.ReadLevelMark(level);
        if (((bits >> (ordinal & 31)) & 1) == 0)
        {
            uint32 count = game_progress.remote_count;
            uint32 flags = game_progress.level_completion_flags;
            game_progress.remote_count = count + 1;
            game_progress.CheckRewardUnlocks(game, count, flags, frame);
        }
        level = game_progress.cur_level;
        ordinal = (uint32)settings.ordinal;
        bits = game_progress.ReadLevelMark(level);
        game_progress.WriteLevelMark(level, bits | (1u << (ordinal & 31)));
        ordinal = (uint16)settings.ordinal;
        game_progress.end_tv_ordinal_word = (game_progress.end_tv_ordinal_word & 0xffff0000) | ordinal;
    }
    if (this->mode != 0)
        return 1;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot *linked = button_object;
    ObjectSlot::Checked(player);
    if (linked != 0)
    {
        const ObjectPose &button_pose = linked->state.render.pose;
        uint32 x = (uint32)button_pose.pos.xyz.x;
        uint32 z = (uint32)button_pose.pos.xyz.z;
        uint32 y = (uint32)button_pose.pos.xyz.y;
        game_progress.effect_pool.SpawnWhackBurst(x, y, z + 0x40);
    }
    owner.state.render.PlaySpatialSound(0x802, 0xffffff9c, 127, 1500);
    this->mode = 1;
    owner.state.render.tex_time = 0;
    player = game_progress.level_bindings.player;
    uint32 flags = ObjectSlot::Checked(player).state.behavior.player.flags;
    ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x2000000;
    player_lifecycle.objects.sequence_tv = &owner;
    player = game_progress.level_bindings.player;
    flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
    ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags & 0xffffffbf;
    player = game_progress.level_bindings.player;
    flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
    ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags & 0xffffff7f;
    linked = remote_object;
    if (linked != 0)
    {
        ObjectSlot &remote = *linked;
        remote.state.render.flags &= 0xfffffbff;
        remote.RequestRemoval();
    }
    return 1;
}
