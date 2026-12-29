#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

struct EffectGeneratorSettings
{
    uint8 mode;
    uint8 flags;
    sint16 speed;
    uint16 step;
    sint16 rate;
    sint16 lifetime;
    uint16 amplitude;
    uint8 name[8];
};

typedef char EffectGeneratorSettingsSize[sizeof(EffectGeneratorSettings) == 20 ? 1 : -1];

static const EffectGeneratorSettings &EmitterSettings(uint32 address)
{
    static const EffectGeneratorSettings defaults = {
        1, 0, 64, 512, 5, 30, 30, {'w', 'i', 'n', 'd', 'f', 'x', '_', '_'}
    };
    if (address == 0)
        return defaults;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = address - file.address;
    if (!file.data || offset & 1 || offset > file.bytes || file.bytes - offset < sizeof(EffectGeneratorSettings))
        abort();
    return *(const EffectGeneratorSettings *)(file.data + offset);
}

uint32 EffectGeneratorState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_24");
    uint32 index = message - 1;
    if (index >= 9)
        return 0;
    switch (index)
    {
        case 0:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.effect_generator.Initialize(slot.state.render);
            return 1;
        }
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.effect_generator.Update(slot.state.render);
            return 1;
        }
        case 3:
        case 6:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.effect_generator.StopSound();
            return 1;
        }
        case 8:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.effect_generator.Trigger(event_data.value);
            return 1;
        }
        default:
            return 0;
    }
}

void EffectGeneratorState::StopSound()
{
    FUNCTION_MARKER(0x00000094, "G3L_24");
    uint32 handle = sound_handle;
    if (handle != 0)
    {
        audio_state.StopEffect(handle);
        sound_handle = 0;
    }
}

void EffectGeneratorState::Initialize(const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000000d0, "G3L_24");
    const EffectGeneratorSettings &settings = EmitterSettings(actor.custom_data);
    resource = level_res.FindByName(settings.name);
    sound_handle = 0;
}

uint32 EffectGeneratorState::OscillateParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000128, "G3L_24");
    uint32 frame = guest_stack - 0x20;
    uint32 angle = effect.parameters[1];
    uint32 step = effect.parameters[0];
    angle = (angle + step) & 0xfff;
    effect.parameters[1] = (uint16)angle;
    uint32 cosine = FixedCosine(angle);
    uint32 amplitude = (uint32)(sint16)effect.parameters[2];
    uint32 product = cosine * amplitude;
    uint32 z = effect.position[2];
    effect.position[2] = (uint16)(z + (uint32)((sint32)product >> 12));
    return EffectState::UpdateTransformedEffect(effect, frame);
}

