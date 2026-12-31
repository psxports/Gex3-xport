#include <stdlib.h>
#include <string.h>

#include "hd.h"
#include "particle_trails.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "game_functions.h"
#include "psx_gpu.h"
#include "vid.h"
#include "vid_psx_sampling.h"
#include "vid_shadow.h"

// project along an oblique light in the game's z-up world
#define G3_SHADOW_COORD "vec3 shadowCoord(vec3 p,vec4 origin){return vec3((p.xy+vec2(-0.85,0.45)*p.z-origin.xy)/origin.w,(origin.z-p.z)/32768.0);}"

static const char shadow_vertex[] = "layout(location=0)in vec4 aPos;layout(location=1)in vec2 aUV;layout(location=5)in uvec4 aTex;"
                                    "uniform sampler2D uAux0;uniform vec4 uDraw[1];out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out uvec4 tex;" G3_SHADOW_COORD "void main(){int bone=int(aTex.z)+int(aPos.w);vec4 local=vec4(aPos.xyz,1);"
                                    "vec3 p=vec3(dot(texelFetch(uAux0,ivec2(0,bone),0),local),dot(texelFetch(uAux0,ivec2(1,bone),0),local),dot(texelFetch(uAux0,ivec2(2,bone),0),local));"
                                    "gl_Position=vec4(shadowCoord(p,uDraw[0]),1);vUV=aUV;tex=aTex;vColor=vec4(1);vDepth=0.0;vFog=vec2(0);}";
static const char shadow_fragment[] = "flat in uvec4 tex;uint vidPsxWord(ivec2 p){uvec4 c=uvec4(floor(texelFetch(uTex,p,0)*vec4(31,31,31,1)+0.5));"
                                      "return c.r|(c.g<<5)|(c.b<<10)|(c.a<<15);}" VID_PSX_SAMPLING_GLSL "void main(){if((tex.w&1u)!=0u&&vidPsxDecode(tex.x,tex.y,ivec2(floor(vUV+0.5)))==0u)discard;outColor=vec4(0);}";

static const char model_vertex[] = "layout(location=0) in vec4 aPos; layout(location=1) in vec2 aUV;"
                                   "layout(location=2) in vec4 aColor; layout(location=3) in vec4 aNormal;"
                                   "layout(location=4) in vec4 aExtra; layout(location=5) in uvec4 aTex;"
                                   "uniform vec4 uDraw[15]; uniform sampler2D uAux0;"
                                   "out vec2 vUV; out vec4 vColor; out float vDepth; out vec2 vFog;"
                                   "flat out uvec4 tex; out vec3 eye;"
                                   "out vec3 worldPoint;void main(){"
                                   "int bone=max(0,int(aPos.w))+int(uDraw[3].w);vec4 local=vec4(aPos.xyz,1.0);"
                                   "vec4 world=vec4(dot(texelFetch(uAux0,ivec2(0,bone),0),local),"
                                   "dot(texelFetch(uAux0,ivec2(1,bone),0),local),dot(texelFetch(uAux0,ivec2(2,bone),0),local),1.0);"
                                   "if(aPos.w<0.0)world=vec4(aPos.xyz*(aPos.w<-1.0&&aPos.w>-4.0?16.0:1.0),1.0);"
                                   "if(aPos.w==-5.0)world=vec4(mix(aPos.xyz+aNormal.xyz/4096.0,aExtra.xyz,uDraw[10].w),1.0);if(aPos.w>=0.0&&aExtra.w>0.0)world.xyz+=2.0*(uDraw[13].w-dot(world.xyz,uDraw[13].xyz))*uDraw[13].xyz;"
                                   "worldPoint=world.xyz;eye=vec3(dot(uDraw[0],world),dot(uDraw[1],world),dot(uDraw[2],world));"
                                   "float z=eye.z*uDraw[3].z;float n=1.0,f=uDraw[4].z;"
                                   "gl_Position=vec4(eye.xy*uDraw[3].xy,((f+n)*z-2.0*f*n)/(f-n),z);"
                                   "if(aPos.w==-4.0){vec2 stepUV=vec2(uDraw[9].w,uDraw[10].w);vec2 offset=aUV;"
                                   "if(aNormal.w<0.0){vec4 b=vec4(aNormal.xyz,1);vec2 q=vec2(dot(uDraw[0],b),dot(uDraw[1],b))*uDraw[3].xy;"
                                   "float depth=dot(uDraw[2],b)*uDraw[3].z;vec2 dir=(q*z-gl_Position.xy*depth)/stepUV;"
                                   "offset=vec2(-dir.y,dir.x)*(aUV.x*aUV.y*0.5/max(length(dir),0.001));}gl_Position.xy+=offset*stepUV*z;}"
                                   "if(aPos.w==-2.0)gl_Position.z=gl_Position.w*0.999999;"
                                   "if(aPos.w==-3.0)gl_Position.z=z-2.0;"
                                   "vec3 normal=aNormal.xyz/4096.0;"
                                   "vec3 light=max(vec3(0.0),vec3(dot(uDraw[5].xyz,normal),dot(uDraw[6].xyz,normal),dot(uDraw[7].xyz,normal)));"
                                   "vec3 lit=uDraw[11].xyz+vec3(dot(uDraw[8].xyz,light),dot(uDraw[9].xyz,light),dot(uDraw[10].xyz,light));"
                                   "vColor=vec4(aColor.rgb*(aNormal.w>0.0?max(lit,vec3(0.0)):vec3(1.0)),1.0);"
                                   "vUV=aUV;tex=aTex;"
                                   "if((tex.w&64u)!=0u){vec3 n=aExtra.xyz;"
                                   "vec3 dir=vec3(dot(texelFetch(uAux0,ivec2(0,bone),0).xyz,n),dot(texelFetch(uAux0,ivec2(1,bone),0).xyz,n),dot(texelFetch(uAux0,ivec2(2,bone),0).xyz,n));"
                                   "vec2 reflected=vec2(dot(uDraw[0].xyz,dir),dot(uDraw[1].xyz,dir));"
                                   "vUV=vec2(0.5)+vec2(0.25,-0.25)*reflected;}"
                                   "if(aPos.w==-3.0)tex.w|=2u;if(aPos.w==-1.0)tex.w|=128u;vDepth=z;vFog=vec2(0.0);}";

