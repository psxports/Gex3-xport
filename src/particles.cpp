#include "xport.h"
#include "psx.h"
#include "game_functions.h"

EffectState *EffectPool::SpawnParticleWithStorage(uint32 owner, uint32 data, const uint16 position[3], const uint16 *velocity, const EffectSpawnArguments &arguments)
{
    FUNCTION_MARKER(0x8004242c, "SLUS_008.06");
    EffectTransform *storage = arguments.storage;
    NativeEffectInitializer initializer = arguments.initializer;
    EffectUpdateHandler callback = arguments.callback;
    uint32 lifetime = arguments.lifetime;
    uint32 vertex_table = level_res.Model(owner).vertices;
    if (storage == 0)
    {
        storage = this->AllocateTransform();
        if (storage == 0)
            return 0;
    }
    EffectState *effect = this->AllocateEffect();
    if (effect == 0)
        return 0;
    const ModelFace *face = level_res.Faces(data, 1);
    uint32 count = 4;
    if (initializer != EffectState::InitializeQuadParticle)
    {
        count = face->indices[0] + 1;
        for (uint32 i = 1; i < 3; ++i)
        {
            if (face->indices[i] >= count)
                count = face->indices[i] + 1;
        }
    }
    const ModelVertex *vertices = level_res.Vertices(vertex_table, count);
    EffectInitializeArguments initialize = {face, vertices, position, velocity, arguments.acceleration, (uint32)(sint32)(sint16)lifetime};
    if (initializer != 0)
        initializer(*effect, callback, storage, initialize);
    else
        EffectState::InitializeTriangleParticle(*effect, callback, storage, initialize);
    this->Activate(*effect);
    return effect;
}

EffectState *EffectPool::SpawnParticle(uint32 desc, uint32 data, const uint16 position[3], const uint16 *velocity, const EffectSpawnArguments &arguments)
{
    FUNCTION_MARKER(0x8004257c, "SLUS_008.06");
    EffectSpawnArguments forwarded = arguments;
    forwarded.storage = 0;
    forwarded.lifetime = (uint32)(sint32)(sint16)arguments.lifetime;
    return this->SpawnParticleWithStorage(desc, data, position, velocity, forwarded);
}

void GameProgress::SpawnTransitionParticles(uint32 count, uint32 vertical_range, const uint16 center[3], uint32 horizontal_range)
{
    FUNCTION_MARKER(0x800258D0, "SLUS_008.06");
    EffectTransform *context = game_progress.effect_pool.AllocateTransform();
    uint32 desc = named_res.Get(ResourceIntrofx);
    if (desc == 0 || context == 0 || (sint32)count <= 0)
        return;
    uint32 diameter = vertical_range << 1;
    uint32 index = 0;
    do
    {
        uint32 random = game_random.Next();
        uint32 horizontal_diameter = horizontal_range << 1;
        uint32 remainder = horizontal_diameter == 0 ? random : (uint32)((sint32)random % (sint32)horizontal_diameter);
        uint32 height_offset = remainder - horizontal_range;
        uint32 displacement[3];
        uint32 mag;
        do
        {
            for (uint32 component = 0; component != 3; ++component)
            {
                random = game_random.Next();
                remainder = diameter == 0 ? random : (uint32)((sint32)random % (sint32)diameter);
                displacement[component] = remainder - vertical_range;
            }
            mag = ApproximateDisplacementLength(displacement);
        } while (mag == 0);
        uint32 x = displacement[0];
        uint32 y = displacement[1];
        uint32 z = displacement[2];
        uint32 numerators[8];
        numerators[0] = (0u - x) << 9;
        numerators[1] = (0u - y) << 9;
        numerators[2] = (0u - z) << 9;
        numerators[3] = ((0u - y) * 5) << 10;
        numerators[4] = (x * 5) << 10;
        numerators[5] = x * vertical_range;
        numerators[6] = y * vertical_range;
        numerators[7] = z * vertical_range;
        uint32 quotients[8];
        for (uint32 component = 0; component != 8; ++component)
        {
            uint32 numerator = numerators[component];
            quotients[component] = numerator == 0x80000000 && mag == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)mag);
        }
        const uint16 velocity[3] = {(uint16)quotients[3], (uint16)quotients[4], 0};
        const uint16 acceleration[3] = {(uint16)quotients[0], (uint16)quotients[1], (uint16)quotients[2]};
        uint16 particle_pos[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            particle_pos[axis] = (uint16)(center[axis] + (uint16)quotients[axis + 5]);
        }
        desc = named_res.Get(ResourceIntrofx);
        uint32 owner = level_res.Resource(desc)->ModelEntry(0);
        EffectSpawnArguments arguments = {acceleration, EffectState::InitializeQuadParticle, EffectState::UpdateTransitionParticle, context, 30};
        uint32 data = level_res.Model(owner).faces;
        EffectState *effect = game_progress.effect_pool.SpawnParticleWithStorage(owner, data, particle_pos, velocity, arguments);
        if (effect != 0)
        {
            EffectState &spawned_effect = *effect;
            spawned_effect.parameters[0] = (uint16)center[0];
            spawned_effect.parameters[1] = (uint16)center[1];
            spawned_effect.parameters[2] = (uint16)(center[2] + height_offset);
        }
        ++index;
    } while ((sint32)index < (sint32)count);
}

