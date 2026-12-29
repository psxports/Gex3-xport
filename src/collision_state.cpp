#include <string.h>

#include "object_pool.h"
#include "collision_state.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "psx.h"

CollisionState col_state;

void CollisionState::UpdateGroundContacts(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002B9D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x58;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    ActiveObjects active_objects(ObjectPool::ForLevel());
    while (active_objects.current)
    {
        ObjectSlot *object = active_objects.current;
        uint32 flags = object->state.render.event_flags;
        bool probe = false;
        if ((flags & 0x40) != 0)
        {
            flags = object->state.render.flags;
            probe = (flags & 0x200) != 0 && (flags & 0x18000000) != 0x08000000;
        }
        if (!probe)
        {
            ObjectSlot *player = &player_lifecycle.default_slot;
            if (object == player && object->state.behavior.player.mode != 7)
                probe = (object->state.behavior.player.flags & 0x1000) == 0;
        }
        if (probe)
        {
            flags = object->state.render.flags;
            if ((flags & 0x10000000) != 0)
            {
                for (uint32 component = 0; component < 3; ++component)
                {
                    SegmentMatrixSlot matrix = object->state.render.matrices;
                    uint32 position = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(1))->t[component];
                    ray_end[component] = (sint16)(position);
                    ray_origin[component] = (sint16)(position);
                }
            }
            else
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    ray_end[axis] = object->state.render.pose.pos.component[axis];
                    ray_origin[axis] = ray_end[axis];
                }
            }
            uint32 desc = object->state.render.resource;
            flags = level_res.Resource(desc)->flags;
            uint32 z = (uint16)ray_end[2];
            if ((flags & 0x400) != 0)
            {
                uint32 height = (uint16)object->state.behavior.shadow_scale.height;
                z -= height;
            }
            else
                z -= 0x500;
            ray_end[2] = (sint16)(z);
            z = (uint16)ray_origin[2];
            ObjectSlot *player = &player_lifecycle.default_slot;
            ray_origin[2] = (sint16)(z + 0x100);
            if (object == player)
            {
                query.flags = 0x1f;
                uint32 mode = object->state.behavior.player.mode;
                if (mode == 2)
                    ray_origin[2] = (sint16)(z + 0x200);
            }
            else
                query.flags = 0x17;
            query.point = ray_end;
            query.source = object;
            query.origin = ray_origin;
            flags = object->state.render.flags;
            object->state.render.flags = flags | 0x40;
            QueryObjectBuckets(query, &game_progress, frame);
            flags = object->state.render.flags & 0xffffffbf;
            object->state.render.flags = flags;
            uint32 type = query.kind;
            if (type != 0)
            {
                if (type == 1)
                {
                    object->state.render.surface_n.xyz.x = 0;
                    object->state.render.surface_n.xyz.y = 0;
                    object->state.render.surface_n.xyz.z = (sint16)0x1000;
                }
                else
                {
                    bool special = false;
                    if (type == 3)
                    {
                        uint32 face = query.primitive;
                        special = (level_res.CollisionFace(face).material & 0x801) == 0x800;
                    }
                    if (special)
                        flags |= 0x200000;
                    else
                        flags = object->state.render.flags & 0xffdfffff;
                    object->state.render.flags = flags;
                    uint32 normal = (uint16)query.normal.xyz.x;
                    object->state.render.surface_n.xyz.x = (sint16)normal;
                    normal = (uint16)query.normal.xyz.y;
                    object->state.render.surface_n.xyz.y = (sint16)normal;
                    normal = (uint16)query.normal.xyz.z;
                    object->state.render.surface_n.xyz.z = (sint16)normal;
                }
            }
            player = &player_lifecycle.default_slot;
            if (object == player)
                player_lifecycle.SaveGroundQuery(query);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                object->state.render.ground_pos.component[axis] = ray_end[axis];
            }
        }
        flags = object->state.render.flags & 0xf7ffffff;
        object->state.render.flags = flags;
        active_objects.Advance();
    }
}

bool ContactPacket::RequiresSeparation(TerrainResponse terrain) const
{
    switch (other_kind)
    {
        case 1:
            return (level_res.ContactSphere(other_prim).flags & 0x2000) != 0;
        case 2:
            return (level_res.CollisionFace(other_prim).material & 15) != 8;
        case 3:
            return terrain == AlwaysSeparate || (level_res.CollisionFace(other_prim).material & 15) != 8;
        case 5:
            return (level_res.CollisionBoxes(other_prim, 1)->flags & 0x2000) != 0;
        default:
            return false;
    }
}

bool ContactPacket::AllowsDamage() const
{
    if (!primitive)
        return false;
    // both original load widths test bit 15 of the first halfword
    switch (kind)
    {
        case 1:
            return (level_res.ContactSphere(primitive).flags & 0x8000) == 0;
        case 2:
        case 3:
            return (level_res.CollisionFace(primitive).indices[0] & 0x8000) == 0;
        case 5:
            return (level_res.CollisionBoxes(primitive, 1)->flags & 0x8000) == 0;
        default:
            return false;
    }
}

bool ContactPacket::IsAttackPrimitive(sint32 shape, uint32 address)
{
    if (!address)
        return false;
    // player attacks test byte four even on faces and boxes
    switch (shape)
    {
        case 1:
            return level_res.ContactSphere(address).id == 9;
        case 2:
        case 3:
            return (uint8)level_res.CollisionFace(address).indices[2] == 9;
        case 5:
            return (uint8)level_res.CollisionBoxes(address, 1)->minimum.xyz.x == 9;
        default:
            return false;
    }
}

uint8 ContactPacket::PrimitiveClass(sint16 shape, uint32 address, uint8 fallback)
{
    switch (shape)
    {
        case 1:
            return level_res.ContactSphere(address).type;
        case 2:
            return (uint8)((uint16)level_res.CollisionFace(address).terrain_sequence >> 8);
        case 5:
            return level_res.CollisionBoxes(address, 1)->type;
        default:
            return fallback;
    }
}

uint32 ContactPacket::Classify(ContactClasses &classes) const
{
    FUNCTION_MARKER(0x8003c548, "SLUS_008.06");
    classes.recipient = ContactPacket::PrimitiveClass(this->kind, this->primitive, 0xff);
    classes.other = ContactPacket::PrimitiveClass(this->other_kind, this->other_prim, 0xff);
    if (this->other_kind == 1 || this->other_kind == 2 || this->other_kind == 5)
        return classes.other;
    return 2;
}

uint32 CollisionVector::Length() const
{
    FUNCTION_MARKER(0x8002FAB0, "SLUS_008.06");
    uint32 xx = x * x;
    uint32 yy = y * y;
    uint32 zz = z * z;
    uint32 squared = xx + yy + zz;
    uint32 root = FixedSquareRoot(squared << 4, 4);
    return (uint32)((sint32)(root + 8) >> 4);
}

static uint32 LimitKnockbackComponent(sint32 value)
{
    if (value < -127)
        return (uint32)-127;
    if (value >= 128)
        return 127;
    return value;
}

void CollisionVector::ScaleKnockback()
{
    x = (uint32)((sint32)x >> 10);
    z = (uint32)((sint32)z >> 10);
    y = (uint32)((sint32)y >> 10);
    uint32 length = Length();
    if ((sint32)length >= 0x80)
    {
        x = (uint32)((sint32)(x * 127) / (sint32)length);
        y = (uint32)((sint32)(y * 127) / (sint32)length);
        z = (uint32)((sint32)(z * 127) / (sint32)length);
    }
    x = LimitKnockbackComponent((sint32)x);
    y = LimitKnockbackComponent((sint32)y);
    z = LimitKnockbackComponent((sint32)z);
}

const uint8 CollisionState::bucket_indices[96] = {20, 21, 22, 23, 28, 29, 30, 31, 84, 85, 86, 87, 92, 93, 94, 95, 4, 5, 6, 7, 12, 13, 14, 15, 68, 69, 70, 71, 76, 77, 78, 79, 18, 19, 22, 23, 26, 27, 30, 31, 82, 83, 86, 87, 90, 91, 94, 95, 36, 38, 39, 37, 100, 102, 103, 101, 24, 25, 26, 27, 28, 30, 29, 31, 88, 89, 90, 91, 92, 94, 93, 95, 34, 35, 38, 39, 98, 99, 102, 103, 8, 9, 10, 11, 12, 13, 14, 15, 72, 73, 74, 75, 76, 77, 78, 79};

void CollisionState::Initialize()
{
    memset(&contact_point, 0, sizeof(contact_point));
    contact_matrix = 0;
    multiple_grps = 0;
    count = 0;
    memset(contacts, 0, sizeof(contacts));
}

const LevelCollisionFace &CollisionContact::Face() const
{
    if (!face)
        abort();
    return *face;
}

CollisionMesh::CollisionMesh(uint32 address, uint32 count, const CollisionNormals &table) : ns(table), vertex_count(count)
{
    const LoadedArchiveFile &owner = level_res.AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || count > (owner.bytes - offset) / sizeof(ModelVertex))
        abort();
    vertices = owner.data + offset;
}

// terrain and model vertices share xyz but differ in their fourth word
Vector3s CollisionMesh::Position(uint32 index) const
{
    if (index >= vertex_count)
        abort();
    Vector3s vertex;
    memcpy(vertex.component, vertices + index * sizeof(ModelVertex), sizeof(vertex.component));
    return vertex;
}