// materials address 256-square pages directly, integer vertex UVs denote texel centers
static const char model_fragment[] = G3_SHADOW_COORD VID_SHADOW_SAMPLING_GLSL "uniform highp sampler2DArrayShadow uAux2;"
                                                                              "float silhouette(vec3 p,vec4 origin){if(origin.w==0.0)return 0.0;"
                                                                              "vec3 q=shadowCoord(p,origin)*0.5+0.5;"
                                                                              "vec2 gradient=vidShadowGradient(dFdx(q),dFdy(q));"
                                                                              "float edge=0.5-max(abs(q.x-0.5),abs(q.y-0.5));"
                                                                              "if(edge<=0.0||q.z<=0.0||q.z>=1.0)return 0.0;"
                                                                              "q.z-=0.00009;return smoothstep(0.0,0.06,edge)*(1.0-vidShadowTent3Array(uAux2,q,0.0,1.0/vec2(textureSize(uAux2,0).xy),gradient));}"
                                                                              "in vec3 worldPoint;uniform sampler2D uAux0,uAux1;uniform vec4 uDraw[15]; flat in uvec4 tex; in vec3 eye;"
                                                                              "uint vidPsxWord(ivec2 p){uvec4 c=uvec4(floor(texelFetch(uTex,p,0)*vec4(31,31,31,1)+0.5));"
                                                                              "return c.r|(c.g<<5)|(c.b<<10)|(c.a<<15);}" VID_PSX_SAMPLING_GLSL "void main(){float projected=silhouette(worldPoint,uDraw[14]);vec3 base=vColor.rgb/255.0;float coverageAlpha=1.0;bool mixedFace=false;"
                                                                              // preserve the terrain split plane without changing depth comparisons against actors
                                                                              "if((tex.w&128u)!=0u&&eye.z*uDraw[3].z<320.0)discard;"
                                                                              "if(dot(uDraw[12],vec4(worldPoint,1))<0.0){if(uDraw[9].w==0.0)discard;coverageAlpha=0.5;}"
                                                                              "if((tex.w&64u)!=0u){base=texture(uAux1,vUV).rgb*vColor.rgb/128.0;}"
                                                                              "else if((tex.w&1u)!=0u){uint nearest;"
                                                                              "vec4 albedo=vidPsxSample(vUV+0.5,tex.x,tex.y,ivec4(0,0,256,256),0u,(tex.w>>2)&3u,true,false,nearest);"
                                                                              "mixedFace=(tex.w&16u)!=0u&&(nearest&32768u)!=0u;"
                                                                              "if(albedo.a==0.0)discard;base=albedo.rgb*min(vColor.rgb,vec3(255.0))/128.0;}"
                                                                              "float shade=0.0;for(int i=0;i<int(uDraw[4].w);++i){"
                                                                              "if(i+1==int(uDraw[8].w))continue;"
                                                                              "vec4 ground=texelFetch(uAux0,ivec2(0,i),0);vec3 delta=(worldPoint-ground.xyz)/ground.w;"
                                                                              "vec4 surface=texelFetch(uAux0,ivec2(1,i),0);vec3 n=surface.xyz;n=dot(n,n)>0.01?normalize(n):vec3(0,0,1);"
                                                                              "float h=dot(delta,n);float coverage=(1.0-smoothstep(0.15,1.0,length(delta-h*n)))*(1.0-smoothstep(0.1,0.65,abs(h)));"
                                                                              "shade=max(shade,coverage*0.65);}base*=1.0-max(0.57*projected,shade);"
                                                                              "float d=max(length(eye),1.0),a=uDraw[4].x,b=uDraw[4].y;"
                                                                              "float fog=b>a?clamp(b*(d-a)/(d*(b-a)),0.0,1.0):0.0;"
                                                                              "if((tex.w&2u)!=0u){if(d<a)discard;fog=0.0;}if((tex.w&32u)!=0u)coverageAlpha=0.5;"
                                                                              "uint blend=(tex.x>>5)&3u;bool stp=(tex.w&8u)!=0u;"
                                                                              "float alpha=stp?(blend==0u?0.5:(blend==3u?0.25:1.0)):1.0;"
                                                                              "vec3 farColor=(stp||mixedFace)&&blend!=0u?vec3(0):vec3(uDraw[5].w,uDraw[6].w,uDraw[7].w);"
                                                                              "vec3 rgb=mix(clamp(base,0.0,1.0),farColor,fog)*uDraw[11].w;"
                                                                              "if(uDraw[8].w<0.0&&fog>0.0)rgb=mix(clamp(base,0.0,1.0)*uDraw[11].w,texelFetch(uAux1,ivec2(gl_FragCoord.xy),0).rgb,fog);"
                                                                              "if(mixedFace){if(blend==0u)coverageAlpha=0.5;"
                                                                              "else if(blend==2u)rgb=max(vec3(0),texelFetch(uAux1,ivec2(gl_FragCoord.xy),0).rgb-rgb);"
                                                                              "else{rgb*=blend==3u?0.25:1.0;alpha=0.0;}}"
                                                                              "outColor=vec4(rgb*coverageAlpha,alpha*coverageAlpha);}";

struct ModelDraw
{
    ModelDraw *next;
    uint32 serial;
    uint32 source;
    uint32 frame;
    uint32 count;
    uint32 segments;
    MATRIX *poses;
    VID_GEOMETRY *mesh;
    float uniforms[15][4];
    bool caster;
    bool projectile;
    bool sample_scene;
    bool display_map;
    bool reflected;
    uint32 first;
    float shadow[2][8];
    uint32 attachment;
    bool casts;
    uint32 shadow_index;
    bool side;
    bool screen;
    MATRIX local_view[2];
    Vector3s center;
    sint32 radius;
};

static ModelDraw *draws;
static uint32 generation;
static VID_SHADER *shader;
static VID_TEXTURE *vram;
static VID_TEXTURE *bones;
static VID_MATERIAL *material;
static VID_MATERIAL *scene_material;
static VID_TARGET *scene_color;
static VID_TARGET *wipe_target;
static VID_SHADER *overlay_shader;
static VID_MATERIAL *overlay_materials[5];
static VID_MATERIAL *sky_material;
static VID_MATERIAL *blend_materials[2][4];

struct SurfaceBatch
{
    VID_GEOMETRY *mesh;
    VID_VERTEX16 *vertices;
    uint32 count;
    uint32 capacity;
    uint32 dirty_first;
    uint32 dirty_end;

    void Append(const VID_VERTEX16 &vertex)
    {
        if (count == capacity)
        {
            capacity = capacity ? capacity * 2 : 4096;
            VID_GEOMETRY *next = vid_mesh_create_16(capacity);
            VID_VERTEX16 *data = vid_mesh_data_16(next);
            if (!data)
                abort();
            if (count)
                memcpy(data, vertices, count * sizeof(*vertices));
            vid_mesh_free(mesh);
            mesh = next;
            vertices = data;
            dirty_first = 0;
            dirty_end = count;
        }
        if (memcmp(&vertices[count], &vertex, sizeof(vertex)))
        {
            if (!dirty_end || dirty_first > count)
                dirty_first = count;
            if (dirty_end <= count)
                dirty_end = count + 1;
            vertices[count] = vertex;
        }
        ++count;
    }

    void Commit()
    {
        if (dirty_end)
            vid_mesh_commit_range(mesh, dirty_first, dirty_end - dirty_first);
        dirty_end = 0;
    }
};

static SurfaceBatch overlay;

struct OverlayRun
{
    uint32 first;
    uint32 count;
    uint32 mode;
};

static OverlayRun *runs;
static uint32 run_count;
static uint32 run_capacity;
static uintptr world_first, world_end, transition_first;
static VID_TARGET *previous_image;
static sint32 previous_width, previous_height;
static VID_RECT wipe;
static bool wiping;

void hd_release_frame()
{
    vid_target_free(previous_image);
    previous_image = 0;
    previous_width = previous_height = 0;
}

void hd_transition_begin()
{
    const FrameBuffers &buffers = game_progress.frame_buffers;
    uint32 next = buffers.Page(buffers.active_packets).next;
    transition_first = (uintptr)buffers.Packets<uint32>(next, 0);
    wiping = false;
}

void hd_wipe(uint32 left, uint32 top, uint32 right, uint32 bottom)
{
    if (left > right || right > 512 || top > bottom || bottom > 240)
        return;
    wiping = true;
    wipe.x = left;
    wipe.y = top;
    wipe.w = right - left;
    wipe.h = bottom - top;
}

static bool RestoreStrip(sint32 x, sint32 y, sint32 right, sint32 bottom, sint32 width, sint32 height)
{
    VID_RECT dst = {x * width / 512, y * height / 240, 0, 0};
    dst.w = right * width / 512 - dst.x;
    dst.h = bottom * height / 240 - dst.y;
    if (dst.w <= 0 || dst.h <= 0)
        return true;
    VID_RECT src = {x * previous_width / 512, y * previous_height / 240, 0, 0};
    src.w = right * previous_width / 512 - src.x;
    src.h = bottom * previous_height / 240 - src.y;
    vid_viewport(dst);
    if (!previous_image || src.w <= 0 || src.h <= 0)
        return vid_clear_viewport(0, 0, 0, 0) != 0;
    return vid_blit_target_region(previous_image, src, 0) != 0;
}

static uintptr trail_first, trail_end;
static SurfaceBatch trails;
static VID_MATERIAL *trail_material;
static VID_MATERIAL *effect_materials[5];
static SurfaceBatch effect_batch;
static uintptr effect_first, effect_end;
static uint32 frozen_effects;

struct EffectSample
{
    VID_VERTEX16 vertices[4];
    uint32 count;
    uint32 depth;
    uint32 frame;
    bool blend;
    EffectSample *next;
};

static EffectSample samples[hd_effect_capacity];
static EffectSample *effect_head;
static OverlayRun effect_runs[hd_effect_capacity * 2];
static uint32 effect_run_count;

void hd_effect_reset(uint32 slot)
{
    if (slot >= hd_effect_capacity)
        abort();
    samples[slot].frame = 0;
}

