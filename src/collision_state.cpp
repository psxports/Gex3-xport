#include <string.h>

#include "collision_state.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "psx.h"

CollisionState collision_state;

void CollisionState::InitializeBucketIndices()
{
    static const uint32 initial[96] = {
        0x00000014, 0x00000015, 0x00000016, 0x00000017, 0x0000001c, 0x0000001d, 0x0000001e, 0x0000001f,
        0x00000054, 0x00000055, 0x00000056, 0x00000057, 0x0000005c, 0x0000005d, 0x0000005e, 0x0000005f,
        0x00000004, 0x00000005, 0x00000006, 0x00000007, 0x0000000c, 0x0000000d, 0x0000000e, 0x0000000f,
        0x00000044, 0x00000045, 0x00000046, 0x00000047, 0x0000004c, 0x0000004d, 0x0000004e, 0x0000004f,
        0x00000012, 0x00000013, 0x00000016, 0x00000017, 0x0000001a, 0x0000001b, 0x0000001e, 0x0000001f,
        0x00000052, 0x00000053, 0x00000056, 0x00000057, 0x0000005a, 0x0000005b, 0x0000005e, 0x0000005f,
        0x00000024, 0x00000026, 0x00000027, 0x00000025, 0x00000064, 0x00000066, 0x00000067, 0x00000065,
        0x00000018, 0x00000019, 0x0000001a, 0x0000001b, 0x0000001c, 0x0000001e, 0x0000001d, 0x0000001f,
        0x00000058, 0x00000059, 0x0000005a, 0x0000005b, 0x0000005c, 0x0000005e, 0x0000005d, 0x0000005f,
        0x00000022, 0x00000023, 0x00000026, 0x00000027, 0x00000062, 0x00000063, 0x00000066, 0x00000067,
        0x00000008, 0x00000009, 0x0000000a, 0x0000000b, 0x0000000c, 0x0000000d, 0x0000000e, 0x0000000f,
        0x00000048, 0x00000049, 0x0000004a, 0x0000004b, 0x0000004c, 0x0000004d, 0x0000004e, 0x0000004f,
    };
    for (uint32 i = 0; i < 96; ++i) bucket_indices[i] = initial[i];
}

void CollisionState::Initialize()
{
    memset(&contact_point, 0, sizeof(contact_point));
    contact_matrix = 0;
    multiple_groups = 0;
    count = 0;
    memset(contacts, 0, sizeof(contacts));
}

void CollisionState::ResetContacts(void)
{
    FUNCTION_MARKER(0x80060044, "SLUS_008.06");
    this->count = 0;
    memset(this->contacts, 0, sizeof(this->contacts));
}

uint32 CollisionState::AddContact(uint32 object, uint32 game, uint32 message, uint32 contact, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060074, "SLUS_008.06");
    uint32 player = player_lifecycle.object_address;
    uint32 frame = guest_stack - 0x28;
    uint32 geometry = r_u32(contact + 0xc);
    if (object == player)
    {
        uint32 callback = r_u32(object + 0xec);
        w_u32(frame + 0x10, 0);
        if (callback != 0)
            G3DispatchStateEvent(callback, object, game, 14, frame + 0x10, frame);
        if (r_u32(frame + 0x10) == 1)
            return 1;
    }
    uint32 count = this->count;
    if ((sint32)count < 20)
    {
        CollisionContact *record = &this->contacts[count];
        uint32 value = (uint32)r_s16(contact + 0x28);
        record->delta.x = value;
        value = (uint32)r_s16(contact + 0x2a);
        record->delta.y = value;
        value = (uint32)r_s16(contact + 0x2c);
        record->delta.z = value;
        value = (uint32)r_s16(contact + 0x18);
        record->face = geometry;
        record->edge = value;
        if (geometry != 0)
        {
            value = (uint32)r_s16(geometry + 8);
            record->group = value;
        }
        uint32 flags = r_u32(contact);
        if ((flags & 8) != 0)
            record->kind = 2;
        else if ((flags & 0x10) != 0)
            record->kind = 0;
        else if ((flags & 0x20) != 0)
            record->kind = 3;
        count = this->count;
        this->count = count + 1;
    }
    return 1;
}

void CollisionState::Resolve(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060ea8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 count = this->count;
    if ((sint32)count <= 0)
    {
        output.x = 0;
        output.y = 0;
        output.z = 0;
        return;
    }
    uint32 planar = 0;
    CollisionContact *record = this->contacts;
    uint32 index = 0;
    do
    {
        if (record->kind == 0)
            ++planar;
        ++index;
        ++record;
    } while ((sint32)index < (sint32)count);
    if ((sint32)planar > 0)
        this->ResolvePlanar(output, position, radius, index, frame);
    else
        this->ResolveNonPlanar(output, position, radius, index, frame);
}

uint32 CollisionState::Query(uint8 *output, uint8 *context, uint8 *position, const uint8 *previous, uint32 argument2, uint32 argument3, uint32 mask, uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060f3c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 value = (uint32)(sint16)((uint32)position[0] | ((uint32)position[0 + 1] << 8));
    CollisionVector input;
    input.x = value;
    value = (uint32)(sint16)((uint32)position[2] | ((uint32)position[2 + 1] << 8));
    input.y = value;
    value = (uint32)(sint16)((uint32)position[4] | ((uint32)position[4 + 1] << 8));
    input.z = value;
    context[8] = 0x74;
    context[9] = 0x00;
    context[10] = 0x06;
    context[11] = 0x80;
    this->ResetContacts();
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 root = level_resources.Header(level).root;
    QueryLevel(context, position, previous, root, mask, flags | 8, frame);
    uint32 radius = ((uint32)position[6] | ((uint32)position[6 + 1] << 8));
    CollisionVector correction;
    this->Resolve(correction, input, radius, frame);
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
    value = (uint16)correction.x;
    output[0] = (uint8)value;
    output[1] = (uint8)(value >> 8);
    value = (uint16)correction.y;
    output[2] = (uint8)value;
    output[3] = (uint8)(value >> 8);
    value = (uint16)correction.z;
    output[4] = (uint8)value;
    output[5] = (uint8)(value >> 8);
    return value;
}

uint32 CollisionState::DirectionsClose(const CollisionVector &first, const CollisionVector &second, uint32 angle, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060b88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 x = first.x;
    uint32 other_x = second.x;
    uint32 xx = x * other_x;
    uint32 y = first.y;
    uint32 other_y = second.y;
    uint32 yy = y * other_y;
    uint32 z = first.z;
    uint32 other_z = second.z;
    uint32 dot = xx + yy + z * other_z;
    uint32 first_length = VectorLength(first.x, first.y, first.z, frame);
    uint32 second_length = VectorLength(second.x, second.y, second.z, frame);
    if (first_length == 0 || second_length == 0)
        return 0;
    uint32 numerator = dot;
    if ((sint32)dot <= 0xffff)
        numerator <<= 12;
    uint32 normalized = (uint32)((sint64)(sint32)numerator / (sint32)first_length);
    if ((sint32)dot > 0xffff)
        normalized <<= 12;
    normalized = (uint32)((sint64)(sint32)normalized / (sint32)second_length);
    uint32 scaled_angle = angle << 12;
    sint64 product = (sint64)(sint32)scaled_angle * (sint32)0xb60b60b7;
    uint32 high = (uint32)(product >> 32);
    uint32 adjusted = high + scaled_angle;
    uint32 native_angle = (uint32)((sint32)adjusted >> 8) - (uint32)((sint32)scaled_angle >> 31);
    uint32 threshold = G3Function8005B470(native_angle);
    return (sint32)normalized >= (sint32)threshold ? 1 : 0;
}

uint32 CollisionState::ResolveNonPlanar(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060c8c, "SLUS_008.06");
    uint32 count = this->count;
    uint32 frame = guest_stack - 0x38;
    uint32 first_index = 0;
    if ((sint32)(count - 1) > 0)
    {
        CollisionContact *first = this->contacts;
        do
        {
            uint32 second_index = first_index + 1;
            if ((sint32)second_index < (sint32)count)
            {
                CollisionContact *second = &this->contacts[second_index];
                do
                {
                    uint32 first_kind = first->kind;
                    if (first_kind - 2 < 2)
                    {
                        uint32 second_kind = second->kind;
                        if (second_kind - 2 < 2 && this->DirectionsClose(first->delta, second->delta, 30, frame) != 0)
                        {
                            uint32 first_length = VectorLengthApprox(first->delta.x, first->delta.y, first->delta.z);
                            uint32 second_length = VectorLengthApprox(second->delta.x, second->delta.y, second->delta.z);
                            if ((sint32)first_length < (sint32)second_length)
                                first->kind = 1;
                            else
                                second->kind = 1;
                        }
                    }
                    uint32 current_count = this->count;
                    ++second_index;
                    ++second;
                    if ((sint32)second_index >= (sint32)current_count)
                        break;
                } while (true);
            }
            count = this->count;
            ++first_index;
            ++first;
        } while ((sint32)first_index < (sint32)(count - 1));
        first_index = 0;
    }
    uint32 result = this->count;
    uint32 accepted = first_index;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    if ((sint32)result > 0)
    {
        count = result;
        CollisionContact *record = this->contacts;
        do
        {
            uint32 kind = record->kind;
            if (kind - 2 < 2)
            {
                uint32 sum = output.x;
                uint32 value = record->delta.x;
                output.x = sum + value;
                sum = output.y;
                value = record->delta.y;
                output.y = sum + value;
                sum = output.z;
                value = record->delta.z;
                ++accepted;
                output.z = sum + value;
            }
            ++first_index;
            result = (sint32)first_index < (sint32)count ? 1 : 0;
            ++record;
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

uint32 CollisionState::ResolvePlanar(CollisionVector &output, const CollisionVector &position, uint32 radius, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006083c, "SLUS_008.06");
    uint32 count = this->count;
    uint32 frame = guest_stack - 0x68;
    uint32 group = 0;
    uint32 sums[3] = {0, 0, 0};
    this->multiple_groups = 0;
    uint32 accepted = 0;
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        CollisionContact *record = this->contacts;
        do
        {
            uint32 kind = record->kind;
            if (kind == 2)
            {
                uint32 edge = record->edge;
                uint32 match = this->FindMatchingEdge(index, edge, count, frame);
                if ((sint32)match >= 0)
                {
                    uint32 first_face = record->face;
                    uint32 second_face = this->contacts[match].face;
                    if (this->CompareFaces(first_face, second_face, frame) != 0)
                    {
                        uint32 face = record->face;
                        record->kind = 0;
                        this->ComputeCorrection(position, radius, face, record->delta, frame);
                    }
                }
            }
            ++index;
            count = this->count;
            ++record;
        } while ((sint32)index < (sint32)count);
    }
    count = this->count;
    if ((sint32)(count - 1) > 0)
    {
        uint32 index = 0;
        CollisionContact *record = this->contacts;
        do
        {
            uint32 kind = record->kind;
            if (kind == 0)
            {
                uint32 other_index = index + 1;
                if ((sint32)other_index < (sint32)count)
                {
                    uint32 inner_count = this->count;
                    CollisionContact *other = record + 1;
                    do
                    {
                        uint32 other_kind = other->kind;
                        if (other_kind == 0)
                        {
                            uint32 first_group = record->group;
                            uint32 other_group = other->group;
                            if (first_group == other_group)
                                other->kind = 1;
                        }
                        ++other_index;
                        ++other;
                    } while ((sint32)other_index < (sint32)inner_count);
                }
            }
            ++index;
            count = this->count;
            ++record;
        } while ((sint32)index < (sint32)(count - 1));
    }
    count = this->count;
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        CollisionContact *record = this->contacts;
        do
        {
            uint32 kind = record->kind;
            if (kind == 0)
            {
                uint32 next_group = record->group;
                if (group != next_group)
                {
                    if (group != 0)
                        this->multiple_groups = 1;
                    group = record->group;
                }
                uint32 coordinate = record->delta.x;
                sums[0] += coordinate;
                coordinate = record->delta.y;
                sums[1] += coordinate;
                coordinate = record->delta.z;
                ++accepted;
                sums[2] += coordinate;
            }
            ++index;
            ++record;
        } while ((sint32)index < (sint32)count);
    }
    uint32 averages[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = sums[axis];
        if (accepted == 0)
            averages[axis] = (sint32)sum < 0 ? 1 : 0xffffffff;
        else
            averages[axis] = (uint32)((sint64)(sint32)sum / (sint32)accepted);
    }
    CollisionVector projected;
    projected.x = position.x + averages[0];
    projected.y = position.y + averages[1];
    projected.z = position.z + averages[2];
    if ((sint32)accepted >= 2)
    {
        count = this->count;
        this->ResolveIteratively(projected, count, radius, frame);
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

uint32 CollisionState::FindMatchingEdge(uint32 index, uint32 edge, uint32 count, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060188, "SLUS_008.06");
    uint32 advanced = edge + 1;
    sint64 product = (sint64)(sint32)advanced * 0x55555556;
    uint32 high = (uint32)(product >> 32);
    uint32 quotient = high - (uint32)((sint32)advanced >> 31);
    uint32 face = this->contacts[index].face;
    uint32 first = r_u16(face + (edge << 1));
    uint32 next = advanced - quotient * 3;
    uint32 second = r_u16(face + (next << 1));
    if ((sint32)count <= 0)
        return 0xffffffff;
    uint32 candidate = 0;
    const CollisionContact *record = this->contacts;
    do
    {
        if (candidate != index)
        {
            uint32 other = record->face;
            uint32 middle = r_u16(other + 2);
            uint32 start = r_u16(other);
            uint32 end = r_u16(other + 4);
            if ((first == start && (second == middle || second == end)) || (first == middle && (second == start || second == end)) || (first == end && (second == start || second == middle)))
                return candidate;
        }
        ++candidate;
        ++record;
    } while ((sint32)candidate < (sint32)count);
    return 0xffffffff;
}

