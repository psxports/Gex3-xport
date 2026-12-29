#include <string.h>

#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "path_cursor.h"
#include "controller_input.h"

ObjectEventHandler GenericObjectState::ForwardedHandler() const
{
    // the optional handler shares the original platform payload word
    return ObjectEventHandler::Resolve(platform ? platform->command_payload : 0);
}

uint32 GenericObjectState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003acfc, "SLUS_008.06");
    uint32 payload = data.value;
    uint32 frame = guest_stack - 0x30;
    switch (message)
    {
        case 1:
        case 2:
        case 3:
        case 8:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            GenericObjectState &state = slot.state.behavior.generic;
            if (message != 1)
            {
                uint32 flags = (uint16)state.flags;
                if ((flags & 0x100) != 0)
                {
                    const ObjectEventHandler target = state.ForwardedHandler();
                    if (target.Invoke(event_slot, game, message, data, frame) == 0)
                        return 1;
                }
            }
            if (message == 1)
                state.Initialize(slot, frame);
            else if (message == 2)
                state.Update(slot, game, frame);
            else if (message == 3)
                state.Collide(slot, game, frame);
            else if (data.damage && data.contact)
                state.Damage(slot, *data.damage, *data.contact, frame);
            uint32 flags = (uint16)state.flags;
            if ((flags & 0x100) != 0)
            {
                const ObjectEventHandler target = state.ForwardedHandler();
                target.Invoke(event_slot, game, message, data, frame);
            }
            return 1;
        }
        case 5:
            ResetPlacement(data.placement, 8);
            return 1;
        case 9:
            HandleCommand(event_slot, payload, frame);
            return 1;
        case 2010:
            ActivatePath(ObjectSlot::Checked(event_slot), frame);
            return 1;
        case 2013:
        {
            uint32 resource = ObjectSlot::Checked(event_slot).state.render.resource;
            uint32 flags = level_res.ModelResource(resource).render_flags;
            if ((flags & 1) == 0)
                return 0;
            uint32 selector = (uint32)(sint8)ObjectSlot::Checked(event_slot).state.behavior.generic.destruction_selector;
            event_slot->SpawnIceCube(selector, frame);
            return 1;
        }
        case 2015:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.generic.SeekPath(slot, payload);
            return 1;
        }
        case 2018:
            TranslateWithoutPath(ObjectSlot::Checked(event_slot), *data.translation);
            return 1;
        case 2020:
            ObjectSlot::Checked(event_slot).RunEventScript(0x01000000, frame);
            return 1;
        default:
            return 0;
    }
}

uint32 GenericObjectState::Initialize(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b120, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x20;
    uint32 resource = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    const LevelModel &mesh = level_res.Model(model);
    health = 1;
    destruction_selector = 1;
    flags = 1;
    last_attack = 0xffffffff;
    platform = 0;
    if (mesh.tex_anim != 0)
    {
        const TextureTrack &track = mesh.FirstTextureTrack();
        tex_duration = (sint8)track.duration;
        last_tex = (sint8)(track.frames - 1);
    }
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(slot, commands, frame);
    commands = actor.custom_data;
    if (commands != 0)
        Configure(slot, commands, frame);
    LevelPlacement *intro = actor.placement;
    uint32 intro_flags = 0;
    if (intro != 0)
        intro_flags = LevelPlacement::Checked(intro).flags;
    if (intro != 0 && (intro_flags & 0x800) != 0)
    {
        uint32 value = slot.PathDuration();
        uint32 selector = (uint32)(sint16)(value & 0xffff);
        slot.SeekPath(selector, paths);
        uint32 cached_flags = actor.flags;
        actor.flags = (cached_flags ^ 0x01000000) | 0x100000;
    }
    else
    {
        slot.ResetPath(paths);
    }
    resource = actor.resource;
    uint32 res_flags = level_res.Resource(resource)->event_flags;
    if ((res_flags & 0x200000) != 0)
    {
        uint32 cached_flags = actor.flags;
        actor.flags = cached_flags | 8;
    }
    uint32 cached_flags = (uint16)flags;
    if ((cached_flags & 0x80) != 0)
        return InitializePlatform(slot, 0x80, frame);
    return 0;
}

static const uint8 object_command_names[31][9] = {
    "numcoll_", "val_scal", "cmd_invl", "cmd_once", "cmd_pinv", "cmd_arot", "cmd_clof", "cmd_clon", "cmd_die_", "cmd_move", "sigkeys_", "sigkeys2", "cmd_sspl", "cmd_rspl", "antgofrm", "val_tset", "cmd_tgo_", "cmd_tstp", "cmd_ttog", "vls_tloo", "ptr_ttab", "val_anim", "val_mset", "cmd_mstp", "cmd_mgo_", "cmd_mtog", "ptr_msig", "val_modl", "ptr_mtab", "cmd_tuch", "funplat_",
};

