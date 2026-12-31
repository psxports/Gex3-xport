#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"

void EffectPool::DetachArchive(const LoadedArchiveFile &file)
{
    uintptr start = (uintptr)file.data;
    for (uint32 i = 0; i < effect_capacity; ++i)
    {
        EffectState &effect = effects[i];
        if ((uintptr)effect.path.tracks - start < file.bytes)
            effect.path.tracks = 0;
        if ((uintptr)effect.base_tex - start < file.bytes)
            effect.base_tex = 0;
        if ((uintptr)effect.anim_track - start < file.bytes)
            effect.anim_track = 0;
    }
}

uint32 EffectListNode::PushFront(EffectListNode &node)
{
    uint32 result = NextAddress();
    node.previous = this;
    node.next = next;
    if (next != 0)
        next->previous = &node;
    next = &node;
    return result;
}

void EffectListNode::Unlink()
{
    if (previous != 0)
        previous->next = next;
    if (next != 0)
        next->previous = previous;
    next = 0;
    previous = 0;
}

EffectListNode *EffectListNode::PopFront()
{
    FUNCTION_MARKER(0x80045c0c, "SLUS_008.06");
    EffectListNode *node = next;
    if (node == 0)
        return 0;
    node->Unlink();
    return node;
}

uint32 EffectPool::Reset(uint32 storage)
{
    FUNCTION_MARKER(0x800414b0, "SLUS_008.06");
    EffectListNode empty = {0};
    active_transforms = empty;
    free_transforms = empty;
    active_effects = empty;
    free_effects = empty;
    for (uint32 i = 0; i < transform_capacity; ++i)
    {
        EffectListNode &node = effect_transforms[i].links;
        node.transform = &effect_transforms[i];
        node.address = storage + i * 0x2c;
        free_transforms.PushFront(node);
    }
    for (uint32 i = 0; i < effect_capacity; ++i)
    {
        hd_effect_reset(i);
        EffectListNode &node = effects[i].links;
        node.effect = &effects[i];
        node.address = storage + 0x2c10 + i * 0x78;
        free_effects.PushFront(node);
    }
    return 0;
}

uint32 EffectPool::ReleaseEffect(EffectState &effect)
{
    FUNCTION_MARKER(0x80041578, "SLUS_008.06");
    effect.flags |= 0x10;
    effect.links.Unlink();
    return free_effects.PushFront(effect.links);
}

EffectTransform *EffectPool::AllocateTransform()
{
    FUNCTION_MARKER(0x800415cc, "SLUS_008.06");
    EffectListNode *node = free_transforms.PopFront();
    if (node != 0)
    {
        EffectTransform &transform = *node->transform;
        transform.flags = 1;
        active_transforms.PushFront(transform.links);
        return &transform;
    }
    return 0;
}

EffectState *EffectPool::AllocateEffect()
{
    FUNCTION_MARKER(0x8004161c, "SLUS_008.06");
    EffectListNode *node = free_effects.PopFront();
    if (node != 0)
    {
        EffectState empty = {0};
        empty.links = *node;
        *node->effect = empty;
        hd_effect_reset((uint32)(node->effect - effects));
        return node->effect;
    }
    return 0;
}

void EffectPool::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800429b4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    EffectListNode *node = active_transforms.next;
    while (node != 0)
    {
        EffectTransform &transform = *node->transform;
        uint32 flags = transform.flags;
        transform.flags = (flags & 4) != 0 ? flags | 1 : flags & 0xfffffffe;
        transform.flags &= 0xfffffffd;
        node = node->next;
    }
    node = active_effects.next;
    while (node != 0)
    {
        EffectState &effect = *node->effect;
        EffectTransform &transform = *effect.transform;
        EffectListNode *next = node->next;
        transform.flags |= 1;
        EffectUpdateHandler update = effect.update;
        if (update != 0)
            update(effect, frame);
        node = next;
    }
    node = active_transforms.next;
    while (node != 0)
    {
        EffectListNode *next = node->next;
        if ((node->transform->flags & 1) == 0)
        {
            node->Unlink();
            free_transforms.PushFront(*node);
        }
        node = next;
    }
}

const ModelTextureFrame &EffectState::Texture() const
{
    if (!base_tex)
        abort();
    return *base_tex;
}

void EffectState::StartTextureAnimation(uint32 model)
{
    flags |= 4;
    animated_tex = Texture();
    anim_tick = 0;
    anim_track = &level_res.Model(model).FirstTextureTrack();
}

