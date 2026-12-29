#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 BreakableBlockState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_47");
    uint32 frame = guest_stack - 0x18;
    uint32 index = message - 1;
    if (index >= 12)
        return 0;
    switch (index)
    {
        case 11:
            LevelPlacement::Checked(event_data.placement).SaveBlockPosition();
            return 1;
        case 10:
            LevelPlacement::RestoreBlockPositions();
            return 1;
        case 0:
            ObjectSlot::Checked(event_slot).BreakableBlockInitialize();
            return 1;
        case 1:
            ObjectSlot::Checked(event_slot).BreakableBlockUpdate(game, frame);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).BreakableBlockCollide(game, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).BreakableBlockPersist();
            return 1;
        case 7:
            ObjectSlot::Checked(event_slot).BreakableBlockDamage(event_data.damage, frame);
            return 1;
        case 8:
            ApplyCommand(event_slot, event_data.value);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::BreakableBlockPersist()
{
    FUNCTION_MARKER(0x000000d4, "G3L_47");
    ObjectRenderState &actor = this->state.render;
    BreakableBlockState &actor_state = this->state.behavior.block;
    if (actor_state.falling != 0)
        actor.pose.pos.xyz.z = actor_state.floor_height;
    LevelPlacement &placement = LevelPlacement::Checked(actor.placement);
    memcpy(placement.position, actor.pose.pos.component, sizeof(actor.pose.pos.component));
}

void ObjectSlot::BreakableBlockInitialize()
{
    FUNCTION_MARKER(0x00000118, "G3L_47");
    BreakableBlockState &actor_state = this->state.behavior.block;
    actor_state.breakable = 1;
    actor_state.collectibles = 1;
    ObjectRenderState &actor = this->state.render;
    uint32 commands = actor.custom_data;
    if (commands == 0)
        commands = actor.private_data;
    if (commands != 0)
    {
        if (game_progress.FindPropertyValue(commands, (const uint8 *)"unbrkble"))
            actor_state.breakable = 0;
        else
        {
            uint32 count;
            if (game_progress.FindPropertyValue(commands, (const uint8 *)"numcoll_", &count))
                actor_state.collectibles = (sint16)count;
        }
    }
    LevelPlacement *placement = actor.placement;
    if (placement == 0)
        return;
    const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
    if (list == 0)
        return;
    const PlacementGroup &grp = PlacementGroup::Checked(list);
    sint32 count = (sint32)grp.count;
    LevelPlacement *previous = 0;
    for (sint32 index = 0; index < count; ++index)
    {
        LevelPlacement *current = grp.members[index];
        placement = actor.placement;
        if (current == placement)
        {
            if (previous != 0)
            {
                uint32 height = previous->position[2];
                uint32 z = (uint16)actor.pose.pos.xyz.z;
                actor_state.drop_distance = (sint16)(height - z);
            }
            return;
        }
        previous = current;
    }
}

