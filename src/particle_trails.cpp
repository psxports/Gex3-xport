#include "particle_trails.h"
#include "hd.h"
#include "script_suspension.h"
#include "object_pool.h"
#include "game_functions.h"
#include "psx.h"

typedef char TrailPacketSizeCheck[sizeof(LINE_F2) == 16 && sizeof(TILE) == 16 ? 1 : -1];

ParticleTrails particle_trails;

void ParticleTrails::Initialize()
{
    available = 0;
    active = 0;
    available_emitters = 0;
    active_emitters = 0;
}

uint32 ParticleTrails::ResetEmitterList()
{
    FUNCTION_MARKER(0x80075264, "SLUS_008.06");
    available_emitters = emitters;
    active_emitters = 0;
    for (uint32 i = 0; i < emitter_count; ++i)
    {
        emitters[i].next = i + 1 == emitter_count ? 0 : &emitters[i + 1];
    }
    return 0;
}

uint32 ParticleTrails::Reserve()
{
    FUNCTION_MARKER(0x800752b8, "SLUS_008.06");
    // keep the reservation for subsequent level allocations
    return game_progress.mempack.Allocate(0x1100);
}

void ParticleTrails::SetBirdLifetime(uint32 slot, uint16 lifetime)
{
    if (slot != 0 && slot <= emitter_count)
        emitters[slot - 1].lifetime = lifetime;
}

uint32 ParticleTrails::Reset()
{
    FUNCTION_MARKER(0x800752d8, "SLUS_008.06");
    available = particles;
    active = 0;
    for (uint32 i = 0; i < 127; ++i)
    {
        particles[i].next = &particles[i + 1];
    }
    particles[127].next = 0;
    return ResetEmitterList();
}

void ParticleTrails::Emit(const TrailEmitter &emitter)
{
    FUNCTION_MARKER(0x80075314, "SLUS_008.06");
    TrailParticle *particle = available;
    if (particle == 0)
        return;
    available = particle->next;
    particle->next = active;
    active = particle;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        particle->start[axis] = emitter.previous[axis];
        particle->end[axis] = emitter.position[axis];
        particle->color[axis] = emitter.color[axis];
    }
    particle->lifetime = emitter.particle_lifetime;
    particle->line = emitter.line;
    if (particle->line == 0)
    {
        particle->lifetime = (uint16)(particle->lifetime + (game_random.Next() & 7));
    }
}

