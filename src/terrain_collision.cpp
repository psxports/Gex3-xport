#include <stdlib.h>
#include <string.h>

#include "object_pool.h"
#include "collision_state.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "psx.h"

uint32 ObjectSlot::ObjectCollisionMask(ObjectSlot *object)
{
    FUNCTION_MARKER(0x80063594, "SLUS_008.06");
    uint32 result = 0x1c003c8;
    if (object != 0)
    {
        uint32 desc = object->state.render.resource;
        uint32 flags = level_res.Resource(desc)->flags;
        if ((flags & 0x40000000) != 0)
            result = 0x1c003c0;
        flags = object->state.render.event_flags;
        if ((flags & 0x20) != 0)
            result = 0xfffffff7;
        ObjectSlot *player = &player_lifecycle.default_slot;
        if (object != player)
            result |= 0x2820;
    }
    return result;
}

uint32 TerrainNode::OverlapsSphere(const uint16 *position, uint32 sphere_radius) const
{
    FUNCTION_MARKER(0x800634fc, "SLUS_008.06");
    sint32 extent = (sint32)(sphere_radius << 16) >> 16;
    sint32 coord = (sint16)position[2];
    sint32 limit = maximum.xyz.z;
    if (coord - extent >= limit)
        return 0;
    limit = minimum.xyz.z;
    if (limit >= coord + extent)
        return 0;
    coord = (sint16)position[1];
    limit = maximum.xyz.y;
    if (coord - extent >= limit)
        return 0;
    limit = minimum.xyz.y;
    if (limit >= coord + extent)
        return 0;
    coord = (sint16)position[0];
    limit = maximum.xyz.x;
    if (coord - extent >= limit)
        return 0;
    limit = minimum.xyz.x;
    return limit < coord + extent ? 1 : 0;
}

static uint32 LastFaceInGroup(const LevelCollisionFace *faces, uint32 index, uint32 count)
{
    while (index + 1 < count && (faces[index + 1].material & 0x8000) != 0)
    {
        ++index;
    }
    return index;
}