uint32 ObjectRenderState::SelectTextureFrame(uint32 selector)
{
    FUNCTION_MARKER(0x8003b030, "SLUS_008.06");
    uint32 desc = resource;
    sint32 sel_model = model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)sel_model);
    const LevelModel &mesh = level_res.Model(model);
    if (!mesh.tex_anim)
        return 0;
    const TextureTrack &track = mesh.FirstTextureTrack();
    uint32 count = track.frames;
    sint32 maximum = (sint32)(count - 1);
    sint32 sel = (sint16)selector;
    bool use_last = sel > 0 ? sel >= maximum : maximum <= 0;
    if (use_last)
    {
        uint32 last = (uint16)track.frames;
        sel = (sint16)(last - 1);
    }
    else if (sel < 0)
        sel = 0;
    uint32 element_size = track.duration;
    uint32 offset = (uint32)sel * element_size;
    tex_time = (sint16)offset;
    return (uint32)sel;
}

uint32 GenericObjectState::Update(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b48c, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x20;
    if ((sint32)actor.event_flags < 0)
    {
        if (game_progress.camera_modes.Current() == 6)
        {
            if (game_progress.camera_modes.LookModeReady() != 0 && actor.IsInLookFocus() != 0)
            {
                ObjectSlot *player = game_progress.level_bindings.player;
                uint32 contact = ObjectSlot::Checked(player).state.render.pending_sequence;
                ObjectSlot::Checked(player);
                if (contact == 0 && player_lifecycle.asset.runtime.jump.damage_timer == 0)
                {
                    player_lifecycle.asset.runtime.jump.damage_timer = (sint16)(35);
                    uint32 result = slot.FindEventScript(0x40000000);
                    player = game_progress.level_bindings.player;
                    ObjectSlot::Checked(player).state.render.pending_sequence = result;
                    game_progress.camera_modes.DelayLookRecovery(30);
                }
            }
        }
    }
    if (((uint16)flags & 0x80) != 0)
        UpdatePlatform(slot, game, frame);
    else
    {
        slot.UpdatePath(paths, frame);
        slot.UpdatePlatformContact(game, frame);
    }
    bool check_signal = signals != 0;
    if (!check_signal)
        check_signal = (actor.flags & 8) != 0;
    if (check_signal)
    {
        uint32 cached_flags = (uint16)flags;
        uint32 channel = (cached_flags & 0x20) ? 2 : (cached_flags & 0x10) ? 1 : 0;
        const PathCursor &cursor = paths[channel];
        uint16 remainder = cursor.time_and_mode;
        bool eligible = channel ? (remainder & 0xfffe) == 0 : remainder == 0;
        if (eligible)
        {
            cached_flags = (uint16)flags;
            uint32 table = signals;
            bool scripted = (cached_flags & 4) != 0;
            bool notify = !scripted && table == 0;
            if (!notify)
            {
                uint32 stride = scripted ? sizeof(PathScriptSignal) : sizeof(PathSignalKey);
                for (;; table += stride)
                {
                    // the final negative key has no script field
                    const PathSignalKey &key = ScriptCommand<PathSignalKey>(table);
                    if (key.index < 0)
                        break;
                    if (key.index != (sint16)cursor.seg)
                        continue;
                    if (scripted)
                    {
                        uint32 sequence = ScriptCommand<PathScriptSignal>(table).sequence;
                        script_suspension.RunObjectScript(&slot, sequence + 4, frame);
                    }
                    else
                        notify = true;
                    break;
                }
            }
            if (notify)
                slot.RunEventScript(0x200000, frame);
        }
    }
    if ((actor.flags & 0x80) != 0 && ((uint16)flags & 2) != 0)
    {
        uint32 counter = (uint16)tex_tick;
        sint32 threshold = (sint8)tex_duration;
        ++counter;
        tex_tick = (uint16)(counter);
        if ((sint16)counter >= threshold)
        {
            uint32 table = tex_sequence;
            tex_tick = 0;
            sint32 sel;
            bool remove = false;
            if (table != 0)
            {
                uint32 index = (uint16)tex_idx;
                ++index;
                tex_idx = (uint16)(index);
                uint32 offset = (uint32)(sint32)(sint16)index << 2;
                sel = ScriptCommand<TextureSequenceEntry>(table + offset).frame;
                if (sel < 0)
                {
                    uint32 cached_flags = (uint16)flags;
                    tex_idx = 0;
                    sel = ScriptCommand<TextureSequenceEntry>(table).frame;
                    remove = (cached_flags & 0x400) != 0;
                }
            }
            else
            {
                uint32 current = actor.CurrentTextureFrame();
                sel = (sint16)current;
                sint32 last = (sint8)last_tex;
                ++sel;
                if (last < sel)
                {
                    if (((uint16)flags & 0x400) != 0)
                        remove = true;
                    else
                        sel = (sint8)first_tex;
                }
            }
            if (remove)
                slot.RequestRemoval();
            actor.SelectTextureFrame((uint32)(sint32)(sint16)sel);
        }
    }
    uint32 result = (uint16)flags & 1;
    if (result == 0)
        return result;
    uint32 desc = actor.resource;
    result = level_res.Resource(desc)->anims;
    if (result == 0)
        return result;
    slot.state.render.AdvanceAnimationByDistanceOrTime(0xffffffff);
    result = actor.event_flags & 0x10;
    if (result == 0)
        return result;
    uint32 sequence = anim_signal;
    if (sequence != 0)
    {
        script_suspension.RunObjectScript(&slot, sequence + 4, frame);
        anim_signal = 0;
    }
    actor.event_flags = actor.event_flags & 0xffffffef;
    result = anim_sequence;
    if (result == 0)
        return result;
    uint32 index = (uint16)anim_idx;
    uint32 table = anim_sequence;
    ++index;
    anim_idx = (uint16)(index);
    uint32 offset = (uint32)(sint32)(sint16)index << 3;
    sint32 animation = ScriptCommand<AnimationSequencePrefix>(table + offset).animation;
    if (animation < 0)
    {
        anim_idx = 0;
        animation = ScriptCommand<AnimationSequencePrefix>(table).animation;
    }
    actor.pose.animation = (uint16)((uint32)animation);
    return (uint32)animation;
}

