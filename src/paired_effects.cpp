#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 NamedResourceTable::WhackEffectModel() const
{
    FUNCTION_MARKER(0x80073604, "SLUS_008.06");
    uint32 parameters = Get(ResourceWhack);
    if (parameters == 0)
        return 0;
    return level_res.Resource(parameters)->ModelEntry(0);
}

uint32 ObjectRenderState::SpawnJointWhackBurst() const
{
    FUNCTION_MARKER(0x80044320, "SLUS_008.06");
    const MATRIX *matrix = game_progress.frame_buffers.MatrixSpan(this->matrices.Advance(38));
    uint32 z = (uint32)matrix->t[2];
    uint32 x = (uint32)matrix->t[0];
    uint32 y = (uint32)matrix->t[1];
    return game_progress.effect_pool.SpawnWhackBurst(x, y, z);
}

uint32 EffectPool::SpawnBallisticEffect(ObjectSlot *source, uint32 resource, uint32 count, uint32 x, uint32 y, uint32 z, uint32 missing_res_result)
{
    FUNCTION_MARKER(0x800378d0, "SLUS_008.06");
    const ObjectRenderState &actor = ObjectSlot::Checked(source).state.render;
    if (resource == 0)
        return missing_res_result;
    SVECTOR position;
    position.vx = actor.pose.pos.xyz.x;
    position.vy = actor.pose.pos.xyz.y;
    position.vz = actor.pose.pos.xyz.z;
    position.pad = 0;
    EffectState *effect = this->SpawnPair(position, resource, (uint32)((sint32)(count << 16) >> 16));
    if (effect == 0)
        return 0;
    uint32 result = EffectPool::SetPairVelocity(effect, x, y, z, effect->links.address);
    return EffectPool::SetPairAcceleration(effect, 0, 0, 0xfffffffe, result);
}

uint32 EffectPool::SpawnRandomBallisticEffect(ObjectSlot *source, uint32 resource, uint32 count, uint32 radius, uint32 height)
{
    FUNCTION_MARKER(0x80037964, "SLUS_008.06");
    uint32 random = game_random.Next();
    uint32 divisor = radius << 1;
    uint32 remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)divisor);
    uint32 x = radius - remainder;
    random = game_random.Next();
    remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)divisor);
    uint32 y = radius - remainder;
    random = game_random.Next();
    remainder = height == 0 ? random : (uint32)((sint64)(sint32)random % (sint32)height);
    uint32 sum = height + remainder;
    uint32 rounding_bias = sum >> 31;
    uint32 z = (uint32)((sint32)(sum + rounding_bias) >> 1);
    return SpawnBallisticEffect(source, resource, count, x, y, z, rounding_bias);
}

uint32 EffectPool::SpawnBallisticRing(ObjectSlot *source, uint32 resource, uint32 count, uint32 radius, uint32 height, uint32 initial_result)
{
    FUNCTION_MARKER(0x80037a20, "SLUS_008.06");
    uint32 half = (uint32)((sint32)(radius + (radius >> 31)) >> 1);
    uint32 diagonal = (uint32)((sint32)(radius * 3547) >> 12);
    uint32 offsets[12][2] = {
        {0,            radius      },
        {0,            0 - radius  },
        {radius,       0           },
        {0 - radius,   0           },
        {half,         diagonal    },
        {half,         0 - diagonal},
        {0 - half,     diagonal    },
        {0 - half,     0 - diagonal},
        {diagonal,     half        },
        {diagonal,     0 - half    },
        {0 - diagonal, half        },
        {0 - diagonal, 0 - half    },
    };
    uint32 result = initial_result;
    for (uint32 i = 0; i < 12; ++i)
    {
        result = SpawnBallisticEffect(source, resource, count, offsets[i][0], offsets[i][1], height, result);
    }
    return result;
}

