#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

uint32 PlayerLifecycle::CollectSweepContact(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006f2bc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    ContactPacket outgoing = {};
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    sint32 type = (sint32)event_packet.other_kind;
    ContactParticipant linked = event_packet.other;
    if (type != 1)
        return 1;
    ObjectSlot &linked_recipient = linked.RequireSlot();
    uint32 owner = linked_recipient.state.render.resource;
    const uint8 *name = level_res.Name(level_res.Resource(owner)->behavior_name);
    if (memcmp(name, "collect_", 8) != 0)
        return 1;
    ContactParticipant player = ContactParticipant::From(&player_lifecycle.default_slot);
    ContactDelivery delivery(linked_recipient, outgoing);
    outgoing.other = player;
    ObjectEventHandler target = linked_recipient.state.render.event_handler;
    target.Invoke(&linked_recipient, game, 3, outgoing, frame);
    return 1;
}

static void LoadCollisionMatrix(MATRIX *matrix, bool translation)
{
    SetRotMatrix(matrix);
    if (translation)
        SetTransMatrix(matrix);
}

static void TransformCollisionVector(const sint16 *vector, uint32 opcode)
{
    xport_gte_write_data(0, (uint16)vector[0] | (uint32)(uint16)vector[1] << 16);
    xport_gte_write_data(1, (uint16)vector[2]);
    xport_gte_execute(opcode);
}

static bool PairKindsMatch(ObjectSlot &object0, ObjectSlot &object1, uint8 kind0, uint8 kind1, bool box)
{
    if ((object0.state.render.event_flags & 0x08000000) != 0)
    {
        uint32 kind = kind0;
        if (kind - 6 < 4)
        {
            kind = kind1;
            if (kind == 9 || kind - 3 < 3)
                return true;
        }
    }
    if ((object1.state.render.event_flags & 0x08000000) != 0)
    {
        uint32 kind = kind1;
        if (kind - 6 < 4)
        {
            kind = kind0;
            if (kind == 9 || kind - 3 < 3)
                return true;
        }
    }
    uint32 left = box ? kind1 : kind0;
    uint32 right = box ? kind0 : kind1;
    uint32 kind = left;
    if (kind == 9 || kind - 3 < 3)
    {
        kind = right;
        if (kind == 9 || kind - 3 < 3)
            return true;
    }
    kind = left;
    if (kind == 9 || kind - 3 < 3)
    {
        if (right < 3)
            return true;
    }
    if (left < 3)
    {
        kind = right;
        if (kind == 9 || kind - 3 < 3)
            return true;
    }
    return false;
}

void ObjectSweep::DispatchContact(SweepWorkspace &work, const ObjectSlot &other, uint32 primitive, uint32 kind, uint32 guest_stack) const
{
    if (!handler || !source)
        return;
    ContactPacket &outgoing = work.outgoing;
    outgoing.kind = 1;
    outgoing.other_kind = (sint16)kind;
    outgoing.other_prim = primitive;
    outgoing.primitive = src_prim;
    outgoing.other = ContactParticipant::From(&other);
    outgoing.delta.vy = work.world_delta.vy;
    outgoing.delta.vz = work.world_delta.vz;
    outgoing.delta.vx = work.world_delta.vx;
    outgoing.recipient = ContactParticipant::From(source);
    source->contact.Publish(outgoing);
    handler(source, &game_progress, guest_stack);
}