void EffectGeneratorState::Emit(const ObjectRenderState &actor, uint32 particle_res)
{
    FUNCTION_MARKER(0x00000198, "G3L_24");
    const EffectGeneratorSettings &settings = EmitterSettings(actor.custom_data);
    const LevelResource &source = *level_res.Resource(actor.resource);
    uint32 model_idx = (uint32)(sint16)(source.model_count - 1);
    uint32 model = source.ModelEntry(model_idx);
    uint32 particle_model = level_res.Resource(particle_res)->ModelEntry(0);
    uint32 weight_a = game_random.Next() & 0xfff;
    uint32 random_b = game_random.Next();
    const LevelModel &mesh = level_res.Model(model);
    uint32 faces = level_res.Segment(mesh.segs).col;
    uint32 weight_b = random_b & 0xfff;
    if (faces == 0)
        return;
    uint32 random_face = game_random.Next();
    const CollisionArray &array = level_res.Collision(faces).faces;
    sint32 face_count = (sint32)array.count;
    sint32 dividend = (sint32)random_face;
    uint32 face_idx;
    if (face_count == 0)
        face_idx = random_face;
    else if (dividend == (-2147483647 - 1) && face_count == -1)
        face_idx = 0;
    else
        face_idx = (uint32)(dividend % face_count);
    const LevelCollisionFace &face = level_res.CollisionFace(array.records + face_idx * (uint32)sizeof(LevelCollisionFace));
    uint32 idx_a = (uint32)face.indices[0];
    uint32 idx_b = (uint32)face.indices[1];
    uint32 idx_c = (uint32)face.indices[2];
    SegmentMatrixSlot matrix = actor.matrices;
    if (matrix.Empty())
        return;
    if (weight_a + weight_b > 4096)
    {
        weight_a = 4096 - weight_a;
        weight_b = 4096 - weight_b;
    }
    if (idx_a >= mesh.vertex_count || idx_b >= mesh.vertex_count || idx_c >= mesh.vertex_count)
        abort();
    const ModelVertex *vertices = level_res.Vertices(mesh.vertices, mesh.vertex_count);
    const ModelVertex &a = vertices[idx_a];
    const ModelVertex &b = vertices[idx_b];
    const ModelVertex &c = vertices[idx_c];
    const sint16 origin[3] = {a.x, a.y, a.z};
    const sint16 ab[3] = {(sint16)(b.x - a.x), (sint16)(b.y - a.y), (sint16)(b.z - a.z)};
    const sint16 ac[3] = {(sint16)(c.x - a.x), (sint16)(c.y - a.y), (sint16)(c.z - a.z)};
    sint16 position[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 along_ab = ((sint32)ab[axis] * (sint32)weight_a) >> 12;
        sint32 along_ac = ((sint32)ac[axis] * (sint32)weight_b) >> 12;
        position[axis] = (sint16)(origin[axis] + along_ab + along_ac);
    }
    SVECTOR point = {position[0], position[1], position[2], 0};
    MATRIX *emitter_matrix = game_progress.frame_buffers.MatrixSpan(actor.matrices);
    SetRotMatrix(emitter_matrix);
    SetTransMatrix(emitter_matrix);
    VECTOR world;
    sint32 flag;
    RotTrans(&point, &world, &flag);
    uint16 particle_pos[3] = {(uint16)world.vx, (uint16)world.vy, (uint16)world.vz};
    uint32 normal_x = (uint32)((sint32)((uint32)ab[1] * ac[2] - (uint32)ab[2] * ac[1]) >> 12);
    uint32 normal_y = 0 - (uint32)((sint32)((uint32)ab[0] * ac[2] - (uint32)ab[2] * ac[0]) >> 12);
    uint32 normal_z = (uint32)((sint32)((uint32)ab[0] * ac[1] - (uint32)ab[1] * ac[0]) >> 12);
    sint16 components[3] = {(sint16)normal_x, (sint16)normal_y, (sint16)normal_z};
    sint32 abs_x = (sint16)normal_x;
    if (abs_x < 0)
        abs_x = -abs_x;
    sint32 abs_y = (sint16)normal_y;
    if (abs_y < 0)
        abs_y = -abs_y;
    sint32 abs_z = (sint16)normal_z;
    if (abs_z < 0)
        abs_z = -abs_z;
    if (abs_x > abs_y)
    {
        sint32 swap = abs_x;
        abs_x = abs_y;
        abs_y = swap;
    }
    if (abs_y > abs_z)
    {
        sint32 swap = abs_y;
        abs_y = abs_z;
        abs_z = swap;
    }
    if (abs_x > abs_y)
    {
        sint32 swap = abs_x;
        abs_x = abs_y;
        abs_y = swap;
    }
    sint32 mag = (30 * abs_z + 12 * abs_y + 9 * abs_x) >> 5;
    for (uint32 component = 0; component != 3; ++component)
    {
        sint32 normal = components[component];
        sint32 speed = settings.speed;
        sint32 product = normal * speed;
        uint32 scaled = mag == 0 ? (product < 0 ? 1 : 0xffffffff) : (uint32)(product / mag);
        components[component] = (sint16)scaled;
    }
    matrix = actor.matrices;
    SVECTOR local_vel = {components[0], components[1], components[2], 0};
    SVECTOR rotated_vel;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &local_vel, &rotated_vel);
    const uint16 velocity[3] = {(uint16)rotated_vel.vx, (uint16)rotated_vel.vy, (uint16)rotated_vel.vz};
    EffectState *effect;
    if (settings.mode == 0)
    {
        uint32 lifetime = (uint32)settings.lifetime;
        uint32 effect_data = level_res.Model(particle_model).faces;
        EffectSpawnArguments linear_particle = {0, EffectState::InitializeQuadParticle, EffectState::UpdateTransformedEffect, 0, lifetime};
        effect = game_progress.effect_pool.SpawnParticle(particle_model, effect_data, particle_pos, velocity, linear_particle);
    }
    else
    {
        uint32 lifetime = (uint32)settings.lifetime;
        uint32 effect_data = level_res.Model(particle_model).faces;
        EffectSpawnArguments oscillating_particle = {0, EffectState::InitializeQuadParticle, OscillateParticle, 0, lifetime};
        effect = game_progress.effect_pool.SpawnParticle(particle_model, effect_data, particle_pos, velocity, oscillating_particle);
        if (effect != 0)
        {
            EffectState &spawned_effect = *effect;
            spawned_effect.parameters[0] = settings.step;
            spawned_effect.parameters[2] = settings.amplitude;
        }
    }
    uint32 colors = level_res.Model(particle_model).tex_anim;
    if (colors != 0 && effect != 0)
    {
        EffectState &effect_state = *effect;
        effect_state.StartTextureAnimation(particle_model);
    }
}