uint32 EffectPool::SpawnWhackBurst(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x800440d0, "SLUS_008.06");
    uint32 resource = named_res.WhackEffectModel();
    EffectTransform *storage = this->AllocateTransform();
    if (resource == 0 || storage == 0)
        return storage != 0 ? storage->links.address : 0;
    const SVECTOR position = {(sint16)x, (sint16)y, (sint16)z, 0};
    const uint16 acceleration[3] = {0, 0, 0};
    uint32 angle = (uint8)game_progress.pacing.render_frames << 4;
    for (uint32 index = 0; index < 8; ++index)
    {
        uint32 cosine = FixedCosine(angle);
        uint32 sine = FixedSine(angle);
        uint16 horizontal = (uint16)((sint32)(12 * cosine) >> 12);
        uint16 vertical = (uint16)((sint32)(12 * sine) >> 12);
        for (uint32 plane = 0; plane < 2; ++plane)
        {
            uint16 velocity[3] = {0, 0, vertical};
            velocity[plane] = horizontal;
            EffectState *effect = this->SpawnPairWithTransform(position, resource, 0xffffffff, storage);
            if (effect == 0)
                return 0;
            EffectPool::SetPairMotion(effect, velocity, acceleration);
            effect->StartShrink(0x1000, 0x1000, 15, 10);
            effect = effect->links.NextEffect();
            if (effect != 0)
                effect->StartShrink(0x1000, 0x1000, 15, 10);
        }
        angle += 0x200;
    }
    return 0;
}

EffectState *EffectPool::SpawnPair(const EffectOrigin &position, uint32 resource, uint32 lifetime_bits)
{
    FUNCTION_MARKER(0x800444e4, "SLUS_008.06");
    EffectTransform *transform_storage = this->AllocateTransform();
    if (transform_storage == 0)
        return 0;
    return this->SpawnPairWithTransform(position, resource, (uint32)((sint32)(lifetime_bits << 16) >> 16), transform_storage);
}

uint32 EffectPool::SpawnPathPair(uint32 binding, uint32 resource, EffectTransform *storage)
{
    FUNCTION_MARKER(0x80044564, "SLUS_008.06");
    if (storage == 0)
    {
        storage = this->AllocateTransform();
        if (storage == 0)
            return 0;
    }
    const PathTracks &tracks = PathTracks::FromLevel(binding);
    const VectorPathKey &start_key = PathChannel::FromLevel(tracks.position).VectorKey(0);
    EffectState *effect = this->SpawnPairWithTransform(start_key.sample.component, resource, 0xfffffffe, storage);
    if (effect == 0)
        return 0;
    EffectState &effect_state = *effect;
    uint32 flags = effect_state.flags;
    EffectState *child = effect->links.NextEffect();
    effect_state.path.tracks = &tracks;
    effect_state.lifetime_or_height = 0xfffe;
    effect_state.flags = flags | 0x200;
    if (child != 0)
    {
        EffectState &child_effect = *child;
        flags = child_effect.flags;
        child_effect.path.tracks = &tracks;
        child_effect.lifetime_or_height = 0xfffe;
        child_effect.flags = flags | 0x200;
    }
    for (uint32 state = 0; state < 2; ++state)
    {
        uint32 channel = state == 0 ? tracks.position : tracks.scale;
        if (channel != 0)
        {
            PathCursor cursor;
            cursor.Clear();
            cursor.ResetVector(channel);
            EffectPath &path = effect_state.path;
            (state == 0 ? path.position : path.scale) = cursor;
            if (child != 0)
            {
                EffectPath &paired = child->path;
                (state == 0 ? paired.position : paired.scale) = cursor;
            }
        }
    }
    return effect->links.address;
}

EffectState *EffectPool::SpawnPairWithTransform(const EffectOrigin &position, uint32 resource, uint32 lifetime_bits, EffectTransform *transform_storage)
{
    FUNCTION_MARKER(0x80044688, "SLUS_008.06");
    if (resource == 0)
        return 0;
    const LevelModel &model = level_res.Model(resource);
    uint32 faces = model.faces;
    sint32 lifetime = (sint32)(lifetime_bits << 16) >> 16;
    EffectState *effect = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        effect = this->AllocateEffect();
        if (effect == 0)
            break;
        const ModelFace &face = *level_res.Faces(faces + i * sizeof(ModelFace), 1);
        const ModelVertex *vertices = level_res.Vertices(model.vertices, model.vertex_count);
        EffectState &effect_state = *effect;
        effect_state.position[0] = (uint16)position.x;
        effect_state.position[1] = (uint16)position.y;
        effect_state.position[2] = (uint16)position.z;
        effect_state.SetTriangle(face, vertices, model.vertex_count);
        effect_state.lifetime_or_height = (uint16)lifetime_bits;
        effect->InitializeEffectMaterial(face, model);
        uint32 flags = effect_state.flags;
        if ((flags & 4) != 0)
        {
            if (lifetime == 0)
                effect_state.lifetime_or_height = 0xffff;
        }
        else if ((sint16)effect_state.lifetime_or_height == -1)
            effect_state.lifetime_or_height = 0x1e;
        flags = effect_state.flags;
        effect_state.update = EffectState::UpdateTransformedEffect;
        effect_state.transform = transform_storage;
        effect_state.flags = flags | 2;
        this->Activate(effect_state);
    }
    position.BuildBillboardMatrix(transform_storage->matrix, game_progress.camera_aim.position.component, 0);
    return effect;
}