uint32 CollisionState::QueryObjectPrimitives(ObjectSweep &context, ObjectSlot &object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005c1a8, "SLUS_008.06");
    ObjectRenderState &actor = object.state.render;
    uint32 frame = guest_stack - 0x60;
    SweepWorkspace &work = geometry_workspace.col.sweep.work;
    CollisionGeometry &query = work.geometry;
    uint32 model = actor.resource;
    sint32 index = actor.model_idx;
    uint32 flags = actor.event_flags;
    uint32 geometry = level_res.Resource(model)->ModelEntry((uint32)index);
    uint32 sphere_mask = 0;
    uint32 face_mask = 0;
    uint32 box_mask = 0;
    if ((flags & 0x20000000) != 0)
    {
        sphere_mask = object.state.behavior.masked.masks.spheres;
        face_mask = object.state.behavior.masked.masks.faces;
        box_mask = object.state.behavior.masked.masks.boxes;
    }
    if (actor.matrices.Empty())
        return 0;
    uint32 value = level_res.Model(geometry).col_ns;
    query.ns = value;
    value = level_res.Model(geometry).vertices;
    query.vertices = value;
    SegmentMatrixSlot matrix = actor.matrices;
    sint32 count = level_res.Model(geometry).seg_count;
    uint32 rec = level_res.Model(geometry).segs;
    uint32 end = rec + (((uint32)count * 3) << 3);
    uint32 hit = 0;
    while (rec < end)
    {
        uint32 prims = level_res.Segment(rec).col;
        if (prims != 0)
        {
            const SegmentCollision &shapes = level_res.Collision(prims);
            MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrix);
            InvertTransform(work.inverse, transform);
            LoadCollisionMatrix(&work.inverse, true);
            TransformCollisionVector(context.projection.sphere.center.component, 0x480012);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.current[axis] = xport_gte_read_data(25 + axis);
            }
            work.gte_flags = xport_gte_read_control(31);
            TransformCollisionVector(context.previous.component, 0x480012);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.previous[axis] = xport_gte_read_data(25 + axis);
            }
            work.gte_flags = xport_gte_read_control(31);
            uint32 halves[6];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                halves[axis] = (uint16)work.previous[axis];
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                halves[axis + 3] = (uint16)work.current[axis];
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.start.component[axis] = (sint16)(halves[axis]);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.sphere.center.component[axis] = (sint16)(halves[axis + 3]);
            }
            value = context.projection.sphere.radius;
            work.sphere.radius = (uint16)value;
            uint32 center_x, center_y, center_z;
            uint32 spheres = shapes.spheres.count;
            if (spheres != 0 && (sphere_mask & 1) == 0)
            {
                const uint32 sphere_base = shapes.spheres.records;
                const CollisionSphere *sphere_recs = level_res.CollisionSpheres(shapes.spheres);
                for (uint32 sphere_idx = 0; sphere_idx < spheres; ++sphere_idx)
                {
                    uint32 sphere = sphere_base + sphere_idx * (uint32)sizeof(CollisionSphere);
                    const CollisionSphere &ball = sphere_recs[sphere_idx];
                    uint32 differences[3];
                    uint32 sqs = 0;
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        sint32 center = work.sphere.center.component[axis];
                        sint32 coord = ball.center.component[axis];
                        differences[axis] = (uint32)(center - coord);
                        if (axis < 2)
                            work.difference[axis] = differences[axis];
                        sqs += differences[axis] * differences[axis];
                    }
                    uint32 radius = (uint16)work.sphere.radius;
                    work.difference[2] = differences[2];
                    uint32 other_radius = ball.radius;
                    radius += other_radius;
                    if ((sint32)sqs < (sint32)(radius * radius))
                    {
                        uint32 sorted[3];
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            sorted[axis] = (sint32)differences[axis] < 0 ? 0 - differences[axis] : differences[axis];
                        }
                        if (sorted[0] > sorted[1])
                        {
                            uint32 swap = sorted[0];
                            sorted[0] = sorted[1];
                            sorted[1] = swap;
                        }
                        if (sorted[1] > sorted[2])
                        {
                            uint32 swap = sorted[1];
                            sorted[1] = sorted[2];
                            sorted[2] = swap;
                        }
                        if (sorted[0] > sorted[1])
                        {
                            uint32 swap = sorted[0];
                            sorted[0] = sorted[1];
                            sorted[1] = swap;
                        }
                        uint32 weighted = sorted[2] * 30 + sorted[1] * 12 + sorted[0] * 9;
                        if (weighted != 0)
                        {
                            uint32 avg = (uint32)((sint32)weighted >> 5);
                            uint32 correction[3];
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                uint32 size = ball.radius;
                                uint32 query_radius = (uint16)work.sphere.radius;
                                uint32 component = work.difference[axis];
                                uint32 product = component * (size + query_radius - avg);
                                work.difference[axis] = product;
                                uint32 numerator = product << 5;
                                correction[axis] = (uint32)((sint64)(sint32)numerator / (sint32)weighted);
                            }
                            work.local_delta.vx = (sint16)(correction[0]);
                            work.local_delta.vy = (sint16)(correction[1]);
                            work.local_delta.vz = (sint16)(correction[2]);
                            ApplyMatrixSV(&transform, &work.local_delta, &work.world_delta);
                            value = (uint16)ball.center.xyz.x;
                            this->contact_point.vx = (sint16)value;
                            value = (uint16)ball.center.xyz.y;
                            this->contact_point.vy = (sint16)value;
                            value = (uint16)ball.center.xyz.z;
                            this->contact_point.vz = (sint16)value;
                            this->contact_matrix = game_progress.frame_buffers.MatrixSpan(matrix);
                            hit = 1;
                            context.DispatchContact(work, object, sphere, 1, frame);
                        }
                    }
                }
            }
            uint32 triangles = shapes.faces.count;
            if (triangles != 0 && (face_mask & 1) == 0)
            {
                center_x = (uint16)work.sphere.center.xyz.x;
                center_y = (uint16)work.sphere.center.xyz.y;
                center_z = (uint16)work.sphere.center.xyz.z;
                work.detail = 0;
                work.saved.xyz.x = (sint16)(center_x);
                work.saved.xyz.y = (sint16)(center_y);
                work.saved.xyz.z = (sint16)(center_z);
                triangles = shapes.faces.count;
                uint32 triangle = shapes.faces.records;
                uint32 triangle_end = triangle + triangles * 12;
                while (triangle < triangle_end)
                {
                    work.detail = 0;
                    query.face = triangle;
                    // the GTE loads three more words following the sphere
                    const uint32 trailing[3] = {work.outgoing.flags, work.outgoing.Kinds(), work.outgoing.primitive};
                    if ((sint32)QueryObjectPlane(work.sphere, trailing, work.start.component, query, level_res.Model(geometry), work.outgoing.point) > 0)
                    {
                        center_x = (uint16)work.sphere.center.xyz.x;
                        uint32 saved_x = (uint16)work.saved.xyz.x;
                        uint32 saved_y = (uint16)work.saved.xyz.y;
                        uint32 saved_z = (uint16)work.saved.xyz.z;
                        work.local_delta.vx = (sint16)(center_x - saved_x);
                        center_y = (uint16)work.sphere.center.xyz.y;
                        center_z = (uint16)work.sphere.center.xyz.z;
                        work.local_delta.vy = (sint16)(center_y - saved_y);
                        work.local_delta.vz = (sint16)(center_z - saved_z);
                        ApplyMatrixSV(&transform, &work.local_delta, &work.world_delta);
                        work.outgoing.projected = work.outgoing.point;
                        center_x = (uint16)work.sphere.center.xyz.x;
                        center_y = (uint16)work.sphere.center.xyz.y;
                        center_z = (uint16)work.sphere.center.xyz.z;
                        this->contact_point.vx = (uint16)(center_x);
                        this->contact_point.vy = (uint16)(center_y);
                        this->contact_point.vz = (uint16)(center_z);
                        this->contact_matrix = game_progress.frame_buffers.MatrixSpan(matrix);
                        hit = 1;
                        context.DispatchContact(work, object, triangle, 2, frame);
                        center_x = (uint16)work.sphere.center.xyz.x;
                        center_y = (uint16)work.sphere.center.xyz.y;
                        center_z = (uint16)work.sphere.center.xyz.z;
                        work.saved.xyz.x = (sint16)(center_x);
                        work.saved.xyz.y = (sint16)(center_y);
                        work.saved.xyz.z = (sint16)(center_z);
                    }
                    triangle += 12;
                }
            }
            uint32 boxes = shapes.boxes.count;
            if (boxes != 0 && (box_mask & 1) == 0)
            {
                const uint32 box_base = shapes.boxes.records;
                CollisionBox *box_recs = level_res.CollisionBoxes(box_base, boxes);
                for (uint32 box_idx = 0; box_idx < boxes; ++box_idx)
                {
                    uint32 box = box_base + box_idx * (uint32)sizeof(CollisionBox);
                    CollisionBox &bounds = box_recs[box_idx];
                    bounds.Scale(actor.pose.scale.component);
                    center_x = (uint16)work.sphere.center.xyz.x;
                    center_y = (uint16)work.sphere.center.xyz.y;
                    center_z = (uint16)work.sphere.center.xyz.z;

                    work.saved.xyz.x = (sint16)(center_x);
                    work.saved.xyz.y = (sint16)(center_y);
                    work.saved.xyz.z = (sint16)(center_z);
                    if (this->ResolveBoxSphere(bounds, work.sphere, work.start.component, work.outgoing.point, &object) != 0)
                    {
                        center_x = (uint16)work.sphere.center.xyz.x;
                        uint32 saved_x = (uint16)work.saved.xyz.x;
                        uint32 saved_y = (uint16)work.saved.xyz.y;
                        uint32 saved_z = (uint16)work.saved.xyz.z;
                        work.local_delta.vx = (sint16)(center_x - saved_x);
                        center_y = (uint16)work.sphere.center.xyz.y;
                        center_z = (uint16)work.sphere.center.xyz.z;
                        work.local_delta.vy = (sint16)(center_y - saved_y);
                        work.local_delta.vz = (sint16)(center_z - saved_z);
                        ApplyMatrixSV(&transform, &work.local_delta, &work.world_delta);
                        this->contact_matrix = game_progress.frame_buffers.MatrixSpan(matrix);
                        hit = 1;
                        context.DispatchContact(work, object, box, 5, frame);
                    }
                }
            }
            center_x = (uint32)(sint32)work.sphere.center.xyz.x;
            center_y = (uint32)(sint32)work.sphere.center.xyz.y;
            uint32 old_y = work.current[1];
            uint32 old_x = work.current[0];
            work.current[1] = center_y - old_y;
            center_z = (uint32)(sint32)work.sphere.center.xyz.z;
            work.current[0] = center_x - old_x;
            uint32 old_z = work.current[2];
            uint32 delta_x_bits = work.current[0];
            uint32 dz = center_z - old_z;
            work.current[2] = dz;
            if (delta_x_bits != 0 || work.current[1] != 0 || dz != 0)
            {
                sint16 delta[3] = {(sint16)work.current[0], (sint16)work.current[1], (sint16)work.current[2]};
                LoadCollisionMatrix(&transform, false);
                TransformCollisionVector(delta, 0x486012);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    work.correction[axis] = xport_gte_read_data(25 + axis);
                }
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 coord = (uint16)context.projection.sphere.center.component[axis];
                    context.projection.sphere.center.component[axis] = (sint16)(coord + (uint16)work.correction[axis]);
                }
            }
        }
        matrix = matrix.Advance(1);
        sphere_mask = (uint32)((sint32)sphere_mask >> 1);
        rec += 0x18;
        face_mask = (uint32)((sint32)face_mask >> 1);
        box_mask = (uint32)((sint32)box_mask >> 1);
    }
    return hit;
}

