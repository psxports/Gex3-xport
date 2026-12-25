#include "particle_trails.h"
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
    first_token = 0;
}

uint32 ParticleTrails::Reserve()
{
    FUNCTION_MARKER(0x800752b8, "SLUS_008.06");
    uint32 storage = game_progress.mempack.Allocate(0x1100);
    // bird records retain encoded emitter addresses in the second pool
    first_token = storage + 0xc20;
    return storage;
}

uint32 ParticleTrails::ResetEmitterList()
{
    FUNCTION_MARKER(0x80075264, "SLUS_008.06");
    available_emitters = emitters;
    active_emitters = 0;
    for (uint32 i = 0; i < 24; ++i)
    {
        emitters[i].token = first_token + i * 52;
        emitters[i].next = i == 23 ? 0 : &emitters[i + 1];
    }
    return 0;
}

void ParticleTrails::SetBirdLifetime(uint32 token, uint16 lifetime)
{
    uint32 offset = token - first_token;
    if (offset < 24 * 52 && offset % 52 == 0)
        emitters[offset / 52].lifetime = lifetime;
    else
        w_u16(token + 0xe, lifetime);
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

void ParticleTrails::Draw(uint32 game, uint32 order_table)
{
    FUNCTION_MARKER(0x80075418, "SLUS_008.06");
    TrailParticle **link = &active;
    uint32 camera = r_u32(game + 0x4c);
    uint32 context = game_progress.frame_buffers.active_packets;
    uint32 view = r_u32(camera + 0x78);
    uint32 first = r_u32(view);
    uint32 second = r_u32(view + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = r_u32(view + 8);
    second = r_u32(view + 0xc);
    uint32 third = r_u32(view + 0x10);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    first = r_u32(view + 0x14);
    second = r_u32(view + 0x18);
    xport_gte_write_control(5, first);
    third = r_u32(view + 0x1c);
    xport_gte_write_control(6, second);
    xport_gte_write_control(7, third);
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
        uint32 limit = r_u32(context + 8);
        uint32 cursor = r_u32(context + 4);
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
            if (depth >= 0 && depth < (sint32)game_progress.ordering_bucket_count)
            {
                uint32 packet = r_u32(context + 4);
                uint32 color = particle->color[0] | ((uint32)particle->color[1] << 8) | ((uint32)particle->color[2] << 16);
                uint32 *tag;
                if (line)
                {
                    LINE_F2 *segment = (LINE_F2 *)psx_addr(packet, sizeof(LINE_F2));
                    segment->rgbc.rgbc = color;
                    setLineF2(segment);
                    segment->p[0].xy = xport_gte_read_data(12);
                    segment->p[1].xy = xport_gte_read_data(13);
                    segment->p[1].xy = xport_gte_read_data(14);
                    tag = &segment->tag;
                }
                else
                {
                    TILE *tile = (TILE *)psx_addr(packet, sizeof(TILE));
                    tile->rgbc.rgbc = color;
                    SetTile(tile);
                    tile->p[0].xy = xport_gte_read_data(14);
                    tile->w = (sint16)(depth % 2 + 2);
                    tile->h = (sint16)(depth % 2 + 1);
                    tag = &tile->tag;
                }
                uint32 entry = order_table + ((uint32)depth << 2);
                uint32 prior = r_u32(entry);
                *tag = (prior & 0xffffff) | 0x03000000;
                w_u32(entry, packet & 0xffffff);
                uint32 count = r_u32(context);
                w_u32(context + 4, packet + 0x10);
                w_u32(context, count + 1);
            }
        }
        link = &particle->next;
    }
}