void ParticleTrails::Draw(uint32 order_table)
{
    FUNCTION_MARKER(0x80075418, "SLUS_008.06");
    hd_trail_boundary(true);
    TrailParticle **link = &active;
    uint32 context = game_progress.frame_buffers.active_packets;
    MATRIX &view = game_progress.camera_matrices.projection;
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    while (*link != 0)
    {
        TrailParticle *particle = *link;
        if (particle->lifetime == 0)
        {
            *link = particle->next;
            particle->next = available;
            available = particle;
            continue;
        }
        --particle->lifetime;
        uint32 limit = game_progress.frame_buffers.Page(context).end;
        uint32 cursor = game_progress.frame_buffers.Page(context).next;
        if (cursor < limit - 0x40)
        {
            bool line = particle->line != 0 && (sint16)particle->lifetime >= 2;
            uint32 start_xy = particle->start[0] | ((uint32)particle->start[1] << 16);
            uint32 start_z = particle->start[2] | ((uint32)particle->line << 16);
            xport_gte_write_data(0, start_xy);
            xport_gte_write_data(1, start_z);
            if (line)
            {
                uint32 end_xy = particle->end[0] | ((uint32)particle->end[1] << 16);
                uint32 end_z = particle->end[2] | ((uint32)particle->lifetime << 16);
                xport_gte_write_data(2, end_xy);
                xport_gte_write_data(3, end_z);
                xport_gte_write_data(4, end_xy);
                xport_gte_write_data(5, end_z);
                xport_gte_execute(0x280030);
            }
            else
                xport_gte_execute(0x180001);
            sint32 depth = (sint32)xport_gte_read_data(19) >> 2;
            hd_trail(*particle, line, (uint32)depth & 1);
            if (depth >= 0 && depth < (sint32)game_progress.ordering_bucket_count)
            {
                uint32 packet = game_progress.frame_buffers.Page(context).next;
                uint32 color = particle->color[0] | ((uint32)particle->color[1] << 8) | ((uint32)particle->color[2] << 16);
                uint32 *tag;
                if (line)
                {
                    LINE_F2 *seg = game_progress.frame_buffers.Packets<LINE_F2>(packet);
                    seg->rgbc.rgbc = color;
                    setLineF2(seg);
                    seg->p[0].xy = xport_gte_read_data(12);
                    seg->p[1].xy = xport_gte_read_data(13);
                    seg->p[1].xy = xport_gte_read_data(14);
                    tag = &seg->tag;
                }
                else
                {
                    TILE *tile = game_progress.frame_buffers.Packets<TILE>(packet);
                    tile->rgbc.rgbc = color;
                    SetTile(tile);
                    tile->p[0].xy = xport_gte_read_data(14);
                    tile->w = (sint16)(depth % 2 + 2);
                    tile->h = (sint16)(depth % 2 + 1);
                    tag = &tile->tag;
                }
                uint32 entry = order_table + ((uint32)depth << 2);
                uint32 prior = game_progress.frame_buffers.Bucket(entry);
                *tag = (prior & 0xffffff) | 0x03000000;
                game_progress.frame_buffers.Bucket(entry) = game_progress.frame_buffers.PacketLink(packet);
                uint32 count = game_progress.frame_buffers.Page(context).count;
                game_progress.frame_buffers.Page(context).next = packet + 0x10;
                game_progress.frame_buffers.Page(context).count = count + 1;
            }
        }
        link = &particle->next;
    }
    hd_trail_boundary(false);
}

void ParticleTrails::UpdateEmitters()
{
    FUNCTION_MARKER(0x800756c0, "SLUS_008.06");
    TrailEmitter **link = &active_emitters;
    while (*link != 0)
    {
        TrailEmitter *node = *link;
        sint32 lifetime = (sint16)node->lifetime;
        if (lifetime == 0)
        {
            *link = node->next;
            node->next = available_emitters;
            available_emitters = node;
            continue;
        }
        node->Advance();
        Emit(*node);
        --node->lifetime;
        for (uint32 channel = 0; channel < 3; ++channel)
        {
            sint32 difference = node->target[channel] - node->color[channel];
            node->color[channel] = (uint8)(node->color[channel] + difference / lifetime);
        }
        link = &node->next;
    }
}

uint32 TrailEmitter::SetColors(TrailEmitter *effect, const uint8 *start_rgb, const uint8 *target_rgb, uint32 no_effect_result)
{
    FUNCTION_MARKER(0x80075924, "SLUS_008.06");
    if (effect == 0)
        return no_effect_result;
    for (uint32 channel = 0; channel < 3; ++channel)
    {
        effect->color[channel] = start_rgb[channel];
        effect->target[channel] = target_rgb[channel];
    }
    return effect->target[2];
}

TrailEmitter *ParticleTrails::CreateEmitter(const ObjectSlot *source, uint32 line, uint32 lifetime, uint32 particle_lifetime)
{
    FUNCTION_MARKER(0x800757b0, "SLUS_008.06");
    if (!source || available_emitters == 0)
        return 0;
    TrailEmitter *effect = available_emitters;
    available_emitters = effect->next;
    effect->next = active_emitters;
    active_emitters = effect;
    effect->source = source;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->position[axis] = (uint16)source->state.render.pose.pos.component[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->previous[axis] = (uint16)source->state.render.pose.pos.component[axis];
    }
    effect->lifetime = (uint16)lifetime;
    effect->particle_lifetime = (uint8)particle_lifetime;
    effect->line = (uint16)line;
    static const uint8 pal[6][3] = {
        {240, 40,  40 },
        {40,  240, 40 },
        {40,  40,  240},
        {200, 200, 40 },
        {40,  200, 200},
        {200, 40,  200},
    };
    uint32 sel = game_random.Next() % 6;
    uint32 alternate = (sel + 2) % 6;
    TrailEmitter::SetColors(effect, pal[sel], pal[alternate], sel << 2);
    return effect;
}

