#ifndef OBJECT_POOL_H
#define OBJECT_POOL_H

class GameProgress;
struct EffectTransform;
struct EffectOrigin;
struct EffectState;

#include <stddef.h>

#include "game_vectors.h"
#include "xport.h"
#include "collision_state.h"
#include "frame_buffers.h"
#include "sound_effect.h"
#include "level_resources.h"
#include "path_cursor.h"

struct LevelPlacement;
struct StateEventPayload;
struct LevelEventState;
struct CostumeChangePlane;
struct AnimationMasks;
struct AnimationChannels;

struct ObjectAnimation
{
    AnimationMasks *masks;
    AnimationChannels *channels;
    sint16 channel_capacity;

    void Reset();
    uint32 Release(uint32 result);
    uint32 InitializeChannels(const LevelModel &model, const AnimationClip &clip);
    void AllocateMasks(sint32 segs);
    void AllocateChannels();
};

struct ObjectSlot;

struct ObjectCategoryLinks
{
    // points to the category head or the preceding object's next field
    ObjectSlot **previous;
    ObjectSlot *next;
};

struct ObjectLinks
{
    ObjectCategoryLinks category;
    bool category_bound;
    ObjectSlot *next;
    ObjectSlot *previous;
    PackedObjectIdentity token;
};

struct ObjectSoundState
{
    uint32 effect_handle;
    uint32 timed_handle;
    sint16 volume;
    sint16 pitch;
    sint16 timer;
    sint16 cooldown;
    uint32 delayed_handle;
    uint32 delay;
};

typedef char ObjectSoundSize[sizeof(ObjectSoundState) == 24 ? 1 : -1];
typedef char ObjectSoundDelayOffset[offsetof(ObjectSoundState, delayed_handle) == 16 ? 1 : -1];

struct ObjectTranslation;
struct GatgunProfile;

struct RideSlope
{
    void Align(const sint16 *surface, sint16 (&angles)[4], uint16 step);

    Vector3sAux previous;
    Vector3sAux normal;
    Vector3sAux axis;
    sint16 progress;
    sint16 limit;
};

struct RideMotion
{
    sint16 mode;
    sint16 action;
    sint16 heading;
    sint16 bank;
    sint16 desired_heading;
    sint16 speed;
    sint16 speed_idx;
    sint16 vertical_speed;
    RideSlope slope;
};

typedef char RideSlopeSize[sizeof(RideSlope) == 0x1c ? 1 : -1];
typedef char RideMotionSize[sizeof(RideMotion) == 0x2c ? 1 : -1];

struct BurroState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    RideMotion motion;
    uint8 airborne;
    uint8 can_move;
    uint8 footing;
    uint8 knockback;
    uint8 attacking;
    uint8 sliding;
    uint8 was_sliding;
    uint8 slide_timer;
    uint8 hit_registered;
    uint8 sound_active;

    void Initialize(ObjectSlot *event_slot);
    uint32 Steer(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateSpeed(uint32 direction, const MountProfile &settings);
    void Animate(ObjectRenderState &actor);
    void UpdateBank(ObjectRenderState &actor, const MountProfile &settings);
    void AlignToSlope(ObjectRenderState &actor, const MountProfile &settings);
    void Move(ObjectSlot *event_slot, const MountProfile &settings);
    void UpdateMovementFlags();
    void UpdateSlide(ObjectRenderState &actor, const MountProfile &settings);
    void ClearKnockback();
    void UpdateJump(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateAttack(ObjectRenderState &actor);
    void UpdateVerticalMotion(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, const MountProfile &settings);
    void Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
};

typedef char BurroStateSize[sizeof(BurroState) == 0x36 ? 1 : -1];

struct CamelState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    RideMotion motion;
    uint8 airborne;
    uint8 can_move;
    uint8 footing;
    uint8 knockback;
    uint8 attack_enabled;
    uint8 reserved_31[3];
    uint8 exit_requested;

    void Initialize(ObjectSlot *event_slot);
    uint32 Steer(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateSpeed(uint32 input, const MountProfile &settings);
    void Animate(ObjectRenderState &actor);
    void UpdateBank(ObjectRenderState &actor, const MountProfile &settings);
    void AlignToSlope(ObjectRenderState &actor, const MountProfile &settings);
    void Move(ObjectSlot *event_slot, const MountProfile &settings);
    void CheckFooting();
    void FollowPlatform(ObjectSlot *event_slot, const MountProfile &settings);
    void ReactToImpact(ObjectSlot *event_slot);
    void RequestJump(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateGroundMotion(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
    void Damage(ObjectSlot *event_slot, const ContactPacket *contact);
};

typedef char CamelStateSize[sizeof(CamelState) == 0x36 ? 1 : -1];

struct GatorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    RideMotion motion;
    uint8 airborne;
    uint8 can_move;
    uint8 footing;
    uint8 knockback;
    uint8 attacking;
    uint8 reserved_31;
    sint16 reaction_x;
    sint16 reaction_y;

    void Initialize(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 Steer(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateSpeed(uint32 direction, const MountProfile &settings);
    void Animate(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateBank(ObjectRenderState &actor, const MountProfile &settings);
    void AlignToSlope(ObjectRenderState &actor, const MountProfile &settings);
    void Move(ObjectSlot *event_slot, const MountProfile &settings);
    void FollowPath(ObjectSlot *event_slot, uint32 guest_stack);
    void UpdateMovementFlags(ObjectRenderState &actor);
    void ApplyKnockback(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateAttack(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateVerticalMotion(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
    void ReverseCollision(ObjectSlot *event_slot, const ObjectTranslation &correction);
};

typedef char GatorStateSize[sizeof(GatorState) == 0x36 ? 1 : -1];

struct KangaState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    RideMotion motion;
    sint16 reaction_x;
    sint16 reaction_y;
    uint8 reserved_30;
    uint8 can_move;
    uint8 footing;
    uint8 knockback;
    uint8 attacking;
    uint8 hit_registered;

    void Initialize(ObjectSlot *event_slot);
    uint32 Steer(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateSpeed(uint32 heading, const MountProfile &settings);
    void Animate(ObjectRenderState &actor);
    void Move(ObjectSlot *event_slot, const MountProfile &settings);
    void CheckFooting();
    void FollowPlatform(ObjectRenderState &actor, const MountProfile &settings);
    void ReactToImpact(ObjectRenderState &actor);
    void RequestJump(ObjectRenderState &actor, const MountProfile &settings);
    void RequestAttack(ObjectRenderState &actor);
    void UpdateJump(ObjectRenderState &actor, const MountProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, const MountProfile &settings);
    void Update(ObjectSlot *event_slot, const MountProfile &settings, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const MountProfile &settings, uint32 guest_stack);
};

typedef char KangaStateSize[sizeof(KangaState) == 0x36 ? 1 : -1];

struct SnowboardState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack);

    RideMotion motion;
    uint8 can_move;
    uint8 footing;
    uint8 reset_speed;
    uint8 cycle;
    uint8 exit_requested;

    void Initialize(SoundEffectState &sound);
    uint32 Steer(ObjectRenderState &actor, const SnowboardProfile &settings);
    void UpdateSpeed(uint32 input, const SnowboardProfile &settings);
    void Animate(ObjectRenderState &actor);
    void UpdateBank(ObjectRenderState &actor, const SnowboardProfile &settings);
    void AlignToSlope(ObjectRenderState &actor, const SnowboardProfile &settings);
    void Move(ObjectSlot *event_slot, const SnowboardProfile &settings);
    void CheckFooting();
    void FollowPlatform(ObjectSlot *event_slot, const SnowboardProfile &settings);
    void RequestJump(ObjectRenderState &actor, const SnowboardProfile &settings);
    void UpdateGroundMotion(ObjectRenderState &actor, const SnowboardProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, SoundEffectState &sound, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const SnowboardProfile &settings, uint32 guest_stack);
    void Damage(ObjectSlot *event_slot, const ContactPacket *contact);
};

typedef char SnowboardStateSize[sizeof(SnowboardState) == 0x32 ? 1 : -1];

struct TankState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 mode;
    sint16 heading;
    sint16 desired_heading;
    sint16 speed;
    sint16 speed_idx;
    sint16 vertical_speed;
    sint16 cooldown;
    RideSlope slope;
    uint8 can_move;
    uint8 blocked;
    uint8 fired;
    uint8 reversing;
    uint8 cleanup_timer;
    uint8 exit_requested;
    uint8 vibrating;

    void Initialize(ObjectRenderState &actor, const TankProfile &settings);
    uint32 Steer(ObjectRenderState &actor, const TankProfile &settings);
    void UpdateSpeed(uint32 input, const TankProfile &settings);
    void Animate(ObjectRenderState &actor, const TankProfile &settings);
    void AlignToSlope(ObjectRenderState &actor, const TankProfile &settings);
    void Move(ObjectSlot *event_slot, const TankProfile &settings);
    void CheckFooting(uint32 guest_stack);
    void FollowPlatform(ObjectSlot *event_slot, const TankProfile &settings);
    void UpdateIdle(ObjectRenderState &actor, const TankProfile &settings);
    void UpdateGroundMotion(ObjectRenderState &actor, const TankProfile &settings);
    void UpdateRide(ObjectSlot *event_slot, const TankProfile &settings, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, const TankProfile &settings, uint32 guest_stack);
    void Cleanup(ObjectRenderState &actor);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const TankProfile &settings, uint32 guest_stack);
};

typedef char TankStateSize[sizeof(TankState) == 0x32 ? 1 : -1];

struct ObjectTranslation
{
    uint16 axis[3];

    static ObjectTranslation FromVector(const SVECTOR &vector);
};

typedef char ObjectTranslationSize[sizeof(ObjectTranslation) == 6 ? 1 : -1];

struct PlayerDisplacement
{
    ObjectTranslation translation;
    uint16 yaw;
};

typedef char PlayerDisplacementSize[sizeof(PlayerDisplacement) == 8 ? 1 : -1];

struct TerrainContactDecision
{
    bool skip;
};

struct PlankVelocityQuery
{
    sint16 velocity;
};

struct DamagePacket;
struct LaunchVelocity;

struct PolarVelocity
{
    sint16 pitch;
    sint16 mag;
};

struct ProjectileVector
{
    sint16 vx;
    sint16 vy;
    sint16 vz;
};

struct ShooterActivation
{
    sint16 command;
    sint16 aim_mode;
};

struct PlayerLookAngles
{
    uint16 angles[3];
};

struct ShooterAimQuery
{
    Vector3s position;
    bool received;

    ShooterAimQuery() : received(false)
    {
    }
};

struct ZiplineDetachQuery
{
    uint32 script;

    ZiplineDetachQuery() : script(0)
    {
    }
};

struct CameraContact;

struct StateEventFields
{
    uint32 value;
    LevelPlacement *placement;
    ObjectSlot *platform;
    EffectState *particle;
    const ObjectTranslation *translation;
    const PlayerDisplacement *displacement;
    TerrainContactDecision *terrain_contact;
    const DamagePacket *damage;
    const ContactPacket *contact;
    PlankVelocityQuery *plank;
    const LaunchVelocity *launch;
    const PolarVelocity *polar;
    const ProjectileVector *projectile;
    const ShooterActivation *activation;

    PlayerLookAngles *look_angles;
    ShooterAimQuery *shooter_aim;
    ZiplineDetachQuery *zipline_detach;
    CameraContact *camera_contact;

    StateEventFields() : value(0), placement(0), platform(0), particle(0), translation(0), displacement(0), terrain_contact(0), damage(0), contact(0), plank(0), launch(0), polar(0), projectile(0), activation(0), look_angles(0), shooter_aim(0), zipline_detach(0), camera_contact(0)
    {
    }
};

struct StateEventPayload : StateEventFields
{
    StateEventPayload(EffectState &source);

    StateEventPayload(LevelPlacement &entry)
    {
        placement = &entry;
    }

    StateEventPayload(uint32 scalar)
    {
        value = scalar;
    }

    StateEventPayload(PackedObjectIdentity source)
    {
        value = source.identity;
    }

    StateEventPayload(ObjectSlot &surface)
    {
        platform = &surface;
    }

    StateEventPayload(const ObjectTranslation &offset)
    {
        translation = &offset;
    }

    StateEventPayload(const PlayerDisplacement &delta)
    {
        displacement = &delta;
    }

    StateEventPayload(TerrainContactDecision &decision)
    {
        terrain_contact = &decision;
    }

    StateEventPayload(const ContactPacket &source)
    {
        contact = &source;
    }

    StateEventPayload(const DamagePacket &hit)
    {
        damage = &hit;
    }

    StateEventPayload(const DamagePacket &hit, const ContactPacket &source)
    {
        damage = &hit;
        contact = &source;
    }

    StateEventPayload(PlankVelocityQuery &query)
    {
        plank = &query;
    }

    StateEventPayload(const LaunchVelocity &velocity)
    {
        launch = &velocity;
    }

    StateEventPayload(const PolarVelocity &velocity)
    {
        polar = &velocity;
    }

    StateEventPayload(const ProjectileVector &vector)
    {
        projectile = &vector;
    }

    StateEventPayload(const ShooterActivation &request)
    {
        activation = &request;
    }

    StateEventPayload(PlayerLookAngles &output)
    {
        look_angles = &output;
    }

    StateEventPayload(ShooterAimQuery &query)
    {
        shooter_aim = &query;
    }

    StateEventPayload(CameraContact &query)
    {
        camera_contact = &query;
    }

    StateEventPayload(ZiplineDetachQuery &query)
    {
        zipline_detach = &query;
    }
};

struct LevelEventEntry;
struct LevelCodeBinding;

struct ObjectEventHandler
{
    enum Kind
    {
        empty,
        on_destroy,
        on_generic_object,
        on_collectible,
        on_costume_change,
        on_timed_tex,
        on_parent_contact,
        on_generator,
        on_level_tv,
        on_morph,
        on_power_tv,
        on_player,
        on_ptbug,
        on_r_remote,
        on_pickup_effect,
        on_spit_power,
        on_stars,
        on_end_tv,
        level_module
    };

    Kind kind;
    LevelEventEntry *entry;

    const LevelCodeBinding *Binding() const;

    bool SameTarget(const ObjectEventHandler &other) const
    {
        return kind == other.kind && entry == other.entry;
    }

    static ObjectEventHandler None()
    {
        ObjectEventHandler handler = {empty, 0};
        return handler;
    }

    static ObjectEventHandler Destruction()
    {
        ObjectEventHandler handler = {on_destroy, 0};
        return handler;
    }

    static ObjectEventHandler Resolve(uint32 token);
    uint32 Token() const;

    bool Empty() const
    {
        return kind == empty;
    }

    uint32 Invoke(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack) const;
};

struct ObjectPose
{
    void EmitKangaDust(uint32 heading, uint32 speed) const;
    void EmitSnowboardDust(uint32 heading, uint32 speed) const;
    void EmitTankDust(uint32 heading, uint32 speed) const;
    void EmitCamelDust(uint32 heading, uint32 speed) const;
    void EmitBurroDust(uint32 angle, uint32 speed) const;

    void SetMissileOrientation(uint32 heading, uint32 pitch);

    uint32 DebugMonsterFacesContact(const sint16 (&direction)[3]) const;
    uint32 MonsterFacesContact(const sint16 (&direction)[3]) const;

    void PositionLogo();

    Vector3s pos;
    sint16 frame;
    PoseAngles angles;
    Vector3s scale;
    uint16 animation;

    void FaceShooterAim(ObjectSlot &shooter, GameProgress *game, uint32 guest_stack);
    uint32 Translate(const ObjectTranslation &delta);
    ObjectTranslation MoveOnSlope(sint16 heading, sint16 local_y);
    void OrientSegment(const ModelSegment &seg, MATRIX &matrix, MATRIX &parent_matrix, const uint32 *column_scale) const;
    uint32 MoveForward(uint32 distance);
    uint32 SteerToward(uint32 turn, uint32 speed, const sint16 *target, uint32 flags);
    uint32 MoveTowardXY(const sint16 *target, uint32 distance, uint32 turn, bool *aligned);
    uint32 MoveTowardPoint(const sint16 (&target)[3], uint32 distance, uint32 turn, uint32 threshold);
    uint32 SaveLevelTvPosition();
    void RotateSegmentOffset(const sint16 (&basis)[3][3], const sint16 (&offset)[3]);
    void SetPositionFromTranslation(const sint32 (&translation)[3]);
};

struct DoorHinge
{
    sint16 direction;
    sint16 reserved_fe;
    uint16 options;
    sint16 upper_x;
};

struct ObjectSurface
{
    uint32 face;
    const CostumeChangePlane *plane;

    bool Present() const
    {
        return face != 0 || plane != 0;
    }

    void SetFace(uint32 value)
    {
        face = value;
        plane = 0;
    }

    void SetPlane(const CostumeChangePlane &value)
    {
        face = 0;
        plane = &value;
    }
};

struct SegmentRotation
{
    sint16 x, y, z;
    uint16 selector;
};

struct SegmentRotationSource
{
    const SegmentRotation *commands;
    uint32 count;

    template <uint32 N>
    void Bind(const SegmentRotation (&values)[N])
    {
        commands = values;
        count = N;
    }

    void Clear()
    {
        commands = 0;
        count = 0;
    }
};

struct SupportFace
{
    uint32 file_reference;
    bool box;

    static SupportFace FromFile(uint32 reference)
    {
        SupportFace face = {reference, false};
        return face;
    }

    static SupportFace Box()
    {
        SupportFace face = {0, true};
        return face;
    }

    bool Empty() const
    {
        return !box && !file_reference;
    }

    uint32 Result() const
    {
        return box ? 0x800a0288 : file_reference;
    }

    uint16 Material() const;
};

struct ObjectRenderState;
struct FaceSpawnArguments;
typedef uint32 (*EffectUpdateHandler)(EffectState &effect, uint32 guest_stack);
struct FaceInitializeArguments;
typedef uint32 (*FaceInitializer)(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const ObjectRenderState &actor, const FaceInitializeArguments &arguments);

// script offsets for the render state are independent of native field layout
struct ObjectRenderState
{
    uint32 flags;
    uint32 event_flags;
    uint32 render_flags;
    uint32 resource;
    LevelPlacement *placement;
    uint32 private_data;
    uint32 custom_data;
    ObjectSlot *parent;
    SegmentMatrixSlot matrices;
    SegmentMatrixSlot prev_matrices;
    uint32 serial;
    uint32 parent_serial;
    ObjectSoundState sounds;
    ObjectPose pose;
    ObjectPose prev_pose;
    Vector3s initial_pos;
    sint16 light_idx;
    uint8 alpha;
    uint8 fade_dir;
    uint8 fade_delta;
    uint8 fade_remaining;
    uint8 reserved_94[10];
    sint16 tex_time;
    uint16 anim_accumulator;
    sint16 model_idx;
    SegmentRotationSource rot_commands;
    SupportFace floor_face;
    uint32 reserved_ac;
    Vector3sAux surface_n;
    uint32 center[3];
    uint16 half_extent[3];
    sint16 layer;
    const LevelLight *light_src;
    Vector3s light_dir;
    sint16 light_intensity;
    Vector3sAux ground_pos;
    EffectState *shadow_effects[2];
    ObjectEventHandler event_handler;
    uint32 reserved_f0;
    uint32 pending_sequence;
    ObjectSurface surface;

    union
    {
        Vector3sAux terrain_pos;
        DoorHinge hinge;
    };

    uint32 Category() const;
    uint32 AdvanceAnimationByDistanceOrTime(uint32 selector);
    uint32 AdvanceAnimationWithWrapEvent(uint32 rate);
    void SetObjectLightMatrices(MATRIX *prop_matrix) const;

    uint32 BarrelOverlaps(const ObjectRenderState &other, const BarrelProfile &settings) const;
    uint32 BarrelMoveAllowed(const ObjectTranslation &delta) const;
    uint32 BuildSegments(SegmentMatrixSlot dst, const LevelModel &model);
    uint32 RefreshSegments(SegmentMatrixSlot dst, const LevelModel &model);
    uint32 UpdatePoseFlags();
    uint32 UpdateExtents();
    uint32 ReuseAnimatedSegments(SegmentMatrixSlot dst, const LevelModel &model);
    uint32 RenderProjectedModel(const MATRIX &scene, uint32 packets, uint32 order_table, const ModelReflectionPlane *plane, uint32 depth, uint32 guest_stack, MATRIX *prop_matrix);
    uint32 RenderClippedModel(const MATRIX &scene, uint32 packets, uint32 order_table, uint32 depth);
    uint32 RequestAnimation(uint32 animation, uint32 frame_val);
    uint32 EnabledCategoryMask() const;
    uint32 AnimationFrameCount() const;
    uint32 NextAnimationFrame() const;
    uint32 SetAnimationFrame(uint32 requested, uint32 repeat);
    uint32 SetObjectAnimation(uint32 animation, uint32 frame_val);

    void CopyTerrainContact(const ObjectRenderState &source)
    {
        surface = source.surface;
        terrain_pos = source.terrain_pos;
    }

    uint16 TerrainMaterial() const;
    void Place(const LevelPlacement &entry);
    void InheritPose(const ObjectRenderState &source);
    void SetUnitScale();
    static uint32 AdvanceAnimationFrame(ObjectRenderState *actor, uint32 repeat);
    void InitializeExtents();
    uint32 ProcessRemovalSounds();
    uint32 StepAnimationBack();
    uint32 ProcessNonDestructionRemovalSounds();
    uint32 EmitModelFragments() const;
    uint32 ScatterModelFragments() const;
    uint32 TransformFragmentOffset(uint32 x, uint32 y, uint32 z, uint16 (&output)[3]) const;
    uint32 StartFade(uint32 duration, uint32 direction);
    uint32 SelectTextureFrame(uint32 selector);
    uint32 CurrentTextureFrame() const;
    uint32 IsInLookFocus() const;
    uint32 ApplyDamage(uint8 *health, const DamagePacket &packet, const ContactPacket &contact) const;
    uint32 UpdateObjectSounds();
    uint32 PlayAnimationSounds() const;
    uint32 PlaySpatialSound(uint32 sound, uint32 pitch, uint32 volume, uint32 radius) const;
    uint32 UpdateSpatialSound(uint32 handle, uint32 pitch, uint32 volume, uint32 radius) const;
    uint32 SpawnModelFragments(const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, const FaceSpawnArguments &arguments) const;
    uint32 SpawnModelFragmentsWithMotion(const sint16 *origin, const sint16 *velocity, const sint16 *acceleration, FaceInitializer initializer, EffectUpdateHandler callback) const;
    uint32 SpawnJointWhackBurst() const;
    void SpawnRadialEffects(uint32 outer_res, uint32 center_res) const;
    uint32 TranslateSegmentMatrices(const ObjectTranslation &delta);
    uint32 TranslatePreviousMatrices(const ObjectTranslation &delta, uint32 incoming_result);
    void SpawnPlayerRadialEffects() const;
    uint32 FindContactSegment(uint32 primitive) const;
    void CapturePose();
    void HoldLastAnimationFrame();
    void ProjectMuzzle(SVECTOR &offset, sint16 (&position)[3]) const;
    bool HasFirePower() const;
    uint32 BuildPlayerLookCommands(uint16 pitch, uint16 yaw);
};

typedef char PoseAnimationLayout[offsetof(ObjectPose, pos) == 0 && offsetof(ObjectPose, frame) == 6 && offsetof(ObjectPose, angles) == 8 && offsetof(ObjectPose, scale) == 0x10 && offsetof(ObjectPose, animation) == 0x16 ? 1 : -1];
typedef char ObjectPoseSize[sizeof(ObjectPose) == 24 ? 1 : -1];

struct CannonShell
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack);

    void Initialize(ObjectSlot *event_slot);
    void EmitTrail(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, GameProgress *game, uint32 proj_word, uint32 guest_stack);
    void Explode(ObjectSlot *event_slot);
    static uint32 Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    static void Scan(ObjectSlot *event_slot, GameProgress *game, uint32 proj_word, uint32 guest_stack);

    uint32 velocity[3];
    uint32 reserved_0c[2];
    uint32 acceleration;
    uint32 reserved_18[2];
    uint32 minimum_vel;
    uint32 lifetime;
    uint32 trail_res;
    uint32 trail_interval;
    uint32 trail_timer;
    uint32 exploded;
    uint32 owner_grace;
};

struct StationaryCannon
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    Vector3s camera_pos;
    Vector3s saved_pos;
    PoseAngles saved_camera_angles;
    PoseAngles saved_angles;
    sint16 pitch;
    sint16 reserved_1e;
    sint16 yaw;
    sint16 reserved_22;
    sint16 camera_yaw;
    sint16 cooldown;
    uint32 reserved_28;
    SoundEffectState turn_sound;
    uint32 reserved_3c[5];
    uint32 mode;

    void Initialize(ObjectSlot *event_slot);
    static uint32 MoveToward(sint16 (&output)[3], const sint16 (&pos0)[3], const sint16 (&pos1)[3], uint32 step);
    static uint32 TurnToward(sint16 (&output)[3], const sint16 (&angle0)[3], const sint16 (&angle1)[3], uint32 step);
    void UpdateRotation(ObjectSlot *event_slot);
    void ReadControls(const ObjectRenderState &actor, const CannonSettings &controls);
    static void AlignPlayer(ObjectSlot *event_slot, const CannonSettings &controls, GameProgress *game, uint32 guest_stack);
    void Shoot(ObjectSlot *event_slot, const CannonSettings &controls, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, GameProgress *game, const CannonSettings &controls, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot);
};

struct SegmentMasks
{
    uint32 spheres;
    uint32 faces;
    uint32 boxes;
};

struct AllwhackState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 kind;
    sint16 remaining;
    sint16 idle_anim;
    sint16 hit_anim;
    uint32 animated;
    MovementBounds bounds;
    ObjectSlot *children[3];
};