void hd_effect(uint32 slot, const MATRIX &transform, const uint16 points[][3], const uint32 *uv, uint32 count, uint32 color, uint32 depth)
{
    if (slot >= hd_effect_capacity)
        abort();
    EffectSample &sample = samples[slot];
    bool reuse = sample.frame && sample.frame + 1 == generation && sample.count == count;
    if (sample.frame == generation)
        abort();
    sample.count = count;
    sample.depth = depth;
    sample.frame = generation;
    sample.blend = (color & 0x02000000) != 0;
    for (uint32 i = 0; i < count; ++i)
    {
        VID_VERTEX16 v = {};
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            float value = (float)transform.t[axis];
            for (uint32 j = 0; j < 3; ++j)
            {
                value += transform.m[axis][j] / 4096.0f * (sint16)points[i][j];
            }
            v.extra[axis] = value;
            float last = reuse ? sample.vertices[i].extra[axis] : value;
            sint32 whole = (sint32)last;
            v.pos[axis] = (sint16)whole;
            v.n[axis] = (sint16)((last - whole) * 4096.0f);
        }
        v.pos[3] = -5;
        memcpy(v.color, &color, 3);
        if (uv)
        {
            v.uv[0] = uv[i] & 255;
            v.uv[1] = (uv[i] >> 8) & 255;
            v.tex[0] = (uint16)(uv[1] >> 16);
            v.tex[1] = (uint16)(uv[0] >> 16);
            v.tex[3] = 1;
        }
        sample.vertices[i] = v;
    }
    // equal-depth effects prepend like original ordering table links
    EffectSample **link = &effect_head;
    while (*link && (*link)->depth > depth)
    {
        link = &(*link)->next;
    }
    sample.next = *link;
    *link = &sample;
}

static void AppendEffect(const EffectSample &sample, uint32 mode, uint16 classification)
{
    if (!effect_run_count || effect_runs[effect_run_count - 1].mode != mode)
    {
        OverlayRun &run = effect_runs[effect_run_count++];
        run.first = effect_batch.count;
        run.mode = mode;
        run.count = 0;
    }
    static const uint8 order[6] = {0, 1, 2, 2, 1, 3};
    uint32 size = sample.count == 4 ? 6 : 3;
    for (uint32 i = 0; i < size; ++i)
    {
        VID_VERTEX16 vertex = sample.vertices[order[i]];
        vertex.tex[3] |= classification;
        effect_batch.Append(vertex);
    }
    effect_runs[effect_run_count - 1].count += size;
}

void hd_effect_boundary(bool start)
{
    const FrameBuffers &buffers = game_progress.frame_buffers;
    uint32 next = buffers.Page(buffers.active_packets).next;
    uintptr address = (uintptr)buffers.Packets<uint32>(next, 0);
    if (start)
    {
        effect_first = address;
        return;
    }
    effect_end = address;
    for (EffectSample *sample = effect_head; sample; sample = sample->next)
    {
        if (sample->blend && sample->vertices[0].tex[3])
            AppendEffect(*sample, 0, 4);
        uint32 mode = (sample->vertices[0].tex[0] >> 5) & 3;
        AppendEffect(*sample, sample->blend ? mode + 1 : 0, sample->blend ? 8 : 0);
    }
}

void hd_trail_boundary(bool start)
{
    const FrameBuffers &buffers = game_progress.frame_buffers;
    uint32 next = buffers.Page(buffers.active_packets).next;
    uintptr address = (uintptr)buffers.Packets<uint32>(next, 0);
    if (start)
        trail_first = address;
    else
        trail_end = address;
}

void hd_trail(const TrailParticle &particle, bool line, uint32 size)
{
    // emitted endpoints stay fixed in world space while the camera interpolates
    static const uint8 corners[] = {0, 1, 2, 2, 1, 3};
    for (uint32 i = 0; i < 6; ++i)
    {
        VID_VERTEX16 dst = {};
        uint32 corner = corners[i];
        bool end = line && (corner & 1);
        for (uint32 j = 0; j < 3; ++j)
        {
            dst.pos[j] = (sint16)(end ? particle.end[j] : particle.start[j]);
            dst.n[j] = (sint16)(end ? particle.start[j] : particle.end[j]);
            dst.color[j] = particle.color[j];
        }
        dst.pos[3] = -4;
        dst.uv[0] = line ? (end ? -1 : 1) : (corner & 1 ? (sint16)(size + 2) : 0);
        dst.uv[1] = line ? (corner & 2 ? 1 : -1) : (corner & 2 ? (sint16)(size + 1) : 0);
        dst.n[3] = line ? -1 : 0;
        trails.Append(dst);
    }
}

void hd_world_boundary(bool start)
{
    const FrameBuffers &buffers = game_progress.frame_buffers;
    uint32 next = buffers.Page(buffers.active_packets).next;
    uintptr address = (uintptr)buffers.Packets<uint32>(next, 0);
    if (start)
        world_first = address;
    else
        world_end = address;
}

static void AppendOverlay(const GpuDrawPrimitive &primitive, uint32 mode, uint32 coverage)
{
    if (!run_count || runs[run_count - 1].mode != mode)
    {
        if (run_count == run_capacity)
        {
            run_capacity = run_capacity ? run_capacity * 2 : 128;
            runs = (OverlayRun *)realloc(runs, sizeof(OverlayRun) * run_capacity);
            if (!runs)
                abort();
        }
        OverlayRun &run = runs[run_count++];
        run.first = overlay.count;
        run.mode = mode;
        run.count = 0;
    }
    static const uint8 order[6] = {0, 1, 2, 2, 1, 3};
    // the observer can split a screen quad into two triangles
    uint32 corners = 0;
    for (uint32 i = 0; i < primitive.count; ++i)
    {
        const GpuDrawVertex &point = primitive.vertex[i];
        sint32 y = point.y - (sint32)game_progress.render_buffer * 256;
        if ((point.x == 0 || point.x == 512) && (y == 0 || y == 240))
            ++corners;
    }
    uintptr packet = (uintptr)gpu_draw_observer_source(0);
    bool transition = transition_first && packet >= transition_first && packet < world_first;
    bool fullscreen = transition || (!(primitive.flags & GPU_DRAW_TEXTURE) && corners == primitive.count);
    uint32 count = primitive.count == 3 ? 3 : 6;
    for (uint32 i = 0; i < count; ++i)
    {
        const GpuDrawVertex &v = primitive.vertex[order[i]];
        VID_VERTEX16 dst = {};
        dst.pos[0] = (sint16)v.x;
        dst.pos[3] = fullscreen;
        dst.pos[1] = (sint16)(v.y - (sint32)game_progress.render_buffer * 256);
        dst.uv[0] = (sint16)v.u;
        dst.uv[1] = (sint16)v.v;
        uint32 rgb = (primitive.flags & GPU_DRAW_RAW) ? 0x808080 : v.rgb;
        dst.color[0] = (uint8)(rgb >> 16);
        dst.color[1] = (uint8)(rgb >> 8);
        dst.color[2] = (uint8)rgb;
        dst.color[3] = mode == 1 ? 128 : mode == 4 ? 64 : 255;
        dst.tex[0] = primitive.page;
        dst.tex[1] = primitive.clut;
        dst.tex[2] = (uint16)coverage;
        dst.tex[3] = (primitive.flags & GPU_DRAW_TEXTURE) != 0;
        dst.rect[0] = (uint16)primitive.texture_window;
        dst.rect[1] = (uint16)(primitive.texture_window >> 16);
        overlay.Append(dst);
    }
    runs[run_count - 1].count += count;
}

static void ObserveOverlay(void *, const GpuDrawPrimitive *primitive)
{
    if (!primitive)
        return;
    uintptr source = (uintptr)gpu_draw_observer_source(0);
    uintptr background = (uintptr)&game_progress.frame_buffers.effects.transition;
    if (source >= background && source < background + sizeof(POLY_F4))
        return;
    if ((source >= world_first && source < world_end) || (source >= trail_first && source < trail_end))
        return;
    if (primitive->count != 2 && source >= effect_first && source < effect_end)
        return;
    GpuDrawPrimitive line;
    if (primitive->count == 2)
    {
        line = *primitive;
        line.count = 4;
        sint32 dx = line.vertex[1].x - line.vertex[0].x;
        sint32 dy = line.vertex[1].y - line.vertex[0].y;
        for (uint32 i = 0; i < 2; ++i)
        {
            line.vertex[i + 2] = line.vertex[i];
            if (abs(dx) >= abs(dy))
                ++line.vertex[i + 2].y;
            else
                ++line.vertex[i + 2].x;
        }
        primitive = &line;
    }
    if (primitive->count != 3 && primitive->count != 4)
        return;
    bool blend = (primitive->flags & GPU_DRAW_BLEND) != 0;
    if (blend && (primitive->flags & GPU_DRAW_TEXTURE) && !(primitive->page & 0x60))
    {
        AppendOverlay(*primitive, 1, 0);
        return;
    }
    if (blend && (primitive->flags & GPU_DRAW_TEXTURE))
        AppendOverlay(*primitive, 0, 1);
    AppendOverlay(*primitive, blend ? 1 + ((primitive->page >> 5) & 3) : 0, blend ? 2 : 0);
}

