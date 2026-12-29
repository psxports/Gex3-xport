#ifndef GAME_PROGRESS_H
#define GAME_PROGRESS_H

class GameProgress;

struct ScriptFields;

#include "game_vectors.h"
#include "xport.h"
#include "script_records.h"
#include "mempack.h"
#include "object_pool.h"
#include "psx.h"
#include "controller_input.h"
#include "sound_effect.h"
#include "path_cursor.h"
#include "results_scene.h"
#include "hud.h"
#include "frame_buffers.h"
#include "particle_trails.h"

struct CollisionQuery;
struct LevelHeader;
struct TerrainHeader;
struct LevelModel;

struct PlayerModelDefaults
{
    uint16 center[4];
    uint16 half_extent[4];
};

typedef char PlayerModelDefaultsSize[sizeof(PlayerModelDefaults) == 16 ? 1 : -1];

struct PlayerHeading
{
    sint16 current;
    sint16 requested;
};

struct PlayerMovement
{
    sint16 input_heading;
    sint16 prev_input_heading;
    sint16 last_input_heading;
    sint16 movement_heading;
    sint16 phase;
    PlayerHeading heading;
    sint16 contact_heading;
    sint16 platform_heading;
    uint16 flags;
    Vector3sAux velocity;
    Vector3sAux acceleration;
    sint16 speed_idx;
    sint16 speed_counter;
    sint16 speed_limit;
    sint16 speed_phase;
    sint16 speed_interval;
    sint16 speed_threshold;
};

struct SavedGroundQuery
{
    uint32 kind;
    uint32 primitive;
    ObjectSlot *target;
    Vector3sAux normal;
    Vector3sAux local_point;
    uint32 flags;
    ObjectSlot *source;

    uint16 FootingMaterial() const;
};

typedef char PlayerMovementSize[sizeof(PlayerMovement) == 0x30 ? 1 : -1];
typedef char PlayerVelocityOffset[offsetof(PlayerMovement, velocity) == 0x14 ? 1 : -1];
typedef char PlayerSpeedOffset[offsetof(PlayerMovement, speed_idx) == 0x24 ? 1 : -1];

struct PlayerPhysics
{
    sint16 gravity;
    sint16 held_gravity;
    sint16 vertical_limit;
    sint16 action_gravity;
    sint16 coefficient;
    sint16 jump_delay;
    sint16 contact_mag;
    sint16 speed_scale;
    sint16 steering_scale;
    sint16 anim_gravity;
};

struct PlayerSpeedSettings
{
    sint16 deceleration;
    sint16 maximum_idx;
    sint16 count;
    sint16 interval_start;
    sint16 interval_end;
    sint16 minimum_idx;
    sint16 jump_minimum;
};

struct PlayerSpeedCurve
{
    sint16 samples[8];

    sint16 operator[](sint32 index) const;
};

typedef char PlayerSpeedCurveSize[sizeof(PlayerSpeedCurve) == 16 ? 1 : -1];

struct PlayerSpeedTables
{
    uint32 horizontal;
    uint32 jump;
    uint32 thresholds;
};

struct PlayerTuning
{
    uint32 rot_commands;
    PlayerPhysics physics;
    sint16 health;
    sint16 lives;
    PlayerSpeedSettings speed;
    sint16 extra;
    PlayerSpeedTables tables;
};

typedef char PlayerJumpCoefficientOffset[offsetof(PlayerTuning, physics) + offsetof(PlayerPhysics, coefficient) == 0x0c ? 1 : -1];
typedef char PlayerJumpDelayOffset[offsetof(PlayerTuning, physics) + offsetof(PlayerPhysics, jump_delay) == 0x0e ? 1 : -1];

struct PlayerProfile
{
    PlayerSpeedTables tables;
    PlayerPhysics physics;
    PlayerSpeedSettings speed;
    sint16 action_rate;
    sint16 default_rate;
};

struct PlayerSteering
{
    sint16 sharp_speed;
    sint16 cruising_speed;
    sint16 straight_speed;
    sint16 speed;
    sint16 speed_step;
    sint16 turn_step;
    sint16 lean_scale;
    sint16 lean_step;
};

typedef char PlayerSteeringSize[sizeof(PlayerSteering) == 16 ? 1 : -1];

struct PlayerTravel
{
    sint16 fall_limit;
    PlayerSteering steering;
    sint16 air;
    sint16 speed_cap;
    sint16 threshold_parameter;
    sint16 threshold_counter;
    sint16 threshold_limit;
    sint16 platform_seg;
    sint16 launch_phase;
    sint16 launch_target;
    sint16 face_pal;
    Vector3s pending_displacement;
    sint16 padding;
    sint16 water_height;
    Vector3sAux displacement;
};

typedef char PlayerFacePaletteOffset[offsetof(PlayerTravel, face_pal) == 0x22 ? 1 : -1];

struct PlayerSwimming
{
    sint16 turn_step;
    sint16 dive_speed;
    uint32 dive_speeds;
    uint32 dive_thresholds;
    sint16 entry_depth;
    sint16 surface_depth;
    sint16 buoyancy;
    sint16 deceleration;
    uint32 surface_speeds;
    uint32 surface_thresholds;
    uint32 jump_speeds;
    Vector3sAux drift;
};

typedef char PlayerTravelSize[sizeof(PlayerTravel) == 0x36 ? 1 : -1];
typedef char PlayerAirOffset[offsetof(PlayerTravel, air) == 0x12 ? 1 : -1];
typedef char PlayerDisplacementOffset[offsetof(PlayerTravel, displacement) == 0x2e ? 1 : -1];
typedef char PlayerSwimmingSize[sizeof(PlayerSwimming) == 0x28 ? 1 : -1];
typedef char PlayerDriftOffset[offsetof(PlayerSwimming, drift) == 0x20 ? 1 : -1];

struct PlayerProfiles
{
    sint16 drift_decay;
    sint16 action_rate;
    sint16 default_rate;
    sint16 count;
    uint32 entries;
    sint16 air_capacity;
    sint16 reserved;
};

struct PlayerBodySettings
{
    sint16 speed_scale;
    sint16 sphere_height;
    sint16 jump_height;
    Vector3sAux slope_vector;
    sint16 slope_angle;
};

typedef char PlayerBodySettingsSize[sizeof(PlayerBodySettings) == 16 ? 1 : -1];

struct PlayerContactStatus
{
    uint32 effect_res_copy;
    uint32 flags;
};

struct PlayerModelChannels
{
    uint32 reserved_ec;
    uint32 col[3];
    uint32 col_slots[3][3];

    uint32 &CollisionSlot(uint32 model, uint32 component) const;
};

struct PlayerModelSelection
{
    uint32 original_model2;
    uint32 original_model1;
    uint32 original_model0;
    uint32 model2;
    uint32 model1;
    uint32 model0;
    sint16 body_segment;
    sint16 seg_nine;
    sint16 seg_eight;
    sint16 look_yaw;
};

struct PlayerInteractions
{
    uint32 reserved_1b8[2];
    PoseAngles prev_angles;
    Vector3s prev_pos;
    Vector3s sequence_offset;
    sint16 scale_delay;
    sint16 countdown;
    sint16 movement_timer;
    sint16 reserved;
    uint32 initial_face;
    Vector3sAux prev_n;
    uint32 reserved_1e8;
    sint32 minimum_height;
    uint16 sound_counter;
    uint16 sound_interval;
    Vector3sAux held_pos;
    uint32 reserved_1fc;
    uint8 mount_seg;
    uint8 padding[3];
};

typedef char PlayerContactStatusSize[sizeof(PlayerContactStatus) == 8 ? 1 : -1];
typedef char PlayerModelChannelsSize[sizeof(PlayerModelChannels) == 0x34 ? 1 : -1];
typedef char PlayerModelSelectionSize[sizeof(PlayerModelSelection) == 0x20 ? 1 : -1];
typedef char PlayerInteractionsSize[sizeof(PlayerInteractions) == 0x4c ? 1 : -1];
typedef char PlayerReservedFaceOffset[offsetof(PlayerInteractions, initial_face) == 0x24 ? 1 : -1];
typedef char PlayerMinimumHeightOffset[offsetof(PlayerInteractions, minimum_height) == 0x34 ? 1 : -1];
typedef char PlayerMountSegmentOffset[offsetof(PlayerInteractions, mount_seg) == 0x48 ? 1 : -1];

struct PlayerMotionEvents
{
    uint32 flags;
    uint32 jump_speed;
    uint32 speed_idx;
    uint32 vertical_acceleration;
};

typedef char PlayerTuningSize[sizeof(PlayerTuning) == 0x38 ? 1 : -1];
typedef char PlayerTablesOffset[offsetof(PlayerTuning, tables) == 0x2c ? 1 : -1];
typedef char PlayerProfileSize[sizeof(PlayerProfile) == 0x34 ? 1 : -1];
typedef char PlayerProfileRateOffset[offsetof(PlayerProfile, action_rate) == 0x2e ? 1 : -1];
typedef char PlayerProfilesSize[sizeof(PlayerProfiles) == 16 ? 1 : -1];
typedef char PlayerMotionEventsSize[sizeof(PlayerMotionEvents) == 16 ? 1 : -1];

struct PlayerProp
{
    uint32 seg;
    uint32 name[2];
    uint32 reserved;
};

struct PlayerJump
{
    sint16 damage_timer;
    sint16 launcher_timer;
    uint32 reserved_124;
    SVECTOR local_contact;
    sint16 delay;
    sint16 peak_height;
    Vector3s origin;
    sint16 padding;
};

struct PlayerEquipment
{
    sint16 reserved[3];
    sint16 jump_distance;
    sint16 prev_anim;
    sint16 padding;
    uint32 reserved_174;
    sint16 powerup_seg;
    sint16 reserved_seg;
    uint32 reserved_17c;
    uint32 reserved_object;
    uint32 costume;
};

struct PlayerWaterContact
{
    uint32 face;
    Vector3sAux point;
    uint32 counter;
    uint32 reserved;
    sint16 surface_height;
    sint16 look_pitch;
    sint16 pitch_offset;
    sint16 yaw_offset;
    uint32 reserved_230;
};

struct PlayerTrail
{
    uint32 reserved_234;
    sint16 selection;
    sint16 animation;
    uint32 elapsed;
};

struct PlayerState
{
    PlayerTuning tuning;
    uint32 reserved;
    uint32 tex_events;
    uint32 prop_commands;
    PlayerProp props[3];
    uint32 anim_choices;
    uint32 anim_data;
    PlayerSwimming swimming;
    PlayerProfiles profiles;
    PlayerContactStatus contact;
    PlayerMovement movement;
    PlayerModelChannels channels;
    PlayerJump jump;
    uint32 reserved_13c[11];
    PlayerEquipment equipment;
    PlayerBodySettings body;
    PlayerModelSelection models;
    PlayerInteractions interactions;
    PlayerMotionEvents events;
    PlayerWaterContact water;
    PlayerTrail trail;
    PlayerTravel travel;