struct MorphFaceState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 activation_squared;
    uint32 release_squared;
    uint32 sound;
    sint16 reserved_0c;
    sint16 period;
    sint16 offset;
    sint16 countdown;
    sint16 hide_between_cycles;
    sint16 last_frame;
};

struct GuyState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    MovementBounds bounds;
    uint16 flags;
    sint16 timer;
    sint16 cycles;
    sint16 next_mode;
    sint16 queued_mode;
    sint16 phase;
    sint16 variant;
    sint16 stationary;
    sint16 health;
    sint16 selector;
    uint32 effect_res;
    ObjectSlot *tornado;
    sint32 attachment_index;
};

struct AnimatedGunState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    MovementBounds bounds;
    uint32 burst_res;
    uint32 bomb_res;
    uint32 counter;
    uint32 reversible;
    uint8 reserved_1c[0x30];
    uint32 mode;
};

struct FireEmitterState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 burst_res;
    uint32 side;
    uint32 radius_squared;
    uint32 offset;
    uint32 speed;
    uint32 spin;
};

typedef char AnimatedGunLayout[offsetof(AnimatedGunState, counter) == 0x14 && offsetof(AnimatedGunState, mode) == 0x4c && sizeof(AnimatedGunState) == 0x50 ? 1 : -1];
typedef char FireEmitterLayout[sizeof(FireEmitterState) == 0x18 ? 1 : -1];

struct AnimatedBombState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 velocity[3];
    uint32 acceleration[3];
    uint32 reserved_18[2];
    uint32 mag;
    uint32 type;
    uint32 variant;
    uint32 reserved_2c[5];

    enum Variant
    {
        Inactive,
        Bomb,
        Particle,
        Fragment
    };
};

struct MaskedBehavior
{
    union
    {
        AllwhackState allwhack;
        MorphFaceState morph_face;
        GuyState guy;
        AnimatedBombState bomb;
    };

    SegmentMasks masks;
    uint32 mode;
    uint32 lifetime;
};

typedef char SegmentMaskOffset[offsetof(MaskedBehavior, masks) == 0x40 ? 1 : -1];
typedef char BehaviorModeOffset[offsetof(MaskedBehavior, mode) == 0x4c ? 1 : -1];
typedef char BehaviorLifetimeOffset[offsetof(MaskedBehavior, lifetime) == 0x50 ? 1 : -1];
typedef char AllwhackChildrenOffset[offsetof(AllwhackState, children) == 0x18 ? 1 : -1];
typedef char GuyVariantOffset[offsetof(GuyState, variant) == 0x18 ? 1 : -1];
typedef char BombVariantOffset[offsetof(AnimatedBombState, type) == 0x24 && offsetof(AnimatedBombState, variant) == 0x28 ? 1 : -1];

struct PlayerMotion
{
    uint32 velocity[3];
    uint32 acceleration[3];
    uint32 speed_limit[3];
    uint32 flags;
    uint32 reserved_28[2];
    uint32 ability_flags;
    uint32 attack_count;
    uint32 reserved_38[5];
    uint32 mode;
    uint32 action;
};

typedef char PlayerMotionLayout[offsetof(PlayerMotion, velocity) == 0 && offsetof(PlayerMotion, mode) == 0x4c ? 1 : -1];
typedef char PlayerMotionFlagsOffset[offsetof(PlayerMotion, flags) == 0x24 ? 1 : -1];
typedef char PlayerMotionActionOffset[offsetof(PlayerMotion, action) == 0x50 ? 1 : -1];

struct CostumeChangePlane
{
    Vector3sAux position;
    Vector3sAux normal;
};

struct CostumeChange
{
    ObjectSlot *leader;
    ObjectSlot *follower;
    sint16 step;
    sint16 distance;
    sint16 lifetime;
    sint16 follow_heading;
    Vector3sAux direction;
    Vector3s axis;
    sint16 rot_step;
    CostumeChangePlane planes[2];

    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 message);
    uint32 Update(ObjectRenderState &actor);
    uint32 SetPlaneNormals(const uint16 (&vector)[4]);
    uint32 UpdatePlanePositions(const ObjectPose &pose);
    uint32 RotateDirection();
};

typedef char CostumePlaneLayout[sizeof(CostumeChangePlane) == 16 && offsetof(CostumeChangePlane, normal) == 8 ? 1 : -1];

struct MonsterGroupInput
{
    uint16 distance;
    sint16 height;
    sint16 angle;
};

struct MonsterContactSide;
struct MonsterState;
struct MonsterMotionSample;

struct MonsterBearing
{
    sint16 angle;
    uint16 distance;
};

struct MonsterPerception
{
    uint32 CaptureDebugMonsterPose(const ObjectRenderState &actor, const ObjectRenderState &peer);
    void CaptureMonsterPose(const ObjectRenderState &actor, const ObjectRenderState &peer);

    Vector3s player;
    sint16 player_heading;
    Vector3s origin;
    Vector3s home;
    uint16 distances[6];
    sint16 angles[6];
    sint16 heading;
    Vector3s sel;
    bool has_selection;
    sint16 remaining_time;

    void SelectMonsterPoint(MonsterState &state);
    void SelectDebugMonsterPoint(MonsterState &state);
    void MeasureDistances(const sint16 *target);
    void DebugMeasureDistances(const sint16 *target);
    void MeasureAngles(uint32 yaw, const sint16 *target);
    uint32 CopySelectedPoint(const sint16 *source);
    void DebugMeasureAngles(uint32 yaw, const sint16 *target);
    uint32 DebugCopySelectedPoint(const sint16 *source);
    MonsterBearing BearingFor(const MonsterState &state) const;
};

struct MonsterFloor
{
    uint32 kind;
    uint32 face;
    Vector3s normal;
    Vector3s position;

    void TraceFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack);
    void BoxFloor(ObjectSlot &slot);
    void QueryFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack);
    void QueryTerrain(ObjectSlot &slot, uint32 bottom, uint32 guest_stack);
    void DebugTraceFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack);
    void DebugBoxFloor(ObjectSlot &slot);
    void DebugQueryFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack);
    void DebugQueryTerrain(ObjectSlot &slot, uint32 bottom, uint32 guest_stack);
};

struct MonsterWatchPosition
{
    uint8 cell_x;
    uint8 cell_y;

    uint32 DebugCapture(const sint16 *position);
    uint32 DebugDistance(const sint16 *position) const;
    void Capture(const sint16 *source);
    uint32 Distance(const sint16 *position) const;
};

struct MonsterPlanarVelocity
{
    uint8 speed_x;
    uint8 speed_y;

    void Dampen(uint32 time);
    void DebugDeflect(const sint16 *delta);
    void DebugApplyFriction(uint32 time);
    void DebugDisplacement(uint16 (&output)[3], uint32 time) const;
    void Deflect(const sint16 *delta);
    void ApplyFriction(uint32 time);
    void Displacement(uint16 (&output)[3], uint32 time) const;
};

struct MonsterState
{
    static uint32 DebugHandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void DebugUpdateCounters(const MonsterPerception &snapshot, ObjectSlot &slot);
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    static uint32 DispatchEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    uint32 DebugNeedsDecision(const MonsterPerception &snapshot, MonsterModel *settings, const MonsterConfiguration &cfg);
    void DebugUpdateMovementWatch(const sint16 *position);

    uint32 DebugUpdateSightFlag(const sint16 *start, const sint16 *end, uint32 guest_stack);
    void UpdateCounters(const MonsterPerception &snapshot, ObjectSlot &slot);

    uint32 ShouldTransition(const MonsterPerception &snapshot, MonsterModel *model, const MonsterConfiguration &cfg);

    void DebugStaggerSightCheck(const sint16 *start, const sint16 *end, uint32 stagger, uint32 guest_stack);

