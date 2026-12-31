#include <string.h>

#include "game_functions.h"
#include "hd.h"
#include "psx.h"

typedef char SegmentTranslationOffset[offsetof(MATRIX, t) == 20 ? 1 : -1];

ObjectTranslation ObjectTranslation::FromVector(const SVECTOR &vector)
{
    ObjectTranslation offset = {
        {(uint16)vector.vx, (uint16)vector.vy, (uint16)vector.vz}
    };
    return offset;
}

uint32 ObjectPose::Translate(const ObjectTranslation &delta)
{
    uint32 result = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        result = (uint16)pos.component[i] + delta.axis[i];
        pos.component[i] = (sint16)result;
    }
    return result;
}

ObjectTranslation ObjectPose::MoveOnSlope(sint16 heading, sint16 local_y)
{
    SVECTOR input = {0, local_y, 0, 0};
    SVECTOR output;
    MATRIX basis;
    SetIdentityRotation(basis);
    RotateMatrixRowsZ((uint32)heading, basis);
    RotateMatrixRowsY((uint32)angles.euler.y, basis);
    RotateMatrixRowsX((uint32)angles.euler.x, basis);
    SetMatrixScaleFlag(basis, 0);
    ApplyMatrixSV(&basis, &input, &output);
    const ObjectTranslation delta = ObjectTranslation::FromVector(output);
    Translate(delta);
    return delta;
}

void ObjectRenderState::ProjectMuzzle(SVECTOR &offset, sint16 (&position)[3]) const
{
    SVECTOR transformed;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrices), &offset, &transformed);
    const ObjectTranslation delta = ObjectTranslation::FromVector(transformed);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        position[axis] = (sint16)((uint16)pose.pos.component[axis] + delta.axis[axis]);
    }
}

static void TranslateMatrixRange(SegmentMatrixSlot matrix, sint32 count, const ObjectTranslation &delta)
{
    SegmentMatrixSlot end = matrix.Advance(count);
    while (end.Beyond(matrix))
    {
        MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrix);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 change = ((sint16)delta.axis[axis]);
            transform.t[axis] += change;
        }
        matrix = matrix.Advance(1);
    }
}

void ObjectPose::RotateSegmentOffset(const sint16 (&basis)[3][3], const sint16 (&offset)[3])
{
    // each product is shifted before addition and each row is stored as a halfword
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = 0;
        for (uint32 component = 0; component < 3; ++component)
        {
            uint32 value = (uint32)offset[component];
            uint32 product = value * (uint32)basis[axis][component];
            sum += (uint32)((sint32)product >> 12);
        }
        pos.component[axis] = (sint16)sum;
    }
}

void ObjectPose::SetPositionFromTranslation(const sint32 (&translation)[3])
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pos.component[axis] = (sint16)translation[axis];
    }
}

static bool ContainsPrimitive(const CollisionArray &array, uint32 stride, uint32 primitive)
{
    if (array.count == 0)
        return false;
    uint32 end = array.records + array.count * stride;
    for (uint32 current = array.records; current < end; current += stride)
    {
        if (current == primitive)
            return true;
    }
    return false;
}

void ObjectRenderState::CapturePose()
{
    // frame, animation and the auxiliary angle word advance independently
    prev_pose.pos = pose.pos;
    prev_pose.angles.euler.x = pose.angles.euler.x;
    prev_pose.angles.euler.y = pose.angles.euler.y;
    prev_pose.angles.euler.z = pose.angles.euler.z;
    prev_pose.scale = pose.scale;
}

uint32 ObjectPool::CaptureObjectPoses() const
{
    FUNCTION_MARKER(0x8002B0F0, "SLUS_008.06");
    uint32 result = state_address;
    ActiveObjects active_objects(*this);
    while (active_objects.current)
    {
        ObjectRenderState &actor = active_objects.current->state.render;
        result = (uint16)actor.pose.pos.xyz.x;
        actor.CapturePose();
        active_objects.Advance();
    }
    return result;
}

