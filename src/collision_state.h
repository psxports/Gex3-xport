#ifndef COLLISION_STATE_H
#define COLLISION_STATE_H

class GameProgress;

#include <stddef.h>

#include "game_vectors.h"
#include "psx.h"

struct TerrainHeader;
struct CollisionNormals;
struct CollisionMesh;
struct LevelCollisionFace;
struct CollisionBox;
struct CategoryObjects;
struct ObjectPool;
struct CollisionArray;
struct LevelModel;

struct ObjectSlot;

struct PackedObjectIdentity;

struct CollisionQuery
{
    void DeliverShooterImpact(PackedObjectIdentity shooter, GameProgress *game, uint32 guest_stack) const;

    uint32 kind;
    uint32 primitive;
    ObjectSlot *target;
    Vector3sAux normal;
    sint16 *point;
    const sint16 *origin;
    Vector3sAux local_point;
    uint32 flags;
    ObjectSlot *source;
};

struct CollisionGeometry
{
    uint32 face;
    uint32 ns;
    uint32 vertices;
};

typedef char CollisionGeometrySize[sizeof(CollisionGeometry) == 12 ? 1 : -1];

// shared scratch and motion fields retain a single object word
struct PackedObjectIdentity
{
    uint32 identity;

    static PackedObjectIdentity From(const ObjectSlot *slot);
    bool Matches(const ObjectSlot *slot) const;

    bool Empty() const
    {
        return identity == 0;
    }

    ObjectSlot &RequireSlot() const;
};

typedef char PackedObjectIdentitySize[sizeof(PackedObjectIdentity) == 4 ? 1 : -1];
typedef PackedObjectIdentity ContactParticipant;

struct ContactClasses
{
    uint8 recipient;
    uint8 other;
};

// borrowed callback packet, also used in place by the reverse contact
struct ContactPacket
{
    uint32 flags;
    sint16 kind;
    sint16 other_kind;
    uint32 primitive;
    uint32 other_prim;
    ContactParticipant recipient;
    ContactParticipant other;
    SVECTOR point;
    SVECTOR projected;
    SVECTOR delta;

    enum TerrainResponse
    {
        AlwaysSeparate,
        CheckMaterial
    };

    bool RequiresSeparation(TerrainResponse terrain) const;
    bool AllowsDamage() const;
    uint32 ResolveNormal(sint16 *output);
    uint32 Classify(ContactClasses &classes) const;
    uint32 IsPlayerAttack() const;
    static bool IsAttackPrimitive(sint32 shape, uint32 address);
    static uint8 PrimitiveClass(sint16 shape, uint32 address, uint8 fallback);

    uint32 Kinds() const
    {
        return (uint16)kind | ((uint32)(uint16)other_kind << 16);
    }
};

typedef char ContactPacketSize[sizeof(ContactPacket) == 48 ? 1 : -1];
typedef char ContactPacketKindsOffset[offsetof(ContactPacket, kind) == 4 && offsetof(ContactPacket, other_kind) == 6 ? 1 : -1];
typedef char ContactPacketPrimitiveOffset[offsetof(ContactPacket, primitive) == 8 ? 1 : -1];
typedef char ContactPacketOtherOffset[offsetof(ContactPacket, recipient) == 0x10 && offsetof(ContactPacket, other) == 0x14 ? 1 : -1];
typedef char ContactPacketPointOffset[offsetof(ContactPacket, point) == 0x18 ? 1 : -1];
typedef char ContactPacketProjectedOffset[offsetof(ContactPacket, projected) == 0x20 ? 1 : -1];
typedef char ContactPacketDeltaOffset[offsetof(ContactPacket, delta) == 0x28 ? 1 : -1];

// these four words overlap the collision scratch workspace
struct TerrainContactWords
{
    uint32 id;
    uint32 seg;
    PackedObjectIdentity object_token;
    uint32 primitive;
};

typedef char TerrainContactLayout[sizeof(TerrainContactWords) == 16 && offsetof(TerrainContactWords, object_token) == 8 ? 1 : -1];

struct SweepSphere
{
    Vector3s center;
    uint16 radius;
};

// projection loads five GTE words starting at the sphere
struct SweepProjection
{
    SweepSphere sphere;
    uint32 trailing[3];
};

typedef char SweepProjectionSize[sizeof(SweepProjection) == 20 && offsetof(SweepProjection, trailing) == 8 ? 1 : -1];