void CollisionState::CheckObjectTerrain(ObjectSlot *object, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005eb00, "SLUS_008.06");
    ObjectRenderState &actor = object->state.render;
    uint32 frame = guest_stack - 0x68;
    TerrainWorkspace &work = geometry_workspace.col.terrain.work;
    if (actor.matrices.Empty())
        return;
    if (actor.prev_matrices.Empty())
        return;
    const ObjectEventHandler initial_callback = actor.event_handler;
    if (initial_callback.Empty())
        return;
    uint32 flags = ObjectSlot::ObjectCollisionMask(object);
    SegmentMatrixSlot matrix = actor.matrices;
    SegmentMatrixSlot cur_matrix = matrix;
    uint32 resource = actor.resource;
    uint32 selector = (uint32)actor.model_idx;
    uint32 model = level_res.Resource(resource)->ModelEntry(selector);
    SegmentMatrixSlot prev_matrix = actor.prev_matrices;
    uint32 seg = level_res.Model(model).segs;
    uint32 count = (uint32)level_res.Model(model).seg_count;
    uint32 end = seg + count * 24;
    if (seg >= end)
        return;
    do
    {
        uint32 col = level_res.Segment(seg).col;
        if (col != 0)
        {
            const SegmentCollision &shapes = level_res.Collision(col);
            count = shapes.spheres.count;
            if (count != 0)
            {
                const uint32 base = shapes.spheres.records;
                const CollisionSphere *spheres = level_res.CollisionSpheres(shapes.spheres);
                for (uint32 sphere_idx = 0; sphere_idx < count; ++sphere_idx)
                {
                    uint32 primitive = base + sphere_idx * (uint32)sizeof(CollisionSphere);
                    const CollisionSphere &shape = spheres[sphere_idx];
                    uint32 type = shape.type;
                    if (type == 9 || type - 3 < 3)
                    {
                        for (uint32 phase = 0; phase < 2; ++phase)
                        {
                            matrix = phase == 0 ? cur_matrix : prev_matrix;
                            MATRIX *transform = game_progress.frame_buffers.MatrixSpan(matrix);
                            SetRotMatrix(transform);
                            SetTransMatrix(transform);
                            xport_gte_write_data(0, (uint16)shape.center.xyz.x | ((uint32)(uint16)shape.center.xyz.y << 16));
                            xport_gte_write_data(1, (uint16)shape.center.xyz.z | ((uint32)shape.radius << 16));
                            xport_gte_execute(0x480012);
                            uint32 *destination = phase == 0 ? work.current : work.previous;
                            destination[0] = xport_gte_read_data(25);
                            destination[1] = xport_gte_read_data(26);
                            destination[2] = xport_gte_read_data(27);
                            (void)xport_gte_read_control(31);
                        }
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            work.projection.sphere.center.component[axis] = (sint16)work.current[axis];
                            work.start.component[axis] = (sint16)work.previous[axis];
                        }
                        TerrainSweep &sweep = work.sweep;
                        sweep.current = 0x1f8001b8;
                        sweep.previous = 0x1f800168;
                        sweep.contact.object_token = object->links.token;
                        work.projection.sphere.radius = shape.radius;
                        uint32 base = level_res.Model(model).segs;
                        uint32 index = seg - base;
                        index = (index << 2) + index;
                        index += index << 4;
                        index += index << 8;
                        index += index << 16;
                        index = (uint32)((sint32)(0u - index) >> 3);
                        sweep.contact.seg = index;
                        uint32 id = shape.id;
                        sweep.contact.primitive = primitive;
                        sweep.contact.id = id;
                        uint32 object_flags = actor.flags;
                        bool correct_pos = false;
                        if ((object_flags & 0x20000) != 0)
                        {
                            uint32 mode = game_progress.system_flags;
                            correct_pos = (mode & 0x10) == 0;
                        }
                        if (!correct_pos)
                        {
                            sweep.callback_token = initial_callback.Token();
                            QueryTerrainContact(*object, work, initial_callback, level, frame);
                        }
                        else
                        {
                            ObjectTranslation correction;
                            ResolveTerrainSweep(object, correction.axis, sweep, work.projection, work.start.component, flags, 0, frame);
                            if (correction.axis[0] || correction.axis[1] || correction.axis[2])
                            {
                                actor.pose.Translate(correction);
                                object->state.render.TranslateSegmentMatrices(correction);
                                ObjectSlot &object_recipient = *object;
                                ObjectEventHandler callback = object_recipient.state.render.event_handler;
                                if (!callback.Empty())
                                {
                                    callback.Invoke(&object_recipient, &game_progress, 17, correction, frame);
                                }
                            }
                        }
                    }
                }
            }
        }
        seg += 0x18;
        cur_matrix = cur_matrix.Advance(1);
        prev_matrix = prev_matrix.Advance(1);
    } while (seg < end);
}

void CollisionState::ProcessTerrainObjects(const ObjectPool &pool, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005ef40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 state = player->state.behavior.player.mode;
    if (state != 7)
    {
        sint32 mode = (sint32)(sint16)game_progress.game_mode;
        if (mode != 1)
            this->CheckObjectTerrain(player, level, frame);
    }
    uint32 index = 1;
    do
    {
        CategoryObjects objects(pool, index);
        while (objects.current != 0)
        {
            uint32 flags = objects.current->state.render.render_flags;
            if ((flags & 0x40) != 0)
                this->CheckObjectTerrain(objects.current, level, frame);
            objects.Advance();
        }
        index += 2;
    } while (index < 128);
}

