#ifndef G3_HD_H
#define G3_HD_H

#include "psx.h"

class GameProgress;

struct FrameClock
{
    uint64 cursor;
    uint64 sampled;

    void Reset(uint64 now);
    uint32 Begin(uint64 now, bool &reset);
    void Commit();
    float Phase(uint64 now, float fraction) const;
};

struct HdCamera
{
    VECTORF position;
    QUATF rotation;
    float scale[3];
    float focal_length;
    uint32 mode;
};

struct HdView
{
    MATRIXF view;
    VECTORF position;
    float scale[3];
    float focal_length;
    float far_clip;
    float fog_near;
    float fog_far;
    bool fog_overlay;
    float background[3];
    float terrain_color[3];
    float object_color[3];
};

struct HdCameraHistory
{
    HdCamera previous;
    HdCamera current;
    HdView output;
    bool enabled;
    bool valid;

    void Capture(const GameProgress &game);
    void Sample(float phase);
};

extern HdCameraHistory hd_camera;

inline bool hd_discontinuity(float x, float y, float z, float range)
{
    // cut on a jump exceeding a quarter of the visible depth in one tick
    return range > 0 && 16.0f * (x * x + y * y + z * z) > range * range;
}

struct ObjectRenderState;

struct HdSurfaceVertex
{
    sint16 x, y, z;
    uint32 uv;
    uint32 color;
};

enum
{
    hd_effect_capacity = 512
};

void hd_effect_reset(uint32 slot);
void hd_effect(uint32 slot, const MATRIX &transform, const uint16 points[][3], const uint32 *uv, uint32 count, uint32 color, uint32 depth);
void hd_effect_boundary(bool start);
struct TrailParticle;
void hd_trail(const TrailParticle &particle, bool line, uint32 size);
void hd_trail_boundary(bool start);
struct TerrainNode;
void hd_leaf(const TerrainNode &node);
void hd_surface(const HdSurfaceVertex *vertices, uint32 count, bool reverse, sint16 layer);
void hd_capture_world(const GameProgress &game);
void hd_begin_capture();
void hd_reset_history();
void hd_capture_actor(const ObjectRenderState &actor, uint32 model, const MATRIX *borrowed = 0, uint32 attachment = 0, const MATRIX *screen = 0);
void hd_capture_side(const ObjectRenderState &actor, uint32 model);
void hd_clip_actor(const ObjectRenderState &actor, const MATRIX &surface);
void hd_transition_begin();
void hd_wipe(uint32 left, uint32 top, uint32 right, uint32 bottom);
void hd_release_frame();
void hd_world_boundary(bool start);
void hd_overlay_begin();
void hd_overlay_end();
void hd_shadow(const ObjectRenderState &actor, float radius);
bool hd_present(const HdView &view, float phase, float fade = 1.0f);
void hd_release_models();

#endif
