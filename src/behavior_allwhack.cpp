#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "voice_stream.h"
#include "psx.h"

uint32 AllwhackState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_55");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 8)
        return 0;
    switch (index)
    {
        case 4:
            LevelPlacement::Checked(event_data.placement).CommitAllwhack();
            return 1;
        case 0:
            ObjectSlot::Checked(event_slot).AllwhackInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).AllwhackUpdate(frame);
            return 1;
        case 7:
            ObjectSlot::Checked(event_slot).AllwhackHit(event_data.damage != 0, frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).AllwhackCollide(frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::AllwhackSetState(uint32 mode, uint32 at_end)
{
    FUNCTION_MARKER(0x000000a4, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    ObjectRenderState &actor = this->state.render;
    behavior.mode = (sint32)mode < 2 ? mode : 0;
    uint32 actual_mode = behavior.mode;
    uint32 anim_id = 0xffffffff;
    if (actual_mode == 0)
    {
        anim_id = (uint16)actor_state.idle_anim;
        actor.pose.animation = (uint16)anim_id;
    }
    else if (actual_mode == 1)
    {
        anim_id = (uint16)actor_state.hit_anim;
        actor.pose.animation = (uint16)anim_id;
        sint32 kind = actor_state.kind;
        if (kind == 0 || kind == 4)
        {
            behavior.masks.faces = 0;
            behavior.masks.boxes = 0xffffffff;
        }
        else if (kind == 6)
            behavior.masks.faces = 0;
    }
    uint32 enabled = (~(uint32)(sint32)(sint16)anim_id) >> 31;
    actor_state.animated = enabled;
    uint32 desc = actor.resource;
    if (level_res.Resource(desc)->anim_count > 0)
    {
        uint32 frame = 0;
        if (enabled != 0 && at_end != 0)
        {
            uint32 index = actor.pose.animation;
            const AnimationClip &clip = level_res.Resource(desc)->AnimationAt(index);
            frame = (uint32)(uint16)clip.frame_count - 1;
        }
        actor.pose.frame = (sint16)frame;
    }
}

void ObjectSlot::AllwhackInitialize()
{
    FUNCTION_MARKER(0x0000019c, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    ObjectRenderState &actor = this->state.render;
    AllwhackSettings *settings = AllwhackSettings::FromLevel(actor.custom_data);
    if (settings == 0)
        settings = AllwhackSettings::FromLevel(level_res.Resource(actor.resource)->custom_data);
    LevelPlacement *placement = actor.placement;
    if (placement != 0)
    {
        uint32 flags = LevelPlacement::Checked(placement).flags;
        if ((flags & 0x800) != 0)
        {
            LevelPlacement::Checked(placement).flags = flags & 0xfffff7ff;
            if (settings != 0)
                settings->remaining = (sint16)(1);
        }
    }
    actor_state.kind = (sint16)(settings != 0 ? (uint16)settings->kind : 0);
    actor_state.remaining = (sint16)(settings != 0 ? (uint16)settings->remaining : 1);
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 minimum = settings != 0 ? (uint16)settings->bounds.lower.component[axis] : (uint16)actor.pose.pos.component[axis] - 1500;
        actor_state.bounds.lower.component[axis] = (sint16)minimum;
        uint32 maximum = settings != 0 ? (uint16)settings->bounds.upper.component[axis] : (uint16)actor.pose.pos.component[axis] + 1500;
        actor_state.bounds.upper.component[axis] = (sint16)maximum;
    }
    sint32 kind = actor_state.kind;
    actor_state.idle_anim = (sint16)(0xffff);
    actor_state.hit_anim = (sint16)(0);
    actor_state.children[0] = 0;
    actor_state.children[1] = 0;
    actor_state.children[2] = 0;
    if (kind == 0 || kind == 2 || kind == 4)
    {
        uint32 count = collectibles.Remaining(*this) + 1;
        sint32 adjusted = (sint32)(count + (count >> 31));
        actor_state.remaining = (sint16)((uint32)(adjusted >> 1));
    }
    else if (kind == 3 || kind == 5)
        actor_state.remaining = (sint16)(collectibles.Remaining(*this));
    else if (kind == 7)
        actor_state.remaining = (sint16)((uint16)game_progress.level_category_counts[1]);
    if (settings != 0)
        settings->remaining = (sint16)((uint16)actor_state.remaining);
    uint32 unsigned_kind = (uint32)actor_state.kind;
    if (unsigned_kind < 9)
    {
        switch (unsigned_kind)
        {
            case 0:
            case 4:
            case 6:
            {
                behavior.masks.faces = 0xffffffff;
                uint32 flags = actor.event_flags;
                behavior.masks.boxes = 0;
                actor.event_flags = flags | 0x20000000;
                break;
            }
            case 1:
            {
                uint32 flags = actor.flags;
                actor.pose.scale.xyz.x = (sint16)0x1900;
                actor.pose.scale.xyz.z = (sint16)0x1900;
                actor.flags = flags | 0x400;
                break;
            }
            case 7:
            {
                actor_state.hit_anim = (sint16)(0xffff);
                uint32 desc = actor.resource;
                level_res.Resource(desc)->event_flags |= 0x8000;
                break;
            }
            case 8:
                actor_state.idle_anim = (sint16)(0);
                actor_state.hit_anim = (sint16)(1);
                break;
            default:
                break;
        }
    }
    uint32 mode = 0;
    if (actor_state.remaining <= 0 && actor_state.kind != 7)
        mode = 1;
    this->AllwhackSetState(mode, mode);
}

void LevelPlacement::CommitAllwhack()
{
    FUNCTION_MARKER(0x00001040, "G3L_55");
    uint32 cur_flags = this->flags;
    if ((cur_flags & 0x400) != 0)
        this->flags = (cur_flags & 0xfffffbff) | 0x800;
}

void ObjectSlot::AllwhackUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000494, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    uint32 frame = guest_stack - 0x58;
    uint32 enabled = actor_state.animated;
    ObjectRenderState &actor = this->state.render;
    AllwhackSettings *settings = AllwhackSettings::FromLevel(actor.custom_data);
    bool read_mode = true;
    bool skip_anim_effects = false;
    uint32 mode = 0;
    if (enabled != 0)
    {
        uint32 desc = actor.resource;
        uint32 anim_id = actor.pose.animation;
        uint32 frame_bits = (uint16)actor.pose.frame;
        sint32 old_frame = actor.pose.frame;
        sint32 length = level_res.Resource(desc)->AnimationAt(anim_id).frame_count;
        if (old_frame + 1 < length)
        {
            desc = actor.resource;
            actor.pose.frame = (sint16)(frame_bits + 1);
            if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
                this->state.render.PlayAnimationSounds();
        }
        else
        {
            mode = behavior.mode;
            if (mode == 0)
            {
                if (actor_state.idle_anim < 0)
                    read_mode = false;
                else
                    actor.pose.frame = 0;
            }
            else if (mode == 1)
            {
                uint32 kind_bits = (uint16)actor_state.kind;
                sint32 kind = (sint16)kind_bits;
                if (kind_bits - 2 < 2 || kind == 5 || kind == 8)
                {
                    this->AllwhackSetState(0, 0);
                    return;
                }
            }
            else
                skip_anim_effects = true;
        }
    }
    if (!skip_anim_effects)
    {
        if (read_mode)
            mode = behavior.mode;
        if (mode == 1)
        {
            sint32 kind = actor_state.kind;
            if (kind == 3)
            {
                if (actor.pose.frame == 15)
                    this->AllwhackBurst3(frame);
                kind = actor_state.kind;
            }
            if (kind == 5 && actor.pose.frame == 8)
                this->AllwhackBurst5(frame);
        }
    }
    sint32 kind = actor_state.kind;
    if (kind == 1 && behavior.mode == 0)
    {
        actor.pose.scale.xyz.x = (sint16)0x1000;
        actor.pose.scale.xyz.z = (sint16)0x1000;
        uint32 distance = this->AllwhackDistanceXY(player_lifecycle.default_slot.state.render.pose.pos.component);
        if ((sint32)distance < 16000000)
        {
            uint32 resource = level_res.FindByName((const uint8 *)"mummy___");
            ObjectSlot *child = ObjectPool::SpawnResourceObject(this, resource, frame);
            this->AllwhackSetState(1, 0);
            settings->remaining = (sint16)(0);
            actor_state.remaining = (sint16)(0);
            if (child != 0)
            {
                ObjectRenderState &mummy = child->state.render;
                SVECTOR input_vector = {0, -600, 560, 0};
                SVECTOR transformed;
                MATRIX local_matrix;
                SetMatrixScaleFlag(local_matrix, 0);
                BuildRotationMatrix(actor.pose.angles.euler.x, actor.pose.angles.euler.y, actor.pose.angles.euler.z, local_matrix);
                ApplyMatrixSV(&local_matrix, &input_vector, &transformed);
                const ObjectTranslation offset_delta = ObjectTranslation::FromVector(transformed);
                for (uint32 axis = 0; axis != 3; ++axis)
                {
                    uint32 coord = (uint16)mummy.pose.pos.component[axis];
                    uint32 offset = offset_delta.axis[axis];
                    mummy.pose.pos.component[axis] = (sint16)(coord + offset);
                }
                memcpy(mummy.initial_pos.component, mummy.pose.pos.component, sizeof(mummy.initial_pos.component));
                mummy.pose.angles.euler.x = 0;
                mummy.pose.angles.euler.y = 0;
                sint32 heading = actor.pose.angles.euler.z;
                mummy.pose.angles.euler.z = (sint16)(heading % 4096);
                child->state.behavior.masked.guy.bounds = actor_state.bounds;
                LevelPlacement &placement = LevelPlacement::Checked(actor.placement);
                placement.flags |= 0x400;
            }
        }
        actor.pose.scale.xyz.x = (sint16)0x1900;
        actor.pose.scale.xyz.z = (sint16)0x1900;
        kind = actor_state.kind;
    }
    if (kind == 7)
        this->AllwhackChildren(frame);
}

void ObjectSlot::AllwhackHit(bool has_damage, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007c0, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    uint32 frame = guest_stack - 0x20;
    sint32 kind = actor_state.kind;
    AllwhackSettings *settings = AllwhackSettings::FromLevel(this->state.render.custom_data);
    if (kind == 7)
        return;
    if (kind == 6 && has_damage)
    {
        if (behavior.mode == 1)
            this->StartDestruction(0, 0, frame);
        return;
    }
    if (behavior.mode != 0)
        return;
    sint32 remaining = actor_state.remaining;
    uint32 remaining_bits = (uint16)actor_state.remaining;
    if (remaining > 0)
    {
        actor_state.remaining = (sint16)(remaining_bits - 1);
        if (settings != 0)
            settings->remaining = (sint16)((uint16)settings->remaining - 1);
    }
    else if (actor_state.kind != 8)
        return;
    this->AllwhackSetState(1, 0);
    kind = actor_state.kind;
    if (kind == 2)
        this->AllwhackBurst2(frame);
    else if (kind == 0)
        this->AllwhackBurst0(frame);
    else if (kind == 4)
        this->AllwhackBurst4(frame);
    else if (kind == 8)
        this->AllwhackBurst8(frame);
}

void ObjectSlot::AllwhackBurst8(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000910, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 x = (sint32)(x_trig * (uint32)(72)) / 4096;
    uint32 y_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 y = (sint32)(y_trig * (uint32)(72)) / 4096;
    uint32 px = (uint16)actor.pose.pos.xyz.x;
    uint32 pz = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    uint32 py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz + 525);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
    collectibles.Spawn(*this, 0, 0, 0, 0xfffffff8, frame);
    actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x - (uint32)x * 2);
    actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y - (uint32)y * 2);
    collectibles.Spawn(*this, 0, 0, 0, 0xfffffff8, frame);
    px = (uint16)actor.pose.pos.xyz.x;
    pz = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz - 525);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
}

