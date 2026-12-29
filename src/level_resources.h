#ifndef LEVEL_RESOURCES_H
#define LEVEL_RESOURCES_H

#include <stddef.h>

#include "game_vectors.h"
#include "archive_directory.h"
#include "path_cursor.h"

struct ScriptFields;
struct ObjectEventHandler;
struct ProjectedVertex;
struct PacketPage;
struct ObjectSlot;

struct ModelReflectionPlane
{
    Vector3s normal;
    sint16 offset;

    uint32 Reflect(MATRIX &destination, const MATRIX &source) const;
};

typedef char ModelReflectionPlaneSize[sizeof(ModelReflectionPlane) == 8 && offsetof(ModelReflectionPlane, offset) == 6 ? 1 : -1];

struct TerrainNode
{
    Vector3s minimum;
    Vector3s maximum;
    uint8 flags;
    uint8 face_count;
    uint16 radius;
    uint32 first_child_or_faces;
    uint32 second_child;

    uint32 OverlapsSphere(const uint16 *position, uint32 sphere_radius) const;
};

typedef char TerrainNodeSize[sizeof(TerrainNode) == 24 ? 1 : -1];
typedef char TerrainNodeLinkOffset[offsetof(TerrainNode, first_child_or_faces) == 16 ? 1 : -1];

struct TerrainVertex
{
    sint16 x, y, z;
    uint16 color;

    uint32 PackedXY() const
    {
        return (uint16)x | ((uint32)(uint16)y << 16);
    }

    uint32 PackedZ() const
    {
        return (uint16)z | ((uint32)color << 16);
    }
};

typedef char TerrainVertexSize[sizeof(TerrainVertex) == 8 ? 1 : -1];

struct VisibilityNode
{
    uint32 center_xy;
    uint32 center_z_radius;
    uint32 placements;
    sint16 placement_count;
    uint16 flags;
    uint32 lights;
    sint16 light_count;
    uint16 reserved_16;
};

struct VisibilityChildren
{
    uint32 child0;
    uint32 child1;
};

struct ObjectRenderState;

struct LevelLight
{
    bool IntersectsObject(const ObjectRenderState &actor) const;

    uint32 reserved_links[2];
    uint8 color[3];
    uint8 flags;
    uint16 center[3];
    uint16 radius;

    uint32 PackedXY() const
    {
        return (uint32)center[0] | ((uint32)center[1] << 16);
    }

    uint32 PackedZRadius() const
    {
        return (uint32)center[2] | ((uint32)radius << 16);
    }
};

struct SpotlightParameters
{
    uint16 position[3];
    Vector3s axis;
    sint16 threshold;
    sint16 scale;
};

typedef char SpotlightLayout[sizeof(SpotlightParameters) == 16 && offsetof(SpotlightParameters, threshold) == 12 ? 1 : -1];
typedef char VisibilityNodeLayout[sizeof(VisibilityNode) == 24 && offsetof(VisibilityNode, flags) == 14 ? 1 : -1];
typedef char VisibilityChildLayout[sizeof(VisibilityChildren) == 8 ? 1 : -1];
typedef char LevelLightLayout[sizeof(LevelLight) == 20 && offsetof(LevelLight, reserved_links) == 0 && offsetof(LevelLight, flags) == 11 ? 1 : -1];

struct TerrainHeader
{
    uint32 root;
    uint8 reserved_04[0x10];
    uint32 placements;
    uint32 vertex_count;
    uint32 color_count;
    uint32 face_count;
    uint32 reserved_24;
    uint32 sequence_count;
    uint32 n_count;
    uint32 vertices;
    uint32 colors;
    uint32 faces;
    uint32 sequences;
    uint32 ns;
    uint32 texs;
    uint32 tex_moves;
    uint32 visibility_root;
    uint32 stream_count;
    uint32 streams;
};

typedef char TerrainHeaderSize[sizeof(TerrainHeader) == 88 ? 1 : -1];
typedef char TerrainFaceCountOffset[offsetof(TerrainHeader, face_count) == 0x20 ? 1 : -1];
typedef char TerrainFacesOffset[offsetof(TerrainHeader, faces) == 0x38 ? 1 : -1];
typedef char TerrainSequenceCountOffset[offsetof(TerrainHeader, sequence_count) == 0x28 ? 1 : -1];
typedef char TerrainStreamsOffset[offsetof(TerrainHeader, streams) == 0x54 ? 1 : -1];
typedef char TerrainVertexOffset[offsetof(TerrainHeader, vertices) == 0x30 ? 1 : -1];
typedef char TerrainMovesOffset[offsetof(TerrainHeader, tex_moves) == 0x48 ? 1 : -1];

struct EnvironmentMap
{
    uint8 left;
    uint8 top;
    uint16 pal;
    uint8 right;
    uint8 bottom;
    uint16 page;
    uint32 reserved_08[2];
    sint16 weight;
    sint16 scale;

    uint32 SetDisplayEnvironmentMap();
    uint32 SetRandomEnvironmentPalette();
};

typedef char EnvironmentMapLayout[sizeof(EnvironmentMap) == 20 && offsetof(EnvironmentMap, scale) == 18 ? 1 : -1];

// encoded level header, including the fields used during loading
struct LevelSurfaceMaterial;

struct ObjectLighting
{
    MATRIX direction;
    MATRIX color;
};

struct LevelLighting
{
    uint32 ambient;
    uint32 count;
    uint32 rows;

    ObjectLighting &Row(uint32 index) const;
};

typedef char LevelLightingLayout[sizeof(LevelLighting) == 12 && offsetof(ObjectLighting, color) == 32 && sizeof(ObjectLighting) == 64 ? 1 : -1];

struct SceneGroup
{
    uint16 flags;
    uint16 triangle_count;
    uint32 vertices;
    uint32 triangles;
    uint32 center_xy;
    uint32 center_z_radius;
    uint32 vertex_count;
};

typedef char SceneGroupSize[sizeof(SceneGroup) == 24 ? 1 : -1];

struct LevelHeader
{
    uint32 root;
    uint32 lighting;
    uint32 version;
    uint32 reserved_0c;
    uint32 spotlight_count;
    uint32 spotlights;
    uint8 reserved_18[8];
    uint32 scene_grp_count;
    uint32 scene_grps;
    uint16 start_position[3];
    uint16 reserved_2e;
    sint32 item_goal;
    uint32 reserved_34;
    uint32 reserved_38;
    uint32 resources;
    uint8 far_color[4];
    uint8 background_color[4];
    uint8 background_far_color[4];
    uint16 fog_far;
    uint16 fog_near;
    uint32 blend;
    uint32 depth_buckets;
    uint8 reserved_58[8];
    uint32 level_parameter;
    uint8 reserved_64[8];
    sint32 minimum_height;
    uint32 flags;
    uint32 start_script;
    uint32 tv_script;
    uint32 placement_count;
    uint32 placements;
    uint32 tex_moves;
    uint8 reserved_88[8];
    uint32 name;
    uint32 cold_model_name;
    uint8 reserved_98[12];
    uint32 font_name;
    uint32 counter_resets;
    uint32 reserved_ac;
    uint16 start_heading;
    uint16 reserved_b2;
    uint32 category_scripts[3];
    uint32 entry_scripts[3];
    uint32 category_goals[3];
    uint32 category_names[3];
    uint32 item_count;
    uint32 reserved_e8;
    uint32 reserved_ec;
    uint32 materials;
    uint32 environment_maps;
    uint32 environment_count;
    uint32 reserved_fc;
    uint32 ordering_bucket_count;
    uint32 depth_bucket_shift;
    uint32 reserved_108;
    uint32 n_count;

    EnvironmentMap &Environment(uint32 index) const;
    void SelectHudEnvironment() const;
    uint32 ResetScriptCounters(uint32 prev_result) const;
    const LevelSurfaceMaterial *SurfaceMaterials() const;
    const LevelSurfaceMaterial &SurfaceMaterial(uint32 face_flags) const;

    const LevelLighting &Lighting() const;

    uint32 RenderSceneMesh(PacketPage &page, uint32 ordering_table) const;
};