uint32 ObjectRenderState::BuildSegments(SegmentMatrixSlot dst, const LevelModel &model)
{
    FUNCTION_MARKER(0x800315E8, "SLUS_008.06");
    uint32 scale[3];
    MATRIX &parent_matrix = geometry_workspace.attachment.parent;
    uint32 scaled = 0;
    uint32 seg = model.segs;
    SegmentMatrixSlot previous = matrices;
    sint32 rot_z = this->pose.angles.euler.z;
    this->matrices = dst;
    prev_matrices = previous;
    if (rot_z != 0 || this->pose.angles.euler.x != 0 || this->pose.angles.euler.y != 0)
        BuildRotationMatrix(this->pose.angles.euler.x, this->pose.angles.euler.y, this->pose.angles.euler.z, parent_matrix);
    else
    {
        ResetUnscaledRotation(parent_matrix);
    }
    if (this->pose.scale.xyz.x != 0x1000 || this->pose.scale.xyz.y != 0x1000 || this->pose.scale.xyz.z != 0x1000)
    {
        scaled = 1;
        scale[0] = (uint32)this->pose.scale.xyz.x;
        scale[1] = (uint32)this->pose.scale.xyz.y;
        scale[2] = (uint32)this->pose.scale.xyz.z;
        ScaleRotationColumns(parent_matrix, scale);
    }
    parent_matrix.t[0] = this->pose.pos.xyz.x;
    parent_matrix.t[1] = this->pose.pos.xyz.y;
    parent_matrix.t[2] = this->pose.pos.xyz.z;
    sint32 count = model.seg_count;
    if (count <= 0)
        return (uint32)count;
    MATRIX *output = game_progress.frame_buffers.MatrixSpan(dst, (uint32)count);
    uint32 index = 0;
    do
    {
        const ModelSegment &bone = level_res.Segment(seg);
        if (bone.last_face != -1 || bone.col != 0)
        {
            if ((bone.flags & 3) != 0)
            {
                pose.OrientSegment(bone, output[index], parent_matrix, scaled ? scale : 0);
            }
            else
            {
                CopySegmentMatrix(output[index], parent_matrix);
            }
            SetMatrixScaleFlag(output[index], (uint16)scaled);
        }
        count = model.seg_count;
        ++index;
        seg += 0x18;
    } while ((sint32)index < count);
    return 0;
}

uint32 ObjectRenderState::RefreshSegments(SegmentMatrixSlot dst, const LevelModel &model)
{
    FUNCTION_MARKER(0x800317F0, "SLUS_008.06");
    uint32 scale[3];
    uint32 scaled = 0;
    bool prepared = false;
    uint32 seg = model.segs;
    SegmentMatrixSlot previous = matrices;
    this->matrices = dst;
    prev_matrices = previous;
    sint32 count = model.seg_count;
    if (count <= 0)
        return (uint32)count;
    MATRIX *output = game_progress.frame_buffers.MatrixSpan(dst, (uint32)count);
    SegmentMatrixSlot prior_slot = previous;
    uint32 index = 0;
    do
    {
        const ModelSegment &bone = level_res.Segment(seg);
        if (bone.last_face != -1 || bone.col != 0)
        {
            if ((bone.flags & 3) != 0)
            {
                MATRIX &parent_matrix = geometry_workspace.segs.parent;
                if (!prepared)
                {
                    if (this->pose.angles.euler.z != 0 || this->pose.angles.euler.x != 0 || this->pose.angles.euler.y != 0)
                        BuildRotationMatrix(this->pose.angles.euler.x, this->pose.angles.euler.y, this->pose.angles.euler.z, parent_matrix);
                    else
                    {
                        ResetUnscaledRotation(parent_matrix);
                    }
                    if (this->pose.scale.xyz.x != 0x1000 || this->pose.scale.xyz.y != 0x1000 || this->pose.scale.xyz.z != 0x1000)
                    {
                        uint32 scale_x = (uint32)this->pose.scale.xyz.x;
                        scaled = 1;
                        scale[0] = scale_x;
                        scale[1] = (uint32)this->pose.scale.xyz.y;
                        scale[2] = (uint32)this->pose.scale.xyz.z;
                        ScaleRotationColumns(parent_matrix, scale);
                    }
                    parent_matrix.t[0] = this->pose.pos.xyz.x;
                    parent_matrix.t[1] = this->pose.pos.xyz.y;
                    uint32 pos_z = (uint32)this->pose.pos.xyz.z;
                    prepared = true;
                    parent_matrix.t[2] = (sint32)pos_z;
                }
                pose.OrientSegment(bone, output[index], parent_matrix, scaled ? scale : 0);
                SetMatrixScaleFlag(output[index], (uint16)scaled);
            }
            else
            {
                const MATRIX &prior = *game_progress.frame_buffers.MatrixSpan(prior_slot);
                CopySegmentMatrix(output[index], prior);
            }
        }
        prior_slot = prior_slot.Advance(1);
        count = model.seg_count;
        ++index;
        seg += 0x18;
    } while ((sint32)index < count);
    return 0;
}