void hd_overlay_begin()
{
    overlay.count = run_count = 0;
    if (game_progress.play_mode == 6)
        effect_first = effect_end = trail_first = trail_end = world_first = world_end = 0;
    gpu_set_draw_observer(ObserveOverlay, 0);
}

void hd_overlay_end()
{
    gpu_set_draw_observer(0, 0);
}

static void PrepareOverlay()
{
    static const char vertex[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;layout(location=2) in vec4 aColor;"
                                 "layout(location=5) in uvec4 aTex;layout(location=6) in uvec2 aRect;uniform vec4 uDraw[1];"
                                 "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out uvec4 tex;flat out uint windowBits;"
                                 "void main(){vUV=aUV;vColor=vec4(aColor.rgb*uDraw[0].y,aColor.a/255.0);tex=aTex;"
                                 "windowBits=aRect.x|(aRect.y<<16);vDepth=0.0;vFog=vec2(0);"
                                 "gl_Position=vec4((aPos.x/256.0-1.0)*mix(uDraw[0].x,1.0,aPos.w),1.0-aPos.y/120.0,0,1);}";
    static const char fragment[] = "flat in uvec4 tex;flat in uint windowBits;"
                                   "uint vidPsxWord(ivec2 p){uvec4 c=uvec4(floor(texelFetch(uTex,p,0)*vec4(31,31,31,1)+0.5));"
                                   "return c.r|(c.g<<5)|(c.b<<10)|(c.a<<15);}" VID_PSX_SAMPLING_GLSL "void main(){float alpha=vColor.a;vec3 base=vColor.rgb/255.0;if(tex.w!=0u){"
                                   "ivec2 mask=ivec2(windowBits&31u,(windowBits>>5)&31u)*8;"
                                   "ivec2 offset=ivec2((windowBits>>10)&31u,(windowBits>>15)&31u)*8;"
                                   "ivec2 p=(ivec2(floor(vUV))&~mask)|(offset&mask);"
                                   "uint word=vidPsxDecode(tex.x,tex.y,p);if((word&32768u)==0u)alpha=1.0;vec4 c=vidPsxColor(word,tex.z,false);if(c.a==0.0)discard;"
                                   "base=c.rgb*vColor.rgb/128.0;}outColor=vec4(base,alpha);}";
    overlay_shader = vid_shader_create(vertex, fragment);
    const uint32 blends[5] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
    for (uint32 i = 0; i < 5; ++i)
    {
        overlay_materials[i] = vid_mat_create();
        VID_MATERIAL_DATA *data = vid_mat_data(overlay_materials[i]);
        data->texture = vram;
        data->shader = overlay_shader;
        data->blend = blends[i];
        vid_mat_commit(overlay_materials[i]);
    }
}

static bool DrawOverlay(sint32 width, sint32 height, float fade)
{
    float params[4] = {height * 4.0f / (width * 3.0f), fade, 0, 0};
    vid_uniforms(params, 1);
    for (uint32 i = 0; i < run_count; ++i)
    {
        const OverlayRun &run = runs[i];
        if (!vid_draw(overlay.mesh, run.first, run.count, overlay_materials[run.mode]))
            return false;
    }
    return true;
}

static SurfaceBatch blends[2][4];
static SurfaceBatch casters;
static const uint32 shadow_size = 2048;
static VID_TARGET *shadow_target;
static VID_SHADER *shadow_shader;
static VID_MATERIAL *shadow_material;
static uint32 shadow_generation;
static SurfaceBatch sky;
static SurfaceBatch terrain;

static uint32 ClipMask(const float *clip, const float camera[5][4])
{
    float z = clip[2];
    return (clip[0] < -z ? 1 : 0) | (clip[0] > z ? 2 : 0) | (clip[1] < -z ? 4 : 0) | (clip[1] > z ? 8 : 0) | (z < 1 ? 16 : 0) | (z > camera[4][2] ? 32 : 0);
}

struct TerrainRange
{
    uint32 first;
    Vector3s minimum, maximum;

    bool Visible(const float camera[5][4]) const
    {
        uint32 outside = 63;
        for (uint32 corner = 0; corner < 8 && outside; ++corner)
        {
            float clip[3];
            for (uint32 row = 0; row < 3; ++row)
            {
                float sum = camera[row][3];
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    float point = (corner & (1 << axis)) ? maximum.component[axis] : minimum.component[axis];
                    sum += camera[row][axis] * point;
                }
                clip[row] = sum * camera[3][row];
            }
            outside &= ClipMask(clip, camera);
        }
        return !outside;
    }
};

static TerrainRange *ranges;
static uint32 range_count, range_capacity;
static VID_INDEX *indices;
static uint32 index_capacity, index_count;

void hd_leaf(const TerrainNode &node)
{
    if (range_count == range_capacity)
    {
        range_capacity = range_capacity ? range_capacity * 2 : 256;
        ranges = (TerrainRange *)realloc(ranges, range_capacity * sizeof(*ranges));
        if (!ranges)
            abort();
    }
    TerrainRange &range = ranges[range_count++];
    range.first = terrain.count;
    range.minimum = node.minimum;
    range.maximum = node.maximum;
}

static void SelectTerrain(const float camera[5][4])
{
    if (!terrain.count)
    {
        index_count = 0;
        return;
    }
    bool changed = false;
    if (terrain.count > index_capacity)
    {
        vid_index_free(indices);
        index_capacity = terrain.capacity;
        indices = vid_index_create(index_capacity);
        changed = true;
    }
    uint32 *out = vid_index_data(indices);
    if (!out)
        abort();
    uint32 used = 0;
    for (uint32 i = 1; i <= range_count; ++i)
    {
        if (!ranges[i - 1].Visible(camera))
            continue;
        uint32 end = i == range_count ? terrain.count : ranges[i].first;
        for (uint32 j = ranges[i - 1].first; j < end; ++j)
        {
            if (changed || used >= index_count || out[used] != j)
            {
                out[used] = j;
                changed = true;
            }
            ++used;
        }
    }
    if (used && (changed || used != index_count))
        vid_index_commit(indices, used);
    index_count = used;
}

void hd_surface(const HdSurfaceVertex *vertices, uint32 count, bool reverse, sint16 layer)
{
    SurfaceBatch &batch = layer == -2 ? sky : terrain;
    bool translucent = (vertices[0].color & 0x02000000) != 0;
    static const uint8 order[2][6] = {
        {0, 1, 2, 2, 1, 3},
        {0, 2, 1, 1, 2, 3},
    };
    for (uint32 k = 0; k < (count == 4 ? 6u : 3u); ++k)
    {
        const HdSurfaceVertex &v = vertices[order[reverse][k]];
        VID_VERTEX16 dst = {};
        dst.pos[0] = v.x;
        dst.pos[1] = v.y;
        dst.pos[2] = v.z;
        dst.pos[3] = layer;
        dst.uv[0] = v.uv & 255;
        dst.uv[1] = (v.uv >> 8) & 255;
        memcpy(dst.color, &v.color, 4);
        dst.tex[0] = (uint16)(vertices[1].uv >> 16);
        dst.tex[1] = (uint16)(vertices[0].uv >> 16);
        dst.tex[3] = 1;
        if (translucent)
        {
            dst.tex[3] |= 4;
            batch.Append(dst);
            dst.tex[3] = 9;
            blends[layer == -2 ? 0 : 1][(dst.tex[0] >> 5) & 3].Append(dst);
        }
        else
            batch.Append(dst);
    }
}