typedef char LevelSpotlightsOffset[offsetof(LevelHeader, spotlights) == 0x14 ? 1 : -1];
typedef char LevelParameterOffset[offsetof(LevelHeader, level_parameter) == 0x60 ? 1 : -1];
typedef char SceneGroupsOffset[offsetof(LevelHeader, scene_grps) == 0x24 ? 1 : -1];
typedef char LevelMaterialsOffset[offsetof(LevelHeader, materials) == 0xf0 ? 1 : -1];
typedef char LevelEnvironmentOffset[offsetof(LevelHeader, environment_maps) == 0xf4 ? 1 : -1];
typedef char LevelHeaderSize[sizeof(LevelHeader) == 0x110 ? 1 : -1];
typedef char StartPositionOffset[offsetof(LevelHeader, start_position) == 0x28 ? 1 : -1];
typedef char ItemGoalOffset[offsetof(LevelHeader, item_goal) == 0x30 ? 1 : -1];
typedef char MinimumHeightOffset[offsetof(LevelHeader, minimum_height) == 0x6c ? 1 : -1];
typedef char ColdModelNameOffset[offsetof(LevelHeader, cold_model_name) == 0x94 ? 1 : -1];
typedef char StartHeadingOffset[offsetof(LevelHeader, start_heading) == 0xb0 ? 1 : -1];
typedef char LevelReservedOffset[offsetof(LevelHeader, reserved_ec) == 0xec ? 1 : -1];
typedef char FogFarOffset[offsetof(LevelHeader, fog_far) == 0x4c ? 1 : -1];
typedef char BlendOffset[offsetof(LevelHeader, blend) == 0x50 ? 1 : -1];
typedef char StartScriptOffset[offsetof(LevelHeader, start_script) == 0x74 ? 1 : -1];
typedef char PlacementCountOffset[offsetof(LevelHeader, placement_count) == 0x7c ? 1 : -1];
typedef char LevelMovesOffset[offsetof(LevelHeader, tex_moves) == 0x84 ? 1 : -1];
typedef char LevelNameOffset[offsetof(LevelHeader, name) == 0x90 ? 1 : -1];

typedef char CategoryScriptOffset[offsetof(LevelHeader, category_scripts) == 0xb4 ? 1 : -1];
typedef char CategoryGoalOffset[offsetof(LevelHeader, category_goals) == 0xcc ? 1 : -1];
typedef char CategoryNameOffset[offsetof(LevelHeader, category_names) == 0xd8 ? 1 : -1];
typedef char CounterResetsOffset[offsetof(LevelHeader, counter_resets) == 0xa8 ? 1 : -1];
typedef char EntryScriptsOffset[offsetof(LevelHeader, entry_scripts) == 0xc0 ? 1 : -1];

struct PathTracks
{
    uint32 position;
    uint32 rotation;
    uint32 scale;
    uint32 reserved;
    PathCursor cursors[3];

    static PathTracks &FromLevel(uint32 address);
    uint32 BoundaryStatus(const PathCursor *state) const;
};

// tangent products wrap at 32 bits before the signed Q15 shift
union PathTangent
{
    struct
    {
        uint32 x, y, z;
    } xyz;

    uint32 component[3];
};

struct VectorPathKey
{
    sint16 duration;
    Vector3s sample;
    PathTangent outgoing;
    PathTangent incoming;

    uint32 InterpolateHermitePoint(sint16 output[3], uint32 alpha, const VectorPathKey *end_key) const;
};

struct RotationPathKey
{
    sint16 duration;
    Quat16 rotation;
};

typedef char PathTangentLayout[sizeof(PathTangent) == 12 && offsetof(PathTangent, xyz.x) == 0 && offsetof(PathTangent, xyz.y) == 4 && offsetof(PathTangent, xyz.z) == 8 ? 1 : -1];
typedef char PathRecordLayout[sizeof(VectorPathKey) == 32 && offsetof(VectorPathKey, sample) == 2 && offsetof(VectorPathKey, outgoing) == 8 && offsetof(VectorPathKey, incoming) == 20 && sizeof(RotationPathKey) == 10 && offsetof(RotationPathKey, rotation) == 2 && offsetof(PathTracks, cursors) == 16 && sizeof(PathTracks) == 28 ? 1 : -1];

struct PathChannel
{
    uint32 points;
    sint16 count;
    uint8 format;
    uint8 flags;

    static const PathChannel &FromLevel(uint32 address);

    static const PathChannel *Optional(uint32 address)
    {
        return address ? &FromLevel(address) : 0;
    }

    const VectorPathKey &VectorKey(sint32 index) const;
    const RotationPathKey &RotationKey(sint32 index) const;
    sint16 Duration(sint32 index) const;
    uint32 PrefixDuration(uint32 limit) const;
    void SeekEnd(PathCursor *cursor, uint32 channel) const;
};

typedef char PathChannelSize[sizeof(PathChannel) == 8 ? 1 : -1];

struct VaultCombination
{
    uint8 symbols[8];
    uint32 action;
};

struct VaultSettings
{
    sint16 digits;
    sint16 combinations;
    uint32 reserved;
    sint16 symbol_count;
    sint16 blink_period;
    uint8 initial[8];
    uint32 table;

    static const VaultSettings &FromLevel(uint32 address);
    const VaultCombination &Combination(uint32 index) const;
};

typedef char VaultSettingsLayout[sizeof(VaultSettings) == 24 && sizeof(VaultCombination) == 12 ? 1 : -1];

struct AnimationClip
{
    sint16 channel_count;
    sint16 frame_count;
    uint32 masks;
    uint32 samples;
};

typedef char AnimationClipSize[sizeof(AnimationClip) == 12 ? 1 : -1];

struct LevelResource
{
    uint32 flags;
    uint16 reserved_04;
    uint16 ambient_voice;
    uint16 model_count;
    sint16 anim_count;
    uint32 models;
    uint32 anims;
    uint16 reserved_14;
    sint16 activation_radius;
    sint16 removal_radius;
    sint16 alternate_removal_radius;
    uint32 custom_data;
    uint32 behavior_name;
    uint32 name;
    uint32 sound_effects;
    uint32 anim_sounds;
    uint32 event_flags;
    uint32 reserved_34;

    ObjectEventHandler Handler() const;

    uint32 LevelModelAddress(sint32 index) const;
    uint32 ModelEntry(uint32 index) const;
    uint32 MaximumAnimationChannels() const;
    const AnimationClip *FindAnimation(uint32 index) const;
    const AnimationClip &AnimationAt(uint32 index) const;
    sint16 LevelAnimationFrames(sint32 index) const;
};

typedef char SoundEffectsOffset[offsetof(LevelResource, sound_effects) == 0x28 ? 1 : -1];
typedef char AnimationSoundsOffset[offsetof(LevelResource, anim_sounds) == 0x2c ? 1 : -1];
typedef char LevelResourceSize[sizeof(LevelResource) == 0x38 ? 1 : -1];

typedef char AmbientVoiceOffset[offsetof(LevelResource, ambient_voice) == 6 ? 1 : -1];

struct LevelModelResource
{
    uint32 SelectDetailModel(sint16 model_idx, uint32 depth) const;

    LevelResource resource;
    uint32 event_sequences;
    uint32 render_flags;
    uint32 detail_thresholds;
};

struct PlayerResource
{
    LevelModelResource desc;
    uint8 names[24];
    uint32 models[2];
    uint32 anims[83];
    uint32 anim_sounds[83];
};

struct CostumeResourceCopy
{
    LevelModelResource desc;
    uint32 models[16];
    uint32 anims[90];
    uint32 reserved_1ec;
};

typedef char PlayerResourceLayout[sizeof(PlayerResource) == 0x2fc && offsetof(PlayerResource, models) == 0x5c && offsetof(PlayerResource, anims) == 0x64 && offsetof(PlayerResource, anim_sounds) == 0x1b0 ? 1 : -1];
typedef char CostumeCopyLayout[sizeof(CostumeResourceCopy) == 0x1f0 && offsetof(CostumeResourceCopy, models) == 0x44 && offsetof(CostumeResourceCopy, anims) == 0x84 && offsetof(CostumeResourceCopy, reserved_1ec) == 0x1ec ? 1 : -1];

struct ModelVertex
{
    sint16 x, y, z;
    uint16 normal;
};

struct ModelTextureFrame
{
    uint32 uv[3];
    uint32 color;

    sint32 DepthBias() const
    {
        return (sint8)(uv[2] >> 24);
    }
};

typedef char ModelTextureFrameSize[sizeof(ModelTextureFrame) == 16 && offsetof(ModelTextureFrame, color) == 12 ? 1 : -1];