uint32 GenericObjectState::Damage(ObjectSlot &slot, const DamagePacket &packet, const ContactPacket &contact, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b8a8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ContactParticipant linked = contact.recipient;
    ObjectSlot *controlled = game_progress.level_bindings.player;
    bool player_contact = linked.Matches(controlled);
    if (player_contact)
    {
        uint32 current = ObjectSlot::Checked(game_progress.level_bindings.player).state.behavior.player.attack_count;
        uint32 previous = last_attack;
        if (previous == current)
            return previous;
        last_attack = current;
    }
    uint32 cached_flags = (uint16)flags;
    if ((cached_flags & 8) == 0 && (!player_contact || (cached_flags & 0x40) == 0))
        slot.state.render.ApplyDamage(&health, packet, contact);
    sint32 mode = (sint8)health;
    if (mode <= 0)
    {
        uint32 selector = (uint32)(sint8)destruction_selector;
        return slot.StartDestruction(selector, 0, frame);
    }
    sint32 side = packet.kind;
    uint32 mask;
    if (side == 0)
        mask = 0x10000;
    else if (side == 1)
        mask = 0x20000;
    else
        return 0xffffffff;
    return slot.RunEventScript(mask, frame);
}

uint32 GenericObjectState::ActivatePath(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003b9a4, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x18;
    slot.RunEventScript(0x8000, frame);
    uint32 resource = actor.resource;
    uint32 flags = level_res.Resource(resource)->flags;
    if ((flags & 0x4000) == 0)
        return 0;
    flags = actor.flags;
    if ((flags & 0x100000) != 0)
        return 0x10000;
    uint32 properties = actor.event_flags;
    if ((properties & 0x10000) == 0)
        actor.event_flags = properties | 0x1000;
    flags = actor.flags;
    if ((flags & 0x100000) != 0)
        return 0x02000000;
    uint32 result = flags | 0x02000000;
    actor.flags = result;
    return result;
}

uint32 GenericObjectState::Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ba38, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 cached_flags = (uint16)flags;
    if ((cached_flags & 0x80) != 0)
        return ContactPlatform(slot, game, frame);
    slot.DispatchContactDamage(game, frame);
    return slot.NotifyPlayerPlatformContact(game, frame);
}

