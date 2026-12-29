#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ChunkState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_67");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.chunk.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.chunk.Update(event_slot, frame);
            return 1;
        default:
            return 0;
    }
}

void ChunkState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000005c, "G3L_67");
    uint16 initial_vel[4] = {0};
    sint32 random = (sint32)game_random.Next();
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.pose.angles.euler.x = (sint16)((uint32)(random % 4095));
    random = (sint32)game_random.Next();
    actor.pose.angles.euler.y = (sint16)((uint32)(random % 4095));
    random = (sint32)game_random.Next();
    actor.pose.angles.euler.z = (sint16)((uint32)(random % 4095));
    uint32 life = (game_random.Next() & 15) + 5;
    this->lifetime = (sint16)(life);
    this->effect_lifetime = 10;
    this->spread = 0x403;
    this->speed = 100;
    this->effect_gravity = 0;
    this->effect_interval = 0;
    this->gravity = 9;
    uint32 commands = actor.private_data;
    if (commands != 0)
        Configure(event_slot, commands);
    initial_vel[1] = (uint16)((uint16)this->speed);
    random = (sint32)game_random.Next();
    uint32 spread_bits = (uint16)this->spread;
    sint32 spread_angle = (sint16)spread_bits;
    uint32 remainder;
    if (spread_angle == 0)
        remainder = (uint32)random;
    else if (random == (-2147483647 - 1) && spread_angle == -1)
        remainder = 0;
    else
        remainder = (uint32)(random % spread_angle);
    uint16 random_tilt = (uint16)(remainder - (uint32)(spread_angle / 2));
    random = (sint32)game_random.Next();
    uint16 random_yaw = (uint16)(random % 4095);
    if ((this->flags & 1) != 0)
    {
        RotateVectorYZ(initial_vel, (uint32)(sint16)random_tilt);
        RotateVectorXZ(initial_vel, (uint32)(sint16)random_yaw);
        uint16 direction[3];
        const sint16 *target = player_lifecycle.default_slot.state.render.pose.pos.component;
        const sint16 *origin = actor.pose.pos.component;
        ComputeDirectionAngles(direction, target[0] - origin[0], target[1] - origin[1], target[2] - origin[2]);
        RotateVectorYZ(initial_vel, (uint32)(sint16)direction[0]);
        RotateVectorXY(initial_vel, (uint32)(sint16)direction[2]);
    }
    else
    {
        uint32 angle = (uint32)(sint32)(sint16)(random_tilt + 0x400);
        RotateVectorYZ(initial_vel, angle);
        RotateVectorXY(initial_vel, (uint32)(sint16)random_yaw);
    }
    sint32 gravity_mag = this->gravity;
    if (gravity_mag < 0)
        gravity_mag = -gravity_mag;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        this->velocity.component[axis] = (sint16)initial_vel[axis];
    }
    this->velocity.xyz.aux = 0;
    this->acceleration.xyz.x = 0;
    this->acceleration.xyz.y = 0;
    this->acceleration.xyz.z = (sint16)(0u - (uint32)gravity_mag);
    this->acceleration.xyz.aux = 0;
    if ((this->flags & 4) != 0)
    {
        sint32 scale_x = actor.pose.scale.xyz.x;
        if (scale_x < 0)
            scale_x += 7;
        sint32 scale_y = actor.pose.scale.xyz.y;
        actor.pose.scale.xyz.x = (sint16)((uint32)(scale_x >> 3));
        if (scale_y < 0)
            scale_y += 7;
        sint32 scale_z = actor.pose.scale.xyz.z;
        actor.pose.scale.xyz.y = (sint16)((uint32)(scale_y >> 3));
        if (scale_z < 0)
            scale_z += 7;
        actor.pose.scale.xyz.z = (sint16)((uint32)(scale_z >> 3));
        this->growth = 0x80;
    }
}

