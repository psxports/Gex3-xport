#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "level_resources.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 EffectState::InitializeBillboardFragment(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x80017680, "SLUS_008.06");
    const uint16 *position = arguments.position;
    const ModelFace &face = *arguments.face;
    uint32 value = position[0];
    effect.position[0] = (uint16)value;
    value = position[1];
    effect.position[1] = (uint16)value;
    value = position[2];
    effect.position[2] = (uint16)value;
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        effect.vertices[corner].SetPosition(arguments.vertices[face.indices[corner]]);
    }
    uint32 face_flags = face.flags;
    const uint16 *velocity = arguments.velocity;
    const uint16 *acceleration = arguments.acceleration;
    uint32 lifetime = (uint16)arguments.lifetime;
    uint32 color;
    if ((face_flags & 2) != 0)
    {
        uint32 flags = effect.flags;
        effect.flags = flags | 1;
        effect.base_tex = &level_res.ModelTexture(face.material);
        color = (effect.base_tex->color & 0x03ffffff) | 0x24000000;
    }
    else
    {
        uint32 flags = effect.flags;
        effect.flags = flags & 0xfffffffe;
        color = (face.material & 0x03ffffff) | 0x20000000;
    }
    effect.color_command = color;
    effect.update = callback;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        value = velocity[axis];
        effect.motion.velocity[axis] = (uint16)value;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        value = acceleration[axis];
        effect.motion.acceleration[axis] = (uint16)value;
    }
    EffectOrigin(effect.position).BuildBillboardMatrix(storage->matrix, game_progress.camera_aim.position.component, 0);
    uint32 result = effect.position[2];
    value = effect.motion.velocity[2];
    effect.lifetime_or_height = (uint16)lifetime;
    effect.parameters[2] = 0;
    effect.transform = storage;
    effect.parameters[0] = (uint16)result;
    effect.parameters[1] = (uint16)value;
    return result;
}

uint32 EffectState::UpdateFaceFragment(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001785c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    sint32 position = (sint16)effect.position[2];
    sint32 limit = (sint16)effect.motion.velocity[2];
    sint32 previous = (sint16)effect.parameters[0];
    if (previous >= position + limit)
    {
        sint32 phase = (sint8)effect.parameters[2];
        uint32 raw_phase = (uint8)effect.parameters[2];
        if (phase == 0 || phase == 1 || phase == 2)
        {
            uint32 value = effect.parameters[1];
            effect.parameters[2] = (uint16)((uint32)(sint8)(raw_phase + 1));
            value -= phase == 2 ? 10 : 15;
            effect.motion.velocity[2] = (uint16)value;
            effect.parameters[1] = (uint16)value;
        }
    }
    uint32 vertex_x = effect.vertices[0].coord[0];
    uint32 vertex_z = effect.vertices[0].coord[2];
    effect.vertices[0].coord[0] = (uint16)(vertex_x - 1);
    vertex_x = effect.vertices[1].coord[0];
    effect.vertices[0].coord[2] = (uint16)(vertex_z + 3);
    vertex_z = effect.vertices[1].coord[2];
    effect.vertices[1].coord[0] = (uint16)(vertex_x - 1);
    vertex_x = effect.vertices[2].coord[0];
    effect.vertices[1].coord[2] = (uint16)(vertex_z - 1);
    vertex_z = effect.vertices[2].coord[2];
    effect.vertices[2].coord[0] = (uint16)(vertex_x + 3);
    effect.vertices[2].coord[2] = (uint16)(vertex_z - 1);
    return EffectState::UpdateTransformedEffect(effect, frame);
}

uint32 ObjectRenderState::TransformFragmentOffset(uint32 x, uint32 y, uint32 z, uint16 (&output)[3]) const
{
    FUNCTION_MARKER(0x80038b74, "SLUS_008.06");
    MATRIX local;
    const MATRIX *orientation;
    if (!this->matrices.Empty())
        orientation = game_progress.frame_buffers.MatrixSpan(this->matrices);
    else
    {
        BuildRotationMatrix(this->pose.angles.euler.x, this->pose.angles.euler.y, this->pose.angles.euler.z, local);
        orientation = &local;
    }
    x = (uint32)(sint32)(sint16)x;
    uint32 coefficient = (uint32)orientation->m[0][0];
    uint32 product_00 = x * coefficient;
    y = (uint32)(sint32)(sint16)y;
    coefficient = (uint32)orientation->m[0][1];
    uint32 product_01 = y * coefficient;
    z = (uint32)(sint32)(sint16)z;
    coefficient = (uint32)orientation->m[0][2];
    uint32 product_02 = z * coefficient;
    coefficient = (uint32)orientation->m[1][0];
    uint32 product_10 = x * coefficient;
    coefficient = (uint32)orientation->m[1][1];
    uint32 product_11 = y * coefficient;
    coefficient = (uint32)orientation->m[1][2];
    uint32 product_12 = z * coefficient;
    coefficient = (uint32)orientation->m[2][0];
    uint32 product_20 = x * coefficient;
    coefficient = (uint32)orientation->m[2][1];
    uint32 product_21 = y * coefficient;
    coefficient = (uint32)orientation->m[2][2];
    uint32 product_22 = z * coefficient;
    uint32 row_x = (uint32)((sint32)product_00 >> 12) + (uint32)((sint32)product_01 >> 12) + (uint32)((sint32)product_02 >> 12);
    uint32 row_y = (uint32)((sint32)product_10 >> 12) + (uint32)((sint32)product_11 >> 12) + (uint32)((sint32)product_12 >> 12);
    uint32 row_z = (uint32)((sint32)product_20 >> 12) + (uint32)((sint32)product_21 >> 12) + (uint32)((sint32)product_22 >> 12);
    uint32 position = (uint16)this->pose.pos.xyz.x;
    output[0] = (uint16)(row_x + position);
    row_y = (uint16)row_y;
    position = (uint16)this->pose.pos.xyz.y;
    output[1] = (uint16)(row_y + position);
    row_z = (uint16)row_z;
    position = (uint16)this->pose.pos.xyz.z;
    uint32 result = row_z + position;
    output[2] = (uint16)(result);
    return result;
}