uint32 ObjectRenderState::UpdatePoseFlags()
{
    FUNCTION_MARKER(0x80031EAC, "SLUS_008.06");
    uint32 prior_flags = this->render_flags;
    uint32 changed = (prior_flags << 1) & 0x80;
    bool different = pose.frame != prev_pose.frame || pose.animation != prev_pose.animation || pose.angles.euler.aux != prev_pose.angles.euler.aux;
    for (uint32 axis = 0; axis < 3 && !different; ++axis)
    {
        different = pose.pos.component[axis] != prev_pose.pos.component[axis] || pose.angles.component[axis] != prev_pose.angles.component[axis] || pose.scale.component[axis] != prev_pose.scale.component[axis];
    }
    if (different || this->matrices.Empty() || (prior_flags & 0x100) != 0)
        changed |= 0x40;
    uint32 result = (prior_flags & 0xfffffe3f) | changed;
    this->render_flags = result;
    return result;
}

void ObjectPose::OrientSegment(const ModelSegment &seg, MATRIX &matrix, MATRIX &parent_matrix, const uint32 *column_scale) const
{
    FUNCTION_MARKER(0x80031A14, "SLUS_008.06");
    sint16 origin[3];
    if (seg.translation.xyz.z != 0 || seg.PackedXY() != 0)
    {
        SetRotMatrix(&parent_matrix);
        xport_gte_write_data(0, seg.PackedXY());
        xport_gte_write_data(1, seg.PackedZParent());
        xport_gte_execute(0x486012);
        uint32 x = xport_gte_read_data(9);
        uint32 y = xport_gte_read_data(10);
        uint32 z = xport_gte_read_data(11);
        origin[0] = (sint16)(x + (uint16)this->pos.xyz.x);
        origin[1] = (sint16)(y + (uint16)this->pos.xyz.y);
        origin[2] = (sint16)(z + (uint16)this->pos.xyz.z);
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            origin[axis] = this->pos.component[axis];
        }
    }
    MATRIX oriented;
    oriented.t[0] = origin[0];
    oriented.t[1] = origin[1];
    oriented.t[2] = origin[2];
    sint16 seg_angles[3];
    uint32 flags = seg.flags;
    if ((flags & 1) != 0)
    {
        uint32 parent_x = (uint32)parent_matrix.m[0][2];
        uint32 parent_y = (uint32)parent_matrix.m[1][2];
        uint32 parent_z = (uint32)parent_matrix.m[2][2];
        uint32 angle = Atan2(parent_y, parent_z);
        uint32 square = parent_x * parent_x;
        seg_angles[0] = (sint16)(0u - angle);
        uint32 root = FixedSquareRoot12((uint32)((sint32)(0x01000000u - square) >> 12));
        angle = Atan2(parent_x, root);
        seg_angles[1] = (sint16)angle;
        seg_angles[2] = 0;
        MATRIX rotation;
        MATRIX inverse;
        BuildRotationMatrix(seg_angles[0], seg_angles[1], seg_angles[2], rotation);
        TransposeMatrix(&rotation, &inverse);
        uint32 target_x = (uint16)geometry_workspace.camera_target.xyz.x;
        uint32 ox = (uint16)origin[0];
        uint32 oy = (uint16)origin[1];
        uint32 oz = (uint16)origin[2];
        uint32 dx = target_x - ox;
        uint32 target_y = (uint16)geometry_workspace.camera_target.xyz.y;
        uint32 target_z = (uint16)geometry_workspace.camera_target.xyz.z;
        uint32 dy = target_y - oy;
        uint32 dz = target_z - oz;
        LoadRotationRows(inverse.m);
        xport_gte_write_data(0, (dx & 0xffff) | (dy << 16));
        xport_gte_write_data(1, (uint16)dz);
        xport_gte_execute(0x486012);
        uint32 x = xport_gte_read_data(9);
        uint32 y = xport_gte_read_data(10);
        uint32 z = xport_gte_read_data(11);
        // clipped texture coordinates reuse the high halfword at +0x6a
        geometry_workspace.model.clipped_y = (uint16)y;
        (void)z;
        uint32 turn_y = (uint32)(sint16)y;
        uint32 turn_x = (uint32)(sint16)x;
        angle = Atan2(turn_y, turn_x);
        seg_angles[2] = (sint16)(angle + 0x400);
        ResetUnscaledRotation(oriented);
        if (column_scale)
            ScaleRotationColumns(oriented, column_scale);
        angle = (uint32)seg_angles[2];
        if (angle != 0)
            RotateMatrixRowsZ(angle, oriented);
        angle = (uint32)seg_angles[1];
        if (angle != 0)
            RotateMatrixRowsY(angle, oriented);
        angle = (uint32)seg_angles[0];
        if (angle != 0)
            RotateMatrixRowsX(angle, oriented);
    }
    else
    {
        uint32 ox = (uint32)origin[0];
        uint32 target_x = (uint32)geometry_workspace.camera_target.xyz.x;
        uint32 target_y = (uint32)geometry_workspace.camera_target.xyz.y;
        uint32 delta_x = target_x - ox;
        uint32 oy = (uint32)origin[1];
        uint32 target_z = (uint32)geometry_workspace.camera_target.xyz.z;
        uint32 oz = (uint32)origin[2];
        uint32 delta_y = target_y - oy;
        uint32 delta_z = target_z - oz;
        uint32 length = ApproximatePlanarLength(delta_x, delta_y);
        uint32 angle = Atan2(delta_y, delta_x);
        seg_angles[2] = (sint16)(angle + 0x400);
        angle = Atan2(length, delta_z);
        seg_angles[0] = (sint16)(angle + 0xc00);
        ResetUnscaledRotation(oriented);
        if (column_scale)
            ScaleRotationColumns(oriented, column_scale);
        angle = (uint32)this->angles.euler.y;
        if (angle != 0)
            RotateMatrixRowsY(angle, oriented);
        angle = (uint32)seg_angles[0];
        if (angle != 0)
            RotateMatrixRowsX(angle, oriented);
        angle = (uint32)seg_angles[2];
        if (angle != 0)
            RotateMatrixRowsZ(angle, oriented);
    }
    CopySegmentMatrix(matrix, oriented);
}