void ChunkState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000034c, "G3L_67");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x18;
    sint32 life = this->lifetime;
    uint32 next_lifetime = (uint16)this->lifetime - 1;
    if (life <= 0)
    {
        ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
        return;
    }
    uint32 options = this->flags;
    this->lifetime = (sint16)(next_lifetime);
    if ((options & 4) != 0)
    {
        sint32 scale = actor.pose.scale.xyz.x;
        sint32 increment = this->growth;
        uint32 inc_bits = (uint16)this->growth;
        bool overflow = scale + increment > 32767;
        uint32 scale_bits = (uint16)actor.pose.scale.xyz.x;
        if (!overflow)
        {
            actor.pose.scale.xyz.x = (sint16)(scale_bits + inc_bits);
            scale_bits = (uint16)actor.pose.scale.xyz.y;
            inc_bits = (uint16)this->growth;
            actor.pose.scale.xyz.y = (sint16)(scale_bits + inc_bits);
            scale_bits = (uint16)actor.pose.scale.xyz.z;
            inc_bits = (uint16)this->growth;
            actor.pose.scale.xyz.z = (sint16)(scale_bits + inc_bits);
        }
    }
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 dx = (uint16)this->velocity.xyz.x;
    actor.pose.pos.xyz.x = (sint16)(x + dx);
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 dy = (uint16)this->velocity.xyz.y;
    actor.pose.pos.xyz.y = (sint16)(y + dy);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 dz = (uint16)this->velocity.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + dz);
    dx = (uint16)this->velocity.xyz.x;
    uint32 ax = (uint16)this->acceleration.xyz.x;
    uint32 ay = (uint16)this->acceleration.xyz.y;
    uint32 az = (uint16)this->acceleration.xyz.z;
    this->velocity.xyz.x = (sint16)(dx + ax);
    dy = (uint16)this->velocity.xyz.y;
    dz = (uint16)this->velocity.xyz.z;
    this->velocity.xyz.y = (sint16)(dy + ay);
    this->velocity.xyz.z = (sint16)(dz + az);
    x = (uint16)actor.pose.angles.euler.x;
    dx = (uint16)this->angular_vel.xyz.x;
    actor.pose.angles.euler.x = (sint16)(x + dx);
    y = (uint16)actor.pose.angles.euler.y;
    dy = (uint16)this->angular_vel.xyz.y;
    actor.pose.angles.euler.y = (sint16)(y + dy);
    z = (uint16)actor.pose.angles.euler.z;
    dz = (uint16)this->angular_vel.xyz.z;
    actor.pose.angles.euler.z = (sint16)(z + dz);
    if ((this->flags & 2) != 0)
    {
        sint32 height = actor.pose.pos.xyz.z;
        sint32 floor_height = this->floor;
        uint32 floor_bits = (uint16)this->floor;
        if (height < floor_height)
        {
            actor.pose.pos.xyz.z = (sint16)floor_bits;
            this->lifetime = 0;
        }
    }
    uint32 resource = this->effect_res;
    if (resource == 0)
        return;
    if (this->effect_counter == 0)
    {
        uint32 effect_duration = (uint32)this->effect_lifetime;
        uint32 model = level_res.Resource(resource)->ModelEntry(0);
        EffectState *effect = game_progress.effect_pool.SpawnPair(actor.pose.pos.component, model, effect_duration);
        if (effect != 0)
        {
            uint32 effect_vel = (uint32)this->effect_gravity;
            if (effect_vel != 0)
                EffectPool::SetPairAcceleration(effect, 0, 0, effect_vel, effect->links.address);
        }
    }
    sint32 interval = this->effect_interval;
    if (interval != 0)
    {
        sint32 counter = this->effect_counter;
        this->effect_counter = (sint16)((uint32)((counter + 1) % interval));
    }
}

void ChunkState::Finish(void)
{
    FUNCTION_MARKER(0x0000055c, "G3L_67");
    // original body contains only JR RA and its NOP delay slot
}

