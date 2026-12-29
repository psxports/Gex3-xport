#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "voice_stream.h"

static bool IsBarrel(const LevelResource &resource)
{
    return memcmp(level_res.Name(resource.behavior_name), "barrel__", 8) == 0;
}

uint32 BarrelState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_11");
    uint32 frame = guest_stack - 0x30;
    if (message == 11)
        LevelPlacement::RestoreBarrelPositions();
    else if (message == 12)
        LevelPlacement::Checked(event_data.placement).SaveBarrelPosition();
    if (!event_slot)
        return 1;
    uint32 desc = event_slot->state.render.resource;
    uint32 address = level_res.Resource(desc)->custom_data;
    if (!address)
        return 1;
    const BarrelProfile &settings = BarrelProfile::FromLevel(address);
    BarrelState &state = event_slot->state.behavior.barrel;
    uint32 index = message - 1;
    if (index >= 22)
        return 0;
    switch (index)
    {
        case 0:
            state.Initialize(event_slot->state.render, settings);
            return 1;
        case 1:
            state.Update(event_slot, game, settings, frame);
            return 1;
        case 2:
            state.Collide(event_slot, game, settings, frame);
            return 1;
        case 16:
            state.StopFall(event_slot->state.render);
            return 1;
        case 3:
        case 6:
        case 19:
        case 21:
        {
            sint32 active = state.sound_active;
            if (active != 0)
                state.sound.StopPlayback((uint32)active);
            return 1;
        }
        default:
            return 0;
    }
}

void LevelPlacement::SaveBarrelPosition() const
{
    FUNCTION_MARKER(0x00000168, "G3L_11");
    this->SavePosition();
}

void BarrelState::Initialize(ObjectRenderState &actor, const BarrelProfile &settings)
{
    FUNCTION_MARKER(0x00000198, "G3L_11");
    uint32 desc = actor.resource;
    sint32 animated = (sint16)settings.countdown;
    const uint8 *name = level_res.Name(level_res.Resource(desc)->name);
    if (animated != 0)
    {
        actor.tex_time = 1;
        uint32 flags = actor.flags;
        desc = actor.resource;
        actor.flags = flags | 0x80;
        level_res.Model(level_res.ModelTable(*level_res.Resource(desc), 1)[0]).SetUnitTextureDuration();
    }
    actor.flags = actor.flags | 0x20000;
    this->blocked = 0;
    this->countdown = 0;
    this->velocity = 0;
    this->phase = 0;
    this->moving = 0;
    this->sound.Clear();
    if (memcmp(name, "sbarrel_", 8) == 0)
        this->sound.sound = 0x907;
    else if (memcmp(name, "pclmna__", 8) == 0 || memcmp(name, "pclmnt__", 8) == 0 || memcmp(name, "pclmnh__", 8) == 0)
        this->sound.sound = 0x90f;
    else if (memcmp(name, "battery_", 8) == 0)
        this->sound.sound = 0x904;
    this->sound_active = this->sound.sound != 0;
    if (this->sound_active)
    {
        this->sound.volume = 100;
        this->sound.radius = 0x157c;
    }
}

uint32 ObjectRenderState::BarrelOverlaps(const ObjectRenderState &other, const BarrelProfile &settings) const
{
    FUNCTION_MARKER(0x00000358, "G3L_11");
    sint32 z = this->pose.pos.xyz.z;
    sint32 top = (sint16)settings.top;
    sint32 other_z = other.pose.pos.xyz.z;
    if (other_z >= z + top)
        return 0;
    sint32 bottom = (sint16)settings.bottom;
    if (z + bottom >= other_z)
        return 0;
    uint32 x = (uint32)this->pose.pos.xyz.x;
    uint32 other_x = (uint32)other.pose.pos.xyz.x;
    x -= other_x;
    uint32 y = (uint32)this->pose.pos.xyz.y;
    uint32 other_y = (uint32)other.pose.pos.xyz.y;
    y -= other_y;
    sint32 radius_squared = settings.radius_squared;
    return (sint32)(x * x + y * y) < radius_squared;
}