static uint32 OrbitObject(TrailEmitter *effect)
{
    FUNCTION_MARKER(0x80075b54, "SLUS_008.06");
    uint8 orbit_vector[6];
    const sint16 *basis_direction = g3_normal_vectors[effect->normal];
    uint32 radius = effect->radius;
    WriteLe16(orbit_vector + 2, 0);
    WriteLe16(orbit_vector + 4, 0);
    WriteLe16(orbit_vector, radius);
    uint32 gte_result[3];
    MATRIX matrices[2];
    BuildDirectionMatrix((uint8 *)&matrices[0], (const uint8 *)basis_direction);
    TransposeMatrix(&matrices[0], &matrices[1]);
    for (uint32 phase = 0; phase < 2; ++phase)
    {
        const uint8 *matrix = (const uint8 *)&matrices[phase];
        uint32 first = ReadLe32(matrix);
        uint32 second = ReadLe32(matrix + 4);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        uint32 third = ReadLe32(matrix + 8);
        uint32 fourth = ReadLe32(matrix + 0xc);
        uint32 fifth = ReadLe16(matrix + 0x10);
        xport_gte_write_control(2, third);
        xport_gte_write_control(3, fourth);
        xport_gte_write_control(4, fifth);
        uint32 vector = ReadLe32(orbit_vector);
        xport_gte_write_data(0, vector);
        vector = ReadLe16(orbit_vector + 4);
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
            first = (uint16)gte_result[0];
            second = (uint16)gte_result[1];
            third = (uint16)gte_result[2];
            WriteLe16(orbit_vector, first);
            WriteLe16(orbit_vector + 2, second);
            WriteLe16(orbit_vector + 4, third);
            uint32 angle = (uint32)(sint32)(sint16)effect->angle;
            G3VectorRotateXY(orbit_vector, angle);
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = r_u16(effect->object + 0x58 + axis * 2);
        effect->position[axis] = (uint16)(effect->origin[axis] + position + (uint16)gte_result[axis]);
    }
    uint32 result = effect->angle + r_u16(effect->token + 0x26);
    effect->angle = (uint16)result;
    return result;
}

static uint32 AdvanceSpiral(TrailEmitter *effect)
{
    FUNCTION_MARKER(0x80075f28, "SLUS_008.06");
    uint8 orbit_vector[6];
    // orbit step and spiral scale share a halfword that can survive pool reuse
    sint32 scale = r_s16(effect->token + 0x26);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 product = scale * (sint16)effect->direction[axis];
        if (product < 0)
            product += 0xfff;
        effect->origin[axis] = (uint16)(effect->origin[axis] + (product >> 12));
    }
    uint32 radius = effect->radius;
    WriteLe16(orbit_vector, radius);
    WriteLe16(orbit_vector + 2, 0);
    WriteLe16(orbit_vector + 4, 0);
    uint32 angle = (uint32)(sint32)(sint16)effect->angle;
    G3VectorRotateXY(orbit_vector, angle);
    uint32 gte_result[3];
    MATRIX matrices[2];
    BuildDirectionMatrix((uint8 *)&matrices[0], (const uint8 *)effect->direction);
    TransposeMatrix(&matrices[0], &matrices[1]);
    uint32 first = ReadLe32((const uint8 *)&matrices[1]);
    uint32 second = ReadLe32((const uint8 *)&matrices[1] + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    uint32 third = ReadLe32((const uint8 *)&matrices[1] + 8);
    uint32 fourth = ReadLe32((const uint8 *)&matrices[1] + 12);
    uint32 fifth = ReadLe16((const uint8 *)&matrices[1] + 16);
    xport_gte_write_control(2, third);
    xport_gte_write_control(3, fourth);
    xport_gte_write_control(4, fifth);
    uint32 vector = ReadLe32(orbit_vector);
    xport_gte_write_data(0, vector);
    vector = ReadLe16(orbit_vector + 4);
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
        effect->position[axis] = (uint16)(effect->origin[axis] + (uint16)gte_result[axis]);
    }
    uint32 result = effect->angle + effect->angle_step;
    effect->angle = (uint16)result;
    return result;
}

static uint32 FollowObject(TrailEmitter *effect)
{
    FUNCTION_MARKER(0x800760c8, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->position[axis] = r_u16(effect->object + 0x58 + axis * 2);
    }
    return effect->position[2];
}