    uint8 mode;
    uint8 command;
    uint8 action;
    uint8 reserved_03;
    uint8 prev_command;
    uint8 trigger_grp;
    uint8 trigger_idx;
    uint8 command_step;
    uint8 action_count;
    uint8 transition_count;
    uint8 action_timer;
    uint8 command_timer;
    uint8 watch_frames;
    uint8 turn_result;
    uint8 reserved_0e;
    uint8 command_changed;
    uint8 transition_timer;
    uint8 reserved_11;
    MonsterWatchPosition packed_pos;
    uint32 reserved_14;
    uint32 flags;
    uint32 reserved_1c;
    uint16 phase;
    MonsterPlanarVelocity velocity;
    Vector3s target;
    Vector3s before_motion;
    Vector3s after_motion;
    uint8 reduced_timer;
    uint8 motion_timer;
    uint8 reserved_38[6];
    uint8 selection;
    uint8 has_minimum;
    sint16 vertical_vel;
    sint16 health;
    sint16 displacement_scale;
    sint16 phase_scale;
    uint8 vector_status;
    uint8 stall_delay;
    uint8 stall_count;
    uint8 reserved_4b;
    uint8 watch_distance;
    uint8 watch_angle;
    uint8 action_delay;
    uint8 reserved_4f;
    uint32 last_attack;
    const MonsterAnimation *animation;
    MonsterConfiguration behavior_settings;
    MonsterModel *cur_model;

    void UpdateMovementWatch(const sint16 *position);
    void UpdateSightFlag(const sint16 *start, const sint16 *end, uint32 guest_stack);
    void StaggerSightCheck(const sint16 *start, const sint16 *end, uint32 stagger, uint32 guest_stack);
    uint32 SelectAnimation(MonsterModel *model);
    uint32 CheckBehaviorFlags(MonsterModel *model);
    void ResolveSides(ObjectSlot &slot, uint32 guest_stack);
    void PrepareState(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void PrepareMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DispatchMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void UpdateActiveMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void UpdateIdleMode();
    void DispatchCommand(const MonsterPerception &snapshot, MonsterModel *model);
    void ClearBehaviorFlag();
    MonsterModel *ApplyTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, ObjectSlot &slot, uint32 guest_stack);
    void SelectPursuitCommand(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    uint32 DebugSelectAnimation(MonsterModel *model);
    uint32 DebugCheckBehaviorFlags(MonsterModel *model);
    void ResolveDebugSides(ObjectSlot &slot, uint32 guest_stack);
    void DebugPrintAction() const;
    void DebugPrintCommand() const;
    void DebugPrintState(uint32 desc, MonsterModel *model) const;
    void DebugSpawnTrigger(uint32 trigger, ObjectSlot &owner, uint32 guest_stack);
    void DebugApplyTriggerFlags(uint32 trigger);
    void DebugSelectMainState(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DebugPrepareMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DebugUpdateMainMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DebugUpdateActive(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DebugUpdateWander();
    void DebugDispatchCommand(const MonsterPerception &snapshot, MonsterModel *model);
    uint32 DebugClearBehaviorFlag();
    MonsterModel *DebugApplyTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, ObjectSlot &slot, uint32 guest_stack);

    void ResetAction();
    void SelectVectorAction(const MonsterPerception &snapshot, MonsterModel *model);
    void StartActionTwo();
    void SelectActionFour();
    void SelectActionNineteen();
    void AdvanceActionTwelve();
    void AdvanceActionEleven();
    void SelectActionByFlag();
    void AdvanceActionThree();
    void ChooseWanderAction(const MonsterPerception &snapshot, MonsterModel *model);
    void FinishCommandTwo();
    void FinishCommandEleven();
    void AdvanceTriggerAction(MonsterModel *model);
    uint32 SelectAlternate(const MonsterPerception &snapshot, const MonsterDecisionWeights &weights, uint32 difference, uint32 counter);
    uint32 CheckAdvance(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 CheckRetreat(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 CheckSpecial(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 CheckAlternate(const MonsterPerception &snapshot, const MonsterModel &model);
    uint32 AcceptTerrain();
    uint32 ShouldWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 percent);
    uint32 CheckWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void ExtendPath(const MonsterPerception &snapshot, uint32 angle);
    void ComputeYawDisplacement(const MonsterPerception &snapshot, uint16 (&output)[3], uint32 time) const;
    void UpdatePath(const MonsterPerception &snapshot, MonsterModel *model);
    MonsterBearing SelectBearing(const MonsterPerception &snapshot) const;
    void UpdateTarget(const ObjectRenderState &actor, MonsterPerception &snapshot) const;
    void SetTargetBeyondHome(const sint16 (&origin)[3], const sint16 (&home)[3], uint32 minimum);
    uint32 SetRandomTargetAroundHome(const sint16 (&home)[3], uint32 minimum);
    uint32 SampleStep(sint16 &time, MonsterMotionSample &motion, const ObjectRenderState &actor);
    uint32 ApplyStep(MonsterPerception &snapshot, ObjectRenderState &actor, uint32 movement_mode);
    uint32 MatchFlags(uint16 flag_bits) const;
    uint32 MatchGroup(const MonsterAnimationGroup &grp, const MonsterGroupInput &input, uint32 mask, uint32 previous) const;
    uint32 FindGroup(uint8 *output, const MonsterGroupInput &input, MonsterModel *model, uint32 mask, uint32 previous) const;
    void SpawnTrigger(uint32 trigger, ObjectSlot &owner, uint32 guest_stack);

    void DebugUpdatePursuit(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    uint32 DebugResetAction();
    void DebugSelectVectorAction(const MonsterPerception &snapshot, MonsterModel *model);
    uint32 DebugStartActionTwo();
    uint32 DebugSelectActionFour();
    uint32 DebugSelectActionNineteen();
    void DebugAdvanceActionTwelve();
    void DebugAdvanceActionEleven();
    void DebugSelectActionByFlag();
    void DebugAdvanceActionThree();
    void DebugChooseWanderAction(const MonsterPerception &snapshot, MonsterModel *model);
    uint32 DebugFinishCommandTwo();
    uint32 DebugFinishCommandEleven();
    void DebugAdvanceTriggerAction(MonsterModel *model);
    uint32 DebugSelectAlternate(const MonsterPerception &snapshot, const MonsterDecisionWeights &weights, uint32 difference, uint32 counter);
    uint32 DebugCheckAdvance(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 DebugCheckRetreat(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 DebugCheckSpecial(const MonsterPerception &snapshot, MonsterModel *model, uint32 health);
    uint32 DebugCheckAlternate(const MonsterPerception &snapshot, const MonsterModel &model);
    uint32 DebugAcceptTerrain();
    uint32 DebugShouldWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 percent);
    uint32 DebugCheckWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model);
    void DebugExtendPath(const MonsterPerception &snapshot, uint32 angle);
    void DebugComputeYawDisplacement(const MonsterPerception &snapshot, uint16 (&output)[3], uint32 time) const;
    void DebugUpdatePath(const MonsterPerception &snapshot, MonsterModel *model);
    MonsterBearing DebugSelectBearing(const MonsterPerception &snapshot) const;
    void DebugUpdateTarget(const ObjectRenderState &actor, MonsterPerception &snapshot) const;
    void DebugSetTargetBeyondHome(const sint16 (&origin)[3], const sint16 (&home)[3], uint32 minimum);
    uint32 DebugSetRandomTargetAroundHome(const sint16 (&home)[3], uint32 minimum);
    uint32 DebugSampleStep(sint16 &time, MonsterMotionSample &motion, const ObjectRenderState &actor);
    uint32 DebugApplyStep(MonsterPerception &snapshot, ObjectRenderState &actor, uint32 movement_mode);
    static uint32 DebugDispatchEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    uint32 DebugMatchFlags(uint16 flag_bits) const;
    uint32 DebugMatchGroup(const MonsterAnimationGroup &grp, const MonsterGroupInput &input, uint32 mask, uint32 previous) const;

    void UpdateWatch(uint16 distance);
    void ApplyTriggerFlags(uint32 trigger);
    uint32 DebugFindGroup(uint8 *output, const MonsterGroupInput &input, MonsterModel *settings, uint32 mask, uint32 previous) const;
    void ApplyPoseAnimation(ObjectPose &pose) const;

    bool NeedsPhysics(const sint16 *position, const sint16 *previous) const
    {
        return position[0] != previous[0] || position[1] != previous[1] || position[2] != previous[2] || vertical_vel != 0 || (flags & 0x100) != 0;
    }
};

typedef char MonsterMovementLayout[sizeof(MonsterWatchPosition) == 2 && sizeof(MonsterPlanarVelocity) == 2 && offsetof(MonsterState, packed_pos) == 0x12 && offsetof(MonsterState, velocity) == 0x22 ? 1 : -1];
typedef char MonsterStateLayout[offsetof(MonsterState, flags) == 0x18 && offsetof(MonsterState, target) == 0x24 && offsetof(MonsterState, before_motion) == 0x2a && offsetof(MonsterState, after_motion) == 0x30 && offsetof(MonsterState, vertical_vel) == 0x40 && offsetof(MonsterState, last_attack) == 0x50 ? 1 : -1];

struct PirateState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 alert_distance_sq;
    sint32 return_distance_sq;
    sint32 attack_distance_sq;
    sint32 chase_distance_sq;
    uint32 bounds;
    uint32 path;
    PathCursor cursor;
    sint16 timer;
    sint16 turn_timer;
    sint16 idle_duration;
    sint16 patrol_duration;
    sint16 attack_recovery;
    sint16 attack_delay;
    sint16 reaction_duration;
    sint16 defense_duration;
    sint16 turn_delay;
    sint16 chase_timeout;
    sint16 defense_delay;
    sint16 phase;
    sint16 turn_step;
    sint16 turn_threshold;
    sint16 attack_threshold;
    Vector3s home_pos;
    sint16 home_padding;
    uint8 reserved_42[10];
    uint32 mode;
};

typedef char PirateStateLayout[offsetof(PirateState, cursor) == 0x18 && offsetof(PirateState, phase) == 0x32 && offsetof(PirateState, home_pos) == 0x3a && offsetof(PirateState, mode) == 0x4c && sizeof(PirateState) == 0x50 ? 1 : -1];

struct BouncerSpring
{
    void Advance(uint32 mode, uint32 &position, uint32 target, sint32 limit);

    uint32 velocity;
    uint32 acceleration;
};

struct BouncerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    Vector3s origin;
    sint16 timer;
    // vertical speed replaces both configuration halfwords during a bounce
    uint32 settings_or_speed;
    uint32 motion[3];
    uint16 reserved_18;
    uint16 reserved_1a;
    uint32 phase;
    uint32 bouncing;
    PoseAngles home_angles;
    BouncerSpring springs[2];

    sint16 Extent() const
    {
        return (sint16)settings_or_speed;
    }

    sint16 Mode() const
    {
        return (sint16)(settings_or_speed >> 16);
    }
};

struct BoingerJump
{
    uint16 duration;
    uint16 animation;
    uint32 acceleration;
    uint32 launch_speed;
};

struct BoingerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 remaining;
    uint8 selection;
    uint8 enabled;
    BoingerJump jumps[2];
    uint32 accumulated;
    uint32 speed;
    uint32 script;
    sint16 grace;
    uint8 reserved_2a[0x22];
    uint32 mode;
};

typedef char BounceLayout[offsetof(BouncerState, motion) == 0xc && offsetof(BouncerState, home_angles) == 0x24 && offsetof(BouncerState, springs) == 0x2c && sizeof(BouncerState) == 0x3c && sizeof(BoingerJump) == 12 && offsetof(BoingerState, accumulated) == 0x1c && offsetof(BoingerState, mode) == 0x4c && sizeof(BoingerState) == 0x50 ? 1 : -1];

struct DoorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 lower_x;
    sint16 upper_z;
    sint16 lower_z;
    sint16 outer_span;
    sint16 inner_span;
    sint16 radius;
    sint16 points[3][3];
    uint8 stage;
    uint8 flags;
};

struct CountdownState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 minutes;
    sint16 seconds;
    sint16 ticks;
    uint16 reserved_06;
    uint32 remaining;
    uint32 reserved_0c;
    uint32 aborted;
    uint32 sequence;
    sint16 time_up;
    sint16 completed;

    uint32 Recalculate();

    bool Ending() const
    {
        return time_up != 0 || completed != 0;
    }
};

typedef char DoorHingeLayout[sizeof(DoorHinge) == 8 && offsetof(DoorHinge, options) == 4 ? 1 : -1];
typedef char DoorStateLayout[offsetof(DoorState, points) == 0xc && offsetof(DoorState, stage) == 0x1e && sizeof(DoorState) == 0x20 ? 1 : -1];
typedef char CountdownLayout[offsetof(CountdownState, time_up) == 0x18 && sizeof(CountdownState) == 0x1c ? 1 : -1];

struct DualShotCowboyState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 activation_squared;
    uint32 retreat_sq;
    uint32 home_yaw;
    Vector3s origin;
    Vector3s spawn_points[3];
    sint16 sel;
    sint16 armed;
    sint16 timer;
    uint16 fired;
    uint32 projectile;
    sint16 health;
    uint16 reserved_32;
    uint32 reserved_34;
    uint8 reserved_38[0x14];
    uint32 mode;
    sint16 *saved_health;
};

typedef char DualShotCowboyLayout[offsetof(DualShotCowboyState, projectile) == 0x2c && offsetof(DualShotCowboyState, mode) == 0x4c ? 1 : -1];

struct CowboyState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 activation_squared;
    uint32 retreat_sq;
    uint32 home_yaw;
    Vector3s origin;
    Vector3s spawn_points[3];
    sint16 sel;
    sint16 timer;
    sint16 fired;
    sint16 health;
    uint32 reserved_2c;
    uint32 projectile;
    uint16 event_flag;
    uint8 reserved_36[0x16];
    uint32 mode;
    sint16 *saved_health;
};

struct CrumblingPlatformState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    CrumblingPlatformSettings settings;
    sint16 timer;
    sint16 rest_z;
    uint32 vertical_force;
    uint32 vertical_vel;
    uint32 vertical_offset;
    uint32 force[2];
    uint32 velocity[2];
    uint32 tilt[2];
    uint32 player_contact;
    uint32 prev_contact;
    Vector3s angles;
    uint16 reserved_3e;
    PathCursor cursor;
    uint32 forward;
};

typedef char CowboyStateLayout[offsetof(CowboyState, spawn_points) == 0x12 && offsetof(CowboyState, mode) == 0x4c ? 1 : -1];
typedef char CrumblingPlatformLayout[offsetof(CrumblingPlatformState, angles) == 0x38 && offsetof(CrumblingPlatformState, cursor) == 0x40 && sizeof(CrumblingPlatformState) == 0x48 ? 1 : -1];

struct LevelCommandCursor;

struct PongballThrow
{
    sint16 turn_step;
    sint16 home_yaw;
    Vector3s offset;
    sint16 bone;
    sint16 fire_frame;
    sint16 speed;
    sint16 fired;
    sint16 spin;
    sint16 timer;
    sint16 delay;

    void Configure(const LevelCommandCursor &command);
};

struct SantaState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 radius_squared[2];
    uint32 reserved_08;
    uint32 projectile;
    uint32 path;
    sint16 point_count;
    sint16 start_idx;
    sint16 end_idx;
    sint16 phase_step;
    sint16 phase;
    PongballThrow attack;
    sint16 start_frame;
    sint16 end_frame;
    sint16 health;
    sint16 height_offset;
    sint16 target_height;
    sint16 *saved_health;
};

struct UtakerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 radius_squared[3];
    uint32 reserved_0c;
    uint32 projectile;
    PongballThrow attack;
    sint16 health;
    sint16 height_offset;
    sint16 target_height;
    uint8 reserved_32[0x1a];
    uint32 mode;
    sint16 *saved_health;
};

typedef char PongballThrowLayout[sizeof(PongballThrow) == 0x18 && offsetof(PongballThrow, offset) == 4 ? 1 : -1];
typedef char SantaStateLayout[offsetof(SantaState, attack) == 0x1e && offsetof(SantaState, health) == 0x3a ? 1 : -1];
typedef char UtakerStateLayout[offsetof(UtakerState, attack) == 0x14 && offsetof(UtakerState, mode) == 0x4c ? 1 : -1];

struct PongballLaunch
{
    sint16 speed;
    sint16 vertical;
    sint16 spin;
    sint16 height_offset;

    uint32 Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const;
};

struct WakballLaunch
{
    sint16 gravity;
    sint16 vertical;
    sint16 horizontal;
    sint16 spin;
    sint16 spin_axis;
    sint16 deflection_limit;
    sint16 deflection_factor;

    uint32 Dispatch(ObjectEventHandler target, ObjectSlot &projectile) const;
};