uint32 EffectState::UpdateTransitionParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80025644, "SLUS_008.06");
    sint32 lifetime = (sint16)effect.lifetime_or_height;
    uint32 lifetime_bits = effect.lifetime_or_height;
    if (lifetime > 0)
    {
        effect.lifetime_or_height = (uint16)(lifetime_bits - 1);
        lifetime = (sint16)effect.lifetime_or_height;
    }
    if (lifetime == 0)
        return game_progress.effect_pool.ReleaseEffect(effect);
    uint32 displacement[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 position = (sint16)effect.position[axis];
        sint32 center = (sint16)effect.parameters[axis];
        displacement[axis] = (uint32)(position - center);
    }
    uint32 length = ApproximateDisplacementLength(displacement);
    if (length != 0)
    {
        uint32 x = displacement[0];
        uint32 numerator = (0 - x) << 9;
        uint32 correction_x = (uint32)((sint64)(sint32)numerator / (sint32)length);
        uint32 y = displacement[1];
        numerator = (0 - y) << 9;
        uint32 correction_y = (uint32)((sint64)(sint32)numerator / (sint32)length);
        uint32 velocity = effect.motion.velocity[0];
        effect.motion.velocity[0] = (uint16)(velocity + correction_x);
        velocity = effect.motion.velocity[1];
        uint32 correction = (uint16)correction_y;
        effect.motion.velocity[1] = (uint16)(velocity + correction);
        velocity = effect.motion.velocity[2];
        correction = 0;
        effect.motion.velocity[2] = (uint16)(velocity + correction);
    }
    uint32 vel_x = effect.motion.velocity[0];
    uint32 position = effect.position[0];
    uint32 vel_y = effect.motion.velocity[1];
    uint32 vel_z = effect.motion.velocity[2];
    uint32 step_x = (uint32)((sint32)(vel_x << 16) >> 24);
    uint32 step_y = (uint32)((sint32)(vel_y << 16) >> 24);
    uint32 step_z = (uint32)((sint32)(vel_z << 16) >> 24);
    effect.position[0] = (uint16)(position + step_x);
    position = effect.position[1];
    sint32 updated_x = (sint16)effect.position[0];
    effect.position[1] = (uint16)(position + step_y);
    position = effect.position[2];
    sint32 center_x = (sint16)effect.parameters[0];
    uint32 delta_x = (uint32)(updated_x - center_x);
    effect.position[2] = (uint16)(position + step_z);
    displacement[0] = delta_x;
    for (uint32 axis = 1; axis < 3; ++axis)
    {
        sint32 coord = (sint16)effect.position[axis];
        sint32 center = (sint16)effect.parameters[axis];
        displacement[axis] = (uint32)(coord - center);
    }
    length = ApproximateDisplacementLength(displacement);
    if (length != 0)
    {
        uint32 correction[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = displacement[axis];
            uint32 numerator = (component - (component << 4)) << 1;
            correction[axis] = (uint32)((sint64)(sint32)numerator / (sint32)length);
        }
        position = effect.position[0];
        effect.position[0] = (uint16)(position + correction[0]);
        position = effect.position[1];
        uint32 half = (uint16)correction[1];
        effect.position[1] = (uint16)(position + half);
        position = effect.position[2];
        half = (uint16)correction[2];
        effect.position[2] = (uint16)(position + half);
    }
    if ((effect.flags & 4) != 0)
        effect.AdvanceTexture();
    return EffectOrigin(effect.position).BuildBillboardMatrix(effect.transform->matrix, game_progress.camera_aim.position.component, 0);
}