typedef uint32 (*SweepHandler)(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack);

struct ObjectEventHandler;

// the event points to a snapshot owned by the synchronous query
struct TerrainContactHandler
{
    SweepHandler sweep;
    const ObjectEventHandler *event;
    bool collect;
};

struct SweepWorkspace;

struct ObjectSweep
{
    SweepProjection projection;
    Vector3s previous;
    ObjectSlot *source;
    uint32 src_prim;
    SweepHandler handler;

    void DispatchContact(SweepWorkspace &work, const ObjectSlot &other, uint32 primitive, uint32 kind, uint32 guest_stack) const;
};

struct TerrainSweep
{
    static const uint32 collect_terrain = 0x80060074;
    uint32 current;
    uint32 previous;
    uint32 callback_token;
    TerrainContactWords contact;
};

struct TerrainWorkspace
{
    uint32 current[4];
    uint32 previous[4];
    Vector3sAux start;
    TerrainSweep sweep;
    uint32 reserved_44[11];
    SweepProjection projection;
};

typedef char TerrainSweepOffset[offsetof(TerrainWorkspace, sweep) == 0x28 ? 1 : -1];
typedef char TerrainSphereOffset[offsetof(TerrainWorkspace, projection) == 0x70 ? 1 : -1];
typedef char SweepSphereSize[sizeof(SweepSphere) == 8 ? 1 : -1];
typedef char TerrainSweepSize[sizeof(TerrainSweep) == 28 && offsetof(TerrainSweep, callback_token) == 8 && offsetof(TerrainSweep, contact) == 12 ? 1 : -1];

// shared scratch stays live across both contact callbacks
struct PairWorkspace
{
    MATRIX inverse;
    MATRIX prev_inverse;
    Vector3sAux saved;
    uint32 difference[3];
    uint32 correction[3];
    uint32 transformed[3];
    uint32 local[3];
    uint32 prev_local[3];
    Vector3sAux local_delta;
    SweepSphere sphere;
    Vector3sAux start;
    Vector3sAux sphere_center0;
    Vector3sAux sphere_center1;
    Vector3sAux prev_center;
    uint32 reserved_b4[2];
    ContactPacket outgoing;
    uint32 detail;
    uint32 reserved_f0;
    CollisionGeometry geometry;
};

typedef char PairSphereCenter0Offset[offsetof(PairWorkspace, sphere_center0) == 0x9c ? 1 : -1];
typedef char PairStartOffset[offsetof(PairWorkspace, start) == 0x94 ? 1 : -1];
typedef char PairSphereOffset[offsetof(PairWorkspace, sphere) == 0x8c ? 1 : -1];
typedef char PairPacketOffset[offsetof(PairWorkspace, outgoing) == 0xbc ? 1 : -1];
typedef char PairGeometryOffset[offsetof(PairWorkspace, geometry) == 0xf4 ? 1 : -1];

// scratch at 1f8000b8 is shared with plane queries and contact callbacks
struct SweepWorkspace
{
    MATRIX inverse;
    Vector3sAux saved;
    uint32 current[3];
    uint32 previous[3];
    uint32 correction[3];
    uint32 difference[3];
    Vector3sAux start;
    SVECTOR local_delta;
    SVECTOR world_delta;
    uint32 gte_flags;
    SweepSphere sphere;
    ContactPacket outgoing;
    uint32 detail;
    uint32 reserved_b0;
    CollisionGeometry geometry;
};

typedef char SweepSphereOffset[offsetof(SweepWorkspace, sphere) == 0x74 ? 1 : -1];
typedef char SweepStartOffset[offsetof(SweepWorkspace, start) == 0x58 ? 1 : -1];
typedef char SweepPacketOffset[offsetof(SweepWorkspace, outgoing) == 0x7c ? 1 : -1];
typedef char SweepGeometryOffset[offsetof(SweepWorkspace, geometry) == 0xb4 ? 1 : -1];

struct ObjectTraceScratch
{
    MATRIX inverse;
    MATRIX rotation;
    uint32 t_start[3];
    sint32 local_n[3];
    sint32 world_n[3];
    uint32 difference[3];
    uint32 t_end[3];
    Vector3sAux start;
    Vector3sAux end;
    Vector3sAux nearest;
    uint32 flags;
};