struct ModelFace
{
    uint16 indices[3];
    uint8 normal;
    uint8 flags;
    uint32 material;
};

struct CollisionArray
{
    uint32 count;
    uint32 records;
};

struct SegmentCollision
{
    CollisionArray faces;
    CollisionArray spheres;
    CollisionArray boxes;
};

struct PackedCollisionNormal
{
    uint16 encoded_x;
    uint16 y;
    uint16 z;
};

struct CollisionNormals
{
    const PackedCollisionNormal *records;
    uint32 count;
};

struct CollisionMesh
{
    CollisionNormals ns;
    const uint8 *vertices;
    uint32 vertex_count;

    CollisionMesh(uint32 address, uint32 count, const CollisionNormals &table);
    Vector3s Position(uint32 index) const;
};

typedef char PackedCollisionNormalSize[sizeof(PackedCollisionNormal) == 6 ? 1 : -1];
typedef char TerrainNormalCountOffset[offsetof(TerrainHeader, n_count) == 0x2c ? 1 : -1];
typedef char TerrainNormalsOffset[offsetof(TerrainHeader, ns) == 0x40 ? 1 : -1];

struct LevelCollisionFace
{
    sint16 indices[3];
    uint16 material;
    sint16 normal;
    sint16 terrain_sequence;

    uint32 RejectFloorFace() const;
};

struct CollisionSphere
{
    uint32 flags;
    uint8 id;
    uint8 type;
    uint16 reserved_06;
    Vector3s center;
    uint16 radius;

    void SetPlayerBodySphere(uint32 height, uint32 new_radius);
};

struct CollisionBox
{
    uint16 flags;
    uint8 id;
    uint8 type;
    Vector3s minimum;
    Vector3s maximum;
    Vector3s original_minimum;
    Vector3s original_maximum;

    void Scale(const sint16 *scale)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            maximum.component[axis] = (sint16)((original_maximum.component[axis] * scale[axis]) >> 12);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            minimum.component[axis] = (sint16)((original_minimum.component[axis] * scale[axis]) >> 12);
        }
    }
};

struct ModelSegment
{
    uint32 flags;
    sint16 first_face;
    sint16 last_face;
    sint16 first_vertex;
    sint16 last_vertex;
    Vector3s translation;
    sint16 parent;
    uint32 col;

    uint32 PackedXY() const
    {
        return (uint16)translation.xyz.x | ((uint32)(uint16)translation.xyz.y << 16);
    }

    void CheckProjectionRange(uint32 vertex_count, uint32 &remaining) const;

    uint32 PackedZParent() const
    {
        return (uint16)translation.xyz.z | ((uint32)(uint16)parent << 16);
    }
};

typedef char SegmentParentOffset[offsetof(ModelSegment, parent) == 18 ? 1 : -1];
typedef char SegmentCollisionOffset[offsetof(ModelSegment, col) == 20 ? 1 : -1];
typedef char SegmentCollisionSize[sizeof(SegmentCollision) == 24 ? 1 : -1];
typedef char CollisionFaceSize[sizeof(LevelCollisionFace) == 12 ? 1 : -1];
typedef char CollisionSphereSize[sizeof(CollisionSphere) == 16 ? 1 : -1];
typedef char CollisionBoxSize[sizeof(CollisionBox) == 28 ? 1 : -1];
typedef char PlayerAttackTagLayout[offsetof(CollisionSphere, id) == 4 && offsetof(LevelCollisionFace, indices) + 2 * sizeof(sint16) == 4 && offsetof(CollisionBox, minimum) == 4 ? 1 : -1];
typedef char SphereCenterOffset[offsetof(CollisionSphere, center) == 8 ? 1 : -1];
typedef char BoxOriginalOffset[offsetof(CollisionBox, original_minimum) == 16 ? 1 : -1];
typedef char ModelVertexSize[sizeof(ModelVertex) == 8 ? 1 : -1];
typedef char ModelFaceSize[sizeof(ModelFace) == 12 ? 1 : -1];
typedef char ModelSegmentSize[sizeof(ModelSegment) == 24 ? 1 : -1];
typedef char ModelMaterialOffset[offsetof(ModelFace, material) == 8 ? 1 : -1];
typedef char ModelLastVertexOffset[offsetof(ModelSegment, last_vertex) == 10 ? 1 : -1];

struct TextureTrack
{
    static uint32 AnimateModelTextures(uint32 sequence, uint32 time, uint32 *track_addr_out, uint32 *track_idx_out);

    uint32 destination;
    uint32 frames;
    uint32 duration;
};

struct LevelModel
{
    uint32 ProjectVertexTriples(ProjectedVertex *vertices, const MATRIX &scene, const MATRIX *matrices) const;
    uint32 RenderClippedModelFaces(uint32 render_flags, const ProjectedVertex *vertices, const MATRIX &projection, uint32 pool, uint32 order_table) const;

    uint16 vertex_count;
    uint16 col_n_count;
    sint16 face_count;
    sint16 seg_count;
    uint32 vertices;
    uint32 vertex_colors;
    uint32 col_ns;
    uint32 faces;
    uint32 segs;
    uint32 tex_anim;
    uint16 center[3];
    sint16 radius;
    uint16 half_extent[3];
    uint16 reserved_2e;
    uint32 paths;

    uint32 DrawEnvironmentMappedFaces(const ProjectedVertex *vertices, uint32 packets, uint32 order_table) const;
    uint32 DrawModelEdges(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue) const;
    uint32 DrawTintedModelFaces(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 red, uint32 green, uint32 blue) const;
    void ProjectModelSegments(const ModelVertex *source, ProjectedVertex *vertices, const MATRIX &scene, const MATRIX *matrices, const ModelReflectionPlane *plane, uint32 first_seg) const;
    uint32 SelectModelTexturePage() const;
    uint32 TransformSegmentVertices(const ModelVertex *vertices, ProjectedVertex *output, const MATRIX &scene, const MATRIX *matrices) const;
    uint32 TransformSegmentNormals(const ModelVertex *vertices, const MATRIX &scene, const MATRIX *matrices) const;
    void SetUnitTextureDuration() const;
    uint32 RemapPlayerFaceColors(uint32 previous, uint32 selection) const;
    uint32 RenderModelPolygons(const ProjectedVertex *vertices, uint32 packets, uint32 order_table, uint32 guest_stack) const;
    uint32 FindModelPartChannel(uint32 type) const;
    const TextureTrack &FirstTextureTrack() const;
    const TextureTrack *FindTextureTrack(uint32 material) const;
};

typedef char ResourceEventOffset[offsetof(LevelModelResource, event_sequences) == 0x38 ? 1 : -1];
typedef char ModelResourceSize[sizeof(LevelModelResource) == 0x44 ? 1 : -1];
typedef char ModelThresholdOffset[offsetof(LevelModelResource, detail_thresholds) == 0x40 ? 1 : -1];
typedef char ModelNormalCountOffset[offsetof(LevelModel, col_n_count) == 2 ? 1 : -1];
typedef char ModelNormalsOffset[offsetof(LevelModel, col_ns) == 0x10 ? 1 : -1];
typedef char LevelModelSize[sizeof(LevelModel) == 0x34 && offsetof(LevelModel, paths) == 0x30 ? 1 : -1];
typedef char ModelSegmentOffset[offsetof(LevelModel, segs) == 0x18 ? 1 : -1];
typedef char ModelRadiusOffset[offsetof(LevelModel, radius) == 0x26 ? 1 : -1];
typedef char ModelExtentOffset[offsetof(LevelModel, half_extent) == 0x28 ? 1 : -1];

struct FanActivity
{
    uint32 count;

    static FanActivity *FromLevel(uint32 address);
};

struct FanSettings
{
    sint16 initial_delay;
    sint16 off_time;
    sint16 duration;
    sint16 extent;
    sint16 radius;
    sint16 emission_rate;
    sint16 maximum_speed;
    sint16 response_shift;
    sint16 delay_force;

    static const FanSettings &FromLevel(uint32 address);
};

typedef char FanSettingsLayout[sizeof(FanSettings) == 18 && offsetof(FanSettings, delay_force) == 16 ? 1 : -1];

struct LevelPropertyKey
{
    static uint32 SkipCommand(uint32 &cursor);

    uint32 prefix;
    uint32 suffix;

    bool IsEnd() const;
    bool Matches(const uint8 *name) const;
};

struct ObjectEventSequence
{
    static uint32 FindEventSequence(uint32 entries, uint32 mask);