uint32 CollisionState::QueryObjectsAndLevel(ObjectSweep &context, GameProgress *game, uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005fe88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 result = 0;
    if (game != &game_progress)
        abort();
    const ObjectPool &lists = ObjectPool::ForLevel();
    for (uint32 bucket = 64; bucket < 128; ++bucket)
    {
        CategoryObjects objects(lists, bucket);
        while (objects.current != 0)
        {
            ObjectSlot &object = *objects.current;
            uint32 *distance = geometry_workspace.distance;
            sint32 object_x = object.state.render.pose.pos.xyz.x;
            sint32 query_x = context.projection.sphere.center.xyz.x;
            distance[0] = (uint32)(object_x - query_x);
            sint32 object_y = object.state.render.pose.pos.xyz.y;
            sint32 query_y = context.projection.sphere.center.xyz.y;
            distance[1] = (uint32)(object_y - query_y);
            uint32 x = distance[0];
            x = (uint32)((sint32)x >> 1);
            uint32 xx = x * x;
            sint32 object_z = object.state.render.pose.pos.xyz.z;
            sint32 query_z = context.projection.sphere.center.xyz.z;
            distance[0] = x;
            uint32 y = distance[1];
            y = (uint32)((sint32)y >> 1);
            uint32 yy = y * y;
            uint32 z = (uint32)(object_z - query_z);
            distance[1] = y;
            distance[2] = z;
            z = (uint32)((sint32)z >> 1);
            distance[2] = z;
            uint32 zz = z * z;
            uint32 model = object.state.render.resource;
            sint32 index = object.state.render.model_idx;
            uint32 geometry = level_res.Resource(model)->ModelEntry((uint32)index);
            uint32 object_radius = (uint16)level_res.Model(geometry).radius;
            uint32 query_radius = context.projection.sphere.radius;
            uint32 radius = (uint32)((sint32)(object_radius << 16) >> 17) + (query_radius >> 1);
            uint32 radius_squared = radius * radius;
            uint32 distance_sq = xx + yy + zz;
            if ((sint32)distance_sq < (sint32)radius_squared)
            {
                if (this->QueryObjectPrimitives(context, object, frame) != 0)
                    result = 1;
            }
            objects.Advance();
        }
    }
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    TerrainContactHandler response = {context.handler, 0, false};
    if (QueryLevel(context.source, 0, context.src_prim, context.projection, context.previous.component, world, mask, 0, frame, response) != 0)
        result = 1;
    return result;
}

uint32 CollisionState::ResolveTerrainSweep(ObjectSlot *source, uint16 *output, TerrainSweep &sweep, SweepProjection &projection, const sint16 *previous, uint32 mask, uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060f3c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    CollisionVector input;
    input.x = (uint32)projection.sphere.center.xyz.x;
    input.y = (uint32)projection.sphere.center.xyz.y;
    input.z = (uint32)projection.sphere.center.xyz.z;
    sweep.callback_token = TerrainSweep::collect_terrain;
    this->ResetContacts();
    uint32 root = game_progress.level_bindings.Level().root;
    TerrainContactHandler response = {0, 0, true};
    QueryLevel(source, sweep.contact.id, sweep.contact.primitive, projection, previous, level_res.Terrain(root), mask, flags | 8, frame, response);
    uint32 radius = projection.sphere.radius;
    CollisionVector correction;
    this->Resolve(correction, input, radius);
    uint32 x = correction.x;
    bool tiny = x + 2 < 5;
    if (tiny)
    {
        sint32 y = (sint32)correction.y;
        tiny = y >= -2 && y < 3;
    }
    if (tiny)
    {
        sint32 z = (sint32)correction.z;
        tiny = z >= -2 && z < 3;
    }
    if (tiny)
    {
        correction.x = 0;
        correction.y = 0;
        correction.z = 0;
    }
    output[0] = (uint16)correction.x;
    output[1] = (uint16)correction.y;
    output[2] = (uint16)correction.z;
    return output[2];
}