uint32 EffectState::AdvanceTexture()
{
    FUNCTION_MARKER(0x80041880, "SLUS_008.06");
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode == 6)
        return 6;
    const TextureTrack *animation = this->anim_track;
    if (animation == 0)
        return 6;
    uint32 tick = (uint32)(sint16)this->anim_tick;
    uint32 duration = animation->duration;
    uint32 quotient = duration == 0 ? uint32(0xffffffff) : tick / duration;
    uint32 count = animation->frames;
    uint32 index = count == 0 ? quotient : quotient % count;
    uint32 total = duration * count;
    if (index == 0 && tick >= total && (sint16)this->lifetime_or_height == -1)
        return game_progress.effect_pool.ReleaseEffect(*this);
    animated_tex = level_res.AnimationFrame(Texture(), index);
    uint32 result = this->anim_tick + 1;
    this->anim_tick = (uint16)result;
    return result;
}

uint32 EffectState::UpdateParticleLifetime(EffectState &effect, uint32)
{
    FUNCTION_MARKER(0x8004197c, "SLUS_008.06");
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 unsigned_lifetime = effect.lifetime_or_height;
    if (lifetime > 0)
    {
        effect.lifetime_or_height = (uint16)(unsigned_lifetime - 1);
        lifetime = (sint16)effect.lifetime_or_height;
    }
    if (lifetime == 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    if ((effect.flags & 2) == 0)
        effect.AdvanceMotion();
    uint32 result = effect.flags & 4;
    if (result != 0)
        result = effect.AdvanceTexture();
    return result;
}

uint32 EffectState::UpdateTransformedEffect(EffectState &effect, uint32)
{
    FUNCTION_MARKER(0x80041de0, "SLUS_008.06");
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 unsigned_lifetime = effect.lifetime_or_height;
    if (lifetime > 0)
    {
        effect.lifetime_or_height = (uint16)(unsigned_lifetime - 1);
        lifetime = (sint16)effect.lifetime_or_height;
    }
    if (lifetime == 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    uint32 flags = effect.flags;
    if ((flags & 0x20) != 0)
    {
        PackedObjectIdentity owner = effect.motion.JointOwner();
        uint32 index = effect.motion.MatrixIndex();
        SegmentMatrixSlot matrices = owner.RequireSlot().state.render.matrices;
        const MATRIX &joint = *game_progress.frame_buffers.MatrixSpan(matrices.Advance((sint32)index));
        effect.position[0] = (uint16)joint.t[0];
        effect.position[1] = (uint16)joint.t[1];
        effect.position[2] = (uint16)joint.t[2];
    }
    else if ((flags & 0x200) != 0)
    {
        bool exhausted = true;
        if (!effect.path.tracks)
            abort();
        const PathTracks &tracks = *effect.path.tracks;
        uint32 path = tracks.position;
        if (path != 0)
        {
            sint16 sample[4];
            const PathChannel &pos_track = PathChannel::FromLevel(path);
            const sint16 *point = effect.path.position.SampleForward(&pos_track, sample);
            if (point != 0)
            {
                if ((effect.flags & 0x400) != 0)
                {
                    const VectorPathKey &start_key = pos_track.VectorKey(0);
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        uint32 coord = (uint16)point[axis];
                        uint32 origin = effect.parameters[axis];
                        uint32 reference = (uint16)start_key.sample.component[axis];
                        effect.position[axis] = (uint16)(origin + coord - reference);
                    }
                }
                else
                {
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        effect.position[axis] = (uint16)point[axis];
                    }
                }
                exhausted = false;
            }
        }
        path = tracks.scale;
        if (path != 0)
        {
            sint16 sample[4];
            const sint16 *point = effect.path.scale.SampleForward(&PathChannel::FromLevel(path), sample);
            if (point != 0)
            {
                effect.flags = effect.flags | 0x2000;
                effect.vertices[0].coord[1] = (uint16)point[0];
                effect.vertices[2].coord[1] = (uint16)point[1];
                exhausted = false;
            }
        }
        if (exhausted)
            return game_progress.effect_pool.ReleaseEffect(effect);
    }
    else if ((flags & 2) == 0)
    {
        effect.AdvanceMotion();
        if ((effect.flags & 0x100) != 0)
        {
            sint32 z = (sint16)effect.position[2];
            sint32 floor = (sint16)effect.parameters[0];
            uint32 floor_val = effect.parameters[0];
            if (floor >= z)
            {
                uint32 cur_flags = effect.flags;
                effect.position[2] = (uint16)floor_val;
                effect.flags = cur_flags | 2;
            }
        }
    }
    if ((effect.flags & 4) != 0)
        effect.AdvanceTexture();
    EffectTransform &transform_state = *effect.transform;
    uint32 owner_flags = transform_state.flags;
    uint32 result = owner_flags | 2;
    if ((owner_flags & 2) != 0)
        return result;
    transform_state.flags = result;
    flags = effect.flags;
    if ((flags & 0x60) == 0x60)
    {
        PackedObjectIdentity owner = effect.motion.JointOwner();
        const ObjectRenderState &source = owner.RequireSlot().state.render;
        uint32 prev_x = (uint16)source.prev_pose.pos.xyz.x;
        uint32 cur_x = (uint16)source.pose.pos.xyz.x;
        if (((prev_x - cur_x) << 16) != 0)
        {
            uint32 camera_x = (uint16)game_progress.camera_aim.position.xyz.x;
            uint32 x = cur_x - camera_x;
            uint32 cur_y = (uint16)source.pose.pos.xyz.y;
            uint32 camera_y = (uint16)game_progress.camera_aim.position.xyz.y;
            uint32 y = cur_y - camera_y;
            prev_x = (uint16)source.prev_pose.pos.xyz.x;
            camera_x = (uint16)game_progress.camera_aim.position.xyz.x;
            sint32 old_x = (sint16)(prev_x - camera_x);
            uint32 prev_y = (uint16)source.prev_pose.pos.xyz.y;
            camera_y = (uint16)game_progress.camera_aim.position.xyz.y;
            sint32 old_y = (sint16)(prev_y - camera_y);
            uint32 first_angle = Atan2((uint32)((sint32)(y << 16) >> 16), (uint32)((sint32)(x << 16) >> 16));
            uint32 second_angle = Atan2((uint32)old_y, (uint32)old_x);
            cur_x = (uint16)source.pose.pos.xyz.x;
            prev_x = (uint16)source.prev_pose.pos.xyz.x;
            x = cur_x - prev_x;
            sint32 signed_x = (sint32)(x << 16) >> 16;
            uint32 square_x = (uint32)signed_x * (uint32)signed_x;
            cur_y = (uint16)source.pose.pos.xyz.y;
            prev_y = (uint16)source.prev_pose.pos.xyz.y;
            y = cur_y - prev_y;
            sint32 signed_y = (sint32)(y << 16) >> 16;
            uint32 square_y = (uint32)signed_y * (uint32)signed_y;
            uint32 difference = (uint32)((sint32)(second_angle << 16) >> 16) - (uint32)((sint32)(first_angle << 16) >> 16);
            uint32 length = FixedSquareRoot12((square_x + square_y) << 12);
            uint32 product = length * difference;
            uint32 rotation = (uint32)((sint32)product >> 12);
            rotation = 0 - rotation;
            rotation = (uint32)((sint32)(rotation << 15) >> 16);
            return EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, rotation);
        }
    }
    else if ((flags & 0x80) != 0)
    {
        uint32 x = (uint32)(sint8)(effect.parameters[2] >> 8) << 2;
        uint32 y = (uint32)(sint8)effect.parameters[3] << 2;
        uint32 z = (uint32)(sint8)(effect.parameters[3] >> 8) << 2;
        RotateMatrixRowsX(x, effect.transform->matrix);
        RotateMatrixRowsY(y, effect.transform->matrix);
        return RotateMatrixRowsZ(z, effect.transform->matrix);
    }
    return EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, 0);
}