    uint32 mask;
    uint32 script;
};

typedef char ObjectEventSequenceSize[sizeof(ObjectEventSequence) == 8 ? 1 : -1];

struct PathSignalKey
{
    sint32 index;
};

struct PathScriptSignal
{
    PathSignalKey key;
    uint32 sequence;
};

typedef char PathSignalLayout[sizeof(PathSignalKey) == 4 && sizeof(PathScriptSignal) == 8 ? 1 : -1];

struct InitialTextureSelector
{
    uint16 frame;
};

struct TextureSequenceEntry
{
    sint32 frame;
};

struct AnimationSequencePrefix
{
    sint16 animation;
};

typedef char SequenceEntryLayout[sizeof(TextureSequenceEntry) == 4 && sizeof(AnimationSequencePrefix) == 2 ? 1 : -1];

struct LevelValueProperty
{
    static uint32 ReadWordProperty(uint32 &destination, uint32 properties, const uint8 *key, uint32 fallback, uint32 initial_result);

    LevelPropertyKey name;
    uint32 value;
};

struct BirdSettings
{
    sint16 variant;
    sint16 bounded;
    sint16 health;
    sint16 descent_duration;
    sint16 home_radius;
    sint16 cruise_speed;
    sint16 attack_radius;
    sint16 attack_speed;
    sint16 attack_delay;
    sint16 death_selector;
    sint16 fragment_count;
    sint16 fragment_range;
    uint8 fragment_name[8];
    Vector3s minimum;
    Vector3s maximum;
    Vector3s home;

    static BirdSettings &FromLevel(uint32 address);
};

typedef char BirdSettingsLayout[offsetof(BirdSettings, fragment_name) == 0x18 && offsetof(BirdSettings, home) == 0x2c && sizeof(BirdSettings) == 0x32 ? 1 : -1];

struct TimedGeneratorSettings
{
    uint32 delay;
    uint32 initial_delay;
    uint8 res_name[8];
    uint16 flags;
    uint8 run_script;
    uint8 reserved;
    uint32 sequence;

    static const TimedGeneratorSettings &FromLevel(uint32 address);
};

typedef char TimedGeneratorSettingsLayout[offsetof(TimedGeneratorSettings, sequence) == 20 && sizeof(TimedGeneratorSettings) == 24 ? 1 : -1];

struct FallGeneratorRow
{
    uint32 resource;
    sint16 weight;
    sint16 cumulative;
};

struct FallGeneratorSettings
{
    sint16 height;
    sint16 prediction;
    sint32 radius_squared;
    sint16 minimum_delay;
    sint16 maximum_delay;
    sint16 count;
    sint16 fixed_pos;
    uint32 rows;

    static const FallGeneratorSettings &FromLevel(uint32 address);
    FallGeneratorRow &Row(sint32 index) const;
};

typedef char LevelValueLayout[sizeof(LevelValueProperty) == 12 && offsetof(LevelValueProperty, value) == 8 ? 1 : -1];
typedef char FallSettingsLayout[sizeof(FallGeneratorSettings) == 20 && sizeof(FallGeneratorRow) == 8 ? 1 : -1];

struct CowboyPositions
{
    sint16 radius[2];
    sint16 offset[3][3];
};

struct MissileSettings
{
    uint32 speed;
    uint32 angle;
    sint32 trail_interval;
    uint8 trail_name[8];
    uint8 explosion_name[8];
    uint32 signature;

    static const MissileSettings &FromLevel(uint32 address);
};

typedef char MissileSettingsLayout[sizeof(MissileSettings) == 32 && offsetof(MissileSettings, signature) == 0x1c ? 1 : -1];

struct TeeterSettings
{
    sint16 mode;
    sint16 tilt_limit;
    sint16 vel_limit;
    sint16 slide_threshold;

    static const TeeterSettings &FromLevel(uint32 address);
};

struct ProximityBand
{
    sint16 lower;
    sint16 upper;
    uint32 script;

    static const ProximityBand *FromLevel(uint32 address, uint32 &count);
};

typedef char TeeterSettingsSize[sizeof(TeeterSettings) == 8 ? 1 : -1];
typedef char ProximityBandSize[sizeof(ProximityBand) == 8 ? 1 : -1];

struct BombTimerSettings
{
    sint16 seconds;
    uint16 reserved_02;
    uint32 command;
    uint32 sequence;

    static const BombTimerSettings &FromLevel(uint32 address);
};

typedef char BombTimerSettingsLayout[sizeof(BombTimerSettings) == 12 ? 1 : -1];

struct DualShotPlacement
{
    CowboyPositions poss;
    sint16 health;
};

struct CowboyShot
{
    sint16 fire_frame;
    sint16 bone;
    Vector3s offset;
};

struct DualShotSettings
{
    sint16 turn_step;
    sint16 aim_threshold;
    CowboyShot shots[2];
    sint16 speed;
    sint16 pitch;
    sint16 attack_delay;
    sint16 hit_delay;
    sint16 health;
    sint16 rotation;
    sint16 scale_step;
    sint16 drop_selector;
    sint16 drop_range;
    CowboyPositions defaults;
    sint16 converted;
};

typedef char DualShotSettingsLayout[sizeof(DualShotSettings) == 66 && offsetof(DualShotSettings, defaults) == 0x2a && offsetof(DualShotSettings, converted) == 0x40 ? 1 : -1];
typedef char DualShotPlacementLayout[sizeof(DualShotPlacement) == 24 && offsetof(DualShotPlacement, health) == 0x16 ? 1 : -1];

struct CowboyPlacement
{
    CowboyPositions poss;
    uint16 event_flag;
    sint16 health;
};

struct CowboySettings
{
    sint16 turn_step;
    sint16 aim_threshold;
    sint16 fire_frame;
    sint16 bone;
    Vector3s offset;
    sint16 forward_speed;
    sint16 maximum_turn;
    sint16 turn_limit;
    sint16 lifetime;
    sint16 maximum_climb;
    sint16 acceleration;
    sint16 climb_threshold;
    sint16 descent_threshold;
    sint16 attack_delay;
    sint16 hit_delay;
    sint16 health;
    sint16 rotation;
    sint16 scale_step;
    sint16 drop_selector;
    sint16 drop_range;
    CowboyPositions defaults;
    sint16 converted;
};

struct CrumblingPlatformSettings
{
    sint16 tilt_limit;
    sint16 speed_limit;
    sint16 amplitude;
    sint16 respawn_delay;

    static const CrumblingPlatformSettings &FromLevel(uint32 address);
};

typedef char CowboyPlacementLayout[offsetof(CowboyPlacement, health) == 0x18 && sizeof(CowboyPlacement) == 0x1a ? 1 : -1];
typedef char CowboySettingsLayout[offsetof(CowboySettings, defaults) == 0x2c && offsetof(CowboySettings, converted) == 0x42 && sizeof(CowboySettings) == 0x44 ? 1 : -1];
typedef char CrumblingSettingsLayout[sizeof(CrumblingPlatformSettings) == 8 ? 1 : -1];

struct TrackerLaunch
{
    sint16 forward_speed;
    sint16 turn_limit;
    sint16 maximum_turn;
    sint16 lifetime;
    sint16 maximum_climb;
    sint16 acceleration;
    sint16 descent_threshold;
    sint16 climb_threshold;

    uint32 Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const;
};

struct TrackerSettings
{
    TrackerLaunch launch;
    sint32 trail_interval;
    uint8 trail_name[8];

    static const TrackerSettings &FromLevel(uint32 address);
};

typedef char TrackerSettingsLayout[sizeof(TrackerLaunch) == 16 && sizeof(TrackerSettings) == 28 ? 1 : -1];

struct PlacementCommandHeader
{
    sint16 value;
    uint16 kind;

    sint16 *BindHealth(sint16 &health)
    {
        if (value != 0)
            health = value;
        else
            value = health;
        return &value;
    }
};

struct PatrolPoint
{
    Vector3s position;

    static const PatrolPoint &FromLevel(uint32 path, sint32 index, sint32 count);
};

typedef char PatrolDataLayout[sizeof(PatrolPoint) == 6 && sizeof(PlacementCommandHeader) == 4 ? 1 : -1];

struct BoingerSettings
{
    struct Jump
    {
        uint16 duration;
        uint16 animation;
        uint32 height;
    };

    uint32 script;
    Jump jumps[2];