uint32 CollisionState::ResolveBoxSphere(const CollisionBox &box, SweepSphere &sphere, const sint16 *previous, SVECTOR &normal, const ObjectSlot *owner)
{
    FUNCTION_MARKER(0x8005e3c8, "SLUS_008.06");
    uint16 closest[3];
    uint16 sphere_n[3];
    if (this->ClampPointToBox(closest, box, sphere.center.component) != 0)
    {
        BoxHits hits = {};
        uint32 result = this->TraceBox(hits, sphere.center.component, previous, box);
        if (result != 0)
        {
            uint32 value = hits.normal[0];
            normal.vx = (sint16)value;
            value = hits.normal[1];
            normal.vy = (sint16)value;
            value = hits.normal[2];
            normal.vz = (sint16)value;
            uint32 x = hits.point[0];
            uint32 y = hits.point[1];
            uint32 z = hits.point[2];
            this->contact_point.vx = (uint16)(x);
            this->contact_point.vy = (uint16)(y);
            this->contact_point.vz = (uint16)(z);
            sint32 direction = normal.vx;
            uint32 radius = sphere.radius;
            uint32 product = (uint32)direction * radius;
            sphere.center.xyz.x = (sint16)(x + (uint32)((sint32)product >> 12));
            direction = normal.vy;
            radius = sphere.radius;
            product = (uint32)direction * radius;
            y = hits.point[1];
            sphere.center.xyz.y = (sint16)(y + (uint32)((sint32)product >> 12));
            direction = normal.vz;
            radius = sphere.radius;
            product = (uint32)direction * radius;
            z = hits.point[2];
            sphere.center.xyz.z = (sint16)(z + (uint32)((sint32)product >> 12));
            return result;
        }
        uint32 cur_x = (uint16)sphere.center.xyz.x;
        uint32 prev_x = (uint16)previous[0];
        uint32 delta = cur_x - prev_x;

        sint32 dx = (sint32)(delta << 16) >> 16;
        uint32 cur_y = (uint16)sphere.center.xyz.y;
        uint32 prev_y = (uint16)previous[1];
        uint32 absolute_x = (uint32)(dx < 0 ? -dx : dx);
        delta = cur_y - prev_y;

        sint32 dy = (sint32)(delta << 16) >> 16;
        uint32 cur_z = (uint16)sphere.center.xyz.z;
        uint32 prev_z = (uint16)previous[2];
        uint32 absolute_y = (uint32)(dy < 0 ? -dy : dy);

        delta = cur_z - prev_z;

        sint32 dz = (sint32)(delta << 16) >> 16;
        uint32 absolute_z = (uint32)(dz < 0 ? -dz : dz);
        sint32 low_x = (sint32)(absolute_x << 16) >> 16;

        if ((sint32)(absolute_x << 16) >= (sint32)(absolute_y << 16) && low_x >= ((sint32)(absolute_z << 16) >> 16))
        {
            uint32 bound = (uint16)(dx < 0 ? box.maximum.xyz.x : box.minimum.xyz.x);
            uint32 radius = sphere.radius;
            uint32 direction;
            if (dx < 0)
            {
                sphere.center.xyz.x = (sint16)(bound + radius);
                direction = 0x1000;
            }
            else
            {
                sphere.center.xyz.x = (sint16)(bound - radius);
                direction = 0xfffff000;
            }
            normal.vx = (sint16)direction;
            normal.vy = (sint16)0;
            normal.vz = (sint16)0;
            return 1;
        }
        sint32 y_mag = (sint16)absolute_y;
        sint32 x_mag = (sint16)absolute_x;
        bool use_y = y_mag >= x_mag;
        if (use_y)
            use_y = y_mag >= (sint16)absolute_z;
        if (use_y)
        {
            sint32 displacement = dy;
            uint32 bound = (uint16)(displacement < 0 ? box.maximum.xyz.y : box.minimum.xyz.y);
            uint32 radius = sphere.radius;
            uint32 direction;
            if (displacement < 0)
            {
                sphere.center.xyz.y = (sint16)(bound + radius);
                direction = 0x1000;
            }
            else
            {
                sphere.center.xyz.y = (sint16)(bound - radius);
                direction = 0xfffff000;
            }
            normal.vx = (sint16)0;
            normal.vy = (sint16)direction;
            normal.vz = (sint16)0;
            return 1;
        }
        sint32 displacement = dz;
        uint32 direction;
        if (displacement > 0)
        {
            uint32 bound = (uint16)box.minimum.xyz.z;
            uint32 radius = sphere.radius;
            sphere.center.xyz.z = (sint16)(bound - radius);
            direction = 0xfffff000;
        }
        else
        {
            sint32 scale = owner != 0 ? owner->state.render.pose.scale.xyz.z : 0x1000;
            uint32 base;
            uint32 change;
            if (owner != 0 && scale != 0x1000)
            {
                sint32 ratio = scale == 0 ? -1 : 0x1000000 / scale;
                sint32 bound = box.maximum.xyz.z;
                uint32 radius = sphere.radius;
                sint32 z = sphere.center.xyz.z;
                uint32 product = ((uint32)bound + radius - (uint32)z) * (uint32)ratio;
                base = (uint16)sphere.center.xyz.z;
                change = (uint32)((sint32)product >> 12);
            }
            else
            {
                base = (uint16)box.maximum.xyz.z;
                change = sphere.radius;
            }
            sphere.center.xyz.z = (sint16)(base + change);
            direction = 0x1000;
        }
        normal.vx = (sint16)0;
        normal.vy = (sint16)0;
        normal.vz = (sint16)direction;
        return 1;
    }
    if (this->SphereNormalFromCenter(sphere, closest, sphere_n) != 0)
    {
        uint32 x = closest[0];
        uint32 y = closest[1];
        uint32 z = closest[2];
        uint32 value = sphere_n[0];
        this->contact_point.vx = (uint16)(x);
        this->contact_point.vy = (uint16)(y);
        this->contact_point.vz = (uint16)(z);
        normal.vx = (sint16)value;
        value = sphere_n[1];
        normal.vy = (sint16)value;
        value = sphere_n[2];
        normal.vz = (sint16)value;
        return 1;
    }
    BoxHits hits = {};
    uint32 result = this->TraceBox(hits, sphere.center.component, previous, box);
    if (result == 0)
        return 0;
    this->contact_point.vx = (sint16)hits.point[0];
    this->contact_point.vy = (sint16)hits.point[1];
    this->contact_point.vz = (sint16)hits.point[2];
    normal.vx = (sint16)hits.normal[0];
    normal.vy = (sint16)hits.normal[1];
    normal.vz = (sint16)hits.normal[2];
    return result;
}

uint32 CollisionState::ClampPointToBox(uint16 *output, const CollisionBox &box, const sint16 *point)
{
    FUNCTION_MARKER(0x8005e7b4, "SLUS_008.06");
    uint32 result = 1;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 coord = point[axis];
        sint32 lower = box.minimum.component[axis];
        uint32 raw_coord = (uint16)point[axis];
        uint32 bound = (uint16)box.minimum.component[axis];
        bool clamped = coord < lower;
        if (!clamped)
        {
            sint32 upper = box.maximum.component[axis];
            bound = (uint16)box.maximum.component[axis];
            clamped = upper < coord;
        }
        if (clamped)
        {
            output[axis] = (uint16)bound;
            result = 0;
        }
        else
            output[axis] = (uint16)raw_coord;
    }
    return result;
}

uint32 CollisionState::SphereNormalFromCenter(SweepSphere &sphere, const uint16 *center, uint16 *normal)
{
    FUNCTION_MARKER(0x8005e888, "SLUS_008.06");
    sint32 coord = sphere.center.xyz.x;
    sint32 origin = (sint16)center[0];
    sint32 dx = coord - origin;
    uint32 square_x = (uint32)dx * (uint32)dx;
    coord = sphere.center.xyz.y;
    origin = (sint16)center[1];
    sint32 dy = coord - origin;
    uint32 square_y = (uint32)dy * (uint32)dy;
    coord = sphere.center.xyz.z;
    origin = (sint16)center[2];
    sint32 dz = coord - origin;
    uint32 square_z = (uint32)dz * (uint32)dz;
    uint32 radius = sphere.radius;
    if (square_x + square_y + square_z >= radius * radius)
        return 0;
    uint32 minimum = (uint32)(dx < 0 ? -dx : dx);
    uint32 middle = (uint32)(dy < 0 ? -dy : dy);
    uint32 maximum = (uint32)(dz < 0 ? -dz : dz);
    uint32 temporary;
    if (minimum < middle)
    {
        if (maximum < minimum)
        {
            temporary = minimum;
            minimum = maximum;
            maximum = temporary;
            temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
        else if (maximum < middle)
        {
            temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
    }
    else if (maximum < middle)
    {
        temporary = minimum;
        minimum = maximum;
        maximum = temporary;
    }
    else
    {
        temporary = minimum;
        minimum = middle;
        middle = temporary;
        if (maximum < middle)
        {
            temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
    }
    uint32 weighted = maximum * 30 + middle * 12 + minimum * 9;
    sint32 length = (sint32)weighted >> 5;
    if (length == 0)
        return 0;
    uint32 value = (uint32)dx;
    normal[0] = (uint16)((sint32)(value << 12) / length);
    value = (uint32)dy;
    normal[1] = (uint16)((sint32)(value << 12) / length);
    value = (uint32)dz;
    normal[2] = (uint16)((sint32)(value << 12) / length);
    radius = sphere.radius;
    value = (uint32)dx;
    uint32 product = value * radius;
    uint32 x = (uint32)((sint32)(product << 5) / (sint32)weighted);
    radius = sphere.radius;
    value = (uint32)dy;
    product = value * radius;
    uint32 y = (uint32)((sint32)(product << 5) / (sint32)weighted);
    radius = sphere.radius;
    value = (uint32)dz;
    product = value * radius;
    uint32 z = (uint32)((sint32)(product << 5) / (sint32)weighted);
    x = (uint16)x;
    value = center[0];
    sphere.center.xyz.x = (sint16)(value + x);
    value = center[1];
    y = (uint16)y;
    sphere.center.xyz.y = (sint16)(value + y);
    value = center[2];
    z = (uint16)z;
    sphere.center.xyz.z = (sint16)(value + z);
    return 1;
}

uint32 CollisionState::PointInsideProjectedTriangle(const uint16 *triangle, sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8005f008, "SLUS_008.06");
    x = (sint16)x;
    y = (sint16)y;
    const uint16 *previous = triangle + 4;
    const uint16 *current = triangle;
    bool inside = false;
    bool crossing_seen = false;
    bool prev_above = (sint16)previous[1] >= y;
    for (uint32 remaining = 3; remaining != 0; --remaining)
    {
        sint32 cur_y = (sint16)current[1];
        bool cur_above = cur_y >= y;
        if (prev_above != cur_above)
        {
            sint32 prev_x = (sint16)previous[0];
            sint32 cur_x = (sint16)current[0];
            bool prev_right = prev_x >= x;
            if (prev_right == (cur_x >= x))
            {
                if (x == prev_x && x == cur_x)
                    return 1;
                if (prev_right)
                    inside = !inside;
            }
            else
            {
                sint32 prev_y = (sint16)previous[1];
                uint32 dy = (uint32)(prev_y - cur_y);
                uint32 first_product = (uint32)(cur_x - x) * dy;
                uint32 second_product = (uint32)(cur_y - y) * (uint32)(prev_x - cur_x);
                uint32 determinant = first_product - second_product;
                if (determinant == 0)
                    return 1;
                if ((sint32)(determinant ^ dy) >= 0)
                    inside = !inside;
            }
            if (crossing_seen)
                return inside;
            crossing_seen = true;
        }
        else if (prev_above)
        {
            sint32 prev_y = (sint16)previous[1];
            if (y == prev_y)
            {
                if (y == cur_y)
                {
                    sint32 prev_x = (sint16)previous[0];
                    sint32 cur_x = (sint16)current[0];
                    if ((prev_x < x) != (cur_x < x))
                        return 1;
                    if (x == prev_x || x == cur_x)
                        return 1;
                }
                else
                {
                    sint32 prev_x = (sint16)previous[0];
                    if (x == prev_x)
                        return 1;
                }
            }
        }
        prev_above = cur_above;
        previous = current;
        current += 2;
    }
    return inside;
}

uint32 CollisionState::PointInsideTriangle(const Vector3s &vertex0, const Vector3s &vertex1, const Vector3s &vertex2, const uint16 *point, const sint16 *normal)
{
    FUNCTION_MARKER(0x8005f164, "SLUS_008.06");
    sint32 nx = normal[0];
    sint32 ny = normal[1];
    if (nx < 0)
        nx = -nx;
    if (ny < 0)
        ny = -ny;
    sint32 nz = normal[2];
    if (nz < 0)
        nz = -nz;
    uint32 proj_axis0 = 0;
    uint32 proj_axis1 = 1;
    if (ny < nx)
    {
        if (nz < nx)
        {
            proj_axis0 = 1;
            proj_axis1 = 2;
        }
    }
    else if (nz < ny)
        proj_axis1 = 2;
    uint16 triangle[6];
    triangle[0] = (uint16)vertex0.component[proj_axis0];
    triangle[1] = (uint16)vertex0.component[proj_axis1];
    triangle[2] = (uint16)vertex1.component[proj_axis0];
    triangle[3] = (uint16)vertex1.component[proj_axis1];
    triangle[4] = (uint16)vertex2.component[proj_axis0];
    triangle[5] = (uint16)vertex2.component[proj_axis1];
    uint32 x = (uint16)point[proj_axis0];
    uint32 y = (uint16)point[proj_axis1];
    return CollisionState::PointInsideProjectedTriangle(triangle, (sint16)x, (sint16)y);
}

uint32 CollisionState::DecodeNormal(uint32 index, const CollisionNormals &ns, sint16 *output)
{
    FUNCTION_MARKER(0x8005f304, "SLUS_008.06");
    sint32 sel = (sint16)(index & 0xffff);
    bool negative = sel < 0;
    uint32 mag = (uint32)(negative ? -sel : sel);
    if (mag >= ns.count)
        abort();
    const PackedCollisionNormal &normal = ns.records[mag];
    uint32 encoded = normal.encoded_x;
    sint32 x = (sint32)(encoded << 18) >> 18;
    if (negative)
        x = -x;
    output[0] = (sint16)x;
    uint32 value = normal.y;
    uint32 decoded = negative ? 0 - value : value;
    output[1] = (sint16)decoded;
    value = normal.z;
    decoded = negative ? 0 - value : value;
    output[2] = (sint16)decoded;
    return encoded >> 14;
}

uint32 CollisionState::IntersectSegmentPlane(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *normal, uint32 plane)
{
    FUNCTION_MARKER(0x8005f518, "SLUS_008.06");
    PlaneDistanceWork &work = geometry_workspace.plane;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 start_coord = (uint16)start[axis];
        work.start.component[axis] = (sint16)start_coord;
        uint32 end_coord = (uint16)end[axis];
        work.delta.component[axis] = (sint16)(end_coord - start_coord);
    }
    SetRotMatrix(&geometry_workspace.plane_basis);
    xport_gte_write_data(0, ((uint16)normal[0] | ((uint32)(uint16)normal[1] << 16)));
    xport_gte_write_data(1, ((uint16)normal[2] | ((uint32)(uint16)normal[3] << 16)));
    xport_gte_execute(0x486012);
    work.products[0] = xport_gte_read_data(25);
    work.products[1] = xport_gte_read_data(26);
    work.products[2] = xport_gte_read_data(27);
    sint32 denominator = (sint32)work.products[1];
    if (denominator == 0)
        return 0;
    uint32 first_distance = work.products[0];
    uint32 numerator_word = plane - first_distance;
    sint32 numerator = (sint32)numerator_word;
    if (denominator > 0)
    {
        if (numerator < 0 || denominator < numerator)
            return 0;
    }
    else if (numerator > 0 || numerator < denominator)
        return 0;
    sint32 shifted = (sint32)(numerator_word << 16);
    sint32 quotient;
    if (shifted == (sint32)0x80000000 && denominator == -1)
        quotient = shifted;
    else
        quotient = shifted / denominator;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 delta = work.delta.component[axis];
        uint32 product = (uint32)delta * (uint32)quotient;
        uint32 start_coord = (uint16)start[axis];
        sint32 displacement = (sint32)product >> 16;
        uint32 result = start_coord + (uint32)displacement;
        output[axis] = (uint16)result;
    }
    return 1;
}

