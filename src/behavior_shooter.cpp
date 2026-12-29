#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "script_suspension.h"

uint32 ShooterState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_49");
    uint32 frame = guest_stack - 0x18;
    if (message == 0x7e1)
        return 1;
    if (message != 1 && message != 2 && message != 9 && message != 1000)
        return 0;
    ShooterState &shooter = ObjectSlot::Checked(event_slot).state.behavior.shooter;
    switch (message)
    {
        case 1:
            shooter.Initialize(event_slot);
            return 1;
        case 2:
            shooter.Update(event_slot, game, frame);
            return 1;
        case 9:
        {
            if (event_data.activation)
                shooter.Activate(event_slot, *event_data.activation);
            else if (event_data.value)
                shooter.Activate(event_slot, ScriptCommand<ShooterActivation>(event_data.value));
            return 1;
        }
        case 1000:
        {
            if (!event_data.shooter_aim)
                abort();
            event_data.shooter_aim->position = shooter.aim;
            event_data.shooter_aim->received = true;
            return 1;
        }
        default:
            return 0;
    }
}

void ShooterState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000000b4, "G3L_49");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        uint32 kind = (uint32)(sint32)(sint16)(command.kind - 0x37);
        if (kind >= 77)
            continue;
        switch (kind)
        {
            case 0:
            {
                sint32 size = (sint16)command.size;
                uint32 data = command.payload;
                this->boxes = data;
                this->box_count = (sint16)((uint32)(size / 12));
                break;
            }
            case 1:
            {
                uint32 radius = (uint32)command.parameters[0];
                this->radius_squared = radius * radius;
                break;
            }
            case 4:
            {
                sint32 scaled = (sint32)((uint32)command.parameters[0] << 12);
                this->tracking_scale = (sint16)((uint32)(scaled / 100) + 4096);
                break;
            }
            case 56:
                this->include_mask_2 = 1;
                break;
            case 57:
                this->n_damage = 1;
                break;
            case 58:
                this->include_mask_4 = 1;
                break;
            case 59:
                this->special_damage = 1;
                break;
            case 27:
            {
                uint32 data = command.payload;
                uint32 resource = level_res.FindByCommandName(data);
                sint32 size = (sint16)command.size;
                this->primary_effect = resource;
                if (size >= 9)
                {
                    data = command.payload;
                    resource = level_res.FindByCommandName(data + 8);
                    this->secondary_effect = resource;
                }
                break;
            }
            case 2:
            case 3:
            case 5:
            case 6:
            case 76:
            {
                sint16 value = command.parameters[0];
                if (kind == 2)
                    this->range = value;
                else if (kind == 3)
                    this->tracking_speed = value;
                else if (kind == 5)
                    this->spread = value;
                else if (kind == 6)
                    this->fire_interval = value;
                else
                    this->duration = value;
                break;
            }
            default:
                break;
        }
    }
}

void ShooterState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000002a4, "G3L_49");
    this->primary_effect = 0;
    this->secondary_effect = 0;
    this->range = 18000;
    this->tracking_speed = 60;
    this->tracking_scale = 0x1400;
    this->spread = 50;
    this->radius_squared = 0;
    this->linked_placement = 0;
    this->box_count = 0;
    this->fire_interval = 3;
    this->elapsed = 0;
    this->duration = 0;
    this->special_damage = 0;
    this->include_mask_4 = 0;
    this->n_damage = 0;
    this->include_mask_2 = 0;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    this->Configure(commands);
    commands = actor.custom_data;
    this->Configure(commands);
    uint32 interval = (uint16)this->fire_interval;
    this->fire_timer = (sint16)interval;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    this->inactive = 1;
    this->aim.xyz.x = (sint16)x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    this->aim.xyz.z = 0;
    this->aim.xyz.y = (sint16)y;
    LevelPlacement *placement = actor.placement;
    const PlacementGroup *list = LevelPlacement::Checked(placement).grp;
    if (list != 0)
    {
        const PlacementGroup &grp = *list;
        sint32 count = (sint32)grp.count;
        for (sint32 index = 0; index < count; ++index)
        {
            LevelPlacement *linked = grp.members[index];
            placement = actor.placement;
            if (linked != placement)
            {
                this->linked_placement = linked;
                for (uint32 axis = 0; axis != 3; ++axis)
                {
                    linked = grp.members[index];
                    ObjectSlot *parent = LevelPlacement::Checked(linked).object;
                    uint32 own = (uint16)actor.pose.pos.component[axis];
                    uint32 other = (uint16)ObjectSlot::Checked(parent).state.render.pose.pos.component[axis];
                    this->parent_offset.component[axis] = (sint16)(own - other);
                }
                break;
            }
        }
    }
    uint32 flags = actor.flags;
    actor.flags = flags | 0x800;
}

