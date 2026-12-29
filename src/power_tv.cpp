#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 ObjectSlot::SetPowerTvTextureRange()
{
    FUNCTION_MARKER(0x800764f4, "SLUS_008.06");
    PowerTvState &tv = this->state.behavior.power_tv;
    ObjectRenderState &actor = this->state.render;
    uint32 owner = actor.resource;
    uint32 model = level_res.Resource(owner)->LevelModelAddress(actor.model_idx);
    const LevelModel &desc = level_res.Model(model);
    uint32 selector = (uint32)(sint32)tv.reward;
    uint32 triple = 3 * selector;
    uint32 stride = desc.FirstTextureTrack().duration;
    uint32 start_tex_time = (triple + 1) * stride;
    tv.first_tex = (sint16)start_tex_time;
    stride = desc.FirstTextureTrack().duration;
    uint32 last = (triple + 4) * stride - 1;
    tv.last_tex = (sint16)last;
    actor.tex_time = (sint16)start_tex_time;
    tv.anim_step = -1;
    return 0xffffffff;
}

uint32 ObjectSlot::InitializePowerTv()
{
    FUNCTION_MARKER(0x8007657c, "SLUS_008.06");
    PowerTvState &tv = this->state.behavior.power_tv;
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    uint32 source = actor.custom_data;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor.flags = flags | 0x80;
    if (source != 0)
    {
        const PowerTvSettings &settings = PowerTvSettings::FromLevel(source);
        tv.reward = settings.reward;
        tv.flags = settings.flags;
    }
    else
        tv.reward = 0;
    tv.mode = 0;
    LevelPlacement *settings = actor.placement;
    if ((LevelPlacement::Checked(settings).flags & 0x800) == 0)
        return this->SetPowerTvTextureRange();
    tv.mode = 2;
    uint32 owner = actor.resource;
    uint32 clip_idx = actor.pose.animation;
    uint32 count = (uint16)level_res.Resource(owner)->LevelAnimationFrames((sint32)clip_idx);
    actor.tex_time = 0;
    uint32 result = count - 1;
    actor.pose.frame = (sint16)result;
    return result;
}

uint32 ObjectSlot::UpdatePowerTv(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007662c, "SLUS_008.06");
    PowerTvState &tv = this->state.behavior.power_tv;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x50;
    if (tv.mode - 1 >= 2)
    {
        uint32 next = (uint16)actor.tex_time + 1;
        actor.tex_time = (sint16)next;
        sint32 last = tv.last_tex;
        if (last < ((sint32)(next << 16) >> 16))
        {
            uint32 start_tex_time = (uint16)tv.first_tex;
            actor.tex_time = (sint16)start_tex_time;
        }
    }
    if (tv.mode == 1)
    {
        sint32 delay = tv.delay;
        uint32 next_delay = (uint16)tv.delay - 1;
        bool advance = true;
        if (delay > 0)
        {
            tv.delay = (sint16)next_delay;
            if ((next_delay << 16) != 0)
                advance = false;
            else
            {
                uint32 start_tex_time = (uint16)tv.first_tex;
                actor.tex_time = (sint16)start_tex_time;
            }
        }
        if (advance)
        {
            uint32 selector = (uint32)(sint32)tv.anim_step;
            actor.AdvanceAnimationByDistanceOrTime(selector);
            if (tv.anim_step == -1001 && actor.pose.frame == 0x1a)
            {
                uint32 flags = actor.event_flags;
                actor.event_flags = flags | 0x10;
            }
            if ((actor.event_flags & 0x10) != 0)
            {
                if ((tv.flags & 1) != 0)
                {
                    if (tv.anim_step == -1001)
                    {
                        tv.mode = 0;
                        actor.pose.frame = 0;
                        tv.anim_step = -1;
                        return 0xffffffff;
                    }
                    tv.delay = (sint16)0x1e;
                    tv.anim_step = -1001;
                    actor.AdvanceAnimationByDistanceOrTime(0xfffffc17);
                    uint32 flags = actor.event_flags;
                    actor.event_flags = flags & 0xffffffef;
                }
                else
                {
                    tv.mode = 2;
                    actor.AdvanceAnimationByDistanceOrTime(0xfffffc17);
                }
                uint32 random = game_random.Next();
                uint32 pitch = (uint32)((sint32)(((random & 0x1f) - 0xf) << 16) >> 16);
                this->state.render.PlaySpatialSound(0x80c, pitch, 0x6e, 2500);
                uint32 selection = (uint32)(sint32)tv.reward;
                if (selection != 5)
                {
                    uint32 x = (uint16)actor.pose.pos.xyz.x;
                    uint32 z = (uint16)actor.pose.pos.xyz.z;
                    actor.pose.pos.xyz.x = (sint16)(x - 0x8c);
                    actor.pose.pos.xyz.z = (sint16)(z + 0x8c);
                    ObjectSlot *reward = named_res.Spawn(this, ResourcePtbug, frame);
                    x = (uint16)actor.pose.pos.xyz.x;
                    z = (uint16)actor.pose.pos.xyz.z;
                    actor.pose.pos.xyz.x = (sint16)(x + 0x8c);
                    actor.pose.pos.xyz.z = (sint16)(z - 0x8c);
                    if (reward != 0)
                    {
                        ObjectEventHandler target = reward->state.render.event_handler;
                        if (!target.Empty())
                            target.Invoke(reward, game, 0x7d3, selection, frame);
                        random = game_random.Next();
                        pitch = (uint32)((sint32)(((random & 0x1f) - 0xf) << 16) >> 16);
                        this->state.render.PlaySpatialSound(0x81c, pitch, 0x50, 2500);
                    }
                }
            }
        }
    }
    uint32 phase = tv.flash_phase;
    if (phase == 1 || phase == 2)
    {
        uint32 strength = (uint32)(sint32)tv.flash;
        strength *= phase == 1 ? 85 : 5;
        strength = (uint32)((sint32)(strength << 16) >> 16);
        uint32 pool = game_progress.frame_buffers.active_packets;
        uint32 order = game_progress.frame_buffers.active_order_table;
        game_progress.frame_buffers.SubmitScreenBlend(strength, strength, strength, 1, pool, order);
        if (phase == 1)
        {
            sint32 count = tv.flash;
            uint32 next = (uint16)tv.flash + 1;
            if (count < 3)
            {
                tv.flash = (sint16)next;
                return next;
            }
            tv.flash_phase = 2;
            tv.flash = (sint16)0x33;
            return 0x33;
        }
        if (tv.flash >= 11)
        {
            game_text_state.QueueCenteredText(GameTextCatalog::Lookup(0x48), GameTextCatalog::OriginalAddress(0x48), 0x78, 0x200, 0, 0);
        }
        sint32 count = tv.flash;
        uint32 next = (uint16)tv.flash - 1;
        if (count > 0)
            tv.flash = (sint16)next;
        else
            tv.flash_phase = 0;
        return next;
    }
    return 2;
}

uint32 PowerTvState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80076450, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).InitializePowerTv();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).UpdatePowerTv(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).ContactPowerTv();
            return 1;
        case 5:
            LevelPlacement::Checked(data.placement).ResetPowerTv();
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).HitPowerTv(data.damage, frame);
            return 1;
        default:
            return 0;
    }
}

uint32 LevelPlacement::ResetPowerTv()
{
    FUNCTION_MARKER(0x80076568, "SLUS_008.06");
    uint32 result = this->flags & 0xfffff7ff;
    this->flags = result;
    return result;
}