static uint32 AdvanceEmitter(TrailEmitter *effect)
{
    FUNCTION_MARKER(0x80075a28, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->previous[axis] = effect->position[axis];
    }
    uint32 kind = effect->mode;
    if (kind == 1)
        return AdvanceSpiral(effect);
    if (kind == 0)
        return OrbitObject(effect);
    if (kind == 2)
        return FollowObject(effect);
    return 2;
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
        AdvanceEmitter(node);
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

static uint32 SetTrailColors(TrailEmitter *effect, const uint8 *first_color, const uint8 *second_color, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80075924, "SLUS_008.06");
    if (effect == 0)
        return incoming_v0;
    for (uint32 channel = 0; channel < 3; ++channel)
    {
        effect->color[channel] = first_color[channel];
        effect->target[channel] = second_color[channel];
    }
    return effect->target[2];
}

TrailEmitter *ParticleTrails::CreateEmitter(uint32 object, uint32 line, uint32 lifetime, uint32 particle_lifetime)
{
    FUNCTION_MARKER(0x800757b0, "SLUS_008.06");
    if (object == 0 || available_emitters == 0)
        return 0;
    TrailEmitter *effect = available_emitters;
    available_emitters = effect->next;
    effect->next = active_emitters;
    active_emitters = effect;
    effect->object = object;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->position[axis] = r_u16(object + 0x58 + axis * 2);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->previous[axis] = r_u16(object + 0x58 + axis * 2);
    }
    effect->lifetime = (uint16)lifetime;
    effect->particle_lifetime = (uint8)particle_lifetime;
    effect->line = (uint16)line;
    static const uint8 palette[6][3] = {
        {240, 40, 40}, {40, 240, 40}, {40, 40, 240},
        {200, 200, 40}, {40, 200, 200}, {200, 40, 200}
    };
    uint32 selected = game_random.Next() % 6;
    uint32 alternate = (selected + 2) % 6;
    SetTrailColors(effect, palette[selected], palette[alternate], selected << 2);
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

static uint32 SetOrbit(TrailEmitter *effect, const TrailOrbit &orbit)
{
    FUNCTION_MARKER(0x80075ac0, "SLUS_008.06");
    effect->radius = (sint16)orbit.radius > 0x3c ? orbit.radius : 0x3c;
    effect->normal = (sint16)orbit.normal < 0xe1 ? orbit.normal : 0;
    effect->angle = (uint16)((sint16)orbit.angle % 4096);
    w_u16(effect->token + 0x26, orbit.step);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->origin[axis] = orbit.offset[axis];
    }
    return orbit.step;
}

static uint32 SetSpiral(TrailEmitter *effect, const TrailSpiral &spiral)
{
    FUNCTION_MARKER(0x80075d28, "SLUS_008.06");
    uint32 elapsed_raw = spiral.elapsed;
    effect->radius = (sint16)spiral.radius > 20 ? spiral.radius : 20;
    effect->angle = (uint16)((sint16)spiral.angle % 4096);
    effect->angle_step = spiral.step;
    sint32 lifetime = (sint16)effect->lifetime;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect->origin[axis] = spiral.origin[axis];
        effect->direction[axis] = spiral.direction[axis];
    }
    if (lifetime != 0)
    {
        sint32 length = (sint32)G3VectorLength((const uint8 *)spiral.direction);
        if (length != 0)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 component = (uint32)(sint32)(sint16)spiral.direction[axis] << 12;
                effect->direction[axis] = (uint16)((sint64)(sint32)component / length);
            }
            w_u16(effect->token + 0x26, (uint32)((sint64)length / lifetime));
        }
    }
    uint32 result = elapsed_raw << 16;
    sint32 elapsed = (sint32)result >> 16;
    if (elapsed <= 0)
        return result;
    sint32 scale = r_s16(effect->token + 0x26);
    uint32 distance = (uint32)(elapsed * scale);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 product = distance * (uint32)(sint32)(sint16)effect->direction[axis];
        if ((sint32)product < 0)
            product += 0xfff;
        result = effect->origin[axis] + (uint32)((sint32)product >> 12);
        effect->origin[axis] = (uint16)result;
    }
    return result;
}