uint32 CollisionState::FindUniqueVertex(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80060280, "SLUS_008.06");
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 vertex = r_u16(first + index * 2);
        bool found = false;
        for (uint32 other = 0; other < 3; ++other)
        {
            uint32 candidate = r_u16(second + other * 2);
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

uint32 CollisionState::CompareFaces(uint32 first, uint32 second, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800602e0, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 frame = guest_stack - 0x38;
    uint32 level = r_u32(game + 0x48);
    uint32 root = level_resources.Header(level).root;
    uint32 vertices = r_u32(root + 0x30);
    uint32 index = this->FindUniqueVertex(first, second);
    if ((sint32)index < 0)
        return 0;
    uint32 selected = first + (index << 1);
    uint32 other = first + (((index + 1) % 3) << 1);
    uint32 differences[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 first_index = r_u16(selected);
        uint32 second_index = r_u16(other);
        sint32 coordinate = r_s16(vertices + (first_index << 3) + axis * 2);
        sint32 other_coordinate = r_s16(vertices + (second_index << 3) + axis * 2);
        if (axis == 2)
            game = game_progress.game_root_address;
        differences[axis] = (uint32)(coordinate - other_coordinate);
    }
    level = r_u32(game + 0x48);
    root = level_resources.Header(level).root;
    uint32 normal_index = (uint32)r_s16(second + 8);
    uint32 normals = r_u32(root + 0x40);
    uint16 face_normal[3];
    this->DecodeNormal(normal_index, normals, (uint8 *)face_normal);
    uint32 dot = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 normal = (uint32)(sint16)face_normal[axis];
        uint32 difference = differences[axis];
        dot += normal * difference;
    }
    return (sint32)dot >= 0x3001 ? 1 : 0;
}

uint32 CollisionState::ComputeCorrection(const CollisionVector &position, uint32 radius, uint32 face, CollisionVector &output, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060468, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    uint32 game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 root = level_resources.Header(level).root;
    uint32 index = r_u16(face);
    uint32 normal_index = (uint32)r_s16(face + 8);
    uint32 vertices = r_u32(root + 0x30);
    uint32 normals = r_u32(root + 0x40);
    uint32 vertex = vertices + (index << 3);
    uint16 face_normal[4];
    this->DecodeNormal(normal_index, normals, (uint8 *)face_normal);
    uint32 vx = (uint32)r_s16(vertex);
    uint32 nx = (uint32)(sint16)face_normal[0];
    uint32 xx = vx * nx;
    uint32 vy = (uint32)r_s16(vertex + 2);
    uint32 ny = (uint32)(sint16)face_normal[1];
    uint32 yy = vy * ny;
    uint32 nz = (uint32)(sint16)face_normal[2];
    uint32 vz = (uint32)r_s16(vertex + 4);
    uint32 zz = vz * nz;
    uint32 coordinate = position.x;
    uint32 dx = coordinate - vx;
    uint32 relative_x = dx * nx;
    vy = (uint32)r_s16(vertex + 2);
    coordinate = position.y;
    uint32 dy = coordinate - vy;
    uint32 relative_y = dy * ny;
    vz = (uint32)r_s16(vertex + 4);
    coordinate = position.z;
    uint32 dz = coordinate - vz;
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
    uint8 matrix[20];
    coordinate = (uint16)position.x;
    matrix[0] = (uint8)coordinate;
    matrix[1] = (uint8)(coordinate >> 8);
    coordinate = (uint16)position.y;
    matrix[2] = (uint8)coordinate;
    matrix[3] = (uint8)(coordinate >> 8);
    coordinate = (uint16)position.z;
    matrix[4] = (uint8)coordinate;
    matrix[5] = (uint8)(coordinate >> 8);
    for (uint32 byte = 6; byte < 20; ++byte)
        matrix[byte] = (uint8)r_u8(frame + 0x40 + byte);
    uint16 projected[3];
    face_normal[3] = (uint16)r_u16(frame + 0x36);
    this->ProjectPointToPlane((uint8 *)projected, (const uint8 *)face_normal, plane, matrix);
    nx = (uint32)(sint16)face_normal[0];
    xx = nx * radius;
    ny = (uint32)(sint16)face_normal[1];
    yy = ny * radius;
    nz = (uint32)(sint16)face_normal[2];
    zz = nz * radius;
    uint32 projected_x = (uint32)(sint16)projected[0];
    uint32 corrected_x = (uint32)((sint32)(xx << 4) >> 16) + projected_x;
    uint32 projected_y = (uint32)(sint16)projected[1];
    uint32 corrected_y = (uint32)((sint32)(yy << 4) >> 16) + projected_y;
    uint32 projected_z = (uint32)(sint16)projected[2];
    uint32 corrected_z = (uint32)((sint32)(zz << 4) >> 16) + projected_z;
    coordinate = position.x;
    output.x = corrected_x - coordinate;
    coordinate = position.y;
    output.y = corrected_y - coordinate;
    coordinate = position.z;
    output.z = corrected_z - coordinate;
    return 1;
}

uint32 CollisionState::ResolveIteration(CollisionVector &position, uint32 count, uint32 radius, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80060684, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 accepted = 0;
    uint32 sums[3] = {0, 0, 0};
    if ((sint32)count > 0)
    {
        uint32 index = 0;
        const CollisionContact *record = this->contacts;
        do
        {
            uint32 kind = record->kind;
            if (kind == 0)
            {
                uint32 face = record->face;
                CollisionVector correction;
                this->ComputeCorrection(position, radius, face, correction, frame);
                ++accepted;
                sums[0] += correction.x;
                sums[1] += correction.y;
                sums[2] += correction.z;
            }
            ++index;
            ++record;
        } while ((sint32)index < (sint32)count);
    }
    uint32 averages[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 sum = sums[axis];
        if (accepted == 0)
            averages[axis] = (sint32)sum < 0 ? 1 : 0xffffffff;
        else
            averages[axis] = (uint32)((sint64)(sint32)sum / (sint32)accepted);
    }
    uint32 coordinate = position.x;
    position.x = coordinate + averages[0];
    coordinate = position.y;
    uint32 correction = averages[1];
    position.y = coordinate + correction;
    coordinate = position.z;
    correction = averages[2];
    uint32 result = coordinate + correction;
    position.z = result;
    return result;
}

uint32 CollisionState::ResolveIteratively(CollisionVector &position, uint32 count, uint32 radius, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800607c8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    for (uint32 pass = 0; pass < 3; ++pass)
        this->ResolveIteration(position, count, radius, frame);
    return 0;
}


uint32 CollisionState::QueryObjectBuckets(uint32 request, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061ca4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 flags = r_u32(request + 0x24);
    uint32 level = r_u32(game + 0x48);
    uint32 pool = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    uint32 terrain = level_resources.Header(level).root;
    if ((flags & 1) != 0)
    {
        uint32 first = r_u32(request + 0x14);
        uint32 second = r_u32(request + 0x18);
        uint32 object = r_u32(request + 0x28);
        uint32 hit = G3Function800622EC(terrain, (uint8 *)psx_addr(first, 8), (const uint8 *)psx_addr(second, 6), object, frame);
        if (hit != 0)
        {
            w_u32(request, 3);
            w_u32(request + 4, hit);
            w_u32(request + 8, 0);
            uint32 normal_index = (uint32)r_s16(hit + 8);
            uint32 normals = r_u32(terrain + 0x40);
            this->DecodeNormal(normal_index, normals, (uint8 *)psx_addr(request + 0xc, 6));
        }
        else
        {
            w_u32(request, 0);
            w_u32(request + 4, 0);
            w_u32(request + 8, 0);
            w_u16(request + 0xc, 0);
            w_u16(request + 0xe, 0);
            w_u16(request + 0x10, 0);
        }
    }
    flags = r_u32(request + 0x24);
    if ((flags & 8) != 0)
    {
        for (uint32 bucket = 0x40; bucket < 0x80; ++bucket)
        {
            G3CategoryObjects objects(pool, bucket);
            while (objects.current != 0)
            {
                this->QueryObject(request, objects.current, frame);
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
                flags = r_u32(request + 0x24);
            table = partitioned ? 0 : 32;
            enabled = flags & 4;
        }
        if (enabled != 0)
        {
            for (uint32 index = 0; index < 0x10; ++index)
            {
                uint32 bucket = this->bucket_indices[table + index];
                G3CategoryObjects objects(pool, bucket);
                while (objects.current != 0)
                {
                    this->QueryObject(request, objects.current, frame);
                    objects.Advance();
                }
            }
        }
    }
    return 0;
}

uint32 CollisionState::QueryObject(uint32 request, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061a7c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 result = r_u32(object + 0x30);
    if (result == 0)
        return result;
    uint32 flags = r_u32(request + 0x24);
    if ((flags & 0x80) == 0)
    {
        uint32 object_flags = r_u32(object + 0x10);
        result = flags & 0x40;
        if ((object_flags & 0x40) != 0)
            return result;
        if (result != 0)
        {
            uint32 descriptor = r_u32(object + 0x1c);
            result = level_resources.Resource(descriptor)->flags & 0x200000;
            if (result != 0)
                return result;
        }
    }
    uint32 start = r_u32(request + 0x14);
    uint32 end = r_u32(request + 0x18);
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 offset = axis << 1;
        sint32 first = r_s16(start + offset);
        sint32 last = r_s16(end + offset);
        uint32 last_word = r_u16(end + offset);
        sint32 maximum = first < last ? (sint16)last_word : first;
        sint32 extent = r_s16(object + 0xc8 + offset);
        uint32 center = r_u32(object + 0xbc + (axis << 2));
        sint32 upper = (sint32)(center + (uint32)extent);
        if (maximum < upper)
            upper = maximum;
        first = r_s16(start + offset);
        sint32 minimum = last < first ? (sint16)last_word : first;
        sint32 lower = (sint32)(center - (uint32)extent);
        if (lower < minimum)
            lower = minimum;
        if (upper < lower)
            return 1;
    }
    sint32 first = r_s16(start + 4);
    sint32 last = r_s16(end + 4);
    bool choose_end = first < last;
    uint32 last_word = r_u16(end + 4);
    sint32 maximum = choose_end ? (sint16)last_word : first;
    sint32 extent = r_s16(object + 0xcc);
    uint32 center = r_u32(object + 0xc4);
    sint32 upper = (sint32)(center + (uint32)extent);
    if (maximum < upper)
        upper = maximum;
    start = r_u32(request + 0x14);
    end = r_u32(request + 0x18);
    first = r_s16(start + 4);
    last = r_s16(end + 4);
    choose_end = last < first;
    last_word = r_u16(end + 4);
    sint32 minimum = choose_end ? (sint16)last_word : first;
    sint32 lower = (sint32)(center - (uint32)extent);
    if (lower < minimum)
        lower = minimum;
    if (upper < lower)
        return 1;
    return this->QueryObjectGeometry(request, object, frame);
}

