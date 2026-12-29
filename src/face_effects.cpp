#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

void EffectState::SetTriangle(const ModelFace &face, const ModelVertex *points, uint32 count)
{
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        uint32 index = face.indices[corner];
        if (index >= count)
            abort();
        vertices[corner].SetPosition(points[index]);
    }
}

void EffectTransform::CopyFragmentMatrix(SegmentMatrixSlot source)
{
    CopySegmentMatrix(matrix, *game_progress.frame_buffers.MatrixSpan(source));
}

uint32 EffectState::InitializeObjectFrameMaterial(const ModelFace &face, const LevelModel &model, const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x80041764, "SLUS_008.06");
    uint32 result;
    if ((face.flags & 2) != 0)
    {
        this->flags = (this->flags | 1) & 0xfffffffb;
        uint32 texture = face.material;
        const TextureTrack *track = model.FindTextureTrack(face.material);
        if (track)
        {
            uint32 divisor = track->duration;
            uint32 tick = (uint32)actor.tex_time;
            uint32 quotient = divisor == 0 ? uint32(0xffffffff) : tick / divisor;
            uint32 frames = track->frames;
            uint32 index = frames == 0 ? quotient : quotient % frames;
            texture = face.material + (index << 4) + 0x10;
        }
        this->base_tex = &level_res.ModelTexture(texture);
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

uint32 EffectState::InitializeModelFragment(EffectUpdateHandler callback, EffectTransform *owner, const ObjectRenderState &actor, const LevelModel &model, const FaceInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x80041a14, "SLUS_008.06");
    const ModelFace &face = *arguments.face;
    this->position[0] = (uint16)owner->matrix.t[0];
    this->position[1] = (uint16)owner->matrix.t[1];
    this->position[2] = (uint16)owner->matrix.t[2];
    this->SetTriangle(face, arguments.vertices, model.vertex_count);
    const sint16 *origin = arguments.origin;
    const sint16 *velocity = arguments.velocity;
    const sint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    if ((actor.flags & 0x80) != 0)
    {
        this->InitializeObjectFrameMaterial(face, model, actor);
    }
    else
        this->InitializeEffectMaterial(face, model);
    this->update = callback != 0 ? callback : EffectState::UpdateParticleLifetime;
    this->transform = owner;
    uint32 z;
    if (origin != 0)
    {
        if (velocity != 0)
        {
            sint32 x = (sint16)this->vertices[0].coord[0];
            sint32 base_x = origin[0];
            uint32 add_x = (uint16)velocity[0];
            sint32 y = (sint16)this->vertices[0].coord[1];
            this->motion.velocity[0] = (uint16)(add_x + (uint32)((x - base_x) >> 2));
            sint32 base_y = origin[1];
            uint32 add_y = (uint16)velocity[1];
            sint32 last = (sint16)this->vertices[0].coord[2];
            this->motion.velocity[1] = (uint16)(add_y + (uint32)((y - base_y) >> 2));
            sint32 base_z = origin[2];
            uint32 add_z = (uint16)velocity[2];
            z = add_z + (uint32)((last - base_z) >> 2);
        }
        else
        {
            for (uint32 i = 0; i < 2; ++i)
            {
                sint32 value = (sint16)this->vertices[0].coord[i];
                sint32 base = origin[i];
                this->motion.velocity[i] = (uint16)((uint32)((value - base) >> 2));
            }
            sint32 value = (sint16)this->vertices[0].coord[2];
            sint32 base = origin[2];
            z = (uint32)((value - base) >> 2);
        }
    }
    else if (velocity != 0)
    {
        uint32 x = this->vertices[0].coord[0];
        uint32 add_x = (uint16)velocity[0];
        uint32 y = this->vertices[0].coord[1];
        this->motion.velocity[0] = (uint16)(add_x + (uint32)((sint32)(x << 16) >> 18));
        uint32 add_y = (uint16)velocity[1];
        uint32 last = this->vertices[0].coord[2];
        this->motion.velocity[1] = (uint16)(add_y + (uint32)((sint32)(y << 16) >> 18));
        uint32 add_z = (uint16)velocity[2];
        z = add_z + (uint32)((sint32)(last << 16) >> 18);
    }
    else
    {
        uint32 x = this->vertices[0].coord[0];
        uint32 y = this->vertices[0].coord[1];
        this->motion.velocity[0] = (uint16)((uint32)((sint32)(x << 16) >> 18));
        uint32 last = this->vertices[0].coord[2];
        this->motion.velocity[1] = (uint16)((uint32)((sint32)(y << 16) >> 18));
        z = (uint32)((sint32)(last << 16) >> 18) + 0x32;
    }
    this->motion.velocity[2] = (uint16)z;
    uint32 result;
    if (acceleration != 0)
    {
        this->motion.acceleration[0] = (uint16)acceleration[0];
        this->motion.acceleration[1] = (uint16)acceleration[1];
        result = (uint16)acceleration[2];
        this->motion.acceleration[2] = (uint16)result;
    }
    else
    {
        result = 0xfffffffd;
        this->motion.acceleration[0] = 0;
        this->motion.acceleration[1] = 0;
        this->motion.acceleration[2] = (uint16)result;
    }
    this->lifetime_or_height = (uint16)lifetime;
    return result;
}