void ObjectSlot::AllwhackBurst0(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000a4c, "G3L_55");
    uint32 frame = guest_stack - 0x30;
    ObjectRenderState &actor = this->state.render;
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + 125);
    collectibles.Spawn(*this, 0, 0, 0, 0, frame);
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z - 250);
    collectibles.Spawn(*this, 0, 0, 0, 0, frame);
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + 125);
}

void ObjectSlot::AllwhackBurst4(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ae8, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    uint32 x_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 x = (sint32)(x_trig * (uint32)(-240)) / 4096;
    uint32 y_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 y = (sint32)(y_trig * (uint32)(240)) / 4096;
    actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x + (uint32)x);
    actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y + (uint32)y);
    collectibles.Spawn(*this, 0, 0, 0, 0, frame);
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z - 250);
    collectibles.Spawn(*this, 0, 0, 0, 0, frame);
    uint32 pz = (uint16)actor.pose.pos.xyz.z;
    uint32 py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz + 250);
    uint32 px = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.y = (sint16)(py - (uint32)y);
    actor.pose.pos.xyz.x = (sint16)(px - (uint32)x);
}

void ObjectSlot::AllwhackBurst2(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000bfc, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x48;
    uint32 x_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 x = (sint32)(x_trig * (uint32)(272)) / 4096;
    uint32 y_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 y = (sint32)(y_trig * (uint32)(272)) / 4096;
    uint32 vel_x = (uint32)(sint32)(sint16)(y / 14);
    uint32 vel_y = (uint32)(sint32)(sint16)(-x / 14);
    uint32 px = (uint16)actor.pose.pos.xyz.x;
    uint32 pz = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    uint32 py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz + 136);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
    collectibles.Spawn(*this, vel_x, vel_y, 42, 0xfffffffb, frame);
    actor.pose.pos.xyz.x = (sint16)((uint16)actor.pose.pos.xyz.x - (uint32)x * 2);
    actor.pose.pos.xyz.y = (sint16)((uint16)actor.pose.pos.xyz.y - (uint32)y * 2);
    collectibles.Spawn(*this, vel_x, vel_y, 42, 0xfffffffb, frame);
    px = (uint16)actor.pose.pos.xyz.x;
    pz = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz - 136);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
}

