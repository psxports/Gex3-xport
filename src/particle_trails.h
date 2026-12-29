#ifndef PARTICLE_TRAILS_H
#define PARTICLE_TRAILS_H

#include "game_vectors.h"
#include "xport.h"

struct ObjectSlot;

struct TrailParticle
{
    TrailParticle *next;
    uint16 start[3];
    uint16 line;
    uint16 end[3];
    uint16 lifetime;
    uint8 color[3];
};

struct TrailOrbit;
struct TrailSpiral;
union TrailMotion;

struct TrailEmitter
{
    TrailEmitter *next;
    const ObjectSlot *source;
    uint16 position[3];
    uint16 previous[3];
    uint16 lifetime;
    uint16 line;
    uint8 color[3];
    uint8 target[3];
    uint8 mode;
    uint8 particle_lifetime;
    uint16 radius;
    uint16 normal;
    uint16 angle;
    uint16 angle_step;
    uint16 motion_step;
    uint16 origin[3];
    Vector3s direction;

    static uint32 SetColors(TrailEmitter *effect, const uint8 *start_rgb, const uint8 *target_rgb, uint32 no_effect_result);
    static uint32 Configure(TrailEmitter *effect, uint32 mode, const TrailMotion *parameters, uint32 no_effect_result);
    uint32 Advance();
    uint32 SetOrbit(const TrailOrbit &orbit);
    uint32 OrbitObject();
    uint32 SetSpiral(const TrailSpiral &spiral);
    uint32 AdvanceSpiral();
    static void InitializeFollowMotion(void);
    uint32 FollowObject();
};

struct ParticleTrails
{
    TrailParticle particles[128];
    TrailParticle *available;
    TrailParticle *active;

    enum
    {
        emitter_count = 24
    };

    TrailEmitter emitters[emitter_count];
    TrailEmitter *available_emitters;
    TrailEmitter *active_emitters;

    void Initialize();
    uint32 ResetEmitterList();
    uint32 Reserve();
    uint32 Reset();
    void Emit(const TrailEmitter &emitter);
    void SetBirdLifetime(uint32 slot, uint16 lifetime);
    void Draw(uint32 order_table);
    void UpdateEmitters();
    TrailEmitter *CreateEmitter(const ObjectSlot *source, uint32 line, uint32 lifetime, uint32 particle_lifetime);
    uint32 UpdateAnimation(ObjectSlot &slot);
    uint32 CreateAnimationTrail(ObjectSlot &slot);
    void AttachBirdEmitter(const ObjectSlot &bird, uint32 &slot);
};

extern ParticleTrails particle_trails;

#endif