uint32 CollisionState::RecordBoxHit(const uint16 *point, const uint16 *normal, uint32 time, BoxIntersectionResults &results)
{
    FUNCTION_MARKER(0x8005f694, "SLUS_008.06");
    sint32 candidate = (sint32)time;
    sint32 earliest = (sint32)results.first_time;
    if (candidate < earliest)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.alternate_point[axis] = results.hits.point[axis];
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.alternate_n[axis] = results.hits.normal[axis];
        }
        results.second_time = results.first_time;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.point[axis] = point[axis];
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.normal[axis] = normal[axis];
        }
        uint32 result = time;
        results.first_time = result;
        return result;
    }
    sint32 next = (sint32)results.second_time;
    if (candidate < next)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.alternate_point[axis] = point[axis];
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            results.hits.alternate_n[axis] = normal[axis];
        }
        uint32 result = time;
        results.second_time = result;
        return result;
    }
    return 0;
}

uint32 CollisionState::BoxContainsYZ(const uint16 *point, const CollisionBox &box)
{
    FUNCTION_MARKER(0x8005f7d4, "SLUS_008.06");
    sint32 point_y = (sint16)point[1];
    sint32 low = box.minimum.xyz.y;
    if (point_y < low)
        return 0;
    sint32 high = box.maximum.xyz.y;
    if (high < point_y)
        return 0;
    sint32 point_z = (sint16)point[2];
    low = box.minimum.xyz.z;
    if (point_z < low)
        return 0;
    high = box.maximum.xyz.z;
    return point_z <= high;
}

uint32 CollisionState::BoxContainsXZ(const uint16 *point, const CollisionBox &box)
{
    FUNCTION_MARKER(0x8005f830, "SLUS_008.06");
    sint32 point_x = (sint16)point[0];
    sint32 low = box.minimum.xyz.x;
    if (point_x < low)
        return 0;
    sint32 high = box.maximum.xyz.x;
    if (high < point_x)
        return 0;
    sint32 point_z = (sint16)point[2];
    low = box.minimum.xyz.z;
    if (point_z < low)
        return 0;
    high = box.maximum.xyz.z;
    return point_z <= high;
}

uint32 CollisionState::BoxContainsXY(const uint16 *point, const CollisionBox &box)
{
    FUNCTION_MARKER(0x8005f88c, "SLUS_008.06");
    sint32 point_x = (sint16)point[0];
    sint32 low = box.minimum.xyz.x;
    if (point_x < low)
        return 0;
    sint32 high = box.maximum.xyz.x;
    if (high < point_x)
        return 0;
    sint32 point_y = (sint16)point[1];
    low = box.minimum.xyz.y;
    if (point_y < low)
        return 0;
    high = box.maximum.xyz.y;
    return point_y <= high;
}

void CollisionState::CheckBoxPlane(sint32 start_coordinate, sint32 delta, sint32 plane, const sint16 *start, const uint32 *differences, const CollisionBox &box, BoxPlaneCheck callback, const uint16 *normal, BoxIntersectionResults &results)
{
    FUNCTION_MARKER(0x8005f8e8, "SLUS_008.06");
    if (delta == 0)
        return;
    sint32 seg_start = (sint16)start_coordinate;
    sint32 boundary = (sint16)plane;
    uint32 numerator_word = 0 - ((uint32)(seg_start - boundary) << 12);
    sint32 numerator = (sint32)numerator_word;
    uint32 fraction = (uint32)(numerator / delta);
    uint16 point[3];
    if (fraction >= 0x1001)
        return;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 difference = differences[axis];
        uint32 product = difference * fraction;
        uint32 coord = (uint16)start[axis];
        sint32 displacement = (sint32)product >> 12;
        point[axis] = (uint16)(coord + (uint32)displacement);
    }
    uint32 difference = differences[2];
    uint32 product = difference * fraction;
    uint32 coord = (uint16)start[2];
    sint32 displacement = (sint32)product >> 12;
    point[2] = (uint16)(coord + (uint32)displacement);
    if ((this->*callback)(point, box) == 0)
        return;
    this->RecordBoxHit(point, normal, fraction, results);
}

uint32 CollisionState::TraceBox(BoxHits &hits, const sint16 *end, const sint16 *start, const CollisionBox &box)
{
    FUNCTION_MARKER(0x8005f9f4, "SLUS_008.06");
    BoxIntersectionResults results = {hits, 0x1001, 0x1001};
    sint32 end_x = end[0];
    sint32 start_x = start[0];
    sint32 dx = end_x - start_x;
    uint32 differences[3];
    differences[0] = (uint32)dx;
    sint32 end_y = end[1];
    sint32 start_y = start[1];
    differences[1] = (uint32)(end_y - start_y);
    sint32 end_z = end[2];
    sint32 start_z = start[2];
    uint16 plane_n[3];
    plane_n[0] = 0xf000;
    plane_n[1] = 0;
    plane_n[2] = 0;
    differences[2] = (uint32)(end_z - start_z);
    uint32 coord = (uint16)start[0];
    uint32 plane = (uint16)box.minimum.xyz.x;
    this->CheckBoxPlane((sint16)(0 - coord), -dx, (sint16)(0 - plane), start, differences, box, &CollisionState::BoxContainsYZ, plane_n, results);
    for (uint32 phase = 1; phase < 6; ++phase)
    {
        uint32 axis = phase >> 1;
        bool negative = (phase & 1) == 0;
        uint32 value = negative ? 0xf000 : 0x1000;
        plane_n[0] = (uint16)(axis == 0 ? value : 0);
        plane_n[1] = (uint16)(axis == 1 ? value : 0);
        plane_n[2] = (uint16)(axis == 2 ? value : 0);
        BoxPlaneCheck callback = axis == 0 ? &CollisionState::BoxContainsYZ : axis == 1 ? &CollisionState::BoxContainsXZ : &CollisionState::BoxContainsXY;
        if (negative)
        {
            coord = (uint16)start[axis];
            uint32 delta = (uint16)differences[axis];
            plane = (uint16)box.minimum.component[axis];
            this->CheckBoxPlane((sint16)(0 - coord), (sint16)(0 - delta), (sint16)(0 - plane), start, differences, box, callback, plane_n, results);
        }
        else
        {
            sint32 signed_coord = start[axis];
            sint32 signed_plane = box.maximum.component[axis];
            sint32 delta = (sint32)differences[axis];
            this->CheckBoxPlane(signed_coord, delta, signed_plane, start, differences, box, callback, plane_n, results);
        }
    }
    if (results.second_time != 0x1001)
        return 2;
    return results.first_time != 0x1001;
}