void GenericObjectState::Configure(ObjectSlot &slot, uint32 commands, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ba9c, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x28;
    uint32 cursor = commands;
    if (commands == 0)
        return;
    for (;;)
    {
        const LevelPropertyKey &key = ScriptCommand<LevelPropertyKey>(cursor);
        if (key.IsEnd())
            return;
        sint32 tex_selector = -1;
        uint32 command_words = 2;
        bool recognized = false;
        for (uint32 command = 0; command < 31; ++command)
        {
            if (!key.Matches(object_command_names[command]))
                continue;
            recognized = true;
            switch (command)
            {
                case 0:
                    destruction_selector = (sint8)ScriptCommand<LevelValueProperty>(cursor).value;
                    command_words = 3;
                    break;
                case 1:
                {
                    sint32 scale_percent = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    if (scale_percent >= 800)
                        scale_percent = 800;
                    else if (scale_percent < 13)
                        scale_percent = 13;
                    sint32 scale = (scale_percent * 4096) / 100;
                    command_words = 3;
                    actor.pose.scale.xyz.z = (sint16)((uint32)scale);
                    actor.pose.scale.xyz.y = (sint16)((uint32)scale);
                    actor.pose.scale.xyz.x = (sint16)((uint32)scale);
                    break;
                }
                case 2:
                    flags |= 8;
                    break;
                case 3:
                    actor.flags = actor.flags | 0x80;
                    flags |= 0x402;
                    break;
                case 4:
                    flags |= 0x40;
                    break;
                case 5:
                    actor.render_flags = actor.render_flags | 2;
                    break;
                case 6:
                    slot.SetCategoryFlags(0x1f000);
                    break;
                case 7:
                    slot.ClearCategoryFlags(0x1f000);
                    break;
                case 8:
                {
                    sint32 col_selector = (sint8)destruction_selector;
                    slot.StartDestruction((uint32)col_selector, 0, frame);
                    return;
                }
                case 9:
                    actor.pose.Translate(ScriptCommand<ObjectTranslation>(cursor + (uint32)sizeof(LevelPropertyKey)));
                    break;
                case 10:
                case 11:
                {
                    command_words = 3;
                    uint32 cached_flags = (uint16)flags;
                    uint32 signal_table = ScriptCommand<LevelValueProperty>(cursor).value;
                    cached_flags = command == 10 ? cached_flags & 0xfffb : cached_flags | 4;
                    signals = signal_table;
                    flags = (uint16)(cached_flags);
                    break;
                }
                case 12:
                    flags |= 0x20;
                    break;
                case 13:
                    flags |= 0x10;
                    break;
                case 14:
                    tex_selector = (uint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    command_words = 3;
                    break;
                case 15:
                {
                    uint32 cached_flags = actor.flags;
                    tex_selector = (uint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    actor.flags = cached_flags | 0x80;
                    flags &= 0xfffd;
                    command_words = 3;
                    break;
                }
                case 16:
                    actor.flags = actor.flags | 0x80;
                    flags |= 2;
                    break;
                case 17:
                    actor.flags = actor.flags | 0x80;
                    flags &= 0xfffd;
                    break;
                case 18:
                    actor.flags = actor.flags | 0x80;
                    flags ^= 2;
                    break;
                case 19:
                {
                    actor.flags = actor.flags | 0x80;
                    tex_sequence = 0;
                    uint32 first_frame = (uint8)ScriptCommand<LevelValueProperty>(cursor).value;
                    command_words = 3;
                    first_tex = (sint8)(first_frame);
                    uint32 last_frame = (uint8)(ScriptCommand<LevelValueProperty>(cursor).value >> 16);
                    uint32 cached_flags = (uint16)flags;
                    tex_selector = first_tex;
                    flags = (uint16)(cached_flags | 2);
                    last_tex = (sint8)(last_frame);
                    break;
                }
                case 20:
                {
                    uint32 table = ScriptCommand<LevelValueProperty>(cursor).value;
                    tex_sequence = table;
                    if (table != 0)
                    {
                        actor.flags = actor.flags | 0x80;
                        uint32 cached_flags = (uint16)flags;
                        tex_idx = 0;
                        tex_selector = ScriptCommand<InitialTextureSelector>(table).frame;
                        flags = (uint16)(cached_flags | 2);
                    }
                    command_words = 3;
                    break;
                }
                case 21:
                {
                    uint32 animation = (uint8)ScriptCommand<LevelValueProperty>(cursor).value;
                    actor.pose.frame = 0;
                    actor.pose.animation = (uint16)animation;
                    uint32 cached_flags = (uint16)flags;
                    command_words = 3;
                    anim_sequence = 0;
                    flags = (uint16)(cached_flags | 1);
                    break;
                }
                case 22:
                {
                    actor.pose.frame = (sint16)((uint8)ScriptCommand<LevelValueProperty>(cursor).value);
                    uint32 cached_flags = (uint16)flags;
                    command_words = 3;
                    anim_sequence = 0;
                    flags = (uint16)(cached_flags & 0xfffe);
                    break;
                }
                case 23:
                    flags &= 0xfffe;
                    break;
                case 24:
                    flags |= 1;
                    break;
                case 25:
                    flags &= 1;
                    break;
                case 26:
                    anim_signal = ScriptCommand<LevelValueProperty>(cursor).value;
                    command_words = 3;
                    break;
                case 27:
                    actor.model_idx = (sint16)((uint16)ScriptCommand<LevelValueProperty>(cursor).value);
                    command_words = 3;
                    break;
                case 28:
                {
                    uint32 table = ScriptCommand<LevelValueProperty>(cursor).value;
                    anim_sequence = table;
                    if (table != 0)
                        anim_idx = 0;
                    command_words = 3;
                    break;
                }
                case 29:
                    flags |= 0x200;
                    break;
                case 30:
                {
                    uint32 cached_flags = (uint16)flags;
                    command_words = 20;
                    platform = &level_res.Platform(cursor + (uint32)sizeof(LevelPropertyKey));
                    flags = (uint16)(cached_flags | 0x80);
                    break;
                }
            }
            break;
        }
        sint32 sel = (sint16)tex_selector;
        if (sel >= 0)
            actor.SelectTextureFrame((uint32)sel);
        if (recognized)
        {
            cursor += command_words << 2;
        }
        else
        {
            uint32 skipped = LevelPropertyKey::SkipCommand(cursor);
            if (skipped == 0)
                return;
        }
    }
}

void GenericObjectState::HandleCommand(ObjectSlot *event_slot, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c4f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (payload != 0)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.generic.Configure(slot, payload, frame);
    }
}

uint32 GenericObjectState::SeekPath(ObjectSlot &slot, uint32 value)
{
    FUNCTION_MARKER(0x8003c520, "SLUS_008.06");
    uint32 selector = (uint32)(sint16)(value & 0xffff);
    return slot.SeekPath(selector, paths);
}

uint32 GenericObjectState::TranslateWithoutPath(ObjectSlot &slot, const ObjectTranslation &translation)
{
    FUNCTION_MARKER(0x8003cce8, "SLUS_008.06");
    uint32 result = slot.FindPaths(0);
    if (result != 0)
        return result;
    return slot.state.render.pose.Translate(translation);
}

uint32 GenericObjectState::ResetPlacement(LevelPlacement *placement, uint32 fallback)
{
    FUNCTION_MARKER(0x8003cd64, "SLUS_008.06");
    if (!placement)
        return fallback;
    uint32 resource = placement->resource;
    if (resource == 0)
        return 0;
    uint32 flags = level_res.Resource(resource)->flags;
    uint32 result = flags & 0x800000;
    if (result != 0)
        return result;
    flags = placement->flags;
    result = flags & 0xfffff7ff;
    placement->flags = result;
    return result;
}

uint32 GenericObjectState::InitializePlatform(ObjectSlot &slot, uint32 fallback, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003cda8, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x28;
    PlatformMotion *motion_settings = platform;
    if (!motion_settings)
        return fallback;
    PlatformMotion &motion = PlatformMotion::Checked(motion_settings);
    uint32 value = motion.tilt_limit;
    if (value == 0)
        value = 256;
    uint32 next = motion.speed_limit;
    motion.tilt_limit = value;
    if (next == 0)
        next = 40;
    motion.speed_limit = next;
    value = (uint32)actor.pose.pos.xyz.z;
    motion.original_height = value;
    LevelPlacement *intro = actor.placement;
    value = 0;
    if (intro != 0)
        value = (uint32)(sint16)LevelPlacement::Checked(intro).rotation[2];
    motion.original_yaw = value;
    value = (uint16)actor.pose.pos.xyz.x;
    uint16 ray_end[4];
    uint16 ray_start[3];
    ray_start[0] = (uint16)(value);
    ray_end[0] = (uint16)(value);
    value = (uint16)actor.pose.pos.xyz.y;
    ray_start[1] = (uint16)(value);
    ray_end[1] = (uint16)(value);
    value = (uint16)actor.pose.pos.xyz.z;
    ray_end[2] = (uint16)(value);
    value = (uint16)actor.pose.pos.xyz.z;
    ray_start[2] = (uint16)(value + 128);
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    return col_state.TraceObjectTerrain(terrain, ray_end, ray_start, &slot, frame);
}

uint32 ObjectRenderState::CurrentTextureFrame() const
{
    FUNCTION_MARKER(0x8003b0d0, "SLUS_008.06");
    uint32 desc = resource;
    sint32 sel_model = model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)sel_model);
    const LevelModel &mesh = level_res.Model(model);
    uint32 offset = (uint16)tex_time;
    sint32 result = (sint16)offset;
    if (mesh.tex_anim)
    {
        sint32 size = (sint32)mesh.FirstTextureTrack().duration;
        if (size == 0)
            result = result < 0 ? 1 : -1;
        else
            result /= size;
    }
    return (uint32)(sint32)(sint16)result;
}

