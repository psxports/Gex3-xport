#ifndef COLLISION_STATE_H
#define COLLISION_STATE_H

#include "psx.h"

struct G3CategoryObjects;

struct CollisionVector
{
    uint32 x;
    uint32 y;
    uint32 z;
};

struct CollisionContact
{
    CollisionVector delta;
    uint32 kind;
    uint32 group;
    uint32 edge;
    uint32 face;
};

struct BoxIntersectionResults
{
    uint8 *first_point;
    uint8 *first_normal;
    uint8 *second_point;
    uint8 *second_normal;
    uint32 first_time;
    uint32 second_time;
};

class CollisionState
{
public:
    typedef uint32 (CollisionState::*BoxPlaneCheck)(const uint16 *point, const uint8 *box);
    SVECTOR contact_point;
    uint32 contact_matrix;
    uint32 multiple_groups;
    uint32 count;
    CollisionContact contacts[20];

    uint32 bucket_indices[96];
    uint32 plane_test_mode;
    void InitializeBucketIndices();
    uint32 CheckObjectPair(uint32 first, uint32 second, uint32 guest_stack);
    void CheckCategoryPairs(uint32 first, G3CategoryObjects second, uint32 frame);
    void CheckObjectTerrain(uint32 object, uint32 level, uint32 guest_stack);
    void ProcessTerrainObjects(uint32 pool, uint32 level, uint32 guest_stack);
    uint32 QueryObjectsAndLevel(uint32 context, uint32 game, uint32 mask, uint32 guest_stack);
    void ProcessObjectPairs(uint32 pool, uint32 guest_stack);
    uint32 QueryObjectBuckets(uint32 request, uint32 game, uint32 guest_stack);
    uint32 QueryObject(uint32 request, uint32 object, uint32 guest_stack);
    uint32 QueryObjectGeometry(uint32 request, uint32 object, uint32 guest_stack);
    uint32 QueryLevel(uint8 *context, uint8 *current, const uint8 *previous, uint32 level, uint32 flags, uint32 argument3, uint32 guest_stack);
    uint32 VectorLength(uint32 x, uint32 y, uint32 z);
    uint32 QueryPlaneIntersection(uint8 *current, const uint8 *previous, uint32 geometry, uint32 output, uint8 *detail_output, uint32 flags, uint32 guest_stack);
    uint32 ProjectPointToPlane(uint8 *output, const uint8 *normal, uint32 distance, const uint8 *matrix);
    uint32 PointInsideTriangle(const uint8 *first, const uint8 *second, const uint8 *third, const uint8 *point, const uint8 *normal, uint32 guest_stack);
    uint32 DecodeNormal(uint32 index, uint32 normals, uint8 *output);
    uint32 ResolveBoxSphere(const uint8 *box, uint8 *point, const uint8 *previous, uint8 *normal, uint32 owner, uint32 guest_stack);
    uint32 ClampPointToBox(uint16 *output, const uint8 *box, uint8 *point);
    uint32 SphereNormalFromCenter(uint8 *point, const uint16 *center, uint16 *normal);
    uint32 TraceBox(uint8 *point, uint8 *normal, uint8 *alternate_point, uint8 *alternate_normal, const uint8 *end, const uint8 *start, const uint8 *box);
    void CheckBoxPlane(sint32 start_coordinate, sint32 delta, sint32 plane, const uint8 *start, const uint32 *differences, const uint8 *box, BoxPlaneCheck callback, const uint16 *normal, BoxIntersectionResults *results);
    uint32 RecordBoxHit(const uint16 *point, const uint16 *normal, uint32 time, uint8 *first_point, uint8 *first_normal, uint32 *first_time, uint8 *second_point, uint8 *second_normal, uint32 *second_time);
    uint32 BoxContainsYZ(const uint16 *point, const uint8 *box);
    uint32 BoxContainsXZ(const uint16 *point, const uint8 *box);
    uint32 BoxContainsXY(const uint16 *point, const uint8 *box);
    uint32 TraceBoxArray(uint8 *end, const uint8 *start, const uint8 *box_header, uint8 *normal);
    uint32 TraceFaceArray(uint8 *end, const uint8 *start, const uint8 *face_header, uint32 model, uint8 *normal, uint32 guest_stack);
    uint32 QueryObjectPrimitives(uint32 context, uint32 object, uint32 guest_stack);
    uint32 CollideObjectPair(uint32 first, uint32 second, uint32 phase, uint32 guest_stack);
    void Initialize();
    void ResetContacts();
    uint32 Query(uint8 *output, uint8 *context, uint8 *position, const uint8 *previous, uint32 argument2, uint32 argument3, uint32 mask, uint32 flags, uint32 guest_stack);
    uint32 AddContact(uint32 object, uint32 game, uint32 message, uint32 contact, uint32 guest_stack);
    void Resolve(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 guest_stack);
    uint32 ResolveNonPlanar(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 argument3, uint32 guest_stack);
    uint32 ResolvePlanar(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 argument3, uint32 guest_stack);
    uint32 FindMatchingEdge(uint32 index, uint32 edge, uint32 count, uint32 guest_stack);
    uint32 DirectionsClose(const CollisionVector &first, const CollisionVector &second, uint32 angle, uint32 guest_stack);
    uint32 FindUniqueVertex(uint32 first, uint32 second);
    uint32 CompareFaces(uint32 first, uint32 second, uint32 guest_stack);
    uint32 ComputeCorrection(const CollisionVector &position, uint32 radius, uint32 face, CollisionVector &output, uint32 guest_stack);
    uint32 ResolveIteratively(CollisionVector &position, uint32 count, uint32 radius, uint32 guest_stack);
    uint32 ResolveIteration(CollisionVector &position, uint32 count, uint32 radius, uint32 guest_stack);
};

extern CollisionState collision_state;

#endif