uint32 CollisionState::CheckObjectPair(uint32 first, uint32 second, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005dd9c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (r_u32(first + 0x30) == 0)
        return 0;
    if (r_u32(first + 0x34) == 0)
        return 0;
    if (r_u32(second + 0x30) == 0)
        return 0;
    if (r_u32(second + 0x34) == 0)
        return 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 first_extent;
        uint32 second_extent;
        uint32 first_center;
        uint32 second_center;
        if (axis == 0)
        {
            second_extent = (uint32)r_s16(second + 0xc8);
            second_center = r_u32(second + 0xbc);
            first_extent = (uint32)r_s16(first + 0xc8);
            first_center = r_u32(first + 0xbc);
        }
        else
        {
            first_extent = (uint32)r_s16(first + 0xc8 + axis * 2);
            second_extent = (uint32)r_s16(second + 0xc8 + axis * 2);
            second_center = r_u32(second + 0xbc + axis * 4);
            first_center = r_u32(first + 0xbc + axis * 4);
        }
        uint32 upper = second_center + second_extent;
        uint32 first_upper = first_center + first_extent;
        if ((sint32)first_upper < (sint32)upper)
            upper = first_upper;
        uint32 lower = second_center - second_extent;
        uint32 first_lower = first_center - first_extent;
        if ((sint32)lower < (sint32)first_lower)
            lower = first_lower;
        if ((sint32)upper < (sint32)lower)
            return 1;
    }
    this->CollideObjectPair(first, second, 1, frame);
    return this->CollideObjectPair(second, first, 0, frame);
}

void CollisionState::CheckCategoryPairs(uint32 first, G3CategoryObjects second, uint32 frame)
{
    while (second.current != 0)
    {
        uint32 flags = r_u32(first + 0x18);
        bool active = (flags & 0x40) != 0;
        if (!active)
            active = (r_u32(second.current + 0x18) & 0x40) != 0;
        if (active)
            this->CheckObjectPair(first, second.current, frame);
        second.Advance();
    }
}

void CollisionState::ProcessObjectPairs(uint32 pool, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005df0c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 game = game_progress.game_root_address;
    uint32 player = player_lifecycle.object_address;
    uint32 primary = r_u32(game + 0x50);
    sint32 mode = (sint32)(sint16)game_progress.game_mode;
    uint32 player_state = r_u32(player + 0x24);
    if (mode != 1)
    {
        for (uint32 index = 0x40; index < 0x80; ++index)
        {
            G3CategoryObjects objects(pool, index);
            while (objects.current != 0)
            {
                this->CheckObjectPair(objects.current, primary, frame);
                objects.Advance();
            }
        }
        if (r_u32(player_state + 0x1fc) != 0)
        {
            for (uint32 index = 0x40; index < 0x80; ++index)
            {
                G3CategoryObjects objects(pool, index);
                while (objects.current != 0)
                {
                    uint32 linked = r_u32(player_state + 0x1fc);
                    if (objects.current != linked)
                        this->CheckObjectPair(objects.current, linked, frame);
                    objects.Advance();
                }
            }
        }
    }
    for (uint32 group = 0; group < 16; ++group)
    {
        uint32 slot = this->bucket_indices[group];
        G3CategoryObjects first(pool, slot);
        while (first.current != 0)
        {
            G3CategoryObjects second = first;
            second.Advance();
            this->CheckCategoryPairs(first.current, second, frame);
            for (uint32 other = group + 1; other < 16; ++other)
            {
                slot = this->bucket_indices[other];
                this->CheckCategoryPairs(first.current, G3CategoryObjects(pool, slot), frame);
            }
            first.Advance();
        }
    }
    for (uint32 phase = 0; phase < 3; ++phase)
    {
        uint32 first_table = phase == 0 ? 32 : 48;
        uint32 second_table = phase == 0 ? 16 : (phase == 1 ? 56 : 80);
        uint32 groups = phase == 0 ? 16 : 8;
        for (uint32 group = 0; group < groups; ++group)
        {
            uint32 slot = this->bucket_indices[first_table + group];
            G3CategoryObjects first(pool, slot);
            while (first.current != 0)
            {
                for (uint32 other = 0; other < 16; ++other)
                {
                    slot = this->bucket_indices[second_table + other];
                    this->CheckCategoryPairs(first.current, G3CategoryObjects(pool, slot), frame);
                }
                first.Advance();
            }
        }
    }
}


uint32 CollisionState::QueryObjectGeometry(uint32 request, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061118, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    uint32 sphere_mask = 0;
    uint32 descriptor = r_u32(object + 0x1c);
    sint32 model_index = r_s16(object + 0xa2);
    uint32 flags = r_u32(object + 0x14);
    uint32 models = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(models + ((uint32)model_index << 2));
    flags &= 0x20000000;
    
    if (flags != 0)
        sphere_mask = r_u32(object + 0x144);
    uint32 face_mask = 0;
    if (flags != 0)
        face_mask = r_u32(object + 0x148);
    uint32 box_mask = 0;
    if (flags != 0)
        box_mask = r_u32(object + 0x14c);
    
    uint32 matrix = r_u32(object + 0x30);
    sint32 segment_count = level_resources.Model(model).segment_count;
    uint32 segment = level_resources.Model(model).segments;
    uint32 segment_end = segment + (uint32)segment_count * 24;
    
    if (segment >= segment_end)
        return 0;
    const uint32 rotation_matrix = 0x1f8000c0;
    do
    {
        uint32 collision = r_u32(segment + 0x14);
        if (collision != 0)
        {
            G3Function800313E0((uint8 *)psx_addr(0x1f8000a0, 32), (const uint8 *)psx_addr(matrix, 32), frame);
            w_u32(0x1f8000d4, r_u32(matrix + 0x14));
            w_u32(0x1f8000d8, r_u32(matrix + 0x18));
            w_u32(0x1f8000dc, r_u32(matrix + 0x1c));
            TransposeMatrix((MATRIX *)psx_addr(0x1f8000a0, 18), (MATRIX *)psx_addr(0x1f8000c0, 18));
            SetRotMatrix((MATRIX *)psx_addr(0x1f8000a0, 20));
            SetTransMatrix((MATRIX *)psx_addr(0x1f8000a0, 32));
            for (uint32 endpoint = 0; endpoint < 2; ++endpoint)
            {
                uint32 input = r_u32(request + 0x14 + (endpoint << 2));
                xport_gte_write_data(0, r_u32(input));
                xport_gte_write_data(1, r_u32(input + 4));
                xport_gte_execute(0x480012);
                uint32 output = endpoint == 0 ? 0x1f800110 : 0x1f8000e0;
                w_u32(output, xport_gte_read_data(25));
                w_u32(output + 4, xport_gte_read_data(26));
                w_u32(output + 8, xport_gte_read_data(27));
                w_u32(0x1f800134, xport_gte_read_control(31));
            }
            uint32 start_x = r_u16(0x1f8000e0);
            uint32 start_y = r_u16(0x1f8000e4);
            uint32 start_z = r_u16(0x1f8000e8);
            uint32 end_x = r_u16(0x1f800110);
            uint32 end_y = r_u16(0x1f800114);
            uint32 end_z = r_u16(0x1f800118);
            w_u16(0x1f80011c, start_x);
            w_u16(0x1f80011e, start_y);
            w_u16(0x1f800120, start_z);
            w_u16(0x1f800124, end_x);
            w_u16(0x1f800126, end_y);
            w_u16(0x1f800128, end_z);
            uint32 sphere_count = r_u32(collision + 8);
            if (sphere_count != 0 && (sphere_mask & 1) == 0 && (r_u32(request + 0x24) & 0x20) == 0)
            {
                uint32 sphere = r_u32(collision + 0xc);
                uint32 sphere_limit = sphere + (sphere_count << 4);
                
                uint32 radius_address = sphere + 0xe;
                while (sphere < sphere_limit)
                {
                    if ((r_u32(sphere) & 0x2000) != 0)
                    {
                        uint32 type = r_u8(radius_address - 9);
                        if (type == 9 || type - 3 < 3 || type < 3)
                        {
                            uint32 game = game_progress.game_root_address;
                            game_progress.FindNearestPoint((uint8 *)psx_addr(0x1f80012c, 6), (const uint8 *)psx_addr(0x1f80011c, 6), (const uint8 *)psx_addr(0x1f800124, 6), (const uint8 *)psx_addr(sphere + 8, 6), frame);
                            sint32 point_x = r_s16(0x1f80012c);
                            sint32 center_x = r_s16(radius_address - 6);
                            uint32 dx = (uint32)(point_x - center_x);
                            uint32 square_x = dx * dx;
                            w_u32(0x1f800104, dx);
                            sint32 point_y = r_s16(0x1f80012e);
                            sint32 center_y = r_s16(radius_address - 4);
                            uint32 dy = (uint32)(point_y - center_y);
                            uint32 square_y = dy * dy;
                            w_u32(0x1f800108, dy);
                            sint32 center_z = r_s16(radius_address - 2);
                            sint32 point_z = r_s16(0x1f800130);
                            uint32 dz = (uint32)(point_z - center_z);
                            uint32 square_z = dz * dz;
                            w_u32(0x1f80010c, dz);
                            uint32 radius = r_u16(radius_address);
                            if (square_x + square_y + square_z < radius * radius)
                            {
                                point_x = r_s16(0x1f800124);
                                center_x = r_s16(radius_address - 6);
                                w_u32(0x1f800104, (uint32)(point_x - center_x));
                                point_y = r_s16(0x1f800126);
                                sint32 ax = r_s32(0x1f800104);
                                center_y = r_s16(radius_address - 4);
                                if (ax < 0)
                                    ax = -ax;
                                w_u32(0x1f800108, (uint32)(point_y - center_y));
                                point_z = r_s16(0x1f800128);
                                sint32 ay = r_s32(0x1f800108);
                                center_z = r_s16(radius_address - 2);
                                if (ay < 0)
                                    ay = -ay;
                                sint32 az = point_z - center_z;
                                sint32 signed_z = az;
                                if (az < 0)
                                    az = -az;
                                w_u32(0x1f80010c, (uint32)signed_z);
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
                                    sint32 normal_x = (sint32)(r_u32(0x1f800104) << 12) / distance;
                                    sint32 normal_y = (sint32)(r_u32(0x1f800108) << 12) / distance;
                                    sint32 normal_z = (sint32)(r_u32(0x1f80010c) << 12) / distance;
                                    w_u32(0x1f8000ec, (uint32)normal_x);
                                    w_u32(0x1f8000f0, (uint32)normal_y);
                                    w_u32(0x1f8000f4, (uint32)normal_z);
                                    uint32 scaled[3];
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        radius = r_u16(radius_address);
                                        uint32 difference = r_u32(0x1f800104 + (axis << 2));
                                        uint32 product = difference * (radius - (uint32)distance);
                                        w_u32(0x1f800104 + (axis << 2), product);
                                        scaled[axis] = (uint32)((sint32)(product << 5) / (sint32)weighted);
                                    }
                                    uint32 x = r_u16(0x1f800124);
                                    w_u32(0x1f800104, scaled[0]);
                                    uint32 delta_x = r_u16(0x1f800104);
                                    w_u16(0x1f800124, x + delta_x);
                                    uint32 y = r_u16(0x1f800126);
                                    uint32 z = r_u16(0x1f800128);
                                    w_u32(0x1f800108, scaled[1]);
                                    w_u32(0x1f80010c, scaled[2]);
                                    uint32 delta_y = r_u16(0x1f800108);
                                    uint32 delta_z = r_u16(0x1f80010c);
                                    w_u16(0x1f800126, y + delta_y);
                                    w_u16(0x1f800128, z + delta_z);
                                    uint32 rotation = rotation_matrix;
                                    SetRotMatrix((MATRIX *)psx_addr(rotation, 20));
                                    SetTransMatrix((MATRIX *)psx_addr(matrix, 32));
                                    xport_gte_write_data(0, r_u32(0x1f800124));
                                    xport_gte_write_data(1, r_u32(0x1f800128));
                                    xport_gte_execute(0x480012);
                                    w_u32(0x1f800110, xport_gte_read_data(25));
                                    w_u32(0x1f800114, xport_gte_read_data(26));
                                    w_u32(0x1f800118, xport_gte_read_data(27));
                                    w_u32(0x1f800134, xport_gte_read_control(31));
                                    rotation = rotation_matrix;
                                    VECTOR normal;
                                    ApplyMatrixLV((MATRIX *)psx_addr(rotation, 18), (VECTOR *)psx_addr(0x1f8000ec, 12), &normal);
                                    w_u32(0x1f8000f8, (uint32)normal.vx);
                                    w_u32(0x1f8000fc, (uint32)normal.vy);
                                    w_u32(0x1f800100, (uint32)normal.vz);
                                    for (uint32 axis = 0; axis < 3; ++axis)
                                    {
                                        uint32 output = r_u32(request + 0x14);
                                        uint32 value = r_u16(0x1f800110 + (axis << 2));
                                        w_u16(output + (axis << 1), value);
                                    }
                                    w_u16(request + 0xc, r_u16(0x1f8000f8));
                                    w_u16(request + 0xe, r_u16(0x1f8000fc));
                                    uint32 last_normal = r_u16(0x1f800100);
                                    w_u32(request, 1);
                                    w_u32(request + 4, sphere);
                                    w_u32(request + 8, object);
                                    w_u16(request + 0x10, last_normal);
                                }
                            }
                        }
                    }
                    
                    sphere += 0x10;
                    radius_address += 0x10;
                }
            }
            if (r_u32(collision) != 0 && (face_mask & 1) == 0)
            {
                uint32 current_model = model;
                SVECTOR face_normal;
                uint32 hit = this->TraceFaceArray((uint8 *)psx_addr(0x1f800124, 8), (const uint8 *)psx_addr(0x1f80011c, 6), (const uint8 *)psx_addr(collision, 8), current_model, (uint8 *)&face_normal, frame);
                if (hit != 0)
                {
                    ApplyMatrixSV((MATRIX *)psx_addr(0x1f8000c0, 20), &face_normal, (SVECTOR *)psx_addr(request + 0xc, 6));
                    w_u32(request, 2);
                    w_u32(request + 4, hit);
                    w_u32(request + 8, object);
                }
            }
            uint32 box_count = r_u32(collision + 0x10);
            if (box_count != 0 && (box_mask & 1) == 0)
            {
                uint32 box = r_u32(collision + 0x14);
                uint32 limit = box + box_count * 28;
                uint32 bounds = box + 8;
                while (box < limit)
                {
                    sint32 component = r_s16(bounds + 0xe);
                    sint32 scale = r_s16(object + 0x68);
                    sint32 product = component * scale;
                    component = r_s16(bounds + 0x10);
                    w_u16(bounds + 2, (uint32)(product >> 12));
                    scale = r_s16(object + 0x6a);
                    product = component * scale;
                    component = r_s16(bounds + 0x12);
                    w_u16(bounds + 4, (uint32)(product >> 12));
                    scale = r_s16(object + 0x6c);
                    product = component * scale;
                    component = r_s16(bounds + 8);
                    w_u16(bounds + 6, (uint32)(product >> 12));
                    scale = r_s16(object + 0x68);
                    product = component * scale;
                    component = r_s16(bounds + 0xa);
                    w_u16(bounds - 4, (uint32)(product >> 12));
                    scale = r_s16(object + 0x6a);
                    product = component * scale;
                    component = r_s16(bounds + 0xc);
                    w_u16(bounds - 2, (uint32)(product >> 12));
                    scale = r_s16(object + 0x6c);
                    product = component * scale;
                    box += 0x1c;
                    w_u16(bounds, (uint32)(product >> 12));
                    bounds += 0x1c;
                }
                SVECTOR box_normal;
                uint32 hit = this->TraceBoxArray((uint8 *)psx_addr(0x1f800124, 6), (const uint8 *)psx_addr(0x1f80011c, 6), (const uint8 *)psx_addr(collision + 0x10, 8), (uint8 *)&box_normal);
                if (hit != 0)
                {
                    ApplyMatrixSV((MATRIX *)psx_addr(0x1f8000c0, 20), &box_normal, (SVECTOR *)psx_addr(request + 0xc, 6));
                    w_u32(request, 5);
                    w_u32(request + 4, hit);
                    w_u32(request + 8, object);
                }
            }
            bool changed = false;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 local_coordinate = r_s16(0x1f800124 + (axis << 1));
                sint32 original_coordinate = r_s32(0x1f800110 + (axis << 2));
                if (local_coordinate != original_coordinate)
                {
                    changed = true;
                    break;
                }
            }
            if (changed)
            {
                w_u16(request + 0x1c, r_u16(0x1f800124));
                w_u16(request + 0x1e, r_u16(0x1f800126));
                w_u16(request + 0x20, r_u16(0x1f800128));
                uint32 rotation = rotation_matrix;
                SetRotMatrix((MATRIX *)psx_addr(rotation, 20));
                SetTransMatrix((MATRIX *)psx_addr(matrix, 32));
                xport_gte_write_data(0, r_u32(0x1f800124));
                xport_gte_write_data(1, r_u32(0x1f800128));
                xport_gte_execute(0x480012);
                w_u32(0x1f800110, xport_gte_read_data(25));
                w_u32(0x1f800114, xport_gte_read_data(26));
                w_u32(0x1f800118, xport_gte_read_data(27));
                w_u32(0x1f800134, xport_gte_read_control(31));
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 output = r_u32(request + 0x14);
                    uint32 value = r_u16(0x1f800110 + (axis << 2));
                    w_u16(output + (axis << 1), value);
                }
            }
        }
        sphere_mask = (uint32)((sint32)sphere_mask >> 1);
        face_mask = (uint32)((sint32)face_mask >> 1);
        sint32 final_mask = (sint32)box_mask;
        segment += 0x18;
        box_mask = (uint32)(final_mask >> 1);
        uint32 limit = segment_end;
        matrix += 0x20;
        if (segment >= limit)
            break;
    } while (true);
    return 0;
}