uint32 CollisionState::NearestPointOnSegment(uint16 *output, const sint16 *start, const sint16 *end, const sint16 *point)
{
    FUNCTION_MARKER(0x8005fc70, "SLUS_008.06");
    NearestPointWork &work = geometry_workspace.nearest;
    uint32 x = (uint16)end[0];
    uint32 base_x = (uint16)start[0];
    uint32 dx = x - base_x;
    work.direction.component[0] = (sint16)dx;
    uint32 y = (uint16)end[1];
    uint32 base_y = (uint16)start[1];
    uint32 dy = y - base_y;
    work.direction.component[1] = (sint16)dy;
    uint32 z = (uint16)end[2];
    uint32 base_z = (uint16)start[2];
    work.basis.m[0][0] = (sint16)dx;
    work.basis.m[0][1] = (sint16)dy;
    uint32 dz = z - base_z;
    work.direction.component[2] = (sint16)dz;
    work.basis.m[0][2] = (sint16)dz;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint16)start[axis];
        work.basis.m[1][axis] = (sint16)component;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint16)point[axis];
        work.basis.m[2][axis] = (sint16)component;
    }
    uint32 dir_xy = work.direction.packed[0];
    uint32 dir_z_pad = work.direction.packed[1];
    VECTOR products = RotatePackedVector(work.basis.m, dir_xy, dir_z_pad);
    work.products[0] = (uint32)products.vx;
    work.products[1] = (uint32)products.vy;
    work.products[2] = (uint32)products.vz;
    uint32 start_dot_dir = work.products[1];
    uint32 point_dot_dir = work.products[2];
    uint32 denominator = work.products[0];
    uint32 factor = (start_dot_dir - point_dot_dir) << 12;
    if (denominator != 0)
    {
        uint32 numerator = 0 - factor;
        factor = (uint32)((sint64)(sint32)numerator / (sint32)denominator);
    }
    if ((sint32)factor <= 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = (uint16)start[axis];
            output[axis] = (uint16)component;
        }
    }
    else if ((sint32)factor >= 4096)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = (uint16)end[axis];
            output[axis] = (uint16)component;
        }
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 component = work.direction.component[axis];
            uint32 product = (uint32)component * factor;
            uint32 base = (uint16)start[axis];
            uint32 value = base + (uint32)((sint32)product >> 12);
            output[axis] = (uint16)value;
        }
    }
    return factor;
}

void CollisionState::ResetContacts(void)
{
    FUNCTION_MARKER(0x80060044, "SLUS_008.06");
    this->count = 0;
    memset(this->contacts, 0, sizeof(this->contacts));
}

uint32 CollisionState::AddContact(ObjectSlot *object, const ContactPacket &contact, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060074, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 frame = guest_stack - 0x28;
    uint32 geometry = contact.other_prim;
    if (object == player)
    {
        ObjectSlot &object_recipient = *object;
        ObjectEventHandler callback = object_recipient.state.render.event_handler;
        TerrainContactDecision decision = {false};
        if (!callback.Empty())
            callback.Invoke(&object_recipient, &game_progress, 14, decision, frame);
        if (decision.skip)
            return 1;
    }
    uint32 count = this->count;
    if ((sint32)count < 20)
    {
        CollisionContact *rec = &this->contacts[count];
        uint32 value = (uint32)contact.delta.vx;
        rec->delta.x = value;
        value = (uint32)contact.delta.vy;
        rec->delta.y = value;
        value = (uint32)contact.delta.vz;
        rec->delta.z = value;
        value = (uint32)contact.point.vx;
        rec->face = geometry ? &level_res.CollisionFace(geometry) : 0;
        rec->edge = value;
        if (geometry != 0)
        {
            value = (uint32)rec->face->normal;
            rec->grp = value;
        }
        uint32 flags = contact.flags;
        if ((flags & 8) != 0)
            rec->kind = 2;
        else if ((flags & 0x10) != 0)
            rec->kind = 0;
        else if ((flags & 0x20) != 0)
            rec->kind = 3;
        count = this->count;
        this->count = count + 1;
    }
    return 1;
}

uint32 CollisionState::FindMatchingEdge(uint32 index, uint32 edge, uint32 count)
{
    FUNCTION_MARKER(0x80060188, "SLUS_008.06");
    uint32 advanced = edge + 1;
    sint64 product = (sint64)(sint32)advanced * 0x55555556;
    uint32 high = (uint32)(product >> 32);
    uint32 quotient = high - (uint32)((sint32)advanced >> 31);
    const LevelCollisionFace &face = this->contacts[index].Face();
    if (edge >= 3)
        abort();
    uint32 edge_start = (uint16)face.indices[edge];
    uint32 next = advanced - quotient * 3;
    uint32 edge_end = (uint16)face.indices[next];
    if ((sint32)count <= 0)
        return 0xffffffff;
    uint32 candidate = 0;
    const CollisionContact *rec = this->contacts;
    do
    {
        if (candidate != index)
        {
            const LevelCollisionFace &other = rec->Face();
            uint32 middle = (uint16)other.indices[1];
            uint32 start = (uint16)other.indices[0];
            uint32 end = (uint16)other.indices[2];
            if ((edge_start == start && (edge_end == middle || edge_end == end)) || (edge_start == middle && (edge_end == start || edge_end == end)) || (edge_start == end && (edge_end == start || edge_end == middle)))
                return candidate;
        }
        ++candidate;
        ++rec;
    } while ((sint32)candidate < (sint32)count);
    return 0xffffffff;
}

uint32 CollisionState::FindUniqueVertex(const LevelCollisionFace &face, const LevelCollisionFace &other_face)
{
    FUNCTION_MARKER(0x80060280, "SLUS_008.06");
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 vertex = (uint16)face.indices[index];
        bool found = false;
        for (uint32 other = 0; other < 3; ++other)
        {
            uint32 candidate = (uint16)other_face.indices[other];
            if (vertex == candidate)
            {
                found = true;
                break;
            }
        }
        if (!found)
            return index;
    }
    return 0xffffffff;
}

uint32 CollisionState::CompareFaces(const LevelCollisionFace &a, const LevelCollisionFace &b)
{
    FUNCTION_MARKER(0x800602e0, "SLUS_008.06");
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    uint32 index = this->FindUniqueVertex(a, b);
    if ((sint32)index < 0)
        return 0;
    uint32 sel = (uint16)a.indices[index];
    uint32 other = (uint16)a.indices[(index + 1) % 3];
    if (sel >= terrain.vertex_count || other >= terrain.vertex_count)
        abort();
    const TerrainVertex *vertices = level_res.TerrainVertices(terrain);
    const TerrainVertex &start = vertices[sel];
    const TerrainVertex &end = vertices[other];
    uint32 differences[3] = {(uint32)(start.x - end.x), (uint32)(start.y - end.y), (uint32)(start.z - end.z)};
    sint16 face_n[3];
    this->DecodeNormal(b.normal, level_res.Normals(terrain.ns, terrain.n_count), face_n);
    uint32 dot = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 normal = (uint32)(sint16)face_n[axis];
        uint32 difference = differences[axis];
        dot += normal * difference;
    }
    return (sint32)dot >= 0x3001 ? 1 : 0;
}

uint32 CollisionState::ComputeCorrection(const CollisionVector &position, uint32 radius, const LevelCollisionFace &triangle, CollisionVector &output)
{
    FUNCTION_MARKER(0x80060468, "SLUS_008.06");
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    uint32 index = (uint16)triangle.indices[0];
    if (index >= terrain.vertex_count)
        abort();
    const TerrainVertex &vertex = level_res.TerrainVertices(terrain)[index];
    sint16 face_n[4];
    this->DecodeNormal(triangle.normal, level_res.Normals(terrain.ns, terrain.n_count), face_n);
    uint32 vx = (uint32)vertex.x;
    uint32 nx = (uint32)(sint16)face_n[0];
    uint32 xx = vx * nx;
    uint32 vy = (uint32)vertex.y;
    uint32 ny = (uint32)(sint16)face_n[1];
    uint32 yy = vy * ny;
    uint32 nz = (uint32)(sint16)face_n[2];
    uint32 vz = (uint32)vertex.z;
    uint32 zz = vz * nz;
    uint32 coord = position.x;
    uint32 dx = coord - vx;
    uint32 relative_x = dx * nx;
    vy = (uint32)vertex.y;
    coord = position.y;
    uint32 dy = coord - vy;
    uint32 relative_y = dy * ny;
    vz = (uint32)vertex.z;
    coord = position.z;
    uint32 dz = coord - vz;
    uint32 relative_z = dz * nz;
    uint32 plane = (uint32)((sint32)xx >> 12) + (uint32)((sint32)yy >> 12) + (uint32)((sint32)zz >> 12);
    uint32 relative = (uint32)((sint32)relative_x >> 12) + (uint32)((sint32)relative_y >> 12) + (uint32)((sint32)relative_z >> 12);
    if ((sint32)relative >= (sint32)radius)
    {
        output.x = 0;
        output.y = 0;
        output.z = 0;
        return 0;
    }
    SweepProjection projection = {};
    projection.sphere.center.xyz.x = (sint16)position.x;
    projection.sphere.center.xyz.y = (sint16)position.y;
    projection.sphere.center.xyz.z = (sint16)position.z;
    uint16 projected[3];
    face_n[3] = 0;
    this->ProjectPointToPlane(projected, face_n, plane, projection.sphere, projection.trailing);
    nx = (uint32)(sint16)face_n[0];
    xx = nx * radius;
    ny = (uint32)(sint16)face_n[1];
    yy = ny * radius;
    nz = (uint32)(sint16)face_n[2];
    zz = nz * radius;
    uint32 proj_x = (uint32)(sint16)projected[0];
    uint32 corrected_x = (uint32)((sint32)(xx << 4) >> 16) + proj_x;
    uint32 proj_y = (uint32)(sint16)projected[1];
    uint32 corrected_y = (uint32)((sint32)(yy << 4) >> 16) + proj_y;
    uint32 proj_z = (uint32)(sint16)projected[2];
    uint32 corrected_z = (uint32)((sint32)(zz << 4) >> 16) + proj_z;
    coord = position.x;
    output.x = corrected_x - coord;
    coord = position.y;
    output.y = corrected_y - coord;
    coord = position.z;
    output.z = corrected_z - coord;
    return 1;
}