void ObjectSlot::AllwhackBurst5(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000da0, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 x = (sint32)(x_trig * (uint32)(100)) / 4096;
    uint32 y_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 y = (sint32)(y_trig * (uint32)(-100)) / 4096;
    uint32 vel_x_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 vel_x = (sint32)(vel_x_trig * (uint32)(20)) / 4096;
    uint32 vel_y_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 vel_y = (sint32)(vel_y_trig * (uint32)(-20)) / 4096;
    uint32 px = (uint16)actor.pose.pos.xyz.x;
    uint32 pz = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    uint32 py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz + 250);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
    collectibles.Spawn(*this, (uint32)vel_x, (uint32)vel_y, 42, 0xfffffffb, frame);
    pz = (uint16)actor.pose.pos.xyz.z;
    py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.z = (sint16)(pz - 250);
    px = (uint16)actor.pose.pos.xyz.x;
    actor.pose.pos.xyz.y = (sint16)(py - (uint32)y);
    actor.pose.pos.xyz.x = (sint16)(px - (uint32)x);
}

void ObjectSlot::AllwhackBurst3(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000ee0, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 x_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 x = (sint32)(x_trig * (uint32)(100)) / 4096;
    uint32 y_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 y = (sint32)(y_trig * (uint32)(-100)) / 4096;
    uint32 vel_x_trig = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 vel_x = (sint32)(vel_x_trig * (uint32)(60)) / 4096;
    uint32 vel_y_trig = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 vel_y = (sint32)(vel_y_trig * (uint32)(-60)) / 4096;
    uint32 px = (uint16)actor.pose.pos.xyz.x;
    uint32 py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.x = (sint16)(px + (uint32)x);
    actor.pose.pos.xyz.y = (sint16)(py + (uint32)y);
    collectibles.Spawn(*this, (uint32)vel_x, (uint32)vel_y, 48, 0xfffffffb, frame);
    px = (uint16)actor.pose.pos.xyz.x;
    py = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.x = (sint16)(px - (uint32)x);
    actor.pose.pos.xyz.y = (sint16)(py - (uint32)y);
}