uint32 CollisionState::QueryPlaneIntersection(uint8 *current, const uint8 *previous, uint32 geometry, uint32 output, uint8 *detail_output, uint32 flags, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80062c4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    w_u32(frame + 0x6c, output);
    uint32 face = r_u32(geometry + 8);
    uint32 vertices = r_u32(geometry + 0x10);
    uint32 first_index = (uint32)r_s16(face);
    detail_output[0] = 0xff;
    detail_output[1] = 0xff;
    detail_output[2] = 0xff;
    detail_output[3] = 0xff;
    uint32 coordinate = ((uint32)current[0] | ((uint32)current[0 + 1] << 8));
    uint32 first = vertices + (first_index << 3);
    uint32 origin = r_u16(first);
    w_u16(0x1f800060, coordinate - origin);
    for (uint32 axis = 1; axis < 3; ++axis)
    {
        coordinate = ((uint32)current[axis * 2] | ((uint32)current[axis * 2 + 1] << 8));
        origin = r_u16(first + axis * 2);
        w_u16(0x1f800060 + axis * 2, coordinate - origin);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        coordinate = ((uint32)previous[axis * 2] | ((uint32)previous[axis * 2 + 1] << 8));
        origin = r_u16(first + axis * 2);
        w_u16(0x1f800066 + axis * 2, coordinate - origin);
    }
    origin = r_u16(first);
    w_u16(0x1f80006c, origin);
    origin = r_u16(first + 2);
    uint32 nearest_edge = 0;
    w_u16(0x1f80006e, origin);
    origin = r_u16(first + 4);
    uint32 nearest_parameter = 0;
    w_u16(0x1f800070, origin);
    uint32 normal_index;
    uint32 normals;
    if ((flags & 1) != 0)
    {
        normal_index = r_u16(face + 8);
        normals = r_u32(geometry + 0xc);
        normal_index = (uint32)((sint32)((0u - normal_index) << 16) >> 16);
    }
    else
    {
        normal_index = (uint32)r_s16(face + 8);
        normals = r_u32(geometry + 0xc);
    }
    this->DecodeNormal(normal_index, normals, (uint8 *)psx_addr(0x1f800054, 6));
    uint32 matrix_first = r_u32(0x1f800060);
    uint32 matrix_second = r_u32(0x1f800064);
    xport_gte_write_control(0, matrix_first);
    xport_gte_write_control(1, matrix_second);
    uint32 matrix_third = r_u32(0x1f800068);
    uint32 matrix_fourth = r_u32(0x1f80006c);
    uint32 matrix_fifth = r_u32(0x1f800070);
    xport_gte_write_control(2, matrix_third);
    xport_gte_write_control(3, matrix_fourth);
    xport_gte_write_control(4, matrix_fifth);
    uint32 vector = r_u32(0x1f800054);
    xport_gte_write_data(0, vector);
    vector = r_u32(0x1f800058);
    xport_gte_write_data(1, vector);
    xport_gte_execute(0x486012);
    vector = xport_gte_read_data(25);
    w_u32(0x1f800080, vector);
    vector = xport_gte_read_data(26);
    w_u32(0x1f800084, vector);
    vector = xport_gte_read_data(27);
    w_u32(0x1f800088, vector);
    if (this->plane_test_mode != 0)
    {
        sint32 start_distance = r_s32(0x1f800084);
        if (start_distance <= 0 && r_s32(0x1f800080) > 0)
            return 0xffffffff;
    }
    else
    {
        sint32 end_distance = r_s32(0x1f800080);
        sint32 start_distance = r_s32(0x1f800084);
        if (end_distance >= start_distance)
            return 0xffffffff;
    }
    uint16 projected[3];
    uint32 radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
    sint32 end_distance = r_s32(0x1f800080);
    if (end_distance >= (sint32)radius)
        return 0xffffffff;
    if (end_distance >= 0)
    {
        uint32 plane = r_u32(0x1f800088);
        this->ProjectPointToPlane((uint8 *)projected, (const uint8 *)psx_addr(0x1f800054, 8), plane, (const uint8 *)current);
    }
    else
    {
        if (r_s32(0x1f800084) <= 0)
            return 0;
        uint32 game = game_progress.game_root_address;
        uint32 plane = r_u32(0x1f800088);
        w_u32(frame + 0x10, plane);
        if (game_progress.IntersectLinePlane((uint8 *)projected, previous, (const uint8 *)current, (const uint8 *)psx_addr(0x1f800054, 8), plane, frame) == 0)
            return 0;
    }
    uint32 second_index = (uint32)r_s16(face + 2);
    vertices = r_u32(geometry + 0x10);
    uint32 third_index = (uint32)r_s16(face + 4);
    w_u32(frame + 0x10, 0x1f800054);
    if (this->PointInsideTriangle((const uint8 *)psx_addr(first, 6),(const uint8 *)psx_addr(vertices + (second_index << 3), 6),(const uint8 *)psx_addr(vertices + (third_index << 3), 6), (const uint8 *)projected, (const uint8 *)psx_addr(0x1f800054, 6), frame) != 0)
    {
        uint32 material = r_u16(face + 6);
        uint32 category = material & 0xe;
        if ((material & 1) != 0 && (category == 4 || category == 12))
        {
            if (r_s32(0x1f800080) > 0)
                return 0;
            if (r_s32(0x1f800084) < 0)
                return 0;
        }
        else
        {
            coordinate = projected[0];
            output = r_u32(frame + 0x6c);
            w_u16(output, coordinate);
            for (uint32 axis = 1; axis < 3; ++axis)
            {
                coordinate = projected[axis];
                w_u16(output + axis * 2, coordinate);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 normal = (uint32)r_s16(0x1f800054 + axis * 2);
                radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
                uint32 product = normal * radius;
                origin = projected[axis];
                uint32 updated = origin + (uint32)((sint32)product >> 12);
                current[axis * 2] = (uint8)updated;
                current[axis * 2 + 1] = (uint8)(updated >> 8);
            }
        }
        return 2;
    }
    uint16 candidates[3][4];
    uint32 nearest_squared = 0xffffffff;
    for (uint32 edge = 0; edge < 3; ++edge)
    {
        uint16 *candidate = candidates[edge];
        uint32 start_index = (uint32)r_s16(face + edge * 2);
        vertices = r_u32(geometry + 0x10);
        uint32 start = vertices + (start_index << 3);
        uint32 end_index = (uint32)r_s16(face + ((edge + 1) % 3) * 2);
        uint32 game = game_progress.game_root_address;
        uint32 parameter = game_progress.FindNearestPoint((uint8 *)candidate, (const uint8 *)psx_addr(start, 6), (const uint8 *)psx_addr(vertices + (end_index << 3), 6), (const uint8 *)current, frame);
        sint32 point_component = (sint16)((uint32)current[0] | ((uint32)current[0 + 1] << 8));
        sint32 candidate_component = (sint16)candidate[0];
        uint32 delta = (uint32)(point_component - candidate_component);
        uint32 xx = delta * delta;
        candidate_component = (sint16)candidate[1];
        point_component = (sint16)((uint32)current[2] | ((uint32)current[2 + 1] << 8));
        delta = (uint32)(point_component - candidate_component);
        uint32 yy = delta * delta;
        candidate_component = (sint16)candidate[2];
        point_component = (sint16)((uint32)current[4] | ((uint32)current[4 + 1] << 8));
        delta = (uint32)(point_component - candidate_component);
        uint32 zz = delta * delta;
        uint32 squared = xx + yy + zz;
        if (squared <= nearest_squared)
        {
            nearest_squared = squared;
            nearest_edge = edge;
            nearest_parameter = parameter;
        }
    }
    radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
    if (nearest_squared >= radius * radius)
        return 0;
    uint32 chosen = nearest_edge;
    detail_output[0] = (uint8)chosen;
    detail_output[1] = (uint8)(chosen >> 8);
    detail_output[2] = (uint8)(chosen >> 16);
    detail_output[3] = (uint8)(chosen >> 24);
    uint32 material = r_u16(face + 6);
    uint32 category = material & 0xe;
    if ((material & 1) == 0 || (category != 4 && category != 12))
    {
        chosen = nearest_edge;
        output = r_u32(frame + 0x6c);
        uint16 *candidate = candidates[chosen];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            coordinate = candidate[axis];
            w_u16(output + axis * 2, coordinate);
        }
        sint32 current_component = (sint16)((uint32)current[0] | ((uint32)current[0 + 1] << 8));
        sint32 candidate_component = (sint16)candidate[0];
        sint32 dx = current_component - candidate_component;
        w_u32(0x1f800090, (uint32)dx);
        candidate_component = (sint16)candidate[1];
        current_component = (sint16)((uint32)current[2] | ((uint32)current[2 + 1] << 8));
        sint32 dy = current_component - candidate_component;
        w_u32(0x1f800094, (uint32)dy);
        candidate_component = (sint16)candidate[2];
        current_component = (sint16)((uint32)current[4] | ((uint32)current[4 + 1] << 8));
        sint32 dz = current_component - candidate_component;
        w_u32(0x1f800098, (uint32)dz);
        radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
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
                radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
                uint32 difference = r_u32(0x1f800090 + axis * 4);
                uint32 product = difference * (radius + expansion);
                w_u32(0x1f800090 + axis * 4, product);
                uint32 numerator = product << 5;
                quotients[axis] = numerator == 0x80000000 && denominator == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)denominator);
            }
            w_u32(0x1f800090, quotients[0]);
            w_u32(0x1f800094, quotients[1]);
            w_u32(0x1f800098, quotients[2]);
        }
        else
        {
            uint32 normal = (uint32)r_s16(0x1f800054);
            radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
            uint32 product = normal * radius;
            uint32 next_normal = r_u16(0x1f800056);
            w_u32(0x1f800090, (uint32)((sint32)product >> 12));
            radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
            normal = (uint32)((sint32)(next_normal << 16) >> 16);
            product = normal * radius;
            w_u32(0x1f800094, (uint32)((sint32)product >> 12));
            normal = (uint32)r_s16(0x1f800058);
            radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
            product = normal * radius;
            w_u32(0x1f800098, (uint32)((sint32)product >> 12));
        }
        chosen = nearest_edge;
        candidate = candidates[chosen];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 correction = r_u16(0x1f800090 + axis * 4);
            origin = candidate[axis];
            uint32 updated = correction + origin;
            current[axis * 2] = (uint8)updated;
            current[axis * 2 + 1] = (uint8)(updated >> 8);
        }
    }
    uint32 parameter = nearest_parameter;
    return parameter - 1 < 0xfff ? 1 : 3;
}