void ChunkState::Configure(ObjectSlot *event_slot, uint32 commands)
{
    FUNCTION_MARKER(0x00000564, "G3L_67");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    if (commands == 0)
        return;
    uint32 cursor = commands;
    for (;;)
    {
        const LevelPropertyKey &key = ScriptCommand<LevelPropertyKey>(cursor);
        if (key.IsEnd())
            return;
        static const uint8 chunk_commands[14][9] = {
            "val_scal",
            "velocity",
            "accl____",
            "typename",
            "val_life",
            "val_flor",
            "cmd_scal",
            "cmd_shap",
            "val_sprd",
            "val_fgrv",
            "val_btwn",
            "val_flif",
            "val_yrot",
            "val_zrot",
        };
        uint32 command_words = 2;
        bool recognized = false;
        for (uint32 kind = 0; kind != 14; ++kind)
        {
            if (!key.Matches(chunk_commands[kind]))
                continue;
            recognized = true;
            switch (kind)
            {
                case 0:
                {
                    sint32 scale = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    if (scale < 13)
                        scale = 13;
                    else if (scale >= 800)
                        scale = 800;
                    uint32 fixed_scale = (uint32)((scale * 4096) / 100);
                    ++command_words;
                    actor.pose.scale.xyz.z = (sint16)fixed_scale;
                    actor.pose.scale.xyz.y = (sint16)fixed_scale;
                    actor.pose.scale.xyz.x = (sint16)fixed_scale;
                    break;
                }
                case 1:
                    ++command_words;
                    this->speed = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 2:
                    ++command_words;
                    this->gravity = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 3:
                {
                    effect_res = level_res.FindByOptionalName(cursor + (uint32)sizeof(LevelPropertyKey));
                    command_words += 2;
                    break;
                }
                case 4:
                    ++command_words;
                    this->lifetime = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 5:
                {
                    ++command_words;
                    uint32 options = this->flags;
                    uint32 floor_height = (uint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    options |= 2;
                    this->floor = (sint16)(floor_height);
                    this->flags = options;
                    break;
                }
                case 6:
                    this->flags = this->flags | 4;
                    break;
                case 7:
                    this->flags = this->flags | 1;
                    break;
                case 8:
                {
                    sint32 spread_angle = (sint32)ScriptCommand<LevelValueProperty>(cursor).value;
                    if (spread_angle <= 0)
                        spread_angle = 1;
                    if (spread_angle >= 361)
                        spread_angle = 360;
                    ++command_words;
                    this->spread = (sint16)((uint32)((spread_angle * 4096) / 360));
                    break;
                }
                case 9:
                {
                    uint32 effect_vel = ScriptCommand<LevelValueProperty>(cursor).value;
                    ++command_words;
                    if ((sint32)effect_vel < 0)
                        effect_vel = 0 - effect_vel;
                    this->effect_gravity = (sint16)(0 - effect_vel);
                    break;
                }
                case 10:
                    ++command_words;
                    this->effect_interval = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 11:
                    ++command_words;
                    this->effect_lifetime = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 12:
                    ++command_words;
                    this->angular_vel.xyz.y = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
                case 13:
                    ++command_words;
                    this->angular_vel.xyz.z = (sint16)ScriptCommand<LevelValueProperty>(cursor).value;
                    break;
            }
            break;
        }
        if (recognized)
        {
            cursor += (uint32)((sint32)(command_words << 16) >> 14);
        }
        else
        {
            uint32 skipped = LevelPropertyKey::SkipCommand(cursor);
            if (skipped == 0)
                return;
        }
    }
}

uint32 FragmentState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.fragment.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.fragment.Update(event_slot, frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).state.behavior.fragment.Collide(event_slot, frame);
            return 1;
        default:
            return 0;
    }
}