uint32 EffectState::InitializeTriangleParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x80042230, "SLUS_008.06");
    const uint16 *position = arguments.position;
    const ModelFace &face = *arguments.face;
    uint32 x = position[0];
    effect.position[0] = (uint16)x;
    effect.position[1] = (uint16)(position[1]);
    effect.position[2] = (uint16)(position[2]);
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        effect.vertices[corner].SetPosition(arguments.vertices[face.indices[corner]]);
    }
    uint32 attributes = face.flags;
    const uint16 *velocity = arguments.velocity;
    const uint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    uint32 color;
    if ((attributes & 2) != 0)
    {
        effect.flags = effect.flags | 1;
        effect.base_tex = &level_res.ModelTexture(face.material);
        color = (effect.base_tex->color & 0x03ffffffu) | 0x24000000u;
    }
    else
    {
        effect.flags = effect.flags & 0xfffffffeu;
        color = (face.material & 0x03ffffffu) | 0x20000000u;
    }
    effect.color_command = color;
    effect.update = callback != 0 ? callback : EffectState::UpdateTransformedEffect;
    effect.transform = storage;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = velocity != 0 ? velocity[axis] : 0;
        effect.motion.velocity[axis] = (uint16)value;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = acceleration != 0 ? acceleration[axis] : 0;
        effect.motion.acceleration[axis] = (uint16)value;
    }
    uint32 result = EffectOrigin(effect.position).BuildBillboardMatrix(storage->matrix, game_progress.camera_aim.position.component, 0);
    effect.lifetime_or_height = (uint16)lifetime;
    return result;
}

uint32 EffectState::AdvanceMotion()
{
    FUNCTION_MARKER(0x80044b60, "SLUS_008.06");
    uint32 vel_x = this->motion.velocity[0];
    uint32 acceleration_x = this->motion.acceleration[0];
    uint32 vel_y = this->motion.velocity[1];
    uint32 acceleration_y = this->motion.acceleration[1];
    this->motion.velocity[0] = (uint16)(vel_x + acceleration_x);
    uint32 vel_z = this->motion.velocity[2];
    uint32 acceleration_z = this->motion.acceleration[2];
    this->motion.velocity[1] = (uint16)(vel_y + acceleration_y);
    uint32 x = this->position[0];
    vel_x = this->motion.velocity[0];
    this->motion.velocity[2] = (uint16)(vel_z + acceleration_z);
    uint32 y = this->position[1];
    vel_y = this->motion.velocity[1];
    this->position[0] = (uint16)(x + vel_x);
    uint32 z = this->position[2];
    vel_z = this->motion.velocity[2];
    uint32 result = y + vel_y;
    this->position[1] = (uint16)result;
    this->position[2] = (uint16)(z + vel_z);
    return result;
}

uint32 EffectState::InitializeQuadParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x80044bc4, "SLUS_008.06");
    const ModelVertex *vertices = arguments.vertices;
    const ModelFace &face = *arguments.face;
    const uint16 *position = arguments.position;
    const uint16 *velocity = arguments.velocity;
    const uint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    SetIdentityRotation(storage->matrix);
    uint32 coord = position[0];
    uint32 flags = effect.flags;
    effect.position[0] = (uint16)coord;
    effect.position[1] = (uint16)(position[1]);
    effect.position[2] = (uint16)(position[2]);
    effect.vertices[0].SetPosition(vertices[0]);
    effect.vertices[1].SetPosition(vertices[1]);
    effect.vertices[2].SetPosition(vertices[3]);
    effect.vertices[3].SetPosition(vertices[2]);
    effect.flags = flags | 8;
    uint32 color;
    if ((face.flags & 2) != 0)
    {
        effect.flags = flags | 9;
        effect.base_tex = &level_res.ModelTexture(face.material);
        color = (effect.base_tex->color & 0x03ffffffu) | 0x2c000000u;
    }
    else
    {
        effect.flags = (flags | 8) & 0xfffffffeu;
        color = (face.material & 0x03ffffffu) | 0x28000000u;
    }
    effect.color_command = color;
    effect.update = callback != 0 ? callback : EffectState::UpdateParticleLifetime;
    effect.transform = storage;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = velocity != 0 ? velocity[axis] : 0;
        effect.motion.velocity[axis] = (uint16)value;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = acceleration != 0 ? acceleration[axis] : 0;
        effect.motion.acceleration[axis] = (uint16)value;
    }
    flags = effect.flags;
    uint32 result = flags | 0x4000;
    effect.lifetime_or_height = (uint16)lifetime;
    effect.flags = result;
    return result;
}