struct PongballState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 effect_res;
    SVECTOR velocity;
    sint16 return_speed;
    sint16 spin;
    sint16 height_offset;
    uint8 reserved_12[0x3a];
    sint32 mode;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Launch(ObjectSlot *event_slot, const PongballLaunch &launch);
    void Destroy(ObjectSlot *event_slot, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char PongballStateLayout[offsetof(PongballState, mode) == 0x4c && sizeof(PongballState) == 0x50 ? 1 : -1];

struct TrackerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 forward_speed;
    sint16 turn_limit;
    sint16 maximum_turn;
    sint16 turn_gain;
    sint16 lifetime;
    sint16 vertical_speed;
    sint16 maximum_climb;
    sint16 acceleration;
    sint16 descent_threshold;
    sint16 climb_threshold;
    sint16 trail_counter;

    void Configure(const TrackerLaunch &launch);
    void Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Trail(uint32 data, ObjectSlot *event_slot, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char TrackerStateSize[sizeof(TrackerState) == 22 ? 1 : -1];

struct WakballState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 effect_res;
    SVECTOR velocity;
    Vector3s angles;
    uint16 reserved_12;
    sint16 gravity;
    sint16 lifetime;
    sint16 timer;
    sint16 return_speed;
    sint16 return_vertical;
    sint16 spin;
    sint16 spin_axis;
    sint16 deflection_limit;
    sint16 deflection_factor;
    uint8 reserved_26[0x26];
    sint32 mode;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Launch(ObjectSlot *event_slot, const WakballLaunch &launch);
    void Destroy(ObjectSlot *event_slot, uint32 guest_stack);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char WakballStateLayout[offsetof(WakballState, angles) == 0xc && offsetof(WakballState, mode) == 0x4c && sizeof(WakballState) == 0x50 ? 1 : -1];

struct BomberState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 radius_squared[2];
    uint32 reserved_08;
    uint32 projectile;
    uint32 path;
    sint16 point_count;
    sint16 start_idx;
    sint16 end_idx;
    sint16 phase_step;
    sint16 phase;
    sint16 turn_step;
    sint16 home_yaw;
    Vector3s offset;
    sint16 bone;
    sint16 fire_frame;
    sint16 speed;
    sint16 spin;
    sint16 spin_axis;
    sint16 gravity;
    sint16 minimum;
    sint16 maximum;
    sint16 fired;
    sint16 lead;
    sint16 timer;
    sint16 delay;
    sint16 remaining;
    sint16 shots;
    sint16 start_frame;
    sint16 end_frame;
    sint16 health;
    sint16 deflection_limit;
    uint32 mode;
    sint16 deflection_factor;
    sint16 *saved_health;
};

typedef char BomberStateLayout[offsetof(BomberState, path) == 0x10 && offsetof(BomberState, offset) == 0x22 && offsetof(BomberState, health) == 0x48 && offsetof(BomberState, mode) == 0x4c && offsetof(BomberState, deflection_factor) == 0x50 ? 1 : -1];

struct PowerTvState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &data, uint32 guest_stack);

    sint16 reward;
    uint16 flags;
    sint16 first_tex;
    sint16 last_tex;
    sint16 anim_step;
    sint16 delay;
    sint16 flash;
    uint16 reserved_0e;
    uint32 mode;
    uint32 flash_phase;
    uint32 last_attack;
};

typedef char PowerTvLayout[offsetof(PowerTvState, mode) == 0x10 && sizeof(PowerTvState) == 0x1c ? 1 : -1];

struct CoinState
{
    uint32 velocity[3];
    uint32 acceleration[3];
    uint32 reserved_18[3];
    uint32 flags;
    uint32 reserved_28[2];
    uint32 kind;
    uint32 timer;
    sint16 initial_height;
    sint16 item_id;
};

typedef char CoinLayout[offsetof(CoinState, flags) == 0x24 && offsetof(CoinState, kind) == 0x30 && offsetof(CoinState, timer) == 0x34 && offsetof(CoinState, initial_height) == 0x38 && offsetof(CoinState, item_id) == 0x3a && sizeof(CoinState) == 0x3c ? 1 : -1];

struct FishState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void SelectMode(ObjectPose &pose, uint32 next_mode);
    void Initialize(ObjectSlot &slot);
    uint32 InsideBoundsXY(const ObjectPose &pose, uint32 dx, uint32 dy) const;
    void Evade(ObjectRenderState &actor) const;
    uint32 UpdateIdle(ObjectRenderState &actor);
    uint32 UpdateAlert(ObjectRenderState &actor);
    uint32 UpdateDeath(ObjectSlot &slot, uint32 guest_stack) const;
    void Update(ObjectSlot &slot, uint32 guest_stack);
    void TakeDamage(ObjectSlot &slot, uint32 guest_stack);
    void ClampPosition(ObjectPose &pose) const;
    uint32 ReachedTarget(const ObjectPose &pose, uint32 radius) const;
    void Roam(ObjectPose &pose);

    Vector3s target;
    uint16 reserved_06;
    uint32 choose_target;
    sint16 idle_speed;
    sint16 alert_speed;
    sint16 rise;
    sint16 speed;
    uint32 alert_distance_sq;
    uint32 alerted;
    MovementBounds bounds;
    sint16 remaining;
    sint16 drops_per_hit;
    uint8 reserved_2c[0x20];
    uint32 mode;
};

typedef char FishStateLayout[offsetof(FishState, bounds) == 0x1c && offsetof(FishState, remaining) == 0x28 && offsetof(FishState, mode) == 0x4c && sizeof(FishState) == 0x50 ? 1 : -1];

struct FanState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 timer;
    uint32 speed;
    sint16 strength;
    sint16 prev_x;
    sint16 flow_accumulator;
    sint16 flow_rate;
    sint16 player_accumulator;
    sint16 player_rate;
    uint32 force_timer;
    sint16 flow_spread;
    sint16 player_spread;
    uint32 radius_squared;
    uint32 sound_handle;
    uint32 random_offset;
    uint32 reserved_28;
    uint32 reserved_2c;
    uint32 at_speed;
    uint32 transition;
    FanSettings settings;
    sint16 engaged;
    uint32 mode;

    void Emit(ObjectSlot *event_slot, uint32 index);
    void EmitPlayerParticles(ObjectSlot *event_slot, const SVECTOR &position);
    void AffectPlayer(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char FanStateLayout[offsetof(FanState, settings) == 0x38 && offsetof(FanState, engaged) == 0x4a && offsetof(FanState, mode) == 0x4c && sizeof(FanState) == 0x50 ? 1 : -1];

struct PacketPage;

struct FragmentState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(ObjectSlot *event_slot);
    void ScatterPrimary(ObjectSlot *event_slot);
    void ScatterSecondary(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    static void Destroy(ObjectSlot *event_slot, uint32 guest_stack);
    static void Split(ObjectSlot *event_slot, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, uint32 guest_stack);
    static uint32 Render(const MATRIX &scene, ObjectSlot &owner, uint32 page, uint32 incoming_order_table, uint32);
    uint32 RenderFaces(const ModelSegment &seg, PacketPage &packets, const LevelModel &model, uint32 incoming_order_table) const;

    uint32 velocity[3];
    uint32 spin[2];
    uint32 gravity;
    uint32 reserved_18[3];
    uint32 lifetime;
    uint32 can_split;
    uint32 src_res;
    uint32 src_model;
    uint32 src_idx;
    uint32 first_material;
    uint32 light_idx;
};

typedef char FragmentLayout[offsetof(FragmentState, lifetime) == 0x24 && offsetof(FragmentState, src_model) == 0x30 && offsetof(FragmentState, light_idx) == 0x3c && sizeof(FragmentState) == 0x40 ? 1 : -1];

struct ChickenState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void SetMode(ObjectRenderState &actor, uint32 requested_mode);
    void Initialize(ObjectSlot &slot);
    void ClampToBounds(ObjectPose &pose) const;
    uint32 CanMove(const ObjectPose &pose, uint32 x, uint32 y) const;
    void Flee(ObjectRenderState &actor) const;
    static uint32 NearXY(const ObjectPose &pose, const sint16 (&point)[3], uint32 radius);
    void Wander(ObjectPose &pose);
    uint32 UpdateIdle(ObjectRenderState &actor);
    uint32 UpdateFlee(ObjectRenderState &actor);
    uint32 UpdateHit(ObjectRenderState &actor);
    void Update(ObjectSlot &slot);
    static void SpawnFeathers(const ObjectPose &pose);
    void Hit(ObjectSlot &slot, uint32 guest_stack);

    sint16 attachment_index;
    sint16 attached;
    uint32 reserved_04;
    sint32 speed;
    uint32 flee_radius_sq;
    uint32 player_near;
    uint32 reserved_14;
    sint16 ascent;
    sint16 descent;
    sint16 rise_speed;
    sint16 fall_speed;
    sint16 bounds[2][2];
    sint16 remaining;
    sint16 drops_per_hit;
    Vector3s target;
    uint16 reserved_32;
    uint32 arrived;
    uint32 reserved_38[5];
    uint32 mode;
};

struct ChunkState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    static void Finish(void);
    void Configure(ObjectSlot *event_slot, uint32 commands);

    uint32 reserved_00[2];
    Vector3sAux velocity;
    Vector3sAux acceleration;
    Vector3sAux angular_vel;
    sint16 lifetime;
    sint16 growth;
    sint16 speed;
    sint16 gravity;
    sint16 floor;
    sint16 spread;
    uint32 flags;
    uint32 effect_res;
    sint16 effect_interval;
    sint16 effect_counter;
    sint16 effect_gravity;
    sint16 effect_lifetime;
};

typedef char ChickenLayout[offsetof(ChickenState, bounds) == 0x20 && offsetof(ChickenState, target) == 0x2c && offsetof(ChickenState, mode) == 0x4c && sizeof(ChickenState) == 0x50 ? 1 : -1];
typedef char ChunkLayout[offsetof(ChunkState, angular_vel) == 0x18 && offsetof(ChunkState, flags) == 0x2c && offsetof(ChunkState, effect_lifetime) == 0x3a && sizeof(ChunkState) == 0x3c ? 1 : -1];

struct AttachmentState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(const ObjectSlot &slot);
    void FollowPartner(ObjectSlot &slot);

    uint32 index;
    ObjectSlot *linked;
};

struct BirdState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    PathCursor cursor;
    Vector3s target;
    sint16 speed;
    sint16 arrived;
    sint16 cooldown;
    sint16 cycles;
    sint16 next_mode;
    sint16 queued_mode;
    sint16 descent_ticks;
    sint16 phase;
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
    uint16 reserved_32;
    uint32 fragment_res;
    Vector3s minimum;
    Vector3s maximum;
    uint32 emitter_slot;
    uint32 reserved_48;
    uint32 mode;
};

typedef char BirdStateLayout[offsetof(BirdState, variant) == 0x1a && offsetof(BirdState, fragment_res) == 0x34 && offsetof(BirdState, emitter_slot) == 0x44 && offsetof(BirdState, mode) == 0x4c && sizeof(BirdState) == 0x50 ? 1 : -1];

struct TimedGeneratorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 payload, uint32 guest_stack);
    static void HandleCommand(ObjectSlot *event_slot, uint32 payload);

    uint32 timer;
    uint32 reserved;
    uint32 notified;
    uint32 waiting;
    uint32 children;
    EffectTransform *transform;
};

typedef char TimedGeneratorLayout[offsetof(TimedGeneratorState, children) == 0x10 ? 1 : -1];

struct ObjectGeneratorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void Configure(ObjectSlot &slot, uint32 commands, uint32 guest_stack);
    void Initialize(ObjectSlot &slot, uint32 guest_stack);
    void Update(ObjectSlot &slot, uint32 guest_stack);
    void ChildReleased();
    static void HandleCommand(ObjectSlot *event_slot, uint32 commands, uint32 guest_stack);

    uint32 resource;
    sint16 interval;
    sint16 timer;
    sint16 radius;
    sint16 lower_z;
    sint16 upper_z;
    sint16 maximum;
    sint16 children;
    uint16 reserved_12;
    uint32 active;
    PathCursor path_cursors[3];
};

struct FallGeneratorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(ObjectRenderState &actor, uint32);
    static uint32 Spawn(ObjectSlot &slot, uint32 resource, ObjectSlot *player, uint32 guest_stack);
    void Update(ObjectSlot &slot, uint32 guest_stack);

    uint32 reserved_00[9];
    uint32 delay;
    uint32 total_weight;
    uint32 cooldown;
};

struct FallingObjectState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Configure(uint32 commands);
    void Initialize(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
    static void EmitImpact(const sint16 (&position)[3], uint32 resource);
    void Update(ObjectSlot &slot);

    uint32 reserved_00[2];
    uint32 velocity;
    uint32 reserved_0c[2];
    uint32 acceleration;
    uint32 reserved_18[3];
    uint32 mode;
    uint32 impact_timer;
    PackedObjectIdentity linked;
    uint32 effect_res;
    uint32 repeats;
    uint32 spray_res;
    sint16 radius;
    sint16 repeat_mode;
    sint16 initial_acceleration;
    sint16 initial_vel;

    void Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
};

struct ObjectShadowScale
{
    uint32 reserved_00[18];
    sint16 height;
    sint16 radius;
};

typedef char GeneratorLayout[offsetof(ObjectGeneratorState, children) == 0x10 && offsetof(ObjectGeneratorState, path_cursors) == 0x18 && sizeof(ObjectGeneratorState) == 0x24 ? 1 : -1];
typedef char FallGeneratorLayout[offsetof(FallGeneratorState, delay) == 0x24 && sizeof(FallGeneratorState) == 0x30 ? 1 : -1];
typedef char FallingObjectLayout[offsetof(FallingObjectState, velocity) == 8 && offsetof(FallingObjectState, mode) == 0x24 && offsetof(FallingObjectState, linked) == 0x2c && offsetof(FallingObjectState, radius) == 0x3c && sizeof(FallingObjectState) == 0x44 ? 1 : -1];
typedef char ShadowScaleLayout[offsetof(ObjectShadowScale, height) == 0x48 && sizeof(ObjectShadowScale) == 0x4c ? 1 : -1];

struct CoverState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 first_seg;
    uint32 last_seg;
    uint32 step;
    uint32 timer;

    static sint32 SegmentDivisor(uint32 address);
    static uint32 DrawSegments(const MATRIX &scene, ObjectSlot &owner, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);
};

typedef char CoverStateSize[sizeof(CoverState) == 16 ? 1 : -1];

struct LookyState
{
    uint32 reserved[9];
    uint32 counter;
    uint16 screen_x;
    uint16 screen_y;
    uint32 scale;
    uint16 angles[3];
    uint16 padding;
    uint16 entering;
    uint16 enabled;
    sint32 script_idx;
    uint32 reserved_40[3];
    uint32 settled;

    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void Initialize(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot);
    static void PositionAtCamera(ObjectPose &pose);
    static uint32 Render(const MATRIX &, ObjectSlot &owner, uint32 packets, uint32 order_table, uint32 guest_stack);
    void LoadScriptIndex(uint32 address);
};

typedef char LookyLayout[offsetof(LookyState, counter) == 0x24 && offsetof(LookyState, script_idx) == 0x3c && offsetof(LookyState, settled) == 0x4c ? 1 : -1];

struct VaultState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack);

    uint32 reserved[9];
    uint8 ready;
    uint8 stopped;
    sint16 count;
    uint32 delay;
    uint8 sel;
    uint8 blink;
    uint16 elapsed;
    uint8 symbols[8];
    ObjectSlot *disps[6];

    void Initialize(const VaultSettings &settings);
    void Collect(ObjectSlot *event_slot, const VaultSettings &settings);
    void Update(ObjectSlot *event_slot, const VaultSettings &settings, uint32 &last_buttons, uint32 guest_stack);
    void Display() const;
    uint32 Check(const VaultSettings &settings);
    uint32 Input(const VaultSettings &settings, uint32 &last_buttons);
};

typedef char VaultLayout[offsetof(VaultState, ready) == 0x24 && offsetof(VaultState, disps) == 0x38 ? 1 : -1];

struct LogoSettings
{
    uint32 kind;
    uint16 screen_x;
    uint16 screen_y;
    uint16 rotation;
    sint16 scale;
};

struct LogoState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32);
    void Bind(ObjectSlot &slot);
    void Update(ObjectSlot &slot);
    static uint32 DrawLogo(const MATRIX &, ObjectSlot &owner, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);

    uint32 reserved[9];
    uint32 finished;
    uint32 counter;
    LogoSettings settings;

    void Initialize(uint32 address);
};

typedef char LogoLayout[sizeof(LogoSettings) == 12 && offsetof(LogoState, finished) == 0x24 && offsetof(LogoState, settings) == 0x2c ? 1 : -1];

struct IntroActor
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32);

    uint32 reserved[9];
    uint32 counter;
    uint32 mode;
    uint32 trigger;
    uint32 parameters[2];
    uint32 reserved_38[5];
    uint32 anim_step;

    void Initialize(ObjectRenderState &actor);
    void UpdateEntrance(ObjectRenderState &actor);
    void UpdateCharacter(ObjectSlot &slot);
    void UpdateTriggeredAnimation(ObjectRenderState &actor);
    void Load(uint32 res_data, uint32 placement_data);
};

