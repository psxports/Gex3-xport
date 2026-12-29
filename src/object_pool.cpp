#include <string.h>

#include "object_pool.h"
#include "game_functions.h"
#include "psx.h"

ObjectPool object_pool;

void MonsterState::ApplyPoseAnimation(ObjectPose &pose) const
{
    // the initial search can exhaust its retries without selecting a clip
    if (animation)
        pose.animation = (uint8)animation->sequence;
}

void ObjectPose::FaceShooterAim(ObjectSlot &shooter, GameProgress *game, uint32 guest_stack)
{
    ObjectEventHandler target = shooter.state.render.event_handler;
    if (target.Empty())
        return;
    ShooterAimQuery aim;
    target.Invoke(&shooter, game, 1000, aim, guest_stack);
    if (!aim.received)
        return;
    sint16 dx = (sint16)(aim.position.xyz.x - pos.xyz.x);
    sint16 dy = (sint16)(aim.position.xyz.y - pos.xyz.y);
    uint32 heading = AngleFromXY((uint32)dy, (uint32)dx);
    angles.euler.z = (sint16)(heading + 0x400);
}

uint32 ObjectPose::MoveForward(uint32 distance)
{
    FUNCTION_MARKER(0x800361fc, "SLUS_008.06");
    uint32 angle = (uint32)angles.euler.z + 0xc00;
    uint32 cosine = FixedCosine(angle);
    uint32 product = cosine * distance;
    uint32 x = (uint16)pos.xyz.x;
    uint32 delta = (uint32)((sint32)product >> 12);
    pos.xyz.x = (sint16)(x + delta);
    uint32 sine = FixedSine(angle);
    product = sine * distance;
    uint32 y = (uint16)pos.xyz.y;
    delta = (uint32)((sint32)product >> 12);
    uint32 result = y + delta;
    pos.xyz.y = (sint16)(result);
    return result;
}

uint32 TurningDistanceSquared(uint32 value, uint32 angle)
{
    FUNCTION_MARKER(0x80036908, "SLUS_008.06");
    sint32 signed_angle = (sint16)angle;
    if (signed_angle == 0)
        return ((sint16)value);
    if (signed_angle < 0)
        signed_angle = -signed_angle;
    signed_angle = (sint16)signed_angle;
    if (signed_angle >= 0x401)
        return 0;
    sint32 divisor = FixedSine((uint32)signed_angle);
    sint32 numerator = (sint32)(value << 16) >> 4;
    sint32 quotient = divisor == 0 ? (numerator < 0 ? 1 : -1) : numerator / divisor;
    return quotient * (uint32)quotient;
}