void FragmentState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000088, "G3L_45");
    uint32 parent_model = 0;
    uint32 parent_idx = 0;
    uint32 lighting_idx = 0;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 index = (uint32)actor.model_idx;
    uint32 own_model = level_res.Resource(resource)->ModelEntry(index);
    ObjectSlot *parent = actor.parent;
    uint32 flags = actor.flags;
    uint32 parent_res = ObjectSlot::Checked(parent).state.render.resource;
    bool same = resource == parent_res;
    actor.flags = flags | 0x800;
    if (same)
    {
        parent = actor.parent;
        parent_idx = ObjectSlot::Checked(parent).state.behavior.fragment.src_idx;
        parent_res = ObjectSlot::Checked(parent).state.behavior.fragment.src_res;
        parent_model = ObjectSlot::Checked(parent).state.behavior.fragment.src_model;
        lighting_idx = ObjectSlot::Checked(parent).state.behavior.fragment.light_idx;
    }
    else
    {
        parent = actor.parent;
        parent_res = ObjectSlot::Checked(parent).state.render.resource;
        if (parent_res != 0)
        {
            parent_idx = (uint32)ObjectSlot::Checked(parent).state.render.model_idx;
            lighting_idx = (uint32)ObjectSlot::Checked(parent).state.render.light_idx;
            parent_model = level_res.Resource(parent_res)->ModelEntry(parent_idx);
        }
    }
    if (parent_model == 0 || level_res.Model(parent_model).face_count == 0)
        return;
    flags = actor.render_flags;
    event_slot->SetDrawHandler(FragmentState::Render);
    actor.render_flags = flags | 0x400;
    uint32 random = game_random.Next();
    resource = actor.resource;
    sint32 count = (sint16)level_res.Resource(resource)->model_count;
    uint32 remainder = count == 0 ? random : (uint32)((sint64)(sint32)random % count);
    actor.model_idx = (sint16)remainder;
    this->lifetime = 0x80;
    this->can_split = same ? 0 : 1;
    this->src_idx = parent_idx;
    this->src_res = parent_res;
    this->src_model = parent_model;
    random = game_random.Next();
    count = level_res.Model(parent_model).face_count;
    remainder = count == 0 ? random : (uint32)((sint64)(sint32)random % count);
    this->light_idx = lighting_idx;
    this->first_material = remainder;
    sint32 scale;
    if (same)
    {
        parent = actor.parent;
        uint32 half = (uint16)ObjectSlot::Checked(parent).state.render.pose.scale.xyz.x;
        scale = (sint16)half / 2;
    }
    else
    {
        parent = actor.parent;
        uint32 model_radius = (uint32)level_res.Model(parent_model).radius;
        uint32 parent_scale = (uint32)ObjectSlot::Checked(parent).state.render.pose.scale.xyz.x;
        sint32 product = (sint32)(parent_scale * model_radius);
        sint32 quarter = (product / 4096) / 4;
        uint32 numerator = (uint32)quarter << 12;
        parent_res = ObjectSlot::Checked(parent).state.render.resource;
        sint32 divisor = level_res.Model(own_model).radius;
        uint32 res_flags = level_res.ModelResource(parent_res).render_flags;
        uint32 quotient = divisor == 0 ? ((sint32)numerator < 0 ? 1u : 0xffffffffu) : (uint32)((sint64)(sint32)numerator / divisor);
        scale = (sint32)quotient;
        if ((res_flags & 0x2000) != 0)
        {
            if ((res_flags & 0x1000) != 0)
                scale = (sint32)((sint64)scale / 2);
            else
                scale = (sint32)(quotient * 3) / 4;
        }
        else if ((res_flags & 0x1000) != 0)
            scale /= 4;
        if (scale < 0x100)
            scale = 0x100;
    }
    if (scale > 20000)
        scale = 20000;
    actor.pose.scale.xyz.x = (sint16)((uint32)scale);
    actor.pose.scale.xyz.y = (sint16)((uint32)scale);
    actor.pose.scale.xyz.z = (sint16)((uint32)scale);
    this->spin[0] = 0x80;
    random = game_random.Next();
    this->spin[1] = (uint32)((sint64)(sint32)random % 256);
    this->gravity = (uint32)-10;
    if (same)
        ScatterSecondary(event_slot);
    else
        ScatterPrimary(event_slot);
}