struct TiltingPlatform
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 tilt_limit;
    sint16 speed_limit;
    sint16 idle_amplitude;
    uint16 repeat;
    uint8 direction[2];
    uint16 initial_z;
    uint32 acceleration_z;
    uint32 vel_z;
    uint32 offset_z;
    uint32 force[2];
    uint32 angular_vel[2];
    uint32 tilt[2];
    uint32 player_contact;
    uint32 prev_contact;
    Vector3s angles;
    uint16 padding;
    PathCursor cursors[2];

    void Initialize(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 MovePath(ObjectSlot *event_slot, uint32 path, sint16 (&output)[4], uint32 channel);
    void Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char IntroActorLayout[offsetof(IntroActor, counter) == 0x24 && offsetof(IntroActor, anim_step) == 0x4c ? 1 : -1];
typedef char PlatformLayout[sizeof(PlatformSettings) == 8 && offsetof(TiltingPlatform, player_contact) == 0x30 && offsetof(TiltingPlatform, angles) == 0x38 && offsetof(TiltingPlatform, cursors) == 0x40 ? 1 : -1];

struct DestructionState
{
    uint16 selector;
    uint16 reserved_02;
    uint16 spin;
    sint16 elapsed;
    sint16 effect_flags;
    uint16 delay;

    enum
    {
        capacity = 8
    };

    // the cursor can inspect the previous behavior's last two words after eight commands
    SegmentRotation commands[capacity + 1];

    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 event, uint32 guest_stack);
    static uint32 Begin(ObjectSlot &slot, uint32 flags, uint32 selector, uint32 guest_stack);
    void InitializeRotations(ObjectSlot &slot);
    void ShakeSegments();
    uint32 Update(ObjectSlot &slot, uint32 guest_stack);
};

typedef char DestructionLayout[sizeof(SegmentRotation) == 8 && offsetof(DestructionState, commands) == 0xc && sizeof(DestructionState) == 0x54 ? 1 : -1];

struct AlfredState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 script;
    SegmentRotation rots[2];
    sint16 voice_key;
    sint16 turn_step;
    uint16 activated;
    uint16 speaking;
    uint16 timer;
    uint8 reserved_1e[0x4c - 0x1e];
    uint32 mode;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot);
    void FacePlayer(ObjectSlot *event_slot);
    uint32 SpeechFrame(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot);
};

typedef char AlfredLayout[offsetof(AlfredState, rots) == 4 && offsetof(AlfredState, voice_key) == 0x14 && offsetof(AlfredState, timer) == 0x1c && offsetof(AlfredState, mode) == 0x4c ? 1 : -1];

struct LevelTvState
{
    uint8 reserved_00[0x3c];
    uint8 first_tex;
    uint8 last_tex;
    uint8 level;
    uint8 unlocked;
    uint8 reserved_40;
    uint8 unlock_delay;
    uint8 reserved_42[14];
    uint32 mode;
    ObjectSlot *icons[13];
    ObjectSlot *linked_object;
    ObjectSlot *button_object;

    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 guest_stack);
    uint32 SpawnIcon(ObjectSlot &owner, uint32 resource, uint32 index, uint32 token, uint32 guest_stack);
    uint32 BuildDisplay(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack);
    uint32 SpawnButton(ObjectSlot &owner, uint32 guest_stack);
    uint32 ReleaseChildren();
    uint32 Shutdown();
    uint32 Initialize(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack);
    uint32 Update(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack);
    uint32 Activate(ObjectSlot &owner, const LevelTvSettings &settings);
};

typedef char LevelTvLayout[offsetof(LevelTvState, level) == 0x3e && offsetof(LevelTvState, unlock_delay) == 0x41 && offsetof(LevelTvState, mode) == 0x50 ? 1 : -1];

struct EndTvState
{
    uint8 reserved_00[0x30];
    uint32 scr_phase;
    uint32 reveal_frames;
    uint8 reserved_38[0x18];
    uint32 mode;
    ObjectSlot *button_object;
    ObjectSlot *remote_object;
    ObjectSlot *scr_object;

    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 event, uint32 guest_stack);
    static ObjectSlot *SpawnRemote(ObjectSlot &owner, uint32 resource, uint32 guest_stack);
    uint32 SpawnScreen(ObjectSlot &owner, const EndTvSettings &settings, uint32 resource, uint32 frame);
    uint32 ReleaseChildren();
    uint32 Initialize(ObjectSlot &owner, EndTvSettings &settings, uint32 guest_stack);
    uint32 Update(ObjectSlot &owner, EndTvSettings &settings, uint32 guest_stack);
    uint32 Activate(ObjectSlot &owner, GameProgress *game, const EndTvSettings &settings, uint32 guest_stack);
};

typedef char EndTvLayout[offsetof(EndTvState, reveal_frames) == 0x34 && offsetof(EndTvState, mode) == 0x50 ? 1 : -1];

struct MissileState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void Initialize();
    void CalculateTrajectory(ObjectRenderState &actor);
    void Update(ObjectSlot &slot, uint32 guest_stack);

    sint16 heading;
    uint16 reserved_02;
    uint32 vel_z;
    uint32 duration;
    uint32 acceleration;
    uint32 initialized;
    uint32 trail_timer;
    uint32 elapsed;
};

typedef char MissileLayout[offsetof(MissileState, initialized) == 0x10 && sizeof(MissileState) == 0x1c ? 1 : -1];

struct TeeterState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize();
    void Update(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
    void Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);

    uint32 reserved_00[9];
    uint32 velocity;
    uint32 force;
    uint32 player_contact;
    uint32 contact_x;
    uint32 tilt;
    uint32 reserved_38[2];
    uint32 idle;
    uint32 cooldown;
};

struct ProximityState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack);
    uint32 PlayerDistance(const ObjectPose &origin) const;
    void Initialize(ObjectRenderState &actor);
    void Update(const ObjectRenderState &actor, uint32 default_script, uint32 guest_stack);
    void Configure(uint32 commands);

    uint32 enabled;
    uint32 on_entry;
    uint32 prev_distance;
    uint32 ignore_height;
};

typedef char TeeterLayout[offsetof(TeeterState, velocity) == 0x24 && offsetof(TeeterState, tilt) == 0x34 && offsetof(TeeterState, cooldown) == 0x44 ? 1 : -1];
typedef char ProximityLayout[sizeof(ProximityState) == 16 ? 1 : -1];

struct BombTimerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 delay;
    uint16 reserved_02;
    sint16 mode;
    uint16 reserved_06;
    uint32 ticks;
    sint16 wait_for_voice;
    uint8 reserved_0e[0x42];
    uint32 goal_reached;
};

struct SpitPowerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 event, uint32 guest_stack);
    static void Grant(ObjectSlot *event_slot, uint32 kind, uint32 value, uint32 guest_stack);
    static uint32 Update(ObjectSlot *event_slot, uint32 guest_stack);

    uint32 speed;
    uint32 reserved_04;
    uint32 offset_xy;
    uint32 range;
    uint32 cooldown;
    uint32 ticks;
    uint32 variant;
};

struct SpitProjectileState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 velocity[3];
    uint32 reserved_0c[6];
    uint32 lifetime;
    uint32 impact_timer;
};

typedef char BombTimerLayout[offsetof(BombTimerState, goal_reached) == 0x50 && sizeof(BombTimerState) == 0x54 ? 1 : -1];
typedef char SpitPowerLayout[offsetof(SpitPowerState, variant) == 0x18 ? 1 : -1];
typedef char SpitProjectileLayout[offsetof(SpitProjectileState, lifetime) == 0x24 ? 1 : -1];

struct BreakableBlockState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    static void ApplyCommand(ObjectSlot *event_slot, uint32 payload);

    sint16 drop_distance;
    sint16 falling;
    sint16 floor_height;
    sint16 removal_timer;
    uint16 reserved_08;
    sint16 bounces;
    uint16 reserved_0c;
    sint16 velocity;
    sint16 collectibles;
    sint16 breakable;
    uint16 tex_flags;
    sint8 first_tex;
    sint8 last_tex;
    sint8 period;
    uint8 reserved_19;
    uint16 tick;
    uint16 tex_idx;
    uint16 reserved_1e;
    uint32 sequence;
};

typedef char BreakableBlockLayout[offsetof(BreakableBlockState, falling) == 2 && offsetof(BreakableBlockState, collectibles) == 0x10 && offsetof(BreakableBlockState, sequence) == 0x20 ? 1 : -1];

struct GenericObjectState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack);
    uint32 Initialize(ObjectSlot &slot, uint32 guest_stack);
    uint32 Update(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
    uint32 Damage(ObjectSlot &slot, const DamagePacket &packet, const ContactPacket &contact, uint32 guest_stack);
    static uint32 ActivatePath(ObjectSlot &slot, uint32 guest_stack);
    uint32 Collide(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
    void Configure(ObjectSlot &slot, uint32 commands, uint32 guest_stack);
    static void HandleCommand(ObjectSlot *event_slot, uint32 payload, uint32 guest_stack);
    uint32 SeekPath(ObjectSlot &slot, uint32 value);
    static uint32 TranslateWithoutPath(ObjectSlot &slot, const ObjectTranslation &translation);
    static uint32 ResetPlacement(LevelPlacement *placement, uint32 fallback);
    uint32 InitializePlatform(ObjectSlot &slot, uint32 fallback, uint32 guest_stack);
    uint32 UpdatePlatform(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);
    uint32 ContactPlatform(ObjectSlot &slot, GameProgress *game, uint32 guest_stack);

    PathCursor paths[3];
    uint32 reserved_0c;
    uint8 health;
    sint8 destruction_selector;
    uint16 flags;
    uint32 signals;
    sint8 first_tex;
    sint8 last_tex;
    sint8 tex_duration;
    uint8 reserved_1b;
    uint16 tex_tick;
    uint16 tex_idx;
    uint32 tex_sequence;
    uint32 last_attack;
    uint32 reserved_28;
    uint32 anim_signal;
    uint16 anim_idx;
    uint16 reserved_32;
    uint32 anim_sequence;
    PlatformMotion *platform;

    ObjectEventHandler ForwardedHandler() const;
};

typedef char GenericObjectLayout[offsetof(GenericObjectState, health) == 0x10 && offsetof(GenericObjectState, reserved_28) == 0x28 && offsetof(GenericObjectState, anim_sequence) == 0x34 ? 1 : -1];

struct BarrelState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 reserved_00[2];
    uint32 reserved_08;
    uint32 reserved_0c[6];
    uint16 blocked;
    uint16 countdown;
    sint16 velocity;
    sint16 phase;
    uint16 interval;
    uint16 interval_limit;
    sint16 initial_z;
    uint16 moving;
    uint32 reserved_34;
    SoundEffectState sound;
    uint16 sound_active;
    ObjectSlot *falling;

    void Initialize(ObjectRenderState &actor, const BarrelProfile &settings);
    void Update(ObjectSlot *event_slot, GameProgress *game, const BarrelProfile &settings, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, const BarrelProfile &settings, uint32 guest_stack);
    void StopFall(ObjectRenderState &actor);
};

typedef char BarrelLayout[offsetof(BarrelState, blocked) == 0x24 && offsetof(BarrelState, sound) == 0x38 && offsetof(BarrelState, sound_active) == 0x48 ? 1 : -1];

struct CactusState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint16 mobile;
    uint16 timer;
    sint32 wake_sq;
    sint32 release_squared;
    sint32 turn;
    sint32 initial_yaw;
    Vector3s origin;
    uint16 reserved_1a;
    sint32 minimum[2];
    sint32 maximum[2];
    sint32 center[2];
    uint32 reserved_34[6];
    uint32 mode;

    sint32 DistanceSquared(const sint16 (&position)[3]) const;
    void ClampPosition(ObjectPose &pose) const;
};

typedef char CactusLayout[offsetof(CactusState, origin) == 0x14 && offsetof(CactusState, minimum) == 0x1c && offsetof(CactusState, mode) == 0x4c ? 1 : -1];

struct WaterFanState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 inner_sq;
    uint32 outer_sq;
    sint32 radial_span;
    sint16 min_height;
    sint16 max_height;
    sint16 height_span;
    sint16 strength;
    uint16 upright;
    sint16 radius;
    sint16 damping;
    sint16 velocity;
    sint16 acceleration;
    sint16 lifetime;
    uint16 phase;
    uint16 increment;
    uint32 scale;
    uint32 force_scale;

    bool Force(sint16 x, sint16 y, sint16 height, uint32 &force) const;
};

typedef char WaterFanLayout[sizeof(WaterFanState) == 0x2c && offsetof(WaterFanState, upright) == 0x14 && offsetof(WaterFanState, phase) == 0x20 ? 1 : -1];

struct GatgunState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 reserved[9];
    Vector3s camera_pos;
    Vector3s saved_pos;
    PoseAngles saved_camera_angles;
    PoseAngles saved_gun_angles;
    sint16 pitch;
    uint16 reserved_42;
    sint16 yaw;
    uint16 reserved_46;
    sint16 camera_yaw;
    sint16 cooldown;
    uint16 vibrating;
    uint16 reserved_4e;
    uint32 mode;

    void Initialize(ObjectRenderState &actor);
    void UpdateRotation(ObjectSlot *event_slot);
    void ReadControls(const GatgunProfile &controls);
    void Update(ObjectSlot *event_slot, GameProgress *game, const GatgunProfile &controls, uint32 guest_stack);
};

typedef char GatgunLayout[offsetof(GatgunState, camera_pos) == 0x24 && offsetof(GatgunState, pitch) == 0x40 && offsetof(GatgunState, mode) == 0x50 ? 1 : -1];

struct EffectGeneratorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32);
    void StopSound();
    void Initialize(const ObjectRenderState &actor);
    static uint32 OscillateParticle(EffectState &effect, uint32 guest_stack);
    static void Emit(const ObjectRenderState &actor, uint32 particle_res);
    void Update(ObjectRenderState &actor);
    void Trigger(uint32 payload);

    uint32 reserved[9];
    uint32 resource;
    uint32 phase;
    uint32 next_phase;
    uint32 sound_handle;
    uint16 retry_delay;
    uint16 retry_timer;
    uint16 sound;
    sint16 volume;
    sint16 pitch;
    sint16 radius;
    uint16 trigger;
};

typedef char EffectGeneratorLayout[offsetof(EffectGeneratorState, resource) == 0x24 && offsetof(EffectGeneratorState, trigger) == 0x40 ? 1 : -1];

struct LeafGeneratorState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32);
    void Initialize(const ObjectRenderState &actor);
    void Emit() const;
    void Update(ObjectRenderState &actor);
    void RecordContact(ObjectSlot &slot);

    uint32 reserved_00[9];
    uint32 resource;
    uint16 point[4];
    uint16 previous[4];
    uint32 contact;
    uint32 prev_contact;
    uint32 cooldown;
};

typedef char LeafGeneratorLayout[offsetof(LeafGeneratorState, resource) == 0x24 && offsetof(LeafGeneratorState, cooldown) == 0x40 ? 1 : -1];

struct LauncherState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 depression;
    uint32 step;
    uint32 travel;
    uint32 amplitude;
    uint32 progress;
    uint32 height;
    uint32 flags;
    uint32 speed_scale;
    uint16 speed;
    uint16 initial_speed;
    uint32 reserved_24[10];
    uint32 mode;
    uint32 jump_frames;
};

typedef char LauncherLayout[offsetof(LauncherState, speed) == 0x20 && offsetof(LauncherState, mode) == 0x4c && sizeof(LauncherState) == 0x54 ? 1 : -1];

struct IceCubeState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 velocity[3];
    uint32 gravity;
    uint32 reserved_10;
    uint32 selector;
    uint32 turn;
    uint32 reserved_1c;
    uint32 saved_z;
    uint32 saved_scale;
    uint32 categories;
    uint32 pushed;
    uint32 lifetime;
    SoundEffectState sound;
    uint16 sound_request;
    ObjectSlot *attached;
    ObjectEventHandler saved_handler;
};

typedef char IceCubeLayout[offsetof(IceCubeState, sound) == 0x34 && offsetof(IceCubeState, sound_request) == 0x44 ? 1 : -1];

struct MorphState
{
    ObjectSlot *source;
    ObjectSlot *target;
    uint16 layer;
    uint16 weight;
    uint16 delay;
    uint16 fade;
    uint16 hold;
    uint16 step;
    uint16 src_flags;
    uint16 target_flags;
    uint32 src_categories;
    uint32 target_categories;

    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 message);
    static uint32 Spawn(ObjectSlot *source, ObjectSlot *target, uint16 layer, sint16 delay, sint16 fade, sint16 hold, uint16 options, uint32 guest_stack);
    uint32 Update(ObjectSlot &effect);
    uint32 SyncPose(ObjectRenderState &effect, ObjectSlot &from, ObjectSlot &to) const;
    uint32 Finish(ObjectSlot &effect, ObjectSlot &from, ObjectSlot &to);
};

struct HankFloor
{
    sint16 upper_offset;
    sint16 lower_offset;
    sint16 climb_step;
    sint16 acceleration;
    sint16 height;
    sint16 velocity;
    sint16 minimum_height;
    uint16 reserved_0e;
};

typedef char HankFloorSize[sizeof(HankFloor) == 16 ? 1 : -1];

struct HankAnimationRange
{
    sint16 animation;
    sint16 first_phase;
    sint16 last_phase;
};

struct HankAnimationRanges
{
    const HankAnimationRange *entries;
    uint32 available;
    sint16 count;
};

struct HankVibration
{
    sint16 index;
    sint16 frame;
    sint16 mode;
    sint16 percent;
    sint16 scale;
    sint16 radius;
    sint16 inner_radius;
};

typedef char HankAnimationRangeSize[sizeof(HankAnimationRange) == 6 ? 1 : -1];
typedef char HankVibrationSize[sizeof(HankVibration) == 14 ? 1 : -1];