uint32 ObjectPose::SteerToward(uint32 turn, uint32 speed, const sint16 *target, uint32 flags)
{
    FUNCTION_MARKER(0x8003639c, "SLUS_008.06");
    uint32 result = 2;
    // every caller supplies the same initial speed and limits
    sint16 cur_speed_val = (sint16)speed;
    const sint16 minimum_speed = cur_speed_val;
    const sint16 maximum_speed = cur_speed_val;
    uint32 instance_x = (uint32)this->pos.xyz.x;
    uint32 target_x = (uint32)target[0];
    uint32 instance_y = (uint32)this->pos.xyz.y;
    uint32 target_y = (uint32)target[1];
    uint32 original_speed = (uint16)cur_speed_val;
    uint32 dx = instance_x - target_x;
    uint32 dy = instance_y - target_y;
    uint32 instance_z = (uint32)this->pos.xyz.z;
    uint32 target_z = (uint32)target[2];
    uint32 dz = instance_z - target_z;
    uint32 angle = AngleFromXY(dy, dx);
    uint32 desired = angle + 0xc00;
    uint32 signed_turn = (uint32)((sint32)(turn << 16) >> 16);
    StepTowardAngle(this->angles.euler.z, (angle + 0x2c00) & 0xfff, signed_turn);
    uint32 desired_low = desired & 0xffff;
    uint32 normalized = ((uint32)((sint32)(desired << 16) >> 16) + 0x2000) & 0xfff;
    uint32 current = (uint32)this->angles.euler.z;
    sint32 difference = (sint32)(normalized - ((current + 0x2000) & 0xfff));
    if (difference < 0)
        difference = -difference;
    sint32 half_turn = (sint32)(turn + (turn >> 31)) >> 1;
    if (half_turn >= difference)
        result = 0x42;
    bool reached = false;
    bool check_progress = false;
    uint32 prev_distance = 0;
    if ((flags & 0x40) != 0)
    {
        if ((result & 0x40) != 0)
        {
            uint32 radius;
            if ((flags & 0x80) != 0)
            {
                sint32 cur_speed = cur_speed_val;
                sint32 maximum = maximum_speed;
                uint32 unsigned_speed = (uint16)cur_speed_val;
                if (cur_speed < maximum)
                {
                    cur_speed_val = (sint16)(unsigned_speed << 1);
                    maximum = maximum_speed;
                    sint32 doubled = (sint32)(unsigned_speed << 17) >> 16;
                    uint32 unsigned_maximum = (uint16)maximum_speed;
                    if (maximum < doubled)
                        cur_speed_val = (sint16)(unsigned_maximum);
                }
                radius = (uint32)cur_speed_val;
            }
            else
                radius = (uint32)((sint32)(original_speed << 16) >> 16);
            uint32 sqs = dx * dx + dy * dy + dz * dz;
            reached = (sint32)(radius * radius) >= (sint32)sqs;
        }
        else
        {
            check_progress = true;
            prev_distance = dx * dx + dy * dy + dz * dz;
        }
    }
    if (reached)
    {
        this->angles.euler.z = (sint16)(desired_low);
        uint32 x = (uint16)target[0];
        this->pos.xyz.x = (sint16)(x);
        uint32 y = (uint16)target[1];
        result |= 8;
        this->pos.xyz.y = (sint16)(y);
    }
    else
        this->MoveForward((uint32)((sint32)(original_speed << 16) >> 16));
    if (check_progress)
    {
        instance_x = (uint32)this->pos.xyz.x;
        target_x = (uint32)target[0];
        dx = instance_x - target_x;
        instance_y = (uint32)this->pos.xyz.y;
        target_y = (uint32)target[1];
        dy = instance_y - target_y;
        uint32 next_distance = dx * dx + dy * dy + dz * dz;
        if (next_distance >= prev_distance)
        {
            uint32 backwards = 0 - (uint32)((sint32)(original_speed << 16) >> 16);
            backwards = (uint32)((sint32)(backwards + (backwards >> 31)) >> 1);
            this->MoveForward(backwards);
            StepTowardAngle(this->angles.euler.z, (desired_low + 0x2000) & 0xfff, signed_turn);
            result |= 0x10;
            if ((flags & 0x80) != 0)
            {
                uint32 value = (uint16)cur_speed_val;
                sint32 signed_val = (sint32)(value << 16) >> 16;
                sint32 half = (signed_val + (sint32)(value >> 15)) >> 1;
                sint32 minimum = minimum_speed;
                cur_speed_val = (sint16)((uint32)half);
                uint32 unsigned_minimum = (uint16)minimum_speed;
                if (half < minimum)
                    cur_speed_val = (sint16)(unsigned_minimum);
            }
        }
    }
    return result;
}

uint32 ObjectPose::MoveTowardXY(const sint16 *target, uint32 distance, uint32 turn, bool *aligned)
{
    FUNCTION_MARKER(0x80036738, "SLUS_008.06");
    uint32 target_x = (uint32)target[0];
    uint32 instance_x = (uint32)pos.xyz.x;
    uint32 target_y = (uint32)target[1];
    uint32 instance_y = (uint32)pos.xyz.y;
    uint32 dx = target_x - instance_x;
    uint32 dy = target_y - instance_y;
    if ((dx | dy) == 0)
    {
        if (aligned)
            *aligned = true;
        return 1;
    }
    uint32 previous = (uint16)angles.euler.z - 0x400;
    uint32 angle = AngleFromXY(dy, dx);
    previous = (uint32)((sint32)(previous << 16) >> 16);
    uint32 signed_angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 difference = AngleDifference(previous, signed_angle);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_turn = (sint32)(turn << 16) >> 16;
    if (signed_difference < -signed_turn)
    {
        uint32 current = (uint16)angles.euler.z;
        angles.euler.z = (sint16)(current - turn);
    }
    else if (signed_turn < signed_difference)
    {
        uint32 current = (uint16)angles.euler.z;
        angles.euler.z = (sint16)(current + turn);
    }
    else
    {
        angles.euler.z = (sint16)(angle + 0x400);
        if (aligned)
            *aligned = true;
        uint32 sqs = dx * dx + dy * dy;
        distance = (uint32)((sint32)(distance << 16) >> 16);
        uint32 radius_square = distance * distance;
        if ((sint32)radius_square >= (sint32)sqs)
        {
            uint32 x = (uint16)target[0];
            pos.xyz.x = (sint16)(x);
            uint32 y = (uint16)target[1];
            pos.xyz.y = (sint16)(y);
            return 1;
        }
        uint32 cosine = FixedCosine(signed_angle);
        uint32 product = distance * cosine;
        uint32 x = (uint16)pos.xyz.x;
        uint32 delta = (uint32)((sint32)product >> 12);
        pos.xyz.x = (sint16)(x + delta);
        uint32 sine = FixedSine(signed_angle);
        product = distance * sine;
        uint32 y = (uint16)pos.xyz.y;
        delta = (uint32)((sint32)product >> 12);
        pos.xyz.y = (sint16)(y + delta);
        return 0;
    }
    if (aligned)
        *aligned = false;
    return 0;
}