uint32 ObjectRenderState::IsInLookFocus() const
{
    FUNCTION_MARKER(0x8003b29c, "SLUS_008.06");
    SetRotMatrix(&game_progress.camera_matrices.projection);
    for (uint32 column = 0; column < 3; ++column)
    {
        const MATRIX &rotation = *game_progress.frame_buffers.MatrixSpan(matrices);
        uint32 x = (uint16)rotation.m[0][column];
        uint32 y = (uint16)rotation.m[1][column];
        uint32 z = (uint16)rotation.m[2][column];
        xport_gte_write_data(9, x);
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0x49e012);
        x = xport_gte_read_data(9);
        y = xport_gte_read_data(10);
        z = xport_gte_read_data(11);
    }
    SetTransMatrix(&game_progress.camera_matrices.projection);
    const MATRIX &translation = *game_progress.frame_buffers.MatrixSpan(matrices);
    uint32 y = (uint16)translation.t[1];
    uint32 x = (uint16)translation.t[0];
    xport_gte_write_data(0, x | (y << 16));
    xport_gte_write_data(1, (uint32)translation.t[2]);
    xport_gte_execute(0x480012);
    uint32 horizontal = xport_gte_read_data(25);
    uint32 vertical = xport_gte_read_data(26);
    uint32 depth = xport_gte_read_data(27);
    if (depth - 321 >= 0x81f)
        return 0;
    sint32 proj_x = (sint32)(horizontal * 320) / (sint32)depth;
    sint32 proj_y = (sint32)(vertical * 320) / (sint32)depth;
    return proj_x > -50 && proj_x < 50 && proj_y > -50 && proj_y < 50;
}