struct HankAnimation
{
    uint32 commands;
    const sint16 *sequences;
    uint32 preceding_words;
    uint32 available_words;
    const HankVibration *vibration;
    uint32 vibration_words;
    sint16 count;
    sint16 index;
    sint16 loop_start;
    sint16 loop_end;
    sint16 repeat_count;
    sint16 remaining;
    sint16 finish_requested;
    sint16 completed;
    uint16 stop_tag;
    sint16 finish_mode;
    sint16 trigger;
    uint16 reserved_22;

    uint16 CurrentAnimation() const;
    const HankVibration &VibrationCue() const;
};

struct HankCore
{
    uint32 channel;
    PathCursor cursor;
    Vector3s origin;
    sint16 idle_anim;
    sint16 movement_anim;
    sint16 return_anim;
    sint16 movement_selector;
    sint16 turn_step;
    sint16 elapsed;
    sint16 interval;
    sint16 idle_elapsed;
    sint16 moving;
    sint16 proj_factor;
    sint16 distance_step;
    sint16 rot_step;
    Vector3s target;
    Vector3s next_target;
    sint16 has_next;
    HankAnimationRanges move_ranges;
    HankAnimationRanges turn_ranges;
    sint16 slot_mode;
    sint16 free_turn;
    sint16 look_ahead;
    sint16 tolerance;
};

struct HankIdle
{
    sint16 base_anim;
    sint16 alternatives[3];
    sint16 interval;
    sint16 probability;
    sint16 thresholds[3];
    sint16 elapsed;
    sint16 timeout;
    sint16 duration;
    sint16 limit;
    sint16 resting;
    sint16 alert_enabled;
    sint16 heading;
    sint16 turn_step;
    sint16 alert_anim;
};

struct HankPursuit
{
    sint32 approach_sq;
    sint32 release_squared;
    sint16 animation;
    sint16 alternate_anim;
    sint16 turn_step;
    sint16 threshold;
    sint16 elapsed;
    sint16 interval;
    sint16 attack_elapsed;
    sint16 alternate_active;
    sint16 reserved_1a;
    HankAnimationRanges ranges;
};

struct HankAttack
{
    sint32 radius_squared;
    sint16 animation;
    sint16 alternative;
    sint16 angle_limit;
    sint16 interval;
};

struct HankLeap
{
    uint32 resource;
    sint32 minimum_sq;
    sint32 maximum_sq;
    sint16 animation;
    sint16 angle_limit;
    sint16 interval;
    sint16 forward_speed;
    sint16 turn_limit;
    sint16 maximum_turn;
    sint16 lifetime;
    sint16 maximum_climb;
    sint16 acceleration;
    sint16 descent_threshold;
    sint16 climb_threshold;
    Vector3s offset;
    sint16 trigger;
    sint16 bone;
    sint16 fired;
    sint16 reserved_2e;
};

struct HankSpecial
{
    uint32 resource;
    sint32 minimum_sq;
    sint32 maximum_sq;
    sint16 animation;
    sint16 angle_limit;
    sint16 interval;
    Vector3s offset;
    sint16 trigger;
    sint16 bone;
    sint16 speed;
    sint16 gravity;
    sint16 fired;
    sint16 minimum_distance;
    sint16 maximum_distance;
    sint16 prediction_scale;
    sint16 spin;
    sint16 spin_axis;
};

struct HankShooter
{
    LevelPlacement *linked_placement;
    sint32 minimum_sq;
    sint32 maximum_sq;
    sint16 animation;
    sint16 angle_limit;
    sint16 interval;
    sint16 duration;
    sint16 elapsed;
    sint16 reserved_16;
};

struct HankMove
{
    sint32 stop_sq;
    sint32 resume_sq;
    sint32 approach_sq;
    sint32 release_squared;
    sint16 walk_anim;
    sint16 stop_anim;
    sint16 turn_anim;
    sint16 wait_anim;
    sint16 selector;
    sint16 distance_step;
    sint16 turn_step;
    sint16 die_on_block;
    sint16 turn_enabled;
    Vector3s origin;
    HankAnimationRanges motion_ranges;
    HankAnimationRanges turn_ranges;
    uint32 bounds;
    sint16 interval;
    sint16 elapsed;
    sint16 return_interval;
    sint16 reserved_3e;
};

struct HankHurt
{
    Vector3s origin;
    sint16 relocate;
    sint16 hurt_anim;
    sint16 knockback_anim;
    sint16 initial_vel;
    sint16 limit;
    sint16 acceleration;
    sint16 velocity;
    sint16 floor;
    sint16 enabled;
    sint16 active;
    sint16 reserved_1a;
};

struct HankDeath
{
    HankHealth *health;
    sint16 dying_anim;
    sint16 alternate_anim;
    sint16 death_anim;
    sint16 tail_anim;
    sint16 contact_enabled;
    sint16 respawn_delay;
    sint16 elapsed;
    sint16 prev_mode;
    HankAnimationRanges damage_ranges;
    HankAnimationRanges vulnerability_ranges;
    uint32 effect_res;
    sint16 selector;
    sint16 random_range;
    sint16 radius;
    sint16 effect_count;
    uint32 name;
    uint32 position;
    uint32 bone;
};

struct HankRun
{
    sint32 minimum_sq;
    sint32 pause_sq;
    sint32 resume_sq;
    HankAnimationRanges movement_ranges;
    HankAnimationRanges turn_ranges;
    uint32 bounds;
    sint16 distance_step;
    sint16 turn_step;
    sint16 run_anim;
    sint16 selector;
    sint16 pause_anim;
    sint16 pause_enabled;
    Vector3s origin;
    sint16 reserved_2e;
};

// placement overrides extend the resource defaults for this initialization
struct HankSettings
{
    HankCore core;
    HankIdle idle;
    HankPursuit pursuit;
    HankAttack attack;
    HankLeap leap;
    HankSpecial special;
    HankShooter shooter;
    HankMove move;
    HankHurt hurt;
    HankDeath death;
    HankAnimation animation;
    HankRun run;
    HankFloor bounds;
};

struct HankBehavior
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    enum Section
    {
        Core,
        Idle,
        Pursuit,
        Attack,
        Leap,
        Special,
        Shooter,
        Move,
        Hurt,
        Death,
        AnimationList,
        Run,
        Bounds,
        SectionCount
    };

    enum
    {
        Active = 1,
        ResourceDefaults = 0x29a,
        PlacementOverride = 0x16062
    };

    uint32 sections[SectionCount];
    sint16 pending_mode;
    sint16 include_height;
    sint32 activation_distance_sq;
    uint32 reserved_3c[4];
    uint32 mode;
    uint32 proj_seed;
    HankSettings settings;

    HankCore *GetCore();
    HankIdle *GetIdle();
    HankPursuit *GetPursuit();
    HankAttack *GetAttack();
    HankLeap *GetLeap();
    HankSpecial *GetSpecial();
    HankShooter *GetShooter();
    HankMove *GetMove();
    HankHurt *GetHurt();
    HankDeath *GetDeath();
    HankAnimation *GetAnimationList();
    HankRun *GetRun();
    HankFloor *GetBounds();

private:
    bool HasSection(Section slot) const;
};

typedef char HankModeOffset[offsetof(HankBehavior, mode) == 0x4c ? 1 : -1];

struct CannonBallState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 effect_res;
    Vector3s angles;
    uint16 reserved_0a;
    sint16 spin;
    sint16 spin_axis;
    ProjectileVector velocity;
    uint16 reserved_16;
    ProjectileVector acceleration;
    uint16 reserved_1e;

    void Initialize(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Update(ObjectSlot *event_slot);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void SetSpin(uint32 value);
    void SetAxis(uint32 value);
    void SetVelocity(const ProjectileVector &vector);
    void SetAcceleration(const ProjectileVector &vector);
    void SetPolarVelocity(ObjectSlot *event_slot, const PolarVelocity &parameters);
    void SetCylindricalVelocity(ObjectSlot *event_slot, const LaunchVelocity &launch);
};

typedef char CannonBallStateLayout[sizeof(ProjectileVector) == 6 && offsetof(CannonBallState, velocity) == 16 && offsetof(CannonBallState, acceleration) == 24 && sizeof(CannonBallState) == 32 ? 1 : -1];

struct LennyBState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 wake_distance_sq;
    sint32 sleep_distance_sq;
    uint32 sequence;
    uint32 projectile;
    uint32 reserved_10;
    sint16 health;
    sint16 initial_yaw;
    sint16 trigger_yaw;
    sint16 activated;
    sint16 turn_step;
    Vector3s muzzle_offset;
    sint16 bone;
    sint16 fire_frame;
    sint16 gravity;
    sint16 minimum;
    sint16 maximum;
    sint16 fired;
    sint16 prediction_scale;
    sint16 speed;
    sint16 spin;
    sint16 spin_axis;
    uint32 reserved_38[5];
    uint32 mode;
    sint16 *saved_health;

    void Configure(uint32 commands);
};

typedef char LennyBLayout[offsetof(LennyBState, muzzle_offset) == 0x1e && offsetof(LennyBState, spin_axis) == 0x36 && offsetof(LennyBState, mode) == 0x4c ? 1 : -1];

struct LitballState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Configure(uint32 commands);
    void Initialize(ObjectRenderState &actor, uint32);
    void Update(ObjectSlot &slot, uint32 guest_stack);
    static void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);

    uint16 lifetime;
    sint16 vertical_vel;
    sint16 gravity;
    sint16 radius;
    uint16 speed;
    uint16 reserved_0a;
    uint32 reserved_0c;
    uint32 grounded;
};

typedef char LitballLayout[offsetof(LitballState, grounded) == 0x10 && sizeof(LitballState) == 0x14 ? 1 : -1];

struct SpinningPlatformState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32);
    void Initialize(const ObjectRenderState &actor);
    void Update(ObjectSlot &slot);
    void Collide(ObjectSlot &slot);
    void Configure(const ObjectRenderState &actor, uint32 commands);

    uint32 direction;
    uint32 prev_touch;
    uint32 col_handled;
    sint16 radius;
    sint16 angle_step;
    sint16 amplitude;
    sint16 vertical_vel;
    uint32 reserved_14[14];
    uint32 mode;
    uint32 touched;
    ObjectSlot *buddy;
    const LevelPlacement *buddy_placement;
};

typedef char SpinningPlatformLayout[offsetof(SpinningPlatformState, mode) == 0x4c && offsetof(SpinningPlatformState, touched) == 0x50 ? 1 : -1];

struct SuctionState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 reserved_00[9];
    Vector3s offset;
    uint16 reserved_2a;
    uint32 elapsed;
    sint32 threshold;
    sint32 remaining;
    uint32 duration;

    uint32 IsNearScreenCenter(const MATRIX &seg) const;
};

typedef char SuctionLayout[offsetof(SuctionState, offset) == 0x24 && offsetof(SuctionState, duration) == 0x38 ? 1 : -1];

struct HitchupState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 target_name;
    sint32 radius_squared;
    uint32 boxes;
    sint16 box_count;
    Vector3s offset;
    sint16 yaw_offset;
    sint16 processed;
};

struct ScrankState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 reserved_link;
    sint16 gain;
    sint16 angular_speed;
    sint16 target_speed;
    sint16 acceleration;
    sint16 touched;
    sint16 was_touched;
    LevelPlacement *linked_placement;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
};

typedef char ScrankStateLayout[offsetof(ScrankState, was_touched) == 0xe ? 1 : -1];

struct ChestState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint16 trigger_frame;
    sint16 launch_angle;
    sint16 launch_speed;
    uint16 spread;
    sint16 gravity;
    sint16 radial_speed;
    sint16 vertical_speed;
    uint16 emitted;
    uint8 reserved_10[0x3c];
    uint32 mode;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot);
    void Update(ObjectSlot *event_slot, uint32 guest_stack);
    void Collide(ObjectSlot *event_slot);
};

typedef char ChestStateLayout[offsetof(ChestState, emitted) == 0xe && offsetof(ChestState, mode) == 0x4c && sizeof(ChestState) == 0x50 ? 1 : -1];

struct PlankState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    SoundEffectState sound;
    sint16 axis;
    sint16 push_limit;
    sint16 return_limit;
    sint16 velocity;
    sint16 acceleration;
    sint16 impulse;
    sint16 endpoint;
    sint16 origin;
    sint16 positive;
};

struct AirpodState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    SoundEffectState sound;
    uint32 scale;
    uint32 points;
    uint32 air_ratio;
    sint16 point_count;
    sint16 factor;
    uint16 velocity;
    uint16 acceleration;
    sint16 lifetime;
    uint16 phase;
    uint16 increment;
    uint16 gain;
    sint16 replenished;

    const sint16 *EmissionPoint(sint32 index) const;
};

typedef char HitchupLayout[offsetof(HitchupState, offset) == 0xe && sizeof(HitchupState) == 0x18 ? 1 : -1];
typedef char PlankLayout[offsetof(PlankState, axis) == 0x10 && offsetof(PlankState, positive) == 0x20 ? 1 : -1];
typedef char AirpodLayout[offsetof(AirpodState, scale) == 0x10 && offsetof(AirpodState, replenished) == 0x2c ? 1 : -1];

struct ShooterState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 secondary_effect;
    uint32 primary_effect;
    uint32 radius_squared;
    uint32 reserved_link;
    uint32 boxes;
    sint16 box_count;
    sint16 range;
    sint16 tracking_speed;
    sint16 tracking_scale;
    sint16 fire_timer;
    sint16 fire_interval;
    sint16 elapsed;
    sint16 duration;
    Vector3s aim;
    Vector3s aim_step;
    Vector3s destination;
    sint16 spread;
    Vector3s parent_offset;
    sint16 include_mask_2;
    sint16 n_damage;
    sint16 include_mask_4;
    sint16 special_damage;
    uint16 reserved_46[3];
    uint32 inactive;
    LevelPlacement *linked_placement;

    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot);
    void Track();
    void Center(ObjectSlot *event_slot);
    uint32 Inside();
    void Effects(const sint16 *position);
    void Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void Activate(ObjectSlot *event_slot, const ShooterActivation &request);
};

typedef char ShooterStateLayout[offsetof(ShooterState, inactive) == 0x4c ? 1 : -1];

struct GangCannonState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    sint32 near_distance_sq;
    sint32 activation_distance_sq;
    sint32 far_distance_sq;
    uint32 reserved_0c[16];
    uint32 mode;
    LevelPlacement *shooter_placement;
};

struct ZiplineState
{
    uint32 sound_handle;
    uint32 attach_script;
    uint32 detach_script;
    sint16 timer;
    uint16 cooldown;

    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void Configure(uint32 commands);
    void Initialize(ObjectSlot *event_slot);
    void Update();
    void Collide(ObjectSlot *event_slot, uint32 guest_stack);
};

typedef char GangCannonLayout[offsetof(GangCannonState, mode) == 0x4c ? 1 : -1];
typedef char ZiplineLayout[offsetof(ZiplineState, timer) == 0xc && sizeof(ZiplineState) == 0x10 ? 1 : -1];

struct SnowWeaponState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint16 type;
    sint16 local_remaining;
    sint16 firing_anim;
    sint16 idle_anim;
    sint16 first_variation;
    sint16 second_variation;
    uint32 anim_enabled;
    uint32 reserved_10[15];
    uint32 mode;
    sint16 *saved_remaining;

    sint16 &Remaining()
    {
        return saved_remaining ? *saved_remaining : local_remaining;
    }
};

struct TransformerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    TransformerBounds bounds;
    uint32 projectile_res;
    uint16 initial_pos[3];
    uint16 reserved_22;
    uint32 reserved_24[10];
    uint32 mode;
};

typedef char SnowWeaponLayout[offsetof(SnowWeaponState, mode) == 0x4c ? 1 : -1];
typedef char TransformerLayout[offsetof(TransformerState, mode) == 0x4c && sizeof(TransformerState) == 0x50 ? 1 : -1];

struct TumbleState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 bounds;
    uint32 use_actor_pos;
    sint32 activation_sq;
    sint32 release_sq;
    uint32 turn_limit;
    PathCursor cursor;
    Vector3s return_point;
    Vector3s center;
    sint16 chase_speed;
    sint16 chase_turn;
    sint16 return_speed;
    sint16 return_turn;
    sint16 effect;
    sint16 option;
    uint32 reserved_30[7];
    uint32 mode;

    void Configure(uint32 properties);
    void Initialize(ObjectSlot *event_slot, uint32 guest_stack);
    void Update(ObjectSlot *event_slot);
    void Collide(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    void SetPathCenter(uint32 channel);
    sint32 DistanceSquared(const ObjectPose &pose, const sint16 (&point)[3]) const;
};

typedef char TumbleCursorOffset[offsetof(TumbleState, cursor) == 0x14 ? 1 : -1];
typedef char TumbleCenterOffset[offsetof(TumbleState, center) == 0x1e ? 1 : -1];
typedef char TumbleEffectOffset[offsetof(TumbleState, effect) == 0x2c ? 1 : -1];
typedef char TumbleModeOffset[offsetof(TumbleState, mode) == 0x4c ? 1 : -1];

struct RedRemoteState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 event, uint32 guest_stack);

    PathCursor paths[3];
    uint32 reserved_0c;
    uint32 collected;
};