uint32 CollisionState::ResolveIteration(CollisionVector &position, uint32 count, uint32 radius)
{
    FUNCTION_MARKER(0x80060684, "SLUS_008.06");
    uint32 accepted = 0;
    uint32 sums[3] = {0, 0, 0};
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        const CollisionContact *rec = this->contacts;
        do
        {
            uint32 kind = rec->kind;
            if (kind == 0)
            {
                const LevelCollisionFace &face = rec->Face();
                CollisionVector correction;
                this->ComputeCorrection(position, radius, face, correction);
                ++accepted;
                sums[0] += correction.x;
                sums[1] += correction.y;
                sums[2] += correction.z;
            }
            ++index;
            ++rec;
        } while ((sint32)index < (sint32)count);
    }
    uint32 avgs[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = sums[axis];
        if (accepted == 0)
            avgs[axis] = (sint32)sum < 0 ? 1 : 0xffffffff;
        else
            avgs[axis] = (uint32)((sint64)(sint32)sum / (sint32)accepted);
    }
    uint32 coord = position.x;
    position.x = coord + avgs[0];
    coord = position.y;
    uint32 correction = avgs[1];
    position.y = coord + correction;
    coord = position.z;
    correction = avgs[2];
    uint32 result = coord + correction;
    position.z = result;
    return result;
}

uint32 CollisionState::ResolveIteratively(CollisionVector &position, uint32 count, uint32 radius)
{
    FUNCTION_MARKER(0x800607c8, "SLUS_008.06");
    for (uint32 pass = 0; pass < 3; ++pass)
    {
        this->ResolveIteration(position, count, radius);
    }
    return 0;
}

uint32 CollisionState::ResolvePlanar(CollisionVector &output, const CollisionVector &position, uint32 radius)
{
    FUNCTION_MARKER(0x8006083c, "SLUS_008.06");
    uint32 count = this->count;
    uint32 grp = 0;
    uint32 sums[3] = {0, 0, 0};
    this->multiple_grps = 0;
    uint32 accepted = 0;
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        CollisionContact *rec = this->contacts;
        do
        {
            uint32 kind = rec->kind;
            if (kind == 2)
            {
                uint32 edge = rec->edge;
                uint32 match = this->FindMatchingEdge(index, edge, count);
                if ((sint32)match >= 0)
                {
                    const LevelCollisionFace &first_face = rec->Face();
                    const LevelCollisionFace &second_face = this->contacts[match].Face();
                    if (this->CompareFaces(first_face, second_face) != 0)
                    {
                        rec->kind = 0;
                        this->ComputeCorrection(position, radius, first_face, rec->delta);
                    }
                }
            }
            ++index;
            count = this->count;
            ++rec;
        } while ((sint32)index < (sint32)count);
    }
    count = this->count;
    if ((sint32)(count - 1) > 0)
    {
        uint32 index = 0;
        CollisionContact *rec = this->contacts;
        do
        {
            uint32 kind = rec->kind;
            if (kind == 0)
            {
                uint32 other_idx = index + 1;
                if ((sint32)other_idx < (sint32)count)
                {
                    uint32 inner_count = this->count;
                    CollisionContact *other = rec + 1;
                    do
                    {
                        uint32 other_kind = other->kind;
                        if (other_kind == 0)
                        {
                            uint32 first_grp = rec->grp;
                            uint32 other_grp = other->grp;
                            if (first_grp == other_grp)
                                other->kind = 1;
                        }
                        ++other_idx;
                        ++other;
                    } while ((sint32)other_idx < (sint32)inner_count);
                }
            }
            ++index;
            count = this->count;
            ++rec;
        } while ((sint32)index < (sint32)(count - 1));
    }
    count = this->count;
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        CollisionContact *rec = this->contacts;
        do
        {
            uint32 kind = rec->kind;
            if (kind == 0)
            {
                uint32 next_grp = rec->grp;
                if (grp != next_grp)
                {
                    if (grp != 0)
                        this->multiple_grps = 1;
                    grp = rec->grp;
                }
                uint32 coord = rec->delta.x;
                sums[0] += coord;
                coord = rec->delta.y;
                sums[1] += coord;
                coord = rec->delta.z;
                ++accepted;
                sums[2] += coord;
            }
            ++index;
            ++rec;
        } while ((sint32)index < (sint32)count);
    }
    uint32 avgs[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = sums[axis];
        if (accepted == 0)
            avgs[axis] = (sint32)sum < 0 ? 1 : 0xffffffff;
        else
            avgs[axis] = (uint32)((sint64)(sint32)sum / (sint32)accepted);
    }
    CollisionVector projected;
    projected.x = position.x + avgs[0];
    projected.y = position.y + avgs[1];
    projected.z = position.z + avgs[2];
    if ((sint32)accepted >= 2)
    {
        count = this->count;
        this->ResolveIteratively(projected, count, radius);
    }
    uint32 corrected = projected.x;
    uint32 original = position.x;
    output.x = corrected - original;
    corrected = projected.y;
    original = position.y;
    output.y = corrected - original;
    corrected = projected.z;
    original = position.z;
    uint32 result = corrected - original;
    output.z = result;
    return result;
}

uint32 CollisionState::DirectionsClose(const CollisionVector &dir0, const CollisionVector &dir1, uint32 angle)
{
    FUNCTION_MARKER(0x80060b88, "SLUS_008.06");
    uint32 x = dir0.x;
    uint32 other_x = dir1.x;
    uint32 xx = x * other_x;
    uint32 y = dir0.y;
    uint32 other_y = dir1.y;
    uint32 yy = y * other_y;
    uint32 z = dir0.z;
    uint32 other_z = dir1.z;
    uint32 dot = xx + yy + z * other_z;
    uint32 length0 = dir0.Length();
    uint32 length1 = dir1.Length();
    if (length0 == 0 || length1 == 0)
        return 0;
    uint32 numerator = dot;
    if ((sint32)dot <= 0xffff)
        numerator <<= 12;
    uint32 normalized = (uint32)((sint64)(sint32)numerator / (sint32)length0);
    if ((sint32)dot > 0xffff)
        normalized <<= 12;
    normalized = (uint32)((sint64)(sint32)normalized / (sint32)length1);
    uint32 scaled_angle = angle << 12;
    sint64 product = (sint64)(sint32)scaled_angle * (sint32)0xb60b60b7;
    uint32 high = (uint32)(product >> 32);
    uint32 adjusted = high + scaled_angle;
    uint32 native_angle = (uint32)((sint32)adjusted >> 8) - (uint32)((sint32)scaled_angle >> 31);
    uint32 threshold = FixedCosine(native_angle);
    return (sint32)normalized >= (sint32)threshold ? 1 : 0;
}

uint32 CollisionState::ResolveNonPlanar(CollisionVector &output, const CollisionVector &position, uint32 radius)
{
    FUNCTION_MARKER(0x80060c8c, "SLUS_008.06");
    uint32 count = this->count;
    uint32 contact_index0 = 0;
    if ((sint32)(count - 1) > 0)
    {
        CollisionContact *contact0 = this->contacts;
        do
        {
            uint32 contact_index1 = contact_index0 + 1;
            if ((sint32)contact_index1 < (sint32)count)
            {
                CollisionContact *contact1 = &this->contacts[contact_index1];
                do
                {
                    uint32 kind0 = contact0->kind;
                    if (kind0 - 2 < 2)
                    {
                        uint32 kind1 = contact1->kind;
                        if (kind1 - 2 < 2 && this->DirectionsClose(contact0->delta, contact1->delta, 30) != 0)
                        {
                            uint32 delta_length0 = VectorLengthApprox(contact0->delta.x, contact0->delta.y, contact0->delta.z);
                            uint32 delta_length1 = VectorLengthApprox(contact1->delta.x, contact1->delta.y, contact1->delta.z);
                            if ((sint32)delta_length0 < (sint32)delta_length1)
                                contact0->kind = 1;
                            else
                                contact1->kind = 1;
                        }
                    }
                    uint32 cur_count = this->count;
                    ++contact_index1;
                    ++contact1;
                    if ((sint32)contact_index1 >= (sint32)cur_count)
                        break;
                } while (true);
            }
            count = this->count;
            ++contact_index0;
            ++contact0;
        } while ((sint32)contact_index0 < (sint32)(count - 1));
        contact_index0 = 0;
    }
    uint32 result = this->count;
    uint32 accepted = contact_index0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    if ((sint32)result > 0)
    {
        count = result;
        CollisionContact *rec = this->contacts;
        do
        {
            uint32 kind = rec->kind;
            if (kind - 2 < 2)
            {
                uint32 sum = output.x;
                uint32 value = rec->delta.x;
                output.x = sum + value;
                sum = output.y;
                value = rec->delta.y;
                output.y = sum + value;
                sum = output.z;
                value = rec->delta.z;
                ++accepted;
                output.z = sum + value;
            }
            ++contact_index0;
            result = (sint32)contact_index0 < (sint32)count ? 1 : 0;
            ++rec;
        } while (result != 0);
    }
    if ((sint32)accepted > 0)
    {
        uint32 x = output.x;
        x = (uint32)((sint64)(sint32)x / (sint32)accepted);
        uint32 y = output.y;
        y = (uint32)((sint64)(sint32)y / (sint32)accepted);
        uint32 z = output.z;
        result = (uint32)((sint64)(sint32)z / (sint32)accepted);
        output.x = x;
        output.y = y;
        output.z = result;
    }
    else
    {
        output.x = 0;
        output.y = 0;
        output.z = 0;
    }
    return result;
}

void CollisionState::Resolve(CollisionVector &output, const CollisionVector &position, uint32 radius)
{
    FUNCTION_MARKER(0x80060ea8, "SLUS_008.06");
    uint32 count = this->count;
    if ((sint32)count <= 0)
    {
        output.x = 0;
        output.y = 0;
        output.z = 0;
        return;
    }
    uint32 planar = 0;
    CollisionContact *rec = this->contacts;
    uint32 index = 0;
    do
    {
        if (rec->kind == 0)
            ++planar;
        ++index;
        ++rec;
    } while ((sint32)index < (sint32)count);
    if ((sint32)planar > 0)
        this->ResolvePlanar(output, position, radius);
    else
        this->ResolveNonPlanar(output, position, radius);
}