uint32 ObjectRenderState::UpdateExtents()
{
    FUNCTION_MARKER(0x80031F5C, "SLUS_008.06");
    uint32 desc = this->resource;
    uint32 index = (uint32)this->model_idx;
    uint32 model = level_res.Resource(desc)->ModelEntry(index);
    const LevelModel &geometry = level_res.Model(model);
    if (level_res.UsesFixedExtents(geometry))
    {
        half_extent[0] = geometry.half_extent[0];
        half_extent[1] = geometry.half_extent[1];
        uint32 result = geometry.half_extent[2];
        half_extent[2] = (uint16)result;
        return result;
    }
    uint32 x = (uint32)(sint16)geometry.half_extent[0];
    uint32 y = (uint32)(sint16)geometry.half_extent[1];
    uint32 z = (uint32)(sint16)geometry.half_extent[2];
    if ((x | y | z) == 0 || (pose.angles.euler.x == 0 && pose.angles.euler.y == 0 && this->pose.angles.euler.z == 0))
    {
        this->half_extent[0] = (uint16)(x);
        this->half_extent[1] = (uint16)(y);
        this->half_extent[2] = (uint16)(z);
        return 0;
    }
    SetRotMatrix(game_progress.frame_buffers.MatrixSpan(this->matrices));
    uint32 packed_xy = (uint16)x | (y << 16);
    uint32 packed_z = (uint16)z;
    uint32 transformed[3];
    xport_gte_write_data(0, packed_xy);
    xport_gte_write_data(1, packed_z);
    xport_gte_execute(0x486012);
    uint32 extents[3] = {0, 0, 0};
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
    for (uint32 corner = 0; corner < 3; ++corner)
    {
        if (corner == 1)
        {
            packed_xy = (uint16)x | ((0u - y) << 16);
            packed_z = (uint16)z;
        }
        else
            packed_z = (uint16)(0u - z);
        if (corner != 0)
        {
            transformed[0] = xport_gte_read_data(25);
            transformed[1] = xport_gte_read_data(26);
            transformed[2] = xport_gte_read_data(27);
        }
        xport_gte_write_data(0, packed_xy);
        xport_gte_write_data(1, packed_z);
        xport_gte_execute(0x486012);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 mag = transformed[axis];
            if ((sint32)mag < 0)
                mag = 0u - mag;
            if ((sint32)extents[axis] < (sint32)mag)
                extents[axis] = mag;
        }
    }
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 mag = transformed[axis];
        if ((sint32)mag < 0)
            mag = 0u - mag;
        result = (sint32)extents[axis] < (sint32)mag ? 1u : 0u;
        if (result != 0)
            extents[axis] = mag;
    }
    this->half_extent[0] = (uint16)(extents[0]);
    this->half_extent[1] = (uint16)(extents[1]);
    this->half_extent[2] = (uint16)(extents[2]);
    return result;
}

