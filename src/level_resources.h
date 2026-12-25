#ifndef G3_LEVEL_RESOURCES_H
#define G3_LEVEL_RESOURCES_H

#include "archive_directory.h"
#include <stddef.h>

// encoded level header, including the fields used during loading
struct G3LevelHeader
{
    uint32 root;
    uint32 reserved_04;
    uint32 version;
    uint8 reserved_0c[0x1c];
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
    uint8 reserved_58[0x14];
    sint32 minimum_height;
    uint32 flags;
    uint32 start_script;
    uint32 reserved_78;
    uint32 placement_count;
    uint32 placements;
    uint8 reserved_84[0xc];
    uint32 name;
    uint32 cold_model_name;
    uint8 reserved_98[0x18];
    uint16 start_heading;
    uint8 reserved_b2[0x26];
    uint32 category_names[3];
    uint32 item_count;
    uint32 reserved_e8;
    uint32 behaviors;
    uint8 reserved_f0[0x10];
    uint32 ordering_bucket_count;
    uint32 depth_bucket_shift;
    uint32 reserved_108;
    uint32 normal_count;
};

typedef char G3LevelHeaderSize[sizeof(G3LevelHeader) == 0x110 ? 1 : -1];
typedef char G3StartPositionOffset[offsetof(G3LevelHeader, start_position) == 0x28 ? 1 : -1];
typedef char G3ItemGoalOffset[offsetof(G3LevelHeader, item_goal) == 0x30 ? 1 : -1];
typedef char G3MinimumHeightOffset[offsetof(G3LevelHeader, minimum_height) == 0x6c ? 1 : -1];
typedef char G3ColdModelNameOffset[offsetof(G3LevelHeader, cold_model_name) == 0x94 ? 1 : -1];
typedef char G3StartHeadingOffset[offsetof(G3LevelHeader, start_heading) == 0xb0 ? 1 : -1];
typedef char G3LevelBehaviorOffset[offsetof(G3LevelHeader, behaviors) == 0xec ? 1 : -1];
typedef char G3FogFarOffset[offsetof(G3LevelHeader, fog_far) == 0x4c ? 1 : -1];
typedef char G3BlendOffset[offsetof(G3LevelHeader, blend) == 0x50 ? 1 : -1];
typedef char G3StartScriptOffset[offsetof(G3LevelHeader, start_script) == 0x74 ? 1 : -1];
typedef char G3PlacementCountOffset[offsetof(G3LevelHeader, placement_count) == 0x7c ? 1 : -1];
typedef char G3LevelNameOffset[offsetof(G3LevelHeader, name) == 0x90 ? 1 : -1];

struct G3LevelResource
{
    uint32 flags;
    uint16 reserved_04;
    uint16 ambient_voice;
    uint16 model_count;
    sint16 animation_count;
    uint32 models;
    uint32 animations;
    uint16 reserved_14;
    sint16 activation_radius;
    sint16 removal_radius;
    sint16 alternate_removal_radius;
    uint32 custom_data;
    uint32 behavior_name;
    uint32 name;
    uint8 reserved_28[8];
    uint32 event_flags;
    uint32 handler;
};

typedef char G3LevelResourceSize[sizeof(G3LevelResource) == 0x38 ? 1 : -1];

typedef char G3AmbientVoiceOffset[offsetof(G3LevelResource, ambient_voice) == 6 ? 1 : -1];

struct G3ModelResource
{
    G3LevelResource resource;
    uint32 reserved_38;
    uint32 render_flags;
    uint32 detail_thresholds;
};

struct G3LevelModel
{
    uint16 vertex_count;
    uint16 reserved_02;
    sint16 face_count;
    sint16 segment_count;
    uint32 vertices;
    uint32 reserved_0c;
    uint32 reserved_10;
    uint32 faces;
    uint32 segments;
    uint32 texture_animation;
    uint16 center[3];
    sint16 radius;
    uint16 half_extent[3];
    uint16 reserved_2e;
};

typedef char G3ModelResourceSize[sizeof(G3ModelResource) == 0x44 ? 1 : -1];
typedef char G3ModelThresholdOffset[offsetof(G3ModelResource, detail_thresholds) == 0x40 ? 1 : -1];
typedef char G3LevelModelSize[sizeof(G3LevelModel) == 0x30 ? 1 : -1];
typedef char G3ModelSegmentOffset[offsetof(G3LevelModel, segments) == 0x18 ? 1 : -1];
typedef char G3ModelRadiusOffset[offsetof(G3LevelModel, radius) == 0x26 ? 1 : -1];
typedef char G3ModelExtentOffset[offsetof(G3LevelModel, half_extent) == 0x28 ? 1 : -1];

struct G3LevelPlacement
{
    uint32 resource;
    uint32 group;
    uint16 rotation[3];
    uint16 rotation_aux;
    uint16 position[3];
    uint16 reserved_16;
    uint32 flags;
    uint32 custom_data;
    uint32 object;
    uint32 paths;
    uint32 event_sequences;
    uint16 item_count;
    uint16 item_id;
    uint32 restore_data;
};