uint32 ObjectPose::MoveTowardPoint(const sint16 (&target)[3], uint32 distance, uint32 turn, uint32 threshold)
{
    FUNCTION_MARKER(0x80036988, "SLUS_008.06");
    uint32 target_x = (uint16)target[0];
    uint32 instance_x = (uint16)pos.xyz.x;
    uint32 dx = target_x - instance_x;
    uint32 target_y = (uint16)target[1];
    uint32 instance_y = (uint16)pos.xyz.y;
    uint32 dy = target_y - instance_y;
    uint32 target_z = (uint16)target[2];
    uint32 instance_z = (uint16)pos.xyz.z;
    uint32 dz = target_z - instance_z;
    if (((dx | dy) << 16) == 0)
        return 1;
    dx = (uint32)((sint32)(dx << 16) >> 16);
    dy = (uint32)((sint32)(dy << 16) >> 16);
    dz = (uint32)((sint32)(dz << 16) >> 16);
    uint32 sqs = dx * dx + dy * dy + dz * dz;
    uint32 previous = (uint16)angles.euler.z - 0x400;
    uint32 angle = AngleFromXY(dy, dx);
    previous = (uint32)((sint32)(previous << 16) >> 16);
    uint32 signed_angle = (uint32)((sint32)(angle << 16) >> 16);
    uint32 difference = AngleDifference(previous, signed_angle);
    sint32 signed_difference = (sint32)(difference << 16) >> 16;
    sint32 signed_turn = (sint32)(turn << 16) >> 16;
    bool aligned = false;
    if (signed_difference < -signed_turn)
    {
        uint32 current = (uint16)angles.euler.z;
        angles.euler.z = (sint16)(current - turn);
    }
    else if (signed_turn < signed_difference)
    {
        uint32 current = (uint16)angles.euler.z;
        angles.euler.z = (sint16)(current + turn);
    }
    else
    {
        uint32 signed_distance = (uint32)((sint32)(distance << 16) >> 16);
        uint32 radius_square = signed_distance * signed_distance;
        angles.euler.z = (sint16)(angle + 0x400);
        aligned = true;
        if ((sint32)radius_square >= (sint32)sqs)
        {
            memmove(pos.component, target, sizeof(pos.component));
            return 1;
        }
    }
    if (!aligned && (sint32)threshold >= (sint32)sqs)
        return 0;
    uint32 cur_angle = (uint32)angles.euler.z;
    uint32 sine = FixedSine(cur_angle);
    distance = (uint32)((sint32)(distance << 16) >> 16);
    uint32 product = distance * sine;
    cur_angle = (uint32)angles.euler.z;
    uint32 x = (uint16)pos.xyz.x;
    uint32 delta = (uint32)((sint32)product >> 12);
    pos.xyz.x = (sint16)(x + delta);
    uint32 cosine = FixedCosine(cur_angle);
    product = distance * cosine;
    uint32 y = (uint16)pos.xyz.y;
    delta = (uint32)((sint32)product >> 12);
    pos.xyz.y = (sint16)(y - delta);
    return 0;
}

uint16 SupportFace::Material() const
{
    return box ? 4 : level_res.CollisionFace(file_reference).material;
}

uint16 ObjectRenderState::TerrainMaterial() const
{
    const CostumeChangePlane *plane = surface.plane;
    if (plane)
        return (uint16)plane->position.xyz.aux;
    return level_res.CollisionFace(surface.face).material;
}

PackedObjectIdentity PackedObjectIdentity::From(const ObjectSlot *slot)
{
    const PackedObjectIdentity empty = {0};
    return slot ? slot->links.token : empty;
}

bool PackedObjectIdentity::Matches(const ObjectSlot *slot) const
{
    return identity == From(slot).identity;
}

ObjectSlot &PackedObjectIdentity::RequireSlot() const
{
    if (identity == PlayerLifecycle::default_object)
        return player_lifecycle.default_slot;

    // released slots keep their identity until the pool is invalidated
    if (object_pool.storage_address != 0)
    {
        uint32 offset = identity - object_pool.slots[0].links.token.identity;
        uint32 index = offset / ObjectPool::object_stride;
        if (index < ObjectPool::capacity && Matches(&object_pool.slots[index]))
            return object_pool.slots[index];
    }
    if (!Empty() && Matches(&object_pool.timed_slot))
        return object_pool.timed_slot;
    DispatchFailure("object state", identity);
    abort();
}

void ObjectContact::Clear()
{
    current = 0;
    memset(&last, 0, sizeof(last));
}