void EffectGeneratorState::Update(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000750, "G3L_24");
    const EffectGeneratorSettings &settings = EmitterSettings(actor.custom_data);
    uint32 mode = settings.mode;
    if (mode >= 2 && trigger == 0)
        return;
    trigger = 0;
    sint32 rate = settings.rate;
    sint32 increment = (rate * 4096) / 30;
    if (rate < 30)
    {
        sint32 random = (sint32)game_random.Next();
        if (random % 4096 < increment)
        {
            uint32 particle_res = resource;
            if (particle_res != 0)
                Emit(actor, particle_res);
        }
    }
    else
    {
        uint32 old_phase = phase;
        uint32 advanced_phase = old_phase + (uint32)increment;
        next_phase = advanced_phase;
        sint32 count = (sint32)advanced_phase >> 12;
        count -= (sint32)old_phase >> 12;
        for (sint32 emitted = 0; emitted < count; ++emitted)
        {
            uint32 particle_res = resource;
            if (particle_res != 0)
                Emit(actor, particle_res);
        }
        phase = next_phase;
    }
    if ((settings.flags & 0x80) == 0)
        return;
    uint32 handle = sound_handle;
    if (handle != 0)
    {
        if (audio_state.FindQueuedEffectHandle(handle) == 0)
        {
            uint32 sound_id = sound;
            uint32 playback_pitch = (uint32)pitch;
            uint32 playback_volume = (uint32)volume;
            handle = actor.PlaySpatialSound(sound_id, playback_pitch, playback_volume, (uint32)radius);
            sound_handle = handle;
        }
        else
        {
            handle = sound_handle;
            if (audio_state.IsEffectHandlePlaying(handle) != 0)
            {
                uint32 sound_radius = (uint32)radius;
                uint32 playback_pitch = (uint32)pitch;
                uint32 playback_volume = (uint32)volume;
                handle = sound_handle;
                if (actor.UpdateSpatialSound(handle, playback_pitch, playback_volume, sound_radius) == 0)
                {
                    handle = sound_handle;
                    audio_state.StopEffect(handle);
                    sound_handle = 0;
                }
            }
        }
    }
    else
    {
        if (retry_timer != 0)
            --retry_timer;
        else
        {
            LevelPlacement *intro = actor.placement;
            if ((LevelPlacement::Checked(intro).flags & 0x80) != 0)
                return;
            uint32 sound_id = sound;
            uint32 playback_pitch = (uint32)pitch;
            uint32 playback_volume = (uint32)volume;
            handle = actor.PlaySpatialSound(sound_id, playback_pitch, playback_volume, (uint32)radius);
            sound_handle = handle;
            if (handle == 0)
                retry_timer = retry_delay;
        }
    }
}

void EffectGeneratorState::Trigger(uint32 payload)
{
    FUNCTION_MARKER(0x000009b8, "G3L_24");
    if (payload == 0)
        trigger = 1;
}