void ObjectSlot::BreakableBlockUpdate(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000234, "G3L_47");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    BreakableBlockState &actor_state = this->state.behavior.block;
    if (actor_state.falling != 0)
    {
        uint32 velocity = (uint16)actor_state.velocity - 10;
        actor_state.velocity = (sint16)velocity;
        uint32 height = (uint16)actor.pose.pos.xyz.z + velocity;
        actor.pose.pos.xyz.z = (sint16)height;
        sint32 floor = actor_state.floor_height;
        uint32 floor_bits = (uint16)actor_state.floor_height;
        if ((sint16)height < floor)
        {
            if (actor_state.bounces == 0)
            {
                actor.pose.pos.xyz.z = (sint16)(floor_bits - 1);
                sint32 cur_vel = actor_state.velocity;
                uint32 bounces = (uint16)actor_state.bounces;
                actor_state.bounces = (sint16)(bounces + 1);
                actor_state.velocity = (sint16)((-cur_vel) / 3);
            }
            else
            {
                actor.pose.pos.xyz.z = (sint16)floor_bits;
                actor_state.velocity = 0;
                actor_state.falling = 0;
            }
        }
    }
    else
    {
        sint32 timer = actor_state.removal_timer;
        uint32 timer_bits = (uint16)actor_state.removal_timer;
        if (timer != 0)
        {
            --timer_bits;
            actor_state.removal_timer = (sint16)timer_bits;
            if ((uint16)timer_bits == 0)
            {
                uint32 desc = actor.resource;
                if ((level_res.Resource(desc)->event_flags & 8) != 0)
                {
                    LevelPlacement *placement = actor.placement;
                    if (placement != 0 && placement->grp != 0)
                        this->BreakableBlockDropAbove(frame);
                }
                this->RequestRemoval();
            }
        }
    }
    if ((actor.flags & 0x80) != 0 && (actor_state.tex_flags & 1) != 0)
    {
        uint32 timer = actor_state.tick;
        sint32 period = actor_state.period;
        ++timer;
        actor_state.tick = (uint16)timer;
        if ((sint16)timer >= period)
        {
            uint32 table = actor_state.sequence;
            actor_state.tick = 0;
            uint32 texture;
            if (table != 0)
            {
                uint32 index = actor_state.tex_idx;
                ++index;
                actor_state.tex_idx = (uint16)index;
                uint32 offset = (uint32)(sint32)(sint16)index * 4;
                texture = (uint32)ScriptCommand<TextureSequenceEntry>(table + offset).frame;
                if ((sint32)texture < 0)
                {
                    actor_state.tex_idx = 0;
                    texture = (uint32)ScriptCommand<TextureSequenceEntry>(table).frame;
                }
            }
            else
            {
                uint32 current = actor.CurrentTextureFrame();
                sint32 next = (sint16)current;
                sint32 maximum = actor_state.last_tex;
                ++next;
                if (maximum < next)
                    next = actor_state.first_tex;
                texture = (uint32)next;
            }
            actor.SelectTextureFrame((uint32)(sint32)(sint16)texture);
        }
    }
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->flags & 0x2000) != 0)
        this->UpdatePlatformContact(game, frame);
}

uint32 ObjectSlot::BreakableBlockDropAbove(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000474, "G3L_47");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *placement = actor.placement;
    const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
    sint32 distance = this->state.behavior.block.drop_distance;
    uint32 distance_bits = (uint16)distance;
    if (distance == 0)
        return 0;
    sint32 count = (sint32)PlacementGroup::Checked(list).count;
    for (sint32 index = 0; index < count; ++index)
    {
        const PlacementGroup &grp = PlacementGroup::Checked(list);
        if ((uint32)index >= grp.count)
            abort();
        LevelPlacement *current = grp.members[index];
        placement = actor.placement;
        if (current == placement)
            return 0;
        ObjectSlot *other = LevelPlacement::Checked(current).object;
        if (other == 0)
            other = current->SpawnGroup(frame);
        if (other != 0)
        {
            ObjectEventHandler target = other->state.render.event_handler;
            ObjectEventHandler original_target = actor.event_handler;
            if (target.SameTarget(original_target))
            {
                uint32 x = (uint16)actor.pose.pos.xyz.x;
                uint32 px = LevelPlacement::Checked(current).position[0];
                uint32 py = LevelPlacement::Checked(current).position[1];
                sint32 dx = (sint16)(x - px);
                if (dx < 0)
                    dx = -dx;
                uint32 y = (uint16)actor.pose.pos.xyz.y;
                sint32 z = actor.pose.pos.xyz.z;
                sint32 dy = (sint16)(y - py);
                sint32 other_z = other->state.render.pose.pos.xyz.z;
                if (dy < 0)
                    dy = -dy;
                if (z < other_z && (sint16)dx < 256 && (sint16)dy < 256)
                {
                    BreakableBlockState &actor_state = other->state.behavior.block;
                    actor_state.falling = 1;
                    actor_state.bounces = 0;
                    actor_state.velocity = 0;
                    actor_state.floor_height = (sint16)((uint16)other_z - distance_bits);
                }
            }
        }
    }
    return 0;
}

