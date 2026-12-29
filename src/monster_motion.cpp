#include <stdlib.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"

void MonsterPlanarVelocity::Dampen(uint32 time)
{
    sint32 x = (sint8)speed_x;
    sint32 y = (sint8)speed_y;
    uint32 motion[3] = {(uint32)x, (uint32)y, 0};
    sint32 length = (sint32)ApproximateDisplacementLength(motion);
    if (length == 0)
    {
        speed_x = 0;
        speed_y = 0;
        return;
    }
    uint32 elapsed = (uint32)(sint16)time;
    uint32 adjustment[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 product = motion[axis] * elapsed;
        sint32 shifted = (sint32)product >> 3;
        adjustment[axis] = (uint32)(shifted / length);
    }
    if (ApproximateDisplacementLength(adjustment) == 0)
    {
        adjustment[0] = (sint8)speed_x < 0 ? (uint32)-1 : 1;
        adjustment[1] = (sint8)speed_y < 0 ? (uint32)-1 : 1;
    }
    x = (sint32)((uint32)(sint8)speed_x - adjustment[0]);
    y = (sint32)((uint32)(sint8)speed_y - adjustment[1]);
    if (x < -127)
        x = -127;
    if (x > 127)
        x = 127;
    if (y < -127)
        y = -127;
    if (y > 127)
        y = 127;
    speed_x = (uint8)x;
    speed_y = (uint8)y;
}

static uint16 MonsterPlanarDistance(const sint16 *point, const sint16 *reference)
{
    uint32 displacement[3] = {(uint32)(point[0] - reference[0]), (uint32)(point[1] - reference[1]), 0};
    sint32 distance = ApproximateDisplacementLength(displacement);
    if (distance < 0)
        distance = 0;
    if (distance > 0x10000)
        distance = 0x10000;
    return (uint16)distance;
}

static void MeasureMonsterDistances(MonsterPerception &snapshot, const sint16 *target)
{
    snapshot.distances[0] = MonsterPlanarDistance(snapshot.home.component, snapshot.origin.component);
    snapshot.distances[2] = MonsterPlanarDistance(target, snapshot.origin.component);
    snapshot.distances[4] = MonsterPlanarDistance(snapshot.home.component, snapshot.player.component);
    snapshot.distances[1] = MonsterPlanarDistance(snapshot.origin.component, snapshot.player.component);
    snapshot.distances[5] = (uint16)(snapshot.player.xyz.z - snapshot.origin.xyz.z);
    if (snapshot.has_selection)
        snapshot.distances[3] = MonsterPlanarDistance(snapshot.origin.component, snapshot.sel.component);
}

static void MeasureMonsterAngles(MonsterPerception &snapshot, uint32 yaw, const sint16 *target)
{
    uint32 adjusted_yaw = yaw - 0x400;
    const sint16 *points[4] = {snapshot.player.component, snapshot.home.component, target, snapshot.sel.component};
    const uint32 count = snapshot.has_selection ? 4 : 3;
    for (uint32 index = 0; index < count; ++index)
    {
        const sint16 *point = points[index];
        sint16 delta_x = (sint16)(point[0] - snapshot.origin.xyz.x);
        sint16 delta_y = (sint16)(point[1] - snapshot.origin.xyz.y);
        uint32 angle = Atan2((uint32)delta_y, (uint32)delta_x);
        snapshot.angles[index] = (sint16)AngleDifference((uint32)(sint16)adjusted_yaw, (uint32)(sint16)angle);
        if (index == 0)
            snapshot.angles[5] = (sint16)AngleDifference((uint32)snapshot.player_heading, (uint32)(sint16)(angle + 0x800));
    }
}

void MonsterPlanarVelocity::ApplyFriction(uint32 time)
{
    FUNCTION_MARKER(0x00005f78, "G3L_65");
    Dampen(time);
}

void MonsterPlanarVelocity::DebugApplyFriction(uint32 time)
{
    FUNCTION_MARKER(0x00006870, "G3L_39");
    Dampen(time);
}

MonsterBearing MonsterPerception::BearingFor(const MonsterState &state) const
{
    uint32 mode = state.command;
    bool directed = mode - 1 < 2;
    if (mode == 11)
        directed = state.action != 0x12 && state.action != 0x0e;
    if (directed)
    {
        const MonsterBearing target = {angles[2], distances[2]};
        return target;
    }
    if (mode - 4 < 2 && has_selection && state.vector_status != 0)
    {
        const MonsterBearing point = {angles[3], distances[3]};
        return point;
    }
    if (mode == 4 || mode == 12)
    {
        const MonsterBearing start = {angles[1], distances[0]};
        return start;
    }
    const MonsterBearing peer = {angles[0], distances[1]};
    return peer;
}

void MonsterState::UpdateWatch(uint16 distance)
{
    if ((flags & 0x02000000) == 0)
    {
        watch_frames = 0;
        return;
    }
    if (watch_frames < 0xff)
        ++watch_frames;
    uint32 scaled = distance >> 6;
    if (watch_frames == 1)
        watch_distance = (uint8)(scaled >= 0x100 ? 0xff : scaled);
    else if ((sint32)scaled < (sint32)watch_distance - 2)
    {
        flags &= 0xfdffffff;
        watch_frames = 0;
    }
}

void MonsterPerception::CaptureMonsterPose(const ObjectRenderState &actor, const ObjectRenderState &peer)
{
    FUNCTION_MARKER(0x00000ef8, "G3L_65");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->player.component[axis] = peer.pose.pos.component[axis];
    }
    this->player_heading = (sint16)((uint16)peer.pose.angles.euler.z - 0x400);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->origin.component[axis] = actor.pose.pos.component[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->home.component[axis] = actor.initial_pos.component[axis];
    }
    uint32 result = (uint32)(uint16)actor.pose.angles.euler.z - 0x400;
    this->heading = (sint16)result;
}