static uint32 bone_capacity;
static uint32 row_versions[GPU_VRAM_HEIGHT];

static void FreeDraw(ModelDraw *draw)
{
    vid_mesh_free(draw->mesh);
    free(draw->poses);
    free(draw);
}

void hd_release_models()
{
    while (draws)
    {
        ModelDraw *next = draws->next;
        FreeDraw(draws);
        draws = next;
    }
    for (uint32 layer = 0; layer < 2; ++layer)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            vid_mesh_free(blends[layer][i].mesh);
            blends[layer][i] = SurfaceBatch();
            vid_mat_free(blend_materials[layer][i]);
            blend_materials[layer][i] = 0;
        }
    }
    vid_mesh_free(casters.mesh);
    casters = SurfaceBatch();
    shadow_generation = 0;
    vid_mat_free(shadow_material);
    shadow_material = 0;
    vid_shader_free(shadow_shader);
    shadow_shader = 0;
    vid_mesh_free(sky.mesh);
    vid_mesh_free(terrain.mesh);
    vid_index_free(indices);
    indices = 0;
    index_capacity = index_count = 0;
    free(ranges);
    ranges = 0;
    range_count = range_capacity = 0;
    sky = SurfaceBatch();
    terrain = SurfaceBatch();
    memset(samples, 0, sizeof(samples));
    wiping = false;
    effect_run_count = 0;
    vid_mesh_free(effect_batch.mesh);
    effect_batch = SurfaceBatch();
    vid_mat_free(trail_material);
    trail_material = 0;
    vid_mesh_free(trails.mesh);
    trails = SurfaceBatch();
    vid_mat_free(sky_material);
    sky_material = 0;
    vid_mat_free(scene_material);
    scene_material = 0;
    vid_target_free(scene_color);
    scene_color = 0;
    vid_target_free(wipe_target);
    wipe_target = 0;
    vid_mat_free(material);
    for (uint32 i = 0; i < 5; ++i)
    {
        vid_mat_free(effect_materials[i]);
        effect_materials[i] = 0;
        vid_mat_free(overlay_materials[i]);
        overlay_materials[i] = 0;
    }
    vid_target_free(shadow_target);
    shadow_target = 0;
    vid_tex_free(vram);
    vid_tex_free(bones);
    vid_shader_free(shader);
    vid_shader_free(overlay_shader);
    overlay_shader = 0;
    vid_mesh_free(overlay.mesh);
    overlay = SurfaceBatch();
    free(runs);
    runs = 0;
    run_capacity = run_count = 0;
    material = 0;
    vram = bones = 0;
    shader = 0;
    bone_capacity = 0;
    hd_camera.valid = false;
}

void hd_begin_capture()
{
    ModelDraw **link = &draws;
    while (*link)
    {
        ModelDraw *draw = *link;
        if (draw->frame != generation)
        {
            *link = draw->next;
            FreeDraw(draw);
        }
        else
            link = &draw->next;
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        blends[0][i].count = blends[1][i].count = 0;
    }
    effect_first = effect_end = 0;
    effect_head = 0;
    effect_run_count = effect_batch.count = 0;
    trail_first = trail_end = 0;
    trails.count = 0;
    range_count = sky.count = terrain.count = 0;
    ++generation;
}

static void BuildModel(ModelDraw &draw, const LevelModel &model, bool palette, bool display_map)
{
    draw.sample_scene = false;
    draw.display_map = display_map;
    const ModelFace *faces = level_res.Faces(model.faces, model.face_count);
    const ModelVertex *vertices = level_res.Vertices(model.vertices, model.vertex_count);
    uint16 *segments = (uint16 *)calloc(model.vertex_count, sizeof(uint16));
    if (!segments)
        abort();
    uint32 remaining = model.vertex_count;
    for (uint32 i = 0; i < draw.segments; ++i)
    {
        const ModelSegment &segment = level_res.Segment(model.segs + i * sizeof(ModelSegment));
        if (segment.last_vertex < 0)
            continue;
        segment.CheckProjectionRange(model.vertex_count, remaining);
        for (sint32 j = segment.first_vertex; j <= segment.last_vertex; ++j)
        {
            segments[j] = (uint16)i;
        }
    }
    const uint32 *colors = palette && model.vertex_colors ? level_res.VertexColors(model) : 0;
    uint32 size = (draw.reflected ? 6 : 3) * model.face_count;
    if (!draw.mesh)
        draw.mesh = vid_mesh_create_16(size);
    uint32 first = size, end = 0;
    VID_VERTEX16 *out = vid_mesh_data_16(draw.mesh);
    if (!out)
        abort();
    for (sint32 i = 0; i < model.face_count; ++i)
    {
        const ModelFace &face = faces[i];
        const ModelTextureFrame *tex = (face.flags & 2) ? level_res.FindModelTexture(face.material) : 0;
        uint32 color = tex ? tex->color : face.material;
        for (uint32 k = 0; k < 3; ++k)
        {
            uint32 index = face.indices[k];
            if (index >= model.vertex_count)
                abort();
            const ModelVertex &vertex = vertices[index];
            VID_VERTEX16 dst = {};
            dst.pos[0] = vertex.x;
            dst.pos[1] = vertex.y;
            dst.pos[2] = vertex.z;
            dst.pos[3] = segments[index];
            if (tex)
            {
                dst.uv[0] = tex->uv[k] & 255;
                dst.uv[1] = (tex->uv[k] >> 8) & 255;
                dst.tex[0] = (uint16)(tex->uv[1] >> 16);
                dst.tex[1] = (uint16)(tex->uv[0] >> 16);
                dst.tex[3] = 1;
            }
            if (color & 0x02000000)
            {
                if (!tex)
                    dst.tex[3] |= 32;
                else
                {
                    dst.tex[3] |= 16;
                    if ((dst.tex[0] & 0x60) == 0x40)
                        draw.sample_scene = true;
                }
            }
            if (display_map && tex && (face.flags & 0x10) && !(face.flags & 0x20))
            {
                const sint16 *direction = ModelNormal(vertex.normal);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    dst.extra[axis] = direction[axis] / 4096.0f;
                }
                dst.tex[3] = (color & 0x02000000) ? 96 : 64;
                draw.sample_scene = true;
            }
            memcpy(dst.color, &color, 4);
            if (colors && tex && (face.flags & 1))
                memcpy(dst.color, &colors[index], 4);
            else if (!(face.flags & 8))
            {
                const sint16 *normal = ModelNormal((face.flags & 1) ? vertex.normal : face.normal);
                memcpy(dst.n, normal, 3 * sizeof(sint16));
                dst.n[3] = 1;
            }
            if (memcmp(&out[draw.count], &dst, sizeof(dst)))
            {
                if (first > draw.count)
                    first = draw.count;
                end = draw.count + 1;
                out[draw.count] = dst;
            }
            ++draw.count;
        }
    }
    if (draw.reflected)
    {
        // keep both windings in one color submission
        uint32 original = draw.count;
        for (uint32 i = 0; i < original; i += 3)
        {
            for (uint32 j = 0; j < 3; ++j)
            {
                VID_VERTEX16 copy = out[i + 2 - j];
                copy.extra[3] = 1.0f;
                if (memcmp(&out[draw.count], &copy, sizeof(copy)))
                {
                    if (first > draw.count)
                        first = draw.count;
                    end = draw.count + 1;
                    out[draw.count] = copy;
                }
                ++draw.count;
            }
        }
    }
    free(segments);
    if (end)
        vid_mesh_commit_range(draw.mesh, first, end - first);
}