void ShooterState::Track()
{
    FUNCTION_MARKER(0x00000434, "G3L_49");
    sint16 displacement[3];
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 own = (uint16)this->aim.xyz.x;
    uint32 other = (uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.x;
    uint32 dx = other - own;
    displacement[0] = (sint16)dx;
    other = (uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.y;
    own = (uint16)this->aim.xyz.y;
    uint32 dy = other - own;
    displacement[1] = (sint16)dy;
    other = (uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    own = (uint16)this->aim.xyz.z;
    uint32 dz = other - own;
    displacement[2] = (sint16)dz;
    if (((dx | dy | dz) & 0xffff) == 0)
    {
        this->aim_step.xyz.z = 0;
        this->aim_step.xyz.y = 0;
        this->aim_step.xyz.x = 0;
        return;
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 delta = (uint32)displacement[axis];
        uint32 scale = (uint32)this->tracking_scale;
        uint32 product = delta * scale;
        uint32 base = (uint16)this->aim.component[axis];
        this->destination.component[axis] = (sint16)(base + (uint32)((sint32)product >> 12));
    }
    uint32 sqs = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 delta = (uint32)displacement[axis];
        sqs += delta * delta;
    }
    uint32 length = FixedSquareRoot(sqs, 0);
    uint32 last_step = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        sint32 delta = displacement[axis];
        uint32 speed = (uint32)this->tracking_speed;
        uint32 mag = delta < 0 ? 0u - (uint32)delta : (uint32)delta;
        sint32 numerator = (sint32)(mag * speed);
        uint32 step = length == 0 ? (numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)numerator / (sint32)length);
        if (axis == 2)
            last_step = step;
        else
            this->aim_step.component[axis] = (sint16)step;
    }
    sint32 step_x = this->aim_step.xyz.x;
    this->aim_step.xyz.z = (sint16)last_step;
    if (step_x == 0)
        this->aim.xyz.x = this->destination.xyz.x;
    if (this->aim_step.xyz.y == 0)
        this->aim.xyz.y = this->destination.xyz.y;
    if (this->aim_step.xyz.z == 0)
        this->aim.xyz.z = this->destination.xyz.z;
}

void ShooterState::Center(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000644, "G3L_49");
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 own = actor.pose.pos.xyz.x;
    sint32 other = ObjectSlot::Checked(player).state.render.ground_pos.xyz.x;
    this->aim.xyz.x = (sint16)((uint32)((own + other) >> 1));
    other = ObjectSlot::Checked(player).state.render.ground_pos.xyz.y;
    own = actor.pose.pos.xyz.y;
    this->aim.xyz.y = (sint16)((uint32)((own + other) >> 1));
    uint32 z = (uint16)ObjectSlot::Checked(player).state.render.ground_pos.xyz.z;
    this->aim.xyz.z = (sint16)z;
    this->Track();
}

uint32 ShooterState::Inside()
{
    FUNCTION_MARKER(0x000006a0, "G3L_49");
    sint32 count = this->box_count;
    if (count <= 0)
        return 0;
    sint32 x = this->aim.xyz.x;
    for (sint32 index = 0; index < count; ++index)
    {
        const MovementBounds &box = *MovementBounds::FromCommand(this->boxes + (uint32)index * 12);
        if (x < box.lower.xyz.x || box.upper.xyz.x < x)
            continue;
        sint32 y = this->aim.xyz.y;
        if (y < box.lower.xyz.y || box.upper.xyz.y < y)
            continue;
        sint32 z = this->aim.xyz.z;
        if (z < box.lower.xyz.z || box.upper.xyz.z < z)
            continue;
        return 1;
    }
    return 0;
}

void ShooterState::Effects(const sint16 *position)
{
    FUNCTION_MARKER(0x000008f8, "G3L_49");
    uint32 resource = this->primary_effect;
    if (resource != 0)
    {
        uint32 entry = level_res.Resource(resource)->ModelEntry(0);
        game_progress.effect_pool.SpawnPair(position, entry, 90);
    }
    resource = this->secondary_effect;
    if (resource != 0)
    {
        uint32 entry = level_res.Resource(resource)->ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(position, entry, 0xffffffff);
        if (effect != 0)
        {
            EffectState &effect_state = *effect;
            uint32 flags = effect_state.flags;
            EffectState *child = effect_state.links.NextEffect();
            effect_state.flags = flags | 0x8000;
            if (child != 0)
            {
                flags = child->flags;
                child->flags = flags | 0x8000;
            }
        }
    }
}