void ObjectContact::Finish(ContactPacket &packet)
{
    // a nested dispatch may already have published a different contact
    if (current == &packet)
    {
        last = packet;
        current = &last;
    }
}

ContactPacket &ObjectContact::Current()
{
    return current ? *current : last;
}

void ObjectContact::Publish(ContactPacket &packet)
{
    current = &packet;
}

ContactDelivery::ContactDelivery(ObjectSlot &recipient, ContactPacket &outgoing) : packet(outgoing)
{
    recipient.contact.Publish(packet);
}

ContactDelivery::~ContactDelivery()
{
    // a rider may have forwarded this packet to its mount
    player_lifecycle.default_slot.contact.Finish(packet);
    object_pool.timed_slot.contact.Finish(packet);
    for (uint32 i = 0; i < ObjectPool::capacity; ++i)
    {
        object_pool.slots[i].contact.Finish(packet);
    }
}

void ObjectPool::Clear()
{
    state_address = 0;
    storage_address = 0;
    depth = 0;
}

void ObjectPool::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0 || state_address == 0)
        return;
    if (address - state_address < state_bytes || state_address - address < bytes || address - storage_address < storage_bytes || storage_address - address < bytes)
        Clear();
}

void ObjectPool::ResetTimedObject(uint32 address)
{
    // completion scripts may schedule another timer with this same identity
    timed_slot.links.token.identity = address;
    timed_slot.contact.Clear();
    memset(&timed_slot.state, 0, sizeof(timed_slot.state));
}

ObjectSlot &ObjectSlot::Checked(ObjectSlot *slot)
{
    if (!slot)
    {
        DispatchFailure("object state", 0);
        abort();
    }
    return *slot;
}

void ObjectSlot::SetDrawHandler(ObjectDrawHandler handler)
{
    if (this == &object_pool.timed_slot)
        abort();
    draw = handler;
}

uint32 ObjectPool::Initialize(uint32 state, uint32 records, uint32 allocation_depth)
{
    FUNCTION_MARKER(0x80029010, "SLUS_008.06");
    state_address = state;
    storage_address = records;
    depth = allocation_depth;
    available = capacity;
    first_free = &slots[0];
    for (uint32 index = 0; index < capacity; ++index)
    {
        ObjectLinks &slot = slots[index].links;
        // the first insertion writes both category links
        slot.category_bound = false;
        slot.token.identity = records + 4 + index * object_stride;
        slot.next = index + 1 == capacity ? 0 : &slots[index + 1];
        slot.previous = index == 0 ? 0 : &slots[index - 1];
    }
    active_count = 0;
    first_active = 0;
    for (uint32 index = 0; index < category_count; ++index)
    {
        categories[index] = 0;
    }
    return 0;
}

uint32 ObjectPool::SightStagger(const ObjectSlot &slot) const
{
    if (&slot != &player_lifecycle.default_slot && &slot != &timed_slot)
        return (uint32)(&slot - slots);

    // preserve signed phase for identities outside the current slot array
    uint32 displacement = slot.links.token.identity - 4 - storage_address;
    return (uint32)((sint32)(displacement * 0x2fa0be83) >> 3);
}

ObjectPool &ObjectPool::ForLevel()
{
    if (object_pool.state_address == 0 || object_pool.storage_address == 0)
        abort();
    return object_pool;
}

ObjectSlot *ObjectPool::Acquire()
{
    FUNCTION_MARKER(0x800290a0, "SLUS_008.06");
    if (available == 0)
        return 0;
    --available;
    ObjectSlot *slot = first_free;
    if (!slot)
        abort();
    first_free = slot->links.next;
    ObjectSlot *head = first_active;
    first_active = slot;
    slot->links.next = head;
    if (head)
        head->links.previous = slot;
    slot->links.previous = 0;
    ++active_count;
    return slot;
}

ActiveObjects::ActiveObjects(const ObjectPool &pool)
{
    current = pool.first_active;
}

void ActiveObjects::Advance()
{
    if (!current || (current != &player_lifecycle.default_slot && !object_pool.storage_address))
        abort();
    current = current->links.next;
}

uint32 ObjectPool::LinkCategory(ObjectSlot &slot, uint32 category)
{
    if (&slot == &timed_slot || category >= category_count)
        abort();
    slot.links.category_bound = true;
    ObjectSlot *&head = categories[category];
    slot.links.category.previous = &head;
    slot.links.category.next = head;
    ObjectSlot *former = head;
    if (former)
        former->links.category.previous = &slot.links.category.next;
    head = &slot;
    return former ? former->links.token.identity : 0;
}

void ObjectSlot::UnlinkCategory()
{
    if (!links.category_bound)
        abort();
    ObjectCategoryLinks &category = links.category;
    if (category.previous)
        *category.previous = category.next;
    if (category.next)
        category.next->links.category.previous = category.previous;
    category.next = 0;
    category.previous = 0;
}

