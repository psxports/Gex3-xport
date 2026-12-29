#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "costume_state.h"
#include "script_suspension.h"
#include "level_selection.h"

uint32 ContactPacket::IsPlayerAttack() const
{
    FUNCTION_MARKER(0x8007855c, "SLUS_008.06");
    ContactParticipant owner = this->other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!owner.Matches(player))
        return 0;
    if ((sint32)this->other_kind != 1)
        return 0;
    uint32 data = this->other_prim;
    uint32 type = level_res.ContactSphere(data).type;
    return type - 6 < 4 ? 1 : 0;
}

uint32 PlayerLifecycle::AttachPowerupIfFree(ObjectSlot *event_slot, uint32 mode)
{
    FUNCTION_MARKER(0x80077594, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = actor.flags;
    ObjectSlot::Checked(player);
    actor.flags = flags | 0x400;
    ObjectSlot *previous = objects.powerup;
    if (!previous)
    {
        objects.powerup = event_slot;
        this->asset.runtime.equipment.powerup_seg = (sint16)(mode);
    }
    return PackedObjectIdentity::From(previous).identity;
}

void SpitPowerState::Grant(ObjectSlot *event_slot, uint32 kind, uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081d14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    NamedResourceSlot res_idx;
    uint32 selection;
    if (kind == 1)
    {
        res_idx = ResourceSpitpowf;
        selection = 1;
    }
    else if (kind == 2)
    {
        res_idx = ResourceSpitpowi;
        selection = 4;
    }
    else
    {
        res_idx = ResourceSpitpowr;
        selection = 3;
    }
    uint32 resource = named_res.Get(res_idx);
    if (resource == 0)
        return;
    ObjectSlot *effect = ObjectPool::SpawnResourceObject(event_slot, resource, frame);
    if (!effect)
        return;
    uint32 result = player_lifecycle.AttachPowerupIfFree(effect, 0);
    player = game_progress.level_bindings.player;
    uint32 previous = (uint32)(sint32)player_lifecycle.asset.runtime.travel.face_pal;
    ObjectSlot::Checked(player).ChangePlayerFaceColors(previous, selection, &result);
    if (value != 0 && (PowerTvSettings::FromLevel(value).flags & 2) != 0)
        effect->state.behavior.spit_power.ticks = PowerTvSettings::SpitPowerTicks(value);
}

uint32 ObjectSlot::SpawnPlayerDust(uint32 distance)
{
    FUNCTION_MARKER(0x80072d00, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    SVECTOR effect_size = game_progress.default_puff_size;
    uint32 flags = actor.flags;
    uint32 result = flags & 0x40000000;
    if (result != 0)
        return result;
    uint32 resource = named_res.Get(ResourcePuffa);
    if (resource == 0)
        return 0x800a0000;
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    uint32 angle = ((uint32)motion_state.heading.requested - 0x400) & 0xfff;
    uint32 cosine = FixedCosine(angle);
    uint32 product = cosine * distance;
    angle = ((uint32)motion_state.heading.requested - 0x400) & 0xfff;
    uint32 x = (uint32)((sint32)product >> 12);
    uint32 sine = FixedSine(angle);
    product = sine * distance;
    uint32 y = (uint32)((sint32)product >> 12);
    uint32 random = game_random.Next();
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    SVECTOR effect_pos;
    effect_pos.vx = (sint16)(position + (x << 3) + (random & 0xf) - 7);
    random = game_random.Next();
    position = (uint16)actor.pose.pos.xyz.y;
    effect_pos.vy = (sint16)(position + (y << 3) + (random & 0xf) - 7);
    random = game_random.Next();
    position = (uint16)actor.pose.pos.xyz.z;
    effect_pos.vz = (sint16)(position + (random & 7) + 5);
    effect_pos.pad = 0;
    const LevelResource &effect_src = *level_res.Resource(resource);
    uint32 model = effect_src.ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(effect_pos, model, 0x14);
    if (effect == 0)
        return 0;
    result = EffectPool::SetPairVelocity(effect, x, y, 4, effect->links.address);
    EffectPool::ScalePair(effect, effect_size.vx, effect_size.vz, &result);
    return result;
}

uint32 ObjectSlot::HitPowerTv(const DamagePacket *packet, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800769d0, "SLUS_008.06");
    PowerTvState &tv = this->state.behavior.power_tv;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    uint32 source = actor.custom_data;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 previous = tv.last_attack;
    uint32 current = ObjectSlot::Checked(player).state.behavior.player.attack_count;
    ObjectSlot::Checked(player);
    if (previous != current && tv.mode == 0)
    {
        if ((tv.flags & 1) == 0)
        {
            LevelPlacement &settings = LevelPlacement::Checked(actor.placement);
            settings.flags |= 0x800;
        }
        uint32 flags = actor.event_flags;
        actor.event_flags = flags & 0xffffffef;
        tv.mode = 1;
        actor.tex_time = 0;
        uint32 random = game_random.Next();
        uint32 pitch = (uint32)((sint32)(((random & 0x1f) - 0xf) << 16) >> 16);
        this->state.render.PlaySpatialSound(0x80d, pitch, 0x6e, 2500);
        if (tv.reward == 5 && tv.flash_phase == 0)
        {
            tv.flash_phase = 1;
            tv.flash = 0;
            uint32 value = PowerTvSettings::CheckpointScript(source);
            SetLevelCheckpoint(value);
        }
        if (player_lifecycle.objects.ptbug != 0)
        {
            player = game_progress.level_bindings.player;
            flags = ObjectSlot::Checked(player).state.behavior.player.flags;
            ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x800;
        }
        player = &player_lifecycle.default_slot;
        current = ObjectSlot::Checked(player).state.behavior.player.attack_count;
        tv.last_attack = current;
    }
    uint32 result = (uint32)(sint32)packet->kind;
    if (result == 0)
        return this->RunEventScript(0x10000, frame);
    return result;
}

uint32 ObjectSlot::ContactPowerTv()
{
    FUNCTION_MARKER(0x80076b64, "SLUS_008.06");
    PowerTvState &tv = this->state.behavior.power_tv;
    ObjectRenderState &actor = this->state.render;
    uint32 source = actor.custom_data;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot *global_player = &player_lifecycle.default_slot;
    uint32 previous = tv.last_attack;
    uint32 result = global_player->state.behavior.player.attack_count;
    ObjectSlot::Checked(player);
    if (previous == result)
        return result;
    result = tv.mode;
    if (result != 0)
        return result;
    ContactPacket &event_packet = this->contact.Current();
    result = event_packet.IsPlayerAttack();
    if (result == 0)
        return result;
    if ((tv.flags & 1) == 0)
    {
        LevelPlacement &settings = LevelPlacement::Checked(actor.placement);
        settings.flags |= 0x800;
    }
    uint32 flags = actor.event_flags;
    actor.event_flags = flags & 0xffffffef;
    tv.mode = 1;
    actor.tex_time = 0;
    uint32 random = game_random.Next();
    uint32 pitch = (uint32)((sint32)(((random & 0x1f) - 0xf) << 16) >> 16);
    this->state.render.PlaySpatialSound(0x80d, pitch, 0x6e, 2500);
    if (tv.reward == 5 && tv.flash_phase == 0)
    {
        tv.flash_phase = 1;
        tv.flash = 0;
        uint32 value = PowerTvSettings::CheckpointScript(source);
        SetLevelCheckpoint(value);
    }
    if (player_lifecycle.objects.ptbug != 0)
    {
        ContactParticipant owner = event_packet.other;
        player = game_progress.level_bindings.player;
        if (owner.Matches(player))
        {
            flags = ObjectSlot::Checked(player).state.behavior.player.flags;
            ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x800;
        }
    }
    global_player = &player_lifecycle.default_slot;
    result = global_player->state.behavior.player.attack_count;
    tv.last_attack = result;
    return result;
}

uint32 ObjectSlot::ConsumePtbug(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800772f0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectEventHandler target = this->state.render.event_handler;
    ObjectSlot::Checked(player);
    uint32 kind = 0;
    if (!target.Empty())
        kind = target.Invoke(this, game, 0x7d4, 0, frame);
    switch (kind)
    {
        case 0:
        {
            uint32 next = game_progress.health_cur;
            ++next;
            game_progress.health_cur = (uint16)(next);
            sint32 maximum = (sint32)(sint16)game_progress.health_maximum;
            uint32 raw_maximum = game_progress.health_maximum;
            if (maximum < ((sint32)(next << 16) >> 16))
                game_progress.health_cur = (uint16)(raw_maximum);
            game_progress.hud.ShowHealth();
            if (audio_state.IsEffectPlaying(0x818) == 0)
                audio_state.PlayDefaultEffect(0x818, 0);
            break;
        }
        case 4:
        {
            uint32 next = game_progress.lives + 1;
            game_progress.lives = next;
            if (next == 100)
                game_progress.lives = 99;
            if (audio_state.IsEffectPlaying(0x817) == 0)
                audio_state.PlayDefaultEffect(0x817, 0);
            next = game_progress.lives;
            game_progress.hud.Show(0, next);
            break;
        }
        case 1:
        case 2:
        case 6:
        {
            if (player_lifecycle.objects.powerup != 0)
            {
                player = &player_lifecycle.default_slot;
                player_lifecycle.RemoveActiveSpitPower(player);
            }
            target = this->state.render.event_handler;
            uint32 value = target.Invoke(this, game, 0x7ef, 0, frame);
            player = &player_lifecycle.default_slot;
            SpitPowerState::Grant(player, kind, value, frame);
            player_lifecycle.asset.runtime.interactions.sound_interval = (uint16)(0x1e00);
            if (kind != 6)
            {
                uint32 sound = kind == 2 ? 0x825 : 0x80f;
                if (audio_state.IsEffectPlaying(sound) == 0)
                    audio_state.PlayDefaultEffect(sound, 0);
            }
            break;
        }
        default:
            break;
    }
    return this->RequestRemoval();
}

uint32 PickupEffect::HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008095c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).InitializePickupEffect(frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).UpdatePickupEffect(frame);
            return 1;
        case 0x7ee:
            ObjectSlot::Checked(event_slot).MarkPickupSequence();
            return 1;
        default:
            return 0;
    }
}