uint32 MonsterPerception::CaptureDebugMonsterPose(const ObjectRenderState &actor, const ObjectRenderState &peer)
{
    FUNCTION_MARKER(0x00000de8, "G3L_39");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->player.component[axis] = peer.pose.pos.component[axis];
    }
    this->player_heading = (sint16)((uint16)peer.pose.angles.euler.z - 0x400);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->origin.component[axis] = actor.pose.pos.component[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->home.component[axis] = actor.initial_pos.component[axis];
    }
    uint32 result = (uint32)(uint16)actor.pose.angles.euler.z - 0x400;
    this->heading = (sint16)result;
    return result;
}

void MonsterPerception::SelectMonsterPoint(MonsterState &state)
{
    FUNCTION_MARKER(0x0000117c, "G3L_65");
    uint32 mode = state.command;
    this->has_selection = mode - 4 < 2;
    if (this->has_selection)
    {
        sint32 previous = (sint8)state.vector_status;
        const sint16 *source = mode == 5 ? this->player.component : this->home.component;
        uint32 result = this->CopySelectedPoint(source);
        state.vector_status = (uint8)result;
        if ((sint8)state.vector_status != 0 && previous == 0)
            state.flags |= 0x200;
    }
}

void MonsterPerception::MeasureDistances(const sint16 *target)
{
    FUNCTION_MARKER(0x00006638, "G3L_65");
    MeasureMonsterDistances(*this, target);
}

void MonsterPerception::MeasureAngles(uint32 yaw, const sint16 *target)
{
    FUNCTION_MARKER(0x00006880, "G3L_65");
    MeasureMonsterAngles(*this, yaw, target);
}

uint32 MonsterPerception::CopySelectedPoint(const sint16 *source)
{
    FUNCTION_MARKER(0x000072d8, "G3L_65");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->sel.component[axis] = source[axis];
    }
    return 2;
}

void MonsterPerception::SelectDebugMonsterPoint(MonsterState &state)
{
    FUNCTION_MARKER(0x0000106c, "G3L_39");
    uint32 mode = state.command;
    this->has_selection = mode - 4 < 2;
    if (this->has_selection)
    {
        sint32 previous = (sint8)state.vector_status;
        const sint16 *source = mode == 5 ? this->player.component : this->home.component;
        uint32 result = this->DebugCopySelectedPoint(source);
        state.vector_status = (uint8)result;
        if ((sint8)state.vector_status != 0 && previous == 0)
            state.flags |= 0x200;
    }
}

void MonsterPerception::DebugMeasureDistances(const sint16 *target)
{
    FUNCTION_MARKER(0x00006f84, "G3L_39");
    MeasureMonsterDistances(*this, target);
}

void MonsterPerception::DebugMeasureAngles(uint32 yaw, const sint16 *target)
{
    FUNCTION_MARKER(0x000071cc, "G3L_39");
    MeasureMonsterAngles(*this, yaw, target);
}

uint32 MonsterPerception::DebugCopySelectedPoint(const sint16 *source)
{
    FUNCTION_MARKER(0x00007e50, "G3L_39");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->sel.component[axis] = source[axis];
    }
    return 2;
}

struct MonsterContactSide
{
    uint32 DebugClassifyContact(const ContactPacket &contact, uint32 side);
    uint32 ClassifyContact(const ContactPacket &contact, uint32 side);

    uint8 id;
    uint8 type;
    bool recognized;

    uint32 Classify(const ContactPacket &contact, uint32 side)
    {
        const sint16 kind = side == 0 ? contact.kind : contact.other_kind;
        const uint32 desc = side == 0 ? contact.primitive : contact.other_prim;
        const ContactParticipant object = side == 0 ? contact.recipient : contact.other;
        if (kind == 1)
        {
            const CollisionSphere &sphere = level_res.ContactSphere(desc);
            id = sphere.id;
            type = sphere.type;
        }
        else if (kind == 5)
        {
            const CollisionBox &box = *level_res.CollisionBoxes(desc, 1);
            id = box.id;
            type = box.type;
        }
        else
        {
            recognized = false;
            return 0;
        }
        recognized = true;
        return object.Empty() ? 0 : 1;
    }

    bool Attacks() const
    {
        return recognized && (uint32)type - 6 < 4;
    }

    bool Separates() const
    {
        return recognized && (type == 9 || (uint32)type - 3 < 3);
    }
};

uint32 MonsterContactSide::ClassifyContact(const ContactPacket &contact, uint32 side)
{
    FUNCTION_MARKER(0x00002c0c, "G3L_65");
    return Classify(contact, side);
}

static void BuildContactDamage(DamagePacket &packet, ObjectSlot &slot, const sint16 *target_pos, const MonsterDamageEvent &event)
{
    packet.kind = 0;
    packet.damage = event.damage;
    if (event.kind == 1)
        packet.kind = 7;
    else if (event.kind == 2)
        packet.kind = 3;

    const ObjectRenderState &actor = slot.state.render;
    sint16 direction[3];
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        direction[axis] = (sint16)(target_pos[axis] - actor.pose.pos.component[axis]);
    }
    direction[2] = 0;
    uint16 scaled[3];
    sint32 length = event.mag / 5;
    ScaleVectorToLength(scaled, (uint32)(sint16)length, direction[0], direction[1], direction[2]);
    packet.impulse.x = (uint32)scaled[0] << 16;
    packet.impulse.y = (uint32)scaled[1] << 16;
    packet.impulse.z = (uint32)scaled[2] << 16;
}