ObjectSlot *ObjectSlot::BarrelFindLinked(const BarrelProfile &settings) const
{
    FUNCTION_MARKER(0x000003d0, "G3L_11");
    ObjectSlot *linked = 0;
    sint32 count = (sint32)this->AttachmentCount();
    if (count == 0)
        return 0;
    if ((uint32)settings.radius_squared == 0 || count <= 0)
        return 0;
    for (sint32 index = 0; index < count; ++index)
    {
        ObjectSlot *other = this->FindAttachedObject(index);
        if (other == 0 || other == this)
            continue;
        const LevelResource &desc = *level_res.Resource(other->state.render.resource);
        if (!IsBarrel(desc))
            continue;
        if (BarrelProfile::FromLevel(desc.custom_data).launch != 0 && other->state.behavior.barrel.phase == 0)
            linked = other;
    }
    return linked;
}

uint32 ObjectRenderState::BarrelMoveAllowed(const ObjectTranslation &delta) const
{
    FUNCTION_MARKER(0x00000b7c, "G3L_11");
    if (!this->custom_data)
        return 1;
    const BarrelBounds &bounds = BarrelBounds::FromLevel(this->custom_data);
    uint32 allowed = 1;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        sint32 coord = this->pose.pos.component[axis] + (sint16)delta.axis[axis];
        if (coord > bounds.maximum.component[axis] || coord < bounds.minimum.component[axis])
            allowed = 0;
    }
    return allowed;
}

void LevelPlacement::RestoreBarrelPositions()
{
    FUNCTION_MARKER(0x00001328, "G3L_11");
    LevelPlacement::RestorePositions("barrel__");
}