void hd_capture_actor(const ObjectRenderState &actor, uint32 source, const MATRIX *borrowed, uint32 attachment, const MATRIX *screen)
{
    const LevelModel &model = level_res.Model(source);
    if (model.face_count <= 0 || model.seg_count <= 0 || !model.vertex_count)
        return;
    if (borrowed && model.seg_count != 1)
        abort();
    ModelDraw *draw = draws;
    while (draw && (draw->serial != actor.serial || draw->attachment != attachment || draw->source != source || draw->frame == generation))
    {
        draw = draw->next;
    }
    if (!draw)
    {
        draw = (ModelDraw *)calloc(1, sizeof(ModelDraw));
        if (!draw)
            abort();
        draw->next = draws;
        draws = draw;
        draw->serial = actor.serial;
        draw->source = source;
        draw->attachment = attachment;
        draw->segments = model.seg_count;
        draw->poses = (MATRIX *)calloc(2 * draw->segments, sizeof(MATRIX));
        if (!draw->poses)
            abort();
    }
    const ModelReflectionPlane *plane = game_progress.model_reflection_plane;
    bool mirror = plane && !screen && !attachment && ((actor.flags & 0x20000000) || (level_res.Resource(actor.resource)->event_flags & 0x00800000));
    if (draw->reflected != mirror)
    {
        vid_mesh_free(draw->mesh);
        draw->mesh = 0;
        draw->reflected = mirror;
    }
    draw->first = 0;
    if (mirror)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            draw->uniforms[13][i] = plane->normal.component[i] / 4096.0f;
        }
        draw->uniforms[13][3] = plane->offset * 2.0f;
        if ((actor.flags & 0x20000000) && (actor.event_flags & 0x40000000))
            draw->first = 3 * model.face_count;
    }
    bool display_map = actor.layer > (sint32)game_progress.level_bindings.Level().environment_count && !(actor.render_flags & 0x20);
    if (!draw->mesh || model.tex_anim || draw->display_map != display_map)
    {
        draw->count = 0;
        BuildModel(*draw, model, (level_res.Resource(actor.resource)->event_flags & 0x00400000) != 0, display_map);
    }
    const MATRIX *pose = borrowed ? borrowed : game_progress.frame_buffers.MatrixSpan(actor.matrices, draw->segments);
    const MATRIX *last = draw->poses + draw->segments;
    if (!draw->frame || !hd_camera.valid || hd_discontinuity((float)pose->t[0] - last->t[0], (float)pose->t[1] - last->t[1], (float)pose->t[2] - last->t[2], hd_camera.output.far_clip))
    {
        last = pose;
        draw->casts = false;
    }
    memcpy(draw->poses, last, draw->segments * sizeof(MATRIX));
    memcpy(draw->poses + draw->segments, pose, draw->segments * sizeof(MATRIX));
    memset(draw->uniforms[12], 0, sizeof(draw->uniforms[12]));
    if (screen)
    {
        draw->local_view[0] = draw->screen && last != pose ? draw->local_view[1] : *screen;
        draw->local_view[1] = *screen;
    }
    draw->screen = screen != 0;
    const LevelCodeBinding *binding = actor.event_handler.Binding();
    draw->projectile = !screen && !attachment && binding && binding->definition && binding->definition->IsProjectile();
    bool articulated = model.seg_count > 1 && binding;
    draw->caster = !screen && (!actor.serial || attachment || (actor.event_flags & 0x40) || level_res.Resource(actor.resource)->anims || articulated);
    draw->radius = model.radius;
    draw->side = false;
    draw->frame = generation;
    if (draw->casts)
        memcpy(draw->shadow[0], draw->shadow[1], sizeof(draw->shadow[0]));
    else
        draw->shadow[0][3] = 0;
    draw->casts = false;
    // retain a landing marker even when the original altitude cutoff hides the blob
    if (!actor.serial && !screen && !attachment && (actor.ground_pos.xyz.x || actor.ground_pos.xyz.y || actor.ground_pos.xyz.z))
        hd_shadow(actor, 100.0f);
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 shift = (i & 1) * 16;
        draw->uniforms[5 + i / 3][i % 3] = (sint16)(xport_gte_read_control(8 + i / 2) >> shift) / 4096.0f;
        draw->uniforms[8 + i / 3][i % 3] = (sint16)(xport_gte_read_control(16 + i / 2) >> shift) / 4096.0f;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        draw->uniforms[11][i] = (sint32)xport_gte_read_control(13 + i) / 4096.0f;
    }
}

void hd_capture_side(const ObjectRenderState &actor, uint32 model)
{
    // capture the extra field of view without invoking game callbacks or touching GTE state
    const LevelLighting &lights = game_progress.level_bindings.Level().Lighting();
    if ((uint32)actor.light_idx >= lights.count)
        return;
    hd_capture_actor(actor, model);
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || draw->serial != actor.serial || draw->source != model || draw->attachment)
            continue;
        draw->side = true;
        const ObjectLighting &light = lights.Row(actor.light_idx);
        const MATRIX &root = draw->poses[draw->segments];
        float scale = (actor.flags & 0x200000) ? game_progress.level_scale / 4096.0f : 1.0f;
        for (uint32 row = 0; row < 3; ++row)
        {
            draw->center.component[row] = actor.pose.pos.component[row];
            for (uint32 col = 0; col < 3; ++col)
            {
                float sum = 0;
                for (uint32 k = 0; k < 3; ++k)
                {
                    float direction = light.direction.m[row][k] / 4096.0f;
                    if (actor.light_src && row == 2)
                        direction = actor.light_dir.component[k] / 4096.0f * actor.light_intensity / 4096.0f;
                    sum += direction * root.m[k][col] / 4096.0f;
                }
                draw->uniforms[5 + row][col] = sum;
                float color = actor.light_src && col == 2 ? actor.light_src->color[row] / 256.0f : light.color.m[row][col] / 4096.0f;
                draw->uniforms[8 + row][col] = scale * color;
            }
        }
        break;
    }
}

void hd_clip_actor(const ObjectRenderState &actor, const MATRIX &surface)
{
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || draw->serial != actor.serial || draw->attachment)
            continue;
        for (uint32 i = 0; i < 3; ++i)
        {
            draw->uniforms[12][i] = surface.m[2][i] / 4096.0f;
        }
        draw->uniforms[12][3] = (float)surface.t[2];
        draw->uniforms[9][3] = (actor.flags & 0x40000000) ? 0.0f : 1.0f;
        break;
    }
}

void hd_shadow(const ObjectRenderState &actor, float radius)
{
    // only the player needs a landing marker in addition to the projected silhouette
    if (actor.serial || radius <= 0.0f)
        return;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || draw->serial != actor.serial || draw->attachment || draw->screen)
            continue;
        float *ground = draw->shadow[1];
        ground[0] = actor.ground_pos.xyz.x;
        ground[1] = actor.ground_pos.xyz.y;
        ground[2] = actor.ground_pos.xyz.z;
        ground[3] = radius < 100.0f ? 100.0f : radius;
        ground[7] = 0.0f;
        ground[4] = actor.surface_n.xyz.x / 4096.0f;
        ground[5] = actor.surface_n.xyz.y / 4096.0f;
        ground[6] = actor.surface_n.xyz.z / 4096.0f;
        if (draw->shadow[0][3] <= 0)
            memcpy(draw->shadow[0], ground, sizeof(draw->shadow[0]));
        draw->casts = true;
        break;
    }
}

static void UploadVram(bool initial)
{
    uint16 *pixels = (uint16 *)vid_tex_data(vram);
    uint32 first = GPU_VRAM_HEIGHT;
    uint32 last = 0;
    for (uint32 y = 0; y < GPU_VRAM_HEIGHT; ++y)
    {
        uint32 version = gpu_vram_row_version(y);
        if (!initial && version == row_versions[y])
            continue;
        row_versions[y] = version;
        if (first > y)
            first = y;
        last = y;
        for (uint32 x = 0; x < GPU_VRAM_WIDTH; ++x)
        {
            uint32 i = y * GPU_VRAM_WIDTH + x;
            uint16 word = VRAM[i];
            pixels[i] = (uint16)(((word & 31) << 11) | ((word & 992) << 1) | ((word & 31744) >> 9) | (word >> 15));
        }
    }
    if (first <= last)
        vid_tex_commit_rows(vram, first, last + 1 - first);
}