void LevelPlacement::SaveBlockPosition() const
{
    FUNCTION_MARKER(0x000013c8, "G3L_47");
    this->SavePosition();
}

void LevelPlacement::RestoreBlockPositions()
{
    FUNCTION_MARKER(0x000013f8, "G3L_47");
    LevelPlacement::RestorePositions("brkblok_");
}

void EffectState::InitializeBlockFragment(EffectUpdateHandler callback, EffectTransform *storage, const ModelFace &polygon, const ModelVertex *points_src, uint32 lifetime)
{
    FUNCTION_MARKER(0x000005dc, "G3L_47");
    sint16 points[3][3];
    for (uint32 index = 0; index != 3; ++index)
    {
        const ModelVertex &point = points_src[polygon.indices[index]];
        points[index][0] = point.x;
        points[index][1] = point.y;
        points[index][2] = point.z;
    }
    sint32 x = points[0][0];
    sint32 v1_x = points[1][0];
    sint32 v2_x = points[2][0];
    sint32 center_x = (x + v1_x + v2_x) / 3;
    uint16 center[3];
    center[0] = (uint16)center_x;
    for (uint32 axis = 1; axis != 3; ++axis)
    {
        sint32 v0_coord = points[0][axis];
        sint32 v1_coord = points[1][axis];
        sint32 v2_coord = points[2][axis];
        center[axis] = (uint16)((v0_coord + v1_coord + v2_coord) / 3);
    }
    uint32 origin = (uint16)storage->matrix.t[0];
    this->position[0] = (uint16)(origin + (uint32)center_x);
    for (uint32 axis = 1; axis != 3; ++axis)
    {
        origin = (uint16)storage->matrix.t[axis];
        uint32 component = center[axis];
        this->position[axis] = (uint16)(origin + component);
    }
    for (uint32 vertex = 0; vertex != 3; ++vertex)
    {
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            uint32 coord = (uint16)points[vertex][axis];
            uint32 component = center[axis];
            this->vertices[vertex].coord[axis] = (uint16)(coord - component);
        }
    }
    uint32 textured = polygon.flags & 2;
    uint32 color;
    if (textured != 0)
    {
        this->flags = this->flags | 1;
        this->base_tex = &level_res.ModelTexture(polygon.material);
        color = (this->base_tex->color & 0x03ffffff) | 0x24000000;
    }
    else
    {
        this->flags = this->flags & 0xfffffffe;
        color = (polygon.material & 0x03ffffff) | 0x20000000;
    }
    this->color_command = color;
    this->update = callback;
    this->transform = storage;
    sint32 signed_center = (sint16)center[0];
    this->motion.velocity[0] = (uint16)((uint32)((-signed_center) >> 1));
    signed_center = (sint16)center[1];
    this->motion.velocity[1] = (uint16)((uint32)((-signed_center) >> 1));
    uint32 center_z = center[2];
    this->motion.acceleration[0] = 0;
    this->motion.acceleration[1] = 0;
    this->motion.acceleration[2] = 0;
    this->lifetime_or_height = (uint16)lifetime;
    this->motion.velocity[2] = (uint16)(0 - (uint32)((sint32)(sint16)center_z >> 1));
}

uint32 EffectState::UpdateBlockFragment(EffectState &effect, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000085c, "G3L_47");
    EffectState::UpdateParticleLifetime(effect, guest_stack);
    uint32 angle = (uint32)(sint16)effect.parameters[0];
    RotateMatrixRowsX(angle, effect.transform->matrix);
    angle = (uint32)(sint16)effect.parameters[1];
    RotateMatrixRowsY(angle, effect.transform->matrix);
    angle = (uint32)(sint16)effect.parameters[2];
    RotateMatrixRowsZ(angle, effect.transform->matrix);
    if ((sint16)effect.lifetime_or_height == 29)
    {
        uint32 x = effect.motion.velocity[0];
        uint32 z = effect.motion.velocity[2];
        effect.motion.velocity[0] = (uint16)(0 - x);
        uint32 y = effect.motion.velocity[1];
        effect.motion.velocity[2] = (uint16)(0 - z);
        effect.motion.velocity[1] = (uint16)(0 - y);
        return 0 - y;
    }
    return 29;
}

