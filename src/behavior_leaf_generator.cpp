#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"

struct LeafEffectState
{
    static uint32 InitializeParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments);
    static uint32 UpdateParticle(EffectState &effect, uint32 guest_stack);

    uint32 scale;
    uint32 phase;
};

static LeafEffectState leaf_effect = {2, 0};

uint32 LeafGeneratorState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_74");
    switch (message)
    {
        case 1:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.leaf_generator.Initialize(slot.state.render);
            return 1;
        }
        case 2:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.leaf_generator.Update(slot.state.render);
            return 1;
        }
        case 3:
        {
            ObjectSlot &slot = ObjectSlot::Checked(event_slot);
            slot.state.behavior.leaf_generator.RecordContact(slot);
            return 1;
        }
        default:
            return 0;
    }
}

void LeafGeneratorState::Initialize(const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000088, "G3L_74");
    static const uint8 default_name[] = "leaffx__";
    uint32 name = actor.custom_data;
    uint32 defaults = level_res.Resource(actor.resource)->custom_data;
    if (!name)
        name = defaults;
    const uint8 *effect_name = name ? level_res.Name(name) : default_name;
    resource = level_res.FindByName(effect_name);
    cooldown = (game_random.Next() & 15) + 1;
}

uint32 LeafEffectState::InitializeParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments)
{
    FUNCTION_MARKER(0x0000011c, "G3L_74");
    const uint16 *position = arguments.position;
    const ModelFace &face = *arguments.face;
    uint32 x = position[0];
    uint32 first_idx = face.indices[0];
    uint32 second_idx = face.indices[1];
    uint32 origin_idx = face.indices[2];
    const ModelVertex *vertices = arguments.vertices;
    effect.position[0] = (uint16)x;
    effect.position[1] = (uint16)(position[1]);
    effect.position[2] = (uint16)(position[2]);
    const ModelVertex &origin = vertices[origin_idx];
    uint32 factor = leaf_effect.scale;
    for (uint32 i = 0; i < 2; ++i)
    {
        const ModelVertex &vertex = vertices[i == 0 ? first_idx : second_idx];
        effect.vertices[i].coord[0] = (uint16)(((uint32)vertex.x - (uint32)origin.x) * factor);
        effect.vertices[i].coord[1] = (uint16)(((uint32)vertex.y - (uint32)origin.y) * factor);
        effect.vertices[i].coord[2] = (uint16)(((uint32)vertex.z - (uint32)origin.z) * factor);
    }
    uint32 lifetime = (uint16)arguments.lifetime;
    effect.vertices[2].coord[0] = 0;
    effect.vertices[2].coord[1] = 0;
    effect.vertices[2].coord[2] = 0;
    uint32 color;
    if ((face.flags & 2) != 0)
    {
        effect.flags = effect.flags | 1;
        effect.base_tex = &level_res.ModelTexture(face.material);
        color = (effect.base_tex->color & 0x03ffffff) | 0x24000000;
    }
    else
    {
        effect.flags = effect.flags & 0xfffffffe;
        color = (face.material & 0x03ffffff) | 0x20000000;
    }
    effect.color_command = color;
    uint32 vertical = (uint16)leaf_effect.phase;
    uint32 phase = leaf_effect.phase;
    effect.update = callback;
    effect.transform = storage;
    effect.motion.velocity[0] = 0;
    effect.motion.velocity[1] = 0;
    effect.motion.velocity[2] = 0;
    effect.motion.acceleration[0] = 0;
    effect.motion.acceleration[1] = 0;
    effect.lifetime_or_height = (uint16)lifetime;
    effect.motion.acceleration[2] = (uint16)(vertical - 2);
    leaf_effect.phase = phase ^ 1;
    uint32 random = game_random.Next();
    effect.parameters[0] = (uint16)((random & 63) - 16);
    random = game_random.Next();
    effect.parameters[1] = (uint16)((random & 63) - 16);
    random = game_random.Next();
    effect.parameters[2] = (uint16)((random & 63) - 16);
    SetIdentityRotation(effect.transform->matrix);
    random = game_random.Next();
    RotateMatrixRowsX(random & 0xfff, effect.transform->matrix);
    random = game_random.Next();
    RotateMatrixRowsY(random & 0xfff, effect.transform->matrix);
    random = game_random.Next();
    return RotateMatrixRowsZ(random & 0xfff, effect.transform->matrix);
}