CategoryObjects::CategoryObjects(const ObjectPool &pool, uint32 category)
{
    if (category >= ObjectPool::category_count)
        abort();
    current = pool.categories[category];
}

void CategoryObjects::Advance()
{
    if (!current || !current->links.category_bound || (current != &player_lifecycle.default_slot && !object_pool.storage_address))
        abort();
    current = current->links.category.next;
}

uint32 ObjectRenderState::Category() const
{
    FUNCTION_MARKER(0x8002910c, "SLUS_008.06");
    uint32 desc = resource;
    uint32 res_flags = level_res.Resource(desc)->flags;
    uint32 result = 0;
    if ((res_flags & 0x10) != 0)
        result = (flags & 0x8000) == 0;
    if ((res_flags & 4) != 0 && (flags & 0x2000) == 0)
        result |= 2;
    desc = resource;
    res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 8) != 0 && (flags & 0x4000) == 0)
        result |= 4;
    desc = resource;
    res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 2) != 0 && (flags & 0x1000) == 0)
        result |= 0x40;
    desc = resource;
    res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 0x10000000) != 0 && (flags & 0x10000) == 0)
        result |= 8;
    desc = resource;
    res_flags = level_res.Resource(desc)->flags;
    if ((res_flags & 0x08000000) != 0)
        return (result | 0x20) & 0xffffffef & 0xfffffff7;
    if ((res_flags & 1) != 0)
        return result | 0x10;
    return result & 0xfffffffd & 0xfffffffe;
}

uint32 ObjectPool::InsertInCategory(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8002924c, "SLUS_008.06");
    uint32 category = slot.state.render.Category();
    return LinkCategory(slot, category);
}

uint32 ObjectPool::InsertPlayer()
{
    FUNCTION_MARKER(0x80029294, "SLUS_008.06");
    if (state_address == 0)
        abort();
    ObjectSlot *head = first_active;
    ObjectSlot &slot = player_lifecycle.default_slot;
    first_active = &slot;
    slot.links.previous = 0;
    slot.links.next = head;
    if (head)
        head->links.previous = &slot;
    return head ? head->links.token.identity : 0;
}

uint32 ObjectPool::Release(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x800292f0, "SLUS_008.06");
    if (slot.links.previous != 0)
        slot.links.previous->links.next = slot.links.next;
    else
        first_active = slot.links.next;
    if (slot.links.next != 0)
        slot.links.next->links.previous = slot.links.previous;
    --active_count;
    ++available;
    ObjectSlot *head = first_free;
    first_free = &slot;
    slot.links.previous = 0;
    slot.links.next = head;
    if (head)
        head->links.previous = &slot;
    return storage_address;
}

uint32 ObjectSlot::MarkObjectForRemoval()
{
    FUNCTION_MARKER(0x800292b4, "SLUS_008.06");
    if (player_lifecycle.objects.mount == this)
        return links.token.identity;
    state.render.flags |= 0x20;
    return state.render.flags;
}

uint32 ObjectSlot::Destroy(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002937c, "SLUS_008.06");
    PackedObjectIdentity object = links.token;
    ObjectRenderState &actor = state.render;
    uint32 frame = guest_stack - 0x18;
    ObjectPool::ForLevel().Release(*this);
    UnlinkCategory();
    LevelPlacement *placement = actor.placement;
    actor.serial = 0xffffffff;
    if (placement != 0)
    {
        uint32 flags = LevelPlacement::Checked(placement).flags;
        LevelPlacement::Checked(placement).flags = flags & 0xfffffff7;
        placement = actor.placement;
        LevelPlacement::Checked(placement).object = 0;
    }
    ObjectEventHandler target = actor.event_handler;
    if (!target.Empty())
    {
        target.Invoke(this, &game_progress, 4, 0, frame);
    }
    if (!object.Empty() && (actor.flags & 2) != 0)
    {
        ObjectSlot *parent = actor.parent;
        if (parent != 0)
        {
            uint32 identity = actor.parent_serial;
            uint32 parent_identity = ObjectSlot::Checked(parent).state.render.serial;
            if (identity == parent_identity)
            {
                target = ObjectSlot::Checked(parent).state.render.event_handler;
                if (!target.Empty())
                {
                    target.Invoke(parent, &game_progress, 16, object, frame);
                }
            }
        }
    }
    EffectState *effect = actor.shadow_effects[0];
    if (effect != 0)
        effect->lifetime_or_height = 0;
    effect = actor.shadow_effects[1];
    if (effect != 0)
        effect->lifetime_or_height = 0;
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->event_flags & 0x1000) != 0)
    {
        uint32 flags = actor.event_flags;
        if ((flags & 0x2000) != 0)
        {
            uint32 handle = actor.sounds.timed_handle;
            actor.event_flags = flags & 0xffffdfff;
            audio_state.StopEffect(handle);
            actor.sounds.timed_handle = 0;
        }
        flags = actor.event_flags;
        if ((flags & 0x10000) != 0)
        {
            uint32 handle = actor.sounds.delayed_handle;
            audio_state.StopEffect(handle);
            flags = actor.event_flags;
            actor.event_flags = flags & 0xfffcffff;
        }
    }
    if (player_lifecycle.objects.platform == this)
        player_lifecycle.objects.platform = 0;
    if (player_lifecycle.objects.ledge_owner == this)
        player_lifecycle.objects.ledge_owner = 0;
    if (player_lifecycle.objects.mount == this)
        player_lifecycle.objects.mount = 0;
    desc = actor.resource;
    uint32 result = level_res.Resource(desc)->anims;
    if (result != 0)
        result = AnimationBinding().Release(result);
    return result;
}