void FragmentState::ScatterPrimary(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000344, "G3L_45");
    sint32 random = (sint32)game_random.Next();
    uint32 speed = (uint32)(random % 32 + 12);
    random = (sint32)game_random.Next();
    uint32 heading = (uint32)(random % 4096);
    uint32 angle = (uint32)(sint32)(sint16)heading;
    uint32 cosine = FixedCosine(angle);
    sint16 components[3];
    components[0] = (sint16)cosine;
    uint32 sine = FixedSine(angle);
    components[1] = (sint16)sine;
    random = (sint32)game_random.Next();
    components[2] = (sint16)(random % 4096);
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.pose.angles.euler.x = (sint16)heading;
    uint32 yaw = (uint16)components[2];
    actor.pose.angles.euler.z = (sint16)yaw;
    for (uint32 axis = 0; axis != 3; ++axis)
    {
        uint32 model = this->src_model;
        uint32 direction = (uint32)components[axis];
        uint32 radius = (uint32)level_res.Model(model).radius;
        uint32 product = direction * radius;
        uint32 position = (uint16)actor.pose.pos.component[axis];
        actor.pose.pos.component[axis] = (sint16)(position + (uint32)((sint32)product >> (axis == 2 ? 15 : 14)));
    }
    uint32 direction = (uint32)components[0];
    uint32 product = direction * (uint32)(sint32)(sint16)speed;
    this->velocity[0] = (uint32)((sint32)product >> 12);
    direction = (uint32)components[1];
    product = direction * (uint32)(sint32)(sint16)speed;
    this->velocity[1] = (uint32)((sint32)product >> 12);
    random = (sint32)game_random.Next();
    this->velocity[2] = (uint32)(random % 64 + 64);
}

void FragmentState::ScatterSecondary(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000004f4, "G3L_45");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 index = (uint32)actor.model_idx;
    uint32 model = level_res.Resource(resource)->ModelEntry(index);
    sint32 random = (sint32)game_random.Next();
    uint32 speed = (uint32)(random % 12 + 4);
    random = (sint32)game_random.Next();
    uint32 heading = (uint32)(random % 4096);
    uint32 angle = (uint32)(sint32)(sint16)heading;
    uint32 cosine = FixedCosine(angle);
    sint16 components[2];
    components[0] = (sint16)cosine;
    uint32 sine = FixedSine(angle);
    components[1] = (sint16)sine;
    actor.pose.angles.euler.x = (sint16)heading;
    for (uint32 axis = 0; axis != 2; ++axis)
    {
        uint32 direction = (uint32)components[axis];
        uint32 radius = (uint32)level_res.Model(model).radius;
        uint32 product = direction * radius;
        uint32 position = (uint16)actor.pose.pos.component[axis];
        actor.pose.pos.component[axis] = (sint16)(position + (uint32)((sint32)product >> 14));
    }
    random = (sint32)game_random.Next();
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(position + 16 + (uint32)(random % 64));
    uint32 direction = (uint32)components[0];
    uint32 product = direction * (uint32)(sint32)(sint16)speed;
    this->velocity[0] = (uint32)((sint32)product >> 12);
    direction = (uint32)components[1];
    product = direction * (uint32)(sint32)(sint16)speed;
    this->velocity[1] = (uint32)((sint32)product >> 12);
    random = (sint32)game_random.Next();
    this->velocity[2] = (uint32)(random % 32 + 52);
}

void FragmentState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000006a4, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    uint32 remaining_life = this->lifetime - 1;
    this->lifetime = remaining_life;
    if ((sint32)remaining_life <= 0)
    {
        ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
        return;
    }
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 angle_x = (uint32)actor.pose.angles.euler.x;
    uint32 speed_x = this->spin[0];
    uint32 vx = (uint16)this->velocity[0];
    uint32 vy = (uint16)this->velocity[1];
    uint32 turn_x = angle_x + speed_x;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    actor.pose.pos.xyz.x = (sint16)(x + vx);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    uint32 vz = (uint16)this->velocity[2];
    actor.pose.pos.xyz.y = (sint16)(y + vy);
    uint32 vel_z = this->velocity[2];
    uint32 gravity_step = this->gravity;
    actor.pose.pos.xyz.z = (sint16)(z + vz);
    this->velocity[2] = vel_z + gravity_step;
    uint32 angle_y = (uint32)actor.pose.angles.euler.y;
    uint32 speed_y = this->spin[1];
    actor.pose.angles.euler.x = (sint16)((uint32)((sint32)turn_x % 4096));
    actor.pose.angles.euler.y = (sint16)((uint32)((sint32)(angle_y + speed_y) % 4096));
}