uint32 ObjectRenderState::ApplyDamage(uint8 *health, const DamagePacket &packet, const ContactPacket &contact) const
{
    FUNCTION_MARKER(0x8003cbc0, "SLUS_008.06");
    bool blocked = !contact.AllowsDamage();
    uint32 desc = resource;
    uint32 res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 0x20000000) != 0)
    {
        uint32 payload_flags = packet.flags;
        if ((payload_flags & 1) == 0)
            blocked = true;
    }
    desc = resource;
    res_flags = level_res.Resource(desc)->flags;
    if (res_flags & 0x02000000)
    {
        sint32 side = packet.kind;
        if (side != 2)
            blocked = true;
    }
    else if (res_flags & 0x01000000)
    {
        sint32 side = packet.kind;
        if (side != 0)
            blocked = true;
    }
    else if (res_flags & 0x04000000)
    {
        sint32 side = packet.kind;
        if (side != 1 && side != 3)
            blocked = true;
    }
    if (blocked)
        return 0;
    if (health != 0)
    {
        uint32 previous = *health;
        uint32 dec = (uint8)packet.damage;
        uint32 remaining = previous - dec;
        *health = (uint8)remaining;
        if ((sint32)(remaining << 24) <= 0)
            *health = 0;
    }
    return 1;
}

uint32 ObjectSlot::UpdatePlatformContact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c614, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x18;
    uint32 flags = actor.flags;
    flags = (sint32)flags < 0 ? flags | 0x4000000 : flags & 0xfbffffff;
    actor.flags = flags;
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->flags & 0x2000) != 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        ObjectEventHandler callback = player->state.render.event_handler;
        if (!callback.Empty())
            callback.Invoke(player, game, 1002, *this, frame);
    }
    actor.flags = actor.flags & 0x7f7fffff;
    uint32 result = actor.event_flags & 0xfefffffc;
    actor.event_flags = result;
    return result;
}

uint32 ObjectSlot::DispatchContactDamage(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c6e0, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x48;
    ContactPacket &event_packet = contact.Current();
    ContactParticipant linked = event_packet.other;
    ContactClasses classes;
    event_packet.Classify(classes);
    uint32 recipient_class = classes.recipient;
    DamagePacket damage_packet = {
        1, {0, 0, 0},
         0, 0
    };
    bool notify_linked = false;
    if (recipient_class - 6 < 4)
    {
        uint32 other_class = classes.other;
        if (other_class == 9 || other_class - 3 < 3)
            notify_linked = true;
        else
            notify_linked = (sint32)event_packet.other_kind == 4;
    }
    if (notify_linked)
    {
        uint32 desc = actor.resource;
        uint32 flags = level_res.Resource(desc)->event_flags;
        uint32 type = 0;
        if (flags & 1)
            type = 3;
        else if (flags & 2)
            type = 4;
        else if (flags & 0x08000000)
            type = 7;
        else
        {
            uint32 secondary_flags = level_res.ModelResource(desc).render_flags;
            if (secondary_flags & 8)
                type = 9;
            else if (secondary_flags & 4)
                type = 8;
        }
        if (type != 0)
            damage_packet.kind = (sint16)type;
        ObjectSlot &linked_recipient = linked.RequireSlot();
        ObjectEventHandler target = linked_recipient.state.render.event_handler;
        if (target.Empty())
            return target.Token();
        return target.Invoke(&linked_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
    }
    uint32 flags = state.behavior.generic.flags;
    if ((flags & 0x200) == 0)
        return 9;
    recipient_class = classes.recipient;
    uint32 result = recipient_class - 3;
    if (recipient_class != 9)
    {
        result = result < 3;
        if (result == 0)
            return result;
    }
    sint32 kind = (sint32)event_packet.other_kind;
    if (kind == 3)
        return 3;
    ObjectEventHandler target = actor.event_handler;
    if (target.Empty())
        return target.Token();
    return target.Invoke(this, game, 8, StateEventPayload(damage_packet, event_packet), frame);
}

uint32 ObjectSlot::NotifyPlayerPlatformContact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c864, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = state.render.resource;
    uint32 flags = level_res.Resource(resource)->flags;
    if ((flags & 0x2000) == 0)
        return 0;
    ObjectSlot *controlled = &player_lifecycle.default_slot;
    ObjectEventHandler target = controlled->state.render.event_handler;
    if (target.Empty())
        return 0;
    return target.Invoke(controlled, game, 1003, *this, frame);
}