uint32 EffectState::UpdateLineLifetime(EffectState &effect, uint32)
{
    FUNCTION_MARKER(0x800459d8, "SLUS_008.06");
    static const uint32 paused = 0;
    if (paused != 0)
        return paused;
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 current = effect.lifetime_or_height;
    if (lifetime > 0)
        effect.lifetime_or_height = (uint16)(current - 1);
    sint32 result = (sint16)effect.lifetime_or_height;
    if (result == 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    return (uint32)result;
}

uint32 EffectPool::SpawnLineEffect(const EffectVertex &end, const EffectVertex &start, uint32 lifetime, uint32 red, uint32 creation_gate, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80045a28, "SLUS_008.06");
    if (creation_gate != 0)
        return creation_gate;
    EffectTransform *storage = this->AllocateTransform();
    if (storage == 0)
        return 0x1000;
    ResetUnscaledRotation(storage->matrix);
    EffectState *effect = this->AllocateEffect();
    if (effect == 0)
        return 0x10000;
    EffectState &effect_state = *effect;
    uint32 flags = effect_state.flags;
    effect_state.flags = flags | 0x20000;
    effect_state.vertices[0] = start;
    effect_state.vertices[1] = end;
    effect_state.vertices[2] = end;
    effect_state.transform = storage;
    effect_state.lifetime_or_height = (uint16)lifetime;
    uint32 color = (blue << 16) + (green << 8) + red;
    effect_state.color_command = color;
    effect_state.update = EffectState::UpdateLineLifetime;
    return this->Activate(effect_state);
}