    static const BoingerSettings &FromLevel(uint32 address);
};

typedef char BoingerSettingsSize[sizeof(BoingerSettings) == 20 ? 1 : -1];

struct MovementBounds
{
    Vector3s lower;
    Vector3s upper;

    static const MovementBounds *FromCommand(uint32 payload);
    uint32 ClampXY(sint16 (&position)[3]) const;
};

typedef char MovementBoundsSize[sizeof(MovementBounds) == 12 && offsetof(MovementBounds, upper) == 6 ? 1 : -1];

struct PlatformSettings
{
    sint16 tilt_limit;
    sint16 speed_limit;
    sint16 amplitude;
    sint16 direction;

    static const PlatformSettings &FromLevel(uint32 address);
};

struct SnowWeaponSettings
{
    uint16 type;
    sint16 remaining;

    static const SnowWeaponSettings &FromLevel(uint32 address);
};

struct TransformerBounds
{
    MovementBounds inner;
    MovementBounds outer;

    static const TransformerBounds &FromLevel(uint32 address);
};

typedef char SnowWeaponSettingsSize[sizeof(SnowWeaponSettings) == 4 ? 1 : -1];
typedef char TransformerBoundsSize[sizeof(TransformerBounds) == 24 ? 1 : -1];

struct ChickenSettings
{
    MovementBounds bounds;
    uint16 remaining;

    static const ChickenSettings &FromLevel(uint32 address);
};

typedef char ChickenSettingsLayout[offsetof(ChickenSettings, remaining) == 12 && sizeof(ChickenSettings) == 14 ? 1 : -1];

struct EndTvSettings
{
    sint16 ordinal;
    uint16 reserved_02;
    sint16 prerequisite;
    uint16 revealed;

    static EndTvSettings &FromLevel(uint32 address);
    bool PrerequisiteSet() const;
};

struct LevelTvSettings
{
    uint8 required;
    sint8 variant;
    sint16 suffix;
    char name[8];

    static const LevelTvSettings &FromLevel(uint32 address);
};

struct BonusCodeSymbols
{
    uint8 symbols[6];
    static const BonusCodeSymbols &FromLevel(uint32 resource, uint32 row);
};

struct PtbugSettings
{
    uint32 duration;

    static const PtbugSettings &FromLevel(uint32 address);
};

struct PowerTvSettings
{
    sint16 reward;
    uint16 flags;

    static const PowerTvSettings &FromLevel(uint32 address);
    static uint32 CheckpointScript(uint32 address);
    static uint32 SpitPowerTicks(uint32 address);
};

typedef char PowerTvSettingsSize[sizeof(PowerTvSettings) == 4 ? 1 : -1];

struct FishSettings
{
    MovementBounds bounds;
    sint16 idle_speed;
    sint16 alert_speed;
    sint16 remaining;

    static FishSettings *FromLevel(uint32 address);
};

typedef char FishSettingsLayout[sizeof(FishSettings) == 18 && offsetof(FishSettings, remaining) == 16 ? 1 : -1];

struct AllwhackSettings
{
    sint16 kind;
    sint16 remaining;
    MovementBounds bounds;

    static AllwhackSettings *FromLevel(uint32 address);
};

struct MonsterAnimationSources
{
    uint32 named;
    uint32 grps;
};

struct MonsterSequence
{
    uint32 condition;
    uint32 reserved_04;

    static const MonsterSequence &FromLevel(uint32 address);
};

struct MonsterMotionSample;

struct MonsterAnimation
{
    sint16 sequence;
    sint16 first_frame;
    sint16 last_frame;
    sint16 rate;
    sint16 turn_divisor;
    uint16 reserved_0a;
    sint16 motion_x;
    sint16 motion_y;
    sint16 turn;
    uint16 flags;
    uint32 triggers;

    static const MonsterAnimation &Checked(const MonsterAnimation *clip);
    static uint32 DebugResolveClip(MonsterAnimation *animation, uint32 desc);
    uint32 DebugClear();
    uint32 DebugAdvanceFrame(sint16 &step, uint16 &position, uint32 scale) const;
    void DebugSampleMotion(uint32 time, MonsterMotionSample &output) const;
    void DebugTotalMotion(MonsterMotionSample &output) const;
    static uint32 ResolveClip(MonsterAnimation *animation, uint32 desc);
    void Clear();
    uint32 AdvanceFrame(sint16 &step, uint16 &position, uint32 scale) const;
    void SampleMotion(uint32 time, MonsterMotionSample &output) const;
    void TotalMotion(MonsterMotionSample &output) const;
    uint32 Resolve(const LevelResource &resource);
    static uint32 FindTrigger(uint32 kind, const MonsterAnimation *animation);
    uint32 CrossedFrame(uint32 previous, uint32 current, uint32 trigger_time) const;
    static uint32 DebugFindTrigger(uint32 kind, const MonsterAnimation *animation);
    uint32 DebugCrossedFrame(uint32 previous, uint32 current, uint32 trigger_time) const;
};

struct MonsterAnimationBank
{
    uint32 initialized;
    MonsterAnimation *slots[48];
    MonsterAnimation defaults[15];

    bool Bind(uint32 entry, bool &finished);
    uint32 BuildDefaults();
    void BindDefaults();

    void ValidateAnimations(uint32 desc);
    void ClearSlots();
    void ClearDefaultAnimations();
    void BuildModelDefaults();
    void DebugValidateAnimations(uint32 desc);
    uint32 DebugClearSlots();
    uint32 DebugClearDefaultAnimations();
    uint32 DebugBuildModelDefaults();
    void BindModelDefaults();
    void DebugBindModelDefaults();
};

struct MonsterLimits
{
    uint32 wake_range;
    uint32 reserved_04;
    sint32 movement_limit;
    sint32 home_limit;
};

struct MonsterConfiguration
{
    MonsterLimits limits;
    const uint8 *properties;
    uint32 available;

    void Load(uint32 address);
    const uint8 *LookupProperty(const char *name) const;
    const uint8 *DebugLookupProperty(const char *name) const;
    const uint8 *FindProperty(const char *name, bool &invalid) const;
    uint32 MinimumMovementLimit() const;
    uint32 DebugMinimumMovementLimit() const;
};

struct MonsterAttributes
{
    uint32 mode;
    uint32 damage_divisor;
    uint16 health;
    uint16 reserved_0a;
    char name[8];
    sint32 threshold;
    uint32 flags;
    uint32 cfg;
    uint32 reserved_20[3];
    uint32 identity;

    static const MonsterAttributes &FromLevel(uint32 address);
};

struct MonsterModelRecord
{
    uint32 attributes;
    MonsterAnimationSources srcs;
    uint32 movement;
    uint32 maneuver;
    uint32 reserved_14;
    uint32 alternate;
    uint32 reserved_1c[3];
    uint32 initial_status;
    uint8 reserved_2c[0x228];
    MonsterLimits default_cfg;
    MonsterAttributes default_attrib;
    uint32 identity;
};

struct MonsterGroupCondition;
struct MonsterGroupRange;
struct MonsterGroupInput;

struct MonsterAnimationGroup
{
    const MonsterGroupCondition *condition;
    const MonsterGroupRange *range;
    uint16 required_flags;

    enum
    {
        capacity = 19
    };

    MonsterAnimation *clips[capacity];
    uint32 count;

    MonsterAnimation *Clip(uint32 index) const;
    static void ValidateGroup(const MonsterAnimationGroup *grp, uint32 desc);
    static void DebugValidateGroup(const MonsterAnimationGroup *grp, uint32 desc);
};

struct MonsterAnimationGroups
{
    enum
    {
        capacity = 6
    };

    MonsterAnimationGroup entries[capacity];
    uint32 count;
    bool present;

    void Load(uint32 address);
    const MonsterAnimationGroup *At(uint32 index) const;
    const MonsterAnimationGroup &Require(uint32 index) const;
};

struct MonsterMovement;
struct MonsterManeuver;
struct MonsterAlternate;
struct MonsterDecisionWeights;

struct MonsterModel
{
    const MonsterModelRecord *rec;
    const MonsterAttributes *attributes;
    const MonsterMovement *movement;
    const MonsterManeuver *maneuver;
    const MonsterAlternate *alternate;
    const MonsterDecisionWeights *alternate_weights;
    MonsterModel *next_model;
    MonsterAttributes defaults;
    MonsterAnimationBank anims;
    MonsterAnimationGroups grps;