struct TrailOrbit
{
    uint16 radius;
    uint16 normal;
    uint16 angle;
    uint16 step;
    uint16 offset[3];
};

struct TrailSpiral
{
    uint16 origin[3];
    uint16 elapsed;
    uint16 direction[3];
    uint16 radius;
    uint16 angle;
    uint16 step;
};

union TrailMotion
{
    TrailOrbit orbit;
    TrailSpiral spiral;
};

uint32 TrailEmitter::Configure(TrailEmitter *effect, uint32 mode, const TrailMotion *parameters, uint32 no_effect_result)
{
    FUNCTION_MARKER(0x8007597c, "SLUS_008.06");
    if (effect == 0)
        return no_effect_result;
    uint32 result = (sint32)mode < 3 ? 1 : 0;
    if (parameters == 0)
        return result;
    effect->mode = result != 0 ? (uint8)mode : 0;
    uint32 kind = effect->mode;
    if (kind == 1)
        effect->SetSpiral(parameters->spiral);
    else if (kind == 0)
        effect->SetOrbit(parameters->orbit);
    else if (kind == 2)
        InitializeFollowMotion();
    return effect->Advance();
}

uint32 TrailEmitter::Advance()
{
    FUNCTION_MARKER(0x80075a28, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->previous[axis] = this->position[axis];
    }
    uint32 kind = this->mode;
    if (kind == 1)
        return AdvanceSpiral();
    if (kind == 0)
        return OrbitObject();
    if (kind == 2)
        return FollowObject();
    return 2;
}

uint32 TrailEmitter::SetOrbit(const TrailOrbit &orbit)
{
    FUNCTION_MARKER(0x80075ac0, "SLUS_008.06");
    this->radius = (sint16)orbit.radius > 0x3c ? orbit.radius : 0x3c;
    this->normal = (sint16)orbit.normal < 0xe1 ? orbit.normal : 0;
    this->angle = (uint16)((sint16)orbit.angle % 4096);
    this->motion_step = orbit.step;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->origin[axis] = orbit.offset[axis];
    }
    return orbit.step;
}

uint32 TrailEmitter::OrbitObject()
{
    FUNCTION_MARKER(0x80075b54, "SLUS_008.06");
    uint16 orbit_vector[3];
    const sint16 *basis_dir = n_vectors[this->normal];
    uint32 orbit_radius = this->radius;
    orbit_vector[1] = 0;
    orbit_vector[2] = 0;
    orbit_vector[0] = (uint16)orbit_radius;
    uint32 gte_result[3];
    MATRIX matrices[2];
    BuildDirectionMatrix(matrices[0], basis_dir);
    TransposeMatrix(&matrices[0], &matrices[1]);
    for (uint32 phase = 0; phase < 2; ++phase)
    {
        LoadRotationRows(matrices[phase].m);
        uint32 vector = (orbit_vector[0] | ((uint32)orbit_vector[1] << 16));
        xport_gte_write_data(0, vector);
        vector = orbit_vector[2];
        xport_gte_write_data(1, vector);
        xport_gte_execute(0x486012);
        vector = xport_gte_read_data(25);
        gte_result[0] = vector;
        vector = xport_gte_read_data(26);
        gte_result[1] = vector;
        vector = xport_gte_read_data(27);
        gte_result[2] = vector;
        if (phase == 0)
        {
            orbit_vector[0] = (uint16)gte_result[0];
            orbit_vector[1] = (uint16)gte_result[1];
            orbit_vector[2] = (uint16)gte_result[2];
            uint32 rot_angle = (uint32)(sint32)(sint16)this->angle;
            RotateVectorXY(orbit_vector, rot_angle);
        }
    }
    const ObjectPose &pose = this->source->state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = (uint16)pose.pos.component[axis];
        this->position[axis] = (uint16)(this->origin[axis] + coord + (uint16)gte_result[axis]);
    }
    uint32 result = this->angle + this->motion_step;
    this->angle = (uint16)result;
    return result;
}