void ObjectSlot::BuildMonsterDamage(DamagePacket &packet, const sint16 *target_pos, const MonsterDamageEvent &event)
{
    FUNCTION_MARKER(0x00002ca0, "G3L_65");
    BuildContactDamage(packet, *this, target_pos, event);
}

void ObjectSlot::AttackFromMonsterContact(const MonsterContactSide &own_class, const MonsterContactSide &other_class, const ContactPacket &col, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00002da8, "G3L_65");
    uint32 frame = guest_stack - 0x50;
    ContactParticipant other = col.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    MonsterState &monster = this->state.behavior.monster;
    uint32 guard = ~(monster.flags & 0x8000);
    if (guard == 0)
        return;
    if (!own_class.Attacks() || !other_class.Separates())
        return;
    uint32 trigger = MonsterAnimation::FindTrigger(0, monster.animation);
    if (trigger == 0)
        return;
    uint32 own_kind = own_class.id;
    const MonsterDamageEvent &hit = MonsterDamageEvent::FromLevel(trigger);
    sint32 required_kind = hit.contact_id;
    if (own_kind != (uint32)required_kind)
        return;
    player = &player_lifecycle.default_slot;
    DamagePacket packet = {};
    this->BuildMonsterDamage(packet, player->state.render.pose.pos.component, hit);
    if (hit.damage != 0)
    {
        player = &player_lifecycle.default_slot;
        ObjectEventHandler target = player->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(player, &game_progress, 8, StateEventPayload(packet, col), frame);
    }
    monster.flags |= 0x8000;
    ObjectRenderState &actor = this->state.render;
    actor.event_flags = actor.event_flags & 0xf7ffffff;
    if ((hit.flags & 4) != 0)
    {
        this->EnterReducedMonsterList();
        monster.reduced_timer = 15;
    }
}

static bool UseDirectMonsterSeparation(ContactParticipant other)
{
    if (other.Empty())
        return true;
    ObjectSlot &partner = other.RequireSlot();
    uint32 desc = partner.state.render.resource;
    if ((level_res.Resource(desc)->flags & 1) == 0 && &partner != &player_lifecycle.default_slot)
        return true;
    return partner.FindPaths(0) != 0;
}

static void ApplyMonsterSeparation(ObjectRenderState &actor, const sint16 *origin, const sint16 *offset)
{
    ObjectTranslation displacement;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint16 previous = actor.pose.pos.component[axis];
        uint16 position = (uint16)(origin[axis] + offset[axis]);
        actor.pose.pos.component[axis] = position;
        displacement.axis[axis] = (uint16)(position - previous);
    }
    actor.TranslateSegmentMatrices(displacement);
}

uint32 ObjectPose::MonsterFacesContact(const sint16 (&direction)[3]) const
{
    FUNCTION_MARKER(0x00002a84, "G3L_65");
    sint32 z = direction[2];
    sint32 x = direction[0];
    if (z < 0)
        z = -z;
    if (x < 0)
        x = -x;
    if (x < z)
    {
        sint32 y = direction[1];
        if (y < 0)
            y = -y;
        if (y < z)
            return 0;
    }
    uint32 heading = (uint16)this->angles.euler.z;
    uint32 y = (uint32)direction[1];
    uint32 nx = (uint32)direction[0];
    uint32 angle = Atan2(y, nx);
    uint32 difference = (heading - 0x400 - angle - 0x800) & 0xfff;
    if (difference >= 0x800)
        difference |= 0xf000;
    sint32 mag = (sint16)difference;
    if (mag < 0)
        mag = -mag;
    return mag < 0x371 ? 1 : 0;
}

void ObjectSlot::SeparateMonster(const ContactPacket &col)
{
    FUNCTION_MARKER(0x00002f1c, "G3L_65");
    ObjectRenderState &actor = this->state.render;
    sint16 normal[3] = {col.delta.vx, col.delta.vy, 0};
    MonsterState &monster = this->state.behavior.monster;
    if (UseDirectMonsterSeparation(col.other))
    {
        const sint16 direction[3] = {col.delta.vx, col.delta.vy, col.delta.vz};
        if (actor.pose.MonsterFacesContact(direction) != 0)
            monster.flags |= 0x10;
        if (monster.velocity.speed_x != 0 || monster.velocity.speed_y != 0)
            monster.velocity.Deflect(normal);
        ApplyMonsterSeparation(actor, actor.pose.pos.component, normal);
    }
    else
    {
        sint16 movement[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            movement[axis] = (sint16)((uint16)actor.pose.pos.component[axis] - (uint16)monster.before_motion.component[axis]);
        }
        sint16 projected[3];
        MonsterProjectSeparation(projected, movement, normal);
        ApplyMonsterSeparation(actor, monster.before_motion.component, projected);
    }
}

void ObjectSlot::HandleMonsterContact(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000313c, "G3L_65");
    uint32 frame = guest_stack - 0x30;
    const ObjectRenderState &actor = this->state.render;
    const ContactPacket &impact = this->contact.Current();
    MonsterContactSide own;
    MonsterContactSide other;
    own.ClassifyContact(impact, 0);
    other.ClassifyContact(impact, 1);
    if (own.Attacks() && other.recognized && (actor.event_flags & 0x8000000) != 0)
        this->AttackFromMonsterContact(own, other, impact, frame);
    if (own.Separates())
        this->SeparateMonster(impact);
}