void EffectPool::ScalePair(EffectState *effect, sint16 scale_x, sint16 scale_z, uint32 *return_val)
{
    FUNCTION_MARKER(0x80044878, "SLUS_008.06");
    if (effect == 0)
        return;
    for (uint32 node = 0; node < 2; ++node)
    {
        EffectState &effect_state = *effect;
        sint32 coord = (sint16)effect_state.vertices[0].coord[0];
        for (uint32 axis = 0; axis < 6; ++axis)
        {
            sint32 scale = (axis & 1) != 0 ? scale_z : scale_x;
            sint32 product = coord * scale;
            uint32 next_axis = axis + 1;
            sint32 next = next_axis < 6 ? (sint16)effect_state.vertices[next_axis / 2].coord[(next_axis & 1) * 2] : 0;
            uint32 result = (uint32)(product >> 12);
            effect_state.vertices[axis / 2].coord[(axis & 1) * 2] = (uint16)result;
            if (axis == 5 && return_val != 0)
                *return_val = result;
            coord = next;
        }
        if (node == 0)
        {
            effect = effect->links.NextEffect();
            if (effect == 0)
                return;
        }
    }
}

uint32 EffectPool::SetPairVelocity(EffectState *effect, uint32 x, uint32 y, uint32 z, uint32 no_effect_result)
{
    FUNCTION_MARKER(0x800449f0, "SLUS_008.06");
    if (effect == 0)
        return no_effect_result;
    EffectState &effect_state = *effect;
    uint32 flags = effect_state.flags;
    effect_state.motion.velocity[0] = (uint16)x;
    effect_state.motion.velocity[1] = (uint16)y;
    effect_state.motion.velocity[2] = (uint16)z;
    uint32 result = flags & 0xfffffffd;
    effect_state.flags = result;
    EffectState *linked = effect->links.NextEffect();
    if (linked != 0)
    {
        EffectState &linked_effect = *linked;
        flags = linked_effect.flags;
        linked_effect.motion.velocity[0] = (uint16)x;
        linked_effect.motion.velocity[1] = (uint16)y;
        linked_effect.motion.velocity[2] = (uint16)z;
        result = flags & 0xfffffffd;
        linked_effect.flags = result;
    }
    return result;
}

uint32 EffectPool::SetPairAcceleration(EffectState *effect, uint32 x, uint32 y, uint32 z, uint32 no_effect_result)
{
    FUNCTION_MARKER(0x80044a40, "SLUS_008.06");
    if (effect == 0)
        return no_effect_result;
    EffectState &effect_state = *effect;
    uint32 flags = effect_state.flags;
    effect_state.motion.acceleration[0] = (uint16)x;
    effect_state.motion.acceleration[1] = (uint16)y;
    effect_state.motion.acceleration[2] = (uint16)z;
    uint32 result = flags & 0xfffffffd;
    effect_state.flags = result;
    EffectState *linked = effect->links.NextEffect();
    if (linked != 0)
    {
        EffectState &linked_effect = *linked;
        flags = linked_effect.flags;
        linked_effect.motion.acceleration[0] = (uint16)x;
        linked_effect.motion.acceleration[1] = (uint16)y;
        linked_effect.motion.acceleration[2] = (uint16)z;
        result = flags & 0xfffffffd;
        linked_effect.flags = result;
    }
    return result;
}

void EffectPool::SetPairMotion(EffectState *effect, const uint16 velocity[3], const uint16 acceleration[3])
{
    FUNCTION_MARKER(0x80044a90, "SLUS_008.06");
    if (effect == 0)
        return;
    for (uint32 node = 0; node < 2; ++node)
    {
        EffectState &effect_state = *effect;
        uint32 flags = effect_state.flags;
        effect_state.flags = flags & 0xfffffffd;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            effect_state.motion.velocity[axis] = (uint16)velocity[axis];
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            effect_state.motion.acceleration[axis] = (uint16)acceleration[axis];
        }
        if (node == 0)
        {
            effect = effect->links.NextEffect();
            if (effect == 0)
                return;
        }
    }
}