void ObjectRenderState::SpawnRadialEffects(uint32 outer_res, uint32 center_res) const
{
    FUNCTION_MARKER(0x80044360, "SLUS_008.06");
    if (outer_res == 0 || center_res == 0)
        return;
    game_progress.effect_pool.SpawnPair(this->pose.pos.component, center_res, 3);
    const uint32 radius = 48;
    const uint32 height = 32;
    const uint32 speed = 16;
    const uint16 vertical_speed = 1;
    const uint16 vertical_acceleration = 0;
    uint32 angle = 0;
    for (uint32 index = 0; index < 6; ++index)
    {
        uint32 sine = FixedSine(angle);
        uint32 cosine = FixedCosine(angle);
        uint32 x_product = radius * cosine;
        uint32 y_product = radius * sine;
        uint32 vel_x_product = speed * cosine;
        uint32 coord = (uint16)this->pose.pos.xyz.x;
        SVECTOR position;
        position.vx = (sint16)(coord + (uint32)((sint32)x_product >> 12));
        uint32 vel_y_product = speed * sine;
        coord = (uint16)this->pose.pos.xyz.y;
        position.vy = (sint16)(coord + (uint32)((sint32)y_product >> 12));
        coord = (uint16)this->pose.pos.xyz.z;
        position.vz = (sint16)(coord + height);
        uint32 vel_x = (uint32)((sint32)vel_x_product >> 12);
        uint32 vel_y = (uint32)((sint32)vel_y_product >> 12);
        EffectState *effect = game_progress.effect_pool.SpawnPair(position, outer_res, 0xffffffff);
        if (effect != 0)
        {
            EffectState &effect_state = *effect;
            uint32 effect_flags = effect_state.flags;
            EffectState *child = effect_state.links.NextEffect();
            effect_state.motion.velocity[0] = (uint16)vel_x;
            effect_state.motion.velocity[1] = (uint16)vel_y;
            effect_state.flags = effect_flags & 0xfffffffd;
            effect_state.motion.velocity[2] = (uint16)vertical_speed;
            effect_state.motion.acceleration[2] = (uint16)vertical_acceleration;
            if (child != 0)
            {
                EffectState &child_effect = *child;
                effect_flags = child_effect.flags;
                child_effect.motion.velocity[0] = (uint16)vel_x;
                child_effect.motion.velocity[1] = (uint16)vel_y;
                child_effect.motion.velocity[2] = (uint16)vertical_speed;
                child_effect.motion.acceleration[2] = (uint16)vertical_acceleration;
                child_effect.flags = effect_flags & 0xfffffffd;
            }
        }
        angle += 0x2aa;
    }
}

void ObjectRenderState::SpawnPlayerRadialEffects() const
{
    FUNCTION_MARKER(0x80073560, "SLUS_008.06");
    if ((this->flags & 0x40000000) != 0)
        return;
    uint32 outer_model;
    uint32 center_model;
    if (this->HasFirePower())
    {
        uint32 flame_res = named_res.Get(ResourceFlame);
        if (!flame_res)
            return;
        const LevelResource &flame = *level_res.Resource(flame_res);
        if (!flame.models || flame.model_count < 6)
            return;
        const uint32 *models = level_res.ModelTable(flame, 6);
        outer_model = models[5];
        center_model = models[2];
    }
    else
    {
        uint32 first_res = named_res.Get(ResourcePuffa);
        uint32 second_res = named_res.Get(ResourceSplata);
        if (first_res == 0 || second_res == 0)
            return;
        outer_model = level_res.Resource(first_res)->ModelEntry(0);
        center_model = level_res.Resource(second_res)->ModelEntry(0);
    }
    this->SpawnRadialEffects(outer_model, center_model);
}

bool ObjectRenderState::HasFirePower() const
{
    FUNCTION_MARKER(0x80078684, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (this != &player->state.render)
        return false;
    ObjectSlot *linked = player_lifecycle.objects.powerup;
    if (linked == 0)
        return false;
    uint32 owner = linked->state.render.resource;
    const uint8 *name = level_res.Name(level_res.Resource(owner)->behavior_name);
    return memcmp(name, "fpower__", 8) == 0;
}