    void InitializeDefaults();
    const MonsterAttributes &Attributes() const;
    void DebugInitializeChain(uint32 resource);
    static void DebugBindNamedAnimations(MonsterModel *settings);
    void DebugValidateGroups(uint32 desc) const;
    void DebugSetupAnimations(uint32 resource);
    const MonsterAnimation *DebugLookupAnimation(uint32 kind, uint32 grp_idx, uint32 clip_idx) const;
    void DebugLookupMotion(uint32 kind, uint32 grp_idx, uint32 clip_idx, MonsterMotionSample &output) const;
    static void DebugPrintBehaviorName(uint32 desc, MonsterModel *model);
    void InitializeChain(uint32 desc);
    static void BindNamedAnimations(MonsterModel *model);
    void ValidateGroups(uint32 desc) const;
    void SetupAnimations(uint32 desc);
    const MonsterAnimation *LookupAnimation(uint32 kind, uint32 grp_idx, uint32 clip_idx) const;
    void LookupMotion(uint32 kind, uint32 grp_idx, uint32 clip_idx, MonsterMotionSample &output) const;
    uint32 CheckDisplacement(uint32 distance) const;
    uint32 SelectMovementCommand(uint32 angle, uint32 distance, uint32 threshold, uint32 previous) const;
    uint32 SelectPursuitCommand() const;
    uint32 SelectDistance(uint32 kind, uint32 previous, uint32 mode) const;
    uint32 MotionDistance(uint32 kind, sint8 grp, sint8 index) const;
    uint32 CanTurn(uint32 kind, uint32 angle) const;
    uint32 SelectTurn(uint32 kind, uint32 angle) const;
    uint32 GroupClipCount(uint32 index) const;
    uint32 DebugCheckDisplacement(uint32 distance) const;
    uint32 DebugSelectMovementCommand(uint32 angle, uint32 distance, uint32 threshold, uint32 previous) const;
    uint32 DebugSelectManeuver() const;
    uint32 DebugSelectPursuitCommand() const;
    uint32 DebugSelectDistance(uint32 kind, uint32 previous, uint32 mode) const;
    uint32 DebugMotionDistance(uint32 kind, sint8 grp, sint8 index) const;
    uint32 DebugCanTurn(uint32 kind, uint32 angle) const;
    uint32 DebugSelectTurn(uint32 kind, uint32 angle) const;
    uint32 DebugGroupClipCount(uint32 index) const;
};

typedef char MonsterModelLayout[sizeof(MonsterLimits) == 0x10 && sizeof(MonsterAttributes) == 0x30 && offsetof(MonsterAttributes, flags) == 0x18 && offsetof(MonsterAttributes, cfg) == 0x1c && offsetof(MonsterModelRecord, initial_status) == 0x28 && offsetof(MonsterModelRecord, default_cfg) == 0x254 && offsetof(MonsterModelRecord, default_attrib) == 0x264 && sizeof(MonsterModelRecord) == 0x298 ? 1 : -1];

struct MonsterFrameEvent
{
    sint16 kind;
    sint16 frame;
    uint32 next;

    static const MonsterFrameEvent &FromLevel(uint32 address);
};

struct MonsterFlagEvent
{
    uint16 flags;

    static const MonsterFlagEvent &FromLevel(uint32 address);
};

struct MonsterPropertyEvent
{
    char name[8];

    static const MonsterPropertyEvent &FromLevel(uint32 address);
};

struct MonsterRepeatEvent
{
    sint16 condition;
    sint16 index;

    static const MonsterRepeatEvent &FromLevel(uint32 address);
};

struct MonsterDamageEvent
{
    sint16 damage;
    sint16 mag;
    sint16 contact_id;
    uint16 flags;
    sint16 kind;

    static const MonsterDamageEvent &FromLevel(uint32 address);
};

struct MonsterSpawnEvent
{
    Vector3s offset;
    sint16 count;

    static const MonsterSpawnEvent &FromLevel(uint32 address);
};

typedef char MonsterAnimationLayout[sizeof(MonsterAnimation) == 0x18 && offsetof(MonsterAnimation, triggers) == 0x14 && sizeof(MonsterFrameEvent) == 8 && sizeof(MonsterRepeatEvent) == 4 && sizeof(MonsterFlagEvent) == 2 && sizeof(MonsterPropertyEvent) == 8 && sizeof(MonsterDamageEvent) == 10 && sizeof(MonsterSpawnEvent) == 8 ? 1 : -1];

struct MonsterDecisionWeights
{
    sint16 base;
    sint16 timer;
    sint16 angle_band;
    sint16 health_loss;
    sint16 random;
    sint16 distance;
    sint16 height;
    sint16 reserved_0e;
    sint16 transitions;
    sint16 actions;

    static const MonsterDecisionWeights &FromLevel(uint32 address);
};

struct MonsterMovement
{
    uint16 close_distance;
    uint16 reserved_02;
    uint16 far_distance;
    uint16 reserved_06;
    uint32 pursuit_mode;
    uint32 reserved_0c;
    MonsterDecisionWeights retreat;
    uint32 reserved_24;
    MonsterDecisionWeights advance;
    uint32 reserved_3c;
    uint32 identity;

    static const MonsterMovement &FromLevel(uint32 address);
};

struct MonsterManeuver
{
    uint32 reserved_00[2];
    uint32 kind;
    uint32 reserved_0c;
    MonsterDecisionWeights weights;
    uint32 reserved_24;
    uint32 identity;

    static const MonsterManeuver &FromLevel(uint32 address);
};

struct MonsterAlternate
{
    uint32 model;
    uint32 weights;
    uint32 sequence;
    uint32 flags;
    uint32 identity;

    static const MonsterAlternate &FromLevel(uint32 address);
};

typedef char MonsterMovementLayout[offsetof(MonsterMovement, retreat) == 0x10 && offsetof(MonsterMovement, advance) == 0x28 && sizeof(MonsterMovement) == 0x44 && offsetof(MonsterManeuver, weights) == 0x10 && sizeof(MonsterManeuver) == 0x2c && sizeof(MonsterAlternate) == 0x14 ? 1 : -1];

struct MonsterGroupCondition
{
    sint16 kind;
    uint16 flags;
    sint16 priority;
    uint16 reserved_06;

    static const MonsterGroupCondition &FromLevel(uint32 address);
};

struct MonsterFlagCondition
{
    MonsterGroupCondition condition;
    uint16 required_flags;

    static const MonsterFlagCondition &FromLevel(uint32 address);
};

struct MonsterGroupRange
{
    sint16 minimum_distance;
    sint16 maximum_distance;
    sint16 minimum_angle;
    sint16 maximum_angle;
    sint16 minimum_height;
    sint16 maximum_height;

    static const MonsterGroupRange &FromLevel(uint32 address);
    uint32 MatchBounds(const MonsterGroupInput &input) const;
    uint32 DebugMatchBounds(const MonsterGroupInput &input) const;
};

typedef char MonsterDecisionLayout[sizeof(MonsterDecisionWeights) == 20 && offsetof(MonsterDecisionWeights, transitions) == 0x10 && sizeof(MonsterGroupCondition) == 8 && sizeof(MonsterFlagCondition) == 10 && sizeof(MonsterGroupRange) == 12 ? 1 : -1];

struct GuySettings
{
    sint16 variant;
    sint16 stationary;
    sint16 health;
    sint16 selector;
    MovementBounds bounds;

    static GuySettings *FromLevel(uint32 address);
};

typedef char AllwhackSettingsSize[sizeof(AllwhackSettings) == 16 ? 1 : -1];
typedef char GuySettingsSize[sizeof(GuySettings) == 20 ? 1 : -1];

struct PlatformMotionRecord
{
    uint32 tilt_limit;
    uint32 speed_limit;
    uint32 mag;
    uint32 reserved_0c[15];
};

typedef char PlatformMotionRecordSize[sizeof(PlatformMotionRecord) == 72 ? 1 : -1];

struct PlatformMotion
{
    uint32 command_payload;
    uint32 tilt_limit;
    uint32 speed_limit;
    uint32 mag;
    uint32 original_height;
    uint32 acceleration;
    uint32 velocity;
    uint32 displacement;
    uint32 force[2];
    uint32 angular_vel[2];
    uint32 tilt[2];
    uint32 original_yaw;
    ObjectSlot *rider;
    ObjectSlot *prev_rider;
    Vector3s angles;