uint32 LeafEffectState::UpdateParticle(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000378, "G3L_74");
    EffectState::UpdateParticleLifetime(effect, guest_stack);
    uint32 angle = (uint32)(sint16)effect.parameters[0];
    RotateMatrixRowsX(angle, effect.transform->matrix);
    angle = (uint32)(sint16)effect.parameters[1];
    RotateMatrixRowsY(angle, effect.transform->matrix);
    angle = (uint32)(sint16)effect.parameters[2];
    return RotateMatrixRowsZ(angle, effect.transform->matrix);
}

void LeafGeneratorState::Emit() const
{
    FUNCTION_MARKER(0x000003cc, "G3L_74");
    uint32 leaf_res = resource;
    if (leaf_res == 0)
        return;
    uint32 leaf_model = level_res.Resource(leaf_res)->ModelEntry(0);
    uint32 random = game_random.Next();
    leaf_effect.scale = (random & 3) + 2;
    uint32 faces = level_res.Model(leaf_model).faces;
    EffectSpawnArguments leaf_particle = {0, LeafEffectState::InitializeParticle, LeafEffectState::UpdateParticle, 0, 40};
    uint16 particle_pos[3] = {point[0], point[1], point[2]};
    game_progress.effect_pool.SpawnParticle(leaf_model, faces + 0xc, particle_pos, 0, leaf_particle);
}

void LeafGeneratorState::Update(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x0000046c, "G3L_74");
    uint32 emitter_res = actor.resource;
    uint32 anims = level_res.Resource(emitter_res)->anims;
    if (anims != 0)
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    if (contact != 0)
    {
        if (prev_contact == 0)
        {
            for (uint32 index = 0; index < 5; ++index)
            {
                Emit();
            }
        }
        else
        {
            bool moved = previous[0] != point[0] || previous[1] != point[1] || previous[2] != point[2];
            if (moved)
            {
                uint32 ticks_left = cooldown - 1;
                cooldown = ticks_left;
                if ((sint32)ticks_left < 0)
                {
                    Emit();
                    uint32 random = game_random.Next();
                    cooldown = (random & 15) + 1;
                }
            }
        }
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        previous[i] = point[i];
    }
    prev_contact = contact;
    contact = 0;
}

void LeafGeneratorState::RecordContact(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00000598, "G3L_74");
    ContactPacket &event_packet = slot.contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    ContactParticipant other = event_packet.other;
    if (!other.Matches(player))
        return;
    sint32 kind = (sint32)event_packet.other_kind;
    if (kind == 4)
    {
        point[0] = (uint16)event_packet.point.vx;
        point[1] = (uint16)event_packet.point.vy;
        uint32 z = (uint32)(uint16)event_packet.point.vz;
        contact = 1;
        point[2] = (uint16)z;
        return;
    }
    if (kind != 1)
        return;
    sint32 prim_kind = (sint32)event_packet.kind;
    if (prim_kind == 2)
    {
        contact = 1;
        return;
    }
    uint32 primitive;
    uint32 type;
    if (prim_kind == 1)
    {
        primitive = event_packet.primitive;
        type = level_res.ContactSphere(primitive).id;
    }
    else if (prim_kind == 5)
    {
        primitive = event_packet.primitive;
        type = level_res.CollisionBoxes(primitive, 1)->id;
    }
    else
        return;
    if (type - 7 >= 3)
        return;
    const MATRIX *matrix = col_state.contact_matrix;
    SetRotMatrix(const_cast<MATRIX *>(matrix));
    SetTransMatrix(const_cast<MATRIX *>(matrix));
    VECTOR world_point;
    sint32 flags;
    RotTrans(&col_state.contact_point, &world_point, &flags);
    point[0] = (uint16)world_point.vx;
    point[1] = (uint16)world_point.vy;
    contact = 1;
    point[2] = (uint16)world_point.vz;
}