void BarrelState::Update(ObjectSlot *event_slot, GameProgress *game, const BarrelProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004dc, "G3L_11");
    uint32 frame = guest_stack - 0x58;
    uint32 floating = (uint16)settings.launch;
    uint32 gravity = (uint16)settings.gravity;
    sint32 sound_active_val = this->sound_active;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 custom = actor.custom_data;
    if (sound_active_val != 0)
        this->sound.UpdatePlayback(&actor, (uint32)(sint16)this->moving);
    ObjectSlot *linked = event_slot->BarrelFindLinked(settings);
    if (custom != 0)
    {
        const BarrelPlacement &overrides = BarrelPlacement::FromLevel(custom);
        gravity = (uint16)overrides.gravity;
        floating = (uint16)overrides.floating;
        if (!floating)
        {
            const BarrelBounds &bounds = BarrelBounds::FromLevel(custom);
            for (uint32 axis = 0; axis != 2; ++axis)
            {
                sint32 coord = actor.pose.pos.component[axis];
                sint32 maximum = bounds.maximum.component[axis];
                uint32 maximum_bits = (uint16)bounds.maximum.component[axis];
                if (maximum < coord)
                {
                    actor.pose.pos.component[axis] = (sint16)maximum_bits;
                    this->blocked = 1;
                }
                coord = actor.pose.pos.component[axis];
                sint32 minimum = bounds.minimum.component[axis];
                uint32 minimum_bits = (uint16)bounds.minimum.component[axis];
                if (coord < minimum)
                {
                    actor.pose.pos.component[axis] = (sint16)minimum_bits;
                    this->blocked = 1;
                }
            }
            gravity = (uint16)settings.gravity;
        }
    }
    bool apply_fall = true;
    if (floating != 0 && (sint16)this->phase == 0)
        apply_fall = false;
    if (apply_fall)
    {
        if ((actor.flags & 0x8000) == 0)
        {
            if (game_progress.pacing.render_frames >= 2)
            {
                uint32 z = (uint16)actor.pose.pos.xyz.z;
                uint32 vel_val = (uint16)this->velocity;
                actor.pose.pos.xyz.z = (sint16)(z + vel_val);
                vel_val = (uint16)this->velocity + gravity;
                this->velocity = (sint16)(vel_val);
                sint32 terminal = (sint16)settings.terminal;
                uint32 terminal_bits = (uint16)settings.terminal;
                if ((sint16)vel_val < terminal)
                    this->velocity = (sint16)(terminal_bits);
            }
        }
        if ((sint16)this->phase != 0)
        {
            if ((sint16)this->velocity < 0)
            {
                ObjectSlot &falling_slot = ObjectSlot::Checked(this->falling);
                falling_slot.state.render.flags &= 0xfffff7ff;
                sint32 phase_val = (sint16)this->phase;
                if (phase_val < recovery_scale_count)
                {
                    if (phase_val >= 0)
                    {
                        sint16 scale = (sint16)recovery_scale_curve[phase_val];
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            falling_slot.state.render.pose.scale.component[axis] = scale;
                        }
                    }
                    uint32 next = (uint16)this->phase;
                    uint32 step = (uint16)settings.phase_step;
                    this->phase = (sint16)(next + step);
                }
            }
            LevelPlacement *placement = actor.placement;
            sint32 z = actor.pose.pos.xyz.z;
            sint32 original_z = (sint16)LevelPlacement::Checked(placement).position[2];
            if (z < original_z)
            {
                ObjectSlot &falling_slot = ObjectSlot::Checked(this->falling);
                falling_slot.state.render.flags &= 0xfffffbff;
                falling_slot.ClearCategoryFlags(0xf000);
                this->reserved_08 = 0;
                actor.pose.pos.xyz.z = (sint16)((uint16)this->initial_z);
                this->phase = 0;
                falling_slot.state.render.pose.scale.xyz.x = (sint16)0x1000;
                falling_slot.state.render.pose.scale.xyz.y = (sint16)0x1000;
                falling_slot.state.render.pose.scale.xyz.z = (sint16)0x1000;
            }
        }
    }
    if ((sint16)this->countdown != 0)
    {
        this->sound.UpdatePlayback(&actor, 1);
        uint32 countdown_val = (uint16)this->countdown - 1;
        this->countdown = (uint16)(countdown_val);
        if ((uint16)countdown_val == 0)
        {
            if (game != &game_progress)
                abort();
            const ObjectPool &instances = ObjectPool::ForLevel();
            uint32 list = instances.state_address;
            ActiveObjects active_objects(instances);
            this->sound.StopPlayback(list);
            ObjectSlot::Checked(event_slot).state.render.PlaySpatialSound(0x833, 0, 0x7f, 0x157c);
            pad_vibration.StartSpatialEffect(1, 0x1000, 8, actor, 0x157c, 600, true);
            if (linked != 0)
            {
                ObjectRenderState &partner = linked->state.render;
                const LevelResource &desc = *level_res.Resource(partner.resource);
                sint16 initial_vel = BarrelProfile::FromLevel(desc.custom_data).launch;
                BarrelState &linked_state = linked->state.behavior.barrel;
                linked_state.phase = 1;
                linked_state.velocity = initial_vel;
                linked_state.falling = event_slot;
                linked_state.initial_z = partner.pose.pos.xyz.z;
            }
            while (active_objects.current)
            {
                ObjectSlot &other = *active_objects.current;
                if (&other != event_slot && actor.BarrelOverlaps(other.state.render, settings) != 0)
                {
                    const LevelResource &desc = *level_res.Resource(other.state.render.resource);
                    bool is_barrel = IsBarrel(desc);
                    if (is_barrel)
                    {
                        if ((desc.event_flags & 0x4000000) != 0)
                        {
                            if ((sint16)settings.countdown != 0)
                            {
                                const BarrelProfile &other_settings = BarrelProfile::FromLevel(desc.custom_data);
                                BarrelState &other_state = other.state.behavior.barrel;
                                other_state.countdown = other_settings.countdown;
                                other_state.interval = other_settings.interval;
                                other_state.interval_limit = other_settings.interval;
                            }
                            else
                                other.StartDestruction(0, 0, frame);
                        }
                    }
                    else
                    {
                        if ((desc.event_flags & 0x4000000) != 0)
                            other.StartDestruction(0, 0, frame);
                    }
                }
                active_objects.Advance();
            }
            if (linked != 0)
            {
                uint32 resource = level_res.FindByName((const uint8 *)"sexp____");
                actor.flags = actor.flags | 0xc00;
                ObjectSlot::Checked(event_slot).SetCategoryFlags(0xf000);
                if (resource != 0)
                {
                    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + 500);
                    uint32 model = level_res.Resource(resource)->ModelEntry(0);
                    const TextureTrack &track = level_res.Model(model).FirstTextureTrack();
                    uint32 rows = track.frames;
                    uint32 columns = track.duration;
                    uint32 amount = (uint32)(sint32)(sint16)(rows * columns);
                    game_progress.effect_pool.SpawnPair(actor.pose.pos.component, model, amount);
                    uint32 z = (uint16)actor.pose.pos.xyz.z;
                    actor.pose.pos.xyz.z = (sint16)(z - 500);
                    FaceSpawnArguments arguments = {0, EffectState::UpdateTransformedEffect, 8};
                    actor.SpawnModelFragments(0, 0, 0, arguments);
                }
            }
            else
                ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
            const ObjectRenderState &player = ObjectSlot::Checked(game_progress.level_bindings.player).state.render;
            if (actor.BarrelOverlaps(player, settings) != 0)
                player_lifecycle.ReceiveHit(event_slot, game, frame);
        }
        else
        {
            uint32 interval_val = (uint16)this->interval - 1;
            this->interval = (uint16)(interval_val);
            if ((uint16)interval_val == 0)
            {
                sint32 limit = (sint16)this->interval_limit;
                uint32 limit_bits = (uint16)this->interval_limit;
                if (limit >= 2)
                    this->interval_limit = (uint16)(limit_bits - 1);
                this->interval = this->interval_limit;
                actor.tex_time = (sint16)((uint16)actor.tex_time + 1);
            }
        }
    }
    if ((sint16)settings.persistent != 0)
    {
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            LevelPlacement *placement = actor.placement;
            uint32 coord = (uint16)actor.pose.pos.component[axis];
            LevelPlacement::Checked(placement).position[axis] = (uint16)coord;
        }
    }
    if (linked != 0)
    {
        linked->state.render.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x);
        linked->state.render.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y);
    }
    if ((sint16)settings.countdown == 0)
        actor.tex_time = (sint16)((uint16)actor.tex_time + 1);
    this->moving = 0;
}