uint32 TrailEmitter::SetSpiral(const TrailSpiral &spiral)
{
    FUNCTION_MARKER(0x80075d28, "SLUS_008.06");
    uint32 elapsed_raw = spiral.elapsed;
    this->radius = (sint16)spiral.radius > 20 ? spiral.radius : 20;
    this->angle = (uint16)((sint16)spiral.angle % 4096);
    this->angle_step = spiral.step;
    sint32 duration = (sint16)this->lifetime;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->origin[axis] = spiral.origin[axis];
        this->direction.component[axis] = (sint16)spiral.direction[axis];
    }
    if (duration != 0)
    {
        sint32 length = (sint32)FixedVectorLength(spiral.direction[0], spiral.direction[1], spiral.direction[2]);
        if (length != 0)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 component = (uint32)(sint32)(sint16)spiral.direction[axis] << 12;
                this->direction.component[axis] = (sint16)((sint64)(sint32)component / length);
            }
            this->motion_step = (uint16)((sint64)length / duration);
        }
    }
    uint32 result = elapsed_raw << 16;
    sint32 elapsed = (sint32)result >> 16;
    if (elapsed <= 0)
        return result;
    sint32 scale = (sint16)this->motion_step;
    uint32 distance = (uint32)(elapsed * scale);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 product = distance * (uint32)(sint32)(sint16)this->direction.component[axis];
        if ((sint32)product < 0)
            product += 0xfff;
        result = this->origin[axis] + (uint32)((sint32)product >> 12);
        this->origin[axis] = (uint16)result;
    }
    return result;
}

uint32 TrailEmitter::AdvanceSpiral()
{
    FUNCTION_MARKER(0x80075f28, "SLUS_008.06");
    uint16 orbit_vector[3];
    // orbit step and spiral scale share a halfword that can survive pool reuse
    sint32 scale = (sint16)this->motion_step;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 product = scale * (sint16)this->direction.component[axis];
        if (product < 0)
            product += 0xfff;
        this->origin[axis] = (uint16)(this->origin[axis] + (product >> 12));
    }
    uint32 orbit_radius = this->radius;
    orbit_vector[0] = (uint16)orbit_radius;
    orbit_vector[1] = 0;
    orbit_vector[2] = 0;
    uint32 rot_angle = (uint32)(sint32)(sint16)this->angle;
    RotateVectorXY(orbit_vector, rot_angle);
    uint32 gte_result[3];
    MATRIX matrices[2];
    BuildDirectionMatrix(matrices[0], this->direction.component);
    TransposeMatrix(&matrices[0], &matrices[1]);
    LoadRotationRows(matrices[1].m);
    uint32 vector = (orbit_vector[0] | ((uint32)orbit_vector[1] << 16));
    xport_gte_write_data(0, vector);
    vector = orbit_vector[2];
    xport_gte_write_data(1, vector);
    xport_gte_execute(0x486012);
    vector = xport_gte_read_data(25);
    gte_result[0] = vector;
    vector = xport_gte_read_data(26);
    gte_result[1] = vector;
    vector = xport_gte_read_data(27);
    gte_result[2] = vector;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->position[axis] = (uint16)(this->origin[axis] + (uint16)gte_result[axis]);
    }
    uint32 result = this->angle + this->angle_step;
    this->angle = (uint16)result;
    return result;
}