void FragmentState::Destroy(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000778, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = actor.render_flags;
    actor.render_flags = flags & ~0x400u;
    ObjectSlot::Checked(event_slot).StartDestruction(0, 0, frame);
}

void FragmentState::Split(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000007ac, "G3L_45");
    uint32 frame = guest_stack - 0x20;
    sint32 random = (sint32)game_random.Next();
    for (sint32 remaining = random % 2; remaining != -1; --remaining)
    {
        uint32 resource = ObjectSlot::Checked(event_slot).state.render.resource;
        ObjectPool::SpawnResourceObject(event_slot, resource, frame);
    }
}

void FragmentState::Collide(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000818, "G3L_45");
    uint32 frame = guest_stack - 0x18;
    if (this->can_split != 0 && ObjectSlot::Checked(event_slot).state.render.pose.scale.xyz.x > 0x800)
        Split(event_slot, frame);
    Destroy(event_slot, frame);
}

uint32 FragmentState::Render(const MATRIX &scene, ObjectSlot &owner, uint32 page, uint32 incoming_order_table, uint32)
{
    FUNCTION_MARKER(0x0000086c, "G3L_45");
    PacketPage &packets = game_progress.frame_buffers.Page(page);
    const ObjectRenderState &actor = owner.state.render;
    const FragmentState &state = owner.state.behavior.fragment;
    SegmentMatrixSlot bone = actor.matrices;
    uint32 model_address = level_res.Resource(actor.resource)->ModelEntry((uint32)actor.model_idx);
    if (bone.Empty())
        return 0;
    const LevelModel &model = level_res.Model(model_address);
    uint32 faces = (uint32)model.face_count;
    uint32 end = packets.end;
    uint32 output = packets.next;
    if (output + faces * 48 >= end)
        return 0;
    sint32 segs = model.seg_count;
    if (segs <= 0)
        return 0;
    uint32 seg_offset = 0;
    uint32 seg_idx = 0;
    do
    {
        const ModelSegment &seg = level_res.Segment(model.segs + seg_offset);
        if (seg.last_face != -1)
        {
            MATRIX *bone_matrix = game_progress.frame_buffers.MatrixSpan(bone);
            ObjectLighting &light = game_progress.level_bindings.Level().Lighting().Row(state.light_idx);
            MATRIX light_matrix;
            MulMatrix0(&light.direction, bone_matrix, &light_matrix);
            sint32 divisor = actor.pose.scale.xyz.x;
            uint32 scale = divisor == 0 ? 0xffffffff : (uint32)(0x1000000 / divisor);
            uint32 scales[3];
            scales[2] = scale;
            scales[1] = scale;
            scales[0] = scale;
            ScaleRotationColumns(light_matrix, scales);
            SetLightMatrix(&light_matrix);
            SetColorMatrix(&light.color);
            MATRIX view_matrix;
            ComposeModelView(scene, *bone_matrix, view_matrix);
            SetMatrixScaleFlag(view_matrix, 0);
            SetRotMatrix(&view_matrix);
            SetTransMatrix(&view_matrix);
            output = state.RenderFaces(seg, packets, model, incoming_order_table);
            packets.next = output;
        }
        seg_offset += 0x18;
        segs = model.seg_count;
        ++seg_idx;
        bone = bone.Advance(1);
    } while ((sint32)seg_idx < segs);
    return 0;
}