void InitializeFollowMotion(void)
{
    FUNCTION_MARKER(0x800760c0, "SLUS_008.06");
}

static uint32 ConfigureEmitter(TrailEmitter *effect, uint32 mode, const TrailMotion *parameters, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8007597c, "SLUS_008.06");
    if (effect == 0)
        return incoming_v0;
    uint32 result = (sint32)mode < 3 ? 1 : 0;
    if (parameters == 0)
        return result;
    effect->mode = result != 0 ? (uint8)mode : 0;
    uint32 kind = effect->mode;
    if (kind == 1)
        SetSpiral(effect, parameters->spiral);
    else if (kind == 0)
        SetOrbit(effect, parameters->orbit);
    else if (kind == 2)
        InitializeFollowMotion();
    return AdvanceEmitter(effect);
}

uint32 ParticleTrails::CreateAnimationTrail(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x8007b280, "SLUS_008.06");
    uint32 animation_state = state + 0x234;
    uint32 resource = r_u32(object + 0x1c);
    sint32 animation = r_s16(animation_state + 6);
    uint32 animations = r_u32(resource + 0x10);
    bool special = ((uint32)animation ^ 0x32) == 0;
    uint32 descriptor = r_u32(animations + ((uint32)animation << 2));
    uint32 current = r_u16(object + 0x5e);
    uint32 length = r_u16(descriptor + 2);
    uint32 remaining = length - (current + 1);
    sint32 signed_remaining = (sint32)(remaining << 16) >> 16;
    if (!special || signed_remaining >= 0x21)
    {
        uint32 extent = special && signed_remaining >= 0x11 ? 0x10 : remaining;
        uint32 player = player_lifecycle.object_address;
        extent = (uint32)((sint32)(extent << 16) >> 16);
        TrailEmitter *effect = CreateEmitter(player, 1, extent, 0xc);
        if (effect == 0)
            return 0;
        uint32 radius;
        if (special)
        {
            sint32 elapsed = r_s32(animation_state + 8);
            if (elapsed < 0x78)
                radius = 0xc8 - r_u16(animation_state + 8);
            else
                radius = 0x50;
        }
        else
            radius = (r_u32(animation_state + 8) << 1) + 0x50;
        TrailMotion motion;
        motion.orbit.radius = (uint16)radius;
        motion.orbit.normal = (uint16)(game_random.Next() % 200);
        motion.orbit.angle = (uint16)(game_random.Next() % 4096);
        motion.orbit.step = (uint16)(game_random.Next() % 128 + 0x40);
        motion.orbit.offset[0] = 0;
        motion.orbit.offset[1] = 0;
        motion.orbit.offset[2] = 0x96;
        return ConfigureEmitter(effect, 0, &motion, 0x96);
    }
    uint32 linked = r_u32(animation_state);
    if (linked == 0)
        return 0;
    if (!special && r_s32(animation_state + 8) < 0x19)
        remaining = 0x19 - r_u16(animation_state + 8);
    uint32 player = player_lifecycle.object_address;
    uint32 extent = (uint32)((sint32)(remaining << 16) >> 16);
    TrailEmitter *effect = CreateEmitter(player, 1, extent, 0xc);
    if (effect == 0)
        return 0;
    player = player_lifecycle.object_address;
    uint16 origin[3];
    uint16 target[3];
    origin[0] = r_u16(player + 0x58);
    origin[1] = r_u16(player + 0x5a);
    origin[2] = (uint16)(r_u16(player + 0x5c) + 0x96);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        linked = r_u32(animation_state);
        uint32 position = r_u16(linked + 0x58 + axis * 2);
        uint32 offset = r_u16(linked + 0x128 + axis * 2);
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
    motion.spiral.elapsed = special ? 0 : (uint16)(r_u16(animation_state + 8) - 2);
    motion.spiral.radius = 0x78;
    motion.spiral.angle = (uint16)(game_random.Next() % 4096);
    motion.spiral.step = (uint16)(game_random.Next() % 128 + 0x40);
    return ConfigureEmitter(effect, 1, &motion, motion.spiral.step);
}