void ObjectSlot::BreakableBlockShatter()
{
    FUNCTION_MARKER(0x000008e4, "G3L_47");
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)model_idx);
    SegmentMatrixSlot matrix = actor.prev_matrices;
    const LevelModel &geometry = level_res.Model(model);
    sint32 segs = geometry.seg_count;
    uint32 seg = geometry.segs;
    uint32 end = seg + (uint32)segs * 24;
    uint32 vertices = geometry.vertices;
    uint32 particle_idx = 0;
    uint16 angular_vel[3] = {0, 0, 0};
    uint32 faces = geometry.faces;
    while (seg < end)
    {
        ModelSegment &range = level_res.Segment(seg);
        sint32 last_face = geometry.face_count - 1;
        sint32 seg_last = range.last_face;
        uint32 last_face_bits = (uint16)geometry.face_count - 1;
        if (last_face < seg_last)
            range.last_face = (sint16)last_face_bits;
        last_face = geometry.face_count - 1;
        sint32 first_face = range.first_face;
        if (first_face < last_face)
        {
            seg_last = range.last_face;
            uint32 polygon = faces + (uint32)first_face * 12;
            uint32 polygon_end = faces + (uint32)seg_last * 12;
            while (polygon < polygon_end)
            {
                bool randomize = (particle_idx & 3) == 0;
                ++particle_idx;
                if (randomize)
                {
                    angular_vel[0] = (uint16)((game_random.Next() & 255) - 128);
                    angular_vel[1] = (uint16)((game_random.Next() & 255) - 128);
                    angular_vel[2] = (uint16)((game_random.Next() & 255) - 128);
                }
                EffectTransform *storage = game_progress.effect_pool.AllocateTransform();
                if (storage != 0)
                {
                    EffectState *effect = game_progress.effect_pool.AllocateEffect();
                    if (effect != 0)
                    {
                        storage->CopyFragmentMatrix(matrix);
                        const ModelFace &face = *level_res.Faces(polygon, 1);
                        const ModelVertex *points = level_res.Vertices(vertices, geometry.vertex_count);
                        for (uint32 corner = 0; corner != 3; ++corner)
                        {
                            if (face.indices[corner] >= geometry.vertex_count)
                                abort();
                        }
                        effect->InitializeBlockFragment(EffectState::UpdateBlockFragment, storage, face, points, 30);
                        uint32 angular = angular_vel[0];
                        EffectState &spawned_effect = *effect;
                        spawned_effect.parameters[0] = (uint16)angular;
                        angular = angular_vel[1];
                        spawned_effect.parameters[1] = (uint16)angular;
                        angular = angular_vel[2];
                        spawned_effect.parameters[2] = (uint16)angular;
                        game_progress.effect_pool.Activate(*effect);
                    }
                }
                polygon += 12;
            }
        }
        seg += 24;
        matrix = matrix.Advance(1);
    }
}

void ObjectSlot::BreakableBlockParticles()
{
    FUNCTION_MARKER(0x00000b6c, "G3L_47");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = level_res.FindByName((const uint8 *)"funfx___");
    if (resource == 0)
        return;
    uint16 particle_pos[3];
    particle_pos[0] = (uint16)((uint16)actor.pose.pos.xyz.x);
    particle_pos[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    particle_pos[2] = (uint16)((uint16)actor.pose.pos.xyz.z + 320);
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    for (uint32 index = 0; index != 20; ++index)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 sample = (uint32)(random % 244);
        uint16 velocity[3];
        for (uint32 axis = 0; axis != 3; ++axis)
        {
            sint32 coord = n_vectors[sample][axis];
            velocity[axis] = (uint16)(coord >> 7);
        }
        uint32 data = level_res.Model(model).faces;
        EffectSpawnArguments spawn_arguments_4 = {0, EffectState::InitializeQuadParticle, EffectState::UpdateTransformedEffect, 0, 15};
        game_progress.effect_pool.SpawnParticle(model, data, particle_pos, velocity, spawn_arguments_4);
    }
}