uint32 ObjectSlot::CheckGroupRemoval()
{
    FUNCTION_MARKER(0x80029574, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    uint32 flags = actor.flags;
    if ((flags & 2) != 0)
        return MarkObjectForRemoval();
    LevelPlacement &resource = LevelPlacement::Checked(actor.placement);
    const PlacementGroup *table = resource.grp;
    if (table == 0 || (flags & 0x10) != 0)
        return MarkObjectForRemoval();
    uint32 matches = 0;
    PlacementGroup grp = *table;
    uint32 remaining = grp.count;
    while (remaining != 0)
    {
        LevelPlacement *entry = grp.members[grp.count - remaining];
        bool matched = entry == 0;
        if (entry != 0)
        {
            ObjectSlot *entry_res = entry->object;
            matched = entry_res == 0;
            if (entry_res != 0)
                matched = (entry_res->state.render.flags & 0x420) == 0x20;
        }
        if (matched)
            ++matches;
        --remaining;
    }
    const LevelPlacement &placement = LevelPlacement::Checked(actor.placement);
    uint32 result = placement.file_reference;
    table = placement.grp;
    grp = PlacementGroup::Checked(table);
    remaining = grp.count;
    if (remaining != matches && remaining != 0)
    {
        do
        {
            LevelPlacement *entry = grp.members[grp.count - remaining];
            result = entry ? entry->file_reference : 0;
            if (entry)
            {
                ObjectSlot *entry_res = entry->object;
                if (entry_res != 0)
                {
                    result = entry_res->state.render.flags & 0xffffffdf;
                    entry_res->state.render.flags = result;
                }
            }
            --remaining;
        } while (remaining != 0);
    }
    return result;
}

void ObjectPool::RemoveMarkedObjects(uint32 mark_placement, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80029690, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    ActiveObjects active_objects(*this);
    if (active_objects.current != 0)
    {
        do
        {
            ObjectSlot *candidate = active_objects.current;
            ObjectRenderState &actor = candidate->state.render;
            uint32 flags = actor.flags;
            active_objects.Advance();
            if ((flags & 0x400) == 0)
            {
                if ((flags & 0x20) != 0)
                    candidate->CheckGroupRemoval();
            }
            else if ((flags & 0x20) != 0)
                actor.flags = flags & 0xffffffdf;
        } while (active_objects.current != 0);
        active_objects = ActiveObjects(*this);
    }
    while (active_objects.current != 0)
    {
        ObjectSlot *slot = active_objects.current;
        ObjectRenderState &actor = slot->state.render;
        uint32 flags = actor.flags;
        active_objects.Advance();
        if ((flags & 0x20) != 0)
        {
            LevelPlacement *placement = actor.placement;
            if (placement != 0 && mark_placement != 0)
                LevelPlacement::Checked(placement).flags |= 0x10;
            slot->Destroy(frame);
        }
    }
}

void ObjectPool::RemoveMarkedLevelObjects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029784, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    RemoveMarkedObjects(1, frame);
}