uint32 CollisionState::ProjectPointToPlane(uint8 *output, const uint8 *normal, uint32 distance, const uint8 *matrix)
{
    FUNCTION_MARKER(0x80063434, "SLUS_008.06");
    uint32 first = ((uint32)matrix[0] | ((uint32)matrix[1] << 8) | ((uint32)matrix[2] << 16) | ((uint32)matrix[3] << 24));
    uint32 second = ((uint32)matrix[4] | ((uint32)matrix[5] << 8) | ((uint32)matrix[6] << 16) | ((uint32)matrix[7] << 24));
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    uint32 third = ((uint32)matrix[8] | ((uint32)matrix[9] << 8) | ((uint32)matrix[10] << 16) | ((uint32)matrix[11] << 24));
    uint32 fourth = ((uint32)matrix[12] | ((uint32)matrix[13] << 8) | ((uint32)matrix[14] << 16) | ((uint32)matrix[15] << 24));
    uint32 fifth = ((uint32)matrix[16] | ((uint32)matrix[17] << 8) | ((uint32)matrix[18] << 16) | ((uint32)matrix[19] << 24));
    xport_gte_write_control(2, third);
    xport_gte_write_control(3, fourth);
    xport_gte_write_control(4, fifth);
    uint32 vector = ((uint32)normal[0] | ((uint32)normal[1] << 8) | ((uint32)normal[2] << 16) | ((uint32)normal[3] << 24));
    xport_gte_write_data(0, vector);
    vector = ((uint32)normal[4] | ((uint32)normal[5] << 8) | ((uint32)normal[6] << 16) | ((uint32)normal[7] << 24));
    xport_gte_write_data(1, vector);
    xport_gte_execute(0x486012);
    vector = xport_gte_read_data(25);
    w_u32(0x1f800000, vector);
    vector = xport_gte_read_data(26);
    w_u32(0x1f800004, vector);
    vector = xport_gte_read_data(27);
    w_u32(0x1f800008, vector);
    uint32 transformed = r_u32(0x1f800000);
    uint32 difference = distance - transformed;
    w_u32(0x1f800000, difference);
    uint32 result = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 component = (uint32)(sint16)((uint32)normal[axis * 2] | ((uint32)normal[axis * 2 + 1] << 8));
        if (axis != 0)
            difference = r_u32(0x1f800000);
        uint32 product = component * difference;
        uint32 origin = ((uint32)matrix[axis * 2] | ((uint32)matrix[axis * 2 + 1] << 8));
        result = origin + (uint32)((sint32)product >> 12);
        output[axis * 2] = (uint8)result;
        output[axis * 2 + 1] = (uint8)(result >> 8);
    }
    return result;
}

uint32 CollisionState::PointInsideTriangle(const uint8 *first, const uint8 *second, const uint8 *third, const uint8 *point, const uint8 *normal, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005f164, "SLUS_008.06");
    sint32 nx = (sint16)((uint32)normal[0] | ((uint32)normal[1] << 8));
    sint32 ny = (sint16)((uint32)normal[2] | ((uint32)normal[3] << 8));
    if (nx < 0)
        nx = -nx;
    if (ny < 0)
        ny = -ny;
    sint32 nz = (sint16)((uint32)normal[4] | ((uint32)normal[5] << 8));
    if (nz < 0)
        nz = -nz;
    uint32 first_axis = 0;
    uint32 second_axis = 2;
    if (ny < nx)
    {
        if (nz < nx)
        {
            first_axis = 2;
            second_axis = 4;
        }
    }
    else if (nz < ny)
        second_axis = 4;
    uint16 triangle[6];
    triangle[0] = (uint16)((uint32)first[first_axis] | ((uint32)first[first_axis + 1] << 8));
    triangle[1] = (uint16)((uint32)first[second_axis] | ((uint32)first[second_axis + 1] << 8));
    triangle[2] = (uint16)((uint32)second[first_axis] | ((uint32)second[first_axis + 1] << 8));
    triangle[3] = (uint16)((uint32)second[second_axis] | ((uint32)second[second_axis + 1] << 8));
    triangle[4] = (uint16)((uint32)third[first_axis] | ((uint32)third[first_axis + 1] << 8));
    triangle[5] = (uint16)((uint32)third[second_axis] | ((uint32)third[second_axis + 1] << 8));
    uint32 x = ((uint32)point[first_axis] | ((uint32)point[first_axis + 1] << 8));
    uint32 y = ((uint32)point[second_axis] | ((uint32)point[second_axis + 1] << 8));
    return G3Function8005F008(triangle, (sint16)x, (sint16)y);
}


uint32 CollisionState::DecodeNormal(uint32 index, uint32 normals, uint8 *output)
{
    FUNCTION_MARKER(0x8005f304, "SLUS_008.06");
    sint32 selected = (sint16)(index & 0xffff);
    bool negative = selected < 0;
    uint32 magnitude = (uint32)(negative ? -selected : selected);
    uint32 cursor = normals + magnitude * 6;
    uint32 encoded = r_u16(cursor);
    sint32 x = (sint32)(encoded << 18) >> 18;
    if (negative)
        x = -x;
    output[0] = (uint8)x;
    output[1] = (uint8)((uint32)x >> 8);
    uint32 value = r_u16(cursor + 2);
    uint32 decoded = negative ? 0 - value : value;
    output[2] = (uint8)decoded;
    output[3] = (uint8)(decoded >> 8);
    value = r_u16(cursor + 4);
    decoded = negative ? 0 - value : value;
    output[4] = (uint8)decoded;
    output[5] = (uint8)(decoded >> 8);
    return encoded >> 14;
}



uint32 CollisionState::ResolveBoxSphere(const uint8 *box, uint8 *point, const uint8 *previous, uint8 *normal, uint32 owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005e3c8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x78;
    uint16 closest[3];
    uint16 sphere_normal[3];
    if (this->ClampPointToBox(closest, box, point) != 0)
    {
        uint16 trace_point[3] = {0, 0, 0};
        uint16 trace_normal[3] = {0, 0, 0};
        uint16 alternate_point[3] = {0, 0, 0};
        uint16 alternate_normal[3] = {0, 0, 0};
        uint32 result = this->TraceBox((uint8 *)trace_point, (uint8 *)trace_normal, (uint8 *)alternate_point, (uint8 *)alternate_normal, (const uint8 *)point, previous, box);
        if (result != 0)
        {
            uint32 value = trace_normal[0];
            WriteLe16(normal, value);
            value = trace_normal[1];
            WriteLe16(normal + 2, value);
            value = trace_normal[2];
            WriteLe16(normal + 4, value);
            uint32 x = trace_point[0];
            uint32 y = trace_point[1];
            uint32 z = trace_point[2];
            this->contact_point.vx = (uint16)(x);
            this->contact_point.vy = (uint16)(y);
            this->contact_point.vz = (uint16)(z);
            sint32 direction = (sint16)ReadLe16(normal);
            uint32 radius = ReadLe16(point + 6);
            uint32 product = (uint32)direction * radius;
            WriteLe16(point, x + (uint32)((sint32)product >> 12));
            direction = (sint16)ReadLe16(normal + 2);
            radius = ReadLe16(point + 6);
            product = (uint32)direction * radius;
            y = trace_point[1];
            WriteLe16(point + 2, y + (uint32)((sint32)product >> 12));
            direction = (sint16)ReadLe16(normal + 4);
            radius = ReadLe16(point + 6);
            product = (uint32)direction * radius;
            z = trace_point[2];
            WriteLe16(point + 4, z + (uint32)((sint32)product >> 12));
            return result;
        }
        uint32 current_x = ReadLe16(point);
        uint32 previous_x = ReadLe16(previous);
        uint32 delta = current_x - previous_x;
        
        sint32 dx = (sint32)(delta << 16) >> 16;
        uint32 current_y = ReadLe16(point + 2);
        uint32 previous_y = ReadLe16(previous + 2);
        uint32 absolute_x = (uint32)(dx < 0 ? -dx : dx);
        delta = current_y - previous_y;
        
        sint32 dy = (sint32)(delta << 16) >> 16;
        uint32 current_z = ReadLe16(point + 4);
        uint32 previous_z = ReadLe16(previous + 4);
        uint32 absolute_y = (uint32)(dy < 0 ? -dy : dy);
        
        
        delta = current_z - previous_z;
        
        sint32 dz = (sint32)(delta << 16) >> 16;
        uint32 absolute_z = (uint32)(dz < 0 ? -dz : dz);
        sint32 low_x = (sint32)(absolute_x << 16) >> 16;
        
        if ((sint32)(absolute_x << 16) >= (sint32)(absolute_y << 16) && low_x >= ((sint32)(absolute_z << 16) >> 16))
        {
            uint32 bound = ReadLe16(box + (dx < 0 ? 0x0a : 4));
            uint32 radius = ReadLe16(point + 6);
            uint32 direction;
            if (dx < 0)
            {
                WriteLe16(point, bound + radius);
                direction = 0x1000;
            }
            else
            {
                WriteLe16(point, bound - radius);
                direction = 0xfffff000;
            }
            WriteLe16(normal, direction);
            WriteLe16(normal + 2, 0);
            WriteLe16(normal + 4, 0);
            return 1;
        }
        sint32 y_magnitude = (sint16)absolute_y;
        sint32 x_magnitude = (sint16)absolute_x;
        bool use_y = y_magnitude >= x_magnitude;
        if (use_y)
            use_y = y_magnitude >= (sint16)absolute_z;
        if (use_y)
        {
            sint32 displacement = dy;
            uint32 bound = ReadLe16(box + (displacement < 0 ? 0x0c : 6));
            uint32 radius = ReadLe16(point + 6);
            uint32 direction;
            if (displacement < 0)
            {
                WriteLe16(point + 2, bound + radius);
                direction = 0x1000;
            }
            else
            {
                WriteLe16(point + 2, bound - radius);
                direction = 0xfffff000;
            }
            WriteLe16(normal, 0);
            WriteLe16(normal + 2, direction);
            WriteLe16(normal + 4, 0);
            return 1;
        }
        sint32 displacement = dz;
        uint32 direction;
        if (displacement > 0)
        {
            uint32 bound = ReadLe16(box + 8);
            uint32 radius = ReadLe16(point + 6);
            WriteLe16(point + 4, bound - radius);
            direction = 0xfffff000;
        }
        else
        {
                        sint32 scale = owner != 0 ? r_s16(owner + 0x6c) : 0x1000;
            uint32 base;
            uint32 change;
            if (owner != 0 && scale != 0x1000)
            {
                sint32 ratio = scale == 0 ? -1 : 0x1000000 / scale;
                sint32 bound = (sint16)ReadLe16(box + 0x0e);
                uint32 radius = ReadLe16(point + 6);
                sint32 z = (sint16)ReadLe16(point + 4);
                uint32 product = ((uint32)bound + radius - (uint32)z) * (uint32)ratio;
                base = ReadLe16(point + 4);
                change = (uint32)((sint32)product >> 12);
            }
            else
            {
                base = ReadLe16(box + 0x0e);
                change = ReadLe16(point + 6);
            }
            WriteLe16(point + 4, base + change);
            direction = 0x1000;
        }
        WriteLe16(normal, 0);
        WriteLe16(normal + 2, 0);
        WriteLe16(normal + 4, direction);
        return 1;
    }
    if (this->SphereNormalFromCenter(point, closest, sphere_normal) != 0)
    {
        uint32 x = closest[0];
        uint32 y = closest[1];
        uint32 z = closest[2];
        uint32 value = sphere_normal[0];
        this->contact_point.vx = (uint16)(x);
        this->contact_point.vy = (uint16)(y);
        this->contact_point.vz = (uint16)(z);
        WriteLe16(normal, value);
        value = sphere_normal[1];
        WriteLe16(normal + 2, value);
        value = sphere_normal[2];
        WriteLe16(normal + 4, value);
        return 1;
    }
    uint32 result = this->TraceBox((uint8 *)psx_addr(frame + 0x28, 6), (uint8 *)psx_addr(frame + 0x38, 6), (uint8 *)psx_addr(frame + 0x30, 6), (uint8 *)psx_addr(frame + 0x40, 6), (const uint8 *)point, previous, box);
    uint32 x = r_u16(frame + 0x28);
    uint32 y = r_u16(frame + 0x2a);
    uint32 z = r_u16(frame + 0x2c);
    uint32 value = r_u16(frame + 0x38);
    this->contact_point.vx = (uint16)(x);
    this->contact_point.vy = (uint16)(y);
    this->contact_point.vz = (uint16)(z);
    WriteLe16(normal, value);
    value = r_u16(frame + 0x3a);
    WriteLe16(normal + 2, value);
    value = r_u16(frame + 0x3c);
    WriteLe16(normal + 4, value);
    return result;
}