// shared with the other scratch users between object queries
uint32 CollisionState::QueryObjectGeometry(CollisionQuery &query, ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80061118, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 sphere_mask = 0;
    uint32 desc = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 flags = actor.event_flags;
    uint32 model = level_res.Resource(desc)->ModelEntry((uint32)model_idx);
    flags &= 0x20000000;

    if (flags != 0)
        sphere_mask = slot.state.behavior.masked.masks.spheres;
    uint32 face_mask = 0;
    if (flags != 0)
        face_mask = slot.state.behavior.masked.masks.faces;
    uint32 box_mask = 0;
    if (flags != 0)
        box_mask = slot.state.behavior.masked.masks.boxes;

    SegmentMatrixSlot matrix = actor.matrices;
    sint32 seg_count = level_res.Model(model).seg_count;
    uint32 seg = level_res.Model(model).segs;
    uint32 seg_end = seg + (uint32)seg_count * 24;

    if (seg >= seg_end)
        return 0;
    ObjectTraceScratch &work = geometry_workspace.col.object.work;
    do
    {
        uint32 col = level_res.Segment(seg).col;
        if (col != 0)
        {
            const SegmentCollision &shapes = level_res.Collision(col);
            MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrix);
            InvertTransform(work.inverse, transform);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.rotation.t[axis] = transform.t[axis];
            }
            TransposeMatrix(&work.inverse, &work.rotation);
            SetRotMatrix(&work.inverse);
            SetTransMatrix(&work.inverse);
            for (uint32 endpoint = 0; endpoint < 2; ++endpoint)
            {
                const sint16 *input = endpoint == 0 ? query.point : query.origin;
                xport_gte_write_data(0, (uint16)input[0] | ((uint32)(uint16)input[1] << 16));
                xport_gte_write_data(1, (uint16)input[2]);
                xport_gte_execute(0x480012);
                uint32 *output = endpoint == 0 ? work.t_end : work.t_start;
                output[0] = xport_gte_read_data(25);
                output[1] = xport_gte_read_data(26);
                output[2] = xport_gte_read_data(27);
                work.flags = xport_gte_read_control(31);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                work.start.component[axis] = (sint16)work.t_start[axis];
                work.end.component[axis] = (sint16)work.t_end[axis];
            }
            uint32 sphere_count = shapes.spheres.count;
            if (sphere_count != 0 && (sphere_mask & 1) == 0 && (query.flags & 0x20) == 0)
            {
                const uint32 sphere_base = shapes.spheres.records;
                const CollisionSphere *sphere_recs = level_res.CollisionSpheres(shapes.spheres);

                for (uint32 sphere_idx = 0; sphere_idx < sphere_count; ++sphere_idx)
                {
                    uint32 sphere = sphere_base + sphere_idx * (uint32)sizeof(CollisionSphere);
                    const CollisionSphere &shape = sphere_recs[sphere_idx];
                    if ((shape.flags & 0x2000) != 0)
                    {
                        uint32 type = shape.type;
                        if (type == 9 || type - 3 < 3 || type < 3)
                        {
                            game_progress.FindNearestPoint((uint16 *)work.nearest.component, work.start.component, work.end.component, shape.center.component);
                            sint32 point_x = work.nearest.xyz.x;
                            sint32 center_x = shape.center.xyz.x;
                            uint32 dx = (uint32)(point_x - center_x);
                            uint32 square_x = dx * dx;
                            work.difference[0] = dx;
                            sint32 point_y = work.nearest.xyz.y;
                            sint32 center_y = shape.center.xyz.y;
                            uint32 dy = (uint32)(point_y - center_y);
                            uint32 square_y = dy * dy;
                            work.difference[1] = dy;
                            sint32 center_z = shape.center.xyz.z;
                            sint32 point_z = work.nearest.xyz.z;
                            uint32 dz = (uint32)(point_z - center_z);
                            uint32 square_z = dz * dz;
                            work.difference[2] = dz;
                            uint32 radius = shape.radius;
                            if (square_x + square_y + square_z < radius * radius)
                            {
                                point_x = work.end.xyz.x;
                                center_x = shape.center.xyz.x;
                                work.difference[0] = (uint32)(point_x - center_x);
                                point_y = work.end.xyz.y;
                                sint32 ax = (sint32)work.difference[0];
                                center_y = shape.center.xyz.y;
                                if (ax < 0)
                                    ax = -ax;
                                work.difference[1] = (uint32)(point_y - center_y);
                                point_z = work.end.xyz.z;
                                sint32 ay = (sint32)work.difference[1];
                                center_z = shape.center.xyz.z;
                                if (ay < 0)
                                    ay = -ay;
                                sint32 az = point_z - center_z;
                                sint32 signed_z = az;
                                if (az < 0)
                                    az = -az;
                                work.difference[2] = (uint32)signed_z;
                                if (ax > ay)
                                {
                                    sint32 temporary = ax;
                                    ax = ay;
                                    ay = temporary;
                                }
                                if (ay > az)
                                {
                                    sint32 temporary = ay;
                                    ay = az;
                                    az = temporary;
                                }
                                if (ax > ay)
                                {
                                    sint32 temporary = ax;
                                    ax = ay;
                                    ay = temporary;
                                }
                                uint32 weighted = (uint32)az * 30 + (uint32)ay * 12 + (uint32)ax * 9;
                                sint32 distance = (sint32)weighted >> 5;
                                if (distance != 0)
                                {
                                    sint32 normal_x = (sint32)(work.difference[0] << 12) / distance;
                                    sint32 normal_y = (sint32)(work.difference[1] << 12) / distance;
                                    sint32 normal_z = (sint32)(work.difference[2] << 12) / distance;
                                    work.local_n[0] = normal_x;
                                    work.local_n[1] = normal_y;
                                    work.local_n[2] = normal_z;
                                    uint32 scaled[3];
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        radius = shape.radius;
                                        uint32 difference = work.difference[axis];
                                        uint32 product = difference * (radius - (uint32)distance);
                                        work.difference[axis] = product;
                                        scaled[axis] = (uint32)((sint32)(product << 5) / (sint32)weighted);
                                    }
                                    uint32 x = (uint16)work.end.xyz.x;
                                    work.difference[0] = scaled[0];
                                    uint32 delta_x = (uint16)work.difference[0];
                                    work.end.xyz.x = (sint16)(x + delta_x);
                                    uint32 y = (uint16)work.end.xyz.y;
                                    uint32 z = (uint16)work.end.xyz.z;
                                    work.difference[1] = scaled[1];
                                    work.difference[2] = scaled[2];
                                    uint32 delta_y = (uint16)work.difference[1];
                                    uint32 delta_z = (uint16)work.difference[2];
                                    work.end.xyz.y = (sint16)(y + delta_y);
                                    work.end.xyz.z = (sint16)(z + delta_z);
                                    SetRotMatrix(&work.rotation);
                                    SetTransMatrix(&transform);
                                    xport_gte_write_data(0, (uint16)work.end.xyz.x | ((uint32)(uint16)work.end.xyz.y << 16));
                                    xport_gte_write_data(1, (uint16)work.end.xyz.z | ((uint32)(uint16)work.end.xyz.aux << 16));
                                    xport_gte_execute(0x480012);
                                    work.t_end[0] = xport_gte_read_data(25);
                                    work.t_end[1] = xport_gte_read_data(26);
                                    work.t_end[2] = xport_gte_read_data(27);
                                    work.flags = xport_gte_read_control(31);
                                    VECTOR normal;
                                    VECTOR local = {work.local_n[0], work.local_n[1], work.local_n[2], 0};
                                    ApplyMatrixLV(&work.rotation, &local, &normal);
                                    work.world_n[0] = normal.vx;
                                    work.world_n[1] = normal.vy;
                                    work.world_n[2] = normal.vz;
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        uint32 value = (uint16)work.t_end[axis];
                                        query.point[axis] = (sint16)value;
                                    }
                                    query.normal.xyz.x = (sint16)work.world_n[0];
                                    query.normal.xyz.y = (sint16)work.world_n[1];
                                    uint32 last_n = (uint16)work.world_n[2];
                                    query.kind = 1;
                                    query.primitive = sphere;
                                    query.target = &slot;
                                    query.normal.xyz.z = (sint16)(last_n);
                                }
                            }
                        }
                    }
                }
            }
            if (shapes.faces.count != 0 && (face_mask & 1) == 0)
            {
                SVECTOR face_n;
                uint32 hit = this->TraceFaceArray(work.end.component, work.start.component, shapes.faces, level_res.Model(model), face_n);
                if (hit != 0)
                {
                    SVECTOR world_normal;
                    ApplyMatrixSV(&work.rotation, &face_n, &world_normal);
                    query.normal.xyz.x = world_normal.vx;
                    query.normal.xyz.y = world_normal.vy;
                    query.normal.xyz.z = world_normal.vz;
                    query.kind = 2;
                    query.primitive = hit;
                    query.target = &slot;
                }
            }
            uint32 box_count = shapes.boxes.count;
            if (box_count != 0 && (box_mask & 1) == 0)
            {
                const uint32 box_base = shapes.boxes.records;
                CollisionBox *box_recs = level_res.CollisionBoxes(box_base, box_count);
                for (uint32 box_idx = 0; box_idx < box_count; ++box_idx)
                {
                    CollisionBox &bounds = box_recs[box_idx];
                    bounds.Scale(actor.pose.scale.component);
                }
                SVECTOR box_n;
                uint32 hit = this->TraceBoxArray(work.end.component, work.start.component, shapes.boxes, box_recs, box_n);
                if (hit != 0)
                {
                    SVECTOR world_normal;
                    ApplyMatrixSV(&work.rotation, &box_n, &world_normal);
                    query.normal.xyz.x = world_normal.vx;
                    query.normal.xyz.y = world_normal.vy;
                    query.normal.xyz.z = world_normal.vz;
                    query.kind = 5;
                    query.primitive = hit;
                    query.target = &slot;
                }
            }
            bool changed = false;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 local_coord = work.end.component[axis];
                sint32 original_coord = (sint32)work.t_end[axis];
                if (local_coord != original_coord)
                {
                    changed = true;
                    break;
                }
            }
            if (changed)
            {
                query.local_point.xyz.x = (sint16)work.end.xyz.x;
                query.local_point.xyz.y = (sint16)work.end.xyz.y;
                query.local_point.xyz.z = (sint16)work.end.xyz.z;
                SetRotMatrix(&work.rotation);
                SetTransMatrix(&transform);
                xport_gte_write_data(0, (uint16)work.end.xyz.x | ((uint32)(uint16)work.end.xyz.y << 16));
                xport_gte_write_data(1, (uint16)work.end.xyz.z | ((uint32)(uint16)work.end.xyz.aux << 16));
                xport_gte_execute(0x480012);
                work.t_end[0] = xport_gte_read_data(25);
                work.t_end[1] = xport_gte_read_data(26);
                work.t_end[2] = xport_gte_read_data(27);
                work.flags = xport_gte_read_control(31);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value = (uint16)work.t_end[axis];
                    query.point[axis] = (sint16)value;
                }
            }
        }
        sphere_mask = (uint32)((sint32)sphere_mask >> 1);
        face_mask = (uint32)((sint32)face_mask >> 1);
        sint32 final_mask = (sint32)box_mask;
        seg += 0x18;
        box_mask = (uint32)(final_mask >> 1);
        uint32 limit = seg_end;
        matrix = matrix.Advance(1);
        if (seg >= limit)
            break;
    } while (true);
    return 0;
}