    uint32 SteerDive(const ControllerButtons &controls);
    uint32 MoveUnderwater(ObjectPose &pose);
    uint32 SwimAtSurface(ObjectPose &pose);
    uint32 UpdateDiveSpeed(const ControllerButtons &controls);
};

typedef char PlayerStatePropsOffset[offsetof(PlayerState, props) == 0x44 ? 1 : -1];
typedef char PlayerStateAnimationChoicesOffset[offsetof(PlayerState, anim_choices) == 0x74 ? 1 : -1];
typedef char PlayerStateSwimmingOffset[offsetof(PlayerState, swimming) == 0x7c ? 1 : -1];
typedef char PlayerStateProfilesOffset[offsetof(PlayerState, profiles) == 0xa4 ? 1 : -1];
typedef char PlayerStateContactOffset[offsetof(PlayerState, contact) == 0xb4 ? 1 : -1];
typedef char PlayerStateMovementOffset[offsetof(PlayerState, movement) == 0xbc ? 1 : -1];
typedef char PlayerStateChannelsOffset[offsetof(PlayerState, channels) == 0xec ? 1 : -1];
typedef char PlayerStateJumpOffset[offsetof(PlayerState, jump) == 0x120 ? 1 : -1];
typedef char PlayerStateReservedOffset[offsetof(PlayerState, reserved_13c) == 0x13c ? 1 : -1];
typedef char PlayerStateEquipmentOffset[offsetof(PlayerState, equipment) == 0x168 ? 1 : -1];
typedef char PlayerStateBodyOffset[offsetof(PlayerState, body) == 0x188 ? 1 : -1];
typedef char PlayerStateModelsOffset[offsetof(PlayerState, models) == 0x198 ? 1 : -1];
typedef char PlayerStateInteractionsOffset[offsetof(PlayerState, interactions) == 0x1b8 ? 1 : -1];
typedef char PlayerStateEventsOffset[offsetof(PlayerState, events) == 0x204 ? 1 : -1];
typedef char PlayerStateWaterOffset[offsetof(PlayerState, water) == 0x214 ? 1 : -1];
typedef char PlayerStateTrailOffset[offsetof(PlayerState, trail) == 0x234 ? 1 : -1];
typedef char PlayerStateTravelOffset[offsetof(PlayerState, travel) == 0x240 ? 1 : -1];
typedef char PlayerStateSize[sizeof(PlayerState) == 0x278 ? 1 : -1];

struct PlayerRotations
{
    enum
    {
        offset = 0xd1e,
        count = 6
    };

    SegmentRotation commands[count];
};

typedef char PlayerRotationsSize[sizeof(PlayerRotations) == 48 ? 1 : -1];

struct PlayerPropCommands
{
    uint32 anims[83];
};

struct IdleAnimationWeights
{
    sint16 weights[8];
    sint16 terminator;
};

typedef char IdleAnimationWeightsSize[sizeof(IdleAnimationWeights) == 18 ? 1 : -1];

struct PlayerGroundSpeeds
{
    PlayerSpeedCurve horizontal;
    PlayerSpeedCurve thresholds;
    PlayerSpeedCurve jump;
};

struct PlayerSwimSpeeds
{
    PlayerSpeedCurve dive_speeds;
    PlayerSpeedCurve dive_thresholds;
    PlayerSpeedCurve surface_speeds;
    PlayerSpeedCurve surface_thresholds;
    PlayerSpeedCurve jump_speeds;
};

typedef char PlayerGroundSpeedsSize[sizeof(PlayerGroundSpeeds) == 48 ? 1 : -1];
typedef char PlayerSwimSpeedsSize[sizeof(PlayerSwimSpeeds) == 80 ? 1 : -1];

struct PlayerAsset : ObjectArchive
{
    PlayerResource resource;
    CostumeResourceCopy costume_snapshot;

    LevelModelResource *FindDescriptor(uint32 reference);
    PlayerResource &Resource(uint32 address);
    CostumeResourceCopy &ChangeCopy(uint32 address);
    PlayerState runtime;
    SupportFace prev_face;
    PlayerRotations rots;

    enum
    {
        profile_count = 2
    };

    PlayerProfile movement_profiles[profile_count];
    PlayerGroundSpeeds ground_speeds[profile_count];
    PlayerGroundSpeeds *active_speeds;
    PlayerSwimSpeeds swim_speeds;
    IdleAnimationWeights idle_weights;
    PlayerPropCommands prop_commands;
    uint32 eye_offsets[83];

    void InitializeState();
    uint32 SelectIdleAnimation(sint32 roll) const;
    void ApplyProfile(uint32 index);
};

struct PlayerContactProbe
{
    Vector3sAux offset;
    SupportFace face;
    SupportFace prev_face;
    Vector3sAux normal;
    Vector3sAux prev_n;
    Vector3sAux position;
    Vector3s initial_pos;

    void RememberNormal()
    {
        prev_n = normal;
    }
};

struct CameraContact
{
    uint16 position[3];
    uint16 radius;
    bool received;

    bool Query(uint32 guest_stack);
    uint32 TraceSides(uint32 angle, const uint16 *candidate, uint32 guest_stack) const;
};

struct PlayerObjectLinks
{
    ObjectSlot *sequence_tv;
    ObjectSlot *action_object;
    ObjectSlot *platform;
    ObjectSlot *ledge_owner;
    ObjectSlot *look_target;
    ObjectSlot *trail_src;
    ObjectSlot *mount;
    ObjectSlot *ptbug;
    ObjectSlot *ride;
    ObjectSlot *powerup;
    ObjectSlot *props[3];
    ObjectSlot *costume_effect;
};

struct PlayerLifecycle
{
    uint32 ScriptContinueTvApproach();
    uint32 ScriptRequestMountExit(uint32 guest_stack);
    uint32 ScriptRemoveSpitPower();
    void RunPlayerStage(uint32 guest_stack);
    void ClearReplayRotations();
    uint32 StopCostumeChange();
    uint32 StartCostumeChange(ObjectSlot *object, uint32 amount, uint32 guest_stack);
    ObjectSlot *CreateCostumeChange(ObjectSlot *object, const uint16 (&direction)[4], uint32 amount, uint32 angle, uint32 step, uint32 guest_stack);