uint32 MonsterContactSide::DebugClassifyContact(const ContactPacket &contact, uint32 side)
{
    FUNCTION_MARKER(0x00002bb4, "G3L_39");
    return Classify(contact, side);
}

void ObjectSlot::BuildDebugMonsterDamage(DamagePacket &packet, const sint16 *target_pos, const MonsterDamageEvent &event)
{
    FUNCTION_MARKER(0x00002c48, "G3L_39");
    BuildContactDamage(packet, *this, target_pos, event);
}

void ObjectSlot::AttackFromDebugMonsterContact(const MonsterContactSide &own_class, const MonsterContactSide &other_class, const ContactPacket &col, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00002d50, "G3L_39");
    uint32 frame = guest_stack - 0x50;
    ContactParticipant other = col.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!other.Matches(player))
        return;
    MonsterState &monster = this->state.behavior.monster;
    uint32 guard = ~(monster.flags & 0x8000);
    if (guard == 0)
        return;
    if (!own_class.Attacks() || !other_class.Separates())
        return;
    uint32 trigger = MonsterAnimation::DebugFindTrigger(0, monster.animation);
    if (trigger == 0)
        return;
    uint32 own_kind = own_class.id;
    const MonsterDamageEvent &hit = MonsterDamageEvent::FromLevel(trigger);
    sint32 required_kind = hit.contact_id;
    if (own_kind != (uint32)required_kind)
        return;
    player = &player_lifecycle.default_slot;
    DamagePacket packet = {};
    this->BuildDebugMonsterDamage(packet, player->state.render.pose.pos.component, hit);
    if (hit.damage != 0)
    {
        player = &player_lifecycle.default_slot;
        ObjectEventHandler target = player->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(player, &game_progress, 8, StateEventPayload(packet, col), frame);
    }
    monster.flags |= 0x8000;
    ObjectRenderState &actor = this->state.render;
    actor.event_flags = actor.event_flags & 0xf7ffffff;
    if ((hit.flags & 4) != 0)
    {
        this->DebugEnterReducedMonsterList();
        monster.reduced_timer = 15;
    }
}

uint32 ObjectPose::DebugMonsterFacesContact(const sint16 (&direction)[3]) const
{
    FUNCTION_MARKER(0x00002a2c, "G3L_39");
    sint32 z = direction[2];
    sint32 x = direction[0];
    if (z < 0)
        z = -z;
    if (x < 0)
        x = -x;
    if (x < z)
    {
        sint32 y = direction[1];
        if (y < 0)
            y = -y;
        if (y < z)
            return 0;
    }
    uint32 heading = (uint16)this->angles.euler.z;
    uint32 y = (uint32)direction[1];
    uint32 nx = (uint32)direction[0];
    uint32 angle = Atan2(y, nx);
    uint32 difference = (heading - 0x400 - angle - 0x800) & 0xfff;
    if (difference >= 0x800)
        difference |= 0xf000;
    sint32 mag = (sint16)difference;
    if (mag < 0)
        mag = -mag;
    return mag < 0x371 ? 1 : 0;
}

void ObjectSlot::SeparateDebugMonster(const ContactPacket &col)
{
    FUNCTION_MARKER(0x00002ec4, "G3L_39");
    ObjectRenderState &actor = this->state.render;
    sint16 normal[3] = {col.delta.vx, col.delta.vy, 0};
    MonsterState &monster = this->state.behavior.monster;
    if (UseDirectMonsterSeparation(col.other))
    {
        const sint16 direction[3] = {col.delta.vx, col.delta.vy, col.delta.vz};
        if (actor.pose.DebugMonsterFacesContact(direction) != 0)
            monster.flags |= 0x10;
        if (monster.velocity.speed_x != 0 || monster.velocity.speed_y != 0)
            monster.velocity.DebugDeflect(normal);
        ApplyMonsterSeparation(actor, actor.pose.pos.component, normal);
    }
    else
    {
        sint16 movement[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            movement[axis] = (sint16)((uint16)actor.pose.pos.component[axis] - (uint16)monster.before_motion.component[axis]);
        }
        sint16 projected[3];
        MstrdbgProjectSeparation(projected, movement, normal);
        ApplyMonsterSeparation(actor, monster.before_motion.component, projected);
    }
}

void ObjectSlot::HandleDebugMonsterContact(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000030e4, "G3L_39");
    uint32 frame = guest_stack - 0x30;
    const ObjectRenderState &actor = this->state.render;
    const ContactPacket &impact = this->contact.Current();
    MonsterContactSide own;
    MonsterContactSide other;
    own.DebugClassifyContact(impact, 0);
    other.DebugClassifyContact(impact, 1);
    if (own.Attacks() && other.recognized && (actor.event_flags & 0x8000000) != 0)
        this->AttackFromDebugMonsterContact(own, other, impact, frame);
    if (own.Separates())
        this->SeparateDebugMonster(impact);
}

static bool ClampMonsterBox(SweepSphere &sphere, const MovementBounds *box)
{
    if (!box)
        abort();
    bool moved = false;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        sint16 minimum = (sint16)(box->lower.component[axis] + sphere.radius);
        sint16 maximum = (sint16)(box->upper.component[axis] - sphere.radius);
        sint16 &coord = sphere.center.component[axis];
        if (coord < minimum)
            coord = minimum;
        else if (coord > maximum)
            coord = maximum;
        else
            continue;
        moved = true;
    }
    return moved;
}