typedef char ObjectTraceRotationOffset[offsetof(ObjectTraceScratch, rotation) == 0x20 ? 1 : -1];
typedef char ObjectTraceNormalOffset[offsetof(ObjectTraceScratch, local_n) == 0x4c ? 1 : -1];
typedef char ObjectTraceDifferenceOffset[offsetof(ObjectTraceScratch, difference) == 0x64 ? 1 : -1];
typedef char ObjectTraceEndOffset[offsetof(ObjectTraceScratch, end) == 0x84 ? 1 : -1];
typedef char ObjectTraceFlagsOffset[offsetof(ObjectTraceScratch, flags) == 0x94 ? 1 : -1];
typedef char ObjectTraceSize[sizeof(ObjectTraceScratch) == 0x98 ? 1 : -1];

struct PlaneIntersectionScratch
{
    Vector3sAux normal;
    uint32 reserved_5c;
    MATRIX basis;
    sint32 end_distance;
    sint32 start_distance;
    uint32 plane;
    uint32 reserved_8c;
    uint32 correction[3];
};

typedef char PlaneBasisOffset[offsetof(PlaneIntersectionScratch, basis) == 0xc ? 1 : -1];
typedef char PlaneDistanceOffset[offsetof(PlaneIntersectionScratch, end_distance) == 0x2c ? 1 : -1];
typedef char PlaneCorrectionOffset[offsetof(PlaneIntersectionScratch, correction) == 0x3c ? 1 : -1];
typedef char PlaneScratchSize[sizeof(PlaneIntersectionScratch) == 0x48 ? 1 : -1];

struct FaceTraceScratch
{
    MATRIX basis;
    Vector3sAux normal;
    sint32 end_distance;
    sint32 start_distance;
    uint32 plane;
    uint16 point[4];

    void SetBasis(const sint16 *end, const sint16 *start, const Vector3s &vertex);
};

typedef char FaceTraceNormalOffset[offsetof(FaceTraceScratch, normal) == 0x20 ? 1 : -1];
typedef char FaceTracePointOffset[offsetof(FaceTraceScratch, point) == 0x34 ? 1 : -1];

// terrain callbacks can reuse the same storage during traversal
union CollisionWorkspace
{
    struct
    {
        uint32 reserved[0x40 / 4];
        FaceTraceScratch work;
    } face;

    struct
    {
        uint32 reserved[0x54 / 4];
        PlaneIntersectionScratch work;
    } plane;

    struct
    {
        uint32 reserved[0xa0 / 4];
        ObjectTraceScratch work;
    } object;

    struct
    {
        uint32 reserved[0xb8 / 4];
        SweepWorkspace work;
    } sweep;

    struct
    {
        uint32 reserved[0xc8 / 4];
        PairWorkspace work;
    } pair;

    struct
    {
        uint32 reserved[0x108 / 4];
        ContactPacket outgoing;
        uint32 reserved_138[2];
        CollisionGeometry geometry;
    } level;

    struct
    {
        uint32 reserved[0x148 / 4];
        TerrainWorkspace work;
    } terrain;

    struct
    {
        uint32 reserved[0xa0 / 4];
        uint32 nodes[(0x400 - 0xa0) / 4];
    } trace_stack;

    struct
    {
        uint32 reserved[0x2d0 / 4];
        uint32 nodes[(0x400 - 0x2d0) / 4];
    } sweep_stack;
};

typedef char CollisionWorkspaceLayout[sizeof(CollisionWorkspace) == 0x400 && offsetof(CollisionWorkspace, face.work.normal) == 0x60 && offsetof(CollisionWorkspace, plane.work) == 0x54 && offsetof(CollisionWorkspace, object.work) == 0xa0 && offsetof(CollisionWorkspace, sweep.work.outgoing) == 0x134 && offsetof(CollisionWorkspace, pair.work.outgoing) == 0x184 && offsetof(CollisionWorkspace, level.outgoing) == 0x108 && offsetof(CollisionWorkspace, level.geometry) == 0x140 && offsetof(CollisionWorkspace, terrain.work.projection) == 0x1b8 && offsetof(CollisionWorkspace, trace_stack.nodes) == 0xa0 && offsetof(CollisionWorkspace, sweep_stack.nodes) == 0x2d0 ? 1 : -1];

struct CollisionVector
{
    uint32 Length() const;

    uint32 x;
    uint32 y;
    uint32 z;

    static CollisionVector ContactImpulse(const sint16 (&origin)[3], const sint16 (&target)[3], sint16 mag);
    void ScaleKnockback();
};