uint32 ObjectRenderState::ReuseAnimatedSegments(SegmentMatrixSlot dst, const LevelModel &model)
{
    FUNCTION_MARKER(0x800330E4, "SLUS_008.06");
    SegmentMatrixSlot output = dst.Advance(1);
    SegmentMatrixSlot previous = matrices;
    this->matrices = output;
    prev_matrices = previous;
    sint32 seg_count = model.seg_count;
    uint32 slots = (uint32)(seg_count > 0 ? seg_count + 1 : 1);
    SegmentMatrixSlot prev_root = previous.Advance(-1);
    const MATRIX *prior = game_progress.frame_buffers.MatrixSpan(prev_root, slots);
    MATRIX *current = game_progress.frame_buffers.MatrixSpan(dst, slots);
    CopySegmentMatrix(current[0], prior[0]);
    sint32 count = model.seg_count;
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    do
    {
        CopySegmentMatrix(current[index + 1], prior[index + 1]);
        count = model.seg_count;
        ++index;
    } while ((sint32)index < count);
    return 0;
}

uint32 ObjectRenderState::TranslateSegmentMatrices(const ObjectTranslation &delta)
{
    FUNCTION_MARKER(0x8005f3a8, "SLUS_008.06");
    if (matrices.Empty())
        return 0;
    if (delta.axis[0] == 0 && delta.axis[1] == 0 && delta.axis[2] == 0)
        return 0;
    render_flags |= 0x100;
    uint32 model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    sint32 segs = level_res.Model(model).seg_count;
    TranslateMatrixRange(matrices, segs, delta);
    return 0;
}

uint32 ObjectRenderState::TranslatePreviousMatrices(const ObjectTranslation &delta, uint32 incoming_result)
{
    FUNCTION_MARKER(0x8005f47c, "SLUS_008.06");
    SegmentMatrixSlot matrix = prev_matrices;
    if (matrix.Empty())
        return incoming_result;
    uint32 model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    sint32 segs = level_res.Model(model).seg_count;
    // the previous transform pass also touches the following matrix slot
    TranslateMatrixRange(matrix, segs + 1, delta);
    return 0;
}

uint32 ObjectRenderState::FindContactSegment(uint32 primitive) const
{
    FUNCTION_MARKER(0x80076f60, "SLUS_008.06");
    const LevelModel &model = level_res.Model(level_res.Resource(resource)->ModelEntry((uint32)model_idx));
    uint32 entry = model.segs;
    uint32 end = entry + (uint32)model.seg_count * (uint32)sizeof(ModelSegment);
    uint32 result = 0;
    for (uint32 index = 0; entry < end; ++index, entry += sizeof(ModelSegment))
    {
        uint32 col = level_res.Segment(entry).col;
        if (col == 0)
            continue;
        const SegmentCollision &shapes = level_res.Collision(col);
        // shared primitive links select the last matching segment
        if (ContainsPrimitive(shapes.spheres, sizeof(CollisionSphere), primitive) || ContainsPrimitive(shapes.faces, sizeof(LevelCollisionFace), primitive) || ContainsPrimitive(shapes.boxes, sizeof(CollisionBox), primitive))
            result = index;
    }
    return result;
}