bool ObjectSlot::ConstrainMonster(SweepSphere &sphere)
{
    FUNCTION_MARKER(0x00003c08, "G3L_65");
    const MonsterConfiguration &cfg = this->state.behavior.monster.behavior_settings;
    const MovementBounds *box = (const MovementBounds *)cfg.LookupProperty("usebox__");
    return ClampMonsterBox(sphere, box);
}

uint32 CollisionState::TraceMonsterSweep(SweepProjection &projection, const sint16 *previous, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003d8c, "G3L_65");
    uint32 frame = guest_stack - 0x38;
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    return this->QueryLevel(0, 0, 0, projection, previous, world, 0x1c003e0, 1, frame);
}

void ObjectSlot::ResolveMonsterHorizontal(uint32 radius, uint32 height, uint32 mode, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003de4, "G3L_65");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    SweepProjection projection = {};
    SweepSphere &sphere = projection.sphere;
    MonsterState &monster = this->state.behavior.monster;
    sint16 previous[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = monster.after_motion.component[axis];
        sphere.center.component[axis] = actor.pose.pos.component[axis];
    }
    sphere.radius = (uint16)radius;
    sint16 raised_z = (sint16)(sphere.center.xyz.z + height);
    sphere.center.xyz.z = raised_z;
    previous[2] = (sint16)(previous[2] + height);
    uint32 result = 0;
    if (mode == 0)
        result = col_state.TraceMonsterSweep(projection, previous, frame);
    else if (mode == 1)
        result = this->ConstrainMonster(sphere);
    if (result != 0)
    {
        sint16 contact_dir[3] = {(sint16)(sphere.center.xyz.x - actor.pose.pos.xyz.x), (sint16)(sphere.center.xyz.y - actor.pose.pos.xyz.y), (sint16)(sphere.center.xyz.z - raised_z)};
        if (actor.pose.MonsterFacesContact(contact_dir) != 0)
            monster.flags |= 0x10;
        actor.pose.pos.xyz.x = sphere.center.xyz.x;
        actor.pose.pos.xyz.y = sphere.center.xyz.y;
    }
}

void MonsterState::ResolveSides(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003f14, "G3L_65");
    uint32 frame = guest_stack - 0x28;
    if ((flags & 0x20) != 0)
    {
        slot.ResolveMonsterHorizontal(100, (uint32)-200, 0, frame);
    }
    if ((flags & 0x1000) != 0)
    {
        slot.ResolveMonsterHorizontal(250, 400, 1, frame);
    }
}

uint32 MonsterModel::MotionDistance(uint32 kind, sint8 grp, sint8 index) const
{
    FUNCTION_MARKER(0x00006c84, "G3L_65");
    MonsterMotionSample motion;
    this->LookupMotion((uint32)(sint8)kind, (uint32)grp, (uint32)index, motion);
    uint32 length = EstimateVectorLength(motion.translation);
    uint32 extra_motion_len = 0;
    if (kind == 5)
    {
        this->LookupMotion((uint32)(sint8)kind, 0, 0, motion);
        extra_motion_len = EstimateVectorLength(motion.translation);
    }
    return (uint32)(sint16)(length + extra_motion_len);
}

void MonsterState::ChooseWanderAction(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x0000528c, "G3L_65");
    uint32 length = model->MotionDistance(1, 0, 0);
    sint32 threshold = (sint16)(length + 100) - 400;
    if (threshold < 400)
        threshold = 400;
    sint32 choice = (sint8)(this->action - 1);
    switch (choice)
    {
        case 0:
        case 8:
        case 9:
            if ((sint32)snapshot.distances[2] < (sint16)threshold)
            {
                this->action = 0x1f;
                break;
            }
            this->action = (uint8)(model->SelectTurn(1, (uint32)snapshot.angles[2]));
            break;
        case 0x1f:
            this->action = (uint8)(model->SelectTurn(1, (uint32)snapshot.angles[2]));
            break;
        case 0xc:
        {
            sint32 count = (sint8)this->command_step;
            sint32 random = (sint32)game_random.Next();
            if (count > random % 3 + 1)
                this->action = 0x20;
        }
        break;
        case 0x1a:
            this->action = 0x20;
            break;
        case 0x1e:
        {
            uint32 result = this->turn_result;
            if (result == 0)
                this->action = 0x20;
            else if (result == 1)
            {
                this->command_step = 0;
                this->action = 0xd;
            }
        }
        break;
    }
    if (this->command_changed != 0)
        this->action = 0x1c;
    else if ((this->flags & 8) != 0 && (sint8)this->action != 0)
    {
        this->action = 0x20;
        this->flags &= 0xfffffff7;
    }
}

bool ObjectSlot::ConstrainDebugMonster(SweepSphere &sphere)
{
    FUNCTION_MARKER(0x00003bb0, "G3L_39");
    const MonsterConfiguration &cfg = this->state.behavior.monster.behavior_settings;
    const MovementBounds *box = (const MovementBounds *)cfg.DebugLookupProperty("usebox__");
    return ClampMonsterBox(sphere, box);
}

uint32 CollisionState::TraceDebugMonsterSweep(SweepProjection &projection, const sint16 *previous, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003d34, "G3L_39");
    uint32 frame = guest_stack - 0x38;
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    return this->QueryLevel(0, 0, 0, projection, previous, world, 0x1c003e0, 1, frame);
}