typedef char G3PlacementSize[sizeof(G3LevelPlacement) == 0x34 ? 1 : -1];
typedef char G3ResourceRadiusOffset[offsetof(G3LevelResource, activation_radius) == 0x16 ? 1 : -1];
typedef char G3ResourceHandlerOffset[offsetof(G3LevelResource, handler) == 0x34 ? 1 : -1];
typedef char G3PlacementRotationOffset[offsetof(G3LevelPlacement, rotation) == 8 ? 1 : -1];
typedef char G3PlacementPositionOffset[offsetof(G3LevelPlacement, position) == 0x10 ? 1 : -1];
typedef char G3PlacementObjectOffset[offsetof(G3LevelPlacement, object) == 0x20 ? 1 : -1];
typedef char G3PlacementItemOffset[offsetof(G3LevelPlacement, item_id) == 0x2e ? 1 : -1];
typedef char G3PlacementFlagsOffset[offsetof(G3LevelPlacement, flags) == 0x18 ? 1 : -1];
typedef char G3LevelItemCountOffset[offsetof(G3LevelHeader, item_count) == 0xe4 ? 1 : -1];

struct G3PlacementGroup
{
    uint32 count;
    const uint32 *members;
};

struct G3LevelResourceList : G3ArchiveFileView
{
    G3LevelHeader &Header(uint32 address) const;
    G3PlacementGroup Group(uint32 address) const;
    G3LevelPlacement &Placement(uint32 address) const;
    G3LevelModel &Model(uint32 address) const;
    G3ModelResource &ModelResource(uint32 address) const;
    G3LevelResource *Resource(uint32 address) const;
    const uint8 *Name(uint32 address) const;
    bool ReadEntry(uint32 cursor, uint32 sentinel, uint32 &address) const;
    uint32 Find(uint32 game, const uint8 *name, uint32 encoded_name) const;
    uint32 InitializeLinks(const G3LevelHeader &level, uint32 guest_stack) const;
    uint32 MarkActive(const G3LevelHeader &level) const;
};

extern G3LevelResourceList level_resources;

uint32 G3SpawnPlacement(uint32 placement, uint32 guest_stack);
uint32 G3SpawnPlacementGroup(uint32 placement, uint32 guest_stack);
uint32 G3SpawnNearbyPlacements(uint32 placement, uint32 camera, uint32 guest_stack);
uint32 G3PlacementResourceOrdinal(uint32 placement);
void G3DisablePlacement(uint32 placement, uint32 guest_stack);
void G3EnablePlacement(uint32 placement, uint32 guest_stack);
uint32 G3DispatchPlacementStart(uint32 records, uint32 count, uint32 guest_stack);
uint32 G3DispatchPlacementReset(uint32 records, uint32 count, uint32 guest_stack);
uint32 G3SelectDetailModel(uint32 object, const G3ModelResource &descriptor, uint32 depth);
uint32 G3SetLevelCheckpoint(uint32 object, uint32 game, uint32 script);
uint32 G3ResetPlacementFlags(uint32 game);

enum G3NamedResourceSlot
{
    G3ResourceBox = 0,
    G3ResourceSphere = 1,
    G3ResourceShadow = 2,
    G3ResourceShadow2 = 3,
    G3ResourceShadow3 = 4,
    G3ResourceHud = 5,
    G3ResourceFlame = 6,
    G3ResourcePuffa = 7,
    G3ResourceSplata = 8,
    G3ResourceDbg_cam = 9,
    G3ResourceWhack = 10,
    G3ResourceFonts = 11,
    G3ResourceGexeyes = 12,
    G3ResourcePufstar = 13,
    G3ResourcePtbug = 14,
    G3ResourceCoinfly = 15,
    G3ResourceCoinbon = 16,
    G3ResourceCoinpaw = 17,
    G3ResourceSunglass = 18,
    G3ResourceWaterfx = 19,
    G3ResourceDbgfont = 20,
    G3ResourceIcecube = 21,
    G3ResourceIntrofx = 22,
    G3ResourceBtimer = 23,
    G3ResourceSmokeb = 24,
    G3ResourceStarz = 25,
    G3ResourceMapicon = 26,
    G3ResourceSpitpowr = 27,
    G3ResourceGxspit = 28,
    G3ResourceSpitpowrSlot29 = 29,
    G3ResourceAmmo = 30,
    G3ResourceSpitpowi = 31,
    G3ResourceGxspiti = 32,
    G3ResourceSpitpowf = 33,
    G3ResourceGxspitf = 34,
    G3ResourceGatpoof = 35,
    G3ResourceGathole = 36,
    G3ResourceGexhead = 37,
    G3ResourceFxgreen = 38,
    G3ResourceRemred = 39,
    G3ResourceBossbar = 40,
    G3ResourceCount = 41
};

struct G3NamedResourceTable
{
    void Clear();
    void Populate();
    uint32 Get(uint32 index) const;
    void Set(uint32 index, uint32 value);

private:
    uint32 values[G3ResourceCount];
};

extern G3NamedResourceTable named_resources;

#endif