void FrameBuffers::BuildObjectMatrices()
{
    FUNCTION_MARKER(0x800322CC, "SLUS_008.06");
    SegmentMatrixSlot matrices = matrix_cursor;
    ActiveObjects active_objects(ObjectPool::ForLevel());
    geometry_workspace.camera_target.xyz.x = (sint16)game_progress.camera_aim.position.xyz.x;
    geometry_workspace.camera_target.xyz.y = (sint16)game_progress.camera_aim.position.xyz.y;
    geometry_workspace.camera_target.xyz.z = (sint16)game_progress.camera_aim.position.xyz.z;
    while (active_objects.current)
    {
        ObjectRenderState &actor = active_objects.current->state.render;
        actor.UpdatePoseFlags();
        uint32 desc = actor.resource;
        uint32 index = (uint32)actor.model_idx;
        uint32 model = level_res.Resource(desc)->ModelEntry(index);
        const LevelModel &geometry = level_res.Model(model);
        uint32 count = (uint32)geometry.seg_count;
        SegmentMatrixSlot required_end = matrices.Advance(geometry.seg_count + 1);
        if (required_end.Beyond(matrix_limit))
            actor.matrices.Clear();
        else
        {
            bool billboard = (level_res.Resource(desc)->flags & 0x40) != 0 && count == 1;
            bool animated = false;
            bool recompute = true;
            MATRIX *billboard_matrix = 0;
            if (billboard)
            {
                uint32 target_x = (uint32)geometry_workspace.camera_target.xyz.x;
                uint32 ox = (uint32)actor.pose.pos.xyz.x;
                uint32 target_y = (uint32)geometry_workspace.camera_target.xyz.y;
                uint32 dx = target_x - ox;
                uint32 oy = (uint32)actor.pose.pos.xyz.y;
                uint32 target_z = (uint32)geometry_workspace.camera_target.xyz.z;
                uint32 dy = target_y - oy;
                uint32 oz = (uint32)actor.pose.pos.xyz.z;
                uint32 dz = target_z - oz;
                uint32 length = ApproximatePlanarLength(dx, dy);
                uint32 angle = Atan2(dy, dx);
                sint16 angles[3];
                angles[0] = (sint16)(angle + 0x400);
                angle = Atan2(length, dz);
                angles[2] = (sint16)(angle + 0xc00);
                angles[1] = 0;
                billboard_matrix = &geometry_workspace.segs.transforms[0];
                BuildRotationMatrix(angles[0], angles[1], angles[2], *billboard_matrix);
                billboard_matrix->t[0] = actor.pose.pos.xyz.x;
                billboard_matrix->t[1] = actor.pose.pos.xyz.y;
                sint32 z = actor.pose.pos.xyz.z;
                SetMatrixScaleFlag(*billboard_matrix, 0);
                billboard_matrix->t[2] = z;
                SegmentMatrixSlot previous = actor.matrices;
                actor.matrices = matrices;
                actor.prev_matrices = previous;
            }
            else
            {
                animated = level_res.Resource(desc)->anims != 0;
                recompute = (actor.render_flags & 0x40) != 0;
                if (animated)
                {
                    if (recompute)
                        active_objects.current->BuildAnimatedSegments(desc, matrices, model);
                    else
                        actor.ReuseAnimatedSegments(matrices, geometry);
                }
                else if (recompute)
                    actor.BuildSegments(matrices, geometry);
                else
                    actor.RefreshSegments(matrices, geometry);
            }
            if (recompute)
            {
                MATRIX &transform = billboard ? *billboard_matrix : *MatrixSpan(matrices);
                if ((geometry.center[0] | ((uint32)geometry.center[1] << 16)) != 0 || (sint16)geometry.center[2] != 0)
                {
                    SetRotMatrix(&transform);
                    xport_gte_write_data(0, (geometry.center[0] | ((uint32)geometry.center[1] << 16)));
                    xport_gte_write_data(1, (geometry.center[2] | ((uint32)(uint16)geometry.radius << 16)));
                    xport_gte_execute(0x486012);
                    uint32 rotated_center[3];
                    rotated_center[0] = xport_gte_read_data(25);
                    rotated_center[1] = xport_gte_read_data(26);
                    rotated_center[2] = xport_gte_read_data(27);
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        actor.center[axis] = rotated_center[axis] + (uint32)transform.t[axis];
                    }
                }
                else
                {
                    actor.center[0] = (uint32)transform.t[0];
                    actor.center[1] = (uint32)transform.t[1];
                    actor.center[2] = (uint32)transform.t[2];
                }
            }
            if (billboard)
            {
                MATRIX &destination = *MatrixSpan(matrices);
                CopySegmentMatrix(destination, *billboard_matrix);
                matrices = matrices.Advance(1);
            }
            else
            {
                matrices = matrices.Advance(geometry.seg_count + (animated ? 1 : 0));
            }
        }
        uint32 changed = actor.render_flags & 0xc0;
        if (changed == 0x40)
        {
            if (active_objects.current != &player_lifecycle.default_slot)
            {
                desc = actor.resource;
                index = (uint32)actor.model_idx;
                uint32 sel = level_res.Resource(desc)->ModelEntry(index);
                const LevelModel &extent_model = level_res.Model(sel);
                sint32 maximum = (sint16)extent_model.half_extent[2];
                if (maximum < (sint16)extent_model.half_extent[1])
                    maximum = (sint16)extent_model.half_extent[1];
                if (maximum < (sint16)extent_model.half_extent[0])
                    maximum = (sint16)extent_model.half_extent[0];
                uint16 expanded = (uint16)((uint32)maximum + (uint32)(maximum >> 1));
                actor.half_extent[2] = expanded;
                actor.half_extent[1] = expanded;
                actor.half_extent[0] = expanded;
            }
        }
        else if (changed == 0x80)
            actor.UpdateExtents();
        active_objects.Advance();
    }
    matrix_cursor = matrices;
}