void TrailEmitter::InitializeFollowMotion(void)
{
    FUNCTION_MARKER(0x800760c0, "SLUS_008.06");
}

uint32 TrailEmitter::FollowObject()
{
    FUNCTION_MARKER(0x800760c8, "SLUS_008.06");
    const ObjectPose &pose = this->source->state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->position[axis] = (uint16)pose.pos.component[axis];
    }
    return this->position[2];
}

void ParticleTrails::AttachBirdEmitter(const ObjectSlot &bird, uint32 &slot)
{
    TrailEmitter *effect = CreateEmitter(&bird, 0, 2, 0x10);
    slot = effect ? (uint32)(effect - emitters) + 1 : 0;
    if (effect != 0)
    {
        static const uint8 color[3] = {0xe6, 0xe6, 0x78};
        static const TrailMotion motion = {0};
        uint32 result = TrailEmitter::Configure(effect, 2, &motion, 0);
        TrailEmitter::SetColors(effect, color, color, result);
    }
}

uint32 ObjectSlot::SelectTrailAnimation(uint32 value, uint32 anim_idx)
{
    FUNCTION_MARKER(0x8007b108, "SLUS_008.06");
    uint32 resource = this->state.render.resource;
    sint32 limit = level_res.Resource(resource)->anim_count;
    uint32 sel = (sint16)anim_idx < limit ? anim_idx : 0;
    if ((sint16)value < 0)
        return StopTrailAnimation();
    uint32 flags = this->state.behavior.player.ability_flags | 0x20;
    this->state.behavior.player.ability_flags = flags;
    player_lifecycle.asset.runtime.trail.selection = (sint16)(value);
    player_lifecycle.asset.runtime.trail.animation = (sint16)(sel);
    player_lifecycle.asset.runtime.trail.elapsed = 0;
    this->state.render.pose.frame = 0;
    this->state.render.pose.animation = (uint16)sel;
    return flags;
}

uint32 ObjectSlot::StopTrailAnimation()
{
    FUNCTION_MARKER(0x8007b188, "SLUS_008.06");
    uint32 flags = this->state.behavior.player.ability_flags;
    flags &= 0xffffffdf;
    this->state.behavior.player.ability_flags = flags;
    player_lifecycle.objects.trail_src = 0;
    player_lifecycle.asset.runtime.trail.elapsed = 0;
    return flags;
}

uint32 TrailAnimationCommand::SelectAnimation(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018608, "SLUS_008.06");
    player_lifecycle.default_slot.SelectTrailAnimation((uint32)this->value, (uint32)this->animation);
    return 2;
}

uint32 ParticleTrails::UpdateAnimation(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007b1a8, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 result = slot.state.behavior.player.ability_flags & 0x20;
    if (result == 0)
        return result;
    uint32 animation = actor.pose.animation;
    sint32 desired = player_lifecycle.asset.runtime.trail.animation;
    uint32 raw_desired = (uint16)player_lifecycle.asset.runtime.trail.animation;
    if (animation != (uint32)desired)
    {
        uint32 resource = actor.resource;
        actor.pose.animation = (uint16)raw_desired;
        desired = player_lifecycle.asset.runtime.trail.animation;
        sint32 length = level_res.Resource(resource)->AnimationAt((uint32)desired).frame_count;
        if (length != 0)
        {
            sint32 position = (sint32)player_lifecycle.asset.runtime.trail.elapsed;
            uint32 remainder = (uint32)((sint64)position % length);
            actor.pose.frame = (sint16)remainder;
        }
        else
        {
            uint32 position = (uint16)player_lifecycle.asset.runtime.trail.elapsed;
            actor.pose.frame = (sint16)position;
        }
    }
    uint32 next = player_lifecycle.asset.runtime.trail.elapsed + 1;
    sint64 product = (sint64)(sint32)next * 0x55555556;
    uint32 sign = (uint32)((sint32)next >> 31);
    player_lifecycle.asset.runtime.trail.elapsed = next;
    uint32 high = (uint32)(product >> 32);
    result = high - sign;
    if (result * 3 == next - 1)
        return CreateAnimationTrail(slot);
    return result;
}