uint32 ObjectSlot::AllwhackDistanceXY(const sint16 (&position)[3])
{
    FUNCTION_MARKER(0x00001008, "G3L_55");
    uint32 coord = (uint32)position[0];
    ObjectRenderState &actor = this->state.render;
    uint32 origin = (uint32)actor.pose.pos.xyz.x;
    uint32 x = coord - origin;
    coord = (uint32)position[1];
    origin = (uint32)actor.pose.pos.xyz.y;
    uint32 y = coord - origin;
    return x * x + y * y;
}

void ObjectSlot::AllwhackChildren(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001068, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    uint32 frame = guest_stack - 0x30;
    uint32 desc = this->state.render.resource;
    const AllwhackSettings *settings = AllwhackSettings::FromLevel(level_res.Resource(desc)->custom_data);
    uint32 remaining = (uint16)settings->remaining;
    actor_state.remaining = (sint16)(remaining);
    if ((sint16)remaining > 0 && actor_state.children[0] == 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"rahstaf_");
        this->AllwhackSpawnChild(resource, actor_state.children[0], 0xfffffc7c, 0xffffff38, 200, 0xea6, frame);
    }
    if (actor_state.remaining >= 2 && actor_state.children[1] == 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"rahstaf_");
        this->AllwhackSpawnChild(resource, actor_state.children[1], 900, 0xffffff38, 200, 0x15a, frame);
    }
    if (actor_state.remaining >= 3 && actor_state.children[2] == 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)"rahstaf_");
        this->AllwhackSpawnChild(resource, actor_state.children[2], 0, 0xffffff38, 280, 0, frame);
    }
}