struct StarsState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 event);

    uint32 reserved[9];
    LevelPlacement *placement;
    uint16 height;
    uint16 scale;
    sint16 seg;
    sint16 remaining;
    ObjectSlot *owner;
};

typedef char RedRemoteLayout[offsetof(RedRemoteState, collected) == 0x10 ? 1 : -1];

struct PtbugState
{
    uint32 ReleasePtbug();

    PathCursor cursor;
    uint32 ticks;
    uint32 duration;
    uint32 orbit_angle;
    uint32 radius;
    uint32 reward;
    sint16 first_frame;
    sint16 last_frame;
    uint16 origin[3];
    uint16 reserved_22;
    uint32 mode;
    uint32 parameter;
    uint32 reserved_2c[4];
    uint16 heading;

    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 payload);
    uint32 SelectPtbugReward(ObjectSlot &slot, uint32 value);
    uint32 PtbugParameter() const;
    uint32 PtbugReward() const;
    uint32 InitializePtbug(ObjectSlot &slot);
    uint32 UpdatePtbug(ObjectSlot &slot);
    uint32 AttachPtbug(ObjectSlot &slot);
};

typedef char PtbugLayout[offsetof(PtbugState, ticks) == 4 && offsetof(PtbugState, first_frame) == 0x18 && offsetof(PtbugState, mode) == 0x24 && offsetof(PtbugState, heading) == 0x3c ? 1 : -1];

struct PickupEffect
{
    static uint32 HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 guest_stack);

    uint32 phase;
    uint32 timer;
    uint32 angle;
    uint32 distance;
    uint32 ends_sequence;
};

struct SwingState
{
    uint32 reserved[11];
    uint32 angle;
    uint32 amplitude;
    uint32 target_y;
    uint32 vertical_step;
    uint32 angle_step;
    uint32 reserved_40[3];
    uint32 movement;
    uint32 aligned;
};

typedef char PickupLayout[sizeof(PickupEffect) == 0x14 ? 1 : -1];
typedef char SwingLayout[offsetof(SwingState, angle) == 0x2c && offsetof(SwingState, movement) == 0x4c && sizeof(SwingState) == 0x54 ? 1 : -1];

struct ClackerState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(ObjectRenderState &actor);
    void RecordPlayerContact(ObjectSlot &slot);
    void Update(ObjectSlot &slot, uint32 guest_stack) const;

    uint32 reserved_00[9];
    uint32 player_contact;
};

struct RahstafState
{
    static uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack);
    void Initialize(const ObjectRenderState &actor);
    void UpdateAnimation(ObjectRenderState &actor) const;
    void CollectOnContact(ObjectSlot &slot, uint32 guest_stack);

    uint32 spawned_with_parent;
    uint32 reserved_04[18];
    uint32 collected;
};

typedef char ClackerContactOffset[offsetof(ClackerState, player_contact) == 0x24 ? 1 : -1];
typedef char RahstafCollectedOffset[offsetof(RahstafState, collected) == 0x4c ? 1 : -1];

union ObjectBehavior
{
    ClackerState clacker;
    RahstafState rahstaf;
    StarsState stars;
    RedRemoteState r_remote;
    PtbugState ptbug;
    PickupEffect pickup;
    SwingState swing;
    TumbleState tumble;
    SnowWeaponState snow_weapon;
    TransformerState transformer;
    ShooterState shooter;
    GangCannonState gang_cannon;
    ZiplineState zipline;
    HitchupState hitchup;
    PlankState plank;
    ChestState chest;
    ScrankState crank;
    AirpodState airpod;
    SpinningPlatformState spinning_platform;
    SuctionState suction;
    CannonBallState cannon_ball;
    LennyBState lenny_b;
    LitballState litball;
    HankBehavior hank;
    EndTvState end_tv;
    uint32 tv_scr_tick;
    LevelTvState level_tv;
    AlfredState alfred;
    DestructionState destruction;
    IntroActor intro;
    TiltingPlatform platform;
    LogoState logo;
    VaultState vault;
    CoverState cover;
    LookyState looky;
    PowerTvState power_tv;
    CoinState coin;
    FishState fish;
    FanState fan;
    ObjectGeneratorState generator;
    FragmentState fragment;
    ChickenState chicken;
    ChunkState chunk;
    AttachmentState attachment;
    BirdState bird;
    TimedGeneratorState timed_generator;
    FallGeneratorState fall_generator;
    FallingObjectState falling;
    ObjectShadowScale shadow_scale;
    TrackerState tracker;
    AnimatedGunState animated_gun;
    FireEmitterState fire_emitter;
    DoorState door;
    CountdownState countdown;
    DualShotCowboyState dual_shot;
    CowboyState cowboy;
    CrumblingPlatformState crumbling_platform;
    SantaState santa;
    UtakerState utaker;
    PongballState pongball;
    BomberState bomber;
    WakballState wakball;
    BouncerState bouncer;
    BoingerState boinger;
    PirateState pirate;
    MonsterState monster;
    CostumeChange costume_change;
    uint32 prop_owner_anim;
    PlayerMotion player;
    MaskedBehavior masked;
    MorphState morph;
    IceCubeState ice_cube;
    LauncherState launcher;
    MissileState missile;
    TeeterState teeter;
    ProximityState proximity;
    BombTimerState bomb_timer;
    SpitPowerState spit_power;
    SpitProjectileState spit_projectile;
    BreakableBlockState block;
    GenericObjectState generic;
    BarrelState barrel;
    CactusState cactus;
    WaterFanState water_fan;
    GatgunState gatgun;
    EffectGeneratorState effect_generator;
    LeafGeneratorState leaf_generator;
    CannonShell shell;
    StationaryCannon cannon;
    BurroState burro;
    CamelState camel;
    GatorState gator;
    KangaState kanga;
    SnowboardState snowboard;
    TankState tank;
};

typedef char CannonSoundOffset[offsetof(StationaryCannon, turn_sound) == 0x2c ? 1 : -1];
typedef char CannonModeOffset[offsetof(StationaryCannon, mode) == 0x50 ? 1 : -1];
typedef char ShellGraceOffset[offsetof(CannonShell, owner_grace) == 0x38 ? 1 : -1];

typedef uint32 (*ObjectDrawHandler)(const MATRIX &scene, ObjectSlot &owner, uint32 packets, uint32 order_table, uint32 guest_stack);

struct ObjectContact
{
    ContactPacket *current;
    ContactPacket last;

    void Clear();
    void Publish(ContactPacket &packet);
    ContactPacket &Current();
    void Finish(ContactPacket &packet);
};

class ContactDelivery
{
    ContactPacket &packet;
    ContactDelivery(const ContactDelivery &);
    ContactDelivery &operator=(const ContactDelivery &);

public:
    ContactDelivery(ObjectSlot &recipient, ContactPacket &outgoing);
    ~ContactDelivery();
};

struct ObjectState
{
    ObjectRenderState render;
    ObjectBehavior behavior;
};

struct ObjectSlot
{
    uint32 ScriptSpawnPattern(uint32 command, uint32 guest_stack);
    uint32 ScriptEnableOffscreenDraw();
    uint32 ScriptDisableOffscreenDraw();
    uint32 ScriptSendPlayerThreshold(uint32 command, uint32 guest_stack);
    uint32 ScriptSendPlayerSpeedCap(uint32 command, uint32 guest_stack);
    uint32 ScriptSendPendingDisplacement(uint32 command, uint32 guest_stack);
    uint32 SpawnFragmentBurst(uint32 command);
    uint32 ScriptSetInstanceOverlay(uint32 command);
    uint32 ScriptSetAnimationKey(uint32 command);
    uint32 FindEventScript(uint32 mask);
    uint32 RunEventScript(uint32 mask, uint32 guest_stack);

    static uint32 HandleShittrnEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

    uint32 MarkObjectForRemoval();
    uint32 Destroy(uint32 guest_stack);
    uint32 CheckGroupRemoval();
    uint32 CreateObjectShadow(uint32 guest_stack);
    uint32 Initialize(uint32 data);
    uint32 RequestRemoval();
    uint32 DrawObjectShadow(const MATRIX &projection, uint32 packets, uint32 order_table, uint32 guest_stack);
    uint32 AllocateAnimation();
    void SelectAnimation(uint32 model, const AnimationClip &clip);
    void RewindAnimation(uint32 model, const AnimationClip &clip);
    void BuildAnimatedSegments(uint32 desc, SegmentMatrixSlot dst, uint32 model);
    uint32 ProbeGroundNormal(uint32 upper, uint32 lower, uint32 guest_stack);
    uint32 SetCategoryFlags(uint32 mask);
    uint32 ClearCategoryFlags(uint32 mask);
    uint32 RunDestructionScriptOnce(uint32 guest_stack);
    uint32 PrepareDestruction(uint32 guest_stack);
    uint32 FinishDestruction(uint32 guest_stack);

    void AirpodConfigure(uint32 commands);
    void AirpodInitialize();
    void AirpodUpdate();
    void AirpodCollide();

    void GatgunShoot(GameProgress *game, const GatgunProfile &controls, uint32 guest_stack);
    void BurroDismount();
    ObjectSlot *BarrelFindLinked(const BarrelProfile &settings) const;
    void FireTankShell(const TankProfile &settings, uint32 guest_stack);
    void AnimatedBombInitialize();
    void AnimatedBombBurst(uint32 guest_stack);
    void AnimatedBombUpdate(uint32 guest_stack);
    void AnimatedBombCollide(GameProgress *game, uint32 guest_stack);
    void AnimatedBombDamage(uint32 guest_stack);
    void AnimatedBombParticleUpdate();
    void AnimatedBombParticleCollide(GameProgress *game, uint32 guest_stack);
    void AnimatedBombFragmentUpdate();
    void AnimatedBombFragmentCollide(GameProgress *game, uint32 guest_stack);

    void BoingerInitialize();
    void BoingerUpdate(GameProgress *game, uint32 guest_stack);
    void BoingerCollide();
    void BoingerConfigure(const uint8 *enabled_val);

    void BombTimerInitialize(const BombTimerSettings &settings);
    void BombTimerUpdate(const BombTimerSettings &settings, uint32 guest_stack);
    void BombTimerConfigure(uint32 properties);

    void BomberConfigure(uint32 commands);
    void BomberInitialize();
    void BomberUpdate(uint32 guest_stack);
    void BomberCollide();

    void BouncerInitialize();
    void BouncerUpdate();
    void BouncerDamage(const DamagePacket &packet, const ContactPacket &col, uint32 guest_stack);
    uint32 BouncerCollide(GameProgress *game, uint32 guest_stack);

    void BreakableBlockPersist();
    void BreakableBlockInitialize();
    void BreakableBlockUpdate(GameProgress *game, uint32 guest_stack);
    uint32 BreakableBlockDropAbove(uint32 guest_stack);
    void BreakableBlockShatter();
    void BreakableBlockParticles();
    void BreakableBlockDamage(const DamagePacket *packet, uint32 guest_stack);
    void BreakableBlockCollide(GameProgress *game, uint32 guest_stack);
    void BreakableBlockConfigure(uint32 commands);

    void CactusInitialize();
    uint32 CactusMoveToward(const sint16 (&target)[3], uint32 speed);
    void CactusUpdate();
    void CactusCollide(GameProgress *game, uint32 guest_stack);

    void CannonBallStop();

    void CountdownInitialize(uint32 guest_stack);
    void CountdownUpdate(uint32 guest_stack);
    void CountdownConfigure(uint32 properties, uint32 guest_stack);

    void CoverInitialize();
    void CoverUpdate(uint32 guest_stack);

    void CowboyInitialize(uint32 guest_stack);
    void CowboyShoot(GameProgress *game, const sint16 (&offset)[3], uint32 bone, uint32 guest_stack);
    void CowboyUpdate(GameProgress *game, uint32 guest_stack);
    void CowboyCollide(GameProgress *game, uint32 guest_stack);

    void CowboyBInitialize();
    void CowboyBUpdate(uint32 guest_stack);
    void CowboyBCollide(GameProgress *game, uint32 guest_stack);

    void CrumblingPlatformInitialize(uint32 guest_stack);
    uint32 CrumblingPlatformMovePath();
    void CrumblingPlatformUpdate(GameProgress *game, uint32 guest_stack);
    void CrumblingPlatformCollide(GameProgress *game, uint32 guest_stack);

    void DoorInitialize(uint32);
    void DoorOpenNegative(const sint16 (&pivot)[3]);
    void DoorClosePositive(const sint16 (&pivot)[3]);
    void DoorOpenPositive(const sint16 (&pivot)[3]);
    void DoorCloseNegative(const sint16 (&pivot)[3]);
    void DoorUpdate();

    void EbfireInitialize(uint32);
    void EbfireUpdate(uint32 guest_stack);
    uint32 EbfireDistance();
    void EbfireRotate();
    void EbfireSpawn(uint32 guest_stack);
    void EbfireVector(SVECTOR &vector);

    uint32 FanEngage();
    uint32 FanDisengage();
    void FanRelease();
    void FanInitialize();
    void FanUpdate(GameProgress *game, uint32 guest_stack);

    void GangCannonConfigure(uint32 properties);
    void GangCannonInitialize();
    void GangCannonEnable(GameProgress *game, uint32 guest_stack);
    void GangCannonDisable(GameProgress *game, uint32 guest_stack);
    void GangCannonUpdate(GameProgress *game, uint32 guest_stack);
    void GangCannonCollide(GameProgress *game, uint32 guest_stack);

    void GatgunCollide();

    void GexSpitInitialize();
    void GexSpitTrail();
    void GexSpitUpdate(uint32 guest_stack);
    void GexSpitDefaultCollide(GameProgress *game, uint32 guest_stack);
    void GexSpitIceCollide(GameProgress *game, uint32 guest_stack);
    void GexSpitFireCollide(GameProgress *game, uint32 guest_stack);

    void HitchupConfigure(uint32 commands);
    void HitchupInitialize();
    void HitchupUpdate(uint32);

    void LauncherConfigure(uint32 commands);
    void LauncherInitialize();
    void LauncherUpdate(GameProgress *game, uint32 guest_stack);
    void LauncherCollide();
    void LauncherPrepare();
    uint32 LauncherHasBusyPeer();
    void LauncherStartJump();
    void LauncherStartLift();

    void LennyBInitialize(uint32);
    void LennyBUpdate(GameProgress *game, uint32 guest_stack);
    void LennyBCollide(GameProgress *game, uint32 guest_stack);
    uint32 LennyBActivate();

    void MorphFaceConfigure(uint32 properties);
    void MorphFaceInitialize();
    void MorphFaceUpdate();
    void MorphFaceCollide(GameProgress *game, uint32 guest_stack);

    void PirateConfigure(uint32 commands);
    void PirateInitialize();
    uint32 PirateNearbyBall(GameProgress *game);
    void PirateUpdate(GameProgress *game);
    void PirateCollide(GameProgress *game, uint32 guest_stack);
    void PirateReact();

    void PlankConfigure(uint32 commands);
    void PlankInitialize();
    void PlankUpdate();
    void PlankPush();

    void SantaConfigure(uint32 commands);
    void SantaInitialize(uint32);
    void SantaUpdate(uint32 guest_stack);
    void SantaCollide();

    void ShittrnUpdate();

    void SnowWeaponSelect(uint32 mode, uint32 at_end);
    void SnowWeaponInitialize();
    void SnowWeaponUpdate(uint32 guest_stack);
    void SnowWeaponEmitSnow(uint32 guest_stack);
    void SnowWeaponEmitFire(uint32 guest_stack);
    void SnowWeaponTrigger();

    void SuckyInitialize();
    void SuckyUpdate();

    void TrackerCollide(GameProgress *game, uint32 guest_stack);

    void UtakerConfigure(uint32 commands);
    void UtakerInitialize(uint32);
    void UtakerUpdate(uint32 guest_stack);
    void UtakerCollide(GameProgress *game, uint32 guest_stack);

    void WaterFanConfigure(uint32 commands);
    void WaterFanInitialize();
    uint32 WaterFanForceAt(const EffectOrigin &position, ObjectTranslation &output);
    void WaterFanUpdate(GameProgress *game, uint32 guest_stack);
    void WaterFanAffect(EffectState &effect_state);

    void IceCubeInitialize();
    void IceCubeRestore();
    uint32 IceCubeDetach();
    void IceCubeUpdate(GameProgress *game, uint32 guest_stack);
    void IceCubeBreak(GameProgress *game, uint32 pieces, uint32 guest_stack);
    void IceCubeCollide(GameProgress *game, uint32 guest_stack);

    uint32 ScaleDestructibleObject(uint32 strength, uint32 radius);
    uint32 RotateObjectZ(uint32 angle);
    uint32 SpawnChunksByRadius(uint32 guest_stack);
    uint32 BeginDestructionEffects(uint32 selector, uint32 guest_stack);
    uint32 StartDestruction(uint32 selector, uint32 random_range, uint32 guest_stack);
    uint32 ScatterAndRemove(uint32 guest_stack);
    uint32 SpawnCounterEffect(uint32 guest_stack);