// the event borrows its contact separately from these five words
struct DamagePacket
{
    void InitializeDebugMonsterHit();
    void InitializeMonsterHit();

    uint32 damage;
    CollisionVector impulse;
    sint16 kind;
    uint16 flags;
};

typedef char DamagePacketSize[sizeof(DamagePacket) == 20 ? 1 : -1];
typedef char DamageKindOffset[offsetof(DamagePacket, kind) == 16 ? 1 : -1];
typedef char DamageFlagsOffset[offsetof(DamagePacket, flags) == 18 ? 1 : -1];

struct CollisionContact
{
    CollisionVector delta;
    uint32 kind;
    uint32 grp;
    uint32 edge;
    const LevelCollisionFace *face;

    const LevelCollisionFace &Face() const;
};

struct BoxHits
{
    uint16 point[4];
    uint16 alternate_point[4];
    uint16 normal[4];
    uint16 alternate_n[4];
};

typedef char BoxHitsLayout[sizeof(BoxHits) == 32 && offsetof(BoxHits, normal) == 16 ? 1 : -1];

struct BoxIntersectionResults
{
    BoxHits &hits;
    uint32 first_time;
    uint32 second_time;
};

class CollisionState
{
public:
    uint32 DebugMonsterSightClear(const sint16 *start, const sint16 *end, uint32 guest_stack);
    uint32 TraceDebugMonsterSweep(SweepProjection &projection, const sint16 *previous, uint32 guest_stack);
    uint32 MonsterSightClear(const sint16 *start, const sint16 *end, uint32 guest_stack);
    uint32 TraceMonsterSweep(SweepProjection &projection, const sint16 *previous, uint32 guest_stack);

    typedef uint32 (CollisionState::*BoxPlaneCheck)(const uint16 *point, const CollisionBox &box);
    SVECTOR contact_point;
    const MATRIX *contact_matrix;
    uint32 multiple_grps;
    uint32 count;
    CollisionContact contacts[20];