uint32 CollisionState::ClampPointToBox(uint16 *output, const uint8 *box, uint8 *point)
{
    FUNCTION_MARKER(0x8005e7b4, "SLUS_008.06");
    uint32 result = 1;
    for (uint32 offset = 0; offset < 6; offset += 2)
    {
        sint32 coordinate = (sint16)ReadLe16(point + offset);
        sint32 lower = (sint16)ReadLe16(box + 4 + offset);
        uint32 raw_coordinate = ReadLe16(point + offset);
        uint32 bound = ReadLe16(box + 4 + offset);
        bool clamped = coordinate < lower;
        if (!clamped)
        {
            sint32 upper = (sint16)ReadLe16(box + 0x0a + offset);
            bound = ReadLe16(box + 0x0a + offset);
            clamped = upper < coordinate;
        }
        if (clamped)
        {
            output[offset >> 1] = (uint16)bound;
            result = 0;
        }
        else
            output[offset >> 1] = (uint16)raw_coordinate;
    }
    return result;
}


uint32 CollisionState::SphereNormalFromCenter(uint8 *point, const uint16 *center, uint16 *normal)
{
    FUNCTION_MARKER(0x8005e888, "SLUS_008.06");
    sint32 coordinate = (sint16)ReadLe16(point);
    sint32 origin = (sint16)center[0];
    sint32 dx = coordinate - origin;
    uint32 square_x = (uint32)dx * (uint32)dx;
    coordinate = (sint16)ReadLe16(point + 2);
    origin = (sint16)center[1];
    sint32 dy = coordinate - origin;
    uint32 square_y = (uint32)dy * (uint32)dy;
    coordinate = (sint16)ReadLe16(point + 4);
    origin = (sint16)center[2];
    sint32 dz = coordinate - origin;
    uint32 square_z = (uint32)dz * (uint32)dz;
    uint32 radius = ReadLe16(point + 6);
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
    radius = ReadLe16(point + 6);
    value = (uint32)dx;
    uint32 product = value * radius;
    uint32 x = (uint32)((sint32)(product << 5) / (sint32)weighted);
    radius = ReadLe16(point + 6);
    value = (uint32)dy;
    product = value * radius;
    uint32 y = (uint32)((sint32)(product << 5) / (sint32)weighted);
    radius = ReadLe16(point + 6);
    value = (uint32)dz;
    product = value * radius;
    uint32 z = (uint32)((sint32)(product << 5) / (sint32)weighted);
    x = (uint16)x;
    value = center[0];
    WriteLe16(point, value + x);
    value = center[1];
    y = (uint16)y;
    WriteLe16(point + 2, value + y);
    value = center[2];
    z = (uint16)z;
    WriteLe16(point + 4, value + z);
    return 1;
}


uint32 CollisionState::TraceBox(uint8 *point, uint8 *normal, uint8 *alternate_point, uint8 *alternate_normal, const uint8 *end, const uint8 *start, const uint8 *box)
{
    FUNCTION_MARKER(0x8005f9f4, "SLUS_008.06");
    BoxIntersectionResults results;
    results.first_normal = normal;
    sint32 end_x = (sint16)ReadLe16(end);
    sint32 start_x = (sint16)ReadLe16(start);
    sint32 dx = end_x - start_x;
    uint32 differences[3];
    differences[0] = (uint32)dx;
    sint32 end_y = (sint16)ReadLe16(end + 2);
    sint32 start_y = (sint16)ReadLe16(start + 2);
    results.first_time = 0x1001;
    results.second_time = 0x1001;
    results.first_point = point;
    results.second_point = alternate_point;
    results.second_normal = alternate_normal;
    differences[1] = (uint32)(end_y - start_y);
    sint32 end_z = (sint16)ReadLe16(end + 4);
    sint32 start_z = (sint16)ReadLe16(start + 4);
    uint16 plane_normal[3];
    plane_normal[0] = 0xf000;
    plane_normal[1] = 0;
    plane_normal[2] = 0;
    differences[2] = (uint32)(end_z - start_z);
    uint32 coordinate = ReadLe16(start);
    uint32 plane = ReadLe16(box + 4);
    
    
    
    
    this->CheckBoxPlane((sint16)(0 - coordinate), -dx, (sint16)(0 - plane), start, differences, box, &CollisionState::BoxContainsYZ, plane_normal, &results);
    for (uint32 phase = 1; phase < 6; ++phase)
    {
        uint32 axis = phase >> 1;
        bool negative = (phase & 1) == 0;
        uint32 value = negative ? 0xf000 : 0x1000;
        plane_normal[0] = (uint16)(axis == 0 ? value : 0);
        plane_normal[1] = (uint16)(axis == 1 ? value : 0);
        plane_normal[2] = (uint16)(axis == 2 ? value : 0);
        BoxPlaneCheck callback = axis == 0 ? &CollisionState::BoxContainsYZ : axis == 1 ? &CollisionState::BoxContainsXZ : &CollisionState::BoxContainsXY;
        if (negative)
        {
            coordinate = ReadLe16(start + (axis << 1));
            uint32 delta = (uint16)differences[axis];
            plane = ReadLe16(box + 4 + (axis << 1));
            
            
            
            
            this->CheckBoxPlane((sint16)(0 - coordinate), (sint16)(0 - delta), (sint16)(0 - plane), start, differences, box, callback, plane_normal, &results);
        }
        else
        {
            sint32 signed_coordinate = (sint16)ReadLe16(start + (axis << 1));
            sint32 signed_plane = (sint16)ReadLe16(box + 0xa + (axis << 1));
            
            
            
            
            sint32 delta = (sint32)differences[axis];
            this->CheckBoxPlane(signed_coordinate, delta, signed_plane, start, differences, box, callback, plane_normal, &results);
        }
    }
    if (results.second_time != 0x1001)
        return 2;
    return results.first_time != 0x1001;
}


void CollisionState::CheckBoxPlane(sint32 start_coordinate, sint32 delta, sint32 plane, const uint8 *start, const uint32 *differences, const uint8 *box, BoxPlaneCheck callback, const uint16 *normal, BoxIntersectionResults *results)
{
    FUNCTION_MARKER(0x8005f8e8, "SLUS_008.06");
    if (delta == 0)
        return;
    sint32 first = (sint16)start_coordinate;
    sint32 boundary = (sint16)plane;
    uint32 numerator_word = 0 - ((uint32)(first - boundary) << 12);
    sint32 numerator = (sint32)numerator_word;
    uint32 fraction = (uint32)(numerator / delta);
    uint16 point[3];
    if (fraction >= 0x1001)
        return;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 difference = differences[axis];
        uint32 product = difference * fraction;
        uint32 coordinate = ReadLe16(start + (axis << 1));
        sint32 displacement = (sint32)product >> 12;
        point[axis] = (uint16)(coordinate + (uint32)displacement);
    }
    uint32 difference = differences[2];
    uint32 product = difference * fraction;
    uint32 coordinate = ReadLe16(start + 4);
    sint32 displacement = (sint32)product >> 12;
    point[2] = (uint16)(coordinate + (uint32)displacement);
    if ((this->*callback)(point, box) == 0)
        return;
    uint8 *first_normal = results->first_normal;
    uint8 *second_point = results->second_point;
    uint8 *second_normal = results->second_normal;
    uint8 *first_point = results->first_point;
    this->RecordBoxHit(point, normal, fraction, first_point, first_normal, &results->first_time, second_point, second_normal, &results->second_time);
}


uint32 CollisionState::RecordBoxHit(const uint16 *point, const uint16 *normal, uint32 time, uint8 *first_point, uint8 *first_normal, uint32 *first_time, uint8 *second_point, uint8 *second_normal, uint32 *second_time)
{
    FUNCTION_MARKER(0x8005f694, "SLUS_008.06");
    sint32 candidate = (sint32)time;
    sint32 earliest = (sint32)*first_time;
    if (candidate < earliest)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(second_point + (axis << 1), ReadLe16(first_point + (axis << 1)));
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(second_normal + (axis << 1), ReadLe16(first_normal + (axis << 1)));
        *second_time = *first_time;
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(first_point + (axis << 1), point[axis]);
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(first_normal + (axis << 1), normal[axis]);
        uint32 result = time;
        *first_time = result;
        return result;
    }
    sint32 next = (sint32)*second_time;
    if (candidate < next)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(second_point + (axis << 1), point[axis]);
        for (uint32 axis = 0; axis < 3; ++axis)
            WriteLe16(second_normal + (axis << 1), normal[axis]);
        uint32 result = time;
        *second_time = result;
        return result;
    }
    return 0;
}


uint32 CollisionState::BoxContainsYZ(const uint16 *point, const uint8 *box)
{
    FUNCTION_MARKER(0x8005f7d4, "SLUS_008.06");
    sint32 first = (sint16)point[1];
    sint32 low = (sint16)ReadLe16(box + 6);
    if (first < low)
        return 0;
    sint32 high = (sint16)ReadLe16(box + 12);
    if (high < first)
        return 0;
    sint32 second = (sint16)point[2];
    low = (sint16)ReadLe16(box + 8);
    if (second < low)
        return 0;
    high = (sint16)ReadLe16(box + 14);
    return second <= high;
}


uint32 CollisionState::BoxContainsXZ(const uint16 *point, const uint8 *box)
{
    FUNCTION_MARKER(0x8005f830, "SLUS_008.06");
    sint32 first = (sint16)point[0];
    sint32 low = (sint16)ReadLe16(box + 4);
    if (first < low)
        return 0;
    sint32 high = (sint16)ReadLe16(box + 10);
    if (high < first)
        return 0;
    sint32 second = (sint16)point[2];
    low = (sint16)ReadLe16(box + 8);
    if (second < low)
        return 0;
    high = (sint16)ReadLe16(box + 14);
    return second <= high;
}


uint32 CollisionState::BoxContainsXY(const uint16 *point, const uint8 *box)
{
    FUNCTION_MARKER(0x8005f88c, "SLUS_008.06");
    sint32 first = (sint16)point[0];
    sint32 low = (sint16)ReadLe16(box + 4);
    if (first < low)
        return 0;
    sint32 high = (sint16)ReadLe16(box + 10);
    if (high < first)
        return 0;
    sint32 second = (sint16)point[1];
    low = (sint16)ReadLe16(box + 6);
    if (second < low)
        return 0;
    high = (sint16)ReadLe16(box + 12);
    return second <= high;
}