uint32 CollisionState::QueryObject(CollisionQuery &query, ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80061a7c, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    if (actor.matrices.Empty())
        return 0;
    uint32 flags = query.flags;
    if ((flags & 0x80) == 0)
    {
        uint32 object_flags = actor.flags;
        uint32 result = flags & 0x40;
        if ((object_flags & 0x40) != 0)
            return result;
        if (result != 0)
        {
            uint32 desc = actor.resource;
            result = level_res.Resource(desc)->flags & 0x200000;
            if (result != 0)
                return result;
        }
    }
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        sint32 point_coord = query.point[axis];
        sint32 origin_coord = query.origin[axis];
        uint32 origin_bits = (uint16)query.origin[axis];
        sint32 maximum = point_coord < origin_coord ? (sint16)origin_bits : point_coord;
        sint32 extent = (sint16)actor.half_extent[axis];
        uint32 center = actor.center[axis];
        sint32 upper = (sint32)(center + (uint32)extent);
        if (maximum < upper)
            upper = maximum;
        point_coord = query.point[axis];
        sint32 minimum = origin_coord < point_coord ? (sint16)origin_bits : point_coord;
        sint32 lower = (sint32)(center - (uint32)extent);
        if (lower < minimum)
            lower = minimum;
        if (upper < lower)
            return 1;
    }
    sint32 point_coord = query.point[2];
    sint32 origin_coord = query.origin[2];
    bool use_origin = point_coord < origin_coord;
    uint32 origin_bits = (uint16)query.origin[2];
    sint32 maximum = use_origin ? (sint16)origin_bits : point_coord;
    sint32 extent = (sint16)actor.half_extent[2];
    uint32 center = actor.center[2];
    sint32 upper = (sint32)(center + (uint32)extent);
    if (maximum < upper)
        upper = maximum;
    point_coord = query.point[2];
    origin_coord = query.origin[2];
    use_origin = origin_coord < point_coord;
    origin_bits = (uint16)query.origin[2];
    sint32 minimum = use_origin ? (sint16)origin_bits : point_coord;
    sint32 lower = (sint32)(center - (uint32)extent);
    if (lower < minimum)
        lower = minimum;
    if (upper < lower)
        return 1;
    return this->QueryObjectGeometry(query, slot);
}

uint32 CollisionState::QueryObjectBuckets(CollisionQuery &query, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061ca4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = query.flags;
    if (game != &game_progress)
        abort();
    const ObjectPool &pool = ObjectPool::ForLevel();
    if ((flags & 1) != 0)
    {
        const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
        uint32 hit = TraceObjectTerrain(terrain, (uint16 *)query.point, (const uint16 *)query.origin, query.source, frame);
        if (hit != 0)
        {
            query.kind = 3;
            query.primitive = hit;
            query.target = 0;
            uint32 n_idx = (uint32)level_res.CollisionFace(hit).normal;
            const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
            this->DecodeNormal(n_idx, ns, query.normal.component);
        }
        else
        {
            query.kind = 0;
            query.primitive = 0;
            query.target = 0;
            query.normal.xyz.x = (sint16)(0);
            query.normal.xyz.y = (sint16)(0);
            query.normal.xyz.z = (sint16)(0);
        }
    }
    flags = query.flags;
    if ((flags & 8) != 0)
    {
        for (uint32 bucket = 0x40; bucket < 0x80; ++bucket)
        {
            CategoryObjects objects(pool, bucket);
            while (objects.current != 0)
            {
                this->QueryObject(query, *objects.current);
                objects.Advance();
            }
        }
        return 0;
    }
    bool partitioned = (flags & 0x10) != 0;
    uint32 passes = partitioned ? 2 : 1;
    for (uint32 pass = 0; pass < passes; ++pass)
    {
        uint32 table;
        uint32 enabled;
        if (partitioned && pass == 0)
        {
            table = 16;
            enabled = flags & 2;
        }
        else
        {
            if (partitioned)
                flags = query.flags;
            table = partitioned ? 0 : 32;
            enabled = flags & 4;
        }
        if (enabled != 0)
        {
            for (uint32 index = 0; index < 0x10; ++index)
            {
                uint32 bucket = this->bucket_indices[table + index];
                CategoryObjects objects(pool, bucket);
                while (objects.current != 0)
                {
                    this->QueryObject(query, *objects.current);
                    objects.Advance();
                }
            }
        }
    }
    return 0;
}

void FaceTraceScratch::SetBasis(const sint16 *end, const sint16 *start, const Vector3s &vertex)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        basis.m[0][axis] = (sint16)(end[axis] - vertex.component[axis]);
        basis.m[1][axis] = (sint16)(start[axis] - vertex.component[axis]);
        basis.m[2][axis] = vertex.component[axis];
    }
}

uint32 CollisionState::TraceFaceArray(sint16 *end, const sint16 *start, const CollisionArray &face_header, const LevelModel &model, SVECTOR &normal)
{
    FUNCTION_MARKER(0x80061ee0, "SLUS_008.06");

    uint32 hit = 0;
    uint32 count = face_header.count;
    uint32 face = face_header.records;
    uint32 limit = face + count * 12;

    if (face >= limit)
        return hit;
    FaceTraceScratch &scratch = geometry_workspace.col.face.work;
    CollisionMesh mesh(model.vertices, model.vertex_count, level_res.Normals(model.col_ns, model.col_n_count));
    do
    {
        const LevelCollisionFace &triangle = level_res.CollisionFace(face);
        this->DecodeNormal(triangle.normal, mesh.ns, scratch.normal.component);
        const Vector3s vertex0 = mesh.Position((uint32)triangle.indices[0]);
        const Vector3s vertex1 = mesh.Position((uint32)triangle.indices[1]);
        scratch.SetBasis(end, start, vertex0);
        SetRotMatrix(&scratch.basis);
        xport_gte_write_data(0, ((uint16)scratch.normal.xyz.x | ((uint32)(uint16)scratch.normal.xyz.y << 16)));
        xport_gte_write_data(1, ((uint16)scratch.normal.xyz.z | ((uint32)(uint16)scratch.normal.xyz.aux << 16)));
        xport_gte_execute(0x486012);
        scratch.end_distance = (sint32)xport_gte_read_data(25);
        scratch.start_distance = (sint32)xport_gte_read_data(26);
        scratch.plane = xport_gte_read_data(27);
        sint32 end_distance = scratch.end_distance;
        if (end_distance < 0)
        {
            sint32 start_distance = scratch.start_distance;
            if (end_distance < start_distance && start_distance >= 0)
            {
                uint32 plane = scratch.plane;
                game_progress.IntersectLinePlane(scratch.point, start, end, scratch.normal.component, plane);
                const Vector3s vertex2 = mesh.Position((uint32)triangle.indices[2]);
                if (this->PointInsideTriangle(vertex0, vertex1, vertex2, scratch.point, scratch.normal.component) != 0)
                {
                    uint32 material = triangle.material;
                    if ((material & 0xf) != 8)
                    {
                        memcpy(end, scratch.point, sizeof(scratch.point));
                        normal.vx = scratch.normal.xyz.x;
                        normal.vy = scratch.normal.xyz.y;
                        hit = face;
                        normal.vz = scratch.normal.xyz.z;
                    }
                }
            }
        }

        face += 12;
    } while (face < limit);
    return hit;
}

uint32 CollisionState::TraceBoxArray(sint16 *end, const sint16 *start, const CollisionArray &box_header, const CollisionBox *box_recs, SVECTOR &normal)
{
    FUNCTION_MARKER(0x8006218c, "SLUS_008.06");
    uint32 count = box_header.count;
    const uint32 box_base = box_header.records;
    uint32 hit = 0;
    BoxHits hits = {};
    for (uint32 box_idx = 0; box_idx < count; ++box_idx)
    {
        uint32 box = box_base + box_idx * (uint32)sizeof(CollisionBox);
        const CollisionBox &bounds = box_recs[box_idx];
        if ((bounds.flags & 0x2000) != 0)
        {
            uint32 type = bounds.type;
            if (type == 9 || type - 3 < 3 || type < 3)
            {
                if (this->TraceBox(hits, end, start, bounds) != 0)
                {
                    end[0] = (sint16)hits.point[0];
                    end[1] = (sint16)hits.point[1];
                    end[2] = (sint16)hits.point[2];
                    normal.vx = (sint16)hits.normal[0];
                    normal.vy = (sint16)hits.normal[1];
                    uint32 last_n = hits.normal[2];
                    hit = box;
                    normal.vz = (sint16)last_n;
                }
            }
        }
    }
    return hit;
}

uint32 CollisionState::VectorLength(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80062bec, "SLUS_008.06");
    uint32 xx = x * x;
    uint32 yy = y * y;
    uint32 zz = z * z;
    uint32 root = FixedSquareRoot((xx + yy + zz) << 4, 4);
    return (uint32)((sint32)(root + 8) >> 4);
}