void CollisionQuery::DeliverShooterImpact(PackedObjectIdentity shooter, GameProgress *game, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x0000077c, "G3L_49");
    uint32 frame = guest_stack - 0x68;
    ContactPacket outgoing = {};
    ObjectSlot *recipient_slot = this->target;
    if (recipient_slot == 0)
        return;
    ObjectEventHandler callback = recipient_slot->state.render.event_handler;
    if (callback.Empty())
        return;
    outgoing.flags = 0;
    uint32 impact_kind = (uint16)this->kind;
    outgoing.other_kind = 4;
    outgoing.kind = (sint16)impact_kind;
    uint32 data = this->primitive;
    outgoing.other_prim = 0;
    outgoing.primitive = data;
    recipient_slot = this->target;
    outgoing.other = shooter;
    outgoing.recipient = ContactParticipant::From(recipient_slot);
    memcpy(&outgoing.point, this->local_point.component, sizeof(this->local_point.component));
    outgoing.projected.vz = 0;
    outgoing.projected.vy = 0;
    outgoing.projected.vx = 0;
    outgoing.delta.vz = 0;
    outgoing.delta.vy = 0;
    outgoing.delta.vx = 0;
    recipient_slot = this->target;
    ContactDelivery delivery(*recipient_slot, outgoing);
    recipient_slot = this->target;
    callback.Invoke(recipient_slot, &game_progress, 3, outgoing, frame);
    uint32 col_type = ContactPacket::PrimitiveClass(outgoing.kind, outgoing.primitive, 0);
    if (col_type == 9 || col_type - 3u < 3)
    {
        const DamagePacket damage_packet = {
            1, {0, 0, 0},
             0, 0
        };
        recipient_slot = this->target;
        callback = recipient_slot->state.render.event_handler;
        if (!callback.Empty())
            callback.Invoke(recipient_slot, game, 8, StateEventPayload(damage_packet, outgoing), frame);
    }
}