uint32 FragmentState::RenderFaces(const ModelSegment &seg, PacketPage &packets, const LevelModel &model, uint32 incoming_order_table) const
{
    FUNCTION_MARKER(0x00000b90, "G3L_45");
    uint32 output = packets.next;
    uint32 first_index = (uint32)seg.first_face;
    uint32 last_index = (uint32)seg.last_face;
    uint32 material_idx = this->first_material;
    uint32 ordering_table = incoming_order_table;
    if (last_index < first_index)
        return output;
    if (model.face_count <= 0 || last_index >= (uint32)model.face_count)
        abort();
    const ModelFace *faces = level_res.Faces(model.faces, model.face_count);
    const ModelFace *face = faces + first_index;
    const ModelFace *last = faces + last_index;
    const ModelVertex *vertices = level_res.Vertices(model.vertices, model.vertex_count);
    do
    {
        uint32 limit = packets.end - 0x30;
        if (limit < output)
            return output;
        if (face->indices[0] >= model.vertex_count || face->indices[1] >= model.vertex_count || face->indices[2] >= model.vertex_count)
            abort();
        for (uint32 i = 0; i < 3; ++i)
        {
            const ModelVertex &vertex = vertices[face->indices[i]];
            xport_gte_write_data(i * 2, (uint16)vertex.x | ((uint32)(uint16)vertex.y << 16));
            xport_gte_write_data(i * 2 + 1, (uint16)vertex.z | ((uint32)vertex.normal << 16));
        }
        xport_gte_execute(0x280030);
        const LevelModel &source = level_res.Model(this->src_model);
        if (source.face_count <= 0 || material_idx >= (uint32)source.face_count)
            abort();
        const ModelFace &material = level_res.Faces(source.faces, source.face_count)[material_idx];
        uint32 texture = material.material;
        ++material_idx;
        if ((sint32)material_idx >= source.face_count)
            material_idx = 0;
        uint32 flags = xport_gte_read_flag();
        if ((flags & 0x60000) == 0)
        {
            xport_gte_execute(0x1400006);
            uint32 area_word = xport_gte_read_data(24);
            uint32 winding = game_progress.reverse_winding;
            sint32 area = (sint32)area_word;
            if ((winding == 0 && area < 0) || (winding != 0 && area > 0))
            {
                sint32 depth_first = (sint32)xport_gte_read_data(17);
                sint32 depth_second = (sint32)xport_gte_read_data(18);
                sint32 depth_third = (sint32)xport_gte_read_data(19);
                uint32 factor = xport_gte_read_data(8);
                uint32 shift = game_progress.depth_bucket_shift;
                sint32 maximum = depth_second < depth_first ? depth_first : depth_second;
                if (depth_third > maximum)
                    maximum = depth_third;
                sint32 bucket = maximum >> (shift & 31);
                sint32 buckets = (sint32)game_progress.ordering_bucket_count;
                if (bucket < buckets && bucket >= 0)
                {
                    bool textured = (material.flags & 2) != 0;
                    const ModelTextureFrame *tex_view = textured ? &level_res.ModelTexture(texture) : 0;
                    ModelTrianglePacket polygon;
                    polygon.Bind(output, textured, false);
                    polygon.poss[0]->xy = xport_gte_read_data(12);
                    polygon.poss[1]->xy = xport_gte_read_data(13);
                    polygon.poss[2]->xy = xport_gte_read_data(14);
                    uint32 n_idx = face->normal;
                    LoadModelNormal(0, n_idx);
                    xport_gte_write_data(6, (textured ? tex_view->color : material.material));
                    xport_gte_write_data(8, factor);
                    xport_gte_execute(0xe80413);
                    polygon.colors[0]->rgbc = xport_gte_read_data(22);
                    uint32 ordering_entry = ordering_table + ((uint32)bucket << 2);
                    uint32 &bucket_link = game_progress.frame_buffers.Bucket(ordering_entry);
                    if (textured)
                    {
                        *polygon.uv[0] = tex_view->uv[0];
                        *polygon.uv[1] = tex_view->uv[1];
                        uint32 uv = tex_view->uv[2];
                        ((uint8 *)polygon.tag)[3] = 7;
                        polygon.colors[0]->code = 0x24;
                        *polygon.uv[2] = uv;
                    }
                    else
                    {
                        ((uint8 *)polygon.tag)[3] = 4;
                        polygon.colors[0]->code = 0x20;
                    }
                    *polygon.tag = (bucket_link & 0xffffff) | (textured ? 0x07000000 : 0x04000000);
                    bucket_link = game_progress.frame_buffers.PacketLink(output);
                    output += polygon.bytes;
                    ++packets.count;
                }
            }
        }
        ++face;
    } while (face <= last);
    return output;
}