uint32 EffectPool::SpawnAlternatingBurst(ObjectSlot *event_slot, uint32 count, uint32 size, uint32 spread)
{
    FUNCTION_MARKER(0x80080de4, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 whack_res = named_res.Get(ResourceWhack);
    if (whack_res == 0)
        return 0x800a0000;
    const LevelResource &whack = *level_res.Resource(whack_res);
    uint32 g_res = named_res.Get(ResourceFxgreen);
    uint32 first_res = whack.ModelEntry(0);
    if (g_res == 0)
        return whack.models;
    const LevelResource &green = *level_res.Resource(g_res);
    uint32 second_res = green.ModelEntry(0);
    EffectTransform *owner = this->AllocateTransform();
    if (first_res == 0 || second_res == 0 || owner == 0)
        return owner != 0 ? owner->links.address : 0;
    if (spread == 0)
        spread = 1;
    uint32 remaining = count - 1;
    const uint16 acceleration[3] = {0, 0, 0};
    if (remaining == 0xffffffff)
        return 0xffffffff;
    uint32 negative_spread = 0 - spread;
    uint32 center = (uint32)((sint32)(negative_spread + (negative_spread >> 31)) >> 1);
    uint32 alternate = 0;
    do
    {
        SVECTOR position;
        position.vx = actor.pose.pos.xyz.x;
        position.vy = actor.pose.pos.xyz.y;
        position.vz = actor.pose.pos.xyz.z;
        uint16 velocity[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = (sint32)game_random.Next();
            sint32 remainder = spread == 0xffffffff ? 0 : random % (sint32)spread;
            velocity[axis] = (uint16)(center + (uint32)remainder);
        }
        sint32 random = (sint32)game_random.Next();
        uint32 lifetime = (uint32)(random % 8 + 0x14);
        lifetime = (uint32)((sint32)(lifetime << 16) >> 16);
        uint32 resource = alternate == 0 ? first_res : second_res;
        EffectState *effect = this->SpawnPairWithTransform(position, resource, lifetime, owner);
        if (effect != 0)
        {
            EffectPool::SetPairMotion(effect, velocity, acceleration);
            EffectPool::ScalePair(effect, (sint16)size, (sint16)size, 0);
        }
        --remaining;
        alternate ^= 1;
    } while (remaining != 0xffffffff);
    return 0xffffffff;
}

uint32 EffectState::UpdateCounterEffect(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039158, "SLUS_008.06");
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 unsigned_lifetime = effect.lifetime_or_height;
    if (lifetime > 0)
    {
        effect.lifetime_or_height = (uint16)(unsigned_lifetime - 1);
        lifetime = (sint16)effect.lifetime_or_height;
    }
    if (lifetime == 0)
    {
        uint32 x = (uint32)(sint16)effect.position[0];
        uint32 z = (uint32)(sint16)effect.position[2];
        uint32 y = (uint32)(sint16)effect.position[1];
        game_progress.effect_pool.SpawnWhackBurst(x, y, z + 0x40);
        return game_progress.effect_pool.ReleaseEffect(effect);
    }
    uint32 vel_x = effect.motion.velocity[0];
    uint32 acceleration_x = effect.motion.acceleration[0];
    uint32 vel_y = effect.motion.velocity[1];
    uint32 acceleration_y = effect.motion.acceleration[1];
    effect.motion.velocity[0] = (uint16)(vel_x + acceleration_x);
    uint32 vel_z = effect.motion.velocity[2];
    uint32 acceleration_z = effect.motion.acceleration[2];
    effect.motion.velocity[1] = (uint16)(vel_y + acceleration_y);
    uint32 x = effect.position[0];
    vel_x = effect.motion.velocity[0];
    uint32 next_vel_z = vel_z + acceleration_z;
    effect.position[0] = (uint16)(x + vel_x);
    uint32 y = effect.position[1];
    vel_y = effect.motion.velocity[1];
    effect.motion.velocity[2] = (uint16)next_vel_z;
    uint32 z = effect.position[2];
    vel_z = effect.motion.velocity[2];
    uint32 next_z = z + vel_z;
    effect.position[2] = (uint16)next_z;
    effect.position[1] = (uint16)(y + vel_y);
    sint32 floor = (sint16)effect.parameters[0];
    uint32 result = ((sint32)(next_z << 16) >> 16) < floor ? 1 : 0;
    uint32 floor_val = effect.parameters[0];
    if (result != 0)
    {
        uint32 bounce = effect.parameters[1];
        effect.position[2] = (uint16)floor_val;
        ++bounce;
        effect.parameters[1] = (uint16)bounce;
        sint32 signed_bounce = (sint32)(bounce << 16) >> 16;
        result = signed_bounce == 1 ? 46 : 32;
        if (signed_bounce == 1 || signed_bounce == 2)
            effect.motion.velocity[2] = (uint16)result;
    }
    return result;
}