void ObjectPool::CullDistantObjects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800297A8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    ActiveObjects active_objects(*this);
    while (active_objects.current)
    {
        ObjectRenderState &actor = active_objects.current->state.render;
        LevelPlacement *placement = actor.placement;
        bool remove = false;
        if (placement != 0)
        {
            uint32 flags = LevelPlacement::Checked(placement).flags;
            if ((flags & 0x80) != 0)
                remove = (actor.flags & 2) == 0;
        }
        if (!remove)
        {
            uint32 position = (uint16)actor.pose.pos.xyz.x;
            uint32 origin = (uint16)game_progress.camera_aim.position.xyz.x;
            geometry_workspace.camera_delta.xyz.x = (sint16)(position - origin);
            uint32 x = (uint32)geometry_workspace.camera_delta.xyz.x;
            uint32 xx = x * x;
            origin = (uint16)game_progress.camera_aim.position.xyz.y;
            position = (uint16)actor.pose.pos.xyz.y;
            uint32 difference = position - origin;
            geometry_workspace.camera_delta.xyz.y = (sint16)(difference);
            uint32 y = (uint32)(sint32)(sint16)difference;
            uint32 yy = y * y;
            position = (uint16)actor.pose.pos.xyz.z;
            origin = (uint16)game_progress.camera_aim.position.xyz.z;
            difference = position - origin;
            uint32 z = (uint32)(sint32)(sint16)difference;
            uint32 zz = z * z;
            geometry_workspace.camera_delta.xyz.z = (sint16)(difference);
            uint32 flags = actor.flags;
            uint32 radius;
            if ((flags & 0x200) != 0)
            {
                uint32 desc = actor.resource;
                radius = (uint32)level_res.Resource(desc)->alternate_removal_radius;
            }
            else
            {
                flags = actor.event_flags;
                if ((flags & 0x80000) == 0)
                {
                    uint32 desc = actor.resource;
                    radius = (uint32)level_res.Resource(desc)->removal_radius;
                }
                else
                    radius = game_progress.script_level_vals[3];
            }
            uint32 limit = radius * radius;
            uint32 distance = xx + yy + zz;
            remove = (sint32)limit < (sint32)distance;
        }
        if (remove)
            active_objects.current->MarkObjectForRemoval();
        active_objects.Advance();
    }
    ForLevel().RemoveMarkedObjects(0, frame);
}

void ObjectPool::UpdateActiveObjects(uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80029D88, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = game_progress.main_flags;
    ActiveObjects active_objects(*this);
    if ((flags & 0x08000010) != 0)
        return;
    while (active_objects.current)
    {
        ObjectSlot *cur_slot = active_objects.current;
        ObjectRenderState &actor = cur_slot->state.render;
        LevelPlacement *placement = actor.placement;
        bool process = active_objects.current != game_progress.level_bindings.player;
        if (placement != 0 && (placement->flags & 0x100) != 0)
            process = false;
        flags = actor.event_flags;
        if ((flags & 4) != 0)
            process = false;
        placement = actor.placement;
        if (placement != 0 && (placement->flags & 0x80) != 0)
        {
            flags = actor.flags;
            if ((flags & 0x402) == 0)
                process = false;
        }
        if (process)
        {
            ObjectEventHandler target = actor.event_handler;
            if (!target.Empty())
            {
                target.Invoke(cur_slot, &game_progress, 2, 0, frame);
            }
            uint32 desc = actor.resource;
            flags = level_res.Resource(desc)->event_flags;
            if ((flags & 0x1000) != 0)
                actor.UpdateObjectSounds();
        }
        flags = actor.flags;
        if ((flags & 0x80) == 0)
        {
            uint32 counter = (uint16)actor.tex_time;
            actor.tex_time = (sint16)(counter + 1);
        }
        uint32 desc = actor.resource;
        if (desc != 0 && (level_res.Resource(desc)->event_flags & 0x10000000) != 0)
            player_lifecycle.TrySetNearbyLookTarget(cur_slot);
        active_objects.Advance();
    }
}