uint32 CollisionState::QueryPlaneIntersection(SweepSphere &current, const uint32 (&trailing)[3], const sint16 *previous, const LevelCollisionFace &face, const CollisionMesh &mesh, SVECTOR &output, uint32 &detail, uint32 flags)
{
    FUNCTION_MARKER(0x80062c4c, "SLUS_008.06");
    uint32 vertex_index0 = (uint32)face.indices[0];
    detail = 0xffffffff;
    uint32 coord = (uint16)current.center.xyz.x;
    const Vector3s vertex0 = mesh.Position(vertex_index0);
    PlaneIntersectionScratch &scratch = geometry_workspace.col.plane.work;
    uint32 origin = (uint16)vertex0.xyz.x;
    scratch.basis.m[0][0] = (sint16)(coord - origin);
    for (uint32 axis = 1; axis < 3; ++axis)
    {
        coord = (uint16)current.center.component[axis];
        origin = (uint16)vertex0.component[axis];
        scratch.basis.m[0][axis] = (sint16)(coord - origin);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        coord = (uint16)previous[axis];
        origin = (uint16)vertex0.component[axis];
        scratch.basis.m[1][axis] = (sint16)(coord - origin);
    }
    origin = (uint16)vertex0.xyz.x;
    scratch.basis.m[2][0] = (sint16)origin;
    origin = (uint16)vertex0.xyz.y;
    uint32 nearest_edge = 0;
    scratch.basis.m[2][1] = (sint16)origin;
    origin = (uint16)vertex0.xyz.z;
    uint32 nearest_parameter = 0;
    scratch.basis.m[2][2] = (sint16)origin;
    uint32 n_idx;
    if ((flags & 1) != 0)
    {
        n_idx = (uint16)face.normal;
        n_idx = (uint32)((sint32)((0u - n_idx) << 16) >> 16);
    }
    else
    {
        n_idx = (uint32)face.normal;
    }
    this->DecodeNormal(n_idx, mesh.ns, scratch.normal.component);
    SetRotMatrix(&scratch.basis);
    uint32 vector = ((uint16)scratch.normal.xyz.x | ((uint32)(uint16)scratch.normal.xyz.y << 16));
    xport_gte_write_data(0, vector);
    vector = ((uint16)scratch.normal.xyz.z | ((uint32)(uint16)scratch.normal.xyz.aux << 16));
    xport_gte_write_data(1, vector);
    xport_gte_execute(0x486012);
    vector = xport_gte_read_data(25);
    scratch.end_distance = (sint32)vector;
    vector = xport_gte_read_data(26);
    scratch.start_distance = (sint32)vector;
    vector = xport_gte_read_data(27);
    scratch.plane = vector;
    if (this->plane_test_mode != 0)
    {
        sint32 start_distance = scratch.start_distance;
        if (start_distance <= 0 && scratch.end_distance > 0)
            return 0xffffffff;
    }
    else
    {
        sint32 end_distance = scratch.end_distance;
        sint32 start_distance = scratch.start_distance;
        if (end_distance >= start_distance)
            return 0xffffffff;
    }
    uint16 projected[3];
    uint32 radius = current.radius;
    sint32 end_distance = scratch.end_distance;
    if (end_distance >= (sint32)radius)
        return 0xffffffff;
    if (end_distance >= 0)
    {
        uint32 plane = scratch.plane;
        this->ProjectPointToPlane(projected, scratch.normal.component, plane, current, trailing);
    }
    else
    {
        if (scratch.start_distance <= 0)
            return 0;
        uint32 plane = scratch.plane;
        if (game_progress.IntersectLinePlane(projected, previous, current.center.component, scratch.normal.component, plane) == 0)
            return 0;
    }
    uint32 vertex_index1 = (uint32)face.indices[1];
    uint32 vertex_index2 = (uint32)face.indices[2];
    const Vector3s vertex1 = mesh.Position(vertex_index1);
    const Vector3s vertex2 = mesh.Position(vertex_index2);
    if (this->PointInsideTriangle(vertex0, vertex1, vertex2, projected, scratch.normal.component) != 0)
    {
        uint32 material = face.material;
        uint32 category = material & 0xe;
        if ((material & 1) != 0 && (category == 4 || category == 12))
        {
            if (scratch.end_distance > 0)
                return 0;
            if (scratch.start_distance < 0)
                return 0;
        }
        else
        {
            output.vx = (sint16)projected[0];
            output.vy = (sint16)projected[1];
            output.vz = (sint16)projected[2];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 normal = (uint32)(sint16)(uint16)scratch.normal.component[axis];
                radius = current.radius;
                uint32 product = normal * radius;
                origin = projected[axis];
                uint32 updated = origin + (uint32)((sint32)product >> 12);
                current.center.component[axis] = (sint16)updated;
            }
        }
        return 2;
    }
    uint16 candidates[3][4];
    uint32 nearest_sq = 0xffffffff;
    for (uint32 edge = 0; edge < 3; ++edge)
    {
        uint16 *candidate = candidates[edge];
        uint32 start_idx = (uint32)face.indices[edge];
        const Vector3s start = mesh.Position(start_idx);
        uint32 end_idx = (uint32)face.indices[(edge + 1) % 3];
        const Vector3s end = mesh.Position(end_idx);
        uint32 parameter = game_progress.FindNearestPoint(candidate, start.component, end.component, current.center.component);
        sint32 point_component = current.center.xyz.x;
        sint32 candidate_component = (sint16)candidate[0];
        uint32 delta = (uint32)(point_component - candidate_component);
        uint32 xx = delta * delta;
        candidate_component = (sint16)candidate[1];
        point_component = current.center.xyz.y;
        delta = (uint32)(point_component - candidate_component);
        uint32 yy = delta * delta;
        candidate_component = (sint16)candidate[2];
        point_component = current.center.xyz.z;
        delta = (uint32)(point_component - candidate_component);
        uint32 zz = delta * delta;
        uint32 squared = xx + yy + zz;
        if (squared <= nearest_sq)
        {
            nearest_sq = squared;
            nearest_edge = edge;
            nearest_parameter = parameter;
        }
    }
    radius = current.radius;
    if (nearest_sq >= radius * radius)
        return 0;
    uint32 chosen = nearest_edge;
    detail = chosen;
    uint32 material = face.material;
    uint32 category = material & 0xe;
    if ((material & 1) == 0 || (category != 4 && category != 12))
    {
        chosen = nearest_edge;
        uint16 *candidate = candidates[chosen];
        output.vx = (sint16)candidate[0];
        output.vy = (sint16)candidate[1];
        output.vz = (sint16)candidate[2];
        sint32 cur_component = current.center.xyz.x;
        sint32 candidate_component = (sint16)candidate[0];
        sint32 dx = cur_component - candidate_component;
        scratch.correction[0] = (uint32)dx;
        candidate_component = (sint16)candidate[1];
        cur_component = current.center.xyz.y;
        sint32 dy = cur_component - candidate_component;
        scratch.correction[1] = (uint32)dy;
        candidate_component = (sint16)candidate[2];
        cur_component = current.center.xyz.z;
        sint32 dz = cur_component - candidate_component;
        scratch.correction[2] = (uint32)dz;
        radius = current.radius;
        uint32 denominator;
        uint32 expansion = 0;
        if (radius >= 0xc9)
        {
            denominator = VectorLength((uint32)dx, (uint32)dy, (uint32)dz) << 5;
            expansion = 2;
        }
        else
        {
            uint32 small = (uint32)(dx < 0 ? -dx : dx);
            uint32 middle = (uint32)(dy < 0 ? -dy : dy);
            uint32 large = (uint32)(dz < 0 ? -dz : dz);
            uint32 temporary;
            if (small > middle)
            {
                temporary = small;
                small = middle;
                middle = temporary;
            }
            if (middle > large)
            {
                temporary = middle;
                middle = large;
                large = temporary;
            }
            if (small > middle)
            {
                temporary = small;
                small = middle;
                middle = temporary;
            }
            denominator = ((large << 4) - large) * 2 + middle * 12 + small * 9;
        }
        if (denominator != 0)
        {
            uint32 quotients[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                radius = current.radius;
                uint32 difference = scratch.correction[axis];
                uint32 product = difference * (radius + expansion);
                scratch.correction[axis] = product;
                uint32 numerator = product << 5;
                quotients[axis] = numerator == 0x80000000 && denominator == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)denominator);
            }
            scratch.correction[0] = quotients[0];
            scratch.correction[1] = quotients[1];
            scratch.correction[2] = quotients[2];
        }
        else
        {
            uint32 normal = (uint32)(sint16)(uint16)scratch.normal.xyz.x;
            radius = current.radius;
            uint32 product = normal * radius;
            uint32 next_n = (uint16)scratch.normal.xyz.y;
            scratch.correction[0] = (uint32)((sint32)product >> 12);
            radius = current.radius;
            normal = (uint32)((sint32)(next_n << 16) >> 16);
            product = normal * radius;
            scratch.correction[1] = (uint32)((sint32)product >> 12);
            normal = (uint32)(sint16)(uint16)scratch.normal.xyz.z;
            radius = current.radius;
            product = normal * radius;
            scratch.correction[2] = (uint32)((sint32)product >> 12);
        }
        chosen = nearest_edge;
        candidate = candidates[chosen];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 correction = (uint16)scratch.correction[axis];
            origin = candidate[axis];
            uint32 updated = correction + origin;
            current.center.component[axis] = (sint16)updated;
        }
    }
    uint32 parameter = nearest_parameter;
    return parameter - 1 < 0xfff ? 1 : 3;
}

uint32 CollisionState::QueryObjectPlane(SweepSphere &current, const uint32 (&trailing)[3], const sint16 *previous, const CollisionGeometry &geometry, const LevelModel &model, SVECTOR &output)
{
    FUNCTION_MARKER(0x8006340c, "SLUS_008.06");
    uint32 detail;
    const LevelCollisionFace &face = level_res.CollisionFace(geometry.face);
    CollisionMesh mesh(geometry.vertices, model.vertex_count, level_res.Normals(geometry.ns, model.col_n_count));
    return QueryPlaneIntersection(current, trailing, previous, face, mesh, output, detail, 0);
}

uint32 CollisionState::ProjectPointToPlane(uint16 *output, const sint16 *normal, uint32 distance, const SweepSphere &sphere, const uint32 (&trailing)[3])
{
    FUNCTION_MARKER(0x80063434, "SLUS_008.06");
    uint32 center_xy = ((uint16)sphere.center.xyz.x | ((uint32)(uint16)sphere.center.xyz.y << 16));
    uint32 center_z_radius = (uint16)sphere.center.xyz.z | ((uint32)sphere.radius << 16);
    xport_gte_write_control(0, center_xy);
    xport_gte_write_control(1, center_z_radius);
    uint32 trailing_word0 = trailing[0];
    uint32 trailing_word1 = trailing[1];
    uint32 trailing_word2 = trailing[2];
    xport_gte_write_control(2, trailing_word0);
    xport_gte_write_control(3, trailing_word1);
    xport_gte_write_control(4, trailing_word2);
    uint32 vector = ((uint16)normal[0] | ((uint32)(uint16)normal[1] << 16));
    xport_gte_write_data(0, vector);
    vector = ((uint16)normal[2] | ((uint32)(uint16)normal[3] << 16));
    xport_gte_write_data(1, vector);
    xport_gte_execute(0x486012);
    uint32 *projection = geometry_workspace.projection;
    vector = xport_gte_read_data(25);
    projection[0] = vector;
    vector = xport_gte_read_data(26);
    projection[1] = vector;
    vector = xport_gte_read_data(27);
    projection[2] = vector;
    uint32 transformed = projection[0];
    uint32 difference = distance - transformed;
    projection[0] = difference;
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint32)(sint16)(uint16)normal[axis];
        if (axis != 0)
            difference = projection[0];
        uint32 product = component * difference;
        uint32 origin = (uint16)sphere.center.component[axis];
        result = origin + (uint32)((sint32)product >> 12);
        output[axis] = (uint16)result;
    }
    return result;
}