void ShooterState::Update(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000009a4, "G3L_49");
    ContactParticipant shooter = ContactParticipant::From(event_slot);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x88;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    LevelPlacement *linked = this->linked_placement;
    if (linked != 0)
    {
        if ((LevelPlacement::Checked(linked).flags & 0x10) != 0)
        {
            ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
            return;
        }
        ObjectSlot *parent = LevelPlacement::Checked(linked).object;
        if (parent != 0)
        {
            for (uint32 axis = 0; axis != 3; ++axis)
            {
                uint32 position = (uint16)parent->state.render.pose.pos.component[axis];
                uint32 offset = (uint16)this->parent_offset.component[axis];
                actor.pose.pos.component[axis] = (sint16)(position + offset);
            }
        }
    }
    if (this->inactive != 0)
        return;
    if (this->radius_squared != 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 own = (uint16)actor.pose.pos.xyz.x;
        uint32 other = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
        uint32 dx = other - own;
        uint32 x = (uint32)(sint32)(sint16)dx;
        uint32 square_x = x * x;
        other = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
        own = (uint16)actor.pose.pos.xyz.y;
        uint32 dy = other - own;
        uint32 y = (uint32)(sint32)(sint16)dy;
        uint32 square_y = y * y;
        sint32 radius = (sint32)this->radius_squared;
        if ((sint32)(square_x + square_y) >= radius)
        {
            this->inactive = 1;
            return;
        }
    }
    if (this->duration > 0)
    {
        uint32 old_timer = (uint16)this->elapsed;
        this->elapsed = (sint16)(old_timer + 1);
        sint32 cur_duration = this->duration;
        if ((sint16)old_timer >= cur_duration)
        {
            this->inactive = 1;
            return;
        }
    }
    uint32 aligned = 0xffffffff;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 target = (uint32)this->destination.component[axis];
        uint32 step = (uint32)this->aim_step.component[axis];
        aligned &= StepToward(this->aim.component[axis], target, step);
    }
    if (aligned != 0)
        this->Track();
    uint32 timer = (uint16)this->fire_timer - 1;
    this->fire_timer = (sint16)timer;
    if ((sint16)timer > 0)
        return;
    uint32 interval = (uint16)this->fire_interval;
    this->fire_timer = (sint16)interval;
    if (this->Inside() != 0)
        return;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 position = (uint16)actor.pose.pos.component[axis];
        ray_origin[axis] = (sint16)(position);
    }
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 target = (uint16)this->aim.component[axis];
        uint32 position = (uint16)actor.pose.pos.component[axis];
        ray_end[axis] = (sint16)(target - position);
    }
    uint32 cur_spread = (uint16)this->spread;
    sint32 divisor = (sint32)(cur_spread << 17) >> 16;
    for (uint32 axis = 0; axis != 2; ++axis)
    {
        uint32 random = game_random.Next();
        uint32 remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % divisor);
        cur_spread = (uint16)this->spread;
        uint32 delta = (uint16)ray_end[axis];
        ray_end[axis] = (sint16)(delta + remainder - cur_spread);
    }
    uint32 random = game_random.Next();
    uint32 remainder = divisor == 0 ? random : (uint32)((sint64)(sint32)random % divisor);
    uint32 x = (uint32)ray_end[0];
    uint32 square_x = x * x;
    uint32 y = (uint32)ray_end[1];
    uint32 square_y = y * y;
    uint32 z_half = (uint16)ray_end[2];
    cur_spread = (uint16)this->spread;
    uint32 z = (uint32)(sint32)(sint16)(z_half + remainder - cur_spread);
    ray_end[2] = (sint16)(z_half + remainder - cur_spread);
    uint32 length = FixedSquareRoot(square_x + square_y + z * z, 0);
    uint32 components[3];
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 delta = (uint32)ray_end[axis];
        if (axis != 0)
            ray_end[axis - 1] = (sint16)components[axis - 1];
        uint32 distance = (uint32)this->range;
        sint32 numerator = (sint32)(delta * distance);
        components[axis] = length == 0 ? (numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)numerator / (sint32)length);
    }
    ray_end[2] = (sint16)(components[2]);
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    ray_end[0] = (sint16)(components[0] + position);
    position = (uint16)actor.pose.pos.xyz.y;
    ray_end[1] = (sint16)(components[1] + position);
    position = (uint16)actor.pose.pos.xyz.z;
    query.origin = ray_origin;
    query.point = ray_end;
    query.kind = 0;
    query.source = event_slot;
    query.flags = 0x11;
    ray_end[2] = (sint16)(components[2] + position);
    if (this->include_mask_2 != 0)
        query.flags = 0x13;
    if (this->include_mask_4 != 0)
    {
        uint32 flags = query.flags;
        query.flags = flags | 4;
    }
    linked = this->linked_placement;
    ObjectSlot *parent = linked ? linked->object : 0;
    if (parent != 0)
    {
        uint32 flags = parent->state.render.event_flags;
        SegmentMasks &masks = parent->state.behavior.masked.masks;
        SegmentMasks saved = masks;
        parent->state.render.event_flags = flags | 0x20000000;
        col_state.QueryObjectBuckets(query, game, frame);
        if ((flags & 0x20000000) == 0)
        {
            uint32 fresh = parent->state.render.event_flags;
            parent->state.render.event_flags = fresh & 0xdfffffff;
        }
        masks = saved;
    }
    else
        col_state.QueryObjectBuckets(query, game, frame);
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint16 nearest[3];
    CollisionState::NearestPointOnSegment(nearest, ray_origin, ray_end, ObjectSlot::Checked(player).state.render.pose.pos.component);
    uint32 sqs = 0;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        player = game_progress.level_bindings.player;
        uint32 projected = nearest[axis];
        uint32 coord = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[axis];
        uint32 delta = projected - coord;
        uint32 signed_delta = (uint32)(sint32)(sint16)delta;
        sqs += signed_delta * signed_delta;
        nearest[axis] = (uint16)delta;
    }
    if ((sint32)sqs < 10001)
        player_lifecycle.ReceiveHit(event_slot, game, frame);
    uint32 special = 0;
    if (query.target != 0)
    {
        uint32 resource = query.target->state.render.resource;
        special = level_res.Resource(resource)->flags & 1;
    }
    sint32 damage = special != 0 ? this->special_damage : this->n_damage;
    uint32 kind = query.kind;
    if (kind >= 6)
        return;
    switch (kind)
    {
        case 3:
            this->Effects(ray_end);
            return;
        case 1:
        case 2:
        case 5:
            this->Effects(ray_end);
            if (damage != 0)
                query.DeliverShooterImpact(shooter, game, frame);
            return;
        case 0:
        case 4:
            return;
        default:
            return;
    }
}

void ShooterState::Activate(ObjectSlot *event_slot, const ShooterActivation &request)
{
    FUNCTION_MARKER(0x00000f90, "G3L_49");
    sint32 command = request.command;
    if (command == 0)
    {
        this->inactive = 1;
        return;
    }
    if (command != -1 && command != 1)
        return;
    uint32 mode = this->inactive;
    if (command == -1 && mode == 0)
    {
        this->inactive = 1;
        return;
    }
    if (mode != 0)
    {
        this->inactive = 0;
        if (request.aim_mode == 0)
        {
            this->Track();
            this->elapsed = 0;
            return;
        }
    }
    else if (request.aim_mode < 2)
        return;
    this->Center(event_slot);
    this->elapsed = 0;
}