static const uint8 block_commands[7][9] = {
    "antgofrm",
    "val_tset",
    "cmd_tgo_",
    "cmd_tstp",
    "cmd_ttog",
    "vls_tloo",
    "ptr_ttab",
};

void BreakableBlockState::ApplyCommand(ObjectSlot *event_slot, uint32 payload)
{
    FUNCTION_MARKER(0x000013a0, "G3L_47");
    if (payload != 0)
        ObjectSlot::Checked(event_slot).BreakableBlockConfigure(payload);
}

static const sint16 brkblok_fragment_offsets[4][3] = {
    {-128, 128,  0},
    {128,  128,  0},
    {-128, -128, 0},
    {128,  -128, 0},
};

static const sint16 brkblok_fragment_vels[4][3] = {
    {-24, -24, 64},
    {-24, 24,  64},
    {24,  -24, 64},
    {24,  24,  64},
};

void ObjectSlot::BreakableBlockDamage(const DamagePacket *packet, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000cb8, "G3L_47");
    uint32 frame = guest_stack - 0x50;
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = level_res.Resource(desc)->flags;
    BreakableBlockState &actor_state = this->state.behavior.block;
    if ((flags & 0x20000000) != 0 && (packet->flags & 1) == 0)
        return;
    const PlacementGroup *cursor = actor.placement ? actor.placement->grp : 0;
    if (cursor != 0)
    {
        const PlacementGroup &grp = *cursor;
        sint32 count = (sint32)grp.count;
        for (sint32 index = 0; index < count; ++index)
        {
            LevelPlacement *entry = grp.members[index];
            ObjectSlot *other = LevelPlacement::Checked(entry).object;
            // generic group members share these two bytes with the first path cursor
            if (other != 0 && other->state.behavior.block.falling != 0)
                return;
        }
    }
    if (actor_state.breakable == 0)
        return;
    bool high = false;
    bool low = false;
    ContactPacket &event_packet = this->contact.Current();
    sint32 kind = (sint32)event_packet.kind;
    sint32 height = 0;
    bool classify = false;
    if (kind == 5)
    {
        height = (sint32)event_packet.point.vz;
        classify = true;
    }
    else if (kind == 2)
    {
        uint32 model = level_res.Resource(actor.resource)->ModelEntry((uint32)actor.model_idx);
        const LevelModel &geometry = level_res.Model(model);
        sint32 normal = level_res.CollisionFace(event_packet.primitive).normal;
        const CollisionNormals ns = level_res.Normals(geometry.col_ns, geometry.col_n_count);
        if ((uint32)normal >= ns.count)
            abort();
        height = (sint16)ns.records[normal].z;
        classify = true;
    }
    if (classify)
    {
        high = height >= 500;
        low = height < 4001;
    }
    if (high && ObjectSlot::Checked(player).state.behavior.player.action != 0x20)
        return;
    if (low)
    {
        uint32 player_state = ObjectSlot::Checked(player).state.behavior.player.action;
        if (player_state == 0x20 || player_state == 0x80)
            return;
    }
    actor_state.removal_timer = 10;
    this->RunDestructionScriptOnce(frame);
    desc = actor.resource;
    if ((level_res.Resource(desc)->event_flags & 8) != 0)
        actor_state.removal_timer = 1;
    else
    {
        if ((level_res.ModelResource(desc).render_flags & 0x3400) != 0)
        {
            uint32 resource = level_res.FindByName((const uint8 *)"chunky__");
            if (resource != 0)
            {
                for (uint32 index = 0; index != 8; ++index)
                {
                    ObjectPool::SpawnResourceObject(this, resource, frame);
                }
            }
        }
        else
        {
            this->BreakableBlockParticles();
            this->BreakableBlockShatter();
        }
        if (cursor != 0)
            this->BreakableBlockDropAbove(frame);
    }
    audio_state.SetVariable(4, 5);
    sint32 count = actor_state.collectibles;
    if (count > 0)
    {
        if (count > 4)
            abort();
        for (sint32 index = 0; index < count; ++index)
        {
            uint32 x = (uint32)(sint32)brkblok_fragment_vels[index][0];
            uint32 y = (uint32)(sint32)brkblok_fragment_vels[index][1];
            uint32 z = (uint32)(sint32)brkblok_fragment_vels[index][2];
            ObjectSlot *child = collectibles.Spawn(*this, x, y, z, 0xfffffffb, frame);
            if (child != 0)
            {
                for (uint32 axis = 0; axis != 3; ++axis)
                {
                    sint16 &coord = child->state.render.pose.pos.component[axis];
                    uint32 offset = (uint16)brkblok_fragment_offsets[index][axis];
                    coord = (sint16)((uint16)coord + offset);
                }
            }
        }
    }
    actor.flags = actor.flags | 0x800;
    ObjectSlot &slot = *this;
    slot.SetCategoryFlags(0x1000);
    slot.SetCategoryFlags(0x2000);
    slot.SetCategoryFlags(0x4000);
    slot.SetCategoryFlags(0x8000);
}