uint32 CollisionState::QueryCameraTerrain(uint16 (&output)[3], const uint16 (&position)[3], const uint16 (&target)[3], uint32 radius, uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061078, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    SweepProjection projection;
    SweepSphere &sphere = projection.sphere;
    sint16 previous[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sphere.center.component[axis] = (sint16)position[axis];
    }
    sphere.radius = (uint16)radius;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = (sint16)target[axis];
    }
    TerrainSweep sweep = {0};
    projection.trailing[0] = frame + 0x18;
    projection.trailing[1] = frame + 0x40;
    projection.trailing[2] = TerrainSweep::collect_terrain;
    return this->ResolveTerrainSweep(0, output, sweep, projection, previous, mask, 0, frame);
}

uint32 CollisionState::TerrainTraceMask(ObjectSlot *object)
{
    FUNCTION_MARKER(0x800622c0, "SLUS_008.06");
    uint32 result = ObjectSlot::ObjectCollisionMask(object);
    return (result & 0xff3fff3f) | 0x2020;
}

uint32 CollisionState::TraceObjectTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], ObjectSlot *object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800622ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 flags = TerrainTraceMask(object);
    return TraceTerrain(terrain, end, start, 1, object, flags, frame);
}

uint32 CollisionState::TraceCameraTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], ObjectSlot *object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80062358, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    return TraceTerrain(terrain, end, start, 1, object, 0x1c029e8, frame);
}