uint32 EffectState::InitializeEffectMaterial(const ModelFace &face, const LevelModel &model)
{
    FUNCTION_MARKER(0x80041664, "SLUS_008.06");
    uint32 result;
    if ((face.flags & 2) != 0)
    {
        this->flags = this->flags | 1;
        uint32 texture = face.material;
        this->base_tex = &level_res.ModelTexture(texture);
        const TextureTrack *track = model.FindTextureTrack(texture);
        if (track)
        {
            this->flags |= 4;
            this->animated_tex = *this->base_tex;
            this->anim_track = track;
            this->anim_tick = 0;
        }
        result = (this->base_tex->color & 0x03ffffff) | 0x24000000;
    }
    else
    {
        this->flags = this->flags & 0xfffffffa;
        result = (face.material & 0x03ffffff) | 0x20000000;
    }
    this->color_command = result;
    return result;
}

uint32 EffectState::UpdateShrinkingEffect(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80043f7c, "SLUS_008.06");
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 current = effect.lifetime_or_height;
    if (lifetime > 0)
    {
        effect.lifetime_or_height = (uint16)(current - 1);
        lifetime = (sint16)effect.lifetime_or_height;
    }
    if (lifetime == 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    uint32 flags = effect.flags;
    uint32 first_step = effect.parameters[0];
    uint32 second_size = effect.vertices[2].coord[1];
    uint32 second_step = effect.parameters[2];
    effect.flags = flags | 0x2000;
    uint32 first_size = effect.vertices[0].coord[1];
    effect.vertices[2].coord[1] = (uint16)(second_size - second_step);
    effect.vertices[0].coord[1] = (uint16)(first_size - first_step);
    effect.AdvanceMotion();
    if ((effect.flags & 4) != 0)
        effect.AdvanceTexture();
    EffectTransform &transform_state = *effect.transform;
    uint32 storage_flags = transform_state.flags;
    uint32 result = storage_flags | 2;
    if ((storage_flags & 2) != 0)
        return result;
    transform_state.flags = result;
    return EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, 0);
}

uint32 EffectState::StartShrink(sint16 width, sint16 height, uint32 divisor, uint32 lifetime)
{
    FUNCTION_MARKER(0x80044068, "SLUS_008.06");
    uint32 initial_flags = this->flags;
    this->flags = initial_flags | 0x2000;
    this->vertices[0].coord[1] = (uint16)width;
    uint32 height_bits = (uint16)height;
    sint32 denominator = (sint16)divisor;
    this->vertices[2].coord[1] = (uint16)height_bits;
    sint32 signed_width = width;
    uint32 width_step = denominator == 0 ? (signed_width < 0 ? 1 : uint32(0xffffffff)) : (uint32)(signed_width / denominator);
    this->parameters[0] = (uint16)width_step;
    sint32 signed_height = height;
    uint32 height_step = denominator == 0 ? (signed_height < 0 ? 1 : uint32(0xffffffff)) : (uint32)(signed_height / denominator);
    this->lifetime_or_height = (uint16)lifetime;
    this->update = EffectState::UpdateShrinkingEffect;
    this->parameters[2] = (uint16)height_step;
    return 0x80043f7c;
}