void ObjectSlot::BreakableBlockCollide(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001064, "G3L_47");
    uint32 frame = guest_stack - 0x18;
    uint32 desc = this->state.render.resource;
    if ((level_res.Resource(desc)->flags & 0x2000) != 0)
        this->NotifyPlayerPlatformContact(game, frame);
}

void ObjectSlot::BreakableBlockConfigure(uint32 commands)
{
    FUNCTION_MARKER(0x000010a0, "G3L_47");
    ObjectRenderState &actor = this->state.render;
    BreakableBlockState &actor_state = this->state.behavior.block;
    uint32 cursor = commands;
    if (commands == 0)
        return;
    for (;;)
    {
        const LevelPropertyKey &key = ScriptCommand<LevelPropertyKey>(cursor);
        if (key.IsEnd())
            return;
        sint32 operation = -1;
        for (uint32 kind = 0; kind != 7; ++kind)
        {
            if (key.Matches(block_commands[kind]))
            {
                operation = (sint32)kind;
                break;
            }
        }
        uint32 command_words = 2;
        switch (operation)
        {
            case 0:
                command_words = 3;
                break;
            case 1:
                actor.flags = actor.flags | 0x80;
                actor_state.tex_flags = (uint16)(actor_state.tex_flags & 0xfffe);
                command_words = 3;
                break;
            case 2:
                actor.flags = actor.flags | 0x80;
                actor_state.tex_flags = (uint16)(actor_state.tex_flags | 1);
                break;
            case 3:
                actor.flags = actor.flags | 0x80;
                actor_state.tex_flags = (uint16)(actor_state.tex_flags & 0xfffe);
                break;
            case 4:
                actor.flags = actor.flags | 0x80;
                actor_state.tex_flags = (uint16)(actor_state.tex_flags ^ 1);
                break;
            case 5:
            {
                actor.flags = actor.flags | 0x80;
                actor_state.sequence = 0;
                actor_state.first_tex = (sint8)ScriptCommand<LevelValueProperty>(cursor).value;
                uint32 flags = actor_state.tex_flags;
                uint32 maximum = (uint8)(ScriptCommand<LevelValueProperty>(cursor).value >> 16);
                actor_state.tex_flags = (uint16)(flags | 1);
                actor_state.last_tex = (sint8)(maximum);
                command_words = 3;
                break;
            }
            case 6:
            {
                uint32 table = ScriptCommand<LevelValueProperty>(cursor).value;
                actor_state.sequence = table;
                if (table != 0)
                {
                    actor.flags = actor.flags | 0x80;
                    uint32 flags = actor_state.tex_flags;
                    actor_state.tex_idx = 0;
                    actor_state.tex_flags = (uint16)(flags | 1);
                }
                command_words = 3;
                break;
            }
            default:
                break;
        }
        if (operation >= 0)
        {
            cursor += command_words * 4;
        }
        else
        {
            uint32 skipped = LevelPropertyKey::SkipCommand(cursor);
            if (skipped == 0)
                return;
        }
    }
}