void ObjectSlot::ResolveDebugMonsterHorizontal(uint32 radius, uint32 height, uint32 mode, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003d8c, "G3L_39");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x38;
    SweepProjection projection = {};
    SweepSphere &sphere = projection.sphere;
    MonsterState &monster = this->state.behavior.monster;
    sint16 previous[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = monster.after_motion.component[axis];
        sphere.center.component[axis] = actor.pose.pos.component[axis];
    }
    sphere.radius = (uint16)radius;
    sint16 raised_z = (sint16)(sphere.center.xyz.z + height);
    sphere.center.xyz.z = raised_z;
    previous[2] = (sint16)(previous[2] + height);
    uint32 result = 0;
    if (mode == 0)
        result = col_state.TraceDebugMonsterSweep(projection, previous, frame);
    else if (mode == 1)
        result = this->ConstrainDebugMonster(sphere);
    if (result != 0)
    {
        sint16 contact_dir[3] = {(sint16)(sphere.center.xyz.x - actor.pose.pos.xyz.x), (sint16)(sphere.center.xyz.y - actor.pose.pos.xyz.y), (sint16)(sphere.center.xyz.z - raised_z)};
        if (actor.pose.DebugMonsterFacesContact(contact_dir) != 0)
            monster.flags |= 0x10;
        actor.pose.pos.xyz.x = sphere.center.xyz.x;
        actor.pose.pos.xyz.y = sphere.center.xyz.y;
    }
}

void MonsterState::ResolveDebugSides(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003ebc, "G3L_39");
    uint32 frame = guest_stack - 0x28;
    if ((flags & 0x20) != 0)
    {
        slot.ResolveDebugMonsterHorizontal(100, (uint32)-200, 0, frame);
    }
    if ((flags & 0x1000) != 0)
    {
        slot.ResolveDebugMonsterHorizontal(250, 400, 1, frame);
    }
}

uint32 MonsterModel::DebugMotionDistance(uint32 kind, sint8 grp, sint8 index) const
{
    FUNCTION_MARKER(0x000075d0, "G3L_39");
    MonsterMotionSample motion;
    this->DebugLookupMotion((uint32)(sint8)kind, (uint32)grp, (uint32)index, motion);
    uint32 length = EstimateVectorLength(motion.translation);
    uint32 extra_motion_len = 0;
    if (kind == 5)
    {
        this->DebugLookupMotion((uint32)(sint8)kind, 0, 0, motion);
        extra_motion_len = EstimateVectorLength(motion.translation);
    }
    return (uint32)(sint16)(length + extra_motion_len);
}

void MonsterState::DebugChooseWanderAction(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00005bb0, "G3L_39");
    uint32 length = model->DebugMotionDistance(1, 0, 0);
    sint32 threshold = (sint16)(length + 100) - 400;
    if (threshold < 400)
        threshold = 400;
    sint32 choice = (sint8)(this->action - 1);
    switch (choice)
    {
        case 0:
        case 8:
        case 9:
            if ((sint32)snapshot.distances[2] < (sint16)threshold)
            {
                this->action = 0x1f;
                break;
            }
            this->action = (uint8)(model->DebugSelectTurn(1, (uint32)snapshot.angles[2]));
            break;
        case 0x1f:
            this->action = (uint8)(model->DebugSelectTurn(1, (uint32)snapshot.angles[2]));
            break;
        case 0xc:
        {
            sint32 count = (sint8)this->command_step;
            sint32 random = (sint32)game_random.Next();
            if (count > random % 3 + 1)
                this->action = 0x20;
        }
        break;
        case 0x1a:
            this->action = 0x20;
            break;
        case 0x1e:
        {
            uint32 result = this->turn_result;
            if (result == 0)
                this->action = 0x20;
            else if (result == 1)
            {
                this->command_step = 0;
                this->action = 0xd;
            }
        }
        break;
        case 0x1b:
            break;
        default:
        {
            PrintDiagnostic("dmiles - Error in UpdateWalkerWanderFSM\n");
        }
        break;
    }
    if (this->command_changed != 0)
        this->action = 0x1c;
    else if ((this->flags & 8) != 0 && (sint8)this->action != 0)
    {
        this->action = 0x20;
        this->flags &= 0xfffffff7;
    }
}

void MonsterState::ExtendPath(const MonsterPerception &snapshot, uint32 angle)
{
    FUNCTION_MARKER(0x00005e58, "G3L_65");
    uint16 direction[3];
    uint16 scaled[3];
    uint32 x = (uint16)snapshot.player.xyz.x;
    uint32 ox = (uint16)snapshot.origin.xyz.x;
    direction[0] = (uint16)(x - ox);
    uint32 y = (uint16)snapshot.player.xyz.y;
    uint32 oy = (uint16)snapshot.origin.xyz.y;
    direction[1] = (uint16)(y - oy);
    uint32 z = (uint16)snapshot.player.xyz.z;
    uint32 oz = (uint16)snapshot.origin.xyz.z;
    direction[2] = (uint16)(z - oz);
    ScaleVectorToLength(scaled, 1000, direction[0], direction[1], direction[2]);
    if ((sint16)angle != 0)
        RotateVectorXY(scaled, (uint32)(sint16)angle);
    x = direction[0];
    uint32 extension_x = scaled[0];
    uint32 extension_y = scaled[1];
    z = direction[2];
    uint32 extension_z = scaled[2];
    x += extension_x;
    y = direction[1];
    z += extension_z;
    y = (uint16)(y + extension_y);
    ox = (uint16)snapshot.origin.xyz.x;
    this->target.xyz.x = (sint16)(ox + x);
    oy = (uint16)snapshot.origin.xyz.y;
    this->target.xyz.y = (sint16)(oy + y);
    z = (uint16)z;
    oz = (uint16)snapshot.origin.xyz.z;
    this->target.xyz.z = (sint16)(oz + z);
}