static uint32 FindCounterCategory(const ObjectRenderState &actor, uint32 &result)
{
    const LevelHeader &level = game_progress.level_bindings.Level();
    for (uint32 category = 0; category < 3; ++category)
    {
        // a missing category leaves the level address as the result
        result = level_res.file.address;
        if (level.category_names[category] == 0)
            continue;
        const uint8 *name = level_res.Name(level_res.Resource(actor.resource)->name);
        const uint8 *candidate = level_res.Name(level.category_names[category]);
        memcpy(&result, candidate, sizeof(result));
        if (memcmp(name, candidate, 4) != 0)
            continue;
        memcpy(&result, candidate + 4, sizeof(result));
        if (memcmp(name + 4, candidate + 4, 4) == 0)
            return category;
    }
    return 3;
}

uint32 ObjectSlot::SpawnCounterEffect(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800392a0, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x40;
    uint32 desc = level_res.FindByName((const uint8 *)"count___");
    SVECTOR position;
    position.vx = actor.pose.pos.xyz.x;
    position.vy = actor.pose.pos.xyz.y;
    position.vz = (sint16)((uint16)actor.pose.pos.xyz.z + 0x100);
    uint32 result;
    if (FindCounterCategory(actor, result) == 3)
        return result;
    uint32 resource = level_res.Resource(desc)->ModelEntry(0);
    EffectState *effect = game_progress.effect_pool.SpawnPair(position, resource, 120);
    EffectState *linked = 0;
    if (effect != 0)
    {
        linked = effect->links.NextEffect();
        uint32 height = (uint16)position.vz;
        EffectState &spawned_effect = *effect;
        spawned_effect.update = EffectState::UpdateCounterEffect;
        spawned_effect.parameters[0] = (uint16)height;
        spawned_effect.motion.velocity[0] = 0;
        spawned_effect.motion.velocity[1] = 0;
        spawned_effect.motion.velocity[2] = 70;
        spawned_effect.motion.acceleration[0] = 0;
        spawned_effect.motion.acceleration[1] = 0;
        uint32 flags = spawned_effect.flags;
        uint32 acceleration = 0xfff8;
        spawned_effect.flags = (flags & 0xfffffffb) | 0x800;
        spawned_effect.motion.acceleration[2] = (uint16)acceleration;
        if (linked != 0)
        {
            height = (uint16)position.vz;
            EffectState &linked_effect = *linked;
            linked_effect.update = EffectState::UpdateCounterEffect;
            linked_effect.parameters[0] = (uint16)height;
            linked_effect.motion.velocity[0] = 0;
            linked_effect.motion.velocity[1] = 0;
            linked_effect.motion.velocity[2] = 70;
            linked_effect.motion.acceleration[0] = 0;
            flags = linked_effect.flags;
            acceleration = 0;
            linked_effect.motion.acceleration[1] = (uint16)acceleration;
            acceleration = 0xfff8;
            linked_effect.flags = (flags & 0xfffffffb) | 0x800;
            linked_effect.motion.acceleration[2] = (uint16)acceleration;
        }
    }
    uint32 category = FindCounterCategory(actor, result);
    if (category < 3)
    {
        uint32 count = game_progress.level_category_counts[category] + 1;
        game_progress.level_category_counts[category] = count;
        if (effect != 0)
            effect->anim_tick = (uint16)game_progress.level_category_counts[category];
        if (linked != 0)
        {
            linked->anim_tick = (uint16)game_progress.level_category_counts[category];
        }
        const LevelHeader &level = game_progress.level_bindings.Level();
        count = game_progress.level_category_counts[category];
        result = level.category_goals[category];
        if (count == result)
        {
            uint32 sequence = level.category_scripts[category];
            ObjectSlot *player = game_progress.level_bindings.player;
            result = script_suspension.RunObjectScript(player, sequence + 4, frame);
        }
    }
    if (effect != 0)
    {
        uint32 count = (uint32)(sint16)effect->anim_tick;
        uint32 pitch = (count * 25) << 17;
        pitch = (uint32)((sint32)pitch >> 16);
        ObjectSlot *player = game_progress.level_bindings.player;
        ObjectSlot::Checked(player).state.render.PlaySpatialSound(0x802, pitch, 100, 1500);
        result = effect->AdvanceTexture();
    }
    if (linked != 0)
    {
        result = linked->AdvanceTexture();
    }
    return result;
}

uint32 LevelResourceList::FindBurstModel(uint32 variant) const
{
    FUNCTION_MARKER(0x80037cb8, "SLUS_008.06");
    uint32 resource = FindByName((const uint8 *)(variant != 0 ? "fxpurple" : "fxgreen_"));
    if (resource == 0)
        return 0;
    return Resource(resource)->ModelEntry(0);
}