uint32 ObjectSlot::Initialize(uint32 data)
{
    FUNCTION_MARKER(0x8002a7ec, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    memset(&actor, 0, sizeof(actor));
    contact.Clear();
    memset(&state.behavior, 0, sizeof(state.behavior));
    draw = 0;
    animation.Reset();
    uint32 serial = game_progress.next_object_serial;
    actor.resource = data;
    actor.serial = serial;
    uint32 private_data = level_res.Resource(data)->custom_data;
    actor.tex_time = 0;
    actor.layer = 0;
    actor.private_data = private_data;
    uint32 flags = level_res.Resource(data)->flags;
    game_progress.next_object_serial = serial + 1;
    if ((flags & 0x80) != 0)
    {
        actor.event_flags |= 8;
    }
    if ((flags & 0x200) != 0)
        actor.event_flags |= 0x40;
    if ((flags & 0x10000) != 0)
        actor.event_flags |= 0x10000000;
    if ((flags & 0x84000) == 0)
        actor.flags |= 0x02000000;
    if ((level_res.Resource(actor.resource)->event_flags & 0x40000000) != 0)
        actor.event_flags |= 0x80000000;
    uint32 result = actor.event_flags | 0x08000000;
    actor.event_flags = result;
    return result;
}

uint32 ObjectRenderState::EnabledCategoryMask() const
{
    FUNCTION_MARKER(0x80037094, "SLUS_008.06");
    return (~flags) & 0x1f000;
}

uint32 ObjectSlot::SetCategoryFlags(uint32 mask)
{
    FUNCTION_MARKER(0x800370e8, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    actor.flags |= mask;
    uint32 bucket = actor.Category();
    UnlinkCategory();
    return ObjectPool::ForLevel().LinkCategory(*this, bucket);
}

uint32 ObjectSlot::ClearCategoryFlags(uint32 mask)
{
    FUNCTION_MARKER(0x80037150, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    actor.flags &= ~mask;
    uint32 bucket = actor.Category();
    UnlinkCategory();
    return ObjectPool::ForLevel().LinkCategory(*this, bucket);
}

uint32 ObjectSlot::DispatchInitialization(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8003a9f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = state.render;
    ObjectEventHandler target = actor.event_handler;
    if (target.Empty())
        return target.Token();
    target.Invoke(this, &game_progress, 1, 0, frame);
    uint32 result = actor.event_flags | 0x200000;
    actor.event_flags = result;
    return result;
}

void ObjectRenderState::Place(const LevelPlacement &entry)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.pos.component[axis] = (sint16)entry.position[axis];
        pose.angles.component[axis] = (sint16)entry.rotation[axis];
        prev_pose.angles.component[axis] = 0;
        prev_pose.scale.component[axis] = -1;
        initial_pos.component[axis] = pose.pos.component[axis];
        prev_pose.pos.component[axis] = (sint16)entry.position[axis];
    }
    pose.angles.euler.aux = (sint16)entry.rot_aux;
}

void ObjectRenderState::InheritPose(const ObjectRenderState &source)
{
    pose.pos = source.pose.pos;
    initial_pos = pose.pos;
    prev_pose.pos = pose.pos;
    pose.angles = source.pose.angles;
    pose.scale = source.pose.scale;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        prev_pose.angles.component[axis] = 0;
        prev_pose.scale.component[axis] = -1;
    }
    light_idx = source.light_idx;
    parent_serial = source.serial;
    flags |= source.flags & 0x20000000;
}

void ObjectRenderState::SetUnitScale()
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.scale.component[axis] = ONE;
    }
}

void ObjectRenderState::InitializeExtents()
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        half_extent[axis] = level_res.Model(level_res.Resource(resource)->ModelEntry(0)).half_extent[axis];
    }
}

ObjectSlot *ObjectPool::SpawnResourceObject(ObjectSlot *parent, uint32 resource, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002a454, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (resource == 0)
        return 0;
    ObjectSlot *slot = ObjectPool::ForLevel().Acquire();
    if (!slot)
        return 0;
    slot->Initialize(resource);
    uint32 animation = level_res.Resource(resource)->anims;
    if (animation != 0 && slot->AllocateAnimation() == 0)
    {
        ObjectPool::ForLevel().Release(*slot);
        return 0;
    }
    ObjectRenderState &child = slot->state.render;
    child.flags |= 2;
    if (parent != 0)
    {
        child.parent = parent;
        child.InheritPose(parent->state.render);
    }
    else
        child.SetUnitScale();
    child.InitializeExtents();
    uint32 flags = level_res.Resource(child.resource)->flags;
    if ((flags & 0x100) != 0)
        slot->CreateObjectShadow(frame);
    if (slot->FindPaths(0) == 0)
    {
        child.flags |= 0x100000;
    }
    ObjectPool::ForLevel().InsertInCategory(*slot);
    child.event_handler = level_res.Resource(resource)->Handler();
    slot->DispatchInitialization(frame);
    flags = level_res.Resource(resource)->event_flags;
    if ((flags & 0x20000000) != 0)
        slot->RunEventScript(0x20000000, frame);
    return slot;
}

uint32 ObjectPool::DestroyNonPlayerObjects(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002acc8, "SLUS_008.06");
    uint32 result = LevelBindings::root;
    uint32 frame = guest_stack - 0x20;
    ActiveObjects active_objects(*this);
    while (active_objects.current != 0)
    {
        ObjectSlot *slot = active_objects.current;
        ObjectSlot *player = game_progress.level_bindings.player;
        result = PackedObjectIdentity::From(player).identity;
        active_objects.Advance();
        if (slot != player)
            result = slot->Destroy(frame);
    }
    return result;
}

uint32 ObjectRenderState::StartFade(uint32 duration, uint32 direction)
{
    FUNCTION_MARKER(0x80039f1c, "SLUS_008.06");
    render_flags |= 0x1000;
    alpha = (uint8)(direction == 0 ? 0xff : 0);
    sint32 divisor = (sint32)duration;
    sint32 quotient = divisor == 0 ? -1 : 256 / divisor;
    fade_dir = (uint8)direction;
    fade_remaining = (uint8)duration;
    fade_delta = (uint8)((uint32)quotient);
    return (uint32)quotient;
}