uint32 GenericObjectState::UpdatePlatform(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003ce80, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x98;
    PlatformMotion &motion = PlatformMotion::Checked(platform);
    if ((sint32)motion.mag > 0 && motion.force[0] == 0 && motion.force[1] == 0 && motion.acceleration == 0)
    {
        sint32 random = (sint32)game_random.Next();
        sint32 angle = (sint16)(random % 4096);
        uint32 cosine = FixedCosine((uint32)angle);
        uint32 mag = motion.mag;
        sint32 horizontal = (sint32)(cosine * mag) / 4096;
        uint32 sine = FixedSine((uint32)angle);
        mag = motion.mag;
        sint32 vertical = (sint32)(sine * mag) / 4096;
        uint32 doubled = mag << 1;
        sint32 velocity = (sint32)motion.velocity;
        if ((sint32)(0 - doubled) < velocity && velocity < (sint32)doubled)
        {
            motion.force[0] = (uint32)(sint32)(sint16)horizontal << 5;
            mag = motion.mag;
            motion.force[1] = (uint32)(sint32)(sint16)vertical << 5;
            uint32 impulse = (uint32)((sint32)mag / 128) + 1;
            motion.acceleration = 0 - (impulse << 12);
        }
    }
    uint32 original_x = (uint16)actor.pose.angles.euler.x;
    uint32 original_y = (uint16)actor.pose.angles.euler.y;
    uint32 original_z = (uint16)actor.pose.angles.euler.z;
    slot.UpdatePath(paths, frame);
    uint32 changed_z = (uint16)actor.pose.angles.euler.z;
    sint16 reference_angles[3] = {0, 0, (sint16)changed_z};
    actor.pose.angles.euler.x = (sint16)original_x;
    actor.pose.angles.euler.y = (sint16)original_y;
    actor.pose.angles.euler.z = (sint16)original_z;
    if ((actor.flags & 0x100000) != 0)
        actor.pose.pos.xyz.z = (sint16)((uint16)motion.original_height);
    sint32 rot_x = (sint16)motion.angles.xyz.x;
    sint32 vel_x = (sint32)motion.angular_vel[0];
    sint32 rot_y = (sint16)motion.angles.xyz.y;
    uint32 damping_x = (((0 - (uint32)rot_x) << 5) - (uint32)(vel_x >> 6)) << 1;
    sint32 vel_y = (sint32)motion.angular_vel[1];
    uint32 damping_y = (((0 - (uint32)rot_y) << 5) - (uint32)(vel_y >> 6)) << 1;
    slot.UpdatePlatformContact(game, frame);
    uint32 force_x = motion.force[0];
    uint32 speed_x = motion.angular_vel[0];
    uint32 speed_limit = motion.speed_limit;
    uint32 force_y = motion.force[1];
    motion.angular_vel[0] = speed_x + damping_x + force_x;
    uint32 speed_y = motion.angular_vel[1];
    sint32 next_x = (sint32)motion.angular_vel[0];
    motion.angular_vel[1] = speed_y + damping_y + force_y;
    uint32 bound = speed_limit << 12;
    if ((sint32)bound < next_x)
        motion.angular_vel[0] = bound;
    else
    {
        bound = (0 - speed_limit) << 12;
        if (next_x < (sint32)bound)
            motion.angular_vel[0] = bound;
    }
    speed_limit = motion.speed_limit;
    sint32 next_y = (sint32)motion.angular_vel[1];
    bound = speed_limit << 12;
    if ((sint32)bound < next_y)
        motion.angular_vel[1] = bound;
    else
    {
        bound = (0 - speed_limit) << 12;
        if (next_y < (sint32)bound)
            motion.angular_vel[1] = bound;
    }
    uint32 pos_x = motion.tilt[0];
    speed_x = motion.angular_vel[0];
    uint32 pos_y = motion.tilt[1];
    speed_y = motion.angular_vel[1];
    pos_x += speed_x;
    uint32 pos_limit = motion.tilt_limit;
    pos_y += speed_y;
    motion.tilt[0] = pos_x;
    motion.tilt[1] = pos_y;
    bound = pos_limit << 12;
    if ((sint32)bound < (sint32)pos_x)
        motion.tilt[0] = bound;
    else
    {
        bound = (0 - pos_limit) << 12;
        if ((sint32)pos_x < (sint32)bound)
            motion.tilt[0] = bound;
    }
    pos_limit = motion.tilt_limit;
    pos_y = motion.tilt[1];
    bound = pos_limit << 12;
    if ((sint32)bound < (sint32)pos_y)
        motion.tilt[1] = bound;
    else
    {
        bound = (0 - pos_limit) << 12;
        if ((sint32)pos_y < (sint32)bound)
            motion.tilt[1] = bound;
    }
    pos_x = motion.tilt[0];
    pos_y = motion.tilt[1];
    motion.angles.xyz.z = 0;
    motion.angles.xyz.x = (sint16)((uint32)((sint32)pos_x >> 12));
    motion.angles.xyz.y = (sint16)((uint32)((sint32)pos_y >> 12));
    MATRIX tilt_matrix = {};
    BuildRotationMatrix(motion.angles.xyz.x, motion.angles.xyz.y, motion.angles.xyz.z, tilt_matrix);
    MATRIX reference_matrix = {};
    BuildRotationMatrix(reference_angles[0], reference_angles[1], reference_angles[2], reference_matrix);
    MATRIX combined_matrix;
    MulMatrix0(&reference_matrix, &tilt_matrix, &combined_matrix);
    MatrixToEulerAngles(combined_matrix, actor.pose.angles.component, 0x15);
    if (slot.FindRotationTrack() == 0)
    {
        LevelPlacement &introduction = LevelPlacement::Checked(actor.placement);
        actor.pose.angles.euler.z = (sint16)(introduction.rotation[2]);
    }
    uint32 displacement = motion.displacement;
    uint32 velocity = motion.velocity;
    uint32 acceleration = motion.acceleration;
    uint32 damping = (uint32)((sint32)(0 - displacement) >> 4) - (uint32)((sint32)velocity >> 6);
    acceleration += damping;
    displacement = motion.displacement;
    velocity += acceleration;
    motion.velocity = velocity;
    displacement += velocity;
    motion.displacement = displacement;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + (uint32)((sint32)displacement >> 12));
    ObjectSlot *rider = motion.rider;
    motion.rider = 0;
    motion.force[0] = 0;
    motion.force[1] = 0;
    motion.acceleration = 0;
    motion.prev_rider = rider;
    return PackedObjectIdentity::From(rider).identity;
}