uint32 CollisionState::TraceBoxArray(uint8 *end, const uint8 *start, const uint8 *box_header, uint8 *normal)
{
    FUNCTION_MARKER(0x8006218c, "SLUS_008.06");
    uint32 count = ReadLe32(box_header);
    uint32 box = ReadLe32(box_header + 4);
    uint32 limit = box + count * 28;
    uint32 hit = 0;
    uint16 point[3] = {0, 0, 0};
    uint16 hit_normal[3] = {0, 0, 0};
    uint16 alternate_point[3] = {0, 0, 0};
    uint16 alternate_normal[3] = {0, 0, 0};
    while (box < limit)
    {
        if ((r_u16(box) & 0x2000) != 0)
        {
            uint32 type = r_u8(box + 3);
            if (type == 9 || type - 3 < 3 || type < 3)
            {
                if (this->TraceBox((uint8 *)point, (uint8 *)hit_normal, (uint8 *)alternate_point, (uint8 *)alternate_normal, end, start, (const uint8 *)psx_addr(box, 16)) != 0)
                {
                    WriteLe16(end, point[0]);
                    WriteLe16(end + 2, point[1]);
                    WriteLe16(end + 4, point[2]);
                    uint16 *normal_words = (uint16 *)normal;
                    normal_words[0] = (uint16)hit_normal[0];
                    normal_words[1] = (uint16)hit_normal[1];
                    uint32 last_normal = hit_normal[2];
                    hit = box;
                    normal_words[2] = (uint16)last_normal;
                }
            }
        }
        box += 0x1c;
    }
    return hit;
}


uint32 CollisionState::TraceFaceArray(uint8 *end, const uint8 *start, const uint8 *face_header, uint32 model, uint8 *normal, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061ee0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    
    uint32 hit = 0;
    uint32 count = ReadLe32(face_header);
    uint32 face = ReadLe32(face_header + 4);
    uint32 limit = face + count * 12;
    
    if (face >= limit)
        return hit;
    do
    {
        
        sint32 normal_index = r_s16(face + 8);
        uint32 normals = r_u32(model + 0x10);
        this->DecodeNormal(normal_index, normals, (uint8 *)psx_addr(0x1f800060, 6));
        
        sint32 first_index = r_s16(face);
        uint32 vertices = r_u32(model + 8);
        uint32 first = vertices + ((uint32)first_index << 3);
        uint32 endpoint_x = ReadLe16(end);
        uint32 vertex_x = r_u16(first);
        sint32 second_index = r_s16(face + 2);
        w_u16(0x1f800040, endpoint_x - vertex_x);
        for (uint32 axis = 1; axis < 3; ++axis)
        {
            uint32 offset = axis << 1;
            uint32 endpoint = ReadLe16(end + offset);
            uint32 vertex = r_u16(first + offset);
            w_u16(0x1f800040 + offset, endpoint - vertex);
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 offset = axis << 1;
            uint32 endpoint = ReadLe16(start + offset);
            uint32 vertex = r_u16(first + offset);
            w_u16(0x1f800046 + offset, endpoint - vertex);
        }
        w_u16(0x1f80004c, r_u16(first));
        w_u16(0x1f80004e, r_u16(first + 2));
        uint32 last_vertex = r_u16(first + 4);
        uint32 second = vertices + ((uint32)second_index << 3);
        w_u16(0x1f800050, last_vertex);
        SetRotMatrix((MATRIX *)psx_addr(0x1f800040, 20));
        xport_gte_write_data(0, r_u32(0x1f800060));
        xport_gte_write_data(1, r_u32(0x1f800064));
        xport_gte_execute(0x486012);
        w_u32(0x1f800068, xport_gte_read_data(25));
        w_u32(0x1f80006c, xport_gte_read_data(26));
        w_u32(0x1f800070, xport_gte_read_data(27));
        sint32 end_distance = r_s32(0x1f800068);
        if (end_distance < 0)
        {
            sint32 start_distance = r_s32(0x1f80006c);
            if (end_distance < start_distance && start_distance >= 0)
            {
                uint32 game = game_progress.game_root_address;
                uint32 plane = r_u32(0x1f800070);
                w_u32(frame + 0x10, plane);
                game_progress.IntersectLinePlane((uint8 *)psx_addr(0x1f800074, 6), start, (const uint8 *)end, (const uint8 *)psx_addr(0x1f800060, 8), plane, frame);
                
                sint32 third_index = r_s16(face + 4);
                vertices = r_u32(model + 8);
                w_u32(frame + 0x10, 0x1f800060);
                uint32 third = vertices + ((uint32)third_index << 3);
                if (this->PointInsideTriangle((const uint8 *)psx_addr(first, 6),(const uint8 *)psx_addr(second, 6),(const uint8 *)psx_addr(third, 6), (const uint8 *)psx_addr(0x1f800074, 6), (const uint8 *)psx_addr(0x1f800060, 6), frame) != 0)
                {
                    uint32 material = r_u16(face + 6);
                    if ((material & 0xf) != 8)
                    {
                        WriteLe32(end, r_u32(0x1f800074));
                        WriteLe32(end + 4, r_u32(0x1f800078));
                        uint32 x = r_u16(0x1f800060);
                        uint16 *output = (uint16 *)normal;
                        output[0] = (uint16)x;
                        output[1] = (uint16)r_u16(0x1f800062);
                        uint32 z = r_u16(0x1f800064);
                        hit = face;
                        output[2] = (uint16)z;
                    }
                }
            }
        }
        
        face += 12;
    } while (face < limit);
    return hit;
}


uint32 CollisionState::QueryLevel(uint8 *context, uint8 *current, const uint8 *previous, uint32 level, uint32 flags, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80063664, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    const uint32 original_level = level;
    const uint32 original_flags = flags;
    const uint32 original_options = argument3;
    uint32 callback = ((uint32)context[8] | ((uint32)context[9] << 8) | ((uint32)context[10] << 16) | ((uint32)context[11] << 24));
    const uint32 original_callback = callback;
    uint32 object = ((uint32)context[20] | ((uint32)context[21] << 8) | ((uint32)context[22] << 16) | ((uint32)context[23] << 24));
    uint32 primitive = ((uint32)context[24] | ((uint32)context[25] << 8) | ((uint32)context[26] << 16) | ((uint32)context[27] << 24));
    const uint32 original_primitive_value = primitive;
    uint32 seen_sequences[2] = {0, 0};
    uint16 original_position[3];
    uint16 search_center[3];
    uint16 displacement[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 first = (sint16)((uint32)current[axis * 2] | ((uint32)current[axis * 2 + 1] << 8));
        sint32 second = (sint16)((uint32)previous[axis * 2] | ((uint32)previous[axis * 2 + 1] << 8));
        search_center[axis] = (uint16)((first + second) >> 1);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 first = ((uint32)current[axis * 2] | ((uint32)current[axis * 2 + 1] << 8));
        uint32 second = ((uint32)previous[axis * 2] | ((uint32)previous[axis * 2 + 1] << 8));
        displacement[axis] = (uint16)(first - second);
    }
    uint32 distance = VectorLengthApprox((uint32)(sint32)(sint16)displacement[0], (uint32)(sint32)(sint16)displacement[1], (uint32)(sint32)(sint16)displacement[2]);
    level = original_level;
    uint32 radius = ((uint32)current[6] | ((uint32)current[6 + 1] << 8));
    uint32 value = r_u32(level + 0x40);
    w_u32(0x1f800144, value);
    value = r_u32(level + 0x30);
    uint32 contact_found = 0;
    w_u32(0x1f800148, value);
    value = ((uint32)current[0] | ((uint32)current[0 + 1] << 8));
    uint32 event_count = 0;
    uint32 face_detail;
    original_position[0] = (uint16)value;
    uint32 expanded = (uint32)((sint32)((distance << 3) + distance) >> 3);
    value = ((uint32)current[2] | ((uint32)current[2 + 1] << 8));
    original_position[1] = (uint16)value;
    value = ((uint32)current[4] | ((uint32)current[4 + 1] << 8));
    expanded += radius;
    original_position[2] = (uint16)value;
    w_u32(0x1f8002d0, 0x1f8002d0);
    uint32 root = r_u32(level);
    uint32 pending = 0x1f8002d4;
    w_u32(pending, root);
    if (root == pending)
        return contact_found;
    const uint32 original_search_radius = (uint32)((sint32)(expanded << 16) >> 16);
    do
    {
        uint32 node = r_u32(pending);
        uint32 node_flags = r_u8(node + 0xc);
        pending -= 4;
        if ((node_flags & 2) != 0)
        {
            uint32 index = 0;
            primitive = r_u32(node + 0x10);
            uint32 count = r_u8(node + 0xd);
            w_u8(node + 0xc, node_flags | 0x40);
            if (count != 0)
            {
                uint32 metadata = primitive + 6;
                do
                {
                    uint32 type = r_u16(metadata);
                    flags = original_flags;
                    if (((1u << (type & 31)) & flags) == 0)
                    {
                        w_u32(0x1f800140, primitive);
                        argument3 = original_options;
                        uint32 result = collision_state.QueryPlaneIntersection(current, previous, 0x1f800138, 0x1f800128, (uint8 *)&face_detail, argument3, frame);
                        if ((sint32)result > 0)
                        {
                            type = r_u16(metadata);
                            uint32 category = type & 0xe;
                            bool contact_event = true;
                            if ((type & 1) != 0 && (category == 4 || category == 10))
                            {
                                uint32 player = player_lifecycle.object_address;
                                bool allow_sequence = true;
                                if (object == player)
                                {
                                    allow_sequence = ((uint32)context[12] | ((uint32)context[13] << 8) | ((uint32)context[14] << 16) | ((uint32)context[15] << 24)) == 0;
                                }
                                if (allow_sequence && ((category == 4 && result == 2) || category == 10))
                                {
                                    sint32 sequence_index = r_s16(metadata + 4);
                                    if (sequence_index >= 0)
                                    {
                                        level = original_level;
                                        uint32 sequences = r_u32(level + 0x3c);
                                        uint32 first_seen = seen_sequences[0];
                                        uint32 sequence = r_u32(sequences + ((uint32)sequence_index << 2));
                                        if (first_seen != sequence)
                                        {
                                            uint32 second_seen = seen_sequences[1];
                                            sint32 slot = (sint32)(event_count << 16) >> 16;
                                            if (second_seen != sequence && slot < 2 && object != 0)
                                            {
                                                ++event_count;
                                                seen_sequences[(uint32)slot] = sequence;
                                                sequence_index = r_s16(metadata + 4);
                                                sequences = r_u32(level + 0x3c);
                                                sequence = r_u32(sequences + ((uint32)sequence_index << 2));
                                                script_suspension.RunObjectScript(object, sequence + 4, frame);
                                            }
                                        }
                                    }
                                }
                                for (uint32 axis = 0; axis < 3; ++axis)
                                {
                                    value = original_position[axis];
                                    current[axis * 2] = (uint8)value;
                                    current[axis * 2 + 1] = (uint8)(value >> 8);
                                }
                                contact_event = false;
                            }
                            else if ((type & 1) != 0 && category == 12)
                            {
                                level = original_level;
                                uint32 sequence_index = (uint32)r_s16(metadata + 4);
                                uint32 sequences = r_u32(level + 0x3c);
                                uint32 sequence = r_u32(sequences + (sequence_index << 2));
                                w_u32(object + 0xf4, sequence + 4);
                                contact_event = false;
                            }
                            if (contact_event)
                            {
                                w_u32(0x1f800108, 0);
                                uint32 kind = result == 2 ? 0x10 : (result == 3 ? 0x20 : 8);
                                w_u32(0x1f800108, kind);
                                w_u16(0x1f80010c, 1);
                                w_u16(0x1f80010e, 3);
                                uint32 original_primitive = original_primitive_value;
                                uint32 original_x = original_position[0];
                                w_u32(0x1f800114, primitive);
                                w_u32(0x1f800118, object);
                                w_u32(0x1f80011c, 0);
                                w_u32(0x1f800110, original_primitive);
                                uint32 coordinate = ((uint32)current[0] | ((uint32)current[0 + 1] << 8));
                                w_u16(0x1f800130, coordinate - original_x);
                                coordinate = ((uint32)current[2] | ((uint32)current[2 + 1] << 8));
                                uint32 original_coordinate = original_position[1];
                                w_u16(0x1f800132, coordinate - original_coordinate);
                                coordinate = ((uint32)current[4] | ((uint32)current[4 + 1] << 8));
                                original_coordinate = original_position[2];
                                uint32 detail = face_detail & 0xffff;
                                w_u16(0x1f800120, detail);
                                w_u16(0x1f800134, coordinate - original_coordinate);
                                callback = original_callback;
                                if (callback != 0)
                                {
                                    if (object != 0)
                                        w_u32(object + 0xb0, 0x1f800108);
                                    uint32 game = game_progress.game_root_address;
                                    callback = original_callback;
                                    G3DispatchStateEvent(callback, object, game, 3, 0x1f800108, frame);
                                }
                                contact_found = 1;
                            }
                        }
                        else if (result == 0xffffffff)
                        {
                            metadata += 0xc;
                            for (;;)
                            {
                                bool more = (sint32)index < (sint32)count;
                                primitive += 0xc;
                                if (!more || (r_s16(metadata) & 0x8000) == 0)
                                    break;
                                ++index;
                                metadata += 0xc;
                            }
                            metadata -= 0xc;
                            primitive -= 0xc;
                        }
                        argument3 = original_options;
                        if ((argument3 & 8) != 0)
                        {
                            for (uint32 axis = 0; axis < 3; ++axis)
                            {
                                value = original_position[axis];
                                current[axis * 2] = (uint8)value;
                                current[axis * 2 + 1] = (uint8)(value >> 8);
                            }
                        }
                    }
                    ++index;
                    metadata += 0xc;
                    primitive += 0xc;
                } while ((sint32)index < (sint32)count);
            }
        }
        else
        {
            uint32 first = r_u32(node + 0x10);
            uint32 search_radius = original_search_radius;
            uint32 second = r_u32(node + 0x14);
            if (G3Function800634FC(search_center, search_radius, first) != 0)
            {
                pending += 4;
                w_u32(pending, first);
            }
            search_radius = original_search_radius;
            if (G3Function800634FC(search_center, search_radius, second) != 0)
            {
                pending += 4;
                w_u32(pending, second);
            }
        }
        value = r_u32(pending);
    } while (value != pending);
    return contact_found;
}