    static PlatformMotion &Checked(PlatformMotion *motion);
};

struct BarrelProfile
{
    static const BarrelProfile &FromLevel(uint32 address);

    sint16 resistance;
    sint16 gravity;
    sint16 terminal;
    sint16 launch;
    sint16 linked_height;
    sint16 phase_step;
    uint16 countdown;
    uint16 interval;
    sint32 radius_squared;
    sint16 top;
    sint16 bottom;
    uint16 persistent;
};

struct BarrelPlacement
{
    static const BarrelPlacement &FromLevel(uint32 address);

    sint16 gravity;
    sint16 floating;
};

struct BarrelBounds
{
    static const BarrelBounds &FromLevel(uint32 address);

    Vector3s minimum;
    Vector3s maximum;
};

typedef char BarrelProfileLayout[offsetof(BarrelProfile, radius_squared) == 0x10 && offsetof(BarrelProfile, persistent) == 0x18 ? 1 : -1];

struct PlacementRecord
{
    uint32 resource;
    uint32 grp;
    uint16 rotation[3];
    uint16 rot_aux;
    uint16 position[3];
    uint16 reserved_16;
    uint32 flags;
    uint32 custom_data;
    uint32 reserved_20;
    uint32 paths;
    uint32 event_sequences;
    uint16 item_count;
    uint16 item_id;
    uint32 restore_data;
};

struct LevelPlacement;

struct PlacementGroup
{
    uint32 count;
    LevelPlacement *const *members;

    static const PlacementGroup &Checked(const PlacementGroup *grp);
};

struct HankHealth
{
    uint16 current;
    uint16 initial;

    bool TakeHit()
    {
        current = (uint16)(current - 1);
        return (sint16)current > 0;
    }
};

struct HankPlacement
{
    uint16 initial_mode;
    sint16 disabled;
    HankHealth health;
    bool loaded;
    bool health_loaded;
};

struct LevelPlacement
{
    uint32 resource;
    const PlacementGroup *grp;
    uint16 rotation[3];
    uint16 rot_aux;
    uint16 position[3];
    uint32 flags;
    uint32 custom_data;
    uint32 paths;
    uint32 event_sequences;
    uint16 item_count;
    uint16 item_id;
    uint32 restore_data;

    ObjectSlot *object;
    uint32 file_reference;
    HankPlacement hank;

    enum
    {
        Unloaded,
        HeaderSettings,
        DualShotSettingsLoaded,
        CowboySettingsLoaded,
        SnowWeaponLoaded,
        PlatformLoaded
    } settings_kind;

    union
    {
        PlacementCommandHeader header;
        DualShotPlacement dual_shot;
        CowboyPlacement cowboy;
        SnowWeaponSettings snow_weapon;
        PlatformSettings platform;
    } settings;

    PlacementCommandHeader &CommandHeader();
    DualShotPlacement &DualShot();
    CowboyPlacement &Cowboy();
    SnowWeaponSettings &SnowWeapon();
    PlatformSettings &Platform();
    HankPlacement &HankState();

    static LevelPlacement &Checked(LevelPlacement *entry);

    void CopyPosition(sint16 (&output)[3]) const
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output[axis] = (sint16)position[axis];
        }
    }

    void Disable(uint32 guest_stack);
    void Enable(uint32 guest_stack);
    void ProtectFromRemoval();
    void AllowRemoval();
    void SaveBarrelPosition() const;
    void CommitSnowWeapon();
    void MarkCountdown();
    void SaveBlockPosition() const;
    void CommitAllwhack();
    ObjectSlot *Spawn(uint32 guest_stack);
    ObjectSlot *SpawnGroup(uint32 guest_stack);
    uint32 SpawnIfNearby(uint32 guest_stack);
    static uint32 ResetFlags();
    static void RestoreBarrelPositions();
    static void RestoreBlockPositions();
    uint32 ResourceOrdinal() const;
    uint32 ResetPowerTv();
    void SavePosition() const;
    static void RestorePositions(const char *behavior);
};

typedef char PlacementSize[sizeof(PlacementRecord) == 0x34 ? 1 : -1];
typedef char ResourceRadiusOffset[offsetof(LevelResource, activation_radius) == 0x16 ? 1 : -1];
typedef char ResourceReservedOffset[offsetof(LevelResource, reserved_34) == 0x34 ? 1 : -1];
typedef char PlacementRotationOffset[offsetof(PlacementRecord, rotation) == 8 ? 1 : -1];
typedef char PlacementPositionOffset[offsetof(PlacementRecord, position) == 0x10 ? 1 : -1];
typedef char PlacementPathsOffset[offsetof(PlacementRecord, paths) == 0x24 ? 1 : -1];
typedef char PlacementItemOffset[offsetof(PlacementRecord, item_id) == 0x2e ? 1 : -1];
typedef char PlacementFlagsOffset[offsetof(PlacementRecord, flags) == 0x18 ? 1 : -1];
typedef char LevelItemCountOffset[offsetof(LevelHeader, item_count) == 0xe4 ? 1 : -1];

struct LevelSurfaceMaterial
{
    uint32 flags;
    sint16 footstep_sound;
    uint16 reserved_06;
    uint32 water_parameters;
    uint32 contact_sequence;
};

typedef char MaterialSize[sizeof(LevelSurfaceMaterial) == 16 ? 1 : -1];
typedef char MaterialSoundOffset[offsetof(LevelSurfaceMaterial, footstep_sound) == 4 ? 1 : -1];
typedef char MaterialWaterOffset[offsetof(LevelSurfaceMaterial, water_parameters) == 8 ? 1 : -1];
typedef char MaterialSequenceOffset[offsetof(LevelSurfaceMaterial, contact_sequence) == 12 ? 1 : -1];

struct PlacementList
{
    uint32 count;
    const uint32 *members;
};

struct RideSpeeds
{
    const sint16 *thresholds;
    const uint16 *strides;

    bool Load(sint16 count, uint32 limits, uint32 distances);
    sint16 Index(sint16 speed) const;
};

struct MountSettings
{
    uint32 anims;
    sint16 turn_step;
    sint16 body_turn_step;
    uint8 animate_idle;
    uint8 reserved_09;
    uint8 mount_transition;
    uint8 player_mode;
    uint16 gravity;
    uint16 reserved_0e;
    sint16 speed_count;
    uint16 reserved_12;
    uint32 strides;
    uint32 jumps;
    uint32 thresholds;
    sint16 drag;
    uint16 slope_step;
    uint8 reserved_24;
    uint8 alternate_anim;
    uint8 allow_dismount;
    uint8 jump_idx;
    uint8 platform_scale;
    uint8 reserved_29;
    sint16 bank_scale;
    sint16 bank_divisor;
};

typedef char MountSettingsSize[sizeof(MountSettings) == 0x30 ? 1 : -1];

struct MountProfile
{
    const MountSettings *data;
    RideSpeeds speeds;
    const uint16 *jumps;
    const uint8 *anims;

    bool Load(uint32 address, bool uses_anims);
};

struct SnowboardSettings
{
    sint16 turn_step;
    sint16 body_turn_step;
    uint16 reserved_04;
    uint8 player_mode;
    uint8 reserved_07;
    uint16 gravity;
    uint16 reserved_0a;
    sint16 speed_count;
    uint16 reserved_0e;
    uint32 strides;
    uint32 jumps;
    uint32 thresholds;
    sint16 drag;
    uint16 slope_step;
    uint16 jump_idx;
    sint16 platform_scale;
    sint16 bank_scale;
    sint16 bank_divisor;
};

typedef char SnowboardSettingsSize[sizeof(SnowboardSettings) == 0x28 ? 1 : -1];

struct SnowboardProfile
{
    const SnowboardSettings *data;
    RideSpeeds speeds;
    const uint16 *jumps;

    bool Load(uint32 address);
};

struct CannonSettings
{
    Vector3s camera_offset;
    sint16 camera_pitch;
    sint16 reserved_08;
    sint16 camera_yaw;
    uint32 reserved_0c;
    Vector3s seat_offset;
    sint16 minimum_pitch;
    sint16 maximum_pitch;
    sint16 yaw_limit;
    Vector3sAux muzzle;
    uint8 projectile_name[8];
    uint8 flash_name[8];
    uint8 trail_name[8];
    sint16 trail_interval;
    sint16 speed;
    sint16 acceleration;
    sint16 minimum_vel;
    Vector3s flash_scale;
    sint16 interval;
    sint16 camera_step;
    uint16 reserved_4e;
    uint32 camera_enabled;