uint32 GenericObjectState::ContactPlatform(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003d270, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x60;
    ContactPacket &event_packet = slot.contact.Current();
    uint32 result = (uint32)(sint32)event_packet.other_kind;
    PlatformMotion *motion_settings = platform;
    if (result != 4)
        return result;
    ContactParticipant linked = event_packet.other;
    result = PackedObjectIdentity::From(game_progress.level_bindings.player).identity;
    if (!linked.Matches(game_progress.level_bindings.player))
        return result;
    SegmentMatrixSlot matrix = actor.matrices;
    if (matrix.Empty())
        return result;
    MATRIX inverse;
    SetMatrixScaleFlag(inverse, 0);
    InvertTransform(inverse, *game_progress.frame_buffers.MatrixSpan(matrix));
    SetRotMatrix(&inverse);
    SetTransMatrix(&inverse);
    VECTOR transformed;
    RotTrans(&event_packet.point, &transformed, 0);
    uint32 transformed_x = xport_gte_read_data(25);
    uint32 transformed_y = xport_gte_read_data(26);
    (void)xport_gte_read_data(27);
    (void)xport_gte_read_control(31);
    result = transformed_y;
    PlatformMotion &motion = PlatformMotion::Checked(motion_settings);
    motion.force[0] = (0 - result) << 6;
    result = transformed_x;
    ObjectSlot *prev_rider = motion.prev_rider;
    motion.force[1] = result << 6;
    motion.acceleration = prev_rider != 0 ? 0xfffff000 : 0xffffc000;
    motion.rider = game_progress.level_bindings.player;
    return slot.NotifyPlayerPlatformContact(game, frame);
}

uint32 ObjectSlot::UpdatePath(PathCursor *cursors, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003c8c0, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 result = actor.flags & 0x100000;
    if (result != 0)
        return result;
    ObjectPathSource source;
    uint32 path_reference = FindPaths(&source);
    if (path_reference == 0)
        return path_reference;
    if (cursors == 0)
    {
        if (!FindPlacementPathState(source))
            return 0;
        cursors = PathTracks::FromLevel(path_reference).cursors;
    }
    uint32 flags = actor.flags;
    if ((flags & 0x2000000) == 0)
        return 0x1000000;
    sint32 direction = (flags & 0x1000000) != 0 ? -1 : 1;
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->flags & 0x20000) != 0)
    {
        actor.flags = flags | 0x400;
        uint32 shifted = PathTracks::FromLevel(path_reference).BoundaryStatus(cursors) << 16;
        if (shifted != 0)
        {
            LevelPlacement *introduction = actor.placement;
            if (introduction != 0)
            {
                uint32 introduction_flags = LevelPlacement::Checked(introduction).flags;
                introduction_flags = direction > 0 ? introduction_flags | 0x800 : introduction_flags & 0xfffff7ff;
                LevelPlacement::Checked(introduction).flags = introduction_flags;
            }
        }
    }
    result = StepPath(cursors, (uint32)direction, frame);
    if ((sint32)result <= 0)
        return result;
    if ((actor.event_flags & 0x10000) != 0)
    {
        uint32 handle = actor.sounds.delayed_handle;
        audio_state.StopEffect(handle);
        actor.event_flags = actor.event_flags & 0xfffcffff;
    }
    desc = actor.resource;
    if ((level_res.Resource(desc)->flags & 0x20000) != 0)
        actor.flags = (actor.flags & 0xfdfffbff) | 0x100000;
    if ((actor.event_flags & 0x10000000) != 0)
    {
        uint32 commands = actor.custom_data;
        if (commands == 0)
            commands = actor.private_data;
        uint32 destruction_selector = 0;
        game_progress.FindPropertyValue(commands, object_command_names[0], &destruction_selector);
        actor.flags = actor.flags | 0x100010;
        return StartDestruction((uint32)(sint32)(sint16)(uint16)destruction_selector, 0, frame);
    }
    desc = actor.resource;
    uint32 res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 0x8000) != 0)
    {
        uint32 object_flags = actor.flags;
        desc = actor.resource;
        actor.flags = object_flags & 0xfdffffff;
        if ((level_res.Resource(desc)->flags & 0x40000) != 0)
        {
            ResetPath(cursors);
        }
    }
    else if ((res_flags & 0x80000) != 0)
        actor.flags = actor.flags & 0xfdffffff;
    result = PathTracks::FromLevel(path_reference).position;
    if (result == 0)
    {
        result = PathTracks::FromLevel(path_reference).rotation;
        if (result == 0)
            return result;
    }
    result = PathChannel::FromLevel(result).flags & 4;
    if (result != 0)
        return result;
    desc = actor.resource;
    result = level_res.Resource(desc)->flags & 0x40000;
    if (result != 0)
        return result;
    result = actor.flags ^ 0x1000000;
    actor.flags = result;
    return result;
}