void BarrelState::Collide(ObjectSlot *event_slot, GameProgress *game, const BarrelProfile &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000c10, "G3L_11");
    uint32 frame = guest_stack - 0x60;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    LevelPlacement *placement = actor.placement;
    ObjectSlot::Checked(player);
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    if (placement != 0 && (placement->flags & 0x100) != 0)
        return;
    ObjectSlot *linked = event_slot->BarrelFindLinked(settings);
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *actual_player = game_progress.level_bindings.player;
    if (other.Matches(actual_player))
    {
        uint32 desc = actor.resource;
        if ((level_res.Resource(desc)->flags & 0x20000000) != 0 && (ObjectSlot::Checked(player).state.behavior.player.ability_flags & 2) == 0)
            return;
        sint32 kind = (sint32)event_packet.other_kind;
        if (kind != 1)
            return;
        uint32 contact_data = event_packet.other_prim;
        if (level_res.ContactSphere(contact_data).id == 0)
        {
            uint32 object_y = (uint32)actor.pose.pos.xyz.y;
            uint32 player_y = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
            uint32 object_x = (uint32)actor.pose.pos.xyz.x;
            uint32 player_x = (uint32)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
            uint32 angle = AngleFromXY(object_y - player_y, object_x - player_x);
            uint32 heading = (uint16)motion_state.heading.requested;
            uint32 difference = (angle + 0x400 - heading) & 0xfff;
            if (difference >= 0x800)
                difference |= 0xf000;
            bool facing = true;
            if ((sint32)event_packet.other_kind == 1)
            {
                sint32 signed_angle = (sint16)difference;
                if (signed_angle < 0)
                    signed_angle = -signed_angle;
                facing = signed_angle <= 0x300;
            }
            if (facing)
            {
                sint32 capability = motion_state.speed_idx;
                sint32 resistance = (sint16)settings.resistance;
                if (capability >= resistance && resistance != 0)
                {
                    sint32 x = (sint32)event_packet.delta.vx;
                    sint32 z = (sint32)event_packet.delta.vz;
                    if (x < 0)
                        x = -x;
                    sint32 y = (sint32)event_packet.delta.vy;
                    if (z < 0)
                        z = -z;
                    if (y < 0)
                        y = -y;
                    if (x > y)
                    {
                        sint32 temporary = x;
                        x = y;
                        y = temporary;
                    }
                    if (y > z)
                    {
                        sint32 temporary = y;
                        y = z;
                        z = temporary;
                    }
                    if (x > y)
                    {
                        sint32 temporary = x;
                        x = y;
                        y = temporary;
                    }
                    uint32 speed = (uint32)((z * 30 + y * 12 + x * 9) >> 5);
                    ObjectTranslation push;
                    uint32 cosine = FixedCosine((uint32)motion_state.heading.requested - 0x400);
                    push.axis[0] = (uint16)((sint32)(cosine * speed) >> 12);
                    uint32 sine = FixedSine((uint32)motion_state.heading.requested - 0x400);
                    push.axis[2] = 0;
                    push.axis[1] = (uint16)((sint32)(sine * speed) >> 12);
                    if (actor.BarrelMoveAllowed(push) != 0)
                    {
                        uint32 coord = (uint16)actor.pose.pos.xyz.x;
                        uint32 offset = push.axis[0];
                        actor.pose.pos.xyz.x = (sint16)(coord + offset);
                        coord = (uint16)actor.pose.pos.xyz.y;
                        offset = push.axis[1];
                        actor.pose.pos.xyz.y = (sint16)(coord + offset);
                        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(push);
                        if (linked != 0)
                        {
                            coord = (uint16)linked->state.render.pose.pos.xyz.x;
                            offset = push.axis[0];
                            linked->state.render.pose.pos.xyz.x = (sint16)(coord + offset);
                            coord = (uint16)linked->state.render.pose.pos.xyz.y;
                            offset = push.axis[1];
                            linked->state.render.pose.pos.xyz.y = (sint16)(coord + offset);
                            linked->state.render.TranslateSegmentMatrices(push);
                        }
                    }
                    else
                        this->blocked = 1;
                    ObjectEventHandler target = ObjectSlot::Checked(player).state.render.event_handler;
                    if (!target.Empty())
                    {
                        uint32 payload = (uint32)(sint16)settings.resistance;
                        target.Invoke(player, game, 0x3ed, payload, frame);
                        target = ObjectSlot::Checked(player).state.render.event_handler;
                        if (!target.Empty())
                            target.Invoke(player, game, 0x3ef, 0, frame);
                    }
                    if ((sint16)this->blocked != 0)
                    {
                        this->blocked = 0;
                        event_packet.delta.vx = (sint16)push.axis[0];
                        event_packet.delta.vy = (sint16)push.axis[1];
                    }
                    else
                    {
                        event_packet.delta.vx = 0;
                        event_packet.delta.vy = 0;
                        event_packet.delta.vz = 0;
                        this->moving = 1;
                    }
                }
            }
            kind = (sint32)event_packet.other_kind;
        }
        if (kind != 1)
            return;
        contact_data = event_packet.other_prim;
        if (level_res.ContactSphere(contact_data).id != 9)
            return;
        if ((sint16)settings.countdown == 0)
            return;
        if ((sint16)this->countdown != 0)
            return;
        ContactParticipant origin = event_packet.recipient;
        desc = origin.RequireSlot().state.render.resource;
        const uint8 *name = level_res.Name(level_res.Resource(desc)->name);
        if (memcmp(name, "sblast__", 8) == 0)
            return;
        if (player_lifecycle.IsAttackSphereContact(event_packet) == 0)
            return;
        this->countdown = settings.countdown;
        this->interval = settings.interval;
        uint32 interval_val = (uint16)settings.interval;
        this->sound.sound = 0x829;
        this->sound.volume = 0x7f;
        this->sound.handle = 0;
        this->sound.pitch = 0;
        this->sound.radius = 0x157c;
        this->sound.flags = 1;
        this->interval_limit = (uint16)(interval_val);
        return;
    }
    uint32 old_z = (uint32)(uint16)event_packet.delta.vz;
    ContactClasses classes;
    event_packet.Classify(classes);
    uint32 recipient_class = classes.recipient;
    if (recipient_class - 6 < 4)
    {
        uint32 other_class = classes.other;
        if (other_class == 9 || other_class - 3 < 3)
        {
            other = event_packet.other;
            const DamagePacket damage_packet = {
                1, {0, 0, 0},
                 0, 0
            };
            ObjectSlot &other_recipient = other.RequireSlot();
            ObjectEventHandler target = other_recipient.state.render.event_handler;
            if (!target.Empty())
                target.Invoke(&other_recipient, game, 8, StateEventPayload(damage_packet, event_packet), frame);
        }
    }
    other = event_packet.other;
    if (!other.Empty())
    {
        const LevelResource &desc = *level_res.Resource(other.RequireSlot().state.render.resource);
        if (IsBarrel(desc))
        {
            uint32 combination = event_packet.Kinds();
            if (combination == 0x20001)
            {
                event_packet.delta.vx = 0;
                event_packet.delta.vy = 0;
                combination = event_packet.Kinds();
            }
            if (combination == 0x10002)
                event_packet.delta.vz = 0;
            combination = event_packet.Kinds();
            if (combination == 0x10001)
            {
                sint32 vertical = (sint32)event_packet.delta.vz;
                if (vertical < 0)
                    vertical = -vertical;
                if (vertical >= 9)
                {
                    event_packet.delta.vx = 0;
                    event_packet.delta.vy = 0;
                    event_packet.delta.vz = 0;
                }
            }
        }
    }
    uint32 kind = (uint32)(uint16)event_packet.other_kind;
    if (kind - 2 < 2)
        this->velocity = 0;
    sint32 x = (sint32)event_packet.delta.vx;
    if (x < 0)
        x = -x;
    bool moving_val = x >= 9;
    if (!moving_val)
    {
        sint32 y = (sint32)event_packet.delta.vy;
        if (y < 0)
            y = -y;
        moving_val = y >= 9;
    }
    if (moving_val)
        this->blocked = 1;
    const ObjectTranslation separation = ObjectTranslation::FromVector(event_packet.delta);
    actor.pose.Translate(separation);
    ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(separation);
    if (linked != 0)
    {
        ObjectTranslation horizontal = {
            {(uint16)event_packet.delta.vx, (uint16)event_packet.delta.vy, 0}
        };
        uint32 coord = (uint16)linked->state.render.pose.pos.xyz.x;
        uint32 offset = (uint32)(uint16)event_packet.delta.vx;
        linked->state.render.pose.pos.xyz.x = (sint16)(coord + offset);
        coord = (uint16)linked->state.render.pose.pos.xyz.y;
        offset = (uint32)(uint16)event_packet.delta.vy;
        linked->state.render.pose.pos.xyz.y = (sint16)(coord + offset);
        coord = (uint16)actor.pose.pos.xyz.z;
        offset = (uint16)settings.linked_height;
        linked->state.render.pose.pos.xyz.z = (sint16)(coord + offset);
        linked->state.render.TranslateSegmentMatrices(horizontal);
    }
    event_packet.delta.vz = (sint16)old_z;
}

void BarrelState::StopFall(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000012f8, "G3L_11");
    LevelPlacement *placement = actor.placement;
    if (placement != 0 && (placement->flags & 0x100) != 0)
        return;
    this->velocity = 0;
}