uint32 CollisionState::CollideObjectPair(ObjectSlot &object0, ObjectSlot &object1, uint32 phase, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005cbcc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    PairWorkspace &work = geometry_workspace.col.pair.work;
    CollisionGeometry &query = work.geometry;
    uint32 packet = 0x1f800184;
    ContactPacket &outgoing = work.outgoing;
    uint32 sphere_mask0 = 0;
    uint32 model = object0.state.render.resource;
    sint32 model_index0 = object0.state.render.model_idx;
    sint32 model_index1 = object1.state.render.model_idx;
    const LevelResource &resource0 = *level_res.Resource(model);
    model = object1.state.render.resource;
    const LevelResource &resource1 = *level_res.Resource(model);
    uint32 geometry = resource0.ModelEntry((uint32)model_index0);
    uint32 flags = object0.state.render.event_flags;
    uint32 geometry1 = resource1.ModelEntry((uint32)model_index1);
    if ((flags & 0x20000000) != 0)
    {
        uint32 value = object0.state.behavior.masked.masks.spheres;
        sphere_mask0 = value;
    }
    flags = object1.state.render.event_flags;
    uint32 sphere_mask = 0;
    if ((flags & 0x20000000) != 0)
    {
        uint32 value = object1.state.behavior.masked.masks.spheres;
        sphere_mask = value;
    }
    uint32 face_mask = 0;
    if ((flags & 0x20000000) != 0)
    {
        uint32 value = object1.state.behavior.masked.masks.faces;
        face_mask = value;
    }
    uint32 box_mask = 0;
    if ((flags & 0x20000000) != 0)
    {
        uint32 value = object1.state.behavior.masked.masks.boxes;
        box_mask = value;
    }
    SegmentMatrixSlot matrix = object0.state.render.matrices;
    SegmentMatrixSlot prev_matrix = object0.state.render.prev_matrices;
    sint32 count = level_res.Model(geometry).seg_count;
    uint32 rec = level_res.Model(geometry).segs;
    uint32 rec_end = rec + (((uint32)count * 3) << 3);
    if (rec >= rec_end)
        return 0;
    do
    {
        uint32 primitives0 = level_res.Segment(rec).col;
        if (primitives0 != 0)
        {
            const SegmentCollision &shapes0 = level_res.Collision(primitives0);
            uint32 sphere_count = shapes0.spheres.count;
            if (sphere_count != 0 && (sphere_mask0 & 1) == 0)
            {
                const uint32 sphere_base = shapes0.spheres.records;
                const CollisionSphere *sphere_recs = level_res.CollisionSpheres(shapes0.spheres);
                for (uint32 sphere_idx = 0; sphere_idx < sphere_count; ++sphere_idx)
                {
                    uint32 sphere = sphere_base + sphere_idx * (uint32)sizeof(CollisionSphere);
                    const CollisionSphere &ball = sphere_recs[sphere_idx];
                    uint32 kind = ball.type;
                    if (kind - 6 >= 3 || (object0.state.render.event_flags & 0x08000000) != 0)
                    {
                        LoadCollisionMatrix(game_progress.frame_buffers.MatrixSpan(matrix), true);
                        TransformCollisionVector(ball.center.component, 0x480012);
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            work.transformed[axis] = xport_gte_read_data(25 + axis);
                        }
                        (void)xport_gte_read_control(31);
                        uint32 center_x = (uint16)work.transformed[0];
                        uint32 center_y = (uint16)work.transformed[1];
                        uint32 center_z = (uint16)work.transformed[2];
                        work.sphere_center0.xyz.x = (sint16)(center_x);
                        work.sphere_center0.xyz.y = (sint16)(center_y);
                        work.sphere_center0.xyz.z = (sint16)(center_z);
                        LoadCollisionMatrix(game_progress.frame_buffers.MatrixSpan(prev_matrix), true);
                        TransformCollisionVector(ball.center.component, 0x480012);
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            work.transformed[axis] = xport_gte_read_data(25 + axis);
                        }
                        (void)xport_gte_read_control(31);
                        uint32 mask_sphere = sphere_mask;
                        uint32 mask_triangle = face_mask;
                        uint32 mask_box = box_mask;
                        center_x = (uint16)work.transformed[0];
                        center_y = (uint16)work.transformed[1];
                        center_z = (uint16)work.transformed[2];
                        work.prev_center.xyz.x = (sint16)(center_x);
                        work.prev_center.xyz.y = (sint16)(center_y);
                        work.prev_center.xyz.z = (sint16)(center_z);
                        SegmentMatrixSlot prev_matrix1 = object1.state.render.prev_matrices;
                        SegmentMatrixSlot matrix1 = object1.state.render.matrices;
                        count = level_res.Model(geometry1).seg_count;
                        uint32 seg_record1 = level_res.Model(geometry1).segs;
                        uint32 seg_end1 = seg_record1 + (((uint32)count * 3) << 3);
                        while (seg_record1 < seg_end1)
                        {
                            uint32 prims = level_res.Segment(seg_record1).col;
                            if (prims != 0)
                            {
                                const SegmentCollision &shapes = level_res.Collision(prims);
                                uint32 other_count = shapes.spheres.count;
                                if (other_count != 0 && phase != 0 && (mask_sphere & 1) == 0)
                                {
                                    const uint32 other_base = shapes.spheres.records;
                                    const CollisionSphere *other_recs = level_res.CollisionSpheres(shapes.spheres);
                                    for (uint32 other_idx = 0; other_idx < other_count; ++other_idx)
                                    {
                                        uint32 other = other_base + other_idx * (uint32)sizeof(CollisionSphere);
                                        const CollisionSphere &other_ball = other_recs[other_idx];
                                        if (PairKindsMatch(object0, object1, ball.type, other_ball.type, false))
                                        {
                                            LoadCollisionMatrix(game_progress.frame_buffers.MatrixSpan(matrix1), true);
                                            TransformCollisionVector(other_ball.center.component, 0x480012);
                                            for (uint32 axis = 0; axis < 3; ++axis)
                                            {
                                                work.transformed[axis] = xport_gte_read_data(25 + axis);
                                            }
                                            (void)xport_gte_read_control(31);
                                            uint32 delta[3];
                                            center_x = (uint16)work.transformed[0];
                                            sint32 center = work.sphere_center0.xyz.x;
                                            work.sphere_center1.xyz.x = (sint16)(center_x);
                                            sint32 coord = work.sphere_center1.xyz.x;
                                            delta[0] = (uint32)(center - coord);
                                            work.difference[0] = delta[0];
                                            uint32 xx = delta[0] * delta[0];
                                            center_y = (uint16)work.transformed[1];
                                            center = work.sphere_center0.xyz.y;
                                            work.sphere_center1.xyz.y = (sint16)(center_y);
                                            coord = work.sphere_center1.xyz.y;
                                            delta[1] = (uint32)(center - coord);
                                            work.difference[1] = delta[1];
                                            uint32 yy = delta[1] * delta[1];
                                            center_z = (uint16)work.transformed[2];
                                            center = work.sphere_center0.xyz.z;
                                            work.sphere_center1.xyz.z = (sint16)(center_z);
                                            coord = work.sphere_center1.xyz.z;
                                            delta[2] = (uint32)(center - coord);
                                            uint32 zz = delta[2] * delta[2];
                                            work.difference[2] = delta[2];
                                            uint32 radius_a = ball.radius;
                                            uint32 radius_b = other_ball.radius;
                                            uint32 radius = radius_a + radius_b;
                                            if ((sint32)(xx + yy + zz) < (sint32)(radius * radius))
                                            {
                                                uint32 sorted[3];
                                                for (uint32 axis = 0; axis < 3; ++axis)
                                                {
                                                    sorted[axis] = (sint32)delta[axis] < 0 ? 0 - delta[axis] : delta[axis];
                                                }
                                                if (sorted[0] > sorted[1])
                                                {
                                                    uint32 swap = sorted[0];
                                                    sorted[0] = sorted[1];
                                                    sorted[1] = swap;
                                                }
                                                if (sorted[1] > sorted[2])
                                                {
                                                    uint32 swap = sorted[1];
                                                    sorted[1] = sorted[2];
                                                    sorted[2] = swap;
                                                }
                                                if (sorted[0] > sorted[1])
                                                {
                                                    uint32 swap = sorted[0];
                                                    sorted[0] = sorted[1];
                                                    sorted[1] = swap;
                                                }
                                                uint32 weighted = sorted[2] * 30 + sorted[1] * 12 + sorted[0] * 9;
                                                if (weighted != 0)
                                                {
                                                    radius_a = ball.radius;
                                                    radius_b = other_ball.radius;
                                                    if ((sint32)((radius_a + radius_b) << 5) >= (sint32)weighted)
                                                    {
                                                        const CollisionSphere &sel = radius_a < radius_b ? ball : other_ball;
                                                        center_x = (uint16)sel.center.xyz.x;
                                                        SegmentMatrixSlot sel_matrix = matrix1;
                                                        if (radius_a < radius_b)
                                                            sel_matrix = matrix;
                                                        this->contact_point.vx = (uint16)(center_x);
                                                        center_y = (uint16)sel.center.xyz.y;
                                                        this->contact_point.vy = (uint16)(center_y);
                                                        center_z = (uint16)sel.center.xyz.z;
                                                        this->contact_matrix = game_progress.frame_buffers.MatrixSpan(sel_matrix);
                                                        this->contact_point.vz = (uint16)(center_z);
                                                        uint32 avg = (uint32)((sint32)weighted >> 5);
                                                        uint32 correction[3];
                                                        for (uint32 axis = 0; axis < 3; ++axis)
                                                        {
                                                            radius_a = ball.radius;
                                                            radius_b = other_ball.radius;
                                                            uint32 component = work.difference[axis];
                                                            uint32 product = component * (radius_a + radius_b - avg);
                                                            work.difference[axis] = product;
                                                            correction[axis] = (uint32)((sint64)(sint32)(product << 5) / (sint32)weighted);
                                                        }
                                                        outgoing.kind = 1;
                                                        outgoing.other_kind = 1;
                                                        outgoing.delta.vx = (sint16)correction[0];
                                                        outgoing.delta.vy = (sint16)correction[1];
                                                        outgoing.delta.vz = (sint16)correction[2];
                                                        ObjectEventHandler handler = object0.state.render.event_handler;
                                                        if (!handler.Empty() && ball.type >= 3)
                                                        {
                                                            outgoing.primitive = sphere;
                                                            outgoing.other_prim = other;
                                                            outgoing.recipient = ContactParticipant::From(&object0);
                                                            outgoing.other = ContactParticipant::From(&object1);
                                                            ObjectSlot &recipient = object0;
                                                            recipient.contact.Publish(outgoing);
                                                            handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                                        }
                                                        handler = object1.state.render.event_handler;
                                                        if (!handler.Empty() && other_ball.type >= 3)
                                                        {
                                                            uint32 contact_dx = (uint32)(uint16)outgoing.delta.vx;
                                                            uint32 contact_dz = (uint32)(uint16)outgoing.delta.vz;
                                                            outgoing.primitive = other;
                                                            outgoing.other_prim = sphere;
                                                            outgoing.recipient = ContactParticipant::From(&object1);
                                                            outgoing.other = ContactParticipant::From(&object0);
                                                            outgoing.delta.vx = (sint16)(0 - contact_dx);
                                                            uint32 contact_dy = (uint32)(uint16)outgoing.delta.vy;
                                                            outgoing.delta.vz = (sint16)(0 - contact_dz);
                                                            outgoing.delta.vy = (sint16)(0 - contact_dy);
                                                            ObjectSlot &recipient = object1;
                                                            recipient.contact.Publish(outgoing);
                                                            handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                                bool local_space = false;
                                if (shapes.faces.count != 0 && (mask_triangle & 1) == 0)
                                    local_space = true;
                                else if (shapes.boxes.count != 0 && (mask_box & 1) == 0)
                                    local_space = true;
                                if (local_space)
                                {
                                    work.detail = 0;
                                    uint32 n_table = level_res.Model(geometry1).col_ns;
                                    query.ns = n_table;
                                    uint32 vertex_table = level_res.Model(geometry1).vertices;
                                    query.vertices = vertex_table;
                                    InvertTransform(work.inverse, *game_progress.frame_buffers.MatrixSpan(matrix1));
                                    LoadCollisionMatrix(&work.inverse, true);
                                    TransformCollisionVector(work.sphere_center0.component, 0x480012);
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        work.local[axis] = xport_gte_read_data(25 + axis);
                                    }
                                    (void)xport_gte_read_control(31);
                                    center_x = (uint16)work.local[0];
                                    center_y = (uint16)work.local[1];
                                    center_z = (uint16)work.local[2];
                                    work.sphere.center.xyz.x = (sint16)(center_x);
                                    work.sphere.center.xyz.y = (sint16)(center_y);
                                    work.sphere.center.xyz.z = (sint16)(center_z);
                                    uint32 sphere_radius = ball.radius;
                                    work.sphere.radius = (uint16)sphere_radius;
                                    InvertTransform(work.prev_inverse, *game_progress.frame_buffers.MatrixSpan(prev_matrix1));
                                    LoadCollisionMatrix(&work.prev_inverse, true);
                                    TransformCollisionVector(work.prev_center.component, 0x480012);
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        work.prev_local[axis] = xport_gte_read_data(25 + axis);
                                    }
                                    (void)xport_gte_read_control(31);
                                    uint32 start_x = (uint16)work.prev_local[0];
                                    uint32 start_y = (uint16)work.prev_local[1];
                                    uint32 start_z = (uint16)work.prev_local[2];
                                    work.start.xyz.x = (sint16)(start_x);
                                    work.start.xyz.y = (sint16)(start_y);
                                    work.start.xyz.z = (sint16)(start_z);
                                }
                                uint32 triangles = shapes.faces.count;
                                if (triangles != 0 && (mask_triangle & 1) == 0)
                                {
                                    center_x = (uint16)work.sphere.center.xyz.x;
                                    center_y = (uint16)work.sphere.center.xyz.y;
                                    center_z = (uint16)work.sphere.center.xyz.z;
                                    work.saved.xyz.x = (sint16)(center_x);
                                    work.saved.xyz.y = (sint16)(center_y);
                                    work.saved.xyz.z = (sint16)(center_z);
                                    triangles = shapes.faces.count;
                                    uint32 triangle = shapes.faces.records;
                                    uint32 triangle_end = triangle + ((triangles * 3) << 2);
                                    while (triangle < triangle_end)
                                    {
                                        work.detail = 0;
                                        query.face = triangle;
                                        // the GTE loads three more words following the sphere
                                        const uint32 trailing[3] = {((uint16)work.start.xyz.x | ((uint32)(uint16)work.start.xyz.y << 16)), ((uint16)work.start.xyz.z | ((uint32)(uint16)work.start.xyz.aux << 16)), ((uint16)work.sphere_center0.xyz.x | ((uint32)(uint16)work.sphere_center0.xyz.y << 16))};
                                        uint32 result = QueryObjectPlane(work.sphere, trailing, work.start.component, query, level_res.Model(geometry1), outgoing.projected);
                                        if ((sint32)result > 0)
                                        {
                                            center_x = (uint16)work.sphere.center.xyz.x;
                                            uint32 saved_x = (uint16)work.saved.xyz.x;
                                            uint32 saved_y = (uint16)work.saved.xyz.y;
                                            uint32 saved_z = (uint16)work.saved.xyz.z;
                                            center_x -= saved_x;
                                            center_y = (uint16)work.sphere.center.xyz.y;
                                            work.local_delta.xyz.x = (sint16)(center_x);
                                            center_z = (uint16)work.sphere.center.xyz.z;
                                            work.local_delta.xyz.y = (sint16)(center_y - saved_y);
                                            work.local_delta.xyz.z = (sint16)(center_z - saved_z);
                                            LoadCollisionMatrix(game_progress.frame_buffers.MatrixSpan(matrix1), false);
                                            TransformCollisionVector(work.local_delta.component, 0x486012);
                                            for (uint32 axis = 0; axis < 3; ++axis)
                                            {
                                                work.correction[axis] = xport_gte_read_data(25 + axis);
                                            }
                                            outgoing.point = outgoing.projected;
                                            uint32 contact_dx = (uint16)work.correction[0];
                                            uint32 contact_dz = (uint16)work.correction[2];
                                            outgoing.delta.vx = (sint16)(0 - contact_dx);
                                            uint32 contact_dy = (uint16)work.correction[1];
                                            outgoing.delta.vz = (sint16)(0 - contact_dz);
                                            outgoing.delta.vy = (sint16)(0 - contact_dy);
                                            ObjectEventHandler handler = object1.state.render.event_handler;
                                            if (!handler.Empty())
                                            {
                                                outgoing.kind = 2;
                                                outgoing.other_kind = 1;
                                                outgoing.primitive = triangle;
                                                outgoing.other_prim = sphere;
                                                outgoing.recipient = ContactParticipant::From(&object1);
                                                outgoing.other = ContactParticipant::From(&object0);
                                                ObjectSlot &recipient = object1;
                                                recipient.contact.Publish(outgoing);
                                                handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                            }
                                            handler = object0.state.render.event_handler;
                                            if (!handler.Empty() && ball.type >= 3)
                                            {
                                                uint32 contact_dx = (uint32)(uint16)outgoing.delta.vx;
                                                uint32 contact_dz = (uint32)(uint16)outgoing.delta.vz;
                                                outgoing.kind = 1;
                                                outgoing.other_kind = 2;
                                                outgoing.primitive = sphere;
                                                outgoing.other_prim = triangle;
                                                outgoing.recipient = ContactParticipant::From(&object0);
                                                outgoing.other = ContactParticipant::From(&object1);
                                                outgoing.delta.vx = (sint16)(0 - contact_dx);
                                                uint32 contact_dy = (uint32)(uint16)outgoing.delta.vy;
                                                outgoing.delta.vz = (sint16)(0 - contact_dz);
                                                outgoing.delta.vy = (sint16)(0 - contact_dy);
                                                ObjectSlot &recipient = object0;
                                                recipient.contact.Publish(outgoing);
                                                handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                            }
                                            center_x = (uint16)work.sphere.center.xyz.x;
                                            center_y = (uint16)work.sphere.center.xyz.y;
                                            center_z = (uint16)work.sphere.center.xyz.z;
                                            work.saved.xyz.x = (sint16)(center_x);
                                            work.saved.xyz.y = (sint16)(center_y);
                                            work.saved.xyz.z = (sint16)(center_z);
                                        }
                                        triangle += 0xc;
                                    }
                                }
                                uint32 boxes = shapes.boxes.count;
                                if (boxes != 0 && (mask_box & 1) == 0)
                                {
                                    const uint32 box_base = shapes.boxes.records;
                                    CollisionBox *box_recs = level_res.CollisionBoxes(box_base, boxes);
                                    for (uint32 box_idx = 0; box_idx < boxes; ++box_idx)
                                    {
                                        uint32 box = box_base + box_idx * (uint32)sizeof(CollisionBox);
                                        CollisionBox &bounds = box_recs[box_idx];
                                        if (PairKindsMatch(object0, object1, ball.type, bounds.type, true))
                                        {
                                            bounds.Scale(object1.state.render.pose.scale.component);
                                            center_x = (uint16)work.sphere.center.xyz.x;
                                            center_y = (uint16)work.sphere.center.xyz.y;
                                            center_z = (uint16)work.sphere.center.xyz.z;

                                            work.saved.xyz.x = (sint16)(center_x);
                                            work.saved.xyz.y = (sint16)(center_y);
                                            work.saved.xyz.z = (sint16)(center_z);
                                            uint32 result = this->ResolveBoxSphere(bounds, work.sphere, work.start.component, outgoing.point, &object1);
                                            if (result != 0)
                                            {
                                                center_x = (uint16)work.sphere.center.xyz.x;
                                                uint32 saved_x = (uint16)work.saved.xyz.x;
                                                uint32 saved_y = (uint16)work.saved.xyz.y;
                                                uint32 saved_z = (uint16)work.saved.xyz.z;
                                                center_x -= saved_x;
                                                center_y = (uint16)work.sphere.center.xyz.y;
                                                work.local_delta.xyz.x = (sint16)(center_x);
                                                center_z = (uint16)work.sphere.center.xyz.z;
                                                work.local_delta.xyz.y = (sint16)(center_y - saved_y);
                                                work.local_delta.xyz.z = (sint16)(center_z - saved_z);
                                                LoadCollisionMatrix(game_progress.frame_buffers.MatrixSpan(matrix1), false);
                                                TransformCollisionVector(work.local_delta.component, 0x486012);
                                                for (uint32 axis = 0; axis < 3; ++axis)
                                                {
                                                    work.correction[axis] = xport_gte_read_data(25 + axis);
                                                }
                                                uint32 contact_dx = (uint16)work.correction[0];
                                                uint32 contact_dz = (uint16)work.correction[2];
                                                outgoing.delta.vx = (sint16)(0 - contact_dx);
                                                uint32 contact_dy = (uint16)work.correction[1];
                                                outgoing.delta.vz = (sint16)(0 - contact_dz);
                                                outgoing.delta.vy = (sint16)(0 - contact_dy);
                                                ObjectEventHandler handler = object1.state.render.event_handler;
                                                this->contact_matrix = game_progress.frame_buffers.MatrixSpan(matrix1);
                                                if (!handler.Empty() && bounds.type >= 3)
                                                {
                                                    outgoing.kind = 5;
                                                    outgoing.other_kind = 1;
                                                    outgoing.primitive = box;
                                                    outgoing.other_prim = sphere;
                                                    outgoing.recipient = ContactParticipant::From(&object1);
                                                    outgoing.other = ContactParticipant::From(&object0);
                                                    ObjectSlot &recipient = object1;
                                                    recipient.contact.Publish(outgoing);
                                                    handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                                }
                                                handler = object0.state.render.event_handler;
                                                if (!handler.Empty() && ball.type >= 3)
                                                {
                                                    uint32 contact_dx = (uint32)(uint16)outgoing.delta.vx;
                                                    outgoing.other_kind = 5;
                                                    uint32 contact_dy = (uint32)(uint16)outgoing.delta.vy;
                                                    outgoing.kind = 1;
                                                    outgoing.primitive = sphere;
                                                    outgoing.other_prim = box;
                                                    outgoing.recipient = ContactParticipant::From(&object0);
                                                    outgoing.other = ContactParticipant::From(&object1);
                                                    outgoing.delta.vx = (sint16)(0 - contact_dx);
                                                    uint32 contact_dz = (uint32)(uint16)outgoing.delta.vz;
                                                    outgoing.delta.vy = (sint16)(0 - contact_dy);
                                                    outgoing.delta.vz = (sint16)(0 - contact_dz);
                                                    ObjectSlot &recipient = object0;
                                                    recipient.contact.Publish(outgoing);
                                                    handler.Invoke(&recipient, &game_progress, 3, packet, frame);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            matrix1 = matrix1.Advance(1);
                            mask_sphere = (uint32)((sint32)mask_sphere >> 1);
                            mask_triangle = (uint32)((sint32)mask_triangle >> 1);
                            seg_record1 += 0x18;
                            mask_box = (uint32)((sint32)mask_box >> 1);
                            prev_matrix1 = prev_matrix1.Advance(1);
                        }
                    }
                }
            }
        }
        rec += 0x18;
        matrix = matrix.Advance(1);
        sphere_mask0 = (uint32)((sint32)sphere_mask0 >> 1);
        prev_matrix = prev_matrix.Advance(1);
    } while (rec < rec_end);
    return 0;
}

uint32 CollisionState::CheckObjectPair(ObjectSlot &object0, ObjectSlot *candidate, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005dd9c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const ObjectRenderState &render0 = object0.state.render;
    if (render0.matrices.Empty() || render0.prev_matrices.Empty())
        return 0;
    ObjectSlot &object1 = ObjectSlot::Checked(candidate);
    const ObjectRenderState &render1 = object1.state.render;
    if (render1.matrices.Empty() || render1.prev_matrices.Empty())
        return 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 extent0 = (uint32)(sint16)render0.half_extent[axis];
        uint32 extent1 = (uint32)(sint16)render1.half_extent[axis];
        uint32 center1 = render1.center[axis];
        uint32 center0 = render0.center[axis];
        uint32 upper = center1 + extent1;
        uint32 upper0 = center0 + extent0;
        if ((sint32)upper0 < (sint32)upper)
            upper = upper0;
        uint32 lower = center1 - extent1;
        uint32 lower0 = center0 - extent0;
        if ((sint32)lower < (sint32)lower0)
            lower = lower0;
        if ((sint32)upper < (sint32)lower)
            return 1;
    }
    this->CollideObjectPair(object0, object1, 1, frame);
    return this->CollideObjectPair(object1, object0, 0, frame);
}

void CollisionState::CheckCategoryPairs(ObjectSlot &object, CategoryObjects candidates, uint32 frame)
{
    while (candidates.current != 0)
    {
        uint32 flags = object.state.render.render_flags;
        bool active = (flags & 0x40) != 0;
        if (!active)
            active = (candidates.current->state.render.render_flags & 0x40) != 0;
        if (active)
            this->CheckObjectPair(object, candidates.current, frame);
        candidates.Advance();
    }
}

void CollisionState::ProcessObjectPairs(const ObjectPool &pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005df0c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *primary = game_progress.level_bindings.player;
    sint32 mode = (sint32)(sint16)game_progress.game_mode;
    if (mode != 1)
    {
        for (uint32 index = 0x40; index < 0x80; ++index)
        {
            CategoryObjects objects(pool, index);
            while (objects.current != 0)
            {
                this->CheckObjectPair(*objects.current, primary, frame);
                objects.Advance();
            }
        }
        if (player_lifecycle.objects.mount != 0)
        {
            for (uint32 index = 0x40; index < 0x80; ++index)
            {
                CategoryObjects objects(pool, index);
                while (objects.current != 0)
                {
                    ObjectSlot *linked = player_lifecycle.objects.mount;
                    const ObjectRenderState &actor = objects.current->state.render;
                    if (objects.current != linked && !actor.matrices.Empty() && !actor.prev_matrices.Empty())
                        this->CheckObjectPair(*objects.current, &ObjectSlot::Checked(linked), frame);
                    objects.Advance();
                }
            }
        }
    }
    for (uint32 grp = 0; grp < 16; ++grp)
    {
        uint32 slot = this->bucket_indices[grp];
        CategoryObjects objects_in_grp(pool, slot);
        while (objects_in_grp.current != 0)
        {
            CategoryObjects remaining_objects = objects_in_grp;
            remaining_objects.Advance();
            this->CheckCategoryPairs(*objects_in_grp.current, remaining_objects, frame);
            for (uint32 other = grp + 1; other < 16; ++other)
            {
                slot = this->bucket_indices[other];
                this->CheckCategoryPairs(*objects_in_grp.current, CategoryObjects(pool, slot), frame);
            }
            objects_in_grp.Advance();
        }
    }
    for (uint32 phase = 0; phase < 3; ++phase)
    {
        uint32 grp_table = phase == 0 ? 32 : 48;
        uint32 candidate_table = phase == 0 ? 16 : (phase == 1 ? 56 : 80);
        uint32 grps = phase == 0 ? 16 : 8;
        for (uint32 grp = 0; grp < grps; ++grp)
        {
            uint32 slot = this->bucket_indices[grp_table + grp];
            CategoryObjects objects_in_grp(pool, slot);
            while (objects_in_grp.current != 0)
            {
                for (uint32 other = 0; other < 16; ++other)
                {
                    slot = this->bucket_indices[candidate_table + other];
                    this->CheckCategoryPairs(*objects_in_grp.current, CategoryObjects(pool, slot), frame);
                }
                objects_in_grp.Advance();
            }
        }
    }
}

uint32 CollisionState::SweepObjectAndTerrain(ObjectSweep &context, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005fe44, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 mask = ObjectSlot::ObjectCollisionMask(context.source);
    return QueryObjectsAndLevel(context, &game_progress, mask, frame);
}

uint32 ObjectSlot::HandleParentContactEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800647a4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (message != 3)
        return 0;
    ObjectSlot::Checked(event_slot).NotifyParentOfPlayerContact(game, frame);
    return 1;
}

uint32 ObjectSlot::NotifyParentOfPlayerContact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800647e4, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    ContactPacket &event_packet = this->contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 kind = event_packet.Kinds();
    ObjectSlot::Checked(player);
    if (kind != 0x40005)
        return 0x40005;
    uint32 result = PackedObjectIdentity::From(player_lifecycle.objects.mount).identity;
    if (result != 0)
        return result;
    uint32 enabled = level_res.CollisionBoxes(event_packet.primitive, 1)->id;
    if (enabled != 1)
        return 1;
    ObjectSlot *parent = actor.parent;
    LevelPlacement &placement = LevelPlacement::Checked(ObjectSlot::Checked(parent).state.render.placement);
    uint32 flags = placement.flags;
    result = flags & 0x100;
    if (result != 0)
        return result;
    ObjectEventHandler target = ObjectSlot::Checked(parent).state.render.event_handler;
    result = target.Invoke(parent, game, 0x7e5, 0, frame);
    if (result != 0)
        actor.model_idx = (sint16)enabled;
    return result;
}