    static const CannonSettings *FromResource(uint32 address);
};

typedef char CannonSettingsSize[sizeof(CannonSettings) == 0x54 ? 1 : -1];

struct TankSettings
{
    uint32 anims;
    Vector3s muzzle;
    uint16 cooldown;
    uint8 shell_name[8];
    uint8 flash_name[8];
    uint8 trail_name[8];
    sint16 trail_interval;
    Vector3s flash_scale;
    sint16 shell_speed;
    uint16 shell_turn;
    sint16 turn_step;
    sint16 body_turn_step;
    uint16 gravity;
    sint16 speed_count;
    uint32 strides;
    uint32 thresholds;
    sint16 drag;
    uint16 slope_step;
    sint16 firing_frame;
    uint8 platform_scale;
};

typedef char TankSettingsSize[sizeof(TankSettings) == 0x48 ? 1 : -1];

struct TankProfile
{
    const TankSettings *data;
    RideSpeeds speeds;
    const uint8 *anims;

    bool Load(uint32 address);
};

class LevelResourceCursor
{
    const LoadedArchiveFile &file;
    uint32 offset;

public:
    LevelResourceCursor(const LoadedArchiveFile &owner, uint32 table) : file(owner), offset(table - owner.address)
    {
    }

    bool Next(uint32 sentinel, uint32 &address);
};

struct LevelResourceList : ObjectArchive
{
    TerrainNode &Node(uint32 address) const;
    CollisionNormals Normals(uint32 address, uint32 count) const;
    const LevelCollisionFace *TerrainFaces(const TerrainHeader &terrain, const TerrainNode &leaf) const;
    TerrainVertex *TerrainVertices(const TerrainHeader &terrain) const;
    uint32 TerrainSequence(const TerrainHeader &terrain, uint32 index) const;
    const VisibilityNode &Visibility(uint32 address) const;
    const VisibilityChildren &Children(uint32 node) const;
    const uint32 *VisibilityEntries(uint32 address, sint16 count) const;
    LevelLight *FindLight(uint32 address) const;
    LevelLight &Light(uint32 address) const;
    const SpotlightParameters &Spotlight(const LevelLight &source) const;
    const TerrainHeader &Terrain(uint32 address) const;
    LevelHeader &Header() const;
    SceneGroup *SceneGroups(uint32 address, uint32 count) const;
    PlacementList ReadPlacementList(uint32 address) const;
    DualShotSettings &DualShotProfile(const LevelResource &resource);
    CowboySettings &CowboyProfile(const LevelResource &resource);
    MonsterModel *Monster(uint32 address);
    PlatformMotion &Platform(uint32 payload);
    MonsterAnimation *MonsterClip(uint32 address);
    void LoadPlacements();
    LevelPlacement &PlacementAt(uint32 index);
    uint32 ScriptSetPlacementFrame(uint32 command);
    uint32 ScriptDisablePlacementGroup(uint32 command, uint32 guest_stack);
    LevelPlacement &Placement(uint32 address);
    bool UsesFixedExtents(const LevelModel &model) const;
    ModelSegment &Segment(uint32 address) const;
    const SegmentCollision &Collision(uint32 address) const;
    const LevelCollisionFace &CollisionFace(uint32 address) const;
    CollisionSphere *CollisionSpheres(const CollisionArray &array) const;
    CollisionBox *CollisionBoxes(uint32 address, uint32 count) const;
    const CollisionSphere &ContactSphere(uint32 address) const;
    const uint32 *ModelTable(const LevelResource &resource, uint32 count) const;
    ModelTextureFrame *FindModelTexture(uint32 address) const;
    ModelTextureFrame &ModelTexture(uint32 address) const;
    const ModelTextureFrame &AnimationFrame(const ModelTextureFrame &base, uint32 index) const;
    const uint32 *VertexColors(const LevelModel &model) const;
    ModelFace *Faces(uint32 address, uint32 count) const;
    ModelVertex *Vertices(uint32 address, uint32 count) const;
    LevelModel &Model(uint32 address) const;
    const LoadedArchiveFile &AssetFile(uint32 reference) const;
    LevelModelResource &ModelResource(uint32 address) const;
    LevelResource *Resource(uint32 address) const;
    const uint8 *Name(uint32 address) const;
    const char *DiagnosticName(uint32 address) const;
    uint32 ScriptEnablePlacementGroup(uint32 command, uint32 guest_stack);
    uint32 StartPlacements(uint32 guest_stack);
    uint32 ResetPlacements(uint32 guest_stack);
    void ApplyPlacementCommand(ScriptFields fields, uint32 guest_stack);
    uint32 SetObjectMirrorFlags(ScriptFields fields);
    uint32 FindBurstModel(uint32 variant) const;
    uint32 FindByName(const uint8 *name) const;
    uint32 InitializeLinks(const LevelHeader &level, uint32 guest_stack) const;
    uint32 FindByCommandName(uint32 name) const;
    uint32 FindByOptionalName(uint32 name) const;
    uint32 MarkActive(const LevelHeader &level) const;
    uint32 LinkLevelResources(const LevelHeader &level, uint32 guest_stack) const;

private:
    uint32 FindEntry(const uint8 *name, uint32 encoded_name) const;

    // each cowboy behavior has one resource across the shipped levels
    const LevelResource *dual_shot_res;
    DualShotSettings dual_shot_profile;
    const LevelResource *cowboy_res;
    CowboySettings cowboy_profile;

    // maximum distinct funplat_ payloads in one level
    enum
    {
        platform_capacity = 10
    };

    uint32 platform_count;
    PlatformMotion platforms[platform_capacity];

    // maximum distinct models and clips in a level including alternate chains
    enum
    {
        monster_model_capacity = 5,
        monster_clip_capacity = 43
    };

    uint32 monster_model_count;
    uint32 monster_clip_count;
    MonsterModel monster_models[monster_model_capacity];
    const MonsterAnimation *clip_srcs[monster_clip_capacity];
    MonsterAnimation monster_clips[monster_clip_capacity];

    // largest placement table in the 29 level files
    enum
    {
        placement_capacity = 502
    };

    LevelPlacement placements[placement_capacity];

    enum
    {
        grp_capacity = 26,
        member_capacity = 109
    };

    PlacementGroup grps[grp_capacity];
    LevelPlacement *members[member_capacity];
};

extern LevelResourceList level_res;

enum NamedResourceSlot
{
    ResourceBox = 0,
    ResourceSphere = 1,
    ResourceShadow = 2,
    ResourceShadow2 = 3,
    ResourceShadow3 = 4,
    ResourceHud = 5,
    ResourceFlame = 6,
    ResourcePuffa = 7,
    ResourceSplata = 8,
    ResourceDbg_cam = 9,
    ResourceWhack = 10,
    ResourceFonts = 11,
    ResourceGexeyes = 12,
    ResourcePufstar = 13,
    ResourcePtbug = 14,
    ResourceCoinfly = 15,
    ResourceCoinbon = 16,
    ResourceCoinpaw = 17,
    ResourceSunglass = 18,
    ResourceWaterfx = 19,
    ResourceDbgfont = 20,
    ResourceIcecube = 21,
    ResourceIntrofx = 22,
    ResourceBtimer = 23,
    ResourceSmokeb = 24,
    ResourceStarz = 25,
    ResourceMapicon = 26,
    ResourceSpitpowr = 27,
    ResourceGxspit = 28,
    ResourceSpitpowrSlot29 = 29,
    ResourceAmmo = 30,
    ResourceSpitpowi = 31,
    ResourceGxspiti = 32,
    ResourceSpitpowf = 33,
    ResourceGxspitf = 34,
    ResourceGatpoof = 35,
    ResourceGathole = 36,
    ResourceGexhead = 37,
    ResourceFxgreen = 38,
    ResourceRemred = 39,
    ResourceBossbar = 40,
    ResourceCount = 41
};

struct NamedResourceTable
{
    ObjectSlot *Spawn(ObjectSlot *event_slot, NamedResourceSlot slot, uint32 guest_stack) const;
    void Populate();
    void Clear();
    uint32 WhackEffectModel() const;
    uint32 Get(NamedResourceSlot slot) const;
    void Set(NamedResourceSlot slot, uint32 value);

private:
    uint32 values[ResourceCount];
};

extern NamedResourceTable named_res;

#endif
