#ifndef G3_PARTICLE_TRAILS_H
#define G3_PARTICLE_TRAILS_H

#include "xport.h"

struct TrailParticle
{
    TrailParticle *next;
    uint16 start[3];
    uint16 line;
    uint16 end[3];
    uint16 lifetime;
    uint8 color[3];
};

struct TrailEmitter
{
    TrailEmitter *next;
    uint32 token;
    uint32 object;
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
    uint16 origin[3];
    uint16 direction[3];
};

struct ParticleTrails
{
    TrailParticle particles[128];
    TrailParticle *available;
    TrailParticle *active;
    TrailEmitter emitters[24];
    TrailEmitter *available_emitters;
    TrailEmitter *active_emitters;
    uint32 first_token;

    void Initialize();
    uint32 Reserve();
    uint32 Reset();
    uint32 ResetEmitterList();
    void Emit(const TrailEmitter &emitter);
    void SetBirdLifetime(uint32 token, uint16 lifetime);
    void Draw(uint32 game, uint32 order_table);
    void UpdateEmitters();
    TrailEmitter *CreateEmitter(uint32 object, uint32 line, uint32 lifetime, uint32 particle_lifetime);
    uint32 UpdateAnimation(uint32 object, uint32 state);
    uint32 CreateAnimationTrail(uint32 object, uint32 state);
    void AttachBirdEmitter(uint32 object, uint32 state);
};

extern ParticleTrails particle_trails;
void InitializeFollowMotion();
uint32 ScriptTrailAnimation(uint32 object, uint32 command, uint32 guest_stack);

#endif