    void BirdInitialize();
    void BirdSetMode(uint32 mode, uint32 force);
    void BirdAnimate();
    void BirdWander();
    void BirdIdle();
    void BirdRetreat();
    void BirdPursue();
    void BirdAttack();
    void BirdHurt(uint32 guest_stack);
    void BirdUpdate(uint32 guest_stack);
    uint32 BirdMoveTo(uint32 speed, uint32 turn, const sint16 *target, uint32 flags);
    uint32 BirdTurnTo(const sint16 *point);
    uint32 BirdHomeRange();
    uint32 BirdAttackRange();
    uint32 BirdNear(const sint16 *point, uint32 radius);
    uint32 BirdContainsXY(const sint16 *point);
    void BirdClampBounds();
    void BirdCollide(GameProgress *game, uint32 guest_stack);
    void BirdFragments();
    void BirdDamage(uint32 guest_stack);
    void BirdPersistentEffect();

    void GuyInitialize();
    void GuySetMode(uint32 mode, uint32 force);
    void GuyDestroy(uint32 guest_stack);
    void GuyAnimate(uint32 guest_stack);
    void GuyIdle();
    void GuyApproach();
    void GuySpawnProjectile(uint32 guest_stack);
    void GuyRanged(uint32 guest_stack);
    void GuyMelee();
    void GuyPlayerContact(GameProgress *game, uint32 guest_stack);
    void GuyHurt();
    void GuyChase();
    void GuyEndTornado();
    void GuyTornadoContact(GameProgress *game, uint32 guest_stack);
    void GuyWanderTornado();
    void GuyActiveTornado(uint32 guest_stack);
    void GuyHurtTornado(uint32 guest_stack);
    void GuyShrink(uint32 guest_stack);
    void GuyUpdate(uint32 guest_stack);
    uint32 GuyContains(const sint16 (&point)[3]);
    void GuyClampBounds();
    uint32 GuyNear(const sint16 (&point)[3], uint32 radius);
    void GuyTurn(uint32 target, uint32 step);
    uint32 GuyAngleTo(const sint16 (&point)[3]);
    uint32 GuyDistance(const sint16 (&point)[3]);
    void GuyDamage(uint32 guest_stack);
    void GuyCollide(GameProgress *game, uint32 guest_stack);

    void AllwhackSetState(uint32 mode, uint32 at_end);
    void AllwhackInitialize();
    void AllwhackUpdate(uint32 guest_stack);
    void AllwhackHit(bool has_damage, uint32 guest_stack);
    void AllwhackBurst8(uint32 guest_stack);
    void AllwhackBurst0(uint32 guest_stack);
    void AllwhackBurst4(uint32 guest_stack);
    void AllwhackBurst2(uint32 guest_stack);
    void AllwhackBurst5(uint32 guest_stack);
    void AllwhackBurst3(uint32 guest_stack);
    uint32 AllwhackDistanceXY(const sint16 (&position)[3]);
    void AllwhackChildren(uint32 guest_stack);
    void AllwhackSpawnChild(uint32 resource, ObjectSlot *&output, uint32 lateral, uint32 forward, uint32 height, uint32 yaw_offset, uint32 guest_stack);
    void AllwhackCollide(uint32 guest_stack);

    void TransformerInitialize();
    void TransformerUpdate(uint32 guest_stack);
    uint32 TransformerAnimate(uint32 turn_hint, uint32 guest_stack);
    void TransformerReturnHome();
    void TransformerMove(uint32 guest_stack);
    uint32 TransformerUsesOuterBounds();
    void TransformerTurnToward(uint32 target, uint32 step);
    uint32 TransformerHeadingTo(const sint16 (&point)[3]);
    void TransformerClamp();
    void TransformerCollide(GameProgress *game, uint32 guest_stack);
    void TransformerHit(uint32 guest_stack);
    uint32 TransformerContains(const sint16 (&point)[3], uint32 outer);
    uint32 TransformerNearXY(const uint16 (&point)[3], uint32 radius);
    uint32 TransformerSetAnimation(uint32 anim_id, uint32 frame);
    void TransformerShoot(uint32 side, uint32 guest_stack);

    void AnimatedGunSetAnimation(uint32 anim_id);
    void AnimatedGunInitialize();
    void AnimatedGunUpdateIdle(uint32 guest_stack);
    void AnimatedGunUpdateActive(uint32 guest_stack);
    void AnimatedGunUpdate(uint32 guest_stack);
    uint32 AnimatedGunPlayerBelow();
    uint32 AnimatedGunContainsXY(const sint16 (&point)[3]);
    void AnimatedGunShootSpread(uint32 offset, uint32 guest_stack);
    void AnimatedGunShootBomb(uint32 offset, uint32 guest_stack);
    void AnimatedGunUpdateReversible(uint32 guest_stack);
    void AnimatedGunAnimateInside(uint32 guest_stack);
    void AnimatedGunAnimateOutside();
    void AnimatedGunCollide(uint32 guest_stack);
    void AnimatedGunShootAlternating(uint32 guest_stack);

    void ExplodeMissile(uint32 guest_stack);
    void HandleMissileCollision(uint32 guest_stack);

    ObjectState state;
    ObjectLinks links;
    ObjectAnimation animation;
    ObjectDrawHandler draw;
    ObjectContact contact;

    uint32 ReplaceEventHandler(ObjectEventHandler callback, uint32 guest_stack);
    uint32 ProbeObjectFloor(uint32 radius, uint16 *output, uint32 guest_stack);
    uint32 SetLevelCheckpoint(uint32 script);
    uint32 DispatchInitialization(uint32 guest_stack);
    uint32 UpdatePlatformContact(GameProgress *game, uint32 guest_stack);

    uint32 DispatchContactDamage(GameProgress *game, uint32 guest_stack);
    uint32 NotifyPlayerPlatformContact(GameProgress *game, uint32 guest_stack);
    uint32 UpdatePath(PathCursor *cursors, uint32 guest_stack);
    uint32 ProjectObjectShadow(uint32 guest_stack);
    void ChangePlayerFaceColors(uint32 previous, uint32 selection, uint32 *return_val);
    uint32 SelectEyeTexture(uint32 selection);
    uint32 ApplyEyeMaterials(uint32 use_first);
    static uint32 ObjectCollisionMask(ObjectSlot *object);
    static uint32 HandleTimedTextureEvent(ObjectSlot *event_slot, uint32 message);
    uint32 InitializeTimedTexture();
    uint32 TickTimedTexture();
    static uint32 HandleParentContactEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 guest_stack);
    uint32 NotifyParentOfPlayerContact(GameProgress *game, uint32 guest_stack);
    uint32 InitializeObjectGenerator();
    uint32 UpdateObjectGenerator(GameProgress *game, uint32 guest_stack);
    uint32 UpdateCharacterTextures();
    uint32 AttachmentCount() const;
    ObjectSlot *FindAttachedObject(sint32 index) const;
    uint32 FindAttachmentIndex() const;
    uint32 HandlePlayerAttackContact(ContactPacket &event_packet, uint32 guest_stack);
    void SetDrawHandler(ObjectDrawHandler handler);
    ObjectAnimation &AnimationBinding();
    uint32 SpawnPlayerDust(uint32 distance);
    uint32 SpawnPlayerSmoke();
    uint32 UpdateWaterContact(uint32 parameters);

    static uint32 HandleCoinEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);
    void InitializeLevelCoin();
    uint32 CollectLevelCoin(uint32 guest_stack);
    void CheckLevelCoinContact(uint32 guest_stack);
    void UpdateLevelCoin(uint32 guest_stack);

    uint32 StartPlayerDeathScene(uint32 guest_stack);
    uint32 ResolvePlayerDeath(uint32 guest_stack);
    uint32 SetPowerTvTextureRange();
    uint32 InitializePowerTv();
    uint32 UpdatePowerTv(GameProgress *game, uint32 guest_stack);
    uint32 HitPowerTv(const DamagePacket *packet, uint32 guest_stack);
    uint32 ContactPowerTv();
    uint32 ConsumePtbug(GameProgress *game, uint32 guest_stack);
    uint32 DisplacePlayerAndMount(const PlayerDisplacement &delta, uint32 guest_stack);
    uint32 ResolvePlayerCameraPosition(uint32 payload, uint32 guest_stack);
    uint32 SelectTrailAnimation(uint32 value, uint32 anim_idx);
    uint32 StopTrailAnimation();
    uint32 BeginLinkedRide(ObjectSlot *ride);
    uint32 UpdateLinkedRide(ObjectSlot &linked);
    uint32 BeginSwing(ObjectSlot &linked);

    uint32 UpdateSwing(ObjectSlot &linked);
    uint32 BeginZiplineRide(ObjectSlot &linked);
    uint32 UpdateZiplineRide(ObjectSlot &linked);
    uint32 BeginPlayerRide();
    uint32 ApplyPlayerVerticalMotion();
    uint32 ApplyPlayerHorizontalDrag();
    uint32 UpdateRedRemote(uint32 guest_stack);
    uint32 CollectRedRemote(GameProgress *game, uint32 guest_stack);
    uint32 InitializePickupEffect(uint32 guest_stack);
    uint32 UpdatePickupEffect(uint32 guest_stack);
    uint32 MarkPickupSequence();
    uint32 RemoveSpitPower();
    uint32 InitializeSpitPower();
    uint32 SpawnIceCube(uint32 selector, uint32 guest_stack);
    uint32 SpawnFireCover(uint32 guest_stack);
    uint32 ApplyPlacementPathRotation(uint32 no_placement_result);
    uint32 ResetPath(PathCursor *cursors);
    uint32 StepPathPosition(const PathTracks &tracks, PathCursor *cursors, uint32 direction, ObjectPathSource source);
    uint32 StepPathRotation(const PathTracks &tracks, PathCursor *cursors, uint32 direction, ObjectPathSource source);
    uint32 StepPathScale(const PathTracks &tracks, PathCursor *cursors, uint32 direction);
    uint32 StepPath(PathCursor *cursors, uint32 direction, uint32 guest_stack);
    uint32 MoveAlongPath(PathTracks *tracks, uint32 distance, uint32 incoming_fraction, uint32 guest_stack);
    uint32 ApplyRelativePathPosition(const sint16 *vector);
    uint32 SeekPath(uint32 selector, PathCursor *cursors);
    uint32 FindPositionTrack();
    uint32 FindRotationTrack();
    void UnlinkCategory();
    uint32 FindPaths(ObjectPathSource *source);
    uint32 FindPlacementPathState(ObjectPathSource source);

    void InitializeMonster(uint32 guest_stack);
    void UpdateMonster(uint32 guest_stack);
    void DebugInitializeMonster(uint32 guest_stack);
    void DebugUpdateMonster(uint32 guest_stack);
    uint32 DebugValidateMonster();
    uint32 ValidateMonster();
    void RunMonsterSequence(MonsterModel *model, uint32 guest_stack);
    void RunMonsterProperty(const char *name, uint32 guest_stack);

    uint32 CheckMonsterRange();
    uint32 UpdateMonsterDormancy();
    void ChangeMonsterCategory(uint32 index);
    uint32 MonsterCategory() const;
    void ResumeMonster();
    void SuspendMonster();
    void EnterPrimaryMonsterList();
    void EnterReducedMonsterList();
    void BuildMonsterDamage(DamagePacket &packet, const sint16 *target_pos, const MonsterDamageEvent &event);
    void AttackFromMonsterContact(const MonsterContactSide &own_class, const MonsterContactSide &other_class, const ContactPacket &col, uint32 guest_stack);
    void SeparateMonster(const ContactPacket &col);
    void HandleMonsterContact(uint32 guest_stack);
    uint32 ReceiveMonsterDamage(const DamagePacket *packet, const ContactPacket *impact);
    uint32 RequestMonsterRemoval(uint32 guest_stack);
    void CaptureMonsterFloor(uint32 guest_stack);
    void ResolveMonsterFloor(MonsterModel *model, uint32 guest_stack);
    bool ConstrainMonster(SweepSphere &sphere);
    void ResolveMonsterHorizontal(uint32 radius, uint32 height, uint32 mode, uint32 guest_stack);
    void PrepareMonsterPhysics(MonsterModel *model, uint32 guest_stack);
    void FinishMonsterPhysics(MonsterModel *model, uint32 guest_stack);
    MonsterModel *ApplyMonsterTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 guest_stack);
    void TriggerMonsterProperty(uint32 trigger, uint32 guest_stack);
    void TriggerMonsterFrame(uint32 previous, uint32 current, uint32 trigger, const MonsterAnimation &clip, uint32 guest_stack);
    void TriggerMonsterFrames(uint32 previous, uint32 current, const MonsterAnimation *clip, uint32 guest_stack);
    void DebugRunMonsterSequence(MonsterModel *model, uint32 guest_stack);
    void DebugRunMonsterProperty(const char *name, uint32 guest_stack);
    uint32 DebugCheckMonsterRange();
    uint32 DebugUpdateMonsterDormancy();
    uint32 DebugChangeMonsterCategory(uint32 index);
    uint32 DebugMonsterCategory() const;
    uint32 DebugResumeMonster();
    uint32 DebugSuspendMonster();
    uint32 DebugEnterPrimaryMonsterList();
    uint32 DebugEnterReducedMonsterList();
    void BuildDebugMonsterDamage(DamagePacket &packet, const sint16 *target_pos, const MonsterDamageEvent &event);
    void AttackFromDebugMonsterContact(const MonsterContactSide &own_class, const MonsterContactSide &other_class, const ContactPacket &col, uint32 guest_stack);
    void SeparateDebugMonster(const ContactPacket &col);
    void HandleDebugMonsterContact(uint32 guest_stack);
    uint32 ReceiveDebugMonsterDamage(const DamagePacket *packet, const ContactPacket *impact);
    uint32 RequestDebugMonsterRemoval(uint32 guest_stack);
    void DebugCaptureMonsterFloor(uint32 guest_stack);
    void DebugResolveMonsterFloor(MonsterModel *model, uint32 guest_stack);
    bool ConstrainDebugMonster(SweepSphere &sphere);
    void ResolveDebugMonsterHorizontal(uint32 radius, uint32 height, uint32 mode, uint32 guest_stack);
    void DebugUpdateMonsterFloor(MonsterModel *settings, uint32 guest_stack);
    void DebugFinishMonsterPhysics(MonsterModel *model, uint32 guest_stack);
    void DebugTriggerMonsterProperty(uint32 trigger, uint32 guest_stack);
    void DebugTriggerMonsterFrame(uint32 previous, uint32 current, uint32 trigger, const MonsterAnimation &clip, uint32 guest_stack);
    void DebugTriggerMonsterFrames(uint32 previous, uint32 current, const MonsterAnimation *clip, uint32 guest_stack);
    MonsterModel *DebugApplyMonsterDecision(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 guest_stack);

    uint32 PathDuration();
    uint32 SpawnStars(uint32 height, uint32 scale, uint32 seg, uint32 vertical_scale, uint32 duration, uint32 guest_stack);
    uint32 UpdateStars();
    static ObjectSlot &Checked(ObjectSlot *slot);
};

struct ObjectPool
{
    uint32 Initialize(uint32 state, uint32 records, uint32 allocation_depth);

    static const uint32 capacity = 88;
    static const uint32 category_count = 128;
    static const uint32 object_stride = 0x158;
    static const uint32 state_bytes = 12 + category_count * 8;
    static const uint32 free_head_offset = 4 + capacity * object_stride;
    static const uint32 storage_bytes = free_head_offset + 4;

    uint32 state_address;
    uint32 storage_address;
    uint32 depth;
    uint32 active_count;
    ObjectSlot *first_active;
    uint32 available;
    ObjectSlot *first_free;
    ObjectSlot *categories[category_count];
    ObjectSlot slots[capacity];
    // completion scripts reuse this slot without linking it into any list
    ObjectSlot timed_slot;

    void ResetTimedObject(uint32 address);

    void Clear();
    void InvalidateSpan(uint32 address, uint32 bytes);
    uint32 SightStagger(const ObjectSlot &slot) const;
    ObjectSlot *Acquire();
    static ObjectPool &ForLevel();
    uint32 InsertInCategory(ObjectSlot &slot);
    uint32 InsertPlayer();
    uint32 Release(ObjectSlot &slot);
    void RemoveMarkedObjects(uint32 mark_placement, uint32 guest_stack) const;
    void RemoveMarkedLevelObjects(uint32 guest_stack);
    void CullDistantObjects(uint32 guest_stack);
    void UpdateActiveObjects(uint32 guest_stack) const;
    static ObjectSlot *SpawnResourceObject(ObjectSlot *parent, uint32 resource, uint32 guest_stack);
    uint32 DestroyNonPlayerObjects(uint32 guest_stack);
    uint32 CaptureObjectPoses() const;
    uint32 LinkCategory(ObjectSlot &slot, uint32 category);
};

extern ObjectPool object_pool;

struct ActiveObjects
{
    ObjectSlot *current;

    explicit ActiveObjects(const ObjectPool &pool);
    void Advance();
};

struct CategoryObjects
{
    ObjectSlot *current;

    CategoryObjects(const ObjectPool &pool, uint32 category);
    void Advance();
};

#endif