uint32 CollisionState::TraceTerrain(const TerrainHeader &terrain, uint16 end[4], const uint16 start[3], uint32 direction, ObjectSlot *object, uint32 face_mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006238c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 hit_face = 0;
    const uint32 stack_base = 0x1f8000a0;
    uint32(&nodes)[(0x400 - 0xa0) / 4] = geometry_workspace.col.trace_stack.nodes;
    nodes[0] = stack_base;
    uint32 root = terrain.root;
    uint32 cursor = 1;
    nodes[cursor] = root;
    if (root == stack_base + 4)
        return hit_face;
    FaceTraceScratch &scratch = geometry_workspace.col.face.work;
    do
    {
        if (cursor == 0)
            abort();
        uint32 node = nodes[cursor];
        TerrainNode &branch = level_res.Node(node);
        uint32 node_flags = branch.flags;
        --cursor;
        if ((node_flags & 2) != 0)
        {
            uint32 index = 0;
            const uint32 first_face = branch.first_child_or_faces;
            const LevelCollisionFace *faces = level_res.TerrainFaces(terrain, branch);
            uint32 count = branch.face_count;
            branch.flags = (uint8)(node_flags | 0x40);
            while (index < count)
            {
                uint32 face = first_face + index * (uint32)sizeof(LevelCollisionFace);
                bool end_below_limit = false;
                {
                    const LevelCollisionFace &polygon = faces[index];
                    uint32 face_flags = polygon.material;
                    uint32 mask = face_mask;
                    if (((uint32(1) << (face_flags & 0x1f)) & mask) != 0)
                        goto NextFace;
                    uint32 n_idx = (uint32)polygon.normal;
                    const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
                    DecodeNormal(n_idx, ns, scratch.normal.component);
                    uint32 vertex_idx = (uint16)polygon.indices[0];
                    const TerrainVertex *vertices = level_res.TerrainVertices(terrain);
                    if (vertex_idx >= terrain.vertex_count)
                        abort();
                    const TerrainVertex *vertex = vertices + vertex_idx;
                    const Vector3s point0 = {
                        {vertex->x, vertex->y, vertex->z}
                    };
                    scratch.SetBasis((const sint16 *)end, (const sint16 *)start, point0);
                    SetRotMatrix(&scratch.basis);
                    xport_gte_write_data(0, ((uint16)scratch.normal.xyz.x | ((uint32)(uint16)scratch.normal.xyz.y << 16)));
                    xport_gte_write_data(1, ((uint16)scratch.normal.xyz.z | ((uint32)(uint16)scratch.normal.xyz.aux << 16)));
                    xport_gte_execute(0x486012);
                    scratch.end_distance = (sint32)xport_gte_read_data(25);
                    scratch.start_distance = (sint32)xport_gte_read_data(26);
                    scratch.plane = xport_gte_read_data(27);
                    uint32 cur_dir = direction;
                    if (cur_dir != 0)
                    {
                        sint32 end_plane_dist = scratch.end_distance;
                        if (end_plane_dist > 0)
                        {
                            end_below_limit = end_plane_dist < 6;
                            goto ForwardTolerance;
                        }
                        if (scratch.start_distance < 0)
                            goto RecheckForward;
                    }
                    else
                    {
                        if (scratch.end_distance < 0)
                            goto RecheckDirection;
                        if (scratch.start_distance > 0)
                            goto RecheckDirection;
                    }
                    uint32 plane_constant = scratch.plane;
                    if (CollisionState::IntersectSegmentPlane(scratch.point, (const sint16 *)start, (const sint16 *)end, scratch.normal.component, plane_constant) == 0)
                        goto RecheckDirection;
                    uint32 v1_idx = (uint16)polygon.indices[1];
                    uint32 v2_idx = (uint16)polygon.indices[2];
                    if (v1_idx >= terrain.vertex_count || v2_idx >= terrain.vertex_count)
                        abort();
                    const TerrainVertex *v1 = vertices + v1_idx;
                    const TerrainVertex *v2 = vertices + v2_idx;
                    const Vector3s point1 = {
                        {v1->x, v1->y, v1->z}
                    };
                    const Vector3s point2 = {
                        {v2->x, v2->y, v2->z}
                    };
                    if (PointInsideTriangle(point0, point1, point2, scratch.point, scratch.normal.component) == 0)
                        goto NextFace;
                    face_flags = polygon.material;
                    if ((face_flags & 0xe) == 6 && object != 0)
                    {
                        uint32 material = game_progress.level_bindings.Level().SurfaceMaterial(face_flags).flags;
                        uint32 flags = object->state.render.flags;
                        flags = (material & 0x10) != 0 ? flags | 0x40000000 : flags & 0xbfffffff;
                        object->state.render.flags = flags;
                        ObjectSlot *player = &player_lifecycle.default_slot;
                        bool is_player = object == player;
                        bool save_contact = !is_player;
                        if (is_player)
                        {
                            uint32 x = (uint16)scratch.point[0];
                            sint32 start_x = (sint16)(uint16)start[0];
                            uint32 y = (uint16)scratch.point[1];
                            uint32 dx = (uint32)(sint32)(sint16)x - (uint32)start_x;
                            sint32 start_y = (sint16)(uint16)start[1];
                            uint32 z = (uint16)scratch.point[2];
                            uint32 dy = (uint32)(sint32)(sint16)y - (uint32)start_y;
                            sint32 start_z = (sint16)(uint16)start[2];
                            uint32 dz = (uint32)(sint32)(sint16)z - (uint32)start_z;
                            uint32 mode = object->state.behavior.player.mode;
                            uint32 squared = dx * dx + dy * dy + dz * dz;
                            save_contact = mode == 2 || (sint32)squared <= 0xffff;
                        }
                        if (save_contact)
                        {
                            object->state.render.surface.SetFace(face);
                            memcpy(object->state.render.terrain_pos.component, scratch.point, sizeof(object->state.render.terrain_pos.component));
                        }
                        if (is_player)
                        {
                            face_flags = polygon.material;
                            if ((face_flags & 1) == 0)
                            {
                                material = game_progress.level_bindings.Level().SurfaceMaterial(face_flags).flags;
                                if ((material & 1) != 0)
                                {
                                    hit_face = face;
                                    memcpy(end, scratch.point, sizeof(scratch.point));
                                }
                            }
                        }
                        goto NextFace;
                    }
                    face_flags = polygon.material;
                    if ((face_flags & 1) != 0 && (face_flags & 0xe) == 0xa && object != 0)
                    {
                        sint32 event_idx = polygon.terrain_sequence;
                        if (event_idx >= 0)
                        {
                            sint32 height = object->state.render.pose.pos.xyz.z;
                            uint32 hit_z = (uint16)scratch.point[2];
                            if (height - 8 < (sint16)hit_z)
                            {
                                uint32 sequence = level_res.TerrainSequence(terrain, (uint32)event_idx);
                                script_suspension.RunObjectScript(object, sequence + 4, frame);
                            }
                            goto NextFace;
                        }
                    }
                    {
                        hit_face = face;
                        memcpy(end, scratch.point, sizeof(scratch.point));
                    }
                    goto SkipGroup;
                }
            RecheckDirection:
                if (direction == 0)
                    goto ReverseTolerance;
            RecheckForward:
                end_below_limit = scratch.end_distance < 6;
            ForwardTolerance:
                if (!end_below_limit)
                    goto SkipGroup;
                if (scratch.start_distance < -5)
                    goto SkipGroup;
                if (direction != 0)
                    goto NextFace;
            ReverseTolerance:
                if (scratch.end_distance < -5)
                    goto SkipGroup;
                if (scratch.start_distance < 6)
                    goto NextFace;
            SkipGroup:
                index = LastFaceInGroup(faces, index, count);
            NextFace:
                ++index;
            }
        }
        else
        {
            uint32 children[2];
            children[0] = branch.first_child_or_faces;
            sint32 saved_end_x = (sint16)(uint16)end[0];
            sint32 child0_max_x = level_res.Node(children[0]).maximum.xyz.x;
            children[1] = branch.second_child;
            for (uint32 child = 0; child < 2; ++child)
            {
                const TerrainNode &bounds = level_res.Node(children[child]);
                bool intersects = true;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    sint32 endpoint = child == 0 && axis == 0 ? saved_end_x : (sint16)(uint16)end[axis];
                    sint32 high = child == 0 && axis == 0 ? child0_max_x : bounds.maximum.component[axis];
                    if (high < endpoint)
                    {
                        sint32 other = (sint16)(uint16)start[axis];
                        if (high < other)
                        {
                            intersects = false;
                            break;
                        }
                    }
                    sint32 low = bounds.minimum.component[axis];
                    if (endpoint < low)
                    {
                        sint32 other = (sint16)(uint16)start[axis];
                        if (other < low)
                        {
                            intersects = false;
                            break;
                        }
                    }
                }
                if (intersects)
                {
                    if (++cursor >= sizeof(nodes) / sizeof(nodes[0]))
                        abort();
                    nodes[cursor] = children[child];
                }
            }
        }
    } while (nodes[cursor] != stack_base + cursor * 4);
    return hit_face;
}