uint32 CollisionState::VectorLength(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80062bec, "SLUS_008.06");
    uint32 xx = x * x;
    uint32 yy = y * y;
    uint32 zz = z * z;
    uint32 root = G3FixedSquareRoot((xx + yy + zz) << 4, 4);
    return (uint32)((sint32)(root + 8) >> 4);
}

void CollisionState::CheckObjectTerrain(uint32 object, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005eb00, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    w_u32(frame + 0x6c, level);
    w_u32(frame + 0x24, 0x1f800148);
    if (r_u32(object + 0x30) == 0)
        return;
    if (r_u32(object + 0x34) == 0)
        return;
    uint32 callback = r_u32(object + 0xec);
    w_u32(frame + 0x38, callback);
    if (callback == 0)
        return;
    uint32 flags = G3Function80063594(object);
    uint32 matrix = r_u32(object + 0x30);
    w_u32(frame + 0x28, matrix);
    uint32 resource = r_u32(object + 0x1c);
    uint32 selector = (uint32)r_s16(object + 0xa2);
    uint32 models = level_resources.Resource(resource)->models;
    uint32 model = r_u32(models + (selector << 2));
    w_u32(frame + 0x34, model);
    uint32 previous_matrix = r_u32(object + 0x34);
    uint32 segment = level_resources.Model(model).segments;
    uint32 count = (uint32)level_resources.Model(model).segment_count;
    w_u32(frame + 0x3c, flags);
    uint32 end = segment + count * 24;
    w_u32(frame + 0x2c, end);
    if (segment >= end)
        return;
    do
    {
        uint32 collision = r_u32(segment + 0x14);
        if (collision != 0)
        {
            count = r_u32(collision + 8);
            if (count != 0)
            {
                uint32 primitive = r_u32(collision + 0xc);
                uint32 primitive_end = primitive + (count << 4);
                w_u32(frame + 0x30, primitive_end);
                if (primitive < primitive_end)
                {
                    uint32 metadata = primitive + 4;
                    do
                    {
                        uint32 type = r_u8(metadata + 1);
                        if (type == 9 || type - 3 < 3)
                        {
                            uint32 output = 0;
                            for (uint32 phase = 0; phase < 2; ++phase)
                            {
                                matrix = phase == 0 ? r_u32(frame + 0x28) : previous_matrix;
                                uint32 first = r_u32(matrix);
                                uint32 second = r_u32(matrix + 4);
                                xport_gte_write_control(0, first);
                                xport_gte_write_control(1, second);
                                uint32 third = r_u32(matrix + 8);
                                uint32 fourth = r_u32(matrix + 0xc);
                                uint32 fifth = r_u32(matrix + 0x10);
                                xport_gte_write_control(2, third);
                                xport_gte_write_control(3, fourth);
                                xport_gte_write_control(4, fifth);
                                first = r_u32(matrix + 0x14);
                                second = r_u32(matrix + 0x18);
                                xport_gte_write_control(5, first);
                                third = r_u32(matrix + 0x1c);
                                xport_gte_write_control(6, second);
                                xport_gte_write_control(7, third);
                                uint32 vector = r_u32(primitive + 8);
                                xport_gte_write_data(0, vector);
                                vector = r_u32(primitive + 0xc);
                                xport_gte_write_data(1, vector);
                                xport_gte_execute(0x480012);
                                uint32 destination = 0x1f800158;
                                if (phase == 0)
                                {
                                    output = r_u32(frame + 0x24);
                                    destination = output;
                                }
                                vector = xport_gte_read_data(25);
                                w_u32(destination, vector);
                                vector = xport_gte_read_data(26);
                                w_u32(destination + 4, vector);
                                vector = xport_gte_read_data(27);
                                w_u32(destination + 8, vector);
                                uint32 gte_flags = xport_gte_read_control(31);
                                w_u32(frame + 0x20, gte_flags);
                            }
                            uint32 x = r_u16(output);
                            uint32 y = r_u16(output + 4);
                            uint32 z = r_u16(output + 8);
                            w_u16(0x1f8001b8, x);
                            w_u16(0x1f8001ba, y);
                            w_u16(0x1f8001bc, z);
                            x = r_u16(0x1f800158);
                            uint32 radius = r_u16(metadata + 0xa);
                            y = r_u16(0x1f80015c);
                            z = r_u16(0x1f800160);
                            w_u16(0x1f800168, x);
                            w_u16(0x1f80016a, y);
                            w_u16(0x1f80016c, z);
                            w_u32(0x1f800170, 0x1f8001b8);
                            w_u32(0x1f800174, 0x1f800168);
                            w_u32(0x1f800184, object);
                            w_u16(0x1f8001be, radius);
                            model = r_u32(frame + 0x34);
                            uint32 base = level_resources.Model(model).segments;
                            uint32 index = segment - base;
                            index = (index << 2) + index;
                            index += index << 4;
                            index += index << 8;
                            index += index << 16;
                            index = (uint32)((sint32)(0u - index) >> 3);
                            w_u32(0x1f800180, index);
                            uint32 id = r_u8(metadata);
                            w_u32(0x1f800188, primitive);
                            w_u32(0x1f80017c, id);
                            uint32 object_flags = r_u32(object + 0x10);
                            bool correct_position = false;
                            if ((object_flags & 0x20000) != 0)
                            {
                                uint32 game = game_progress.game_root_address;
                                uint32 mode = game_progress.system_flags;
                                correct_position = (mode & 0x10) == 0;
                            }
                            if (!correct_position)
                            {
                                callback = r_u32(frame + 0x38);
                                w_u32(0x1f800178, callback);
                                level = r_u32(frame + 0x6c);
                                G3Function800635FC(0x1f800170, level, frame);
                            }
                            else
                            {
                                level = r_u32(frame + 0x6c);
                                flags = r_u32(frame + 0x3c);
                                w_u32(frame + 0x14, 0);
                                w_u32(frame + 0x10, flags);
                                this->Query((uint8 *)psx_addr(frame + 0x18, 6), (uint8 *)psx_addr(0x1f800170, 28), (uint8 *)psx_addr(r_u32(0x1f800170), 20), (const uint8 *)psx_addr(r_u32(0x1f800174), 6), object, level, flags, 0, frame);
                                if (r_s16(frame + 0x18) != 0 || r_s16(frame + 0x1a) != 0 || r_s16(frame + 0x1c) != 0)
                                {
                                    x = r_u16(object + 0x58);
                                    uint32 delta = r_u16(frame + 0x18);
                                    w_u16(object + 0x58, x + delta);
                                    y = r_u16(object + 0x5a);
                                    delta = r_u16(frame + 0x1a);
                                    w_u16(object + 0x5a, y + delta);
                                    z = r_u16(object + 0x5c);
                                    delta = r_u16(frame + 0x1c);
                                    uint32 game = game_progress.game_root_address;
                                    (void)game;
                                    w_u16(object + 0x5c, z + delta);
                                    G3Function8005F3A8(object, (const uint8 *)psx_addr(frame + 0x18, 6));
                                    callback = r_u32(object + 0xec);
                                    if (callback != 0)
                                    {
                                        game = game_progress.game_root_address;
                                        G3DispatchStateEvent(callback, object, game, 17, frame + 0x18, frame);
                                    }
                                }
                            }
                        }
                        metadata += 0x10;
                        primitive_end = r_u32(frame + 0x30);
                        primitive += 0x10;
                    } while (primitive < primitive_end);
                }
            }
        }
        matrix = r_u32(frame + 0x28);
        segment += 0x18;
        w_u32(frame + 0x28, matrix + 0x20);
        end = r_u32(frame + 0x2c);
        previous_matrix += 0x20;
    } while (segment < end);
}

void CollisionState::ProcessTerrainObjects(uint32 pool, uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005ef40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 player = player_lifecycle.object_address;
    uint32 state = r_u32(player + 0x150);
    if (state != 7)
    {
        sint32 mode = (sint32)(sint16)game_progress.game_mode;
        if (mode != 1)
            this->CheckObjectTerrain(player, level, frame);
    }
    uint32 index = 1;
    do
    {
        G3CategoryObjects objects(pool, index);
        while (objects.current != 0)
        {
            uint32 node = objects.current;
            uint32 flags = r_u32(node + 0x18);
            if ((flags & 0x40) != 0)
                this->CheckObjectTerrain(node, level, frame);
            objects.Advance();
        }
        index += 2;
    }
    while (index < 128);
}

uint32 CollisionState::QueryObjectsAndLevel(uint32 context, uint32 game, uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005fe88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 result = 0;
    uint32 lists = game == G3LevelBindings::root ? game_progress.level_bindings.object_pool_state : r_u32(game + 0x5c);
    for (uint32 bucket = 64; bucket < 128; ++bucket)
    {
        G3CategoryObjects objects(lists, bucket);
        while (objects.current != 0)
        {
            uint32 object = objects.current;
            uint32 vector = r_u32(context);
            sint32 object_x = r_s16(object + 0x58);
            sint32 query_x = r_s16(vector);
            w_u32(0x1f800000, (uint32)(object_x - query_x));
            vector = r_u32(context);
            sint32 object_y = r_s16(object + 0x5a);
            sint32 query_y = r_s16(vector + 2);
            w_u32(0x1f800004, (uint32)(object_y - query_y));
            uint32 x = r_u32(0x1f800000);
            x = (uint32)((sint32)x >> 1);
            uint32 xx = x * x;
            vector = r_u32(context);
            sint32 object_z = r_s16(object + 0x5c);
            sint32 query_z = r_s16(vector + 4);
            w_u32(0x1f800000, x);
            uint32 y = r_u32(0x1f800004);
            y = (uint32)((sint32)y >> 1);
            uint32 yy = y * y;
            uint32 z = (uint32)(object_z - query_z);
            w_u32(0x1f800004, y);
            w_u32(0x1f800008, z);
            z = (uint32)((sint32)z >> 1);
            w_u32(0x1f800008, z);
            uint32 zz = z * z;
            uint32 model = r_u32(object + 0x1c);
            sint32 index = r_s16(object + 0xa2);
            uint32 table = level_resources.Resource(model)->models;
            uint32 geometry = r_u32(table + ((uint32)index << 2));
            vector = r_u32(context);
            uint32 object_radius = (uint16)level_resources.Model(geometry).radius;
            uint32 query_radius = r_u16(vector + 6);
            uint32 radius = (uint32)((sint32)(object_radius << 16) >> 17) + (query_radius >> 1);
            uint32 radius_squared = radius * radius;
            uint32 distance_squared = xx + yy + zz;
            if ((sint32)distance_squared < (sint32)radius_squared)
            {
                if (this->QueryObjectPrimitives(context, object, frame) != 0)
                    result = 1;
            }
            objects.Advance();
        }
    }
    uint32 owner = r_u32(game + 0x48);
    uint32 world = level_resources.Header(owner).root;
    if (this->QueryLevel((uint8 *)psx_addr(context, 28), (uint8 *)psx_addr(r_u32(context), 20), (const uint8 *)psx_addr(r_u32(context + 4), 6), world, mask, 0, frame) != 0)
        result = 1;
    return result;
}