void MonsterPlanarVelocity::Displacement(uint16 (&output)[3], uint32 time) const
{
    FUNCTION_MARKER(0x0000613c, "G3L_65");
    sint32 elapsed = (sint16)time;
    sint32 x = (sint8)speed_x;
    sint32 product_x = x * elapsed;
    sint32 y = (sint8)speed_y;
    sint32 product_y = y * elapsed;
    x = product_x >> 6;
    y = product_y >> 6;
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    output[0] = (uint16)x;
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    output[1] = (uint16)y;
    output[2] = 0;
}

void MonsterState::ComputeYawDisplacement(const MonsterPerception &snapshot, uint16 (&output)[3], uint32 time) const
{
    FUNCTION_MARKER(0x00006218, "G3L_65");
    const MonsterBearing bearing = this->SelectBearing(snapshot);
    const MonsterAnimation *clip = this->animation;
    sint32 divisor = MonsterAnimation::Checked(clip).turn_divisor;
    sint32 ratio = divisor == 0 ? 0 : 0x1000 / divisor;
    sint32 limit = (sint16)((sint16)ratio * (sint16)time / 40);
    sint32 target_angle = bearing.angle;
    sint32 candidate = -limit;
    if (candidate < target_angle)
        candidate = target_angle;
    if (candidate < limit)
        limit = candidate;
    output[0] = 0;
    output[1] = 0;
    output[2] = (uint16)limit;
}

MonsterBearing MonsterState::SelectBearing(const MonsterPerception &snapshot) const
{
    FUNCTION_MARKER(0x00006ad4, "G3L_65");
    return snapshot.BearingFor(*this);
}

void MonsterState::UpdateTarget(const ObjectRenderState &actor, MonsterPerception &snapshot) const
{
    FUNCTION_MARKER(0x00006bd8, "G3L_65");
    uint32 yaw = (uint32)actor.pose.angles.euler.z;
    snapshot.MeasureDistances(this->target.component);
    snapshot.MeasureAngles(yaw, this->target.component);
}

uint32 MonsterState::SampleStep(sint16 &time, MonsterMotionSample &motion, const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x0000700c, "G3L_65");
    const MonsterAnimation *clip = this->animation;
    uint32 scale = (uint32)this->phase_scale;
    uint32 result = MonsterAnimation::Checked(clip).AdvanceFrame(time, this->phase, scale);
    clip = this->animation;
    MonsterAnimation::Checked(clip).SampleMotion(40, motion);
    motion.ScaleTranslation(actor.pose.scale.component);
    sint32 x = (sint16)motion.translation[0];
    sint32 factor = this->displacement_scale;
    x = x * factor / 100;
    sint32 y = (sint16)motion.translation[1];
    motion.translation[0] = (uint16)((uint32)x);
    factor = this->displacement_scale;
    y = y * factor / 100;
    sint32 z = (sint16)motion.translation[2];
    motion.translation[1] = (uint16)((uint32)y);
    factor = this->displacement_scale;
    motion.translation[2] = (uint16)((uint32)(z * factor / 100));
    uint32 angle = (uint32)actor.pose.angles.euler.z;
    RotateVectorXY(motion.translation, angle);
    return result;
}

uint32 MonsterState::ApplyStep(MonsterPerception &snapshot, ObjectRenderState &actor, uint32 movement_mode)
{
    FUNCTION_MARKER(0x00007178, "G3L_65");
    if (this->animation == 0)
        return 1;
    MonsterMotionSample step;
    uint32 result = this->SampleStep(snapshot.remaining_time, step, actor);
    if (this->vertical_vel == 0)
        this->velocity.ApplyFriction(40);
    uint16 vel_displacement[3];
    this->velocity.Displacement(vel_displacement, 40);
    (void)snapshot.heading;
    uint16 yaw_displacement[3];
    this->ComputeYawDisplacement(snapshot, yaw_displacement, 40);
    if (this->vertical_vel != 0)
    {
        step.translation[0] = 0;
        step.translation[1] = 0;
        step.translation[2] = 0;
    }
    if (movement_mode != 1)
    {
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = step.translation[0];
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = step.translation[1];
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.x;
        delta = vel_displacement[0];
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = vel_displacement[1];
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.z;
        delta = vel_displacement[2];
        actor.pose.pos.xyz.z = (sint16)(position + delta);
    }
    uint32 heading = (uint16)actor.pose.angles.euler.z;
    uint32 rotation = step.rotation[2];
    heading += rotation;
    actor.pose.angles.euler.z = (sint16)heading;
    rotation = yaw_displacement[2];
    actor.pose.angles.euler.z = (sint16)(heading + rotation);
    return result;
}

void MonsterState::DebugExtendPath(const MonsterPerception &snapshot, uint32 angle)
{
    FUNCTION_MARKER(0x00006750, "G3L_39");
    uint16 direction[3];
    uint16 scaled[3];
    uint32 x = (uint16)snapshot.player.xyz.x;
    uint32 ox = (uint16)snapshot.origin.xyz.x;
    direction[0] = (uint16)(x - ox);
    uint32 y = (uint16)snapshot.player.xyz.y;
    uint32 oy = (uint16)snapshot.origin.xyz.y;
    direction[1] = (uint16)(y - oy);
    uint32 z = (uint16)snapshot.player.xyz.z;
    uint32 oz = (uint16)snapshot.origin.xyz.z;
    direction[2] = (uint16)(z - oz);
    ScaleVectorToLength(scaled, 1000, direction[0], direction[1], direction[2]);
    if ((sint16)angle != 0)
        RotateVectorXY(scaled, (uint32)(sint16)angle);
    x = direction[0];
    uint32 extension_x = scaled[0];
    uint32 extension_y = scaled[1];
    z = direction[2];
    uint32 extension_z = scaled[2];
    x += extension_x;
    y = direction[1];
    z += extension_z;
    y = (uint16)(y + extension_y);
    ox = (uint16)snapshot.origin.xyz.x;
    this->target.xyz.x = (sint16)(ox + x);
    oy = (uint16)snapshot.origin.xyz.y;
    this->target.xyz.y = (sint16)(oy + y);
    z = (uint16)z;
    oz = (uint16)snapshot.origin.xyz.z;
    this->target.xyz.z = (sint16)(oz + z);
}