    static const uint8 bucket_indices[96];
    uint32 plane_test_mode;
    void UpdateGroundContacts(uint32 guest_stack);
    uint32 IsCameraArcClear(const uint16 *origin, uint32 start_angle, uint32 target_angle, uint32 start_radius, uint32 target_radius, uint32 height, uint32 guest_stack);
    void CheckCategoryPairs(ObjectSlot &object, CategoryObjects candidates, uint32 frame);
    uint32 QueryObjectPrimitives(ObjectSweep &context, ObjectSlot &object, uint32 guest_stack);
    uint32 CollideObjectPair(ObjectSlot &object0, ObjectSlot &object1, uint32 phase, uint32 guest_stack);
    uint32 CheckObjectPair(ObjectSlot &object0, ObjectSlot *candidate, uint32 guest_stack);
    void ProcessObjectPairs(const ObjectPool &pool, uint32 guest_stack);
    uint32 ResolveBoxSphere(const CollisionBox &box, SweepSphere &sphere, const sint16 *previous, SVECTOR &normal, const ObjectSlot *owner);
    uint32 ClampPointToBox(uint16 *output, const CollisionBox &box, const sint16 *point);
    uint32 SphereNormalFromCenter(SweepSphere &sphere, const uint16 *center, uint16 *normal);
    void CheckObjectTerrain(ObjectSlot *object, uint32 level, uint32 guest_stack);
    void ProcessTerrainObjects(const ObjectPool &pool, uint32 level, uint32 guest_stack);
    static uint32 PointInsideProjectedTriangle(const uint16 *triangle, sint32 x, sint32 y);
    uint32 PointInsideTriangle(const Vector3s &vertex0, const Vector3s &vertex1, const Vector3s &vertex2, const uint16 *point, const sint16 *normal);
    uint32 DecodeNormal(uint32 index, const CollisionNormals &ns, sint16 *output);
    static uint32 IntersectSegmentPlane(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *normal, uint32 plane);
    uint32 RecordBoxHit(const uint16 *point, const uint16 *normal, uint32 time, BoxIntersectionResults &results);
    uint32 BoxContainsYZ(const uint16 *point, const CollisionBox &box);
    uint32 BoxContainsXZ(const uint16 *point, const CollisionBox &box);
    uint32 BoxContainsXY(const uint16 *point, const CollisionBox &box);
    void CheckBoxPlane(sint32 start_coordinate, sint32 delta, sint32 plane, const sint16 *start, const uint32 *differences, const CollisionBox &box, BoxPlaneCheck callback, const uint16 *normal, BoxIntersectionResults &results);
    uint32 TraceBox(BoxHits &hits, const sint16 *end, const sint16 *start, const CollisionBox &box);
    static uint32 NearestPointOnSegment(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *point);
    uint32 SweepObjectAndTerrain(ObjectSweep &context, uint32 guest_stack);
    uint32 QueryObjectsAndLevel(ObjectSweep &context, GameProgress *game, uint32 mask, uint32 guest_stack);
    void ResetContacts();
    uint32 AddContact(ObjectSlot *object, const ContactPacket &contact, uint32 guest_stack);
    uint32 FindMatchingEdge(uint32 index, uint32 edge, uint32 count);
    uint32 FindUniqueVertex(const LevelCollisionFace &face, const LevelCollisionFace &other_face);
    uint32 CompareFaces(const LevelCollisionFace &a, const LevelCollisionFace &b);
    uint32 ComputeCorrection(const CollisionVector &position, uint32 radius, const LevelCollisionFace &triangle, CollisionVector &output);
    uint32 ResolveIteration(CollisionVector &position, uint32 count, uint32 radius);
    uint32 ResolveIteratively(CollisionVector &position, uint32 count, uint32 radius);
    uint32 ResolvePlanar(CollisionVector &output, const CollisionVector &position, uint32 radius);
    uint32 DirectionsClose(const CollisionVector &dir0, const CollisionVector &dir1, uint32 angle);
    uint32 ResolveNonPlanar(CollisionVector &output, const CollisionVector &position, uint32 radius);
    void Resolve(CollisionVector &output, const CollisionVector &position, uint32 radius);
    uint32 ResolveTerrainSweep(ObjectSlot *source, uint16 *output, TerrainSweep &sweep, SweepProjection &projection, const sint16 *previous, uint32 mask, uint32 flags, uint32 guest_stack);
    uint32 QueryCameraTerrain(uint16 (&output)[3], const uint16 (&position)[3], const uint16 (&target)[3], uint32 radius, uint32 mask, uint32 guest_stack);
    uint32 QueryObjectGeometry(CollisionQuery &query, ObjectSlot &slot);
    void Initialize();
    uint32 QueryObject(CollisionQuery &query, ObjectSlot &slot);
    uint32 QueryObjectBuckets(CollisionQuery &query, GameProgress *game, uint32 guest_stack);
    uint32 TraceFaceArray(sint16 *end, const sint16 *start, const CollisionArray &face_header, const LevelModel &model, SVECTOR &normal);
    uint32 TraceBoxArray(sint16 *end, const sint16 *start, const CollisionArray &box_header, const CollisionBox *box_recs, SVECTOR &normal);
    uint32 TerrainTraceMask(ObjectSlot *object);
    uint32 TraceObjectTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], ObjectSlot *object, uint32 guest_stack);
    uint32 TraceCameraTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], ObjectSlot *object, uint32 guest_stack);
    uint32 TraceTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], uint32 direction, ObjectSlot *object, uint32 face_mask, uint32 guest_stack);
    uint32 VectorLength(uint32 x, uint32 y, uint32 z);
    uint32 QueryPlaneIntersection(SweepSphere &current, const uint32 (&trailing)[3], const sint16 *previous, const LevelCollisionFace &face, const CollisionMesh &mesh, SVECTOR &output, uint32 &detail, uint32 flags);
    uint32 QueryObjectPlane(SweepSphere &current, const uint32 (&trailing)[3], const sint16 *previous, const CollisionGeometry &geometry, const LevelModel &model, SVECTOR &output);
    uint32 ProjectPointToPlane(uint16 *output, const sint16 *normal, uint32 distance, const SweepSphere &sphere, const uint32 (&trailing)[3]);
    uint32 QueryTerrainContact(ObjectSlot &source, TerrainWorkspace &work, const ObjectEventHandler &callback, uint32 level, uint32 guest_stack);
    // callbacks can overwrite the sphere id in scratch during traversal
    uint32 QueryLevel(ObjectSlot *source, const uint32 &sphere_id, uint32 original_prim_val, SweepProjection &projection, const sint16 *previous, const TerrainHeader &terrain, uint32 flags, uint32 options, uint32 guest_stack, TerrainContactHandler response = TerrainContactHandler());
};

extern CollisionState col_state;

#endif