    uint32 UpdatePlayerProps(ObjectSlot &slot);
    static uint32 DrawPlayerProps(const MATRIX &scene, ObjectSlot &parent, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);
    uint32 IsResultsTransition();
    uint32 UpdatePlayerLook(ObjectSlot *player, uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step);
    uint32 UpdateResultsTransition(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 EnterSelectedLevel(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateTvTransition(ObjectSlot *event_slot, uint32 guest_stack);
    void ReleaseCamelAttachment(GameProgress *game, uint32 guest_stack);
    void UpdateSnowboardTrick();
    void ReleaseSnowboardAttachment(GameProgress *game, uint32 guest_stack);
    void PredictBomberAim(sint16 (&output)[3], uint32 factor);
    void PredictLennyBAim(sint16 (&output)[3], uint32 factor);

    void ApplyDebugMonsterFlag(uint32 trigger);
    void TakeDebugMonsterHit(uint32 guest_stack);
    void ApplyMonsterFlag(uint32 trigger);
    void TakeMonsterHit(uint32 guest_stack);

    uint32 FilterAndForwardContact(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    uint32 HandleContact(ObjectSlot *event_slot, GameProgress *game, TerrainContactDecision &decision, uint32 guest_stack);
    void HandlePlayerCollision(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);

    uint32 SnapToSupportHeight(ObjectSlot *event_slot, uint32 height);
    uint32 UpdatePlayerGroundState(uint32 guest_stack);
    uint32 ProbeSupportAhead(ObjectSlot *event_slot, uint32 argument3, uint32 guest_stack);
    uint32 DispatchPlayerContact(uint32 kind, uint32 primitive, ObjectSlot *target_object, const sint16 *position, const SVECTOR &delta, uint32 guest_stack);
    uint32 SaveGroundQuery(const CollisionQuery &query);
    static uint32 CollectSweepContact(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    uint32 LatchEventPayload(uint32 payload, uint32 flag);
    uint32 BeginKnockback();
    uint32 LinkObject(ObjectSlot *mount);
    uint32 ApplyPlayerImpulse(const ObjectTranslation &impulse, uint32 guest_stack);
    uint32 ResetLevelEquipment(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 RecoverContactFromProbePair();
    uint32 TraceOuterProbes(const TerrainHeader &terrain, uint32 guest_stack);
    uint32 TracePlayerProbes(uint32 guest_stack);
    uint32 UsesSurfaceRotation(ObjectSlot *event_slot);
    void WriteContactPosition(ObjectSlot *event_slot, CameraContact &contact);
    uint32 GetPreviousContactNormal(sint16 *output);
    uint32 SetHeadingFromSegment(ObjectSlot *event_slot);
    uint32 ApplySurfaceRotation(ObjectSlot *event_slot);
    uint32 SetHeadingFromSurface(ObjectSlot *event_slot);
    uint32 TryEnterSurfaceMovement(ObjectSlot *event_slot);
    uint32 CombineProbeNormals(sint16 output[3]);
    uint32 TryLeaveSurface(ObjectSlot *event_slot, const ControllerButtons *input);
    uint32 ClearPlayerContacts(ObjectSlot *event_slot);
    uint32 ValidatePlayerContacts(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateSurfaceHeading(ObjectSlot *event_slot);
    uint32 UpdateSurfaceMovement(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateWaterEffects(ObjectSlot *event_slot);
    uint32 CheckDeathHeight(ObjectSlot *event_slot);
    void RemoveActiveSpitPower(ObjectSlot *event_slot);
    uint32 ApplyHitReaction(ObjectSlot *event_slot, ObjectSlot *player, uint32 mode, uint32 apply_vel);
    uint32 LaunchAlongFaceNormal(uint32 mag, uint32 face);
    uint32 HitAndLaunchAlongFaceNormal(GameProgress *game, uint32 mag, uint32 face, uint32 guest_stack);
    uint32 LoseHealth();
    uint32 ResolveHit(ObjectSlot *event_slot, GameProgress *game, uint32 mode, uint32 force, uint32 guest_stack);
    uint32 ReceiveHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    uint32 ForceContactHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);

    uint32 ForceHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    uint32 FlattenFromHit(ObjectSlot *event_slot, GameProgress *game, uint32 payload, uint32 guest_stack);
    uint32 StunWithStars(ObjectSlot *event_slot, GameProgress *game, uint32 payload, uint32 guest_stack);
    uint32 LaunchFromHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);
    uint32 HandleDamage(ObjectSlot *event_slot, GameProgress *game, const DamagePacket &packet, const ContactPacket *contact, uint32 guest_stack);
    uint32 BeginDeathDelay(ObjectSlot *event_slot);
    uint32 UpdatePlayerDeathAnimation(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdatePlayerDeathDelay(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 BeginDeathFade(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 ResetControls();
    uint32 ResetMotion(ObjectSlot *event_slot);
    uint32 PlaceAtLevelStart(ObjectSlot *event_slot);
    uint32 FinishInitialization();
    uint32 InitializeModel(ObjectSlot *event_slot, uint32 state, uint32 guest_stack);
    uint32 InitializeForLevel(uint32 guest_stack);
    uint32 ResetForLevel(ObjectSlot *event_slot, const LevelHeader &level_header);
    uint32 UpdateLookMode(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 CanEnterLookMode(uint32 guest_stack);
    uint32 EnterLookMode(ObjectSlot *event_slot);
    uint32 LeaveLookMode(ObjectSlot *event_slot);
    uint32 FollowPlatformHeading(uint32 angle);
    uint32 FollowMovingObject(GameProgress *game, ObjectRenderState &platform, uint32 guest_stack);
    uint32 RecordPlayerContactTransform(ObjectSlot &platform);
    uint32 SetCurrentAndRequestedHeading(ObjectSlot *event_slot, uint32 angle);
    uint32 AttachPowerupIfFree(ObjectSlot *event_slot, uint32 mode);
    uint32 DetachPowerup(ObjectSlot *event_slot);
    void PositionAttachedPowerup(ObjectSlot *event_slot);
    uint32 SetPendingDisplacement(const ObjectTranslation &vector);
    uint32 ApplyPendingDisplacement();
    void ProcessPendingMovementAndSequence(uint32 guest_stack);
    uint32 Update(uint32 guest_stack);
    uint32 HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack);

    uint32 MoveToLevelStart(ObjectSlot *event_slot, const LevelHeader &level_header);
    uint32 CanJump(ObjectSlot *event_slot);
    uint32 BeginJump(ObjectSlot *event_slot);
    uint32 BeginLowJump(ObjectSlot *event_slot);
    uint32 QueryCameraMovement(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdatePtbugGrab(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateAttack(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateCrouchAttack(ObjectSlot *event_slot);
    uint32 UpdateAerialAttack(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateWalk(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateRun(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateJump(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateLowJump(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateFall(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 ApplyDecayingVelocity(ObjectSlot *event_slot);
    uint32 UpdateRebound(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 ApproachTvScreen(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateLanding(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateBraking(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateRunningTurn(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateIdle(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 UpdateCrouch(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateStandUp(ObjectSlot *event_slot);
    uint32 UpdateContactWalk(ObjectSlot *event_slot, const ControllerButtons *controls);

    uint32 UpdateDustSlide(ObjectSlot *event_slot);
    uint32 UpdateKnockback(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 UpdateLedgeClimb(ObjectSlot *event_slot);

    uint32 IsDyingOrRecovering(void);
    uint32 LauncherTimer(ObjectSlot *event_slot);
    uint32 IsAttackSphereContact(const ContactPacket &contact);
    uint32 HasJumpOrBounceAction(ObjectSlot *player);

    uint32 WaitForSupportFlag(ObjectSlot *event_slot, const ControllerButtons *controls);
    static const uint32 event_handler = 0x8007801c;
    static const uint32 default_object = 0x800a2800;
    static const PlayerModelDefaults model_defaults;
    ObjectSlot default_slot;

    enum
    {
        probe_count = 14
    };

    PlayerContactProbe probes[probe_count];
    PlayerAsset asset;
    PlayerObjectLinks objects;
    SavedGroundQuery ground_query;
    uint32 death_delay;

    uint32 ResumeMovementAfterAnimation(ObjectSlot *event_slot, const ControllerButtons *controls);
    void NotifyActionObject(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateReleaseFromContact(ObjectSlot *event_slot);
    uint32 UpdateFlattenedPlayer(ObjectSlot *event_slot);
    uint32 UpdateSpinningRecovery(ObjectSlot *event_slot);
    uint32 FollowLinkedTransform(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateSurfaceSwimming(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 UpdateUnderwaterSwimming(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack);
    uint32 DrawPlayerCountdownBar();
    uint32 TryJump(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryBeginFall(ObjectSlot *event_slot);

    uint32 TryStopMoving(ObjectSlot *event_slot, const ControllerButtons *controls);
    void InitializeProbes();
    PlayerContactProbe &ActiveProbe();
    uint32 TryBrakeOrTurn(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryAttack(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryStartPtbugGrab(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryAerialAttack(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryCrouch(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryCrouchAttack(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 CheckLedgeSegment(const sint16 *start, sint16 *end, uint32 mode, uint32 guest_stack);
    uint32 TryGrabLedge(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 TryApproachTv(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 TryLand(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TryStartContactWalk(ObjectSlot *event_slot);
    uint32 TryReboundFromContact(ObjectSlot *event_slot);
    uint32 TryIdleWithoutSupportFlag(ObjectSlot *event_slot);
    uint32 TryStartDustSlide(ObjectSlot *event_slot);
    uint32 TryEnterWater(ObjectSlot *event_slot, uint32 no_surface_result);
    uint32 UpdateAirborneModelSwitch(ObjectSlot *event_slot, const ControllerButtons *controls);
    void WritePlayerLookAngles(ObjectSlot *event_slot, PlayerLookAngles *output) const;
    uint32 TrySetNearbyLookTarget(ObjectSlot *event_slot);
    uint32 StepPlayerLook(uint32 yaw, uint32 pitch, uint32 yaw_step, uint32 pitch_step, uint16 &new_yaw, uint16 &new_pitch) const;
    uint32 TrackLookTarget(ObjectSlot *event_slot);
    uint32 LookTowardCamera(ObjectSlot *event_slot);
    uint32 UpdateVoiceAndLaunchRotations(ObjectSlot *event_slot);
    uint32 UpdatePlayerRide(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 ReadStickHeading(GameControllerRecord &controls, ObjectSlot &slot);
    uint32 UpdateSteering(ObjectSlot *event_slot);
    uint32 MovePlayerRelativeToCamera(ObjectSlot *event_slot);
    uint32 UpdateSpeedIndex(ObjectSlot *event_slot);
    uint32 SetActionGravity(ObjectSlot *event_slot, const ControllerButtons *controls);
    uint32 TickDamageFlash(ObjectSlot *event_slot);
    uint32 UpdatePlayerAction(ObjectSlot *event_slot, uint32 guest_stack);
    uint32 ApplyPlayerThresholdCommand(ObjectSlot *event_slot, GameProgress *game, uint32 command, uint32 guest_stack);

    uint32 blink_phase;
};

extern PlayerLifecycle player_lifecycle;

struct MainState
{
    uint32 current;
    uint32 previous;
    uint32 movie_idx;
    uint32 prev_movie;
    uint32 movie_pending;
    uint32 reserved;
    uint32 exit_requested;

    uint32 Initialize();
    uint32 Start(uint32 guest_stack);
    uint32 RunGame(uint32 guest_stack);
    uint32 LoadLevel(uint32 guest_stack);
    uint32 ShowWarning(uint32 guest_stack);
    uint32 WaitForWarning(uint32 guest_stack);
    uint32 PlayMovie(uint32 guest_stack);
    uint32 RequestExit(uint32 guest_stack);

    void Clear()
    {
        current = previous = movie_idx = prev_movie = movie_pending = reserved = exit_requested = 0;
    }

    void Invoke(uint32 guest_stack);
};

enum
{
    recovery_scale_count = 30
};

extern const uint16 recovery_scale_curve[recovery_scale_count];

struct GameSoundSettings
{
    uint32 master_volume;
    uint32 music_volume;
    uint32 effect_volume;
    uint32 voice_volume;
    uint8 effects_enabled;
    uint8 music_enabled;
    uint8 voice_enabled;
    uint8 active;
};

struct EnvironmentMapping
{
    uint32 offset_u;
    uint32 offset_v;
    uint32 scale_u;
    uint32 scale_v;
    uint32 pal;
    uint32 page;
    uint32 enabled;

    void Configure(uint32 enable);
};

struct TerrainVisibility
{
    static const uint32 capacity = 2048;
    uint32 address;
    uint32 count;
    uint32 nodes[capacity];

    void CollectVisibleTerrain(uint32 level);
    uint32 RenderTerrainModels(const LevelHeader &scene, const MATRIX &matrix, uint32 packets, uint32 order_table) const;
};

uint32 DispatchFailure(const char *operation, uint32 target);

template <class Handler>
inline Handler RequireGeometryHandler(Handler handler, const char *operation)
{
    if (!handler)
        DispatchFailure(operation, 0);
    return handler;
}

typedef uint32 (LevelModel::*PolygonHandler)(const ProjectedVertex *, uint32, uint32, uint32) const;
typedef uint32 (LevelModel::*PrimitiveHandler)(uint32, const ProjectedVertex *, const MATRIX &, uint32, uint32) const;
typedef uint32 (TerrainVisibility::*TerrainHandler)(const LevelHeader &, const MATRIX &, uint32, uint32) const;
typedef uint32 (LevelHeader::*SceneHandler)(PacketPage &, uint32) const;
typedef uint32 (*LinePlaneHandler)(uint16 *, const sint16 *, const sint16 *, const sint16 *, uint32);
typedef uint32 (*NearestPointHandler)(uint16 *, const sint16 *, const sint16 *, const sint16 *);

struct CameraPlaneSet
{
    sint16 normal[3][3];
    uint16 padding;
    uint32 origin[3];

    void LoadGte(uint32 first_register) const;
};

typedef char CameraPlaneSetSize[sizeof(CameraPlaneSet) == 32 && offsetof(CameraPlaneSet, origin) == 20 ? 1 : -1];

struct CameraFrustum
{
    CameraPlaneSet planes[2];
    SVECTOR proj_vectors[5];
    uint32 reset_parameter;
    uint32 far_distance;
    uint32 scr_distance;

    uint32 BuildPlaneNormals();
    void ClearProjectionVectors();
    void UpdateProjectionVectors(MATRIX &inverse, const sint16 (&position)[4]);
    uint32 ContainsSphere(uint32 xy, uint32 z_radius) const;
    void SetFarDistance(uint32 value);
};

struct CameraViewMatrices
{
    static const uint32 surface_token = 0x800a0608;
    static const uint32 initial_token = 0x800a05e8;
    MATRIX surface;
    MATRIX initial;
    MATRIX projection;
    MATRIX view;
    MATRIX inverse;
    MATRIX *primary_rot;
    MATRIX *active_rot;
    uint32 surface_active;
    uint16 rots[2][4];
    uint16 rot_scale;
    uint16 rot_parameter;
    uint16 rot_setting;
    uint16 rot_factor;

    void BuildView();
    void UpdateProjection();
    MATRIX *PrimaryRotation();
    void SetRotationScale(uint32 value);
    uint32 SurfaceActive() const;
    MATRIX *ActiveRotation();
    void ClearRotationParameters();
    uint32 ResetSurfaceRotation(const sint16 *vector);
    uint32 UpdateRotationScale(uint32 angle);
};

typedef char CameraMatrixWordLayout[sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20 ? 1 : -1];

struct CameraTuning
{
    uint32 blocked_search_delay;
    uint32 search_delay;
    uint32 turn_acceleration;
    uint32 turn_speed_limit;
    uint32 tap_turn_duration;
    uint32 double_tap_delay;

    uint32 tilt_limit;
    uint32 tilt_margin;
    uint32 pitch_step;
    uint32 radius_correction_limit;
    uint32 tracking_ramp_start;
    uint32 tracking_ramp_end;
    uint32 proj_percent;
    uint32 script_only[3];
    uint32 facing_turn_duration;
    uint32 minimum_input_timeout;
    uint32 height_bound_angle;
    uint32 pitch_offset_degrees;
    uint32 ceiling_clearance;
    uint32 ceiling_step;
    uint32 tracking_delay;

    uint32 idle_vertical_limit;
    uint32 moving_vertical_limit;
    uint32 pitch_difference_threshold;
    uint32 default_radius_limit;
    uint32 target_offset_limit;
    uint32 movement_threshold;
    uint32 vertical_motion_limit;
    uint32 vertical_acceleration;
    uint32 upper_pitch_width;
    uint32 lower_pitch_width;
    uint32 upper_pitch_radius;
    uint32 lower_pitch_radius;

    void Initialize();
};

struct CameraSearch
{
    uint32 count;
    uint32 angle;
    uint32 increment;
    uint32 limit;
    uint32 step;
    uint32 desired;
    uint16 offset[3];
    uint16 visible_point[3];
    uint16 padding;
    uint32 Advance();
    uint32 Begin(uint32 direction);
    uint32 SetTarget(const uint16 *origin, const uint16 *target, const uint16 *pivot, uint32 guest_stack);
};

struct CameraTrackingInput
{
    uint32 CheckOverride(const uint16 *pivot, const uint16 *point, uint32 guest_stack);
    uint32 positive_hold;
    uint32 negative_hold;
    uint32 positive_timer;
    uint32 negative_timer;
    uint32 turn_angle;
    uint32 turn_duration;
    uint32 turn_speed;
    uint32 flags;
    uint16 target[3];
    uint32 ApplyRotation(const uint16 *position, const uint16 *pivot, uint16 *output);
    uint32 ApproachCameraOverride(const uint16 *position, const uint16 *pivot, uint16 *output);
};

struct CameraSmoothing
{
    uint32 target[3];
    uint32 position[3];
    uint32 velocity[3];

    uint32 WritePosition(uint16 *vector) const;
    void Initialize(const uint16 *vector);
    uint32 Update(const uint16 *vector);
};

struct CameraPose
{
    uint32 PathHeading() const;

    uint16 position[3];
    uint16 pivot[3];
    uint16 angles[4];
    uint32 distance;
};

struct CameraEventPayload
{
    uint32 value;
    uint32 prev_mode;
    CameraPose *pose;

    CameraEventPayload(uint32 scalar) : value(scalar), prev_mode(0), pose(0)
    {
    }

    CameraEventPayload(uint32 previous, uint32 next) : value(next), prev_mode(previous), pose(0)
    {
    }

    CameraEventPayload(CameraPose &output) : value(0), prev_mode(0), pose(&output)
    {
    }
};

typedef uint32 (*CameraHandler)(uint32 message, const CameraEventPayload &data, uint32 guest_stack);

struct PathCamera
{
    void SetReference(uint32 target);
    uint32 Reset();
    uint32 GetPose(CameraPose &pose);
    uint32 Initialize();
    void SelectPosition(uint16 (&output)[3], uint32 path, const uint16 (&focus)[3], uint32 limit);
    uint32 Update();
    uint32 ConfigureCorridor(ScriptFields fields, uint32 guest_stack);
    uint32 HandleEvent(uint32 event, const CameraEventPayload &data);
    PathCursor cursor;
    uint32 reference;
    uint32 resource;
    uint16 radius;
};

struct FollowCamera
{
    uint32 CheckSightline(uint32 angle, const uint16 *candidate, uint32 guest_stack);
    uint32 ComputeCameraInputDelta(const uint16 *position, const uint16 *pivot, uint16 *delta, uint32 guest_stack);
    uint32 ComputeCameraSearchDelta(const uint16 *position, const uint16 *pivot, uint16 *delta, uint32 guest_stack);
    uint32 SetTracking(uint32 enabled);
    uint32 Reset();
    uint32 CalculateTargetPosition(uint16 *vector);
    uint16 current[3];
    uint16 previous[3];
    uint16 target[3];
    uint16 prev_target[3];
    uint32 motion_flags;
    uint16 trace_dir;
    uint16 trace_turn;
    uint16 trace_delta[3];
    uint32 target_moving;
    uint16 target_offset[4];
    uint16 prev_pos[3];
    CameraSearch search;
    uint16 vertical_speed;
    uint32 prev_movement;
    uint32 height_offset;
    uint32 prev_z;
    uint32 movement_timer;
    uint32 input_hold_timer;
    uint32 tracking_timer;
    CameraTrackingInput tracking_input;
    uint16 tracking_delay;
    uint16 ceiling;
    uint16 ceiling_target;
    uint16 radius_limit;
    uint32 motion_radius;
    uint32 motion_radius_prev;
    uint16 motion_height;
    uint16 motion_pitch;
    uint16 motion_target_pitch;
    uint16 motion_distance;
    uint32 motion_speed;
    uint32 motion_yaw;

    uint32 ApplyPosition(uint32 payload);
    uint32 InitializeMotion();
    uint32 TrackingInputActive() const;
    uint32 Update(uint32 guest_stack);
    uint32 BuildPose(CameraPose &pose, uint32 guest_stack);
    uint32 QueryPose(CameraPose &pose, uint32 guest_stack);
    uint32 HandleModeChange(uint32 mode, uint32 kind, uint32 guest_stack);
    uint32 UpdateTarget();
    uint32 TraceCameraProjection(const uint16 *eye, const uint16 *start, const uint16 *end, uint16 *delta, uint32 guest_stack);
    uint32 UpdateCameraTrace(const uint16 *pivot, const uint16 *position, uint16 *delta, uint32 guest_stack);
    void ClearMotion();
    static uint32 HeightFromPitch(uint32 angle, uint32 distance);
    uint32 ResolvePosition(CameraPose &pose, uint32 guest_stack);

    uint32 ResetAfterDisplacement();
    uint32 RotateAroundTarget(sint32 angle, uint32 guest_stack);
    uint32 HandleEvent(uint32 message, const CameraEventPayload &data, uint32 guest_stack);
    uint32 ComputeHeightBoundDelta(uint16 *delta);
    uint32 ComputeTraceSideStep(uint16 *delta);
    uint32 BeginRadiusCorrection(uint32 limit);
    uint32 ComputeRadiusLimitDelta(const uint16 *position, uint16 *delta);
    uint32 UseDirectMotion() const;
    uint32 CheckMovementTilt(const uint16 *vector, const uint16 *position);
    uint32 CheckPitchDifference(const uint16 *position, uint32 guest_stack);
    uint32 DecayHeightOffset();
    uint32 ComputeTargetMotionDelta(const uint16 *position, uint16 *delta, uint32 guest_stack);
    uint32 ComputeVerticalDelta(const uint16 *position, uint16 *delta, uint32 guest_stack);
    uint32 ApproachPitch(uint32 angle);
    uint32 ComputeTrackingDelta(const uint16 *position, uint16 *delta);
    uint32 ProjectTargetMotion(const uint16 *position, uint16 *delta, uint32 scale);
    uint32 ProjectMotionAndTurn(const uint16 *position, uint16 *delta);
    uint32 ComputeFacingDelta(const uint16 *position, uint16 *delta);
    uint32 ComputeRadiusDelta(const uint16 *position, uint16 *delta);
    uint32 CalculateCameraCeilingCorrection(const uint16 *position, uint16 *delta) const;
    uint32 ProjectedPitch(const uint16 *vector, uint32 yaw) const;
    uint32 LimitPitch(const CameraPose &pose, uint32 angle, uint32 yaw) const;
};

typedef char FollowCameraLayout[offsetof(FollowCamera, target) == 12 && offsetof(FollowCamera, prev_target) == 18 ? 1 : -1];
typedef char CameraPoseLayout[sizeof(CameraPose) == 24 && offsetof(CameraPose, angles) == 12 && offsetof(CameraPose, distance) == 20 ? 1 : -1];

struct GameClock
{
    uint32 initialized;
    uint32 high;
    uint32 event;

    void OnCounter();
    void Stop();
    uint32 Start();
    uint32 ElapsedDrawTime(uint32 timestamp);
    uint32 ElapsedMicroseconds(uint32 timestamp);

    void Clear()
    {
        initialized = 0;
        high = 0;
        event = 0;
    }
};

struct LevelBindings
{
    static const uint32 root = 0x800a3db4;
    uint32 overlay_distance;
    uint32 fog_distance;

    enum LevelStatus
    {
        NoLevel,
        ActiveLevel,
        ReleasedLevel
    };

    LevelStatus level_status;
    bool camera_bound;
    ObjectSlot *player;
    uint32 costume_name[3];

    LevelHeader &Level() const;

    uint8 *CostumeName()
    {
        return (uint8 *)costume_name;
    }
};

struct FramePacing
{
    enum DrawTarget
    {
        idle,
        timing
    };

    enum Page
    {
        no_page,
        first_page,
        second_page
    };

    DrawTarget draw;
    Page pending;
    uint32 draw_start;
    uint32 draw_elapsed;
    uint32 disp_wait;
    uint32 render_frames;
    uint32 disp_fields;
    uint32 elapsed_fields;

    void ArmDraw();
    void QueueDisplay(uint32 index);
    void PollDraw() const;
    void PollDisplay() const;
    static void ShowPage(FrameBuffers &buffers, Page page);
};

struct TerrainFog
{
    // largest level has 7500 buckets and 392 extra depth samples
    static const uint32 capacity = 7892;
    uint32 address;
    uint32 count;
    sint16 samples[capacity];

    void Bind(uint32 allocation, uint32 bytes);
    void Set(uint32 index, uint32 intensity);
    sint16 Sample(uint32 index) const;
    uint32 UpdateDepthTable(LevelHeader &level);
};

struct LightLinks
{
    LightLinks *previous;
    LightLinks *next;
    LevelLight *source;
    uint32 identity;

    void Reset(uint32 original, LevelLight *light);
    uint32 Prepend(LightLinks &inserted);
    uint32 Unlink();
    void PrependInactiveLights(LightLinks *pending);
};

struct LightLists
{
    static const uint32 bytes = 0x3dc;
    static const uint32 point_inactive = 0x284;
    static const uint32 spot_inactive = 0x3c0;

    uint32 address;
    uint32 depth;
    LightLinks point_heads[3];
    LightLinks spot_heads[3];
    LightLinks points[32];
    LightLinks spots[8];
    // distinct light records referenced by the largest visibility tree
    static const uint32 level_capacity = 39;
    LightLinks level_nodes[level_capacity];
    uint32 level_count;
    uint32 frame_word;

    void Clear()
    {
        for (uint32 i = 0; i < level_count; ++i)
        {
            level_nodes[i].source = 0;
        }
        level_count = 0;
        address = 0;
        depth = 0;
    }

    void InvalidateSpan(uint32 start, uint32 size)
    {
        if (address != 0 && size != 0 && (address - start < size || start - address < bytes))
            Clear();
    }

    void Initialize(uint32 allocation, uint32 allocation_depth);
    static LightLists &ForLevel();

private:
    void UpdateLightList(LightLinks (&heads)[3]);

public:
    void UpdateVisible();
    void ApplyToObjects(const ObjectPool &pool) const;

private:
    enum Head
    {
        Inactive,
        Free,
        Active
    };

    LightLinks &BindLight(uint32 resource, LevelLight &source);
    uint32 ActivateVisibleLeaf(const VisibilityNode &leaf, uint32 guest_stack);
    uint32 TraverseVisibilityTree(uint32 root, uint32 guest_stack);

public:
    uint32 ActivateVisibleObjects(const TerrainHeader &terrain, uint32 guest_stack);

private:
};

struct LevelReservations
{
    uint32 object_state;
    uint32 object_recs;
    uint32 lights;
};

struct LevelAllocations
{
    TerrainFog fog;
    TerrainVisibility terrain_visibility;
    LightLists lights;

    void Clear()
    {
        fog.address = 0;
        fog.count = 0;
        terrain_visibility.address = 0;
        terrain_visibility.count = 0;
        lights.Clear();
    }
};

struct RelativeOrbitCameraState
{
    uint32 mode;
    uint16 rotation[4];
    uint16 offset[3];
    uint16 padding;
    void Reset();
    uint32 Initialize(uint32 initial_mode);
    uint32 Update();
    uint32 HandleEvent(uint32 event, uint32 payload);

    void Clear()
    {
        mode = 0;
        for (uint32 index = 0; index < 4; ++index)
        {
            rotation[index] = 0;
        }
        for (uint32 index = 0; index < 3; ++index)
        {
            offset[index] = 0;
        }
        padding = 0;
    }
};

struct PauseSnapshot
{
    uint32 player_flags;
    uint32 player_mode;
    uint32 pressed_buttons;
    uint32 held_buttons;
    uint32 axis_x;
    uint32 axis_y;
    uint32 render_frames;

    void Clear()
    {
        player_flags = 0;
        player_mode = 0;
        pressed_buttons = 0;
        held_buttons = 0;
        axis_x = 0;
        axis_y = 0;
        render_frames = 0;
    }
};

struct OrbitCameraState
{
    void Reset();
    uint32 Initialize();
    uint32 BuildPose(uint16 *position, uint16 *angles);
    uint32 ApplyPose();
    uint32 AdjustYaw(uint16 change);
    uint32 Configure(ScriptFields fields, uint32 guest_stack);
    uint32 HandleEvent(uint32 event, const CameraEventPayload &data);
    uint16 distance;
    uint16 tilt;
    uint16 target_tilt;
    uint16 yaw;
    uint16 target_distance;
    uint16 lower[3];
    uint16 upper[3];

    void Clear()
    {
        distance = tilt = target_tilt = yaw = target_distance = 0;
        for (uint32 i = 0; i < 3; ++i)
        {
            lower[i] = upper[i] = 0;
        }
    }

    void SetBoundsWord(uint32 index, uint32 value)
    {
        uint32 high = value >> 16;
        if (index == 0)
        {
            lower[1] = (uint16)high;
            lower[0] = (uint16)value;
        }
        else if (index == 1)
        {
            upper[0] = (uint16)high;
            lower[2] = (uint16)value;
        }
        else
        {
            upper[2] = (uint16)high;
            upper[1] = (uint16)value;
        }
    }
};

struct CameraBlendState
{
    void Reset(void);
    uint32 Initialize(uint32 next_mode);
    uint32 Update(uint32 guest_stack);
    uint32 Finish(uint32 guest_stack);
    uint32 ForwardYaw(uint16 yaw, uint32 guest_stack);
    uint32 SetGate(uint32 transition);
    uint32 Blend(const CameraPose &target, CameraPose &output, uint32 &completed);
    uint32 HandleEvent(uint32 event, uint32 payload, uint32 guest_stack);
    uint32 prev_mode;
    uint32 mode;
    uint16 rate;
    uint32 progress;
    uint32 active;
    uint32 gate;
    uint16 prev_pos[3];
    uint16 prev_rot[3];
    uint32 duration;

    void Clear()
    {
        prev_mode = mode = rate = progress = active = gate = duration = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            prev_pos[axis] = 0;
            prev_rot[axis] = 0;
        }
    }
};

struct PlayerLookRotations
{
    uint32 GetLookCommands(SegmentRotation *&output);

    enum
    {
        count = 10
    };

    SegmentRotation commands[count];

    void Clear()
    {
        const SegmentRotation empty = {0, 0, 0, 0};
        for (uint32 index = 0; index < count; ++index)
        {
            commands[index] = empty;
        }
    }
};

struct LookCamera
{
    uint32 Reset();
    uint32 Initialize(uint32 guest_stack);
    uint32 Update();
    uint32 IsReady() const;
    uint32 HandleEvent(uint32 event, uint32 payload, uint32 guest_stack);
    uint16 position[3];
    uint16 angles[4];
    uint16 velocity[3];
    uint16 acceleration[2];
    uint16 relative[3];
    uint16 target_pitch;
    uint16 target_yaw;
    uint32 speed;
    bool positioned;
    bool aligned;
    bool initial_alignment;

    void Clear()
    {
        *this = LookCamera();
    }

    bool Turning() const
    {
        return velocity[0] != 0 || velocity[1] != 0 || velocity[2] != 0;
    }
};

struct DeathCamera
{
    uint32 Reset();
    uint32 BuildPose(CameraPose &pose);
    uint32 ApplyPose();
    uint32 Start(uint32 target_val, uint16 height, uint32 guest_stack);
    uint32 HandleEvent(uint32 event);
    uint16 offset[3];
    uint32 target;

    void Clear()
    {
        *this = DeathCamera();
    }
};

struct CameraOrbitPoint
{
    uint32 angle;
    uint16 radius;
    uint16 height;
};

struct CameraAim;

struct TimedCamera
{
    uint32 identifier;
    uint16 start_position[3];
    uint16 start_angles[4];
    uint16 target_pos[3];
    uint16 target_angles[4];
    uint16 pivot[3];
    uint16 pivot_angles[4];
    uint16 reserved[7];
    uint32 arc_len;
    uint32 orbit_speed;
    uint32 turn_dir;
    CameraOrbitPoint start_orbit;
    CameraOrbitPoint active_orbit;
    CameraOrbitPoint end_orbit;
    uint32 resume_mode;
    uint32 cinematic_flags_active;

    uint32 SetEndpoints(const CameraAim &aim, const uint16 *position, const sint16 *owner_rot, uint32 guest_stack);
    uint32 Step(uint16 position[3], uint16 rotation[4]);
    uint32 ProjectOrbit(const CameraOrbitPoint &polar, uint16 output[3]) const;
    uint32 ChooseDirection();
    uint32 InterpolateOrbit(uint32 angle, CameraOrbitPoint &sample) const;
    uint32 MeasureArc(uint32 angle) const;
    uint32 VelocityChange(uint32 distance, uint32 velocity);
    uint32 AdvanceOrbit(uint32 velocity);
    uint32 Begin(const CameraAim &aim, const uint16 *position, const sint16 *owner_rot, const uint16 *delta, uint32 guest_stack);
    uint32 NeedsTurn(uint32 guest_stack);
    uint32 UpdatePose(CameraPose &pose);
    uint32 Reset();
    uint32 HandleEvent(uint32 event, uint32 payload, uint32 guest_stack);
};

typedef char TimedCameraLayout[offsetof(TimedCamera, resume_mode) == 96 && offsetof(TimedCamera, target_pos) == 0x12 && offsetof(TimedCamera, pivot) == 0x20 && offsetof(TimedCamera, arc_len) == 0x3c && offsetof(TimedCamera, start_orbit) == 0x48 && sizeof(CameraOrbitPoint) == 8 ? 1 : -1];

struct CameraAim
{
    Vector3sAux position;
    PoseAngles angles;
    PoseAngles target_angles;
    PoseAngles saved_angles;

    void CopyPosition(uint16 output[3]) const
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output[axis] = (uint16)position.component[axis];
        }
    }

    void SetPosition(const uint16 input[3])
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position.component[axis] = (sint16)input[axis];
        }
    }
};

typedef char CameraAimSize[sizeof(CameraAim) == 32 ? 1 : -1];

struct CameraTracking
{
    uint16 position[3];
    ObjectSlot *subject;
    uint32 moved;
    uint16 prev_pos[3];

    void Clear()
    {
        subject = 0;
        moved = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = prev_pos[axis] = 0;
        }
    }

    void CopyObjectPosition(const ObjectPose &pose, uint32 height);
};

struct EffectState;

struct EffectOrigin
{
    uint32 BuildBillboardMatrix(MATRIX &matrix, const sint16 *target, uint32 roll) const;

    sint16 x, y, z;

    EffectOrigin(const sint16 *v) : x(v[0]), y(v[1]), z(v[2])
    {
    }

    EffectOrigin(const uint16 (&v)[3]) : x((sint16)v[0]), y((sint16)v[1]), z((sint16)v[2])
    {
    }

    EffectOrigin(const SVECTOR &v) : x(v.vx), y(v.vy), z(v.vz)
    {
    }
};

struct EffectVertex
{
    uint16 coord[3];
    uint16 pad;

    void SetPosition(const ModelVertex &vertex)
    {
        coord[0] = (uint16)vertex.x;
        coord[1] = (uint16)vertex.y;
        coord[2] = (uint16)vertex.z;
    }

    uint32 PackedXY() const
    {
        return coord[0] | ((uint32)coord[1] << 16);
    }

    uint32 PackedZ() const
    {
        return coord[2] | ((uint32)pad << 16);
    }
};

struct PathTracks;

struct EffectPath
{
    const PathTracks *tracks;
    PathCursor position;
    PathCursor scale;
};

struct EffectMotion
{
    uint16 velocity[3];
    uint16 acceleration[3];

    // joint effects interpret the first four components as two words
    PackedObjectIdentity JointOwner() const
    {
        PackedObjectIdentity owner = {velocity[0] | ((uint32)velocity[1] << 16)};
        return owner;
    }

    uint32 MatrixIndex() const
    {
        return velocity[2] | ((uint32)acceleration[0] << 16);
    }
};

struct EffectTransform;

struct EffectListNode
{
    EffectListNode *previous;
    EffectListNode *next;

    union
    {
        EffectTransform *transform;
        EffectState *effect;
    };

    uint32 address;

    EffectState *NextEffect() const
    {
        return next != 0 ? next->effect : 0;
    }

    uint32 NextAddress() const
    {
        return next != 0 ? next->address : 0;
    }

    uint32 PushFront(EffectListNode &node);
    EffectListNode *PopFront();
    void Unlink();
};

struct EffectTransform
{
    EffectListNode links;
    uint32 flags;
    MATRIX matrix;

    void CopyFragmentMatrix(SegmentMatrixSlot source);
};

typedef char EffectMatrixLayout[sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20 ? 1 : -1];

struct EffectInitializeArguments;

struct EffectState
{
    static uint32 InitializeBillboardFragment(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments);
    static uint32 UpdateFaceFragment(EffectState &effect, uint32 guest_stack);
    static uint32 UpdateTransitionParticle(EffectState &effect, uint32 guest_stack);
    static uint32 UpdateCounterEffect(EffectState &effect, uint32 guest_stack);

    uint32 InitializeEffectMaterial(const ModelFace &face, const LevelModel &model);
    uint32 InitializeObjectFrameMaterial(const ModelFace &face, const LevelModel &model, const ObjectRenderState &actor);
    uint32 AdvanceTexture();
    static uint32 UpdateParticleLifetime(EffectState &effect, uint32);
    uint32 InitializeModelFragment(EffectUpdateHandler callback, EffectTransform *owner, const ObjectRenderState &actor, const LevelModel &model, const FaceInitializeArguments &arguments);
    static uint32 UpdateTransformedEffect(EffectState &effect, uint32);
    static uint32 InitializeTriangleParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments);
    static uint32 UpdateObjectShadow(EffectState &effect, uint32);
    static uint32 UpdateShrinkingEffect(EffectState &effect, uint32 guest_stack);
    uint32 StartShrink(sint16 width, sint16 height, uint32 divisor, uint32 lifetime);
    uint32 AdvanceMotion();
    static uint32 InitializeQuadParticle(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments);
    uint32 GrowWaterParticle();
    static uint32 UpdateRisingBubble(EffectState &effect, uint32 guest_stack);
    static uint32 UpdateAirpodParticle(EffectState &effect, uint32 guest_stack);
    static uint32 UpdateWaterFanParticle(EffectState &effect, uint32 guest_stack);
    static uint32 UpdateWaterImpact(EffectState &effect, uint32);
    static uint32 UpdateWaterParticle(EffectState &effect, uint32 guest_stack);

    void InitializeBlockFragment(EffectUpdateHandler callback, EffectTransform *storage, const ModelFace &polygon, const ModelVertex *points_src, uint32 lifetime);
    static uint32 UpdateBlockFragment(EffectState &effect, uint32 guest_stack);

    EffectListNode links;
    EffectUpdateHandler update;
    EffectTransform *transform;
    uint32 flags;
    const ModelTextureFrame *base_tex;
    ModelTextureFrame animated_tex;
    uint32 color_command;
    const TextureTrack *anim_track;
    uint16 anim_tick;
    uint16 position[3];
    uint16 lifetime_or_height;
    EffectVertex vertices[4];
    // callback parameters also hold rotation bytes and the water descriptor
    uint16 parameters[4];
    EffectMotion motion;
    EffectPath path;
    uint16 damping;
    ObjectSlot *fan;

    const ModelTextureFrame &Texture() const;
    void StartTextureAnimation(uint32 model);
    static uint32 UpdateWaterRipple(EffectState &effect, uint32 guest_stack);
    uint32 RandomizeRotation();
    static uint32 UpdateLineLifetime(EffectState &effect, uint32);
    void SetTriangle(const ModelFace &face, const ModelVertex *points, uint32 count);
};

struct EffectSpawnArguments;

class EffectPool
{
    enum
    {
        effect_capacity = 512,
        transform_capacity = 256
    };

    EffectListNode active_effects;
    EffectListNode free_effects;
    EffectListNode active_transforms;
    EffectListNode free_transforms;
    EffectTransform effect_transforms[transform_capacity];
    EffectState effects[effect_capacity];

public:
    uint32 SpawnBallisticEffect(ObjectSlot *source, uint32 resource, uint32 count, uint32 x, uint32 y, uint32 z, uint32 missing_res_result);
    uint32 SpawnRandomBallisticEffect(ObjectSlot *source, uint32 resource, uint32 count, uint32 radius, uint32 height);
    uint32 SpawnBallisticRing(ObjectSlot *source, uint32 resource, uint32 count, uint32 radius, uint32 height, uint32 initial_result);
    uint32 Reset(uint32 storage);
    uint32 ReleaseEffect(EffectState &effect);
    EffectTransform *AllocateTransform();
    EffectState *AllocateEffect();
    EffectState *SpawnParticleWithStorage(uint32 owner, uint32 data, const uint16 position[3], const uint16 *velocity, const EffectSpawnArguments &arguments);
    EffectState *SpawnParticle(uint32 desc, uint32 data, const uint16 position[3], const uint16 *velocity, const EffectSpawnArguments &arguments);
    void Update(uint32 guest_stack);
    void Draw(uint32 order_table, uint32 guest_stack);
    uint32 SpawnWhackBurst(uint32 x, uint32 y, uint32 z);
    EffectState *SpawnPair(const EffectOrigin &position, uint32 resource, uint32 lifetime_bits);
    uint32 SpawnPathPair(uint32 binding, uint32 resource, EffectTransform *storage);
    EffectState *SpawnPairWithTransform(const EffectOrigin &position, uint32 resource, uint32 lifetime_bits, EffectTransform *transform_storage);
    static void ScalePair(EffectState *effect, sint16 scale_x, sint16 scale_z, uint32 *return_val);
    static uint32 SetPairVelocity(EffectState *effect, uint32 x, uint32 y, uint32 z, uint32 no_effect_result);
    static uint32 SetPairAcceleration(EffectState *effect, uint32 x, uint32 y, uint32 z, uint32 no_effect_result);
    static void SetPairMotion(EffectState *effect, const uint16 velocity[3], const uint16 acceleration[3]);
    EffectState *SpawnWaterParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 surface_height, uint32 parameters, uint32 selector);
    EffectState *SpawnWaterDroplet(const uint16 position[3], const uint16 *velocity, uint32 surface_height);
    uint32 SpawnRisingBubble(const uint16 position[3], uint32 surface_height);
    uint32 SpawnAirpodParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, uint32 factor, uint32 lifetime, uint32 size);

    uint32 SpawnWaterFanParticle(const uint16 position[3], const uint16 *velocity, const uint16 *acceleration, ObjectSlot &fan, uint32 lifetime, uint32 size);
    void EmitWaterSpray(const sint16 position[3], sint32 count, uint32 radius, uint32 parameters);
    void SpawnWaterRipple(const sint16 position[3], uint32 parameters);

    uint32 Activate(EffectState &effect)
    {
        return active_effects.PushFront(effect.links);
    }

    uint32 ReturnUnused(EffectState &effect)
    {
        return free_effects.PushFront(effect.links);
    }

    void EmitWaterRipple(const sint16 position[3], uint32 parameters);
    uint32 SpawnLineEffect(const EffectVertex &end, const EffectVertex &start, uint32 lifetime, uint32 red, uint32 creation_gate, uint32 green, uint32 blue);
    uint32 SpawnAlternatingBurst(ObjectSlot *event_slot, uint32 count, uint32 size, uint32 spread);
    void DetachArchive(const LoadedArchiveFile &file);
};

struct CameraModes
{
    uint32 Change(uint32 state, uint32 transition, uint32 guest_stack);
    static CameraHandler HandlerFor(uint32 state);
    static uint32 Invoke(CameraHandler handler, uint32 message, const CameraEventPayload &data, uint32 guest_stack);
    static uint32 TransitionSign(uint32 value);

private:
    static const CameraHandler handlers[22];

public:
    uint32 active_mode;
    uint32 view_mode;
    uint32 transition_mode;
    uint32 history[4];
    uint32 history_count;
    uint32 mode_flags;
    uint32 hold_frames;
    uint32 recovery_timer;
    uint32 shake_frames;
    uint32 shake_amplitude;
    uint16 prev_pos[4];
    sint16 shake_offsets[16][3];
    uint32 effect_timer;

    uint32 Pop(uint32 guest_stack);
    uint32 Select(uint32 state, uint32 guest_stack);
    uint32 Request(uint32 state, uint32 guest_stack);
    void ClearPreviousPosition();
    uint32 SetFlags(uint32 mask);
    uint32 ClearFlags(uint32 mask);

    void SetTransition(uint32 direction);
    uint32 Shake(uint32 frames, uint32 amplitude);
    uint32 UpdateFrame(uint32 guest_stack);
    uint32 UpdatePlayerInput(ObjectSlot &slot, uint32 guest_stack);
    void SetCurrent(uint32 state);
    uint32 ScriptSetCameraFlags(const CameraMaskCommand &args);
    uint32 ScriptClearCameraFlags(const CameraMaskCommand &args);
    uint32 ScriptSetCameraTransition(const CameraDirectionCommand &args);
    uint32 ScriptShakeCamera(const CameraShakeCommand &args);
    uint32 ApplyPlayerDisplacement(const PlayerDisplacement &delta, uint32 guest_stack);
    uint32 ViewMode() const;
    uint32 Current() const;
    uint32 InCinematicMode() const;
    uint32 InLookMode() const;
    uint32 LookModeReady() const;
    uint32 ExitLookMode(uint32 guest_stack);
    uint32 DelayLookRecovery(uint32 delay);
    uint32 PopLookMode(uint32 guest_stack);
    static uint32 Normalize(uint32 &state);
    static uint32 Broadcast(uint32 message, const CameraEventPayload &data, uint32 guest_stack);
};

struct PlayerVectorCommand
{
    uint32 opcode;
    ObjectTranslation vector;
};

typedef char PlayerVectorLayout[offsetof(PlayerVectorCommand, vector) == 4 && sizeof(PlayerVectorCommand) == 12 ? 1 : -1];

class GameProgress
{
public:
    uint32 UpdateMenusAndCodes(uint32 guest_stack);
    uint32 QueueFrameOverlay(uint32 guest_stack);
    uint32 DrawFrameDiagnostics(uint32 guest_stack);
    uint32 DisablePlayerInput();
    uint32 ControllerMissingForSixteenTicks() const;
    void CheckMissingController();
    void PauseGame();
    void ResumePausedGame();
    void UpdatePauseMenu(uint32 guest_stack);
    uint32 SetCameraProjection(uint32 width);
    uint32 ResetCameraState(uint32 guest_stack);
    uint32 SetCameraParameter(uint32 index, uint32 value, uint32 guest_stack);
    uint32 SetCameraYaw(uint32 value, uint32 guest_stack);
    uint32 ApplyCameraTarget(uint32 flags, uint32 guest_stack);
    void SetCameraTargetResource(uint32 source);
    uint32 UpdateTrackedCameraPosition(uint32 reset, uint32 guest_stack);
    uint32 ApplyZoomPreset();
    uint32 InputCameraHeading() const;
    uint32 CalculateCameraBoundsCorrection(const uint16 *position, uint16 *delta) const;
    uint32 ScriptApplyCameraTarget(const CameraTargetFlagsCommand &args, uint32 guest_stack);
    uint32 ScriptSetCameraTargetResource(const CameraTargetResourceCommand &args);
    uint32 ScriptRequestCameraMode(const CameraStateCommand &args, uint32 guest_stack);
    uint32 ScriptSetCameraParameter(const CameraParameterCommand &args, uint32 guest_stack);
    uint32 DispatchPlayerDisplacement(const PlayerDisplacement &delta, uint32 guest_stack);
    uint32 ScriptSetFarDistance(const FarDistanceCommand &args);
    uint32 ScriptSetOrderingDepth(const OrderingDepthCommand &args);
    uint32 ScriptSetDepthBucketShift(const BucketShiftCommand &args);
    uint32 ScriptHideSceneGroups();
    uint32 ScriptShowSceneGroups();
    uint32 ScriptSetModelReflection(const ModelReflectionCommand &args);
    uint32 ScriptSetNearFogDistance(const NearFogCommand &args);
    uint32 ScriptSetFarFogDistance(const FogDistanceCommand &args);
    uint32 ScriptSetCinematicFlags();
    uint32 ScriptClearCinematicFlags();
    uint32 ScriptApplyPlayerImpulse(const PlayerVectorCommand &args, uint32 guest_stack);
    uint32 ScriptSetCameraPath(const CameraPathCommand &args);
    uint32 StartScriptTransition(const ScreenTransitionCommand &args);
    uint32 ScriptSetTargetPosition(const TargetPositionCommand &args);
    uint32 ScriptSetLevelBlend(const LevelBlendCommand &args);
    uint32 ScriptSetLevelWord(const ScriptAssignment &args);
    uint32 SetScriptTransitionColor(const LevelColorCommand &args);
    uint32 ScriptSetFarColor(const LevelColorCommand &args);
    uint32 ScriptSetBackgroundColor(const LevelColorCommand &args);
    uint32 ScriptSetBackgroundFarColor(const LevelColorCommand &args);
    uint32 SetScriptLevelTint(const LevelColorCommand &args);
    uint32 ScriptSetLevelScale(const LevelScaleCommand &args);
    uint32 ScriptForceLevelTint(const ScriptToggleCommand &args);
    uint32 ScriptRequestSwimExit();
    uint32 ScriptAwardLevelPickup(uint32 guest_stack);
    uint32 ScriptAwardExtraLife(uint32 guest_stack);
    uint32 ResetRuntimeState();
    uint32 DrawIrisTransition(uint32 radius, uint32 pool, uint32 order_table);
    uint32 SubmitTransitionDrawArea(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 pool, uint32 order_table);
    uint32 DrawLevelTint(uint32 packets, uint32 order_table);
    uint32 AllocateLevelBuffers(LevelHeader &level, LevelReservations &reserved);
    uint32 HasSavedPosition() const;
    uint32 ClearSavedPosition();
    uint32 LoadLevel(uint32 guest_stack);

    uint32 RestartLevel(uint32 idle_sound_result, uint32 guest_stack);
    void DrawTransition(uint32 order_table);
    void SpawnTransitionParticles(uint32 count, uint32 vertical_range, const uint16 center[3], uint32 horizontal_range);
    void UpdateLevelTransition();
    void InitializeRenderCallbacks();
    void AnimateFrameTextures();
    void PrepareFrameScene();
    void RenderFrameService(uint32 guest_stack);

    void RenderFrameTransition();
    void RenderFrameScene();
    void RenderFrameObjects(uint32 guest_stack);
    uint32 next_object_serial;
    uint32 property_lookup_exhausted;
    SVECTOR default_puff_size;
    ResultsSceneState results_scene;
    HudState hud;
    GameSoundSettings sound;
    SoundEffectState level_sound_effect;
    uint16 level_sound_effect_tail;
    uint8 level_archive_base[80];
    uint8 level_drm[80];
    uint8 level_vrm[80];
    uint8 level_dat[80];
    FramePacing pacing;
    uint32 frame_elapsed_time;
    uint32 frame_start_time;
    EnvironmentMapping environment_mapping;
    PolygonHandler polygon_renderer;
    PrimitiveHandler prim_renderer;
    TerrainHandler terrain_renderer;
    SceneHandler scene_renderer;
    LinePlaneHandler line_plane_callback;
    NearestPointHandler nearest_point_callback;
    uint32 render_stage;
    GameClock clock;
    MemPack mempack;
    LevelAllocations level_allocations;
    LevelBindings level_bindings;
    FrameBuffers frame_buffers;
    EffectPool effect_pool;
    uint32 renderer_lighting_enabled;
    uint32 ordering_bucket_count;
    uint32 depth_bucket_shift;
    uint32 camera_bucket_depth;
    uint32 near_bucket_depth;
    uint32 pal_mode;
    uint32 reverse_winding;
    uint32 clip_background;
    uint32 proj_light_parameter;
    uint32 visual_effect_update_stage;
    uint32 stream_anim_stage;
    uint32 frame_subsystem_stage;
    uint32 scene_render_disabled;
    const ModelReflectionPlane *model_reflection_plane;
    uint32 scene_reset_word;
    uint32 level_load_reset_word;
    uint32 level_load_slots[8];
    uint32 respawn_reset_word;
    uint32 startup_reset_word;
    uint32 save_menu_reset_word;
    void PrepareFrameLevel();
    uint32 rendered_object_count;
    uint32 render_setup_val;
    uint32 tex_anim_stage;
    uint32 scene_prepare_stage;
    uint32 scene_render_stage;
    uint32 background_render_stage;
    uint32 object_render_stage;
    uint32 level_effect_stage;
    uint32 overlay_render_stage;
    uint32 frame_service_stage;
    uint32 frame_service_count;
    uint32 frame_snapshots[21];
    uint32 console_count;
    uint32 console_words[8];
    void RenderFrameTerrain();
    uint32 object_update_stage;
    uint32 scr_effect_stage;
    uint32 ordering_table_stage;
    uint32 frame_clock_stage;
    uint32 object_pool_stage;
    uint32 terrain_render_stage;
    uint32 level_camera_stage;
    uint32 frame_update_stage;
    uint32 camera_stage;
    uint32 player_stage;
    uint32 disp_buffer;
    uint32 render_buffer;
    uint32 seen_sequences;
    uint32 named_flags[4];
    uint32 fifty_reward_claimed;
    uint32 game_flags;
    uint32 main_flags;
    RGBC transition_effect_color;
    uint16 transition_effect_counter;
    uint16 transition_effect_duration;
    uint16 transition_effect_mode;
    uint16 frame_auxiliary;
    uint32 end_tv_ordinal_word;
    uint32 system_flags;
    uint32 script_flags;
    uint32 level_scale;
    uint32 ambient_color;
    uint16 movement_step;
    uint16 movement_step_high;
    RGBC level_tint;
    uint32 script_level_vals[6];
    uint32 level_category_counts[3];
    uint32 level_entry_state;
    CameraBlendState camera_blend;
    CameraTracking camera_tracking;
    LookCamera look_camera;
    PlayerLookRotations look_rots;
    CameraAim camera_aim;
    CameraViewMatrices camera_matrices;
    CameraFrustum frustum;
    DeathCamera death_camera;
    uint16 camera_vectors[3][4];
    void ClearCameraVectors();
    void RenderFrameLevelEffects(uint32 guest_stack);
    void RenderFrameOverlay(uint32 guest_stack);
    uint32 LinkBackgroundPacket();
    uint32 camera_parameters[12];
    void ClearCameraParameters();
    uint32 camera_distance_presets[9];
    uint32 camera_pitch_presets[9];
    void ClearCameraPresets();
    RelativeOrbitCameraState camera_orbit;
    PathCamera path_camera;
    Vector3sAux nearest_path_point;
    Vector3sAux path_distance_result;
    void RenderFrameScreenEffect();
    void RenderFrame(uint32 guest_stack);
    void WaitDrawCompletion();
    uint32 camera_target_res;
    uint32 camera_secondary_reference;
    void WaitDisplay();
    void SubmitFrame();
    void PresentFrame(uint32 guest_stack);
    uint32 RestartLevelIfRequested(uint32 guest_stack);
    void UpdateFrameClock();
    void PrepareOrderingTable();
    void UpdateFrameVisualEffects(uint32 guest_stack);
    void UpdateVisibleStreams();
    void UpdateFrameObjectPool(uint32 guest_stack);
    void UpdateFrameSubsystem();
    void UpdateFrameObjects(uint32 guest_stack);
    void UpdateFrameResources(uint32 guest_stack);
    void UpdateCameraMatrices(uint32 guest_stack);
    uint32 RunFrameServices(uint32 guest_stack);
    uint32 ConsumePendingTransition();
    uint32 UpdateFrame(uint32 guest_stack);
    uint32 ResumePlay();
    uint32 RestoreReplayVitals();
    uint32 camera_distance_target;
    uint16 camera_gate;
    void HandleMenuButtons();
    uint32 SetNamedFlag(GameProgress *game, const uint8 *name, uint32 enabled);
    uint16 camera_coefficients[4];
    uint16 camera_coefficient_padding;
    void ClearCameraCoefficients();
    uint32 camera_cycle_hold;
    void ClearCameraShakeAndCycle();
    uint16 camera_clip_bounds[6];
    void ClearCameraClipBounds();
    void SetCameraClipWord(uint32 index, uint32 value);
    uint16 camera_base_distance;
    uint16 camera_base_pitch;
    uint32 camera_bypass;
    void ClearCameraBaseParameters();
    uint32 camera_input_positive;
    uint32 camera_input_negative;
    uint32 camera_input_override;
    uint32 camera_input_timeout;
    void ClearCameraInputTimers();
    uint32 camera_idle_counter;
    uint32 camera_control_flags;
    void ClearCameraHistory();
    CameraModes camera_modes;
    uint32 movement_camera_yaw;
    uint32 camera_zoom_idx;
    FollowCamera follow_camera;
    CameraSmoothing camera_smoothing;
    uint32 camera_override_active;
    uint16 camera_override_pos[3];
    void ClearCameraOverride();
    uint32 ReadNamedFlag(const uint8 *name, uint32 *val_pointer, uint32 *matched_idx);
    uint32 EvaluateGameStateCommand(ScriptFields fields);
    uint32 UpdateGameFrame(uint32 guest_stack);
    void SetCameraOverridePosition(const uint16 *source);
    void CopyCameraOverridePosition(uint16 *destination) const;
    uint32 adjusted_level_parameter;
    uint32 pause_transition_word;
    PauseSnapshot pause_snapshot;
    uint32 pause_menu_ready;
    uint32 camera_tracking_preference;
    OrbitCameraState orbit_camera;
    uint32 camera_options;
    CameraTuning camera_tuning;
    TimedCamera timed_camera;
    uint32 camera_tracking_mode;
    uint32 camera_heading_override;
    uint32 camera_saved_tracking_mode;
    uint32 camera_horizontal_lock;
    uint32 camera_vertical_lock;
    uint32 camera_turn_scale;
    void ClearCameraOptions();
    uint32 InitializeControllers();
    uint16 camera_target_yaw;
    uint16 camera_target_pitch;
    uint16 camera_cur_yaw;
    uint16 camera_cur_pitch;
    uint32 camera_cur_distance;
    uint16 camera_radius_max;
    uint16 camera_radius_min;
    uint16 camera_height_max;
    uint16 camera_height_min;
    uint16 camera_ox;
    uint16 camera_oy;
    uint16 camera_oz;
    uint16 camera_endpoint_x;
    uint16 camera_endpoint_y;
    uint16 camera_endpoint_z;
    uint16 camera_reverse;
    uint32 PollControllers(uint32 guest_stack);
    void ClearControllerAuxiliary(void);
    uint32 camera_script_tail;
    GamePadSnapshot pad_packets[2];
    GamePadSnapshot pad_snapshot[2];
    void UpdateControllers(uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack);
    uint32 secondary_rng_reset_flag;
    GameReplayInput replay_input;
    uint32 SetLevelAmbientColor(const LevelHeader &level);
    void ApplyHalfAmbientColor(void);
    MappedController mapped_controls[2];
    InactiveController inactive_controls;
    void ClearMappedControls();
    GameControllerRecord raw_controls[2];
    GameControllerRecord scripted_controls[2];
    uint16 pad_prev_raw_buttons[2];
    uint32 pad_prev_buttons[2];
    uint8 pad_type[2];
    uint32 pad_missing_count;
    uint32 pad_auxiliary;
    uint8 replay_active;
    uint8 replay_pending;
    uint8 replay_auxiliary;
    uint8 level_start_flag;
    uint32 timer_disp_row;
    uint32 timer_prev_ticks;
    uint32 WaitForArchiveRead(uint32 request, uint32 guest_stack);
    uint32 level_event_count;
    uint32 transition_count;
    uint32 checkpoint_variant;
    MainState main_state;
    uint32 transition_remaining;
    uint32 transition_duration;
    RGBC transition_tint;
    RGBC transition_fade;
    uint32 paw_coins;
    uint32 bonus_coins;
    uint32 remote_count;
    uint32 level_completion_flags;
    uint32 level_item_count;
    uint32 lives;
    uint16 health_cur;
    uint16 health_maximum;
    uint16 cur_level;
    uint16 prev_level;
    uint16 sequence_level_a;
    uint16 sequence_level_b;
    uint16 saved_pos[4];
    uint16 target_pos[4];
    uint16 session_mode;
    uint16 transition_pending;
    uint16 play_mode_low;
    uint16 play_mode;
    uint16 control_layout;
    uint16 game_mode;

    enum
    {
        reward_level_count = 28
    };

    uint16 level_item_masks[2 * reward_level_count];
    uint8 level_marks[reward_level_count];

    void Initialize();
    uint32 DrawLevelObjectives(uint32 guest_stack);
    uint32 OnVBlank();
    void ClearScriptedControls();
    void ClearRawControls();
    uint32 OnDrawComplete();
    uint32 SelectTransitionSequence();
    uint32 ShowLoadingImage(const uint8 *filename, uint32 guest_stack);
    uint32 RunMainLoop(uint32 guest_stack);
    void StopCallbacksAndClock(void);
    uint32 IntersectLinePlane(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *normal, uint32 plane);
    uint32 FindNearestPoint(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *point);
    void ShutdownGame();
    void ResetLevelEffects(uint32 idle_sound_result);
    uint32 DrawActiveObjects(uint32 order_table, uint32 guest_stack);
    void QueueTextureMoves(uint32 sequence, uint32 time, PacketPage &page, uint32 order_table);
    uint32 ObjectiveCompletionMask(uint32 guest_stack, uint32 &fmt_arg1, uint32 &fmt_arg2);
    uint32 DisplayTimer(uint32 minutes, uint32 seconds, uint32 ticks);
    uint32 DrawHudModel(uint32 x, uint32 y, uint32 model, uint32 scale, uint32 angle, uint32 restore, uint32 guest_stack);
    void SetSecondaryCameraReference(uint32 target);
    void SetCameraGate(uint32 mode);
    uint32 InitializeLevelCamera(const LevelHeader &level, uint32 guest_stack);
    void GetCameraScale(uint16 *scale) const;
    void SetCameraScale(const uint16 *scale);
    void CopyCameraVector(uint16 *destination) const;
    void CopyCameraVectorWithPadding(uint16 *destination) const;
    uint32 SetCameraVector();
    uint32 MovementCameraYaw() const;
    uint32 SelectScriptCameraMode(ScriptFields fields, uint32 guest_stack);
    uint32 ScriptCameraButtons() const;
    uint32 ConfigureManualCamera(ScriptFields fields);
    void InitializeFrameDiagnostics();
    uint32 ApplyCameraControlCommand(ScriptFields fields, uint32 guest_stack);
    uint32 SetCameraTrackingPreference(uint32 enabled, uint32 guest_stack);
    uint32 CameraTrackingEnabled(void);
    uint32 SetCameraBypass(uint32 enabled, uint32 preserved_result);
    uint32 AlignCameraToSurface(const sint16 *direction, const sint16 *reference);
    uint32 CopyCameraAimPosition(sint16 *output) const;
    uint32 CancelCameraSearch();
    uint32 ResolveCameraEndpoint(uint16 *position, uint16 *angles, const uint16 *camera, const uint16 *pivot, const sint16 *owner_angles, uint32 align_to_owner, uint32 guest_stack);
    uint32 ActivateTimedCameraFlags();
    void ResetCameraTransition();
    uint32 InitializeCameraTransition();
    uint32 ComputeCameraPosition(uint16 *output, const uint16 *position);
    uint32 ComputeCameraRotation(uint16 *output, const uint16 *state, const uint16 *position);
    uint32 UpdateCameraPoseDirection(uint16 *state, uint16 *rotation, const uint16 *position);
    uint32 UpdateCameraTransitionPose(CameraPose &pose, const uint16 *position);
    uint32 AdvanceCameraTransition();
    uint32 ApplyCameraTransition();
    uint32 HasCameraTransition();
    uint32 ConfigureCameraTransition(ScriptFields fields, uint32 guest_stack);
    uint32 HandleCameraTransitionEvent(uint32 event, const CameraEventPayload &data);
    uint32 ActivateCameraOverride();
    uint32 PrintCameraDiagnostic() const;
    uint32 CameraTransitionActive();
    uint32 ConfigureDefaultCamera(ScriptFields fields, uint32 guest_stack);
    uint32 ApplyFollowCameraCommand(ScriptFields fields, uint32 guest_stack);
    uint32 SetCameraCeilingOverride(uint32 enabled, uint32 value);
    uint32 UpdateCameraHeightOffset(const uint16 *state);
    uint32 ApplyCameraPose(const CameraPose &pose, bool has_angle_padding = false);
    uint32 DrawSaveMenuBackdrop();
    uint32 ResetTitleProgress();
    uint32 FindRewardResource(void);
    ObjectSlot *SpawnLevelReward(uint32 model, uint32 guest_stack);
    uint32 CheckRewardUnlocks(GameProgress *game, uint32 prev_count, uint32 previous_flags, uint32 guest_stack);
    ObjectSlot *AwardLevelPickup(GameProgress *game, uint32 guest_stack);
    uint32 ReadResultsChoice();
    uint8 ReadLevelMark(uint32 index) const;
    void WriteLevelMark(uint32 index, uint32 value);
    uint32 ReadLevelMarkWord(uint32 index) const;
    void WriteLevelMarkWord(uint32 index, uint32 value);
    void ResetLevelMarks();
    bool FindPropertyValue(uint32 commands, const uint8 *name, uint32 *value = 0, const uint8 **res_name = 0);
    void FlushConsole();
    uint16 &LevelItemMask(uint32 region, uint32 level);
    uint16 ReadScriptCoinMask() const;
    uint32 ReadLevelItemWord(uint32 region, uint32 index) const;
    void WriteLevelItemWord(uint32 region, uint32 index, uint32 value);
    void ResetLevelItemMasks();
};

extern GameProgress game_progress;

#endif