void MonsterPlanarVelocity::DebugDisplacement(uint16 (&output)[3], uint32 time) const
{
    FUNCTION_MARKER(0x00006a34, "G3L_39");
    sint32 elapsed = (sint16)time;
    sint32 x = (sint8)speed_x;
    sint32 product_x = x * elapsed;
    sint32 y = (sint8)speed_y;
    sint32 product_y = y * elapsed;
    x = product_x >> 6;
    y = product_y >> 6;
    if (x < -32767)
        x = -32767;
    if (x > 32767)
        x = 32767;
    output[0] = (uint16)x;
    if (y < -32767)
        y = -32767;
    if (y > 32767)
        y = 32767;
    output[1] = (uint16)y;
    output[2] = 0;
}

void MonsterState::DebugComputeYawDisplacement(const MonsterPerception &snapshot, uint16 (&output)[3], uint32 time) const
{
    FUNCTION_MARKER(0x00006b10, "G3L_39");
    const MonsterBearing bearing = this->DebugSelectBearing(snapshot);
    const MonsterAnimation *clip = this->animation;
    sint32 divisor = MonsterAnimation::Checked(clip).turn_divisor;
    sint32 ratio = divisor == 0 ? 0 : 0x1000 / divisor;
    sint32 limit = (sint16)((sint16)ratio * (sint16)time / 40);
    sint32 target_angle = bearing.angle;
    sint32 candidate = -limit;
    if (candidate < target_angle)
        candidate = target_angle;
    if (candidate < limit)
        limit = candidate;
    output[0] = 0;
    output[1] = 0;
    output[2] = (uint16)limit;
}

MonsterBearing MonsterState::DebugSelectBearing(const MonsterPerception &snapshot) const
{
    FUNCTION_MARKER(0x00007420, "G3L_39");
    return snapshot.BearingFor(*this);
}

void MonsterState::DebugUpdateTarget(const ObjectRenderState &actor, MonsterPerception &snapshot) const
{
    FUNCTION_MARKER(0x00007524, "G3L_39");
    uint32 yaw = (uint32)actor.pose.angles.euler.z;
    snapshot.DebugMeasureDistances(this->target.component);
    snapshot.DebugMeasureAngles(yaw, this->target.component);
}

uint32 MonsterState::DebugSampleStep(sint16 &time, MonsterMotionSample &motion, const ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00007958, "G3L_39");
    const MonsterAnimation *clip = this->animation;
    uint32 scale = (uint32)this->phase_scale;
    uint32 result = MonsterAnimation::Checked(clip).DebugAdvanceFrame(time, this->phase, scale);
    clip = this->animation;
    MonsterAnimation::Checked(clip).DebugSampleMotion(40, motion);
    motion.DebugScaleTranslation(actor.pose.scale.component);
    sint32 x = (sint16)motion.translation[0];
    sint32 factor = this->displacement_scale;
    x = x * factor / 100;
    sint32 y = (sint16)motion.translation[1];
    motion.translation[0] = (uint16)((uint32)x);
    factor = this->displacement_scale;
    y = y * factor / 100;
    sint32 z = (sint16)motion.translation[2];
    motion.translation[1] = (uint16)((uint32)y);
    factor = this->displacement_scale;
    motion.translation[2] = (uint16)((uint32)(z * factor / 100));
    uint32 angle = (uint32)actor.pose.angles.euler.z;
    RotateVectorXY(motion.translation, angle);
    return result;
}

uint32 MonsterState::DebugApplyStep(MonsterPerception &snapshot, ObjectRenderState &actor, uint32 movement_mode)
{
    FUNCTION_MARKER(0x00007ac4, "G3L_39");
    if (this->animation == 0)
        return 1;
    MonsterMotionSample step;
    uint32 result = this->DebugSampleStep(snapshot.remaining_time, step, actor);
    if (this->vertical_vel == 0)
        this->velocity.DebugApplyFriction(40);
    uint16 vel_displacement[3];
    this->velocity.DebugDisplacement(vel_displacement, 40);
    (void)snapshot.heading;
    uint16 yaw_displacement[3];
    this->DebugComputeYawDisplacement(snapshot, yaw_displacement, 40);
    if (this->vertical_vel != 0)
    {
        step.translation[0] = 0;
        step.translation[1] = 0;
        step.translation[2] = 0;
    }
    if (movement_mode != 1)
    {
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = step.translation[0];
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = step.translation[1];
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.x;
        delta = vel_displacement[0];
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = vel_displacement[1];
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.z;
        delta = vel_displacement[2];
        actor.pose.pos.xyz.z = (sint16)(position + delta);
    }
    uint32 heading = (uint16)actor.pose.angles.euler.z;
    uint32 rotation = step.rotation[2];
    heading += rotation;
    actor.pose.angles.euler.z = (sint16)heading;
    rotation = yaw_displacement[2];
    actor.pose.angles.euler.z = (sint16)(heading + rotation);
    return result;
}