uint32 CollisionState::QueryTerrainContact(ObjectSlot &source, TerrainWorkspace &work, const ObjectEventHandler &callback, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800635fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    TerrainSweep &context = work.sweep;
    uint32 flags = ObjectSlot::ObjectCollisionMask(&source);
    if (callback.Empty())
        return 0;
    bool collect = callback.Token() == TerrainSweep::collect_terrain;
    TerrainContactHandler response = {0, collect ? 0 : &callback, collect};
    return QueryLevel(&source, context.contact.id, context.contact.primitive, work.projection, work.start.component, level_res.Terrain(level), flags, 0, frame, response);
}

uint32 CollisionState::QueryLevel(ObjectSlot *source, const uint32 &sphere_id, uint32 original_prim_val, SweepProjection &projection, const sint16 *previous, const TerrainHeader &terrain, uint32 flags, uint32 options, uint32 guest_stack, TerrainContactHandler response)
{
    FUNCTION_MARKER(0x80063664, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    SweepSphere &current = projection.sphere;
    ContactPacket &outgoing = geometry_workspace.col.level.outgoing;
    const uint32 original_flags = flags;
    const uint32 original_options = options;
    const ContactParticipant src_contact = ContactParticipant::From(source);
    uint32 seen_sequences[2] = {0, 0};
    uint16 original_pos[3];
    uint16 search_center[3];
    uint16 displacement[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 cur_coord = current.center.component[axis];
        sint32 prev_coord = previous[axis];
        search_center[axis] = (uint16)((cur_coord + prev_coord) >> 1);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 cur_coord = (uint16)current.center.component[axis];
        uint32 prev_coord = (uint16)previous[axis];
        displacement[axis] = (uint16)(cur_coord - prev_coord);
    }
    uint32 distance = VectorLengthApprox((uint32)(sint32)(sint16)displacement[0], (uint32)(sint32)(sint16)displacement[1], (uint32)(sint32)(sint16)displacement[2]);
    uint32 radius = current.radius;
    CollisionGeometry &geometry = geometry_workspace.col.level.geometry;
    uint32 value = terrain.ns;
    geometry.ns = value;
    value = terrain.vertices;
    uint32 contact_found = 0;
    geometry.vertices = value;
    value = (uint16)current.center.xyz.x;
    uint32 event_count = 0;
    uint32 face_detail;
    original_pos[0] = (uint16)value;
    uint32 expanded = (uint32)((sint32)((distance << 3) + distance) >> 3);
    value = (uint16)current.center.xyz.y;
    original_pos[1] = (uint16)value;
    value = (uint16)current.center.xyz.z;
    expanded += radius;
    original_pos[2] = (uint16)value;
    const uint32 stack_base = 0x1f8002d0;
    uint32(&nodes)[(0x400 - 0x2d0) / 4] = geometry_workspace.col.sweep_stack.nodes;
    nodes[0] = stack_base;
    uint32 root = terrain.root;
    uint32 pending = 1;
    nodes[pending] = root;
    if (root == stack_base + 4)
        return contact_found;
    const uint32 original_search_radius = (uint32)((sint32)(expanded << 16) >> 16);
    do
    {
        if (pending == 0)
            abort();
        uint32 node = nodes[pending];
        TerrainNode &branch = level_res.Node(node);
        uint32 node_flags = branch.flags;
        --pending;
        if ((node_flags & 2) != 0)
        {
            uint32 index = 0;
            const uint32 first_face = branch.first_child_or_faces;
            const LevelCollisionFace *faces = level_res.TerrainFaces(terrain, branch);
            uint32 count = branch.face_count;
            branch.flags = (uint8)(node_flags | 0x40);
            if (count != 0)
            {
                do
                {
                    uint32 primitive = first_face + index * (uint32)sizeof(LevelCollisionFace);
                    const LevelCollisionFace &face = faces[index];
                    uint32 type = face.material;
                    flags = original_flags;
                    if (((1u << (type & 31)) & flags) == 0)
                    {
                        geometry.face = primitive;
                        options = original_options;
                        CollisionMesh mesh(geometry.vertices, terrain.vertex_count, level_res.Normals(geometry.ns, terrain.n_count));
                        uint32 result = QueryPlaneIntersection(current, projection.trailing, previous, face, mesh, outgoing.projected, face_detail, options);
                        if ((sint32)result > 0)
                        {
                            type = face.material;
                            uint32 category = type & 0xe;
                            bool contact_event = true;
                            if ((type & 1) != 0 && (category == 4 || category == 10))
                            {
                                ObjectSlot *player = &player_lifecycle.default_slot;
                                bool allow_sequence = true;
                                if (source == player)
                                {
                                    allow_sequence = sphere_id == 0;
                                }
                                if (allow_sequence && ((category == 4 && result == 2) || category == 10))
                                {
                                    sint32 sequence_idx = face.terrain_sequence;
                                    if (sequence_idx >= 0)
                                    {
                                        uint32 first_seen = seen_sequences[0];
                                        uint32 sequence = level_res.TerrainSequence(terrain, (uint32)sequence_idx);
                                        if (first_seen != sequence)
                                        {
                                            uint32 second_seen = seen_sequences[1];
                                            sint32 slot = (sint32)(event_count << 16) >> 16;
                                            if (second_seen != sequence && slot < 2 && source != 0)
                                            {
                                                ++event_count;
                                                seen_sequences[(uint32)slot] = sequence;
                                                sequence_idx = face.terrain_sequence;
                                                sequence = level_res.TerrainSequence(terrain, (uint32)sequence_idx);
                                                script_suspension.RunObjectScript(source, sequence + 4, frame);
                                            }
                                        }
                                    }
                                }
                                for (uint32 axis = 0; axis < 3; ++axis)
                                {
                                    value = original_pos[axis];
                                    current.center.component[axis] = (sint16)value;
                                }
                                contact_event = false;
                            }
                            else if ((type & 1) != 0 && category == 12)
                            {
                                uint32 sequence_idx = (uint32)face.terrain_sequence;
                                uint32 sequence = level_res.TerrainSequence(terrain, (uint32)sequence_idx);
                                ObjectSlot::Checked(source).state.render.pending_sequence = sequence + 4;
                                contact_event = false;
                            }
                            if (contact_event)
                            {
                                outgoing.flags = 0;
                                uint32 kind = result == 2 ? 0x10 : (result == 3 ? 0x20 : 8);
                                outgoing.flags = kind;
                                outgoing.kind = 1;
                                outgoing.other_kind = 3;
                                uint32 original_prim = original_prim_val;
                                uint32 original_x = original_pos[0];
                                outgoing.other_prim = primitive;
                                outgoing.recipient = src_contact;
                                outgoing.other = ContactParticipant::From(0);
                                outgoing.primitive = original_prim;
                                uint32 coord = (uint16)current.center.xyz.x;
                                outgoing.delta.vx = (sint16)(coord - original_x);
                                coord = (uint16)current.center.xyz.y;
                                uint32 original_coord = original_pos[1];
                                outgoing.delta.vy = (sint16)(coord - original_coord);
                                coord = (uint16)current.center.xyz.z;
                                original_coord = original_pos[2];
                                uint32 detail = face_detail & 0xffff;
                                outgoing.point.vx = (sint16)detail;
                                outgoing.delta.vz = (sint16)(coord - original_coord);
                                if (response.sweep || response.collect || response.event)
                                {
                                    ObjectSlot *recipient = source;
                                    if (recipient)
                                        recipient->contact.Publish(outgoing);
                                    if (response.sweep)
                                        response.sweep(recipient, &game_progress, frame);
                                    else if (response.collect)
                                        this->AddContact(source, outgoing, frame);
                                    else
                                        response.event->Invoke(recipient, &game_progress, 3, outgoing, frame);
                                }
                                contact_found = 1;
                            }
                        }
                        else if (result == 0xffffffff)
                        {
                            index = LastFaceInGroup(faces, index, count);
                        }
                        options = original_options;
                        if ((options & 8) != 0)
                        {
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                value = original_pos[axis];
                                current.center.component[axis] = (sint16)value;
                            }
                        }
                    }
                    ++index;
                } while ((sint32)index < (sint32)count);
            }
        }
        else
        {
            uint32 child0 = branch.first_child_or_faces;
            uint32 search_radius = original_search_radius;
            uint32 child1 = branch.second_child;
            if (level_res.Node(child0).OverlapsSphere(search_center, search_radius) != 0)
            {
                if (++pending >= sizeof(nodes) / sizeof(nodes[0]))
                    abort();
                nodes[pending] = child0;
            }
            search_radius = original_search_radius;
            if (level_res.Node(child1).OverlapsSphere(search_center, search_radius) != 0)
            {
                if (++pending >= sizeof(nodes) / sizeof(nodes[0]))
                    abort();
                nodes[pending] = child1;
            }
        }
        value = nodes[pending];
    } while (value != stack_base + pending * 4);
    return contact_found;
}