struct FragmentBurstCommand
{
    uint32 opcode;
    uint8 quantity;
    uint8 radius;
    uint16 reserved_06;
    uint8 flags;
    uint8 lifetime;
    uint16 reserved_0a;
    uint32 resource;
};

uint32 ObjectSlot::SpawnFragmentBurst(uint32 command)
{
    FUNCTION_MARKER(0x80017958, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    const FragmentBurstCommand &args = ScriptCommand<FragmentBurstCommand>(command);
    uint32 resource = args.resource;
    uint32 face = 0;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    uint32 quantity = args.quantity;
    const LevelModel &mesh = level_res.Model(model);
    sint32 kind = mesh.face_count;
    if (kind == 1)
        face = mesh.faces;
    bool rotated = actor.pose.angles.euler.x != 0 || actor.pose.angles.euler.y != 0;
    if (!rotated && actor.placement != 0)
    {
        const LevelPlacement &placement = LevelPlacement::Checked(actor.placement);
        rotated = placement.rotation[0] != 0 || placement.rotation[1] != 0;
    }
    uint32 radius = args.radius;
    if (radius == 0)
        radius = 60;
    uint32 lifetime = args.lifetime;
    if (lifetime == 0)
        lifetime = 25;
    uint32 index = 0;
    if (quantity == 0)
        return 4;
    do
    {
        uint32 random = game_random.Next();
        uint32 angle = (uint32)(sint16)((sint32)random % 4096);
        uint32 sample = game_random.Next();
        uint32 cosine = FixedCosine(angle);
        uint16 velocity[3];
        uint32 remainder = (uint32)((sint32)sample % (sint32)radius);
        uint32 product = remainder * cosine;
        velocity[0] = (uint16)((sint32)product >> 12);
        sample = game_random.Next();
        uint32 sine = FixedSine(angle);
        remainder = (uint32)((sint32)sample % (sint32)radius);
        product = remainder * sine;
        velocity[1] = (uint16)((sint32)product >> 12);
        sample = game_random.Next();
        remainder = (uint32)((sint32)sample % (sint32)radius);
        uint32 height = remainder + 25;
        velocity[2] = (uint16)(height);
        if (rotated != 0)
        {
            uint32 x = (uint32)(sint16)velocity[0];
            uint32 y = (uint32)(sint16)velocity[1];
            uint16 transformed[3];
            actor.TransformFragmentOffset(x, y, height, transformed);
            uint32 output_x = transformed[0];
            uint32 pos_x = (uint16)actor.pose.pos.xyz.x;
            uint32 output_y = transformed[1];
            uint32 delta_x = output_x - pos_x;
            uint32 pos_y = (uint16)actor.pose.pos.xyz.y;
            uint32 delta_y = output_y - pos_y;
            uint32 output_z = transformed[2];
            uint32 pos_z = (uint16)actor.pose.pos.xyz.z;
            velocity[0] = (uint16)(delta_x);
            velocity[1] = (uint16)(delta_y);
            uint32 delta_z = output_z - pos_z;
            velocity[2] = (uint16)(delta_z);
        }
        static const uint16 acceleration[3] = {0, 0xffff, 0xfffb};
        kind = mesh.face_count;
        if (kind >= 2)
        {
            random = game_random.Next();
            sint32 count = mesh.face_count;
            remainder = count == 0 ? random : (uint32)((sint64)(sint32)random % (sint64)count);
            uint32 sel = (uint32)(sint16)remainder;
            uint32 faces = mesh.faces;
            face = faces + sel * 12;
        }
        EffectSpawnArguments spawn_arguments_3 = {acceleration, EffectState::InitializeBillboardFragment, EffectState::UpdateFaceFragment, 0, lifetime};
        uint16 particle_pos[3];
        particle_pos[0] = (uint16)actor.pose.pos.xyz.x;
        particle_pos[1] = (uint16)actor.pose.pos.xyz.y;
        particle_pos[2] = (uint16)actor.pose.pos.xyz.z;
        EffectState *effect = game_progress.effect_pool.SpawnParticle(model, face, particle_pos, velocity, spawn_arguments_3);
        if (effect != 0)
        {
            if ((args.flags & 8) != 0)
                effect->RandomizeRotation();
            EffectState &effect_state = *effect;
            uint32 material = effect_state.base_tex ? level_res.Faces(face, 1)->material : 0;
            const TextureTrack *track = mesh.FindTextureTrack(material);
            if (track != 0)
            {
                effect_state.flags |= 4;
                effect_state.animated_tex = effect_state.Texture();
                effect_state.anim_track = track;
                random = game_random.Next();
                effect_state.anim_tick = (uint16)random;
            }
            uint32 flags = args.flags;
            if ((flags & 1) != 0)
                effect->parameters[2] = 0xffff;
            else if ((flags & 2) != 0)
            {
                uint32 value = args.radius;
                effect->parameters[0] = (uint16)value;
            }
        }
        ++index;
    } while ((sint32)(sint16)index < (sint32)quantity);
    return 4;
}