uint32 ObjectSlot::InitializePickupEffect(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800809e4, "SLUS_008.06");
    PickupEffect &effect = this->state.behavior.pickup;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x28;
    effect.phase = 0;
    effect.timer = 0;
    effect.angle = 0;
    effect.distance = 0;
    effect.ends_sequence = 0;
    this->state.render.PlaySpatialSound(0x81c, 90, 125, 0x7ff8);
    uint32 flags = actor.flags;
    actor.flags = flags | 0x80;
    return this->UpdatePickupEffect(frame);
}

uint32 ObjectSlot::UpdatePickupEffect(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080a58, "SLUS_008.06");
    PickupEffect &effect = this->state.behavior.pickup;
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    uint32 timer = effect.timer;
    ObjectSlot *player = game_progress.level_bindings.player;
    effect.timer = timer + 1;
    uint32 rotation = (uint16)actor.pose.angles.euler.z;
    uint32 phase = effect.phase;
    actor.pose.angles.euler.z = (sint16)(rotation + 0x60);
    SVECTOR displacement = {};
    if (phase == 0)
    {
        timer = effect.timer;
        displacement.vz = (sint16)(timer * 12 + 0x96);
        timer = effect.timer;
        uint32 radius = timer << 5;
        if ((sint32)(0x10 - timer) < 0)
            radius = (0x20 - timer) << 5;
        uint32 angle = effect.angle;
        uint32 product = FixedCosine(angle) * radius;
        displacement.vx = (sint16)((uint32)((sint32)product >> 12));
        angle = effect.angle;
        product = FixedSine(angle) * radius;
        displacement.vy = (sint16)((uint32)((sint32)product >> 12));
        uint32 offset = (uint16)displacement.vx;
        uint32 position = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
        actor.pose.pos.xyz.x = (sint16)(offset + position);
        offset = (uint16)displacement.vy;
        position = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
        actor.pose.pos.xyz.y = (sint16)(offset + position);
        offset = (uint16)displacement.vz;
        position = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
        uint32 z = offset + position;
        actor.pose.pos.xyz.z = (sint16)z;
        if (game_progress.cur_level == 0x0f)
            actor.pose.pos.xyz.z = (sint16)(z + 0x78);
        timer = effect.timer;
        uint32 scale = timer * 120 + 0x100;
        if ((sint32)scale >= 0x1001)
            scale = 0x1000;
        actor.pose.scale.xyz.x = (sint16)scale;
        actor.pose.scale.xyz.y = (sint16)scale;
        actor.pose.scale.xyz.z = (sint16)scale;
        game_progress.effect_pool.SpawnAlternatingBurst(this, 1, 0x800, 1);
        if (effect.timer == 0x20)
            effect.phase = 1;
        uint32 result = effect.angle + 0x80;
        effect.angle = result;
        return result;
    }
    if (phase != 1)
        return 1;
    displacement.vx = (sint16)(0);
    displacement.vy = (sint16)(0);
    uint32 distance = effect.distance;
    displacement.vz = (sint16)((distance << 1) + 0x216);
    SegmentMatrixSlot matrix = ObjectSlot::Checked(player).state.render.matrices;
    SVECTOR rotated_displacement;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &displacement, &rotated_displacement);
    actor.pose.pos.xyz.x = rotated_displacement.vx;
    actor.pose.pos.xyz.y = rotated_displacement.vy;
    actor.pose.pos.xyz.z = rotated_displacement.vz;
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    uint32 origin = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
    actor.pose.pos.xyz.x = (sint16)(position + origin);
    position = (uint16)actor.pose.pos.xyz.y;
    origin = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.y = (sint16)(position + origin);
    origin = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.z;
    z += origin;
    actor.pose.pos.xyz.z = (sint16)z;
    if (game_progress.cur_level == 0x0f)
        actor.pose.pos.xyz.z = (sint16)(z + 0x78);
    game_progress.effect_pool.SpawnAlternatingBurst(this, 1, 0x800, 0x14);
    timer = effect.timer;
    if (timer != 0x40)
    {
        if ((timer & 3) != 0)
            return 0x7ff8;
        return this->state.render.PlaySpatialSound(0x802, 0x1f4, 0x7d, 0x7ff8);
    }
    uint32 first_model = named_res.Get(ResourceCoinbon);
    uint32 model = actor.resource;
    uint32 pitch;
    if (first_model == model)
        pitch = 0x64;
    else
        pitch = named_res.Get(ResourceCoinpaw) == model ? 0xc8 : 0;
    this->state.render.PlaySpatialSound(0x827, pitch, 0x7d, 0x7ff8);
    game_progress.effect_pool.SpawnAlternatingBurst(this, 0x18, 0x1000, 0x1e);
    this->RunEventScript(0x40000, frame);
    uint32 flags = actor.flags;
    actor.flags = ((flags | 0x10) & 0xfffffbff) | 0x20;
    if (effect.ends_sequence != 0)
    {
        ObjectSlot::Checked(player);
        ObjectSlot::Checked(player).state.behavior.player.action = 0x20000000;
        player_lifecycle.objects.sequence_tv = 0;
        player_lifecycle.asset.runtime.movement.phase = (sint16)(0);
    }
    uint32 first_res = named_res.Get(ResourceRemred);
    model = actor.resource;
    if (first_res == model)
    {
        uint32 value = game_progress.remote_count;
        return game_progress.hud.Show(3, value);
    }
    uint32 result = named_res.Get(ResourceGexhead);
    if (result == model)
    {
        uint32 value = game_progress.lives;
        result = game_progress.hud.Show(0, value);
    }
    return result;
}

uint32 ObjectSlot::MarkPickupSequence()
{
    FUNCTION_MARKER(0x80080fc8, "SLUS_008.06");
    this->state.behavior.pickup.ends_sequence = 1;
    return 1;
}