uint32 ParticleTrails::CreateAnimationTrail(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8007b280, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    const PlayerTrail &trail = player_lifecycle.asset.runtime.trail;
    uint32 resource = actor.resource;
    sint32 animation = trail.animation;
    bool special = ((uint32)animation ^ 0x32) == 0;
    uint32 current = (uint16)actor.pose.frame;
    uint32 length = (uint16)level_res.Resource(resource)->AnimationAt((uint32)animation).frame_count;
    uint32 remaining = length - (current + 1);
    sint32 signed_remaining = (sint32)(remaining << 16) >> 16;
    if (!special || signed_remaining >= 0x21)
    {
        uint32 extent = special && signed_remaining >= 0x11 ? 0x10 : remaining;
        ObjectSlot *player = &player_lifecycle.default_slot;
        extent = (uint32)((sint32)(extent << 16) >> 16);
        TrailEmitter *effect = CreateEmitter(player, 1, extent, 0xc);
        if (effect == 0)
            return 0;
        uint32 radius;
        if (special)
        {
            sint32 elapsed = (sint32)trail.elapsed;
            if (elapsed < 0x78)
                radius = 0xc8 - (uint16)trail.elapsed;
            else
                radius = 0x50;
        }
        else
            radius = (trail.elapsed << 1) + 0x50;
        TrailMotion motion;
        motion.orbit.radius = (uint16)radius;
        motion.orbit.normal = (uint16)(game_random.Next() % 200);
        motion.orbit.angle = (uint16)(game_random.Next() % 4096);
        motion.orbit.step = (uint16)(game_random.Next() % 128 + 0x40);
        motion.orbit.offset[0] = 0;
        motion.orbit.offset[1] = 0;
        motion.orbit.offset[2] = 0x96;
        return TrailEmitter::Configure(effect, 0, &motion, 0x96);
    }
    if (!player_lifecycle.objects.trail_src)
        return 0;
    if (!special && (sint32)trail.elapsed < 0x19)
        remaining = 0x19 - (uint16)trail.elapsed;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 extent = (uint32)((sint32)(remaining << 16) >> 16);
    TrailEmitter *effect = CreateEmitter(player, 1, extent, 0xc);
    if (effect == 0)
        return 0;
    player = &player_lifecycle.default_slot;
    uint16 origin[3];
    uint16 target[3];
    origin[0] = (uint16)player->state.render.pose.pos.xyz.x;
    origin[1] = (uint16)player->state.render.pose.pos.xyz.y;
    origin[2] = (uint16)((uint16)player->state.render.pose.pos.xyz.z + 0x96);
    const ObjectSlot &target_slot = ObjectSlot::Checked(player_lifecycle.objects.trail_src);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = (uint16)target_slot.state.render.pose.pos.component[axis];
        uint32 offset = (uint16)target_slot.state.behavior.suction.offset.component[axis];
        target[axis] = (uint16)(position + offset);
    }
    const uint16 *source = special ? origin : target;
    const uint16 *destination = special ? target : origin;
    TrailMotion motion;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        motion.spiral.origin[axis] = (uint16)(source[axis] + (axis == 2 ? 0x96 : 0));
        motion.spiral.direction[axis] = (uint16)(destination[axis] - motion.spiral.origin[axis]);
    }
    motion.spiral.elapsed = special ? 0 : (uint16)((uint16)trail.elapsed - 2);
    motion.spiral.radius = 0x78;
    motion.spiral.angle = (uint16)(game_random.Next() % 4096);
    motion.spiral.step = (uint16)(game_random.Next() % 128 + 0x40);
    return TrailEmitter::Configure(effect, 1, &motion, motion.spiral.step);
}