static void PrepareModels(uint32 count)
{
    bool initial = !shader;
    if (initial)
    {
        shadow_target = vid_target_create_depth_array(shadow_size, 1);
        shadow_shader = vid_shader_create(shadow_vertex, shadow_fragment);
        shadow_material = vid_mat_create();
        if (!shadow_target || !shadow_shader || !shadow_material)
            abort();
        shader = vid_shader_create(model_vertex, model_fragment);
        vram = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
        material = vid_mat_create();
        sky_material = vid_mat_create();
        trail_material = vid_mat_create();
        PrepareOverlay();
        if (!shader || !vram || !material || !trail_material || !sky_material || !overlay_shader)
            abort();
    }
    UploadVram(initial);
    if (count > bone_capacity)
    {
        bone_capacity = count + 128;
        VID_TEXTURE *old = bones;
        bones = vid_tex_create_fmt(3, bone_capacity, VID_RGBA32F);
        if (!bones)
            abort();
        VID_MATERIAL_DATA *depth = vid_mat_data(shadow_material);
        depth->shader = shadow_shader;
        depth->texture = vram;
        depth->aux[0] = bones;
        depth->depth_test = depth->depth_write = 1;
        depth->depth_compare = VID_DEPTH_LEQUAL;
        depth->depth_bias_slope = 2.0f;
        depth->depth_bias_units = 4.0f;
        vid_mat_commit(shadow_material);
        VID_MATERIAL_DATA *data = vid_mat_data(material);
        data->aux[2] = vid_target_texture(shadow_target);
        data->texture = vram;
        data->aux[0] = bones;
        data->shader = shader;
        data->depth_test = 1;
        data->depth_write = 1;
        data->blend = VID_BLEND_PREMULTIPLIED;
        data->cull = 2;
        vid_mat_commit(material);
        VID_MATERIAL_DATA *backdrop = vid_mat_data(sky_material);
        backdrop->texture = vram;
        backdrop->shader = shader;
        backdrop->aux[0] = bones;
        vid_mat_commit(sky_material);
        VID_MATERIAL_DATA *trail = vid_mat_data(trail_material);
        trail->texture = vram;
        trail->shader = shader;
        trail->aux[0] = bones;
        trail->depth_test = 1;
        vid_mat_commit(trail_material);
        for (uint32 i = 0; i < 5; ++i)
        {
            VID_MATERIAL *&pass = effect_materials[i];
            if (!pass)
                pass = vid_mat_create();
            VID_MATERIAL_DATA *state = vid_mat_data(pass);
            state->texture = vram;
            state->shader = shader;
            state->aux[0] = bones;
            state->blend = vid_mat_data(overlay_materials[i])->blend;
            state->depth_test = 1;
            vid_mat_commit(pass);
        }
        static const uint32 modes[] = {VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
        for (uint32 layer = 0; layer < 2; ++layer)
        {
            for (uint32 i = 0; i < 4; ++i)
            {
                VID_MATERIAL *&pass = blend_materials[layer][i];
                if (!pass)
                    pass = vid_mat_create();
                VID_MATERIAL_DATA *state = vid_mat_data(pass);
                state->texture = vram;
                state->shader = shader;
                state->aux[0] = bones;
                state->aux[2] = vid_target_texture(shadow_target);
                state->blend = modes[i];
                state->depth_test = layer;
                state->cull = layer ? 2 : 0;
                vid_mat_commit(pass);
            }
        }
        vid_tex_free(old);
    }
}

static void WritePose(float *out, const MATRIX &a, const MATRIX &b, float phase)
{
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 col = 0; col < 3; ++col)
        {
            float start = (float)a.m[row][col];
            *out++ = (start + (b.m[row][col] - start) * phase) / 4096.0f;
        }
        float start = (float)a.t[row];
        *out++ = start + (b.t[row] - start) * phase;
    }
}

static bool DrawBlended(uint32 layer, const float *uniforms)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        SurfaceBatch &batch = blends[layer][i];
        if (!batch.count)
            continue;
        vid_uniforms(uniforms, 15);
        if (!vid_draw(batch.mesh, 0, batch.count, blend_materials[layer][i]))
            return false;
    }
    return true;
}

void hd_reset_history()
{
    frozen_effects = generation;
    hd_camera.previous = hd_camera.current;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        draw->local_view[0] = draw->local_view[1];
        memcpy(draw->poses, draw->poses + draw->segments, draw->segments * sizeof(MATRIX));
        memcpy(draw->shadow[0], draw->shadow[1], sizeof(draw->shadow[0]));
    }
}

// glass and subtractive faces sample the scene before this model
static bool DrawActor(const ModelDraw &draw)
{
    if (draw.sample_scene && !vid_capture_target_color(scene_color))
        return false;
    vid_uniforms(&draw.uniforms[0][0], 15);
    return vid_draw(draw.mesh, draw.first, draw.count - draw.first, draw.sample_scene ? scene_material : material) != 0;
}

// reject triangles outside a common clip plane using the interpolated color pass transforms
static bool ProjectileVisible(const ModelDraw &draw, const float *pose)
{
    const VID_VERTEX16 *vertices = vid_mesh_data_16(draw.mesh);
    uint32 count = draw.reflected ? draw.count / 2 : draw.count;
    uint32 outside = 63;
    for (uint32 i = 0; i < count; ++i)
    {
        const VID_VERTEX16 &vertex = vertices[i];
        const float *bone = pose + 12 * vertex.pos[3];
        float world[3], clip[3];
        for (uint32 row = 0; row < 3; ++row, bone += 4)
        {
            world[row] = bone[0] * vertex.pos[0] + bone[1] * vertex.pos[1] + bone[2] * vertex.pos[2] + bone[3];
        }
        for (uint32 row = 0; row < 3; ++row)
        {
            const float *view = draw.uniforms[row];
            clip[row] = (view[0] * world[0] + view[1] * world[1] + view[2] * world[2] + view[3]) * draw.uniforms[3][row];
        }
        outside &= ClipMask(clip, draw.uniforms);
        if (!outside)
            return true;
        if (i % 3 == 2)
            outside = 63;
    }
    return false;
}

// repack when a projectile crosses the screen edge between logic updates
static bool RenderShadows(const float *pose, float *origin)
{
    bool rebuild = shadow_generation != generation;
    if (rebuild)
        casters.count = 0;
    float low[2] = {1e9f, 1e9f}, high[2] = {-1e9f, -1e9f};
    float center_z = 0;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || !draw->caster || draw->first)
            continue;
        uint32 base = (uint32)draw->uniforms[3][3];
        const float *center = pose + 12 * base;
        if (low[0] > high[0] || (!draw->serial && !draw->attachment))
            center_z = center[11];
        float projected[2] = {center[3] - 0.85f * center[11], center[7] + 0.45f * center[11]};
        float margin = 1.5f * draw->radius + 128.0f;
        for (uint32 axis = 0; axis < 2; ++axis)
        {
            if (low[axis] > projected[axis] - margin)
                low[axis] = projected[axis] - margin;
            if (high[axis] < projected[axis] + margin)
                high[axis] = projected[axis] + margin;
        }
        if (!rebuild)
            continue;
        // immutable VID meshes release their CPU copy after upload
        const VID_VERTEX16 *vertices = vid_mesh_data_16(draw->mesh);
        if (!vertices)
            return false;
        uint32 count = draw->reflected ? draw->count / 2 : draw->count;
        for (uint32 i = 0; i < count; ++i)
        {
            VID_VERTEX16 vertex = vertices[i];
            vertex.tex[2] = (uint16)base;
            casters.Append(vertex);
        }
    }
    shadow_generation = generation;
    if (!casters.count)
        return true;
    casters.Commit();
    // fit all visible casters, snapping scale and translation to the depth grid
    float span = high[0] - low[0];
    if (span < high[1] - low[1])
        span = high[1] - low[1];
    float texel = (float)(sint32)(span * 1.16f / shadow_size + 1.0f);
    if (texel < 4.0f)
        texel = 4.0f;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        origin[axis] = (float)(sint32)((low[axis] + high[axis]) * 0.5f / texel) * texel;
    }
    origin[2] = center_z;
    origin[3] = texel * (shadow_size / 2);
    if (!vid_begin(0, 0, 0))
        return false;
    if (!vid_target_select_depth_layer(shadow_target, 0))
    {
        vid_cancel();
        return false;
    }
    VID_RECT bounds = {0, 0, shadow_size, shadow_size};
    vid_viewport(bounds);
    vid_uniforms(origin, 1);
    if (!vid_draw(casters.mesh, 0, casters.count, shadow_material))
    {
        vid_cancel();
        return false;
    }
    return vid_end() != 0;
}