uint32 EffectState::RandomizeRotation()
{
    FUNCTION_MARKER(0x80045920, "SLUS_008.06");
    uint32 random = game_random.Next();
    this->parameters[2] = (uint16)((this->parameters[2] & 0xff) | (((random & 0x3f) - 0x10) << 8));
    random = game_random.Next();
    uint32 value = (random & 0x3f) - 0x10;
    this->parameters[3] = (uint16)((uint32)((sint32)(value << 24) >> 24));
    random = game_random.Next();
    this->parameters[3] = (uint16)((this->parameters[3] & 0xff) | (((random & 0x3f) - 0x10) << 8));
    this->flags = this->flags | 0x80;
    SetIdentityRotation(this->transform->matrix);
    random = game_random.Next();
    RotateMatrixRowsX(random & 0xfff, this->transform->matrix);
    random = game_random.Next();
    RotateMatrixRowsY(random & 0xfff, this->transform->matrix);
    random = game_random.Next();
    return RotateMatrixRowsZ(random & 0xfff, this->transform->matrix);
}

uint32 ObjectRenderState::EmitModelFragments() const
{
    FUNCTION_MARKER(0x80037c08, "SLUS_008.06");
    static const sint16 velocity[3] = {-2, -2, -2};
    return this->SpawnModelFragmentsWithMotion(0, velocity, 0, 0, 0);
}

uint32 ObjectRenderState::ScatterModelFragments() const
{
    FUNCTION_MARKER(0x80037c6c, "SLUS_008.06");
    FaceSpawnArguments arguments = {0, EffectState::UpdateTransformedEffect, 8};
    return this->SpawnModelFragments(0, 0, 0, arguments);
}

uint32 ObjectRenderState::SpawnModelFragments(const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, const FaceSpawnArguments &arguments) const
{
    FUNCTION_MARKER(0x800425cc, "SLUS_008.06");
    uint32 spawn_flags = arguments.flags;
    uint16 slot_index = 0;
    uint32 desc = this->resource;
    sint32 sel_model = this->model_idx;
    uint32 entry = level_res.Resource(desc)->ModelEntry((uint32)sel_model);
    const LevelModel &model = level_res.Model(entry);
    uint32 vertices = model.vertices;
    uint32 face = model.faces;
    EffectTransform *storage_slots[20] = {0};
    sint32 face_count = model.face_count;
    sint32 divisor = model.seg_count;
    uint32 quotient = divisor == 0 ? (face_count < 0 ? 1 : uint32(0xffffffff)) : (uint32)(face_count / divisor);
    uint32 counter = 0;
    SegmentMatrixSlot matrix = this->prev_matrices;
    uint32 threshold_bits = quotient + 1;
    EffectTransform *owner = game_progress.effect_pool.AllocateTransform();
    if (owner == 0)
        return 0;
    owner->CopyFragmentMatrix(matrix);
    face_count = model.face_count;
    uint32 end = face + (uint32)face_count * 12;
    uint32 result = face < end;
    if (result == 0)
        return result;
    uint32 scatter = spawn_flags & 8;
    do
    {
        sint32 threshold = (sint32)threshold_bits;
        if ((sint32)counter >= threshold)
        {
            owner = game_progress.effect_pool.AllocateTransform();
            counter = 0;
            if (owner != 0)
            {
                owner->CopyFragmentMatrix(matrix);
            }
            else
                face = end;
            matrix = matrix.Advance(1);
        }
        if (owner != 0)
        {
            EffectState *effect = game_progress.effect_pool.AllocateEffect();
            if (effect == 0)
                face = end;
            else
            {
                FaceInitializer initializer = arguments.initializer;
                EffectUpdateHandler callback = arguments.callback;
                FaceInitializeArguments initialize = {level_res.Faces(face, 1), level_res.Vertices(vertices, model.vertex_count), origin, velocity, acceleration, 0x1e};
                if (initializer != 0)
                    initializer(*effect, callback, owner, *this, initialize);
                else
                    effect->InitializeModelFragment(callback, owner, *this, model, initialize);
                game_progress.effect_pool.Activate(*effect);
                if (scatter != 0)
                {
                    effect->RandomizeRotation();
                    sint32 index = (sint16)slot_index;
                    bool have_matrix = true;
                    if (storage_slots[index] == 0)
                    {
                        EffectTransform *allocation = game_progress.effect_pool.AllocateTransform();
                        storage_slots[index] = allocation;
                        have_matrix = allocation != 0;
                    }
                    if (have_matrix)
                    {
                        owner = storage_slots[index];
                        owner->CopyFragmentMatrix(matrix);
                        slot_index = (uint16)((index + 1) % 20);
                    }
                }
            }
        }
        face += 0x0c;
        result = face < end;
        ++counter;
    } while (result != 0);
    return result;
}

uint32 ObjectRenderState::SpawnModelFragmentsWithMotion(const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, FaceInitializer initializer, EffectUpdateHandler callback) const
{
    FUNCTION_MARKER(0x8004297c, "SLUS_008.06");
    FaceSpawnArguments arguments = {initializer, callback, 0};
    return this->SpawnModelFragments(origin, velocity, acceleration, arguments);
}