void ParticleTrails::AttachBirdEmitter(uint32 object, uint32 state)
{
    TrailEmitter *effect = CreateEmitter(object, 0, 2, 0x10);
    w_u32(state + 0x44, effect != 0 ? effect->token : 0);
    if (effect != 0)
    {
        static const uint8 color[3] = {0xe6, 0xe6, 0x78};
        static const TrailMotion motion = {0};
        uint32 result = ConfigureEmitter(effect, 2, &motion, 0);
        SetTrailColors(effect, color, color, result);
    }
}

static uint32 StopTrailAnimation(uint32 player)
{
    FUNCTION_MARKER(0x8007b188, "SLUS_008.06");
    uint32 flags = r_u32(player + 0x134);
    uint32 data = r_u32(player + 0x24);
    flags &= 0xffffffdf;
    w_u32(player + 0x134, flags);
    w_u32(data + 0x234, 0);
    w_u32(data + 0x23c, 0);
    return flags;
}

static uint32 SelectTrailAnimation(uint32 player, uint32 value, uint32 animation)
{
    FUNCTION_MARKER(0x8007b108, "SLUS_008.06");
    uint32 resource = r_u32(player + 0x1c);
    sint32 limit = r_s16(resource + 0xa);
    uint32 current = player_lifecycle.object_address;
    uint32 data = r_u32(current + 0x24);
    uint32 selected = (sint16)animation < limit ? animation : 0;
    if ((sint16)value < 0)
        return StopTrailAnimation(player);
    uint32 flags = r_u32(current + 0x134) | 0x20;
    w_u32(current + 0x134, flags);
    w_u16(data + 0x238, value);
    w_u16(data + 0x23a, selected);
    w_u32(data + 0x23c, 0);
    w_u16(current + 0x5e, 0);
    w_u16(current + 0x6e, selected);
    return flags;
}

uint32 ScriptTrailAnimation(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80018608, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 value = (uint32)r_s16(command + 4);
    uint32 animation = (uint32)r_s16(command + 6);
    SelectTrailAnimation(player, value, animation);
    return 2;
}

uint32 ParticleTrails::UpdateAnimation(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x8007b1a8, "SLUS_008.06");
    uint32 result = r_u32(object + 0x134) & 0x20;
    if (result == 0)
        return result;
    uint32 animation = r_u16(object + 0x6e);
    sint32 desired = r_s16(state + 0x23a);
    uint32 raw_desired = r_u16(state + 0x23a);
    if (animation != (uint32)desired)
    {
        uint32 resource = r_u32(object + 0x1c);
        w_u16(object + 0x6e, raw_desired);
        desired = r_s16(state + 0x23a);
        uint32 animations = r_u32(resource + 0x10);
        uint32 descriptor = r_u32(animations + ((uint32)desired << 2));
        sint32 length = r_s16(descriptor + 2);
        if (length != 0)
        {
            sint32 position = r_s32(state + 0x23c);
            uint32 remainder = (uint32)((sint64)position % length);
            w_u16(object + 0x5e, remainder);
        }
        else
        {
            uint32 position = r_u16(state + 0x23c);
            w_u16(object + 0x5e, position);
        }
    }
    uint32 next = r_u32(state + 0x23c) + 1;
    sint64 product = (sint64)(sint32)next * 0x55555556;
    uint32 sign = (uint32)((sint32)next >> 31);
    w_u32(state + 0x23c, next);
    uint32 high = (uint32)(product >> 32);
    result = high - sign;
    if (result * 3 == next - 1)
        return CreateAnimationTrail(object, state);
    return result;
}