void ObjectSlot::AllwhackSpawnChild(uint32 resource, ObjectSlot *&output, uint32 lateral, uint32 forward, uint32 height, uint32 yaw_offset, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000011a8, "G3L_55");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x30;
    if (resource == 0)
        return;
    ObjectSlot *child = ObjectPool::SpawnResourceObject(this, resource, frame);
    output = child;
    if (child == 0)
        return;
    uint32 cosine = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 lateral_x = (sint32)(lateral * cosine) / 4096;
    uint32 sine = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 lateral_y = (sint32)(lateral * sine) / 4096;
    sine = FixedSine((uint32)actor.pose.angles.euler.z);
    sint32 forward_x = (sint32)(forward * sine) / 4096;
    uint32 x = (uint32)lateral_x - (uint32)forward_x;
    cosine = FixedCosine((uint32)actor.pose.angles.euler.z);
    sint32 forward_y = (sint32)(forward * cosine) / 4096;
    uint32 y = (uint32)lateral_y + (uint32)forward_y;
    ObjectPose &spawned = child->state.render.pose;
    spawned.scale.xyz.x = (sint16)(0x1000);
    spawned.scale.xyz.y = (sint16)(0x1000);
    spawned.scale.xyz.z = (sint16)(0x1000);
    sint32 heading = spawned.angles.euler.z;
    heading += (sint16)yaw_offset;
    spawned.pos.xyz.x = (sint16)((uint16)spawned.pos.xyz.x + x);
    uint32 py = (uint16)spawned.pos.xyz.y;
    uint32 pz = (uint16)spawned.pos.xyz.z;
    spawned.pos.xyz.y = (sint16)(py + y);
    spawned.pos.xyz.z = (sint16)(pz + height);
    spawned.angles.euler.z = (sint16)((uint32)(heading % 4096));
}

void ObjectSlot::AllwhackCollide(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001314, "G3L_55");
    MaskedBehavior &behavior = this->state.behavior.masked;
    AllwhackState &actor_state = behavior.allwhack;
    uint32 frame = guest_stack - 0x18;
    if (actor_state.kind != 7)
        return;
    if (behavior.mode != 0)
        return;
    if (actor_state.remaining < 3)
        return;
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->event_flags & 0x8000) == 0)
        return;
    this->AllwhackSetState(1, 0);
    this->RunEventScript(0x8000, frame);
    desc = actor.resource;
    level_res.Resource(desc)->event_flags &= 0xffff7fff;
}