uint32 PlayerLifecycle::DrawPlayerProps(const MATRIX &scene, ObjectSlot &parent, uint32 packets, uint32 incoming_order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006c110, "SLUS_008.06");
    uint32 frame = guest_stack - 0x1c0;
    ObjectSlot *context = &player_lifecycle.default_slot;
    const PlayerState &state = player_lifecycle.asset.runtime;
    uint32 order_table = incoming_order_table;
    for (uint32 slot = 0; slot < 3; ++slot)
    {
        const PlayerProp &prop = state.props[slot];
        if (memcmp(prop.name, "________", sizeof(prop.name)) == 0)
            continue;
        uint32 resource = level_res.FindByName((const uint8 *)prop.name);
        if (resource == 0)
            continue;
        ObjectSlot *object = player_lifecycle.objects.props[slot];
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        if (object != 0)
        {
            ObjectSlot &prop_slot = *object;
            ObjectRenderState &actor = prop_slot.state.render;
            if (actor.matrices.Empty())
                continue;
            context = &player_lifecycle.default_slot;
            uint32 generation = context->state.render.pose.animation;
            if (prop_slot.state.behavior.prop_owner_anim != generation)
                actor.pose.animation = (uint16)(0);
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
            uint32 index = prop.seg;
            SegmentMatrixSlot parent_matrices = parent.state.render.matrices;
            const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(parent_matrices.Advance((sint32)index));
            actor.pose.SetPositionFromTranslation(transform.t);
            MatrixToEulerAngles(transform, actor.pose.angles.component, 0x15);
            SegmentMatrixSlot matrices = actor.matrices;
            SegmentMatrixSlot saved = actor.prev_matrices;
            prop_slot.BuildAnimatedSegments(resource, matrices.Advance(-1), model);
            actor.prev_matrices = saved;
            actor.SetObjectLightMatrices(0);
            uint32 saved_packets = packets;
            hd_capture_actor(actor, level_res.Resource(actor.resource)->ModelEntry((uint32)actor.model_idx), 0, slot + 1);
            actor.RenderProjectedModel(scene, saved_packets, order_table, 0, 0x2710, frame, 0);
        }
        else
        {
            uint32 index = prop.seg;
            const ObjectRenderState &parent_actor = parent.state.render;
            const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(parent_actor.matrices.Advance((sint32)index));
            ObjectRenderState actor = {};
            actor.resource = resource;
            actor.pose.SetPositionFromTranslation(transform.t);
            MATRIX temporary;
            CopySegmentMatrix(temporary, transform);
            actor.light_idx = parent_actor.light_idx;
            actor.SetObjectLightMatrices(&temporary);
            uint32 saved_packets = packets;
            hd_capture_actor(actor, model, &temporary, slot + 1);
            actor.RenderProjectedModel(scene, saved_packets, order_table, 0, 0x2710, frame, &temporary);
            if (game_progress.model_reflection_plane == 0)
                continue;
            if ((parent.state.render.flags & 0x20000000) == 0)
            {
                uint32 owner = parent.state.render.resource;
                if ((level_res.Resource(owner)->event_flags & 0x800000) == 0)
                    continue;
            }
            const ModelReflectionPlane *plane = game_progress.model_reflection_plane;
            saved_packets = packets;
            actor.RenderProjectedModel(scene, saved_packets, order_table, plane, 0x2710, frame, &temporary);
        }
    }
    return 0;
}