bool hd_present(const HdView &view, float phase, float fade)
{
    uint32 count = 0;
    bool capture = false;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame == generation)
        {
            count += draw->segments + (draw->casts ? 1 : 0);
            capture |= draw->sample_scene;
        }
    }
    sint32 width, height;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return true;
    PrepareModels(count ? count : 1);
    for (uint32 i = 0; i < 4; ++i)
    {
        blends[0][i].Commit();
        blends[1][i].Commit();
    }
    effect_batch.Commit();
    trails.Commit();
    sky.Commit();
    terrain.Commit();
    float *pose = (float *)vid_tex_data(bones);
    float camera[5][4] = {};
    for (uint32 i = 0; i < 3; ++i)
    {
        memcpy(camera[i], view.view.m[i], sizeof(float) * 3);
        camera[i][3] = view.view.t[i];
    }
    float focal = view.focal_length / 120.0f;
    camera[3][0] = focal * view.scale[0] * height / width;
    camera[3][1] = -focal * view.scale[1];
    camera[3][2] = view.scale[2];
    camera[4][0] = view.fog_near;
    camera[4][1] = view.fog_far;
    camera[4][2] = view.far_clip;
    SelectTerrain(camera);
    uint32 offset = 0;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || !draw->casts)
            continue;
        for (uint32 i = 0; i < 8; ++i)
        {
            float start = draw->shadow[0][i];
            pose[offset * 12 + i] = start + (draw->shadow[1][i] - start) * phase;
        }
        draw->shadow_index = ++offset;
    }
    uint32 shadow_count = offset;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation)
            continue;
        float(*u)[4] = draw->uniforms;
        memcpy(u, camera, sizeof(camera));
        u[11][3] = fade;
        u[3][3] = (float)offset;
        u[4][3] = (float)shadow_count;
        if (draw->screen)
        {
            WritePose(&u[0][0], draw->local_view[0], draw->local_view[1], phase);
            u[3][0] = view.focal_length * height / (192.0f * width);
            u[3][1] = -focal;
            u[3][2] = 1.0f;
            u[4][0] = u[4][1] = u[4][3] = 0;
        }
        u[8][3] = draw->casts ? (float)draw->shadow_index : 0.0f;
        for (uint32 i = 0; i < 3; ++i)
        {
            u[5 + i][3] = view.object_color[i];
        }
        for (uint32 i = 0; i < draw->segments; ++i)
        {
            WritePose(pose + 12 * offset++, draw->poses[i], draw->poses[i + draw->segments], phase);
        }
        if (draw->projectile && !draw->first)
        {
            bool visible = ProjectileVisible(*draw, pose + 12 * (offset - draw->segments));
            if (draw->caster != visible)
                shadow_generation = 0;
            draw->caster = visible;
        }
    }
    vid_tex_commit_rows(bones, 0, count);
    float origin[4] = {};
    if (!RenderShadows(pose, origin))
        return false;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        memcpy(draw->uniforms[14], origin, sizeof(origin));
        if (draw->screen || draw->caster || draw->attachment)
            draw->uniforms[14][3] = 0;
    }
    overlay.Commit();
    if (!wiping && !previous_image)
        previous_image = vid_target_create();
    bool overlay_fog = view.fog_overlay && index_count;
    capture |= overlay_fog;
    if (capture)
    {
        if (!scene_color)
            scene_color = vid_target_create();
        if (!scene_material)
            scene_material = vid_mat_create();
        if (wiping && !wipe_target)
            wipe_target = vid_target_create();
        if (!scene_color || !scene_material || !vid_prepare_target(scene_color, width, height))
            return false;
        VID_MATERIAL_DATA *state = vid_mat_data(scene_material);
        *state = *vid_mat_data(material);
        state->aux[1] = vid_target_texture(scene_color);
        vid_mat_commit(scene_material);
    }
    if (!vid_begin(view.background[0] * fade, view.background[1] * fade, view.background[2] * fade))
        return false;
    VID_TARGET *target = wiping ? wipe_target : previous_image;
    if ((!wiping || capture) && (!target || !vid_target_select(target)))
    {
        vid_cancel();
        return false;
    }
    VID_RECT viewport = {0, 0, width, height};
    vid_viewport(viewport);
    float world[15][4] = {};
    world[11][3] = fade;
    memcpy(world, camera, sizeof(camera));
    if (sky.count)
    {
        world[4][0] = world[4][1] = 0;
        vid_uniforms(&world[0][0], 15);
        if (!vid_draw(sky.mesh, 0, sky.count, sky_material))
        {
            vid_cancel();
            return false;
        }
    }
    if (!DrawBlended(0, &world[0][0]))
    {
        vid_cancel();
        return false;
    }
    // render the distant copy before fog samples the background behind the detailed mesh
    uint32 distant = range_count ? ranges[0].first : terrain.count;
    if (distant)
    {
        memcpy(world, camera, sizeof(camera));
        vid_uniforms(&world[0][0], 15);
        if (!vid_draw(terrain.mesh, 0, distant, material) || !vid_clear_depth())
        {
            vid_cancel();
            return false;
        }
    }
    if (index_count)
    {
        memcpy(world, camera, sizeof(camera));
        memcpy(world[14], origin, sizeof(origin));
        world[4][3] = (float)shadow_count;
        // the original subtractive fog overlay reveals the sky behind distant terrain
        if (overlay_fog)
        {
            if (!vid_capture_target_color(scene_color))
            {
                vid_cancel();
                return false;
            }
            world[8][3] = -1.0f;
        }
        for (uint32 i = 0; i < 3; ++i)
        {
            world[5 + i][3] = view.terrain_color[i];
        }
        vid_uniforms(&world[0][0], 15);
        vid_pass(overlay_fog ? scene_material : material);
        if (!vid_submit(terrain.mesh, indices, 0, index_count))
        {
            vid_cancel();
            return false;
        }
    }
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || draw->screen)
            continue;
        if (draw->side)
        {
            TerrainRange bounds = {};
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 lo = draw->center.component[axis] - draw->radius;
                sint32 hi = draw->center.component[axis] + draw->radius;
                bounds.minimum.component[axis] = (sint16)(lo < -32768 ? -32768 : lo);
                bounds.maximum.component[axis] = (sint16)(hi > 32767 ? 32767 : hi);
            }
            if (!bounds.Visible(camera))
                continue;
        }
        if (!DrawActor(*draw))
        {
            vid_cancel();
            return false;
        }
    }
    world[8][3] = 0;
    if (!DrawBlended(1, &world[0][0]))
    {
        vid_cancel();
        return false;
    }
    world[14][3] = 0;
    if (effect_run_count)
    {
        memcpy(world, camera, sizeof(camera));
        world[10][3] = frozen_effects == generation ? 1.0f : phase;
        for (uint32 i = 0; i < effect_run_count; ++i)
        {
            const OverlayRun &run = effect_runs[i];
            vid_uniforms(&world[0][0], 15);
            if (!vid_draw(effect_batch.mesh, run.first, run.count, effect_materials[run.mode]))
            {
                vid_cancel();
                return false;
            }
        }
    }
    if (trails.count)
    {
        memcpy(world, camera, sizeof(camera));
        world[4][0] = world[4][1] = 0;
        world[9][3] = height / (192.0f * width);
        world[10][3] = -1.0f / 120.0f;
        vid_uniforms(&world[0][0], 15);
        if (!vid_draw(trails.mesh, 0, trails.count, trail_material))
        {
            vid_cancel();
            return false;
        }
    }
    bool cleared = false;
    for (ModelDraw *draw = draws; draw; draw = draw->next)
    {
        if (draw->frame != generation || !draw->screen)
            continue;
        if (!cleared && !vid_clear_depth())
        {
            vid_cancel();
            return false;
        }
        cleared = true;
        if (!DrawActor(*draw))
        {
            vid_cancel();
            return false;
        }
    }
    if (!DrawOverlay(width, height, fade))
    {
        vid_cancel();
        return false;
    }
    if (wiping && (!RestoreStrip(0, 0, wipe.x, 240, width, height) || !RestoreStrip(wipe.x + wipe.w, 0, 512, 240, width, height) || !RestoreStrip(wipe.x, 0, wipe.x + wipe.w, wipe.y, width, height) || !RestoreStrip(wipe.x, wipe.y + wipe.h, wipe.x + wipe.w, 240, width, height)))
    {
        vid_cancel();
        return false;
    }
    if (!vid_end())
        return false;
    if (!wiping)
    {
        previous_width = width;
        previous_height = height;
    }
    return true;
}
