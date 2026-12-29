#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 ContactPacket::ResolveNormal(sint16 *output)
{
    FUNCTION_MARKER(0x800388C8, "SLUS_008.06");
    sint32 type = (sint32)this->other_kind;
    if (type == 1)
        return 0;
    if (type == 3)
    {
        uint32 face = this->other_prim;
        const LevelCollisionFace &triangle = level_res.CollisionFace(face);
        uint32 material = triangle.material;
        if ((material & 0x0f) != 8)
        {
            const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
            uint32 index = (uint32)triangle.normal;
            const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
            col_state.DecodeNormal(index, ns, output);
            return 1;
        }
        type = (sint32)this->other_kind;
    }
    if (type == 2)
    {
        uint32 face = this->other_prim;
        const LevelCollisionFace &triangle = level_res.CollisionFace(face);
        uint32 material = triangle.material;
        if ((material & 0x0f) != 8)
        {
            const ObjectRenderState &other_actor = this->other.RequireSlot().state.render;
            uint32 desc = other_actor.resource;
            uint32 model_idx = (uint32)other_actor.model_idx;
            uint32 model = level_res.Resource(desc)->ModelEntry(model_idx);
            uint32 index = (uint32)triangle.normal;
            const LevelModel &geometry = level_res.Model(model);
            const CollisionNormals ns = level_res.Normals(geometry.col_ns, geometry.col_n_count);
            sint16 components[3];
            col_state.DecodeNormal(index, ns, components);
            SVECTOR local_n = {components[0], components[1], components[2], 0};
            SegmentMatrixSlot matrix = other_actor.matrices;
            SVECTOR transformed;
            ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &local_n, &transformed);
            output[0] = transformed.vx;
            output[1] = transformed.vy;
            output[2] = transformed.vz;
            return 1;
        }
    }
    uint32 packed_type = this->Kinds();
    if (packed_type != 0x00050001)
        return 0;
    const ObjectRenderState &other_actor = this->other.RequireSlot().state.render;
    SegmentMatrixSlot matrix = other_actor.matrices;
    SVECTOR transformed;
    ApplyMatrixSV(game_progress.frame_buffers.MatrixSpan(matrix), &this->point, &transformed);
    output[0] = transformed.vx;
    output[1] = transformed.vy;
    output[2] = transformed.vz;
    return 1;
}

uint32 ApproachPathPoint(sint16 *position, const sint16 *target, uint32 threshold)
{
    FUNCTION_MARKER(0x80038D80, "SLUS_008.06");
    sint16 original[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        original[axis] = position[axis];
        position[axis] = target[axis];
    }
    uint32 reached = 1;
    for (;;)
    {
        uint32 x = ((sint16)(position[0] - original[0]));
        uint32 y = ((sint16)(position[1] - original[1]));
        // the vertical term is linear and changes sign after the first comparison
        uint32 difference = reached ? position[2] - original[2] : original[2] - position[2];
        uint32 z_term = ((sint32)(difference << 16) >> 15);
        uint32 metric = x * x + y * y + z_term;
        if ((sint32)threshold >= (sint32)metric)
            return reached;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = (sint16)((position[axis] + original[axis]) >> 1);
        }
        reached = 0;
    }
}

uint32 RedRemoteState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080610, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (event == 1)
    {
        ObjectSlot::Checked(event_slot).state.behavior.r_remote.collected = 0;
        return 1;
    }
    if (event == 2)
    {
        ObjectSlot::Checked(event_slot).UpdateRedRemote(frame);
        return 1;
    }
    if (event == 3)
    {
        if ((ObjectSlot::Checked(event_slot).state.render.flags & 2) == 0)
            ObjectSlot::Checked(event_slot).CollectRedRemote(game, frame);
        return 1;
    }
    return 0;
}

uint32 SpitPowerState::HandleEvent(ObjectSlot *event_slot, uint32 event, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081C84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (event == 1)
    {
        ObjectSlot::Checked(event_slot).InitializeSpitPower();
        return 1;
    }
    if (event == 2)
    {
        if (game_progress.camera_modes.InCinematicMode() == 0)
            SpitPowerState::Update(event_slot, frame);
        return 1;
    }
    return 0;
}

uint32 StarsState::HandleEvent(ObjectSlot *event_slot, uint32 event)
{
    FUNCTION_MARKER(0x800836B0, "SLUS_008.06");
    if (event != 2)
        return 0;
    ObjectSlot::Checked(event_slot).UpdateStars();
    return 1;
}

uint32 ObjectSlot::UpdateRedRemote(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800806A8, "SLUS_008.06");
    ObjectSlot &slot = *this;
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x30;
    slot.UpdatePath(slot.state.behavior.r_remote.paths, frame);
    uint32 resource = level_res.FindByName((const uint8 *)"remrfx__");
    if (resource == 0)
        return 1;
    if (actor.model_idx == 1)
        return 1;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    SVECTOR position;
    position.vx = (sint16)x;
    position.vy = (sint16)y;
    position.vz = (sint16)(z + 0x60);
    position.pad = 0;
    EffectState *effect = game_progress.effect_pool.SpawnPair(position, model, 30);
    if (effect == 0)
        return 0;
    sint32 random = (sint32)game_random.Next();
    x = (uint32)(sint16)(15 - random % 30);
    random = (sint32)game_random.Next();
    y = (uint32)(sint16)(15 - random % 30);
    random = (sint32)game_random.Next();
    z = (uint32)(random % 40 + 10);
    uint32 result = EffectPool::SetPairVelocity(effect, x, y, (uint32)(sint32)(sint16)z, z);
    return EffectPool::SetPairAcceleration(effect, 0, 0, 0xfffffffe, result);
}

uint32 ObjectSlot::CollectRedRemote(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008082C, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x20;
    RedRemoteState &remote = this->state.behavior.r_remote;
    uint32 result = remote.collected;
    if (result != 0)
        return result;
    uint32 desc = actor.resource;
    uint32 name = level_res.Resource(desc)->name;
    if (memcmp(level_res.Name(name), "boskeya_", 8) == 0)
    {
        remote.collected = 1;
        this->RunEventScript(0x40000, frame);
        return this->RequestRemoval();
    }
    if (!game_progress.SpawnLevelReward(0, frame))
        return 0;
    LevelPlacement *placement = actor.placement;
    if (placement != 0)
    {
        uint32 ordinal = LevelPlacement::Checked(placement).ResourceOrdinal();
        uint32 level = game_progress.cur_level;
        uint32 bits = game_progress.ReadLevelMark(level);
        game_progress.WriteLevelMark(level, bits | (1u << (ordinal & 31)));
    }
    remote.collected = 1;
    uint32 prev_count = game_progress.remote_count;
    uint32 count = prev_count + 1;
    game_progress.remote_count = count;
    game_progress.hud.Show(3, count);
    this->RunEventScript(0x40000, frame);
    this->RequestRemoval();
    uint32 flags = game_progress.level_completion_flags;
    return game_progress.CheckRewardUnlocks(game, prev_count, flags, frame);
}

uint32 ObjectSlot::InitializeSpitPower()
{
    FUNCTION_MARKER(0x80081E90, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 desc = actor.resource;
    uint32 result = named_res.Get(ResourceSpitpowi);
    SpitPowerState &power = this->state.behavior.spit_power;
    uint32 properties = level_res.Resource(desc)->custom_data;
    NamedResourceSlot index = ResourceGxspit;
    if (desc == result)
    {
        result = 1;
        power.variant = 1;
        index = ResourceGxspiti;
    }
    else
    {
        result = named_res.Get(ResourceSpitpowf);
        if (desc == result)
        {
            result = 2;
            power.variant = 2;
            index = ResourceGxspitf;
        }
        else
            power.variant = 0;
    }
    result = LevelValueProperty::ReadWordProperty(power.speed, properties, (const uint8 *)"velocity", 100, result);
    result = LevelValueProperty::ReadWordProperty(power.offset_xy, properties, (const uint8 *)"offsetXY", 256, result);
    result = LevelValueProperty::ReadWordProperty(power.range, properties, (const uint8 *)"range___", 8000, result);
    LevelValueProperty::ReadWordProperty(power.ticks, properties, (const uint8 *)"time____", 2700, result);
    power.cooldown = 0;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x800;
    desc = actor.resource;
    named_res.Set(ResourceSpitpowrSlot29, desc);
    result = named_res.Get(index);
    named_res.Set(ResourceAmmo, result);
    return result;
}

uint32 ObjectSlot::UpdateStars()
{
    FUNCTION_MARKER(0x800837A8, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    StarsState &stars = this->state.behavior.stars;
    ObjectSlot *owner = stars.owner;
    const ObjectSlot &source = ObjectSlot::Checked(owner);
    SegmentMatrixSlot matrices = source.state.render.matrices;
    if (!matrices.Empty())
    {
        uint32 index = (uint32)stars.seg;
        const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrices.Advance((sint32)index));
        actor.pose.pos.xyz.x = (sint16)transform.t[0];
        actor.pose.pos.xyz.y = (sint16)transform.t[1];
        uint32 height = stars.height;
        actor.pose.pos.xyz.z = (sint16)((uint16)transform.t[2] + height);
    }
    uint32 rotation = (uint16)actor.pose.angles.euler.z;
    actor.pose.angles.euler.z = (sint16)(rotation + 0x60);
    uint32 counter = (uint16)stars.remaining - 1;
    stars.remaining = (sint16)counter;
    if ((sint16)counter == -1)
        return this->RequestRemoval();
    LevelPlacement *placement = stars.placement;
    if (placement != 0 && (placement->flags & 8) == 0)
        return this->RequestRemoval();
    ObjectSlot *player = game_progress.level_bindings.player;
    if (owner == player)
    {
        uint32 src_anim = source.state.render.pose.animation;
        if (src_anim != 0x28)
        {
            uint32 mode = source.state.behavior.player.action;
            if (mode != 0x40000000)
                return this->RequestRemoval();
        }
    }
    uint32 flags = actor.flags & 0xfffff7ff;
    actor.flags = flags;
    return flags;
}

uint32 LevelValueProperty::ReadWordProperty(uint32 &destination, uint32 properties, const uint8 *key, uint32 fallback, uint32 initial_result)
{
    FUNCTION_MARKER(0x80085CAC, "SLUS_008.06");
    uint32 result = initial_result;
    bool found = false;
    if (properties == 0)
    {
        destination = fallback;
        return result;
    }
    for (;;)
    {
        const LevelPropertyKey &property_key = ScriptCommand<LevelPropertyKey>(properties);
        // the key after a match still determines the return register
        result = property_key.prefix == PropertyEndFirst ? (uint32)PropertyEndSecond : 0x800a04ac;
        if (property_key.IsEnd())
        {
            if (!found)
                destination = fallback;
            return result;
        }
        if (found)
            return result;
        if (property_key.Matches(key))
        {
            destination = ScriptCommand<LevelValueProperty>(properties).value;
            found = true;
        }
        properties += sizeof(LevelValueProperty);
    }
}

uint32 SpitPowerState::Update(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80081FAC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = ObjectSlot::Checked(player).state.render.flags;
    const ControllerButtons *sel_controls = &game_progress.inactive_controls.buttons;
    ObjectSlot::Checked(player);
    if ((flags & 0x100) == 0)
        sel_controls = &game_progress.mapped_controls[0].buttons;
    SpitPowerState &state = ObjectSlot::Checked(event_slot).state.behavior.spit_power;
    uint32 timer = state.ticks;
    uint32 seconds = (uint32)((sint32)timer / 30);
    flags = ObjectSlot::Checked(event_slot).state.render.flags;
    if ((flags & 0x20) == 0 && ((sint32)timer >= 300 || (timer & 4) != 0))
        game_progress.DisplayTimer(0, seconds, timer);
    flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x1000000;
    bool camera_mode = false;
    if (ObjectSlot::Checked(player).state.behavior.player.mode == 6)
    {
        camera_mode = game_progress.camera_modes.LookModeReady() != 0;
    }
    if (camera_mode)
        game_progress.hud.Show(8, 0);
    else
        game_progress.hud.Hide(8);
    if (state.cooldown == 0)
    {
        bool launch = false;
        if (ObjectSlot::Checked(player).state.behavior.player.mode == 6)
        {
            const ControllerButtons *input = sel_controls;
            launch = (input->pressed & 0x40) != 0;
        }
        if (!launch)
        {
            if (ObjectSlot::Checked(player).state.render.pose.animation == 0x22 && ObjectSlot::Checked(player).state.render.pose.frame >= 6 && player_lifecycle.objects.ptbug == 0)
                launch = true;
            else
                launch = player_lifecycle.asset.runtime.travel.launch_phase == 6;
        }
        if (launch)
        {
            uint32 resource = named_res.Get(ResourceAmmo);
            if (resource != 0 && !ObjectSlot::Checked(player).state.render.matrices.Empty())
            {
                ObjectSlot *projectile = ObjectPool::SpawnResourceObject(event_slot, resource, frame);
                SegmentMatrixSlot matrices = ObjectSlot::Checked(player).state.render.matrices;
                SegmentMatrixSlot origin = matrices.Advance(14);
                if (projectile != 0)
                {
                    SpitProjectileState &shot = projectile->state.behavior.spit_projectile;
                    ObjectRenderState &actor = projectile->state.render;
                    state.cooldown = 19;
                    flags = actor.flags;
                    actor.flags = flags | 0x480;
                    uint32 mode = ObjectSlot::Checked(player).state.behavior.player.mode;
                    uint32 pitch = 0;
                    uint32 yaw;
                    uint32 vel_z;
                    if (mode - 1 < 3)
                    {
                        matrices = ObjectSlot::Checked(player).state.render.matrices;
                        uint32 dir_y = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[1][1];
                        uint32 dir_x = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[0][1];
                        yaw = Atan2(dir_y, dir_x);
                        matrices = ObjectSlot::Checked(player).state.render.matrices;
                        uint32 dir_z = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[2][1];
                        uint32 angle = Atan2(0x1000, dir_z);
                        matrices = ObjectSlot::Checked(player).state.render.matrices;
                        dir_x = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[0][1];
                        uint32 speed = state.speed;
                        shot.velocity[0] = (uint32)((sint32)(dir_x * speed) >> 12);
                        matrices = ObjectSlot::Checked(player).state.render.matrices;
                        dir_y = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[1][1];
                        speed = state.speed;
                        shot.velocity[1] = (uint32)((sint32)(dir_y * speed) >> 12);
                        matrices = ObjectSlot::Checked(player).state.render.matrices;
                        dir_z = 0u - (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrices)->m[2][1];
                        speed = state.speed;
                        vel_z = dir_z * speed;
                        pitch = 0u - (angle + 0xc00);
                    }
                    else
                    {
                        yaw = (uint16)ObjectSlot::Checked(player).state.render.pose.angles.euler.z - 0x400;
                        if (mode == 6)
                        {
                            uint32 camera_yaw = (uint16)game_progress.camera_aim.saved_angles.euler.z;
                            pitch = (uint16)game_progress.camera_aim.saved_angles.euler.x;
                            yaw = camera_yaw + 0x400;
                        }
                        else
                        {
                            const SegmentRotationSource &rots = ObjectSlot::Checked(player).state.render.rot_commands;
                            if (rots.commands != player_lifecycle.asset.rots.commands)
                            {
                                uint32 offset_yaw;
                                if (mode == 0)
                                {
                                    uint32 offset_pitch = (uint32)player_lifecycle.asset.runtime.water.pitch_offset;
                                    uint32 triple_pitch = offset_pitch * 3u;
                                    offset_yaw = (uint32)player_lifecycle.asset.runtime.water.yaw_offset;
                                    pitch = triple_pitch >> 2;
                                    offset_yaw = (uint32)((sint32)(offset_yaw * 3u) >> 2);
                                }
                                else
                                {
                                    offset_yaw = (uint16)player_lifecycle.asset.runtime.water.yaw_offset;
                                    pitch = (uint16)player_lifecycle.asset.runtime.water.pitch_offset;
                                }
                                yaw = offset_yaw + yaw;
                            }
                        }
                        uint32 signed_pitch = (uint32)(sint32)(sint16)pitch;
                        uint32 c_pitch = FixedCosine(signed_pitch);
                        uint32 signed_yaw = (uint32)(sint32)(sint16)yaw;
                        uint32 c_yaw = FixedCosine(signed_yaw);
                        uint32 speed = state.speed;
                        uint32 horizontal = (uint32)((sint32)(speed * c_pitch) >> 12);
                        shot.velocity[0] = (uint32)((sint32)(horizontal * c_yaw) >> 12);
                        c_pitch = FixedCosine(signed_pitch);
                        uint32 s_yaw = FixedSine(signed_yaw);
                        speed = state.speed;
                        horizontal = (uint32)((sint32)(speed * c_pitch) >> 12);
                        shot.velocity[1] = (uint32)((sint32)(horizontal * s_yaw) >> 12);
                        uint32 s_pitch = FixedSine(signed_pitch);
                        speed = state.speed;
                        vel_z = speed * s_pitch;
                    }
                    shot.velocity[2] = (uint32)((sint32)vel_z >> 12);
                    mode = ObjectSlot::Checked(player).state.behavior.player.mode;
                    if (mode == 0 || mode == 2 || mode == 3 || mode == 1)
                    {
                        uint32 coord = (uint16)game_progress.frame_buffers.MatrixSpan(origin)->t[0];
                        actor.pose.pos.xyz.x = (sint16)(coord);
                        coord = (uint16)game_progress.frame_buffers.MatrixSpan(origin)->t[1];
                        actor.pose.pos.xyz.y = (sint16)(coord);
                        coord = (uint16)game_progress.frame_buffers.MatrixSpan(origin)->t[2];
                        actor.pose.pos.xyz.z = (sint16)(coord);
                        if (ObjectSlot::Checked(player).state.behavior.player.mode == 1)
                        {
                            uint32 vel_x = shot.velocity[0];
                            uint32 x = (uint16)actor.pose.pos.xyz.x;
                            uint32 vel_y = shot.velocity[1];
                            actor.pose.pos.xyz.x = (sint16)(x + (vel_x << 1));
                            uint32 y = (uint16)actor.pose.pos.xyz.y;
                            vel_z = shot.velocity[2];
                            actor.pose.pos.xyz.y = (sint16)(y + (vel_y << 1));
                            uint32 z = (uint16)actor.pose.pos.xyz.z;
                            actor.pose.pos.xyz.z = (sint16)(z + (vel_z << 1));
                        }
                        else
                        {
                            uint32 signed_yaw = (uint32)(sint32)(sint16)yaw;
                            uint32 cosine = FixedCosine(signed_yaw);
                            uint32 offset = state.offset_xy;
                            uint32 x = (uint16)actor.pose.pos.xyz.x;
                            uint32 delta = (uint32)((sint32)(offset * cosine) >> 12);
                            actor.pose.pos.xyz.x = (sint16)(x + delta);
                            uint32 sine = FixedSine(signed_yaw);
                            offset = state.offset_xy;
                            uint32 y = (uint16)actor.pose.pos.xyz.y;
                            delta = (uint32)((sint32)(offset * sine) >> 12);
                            actor.pose.pos.xyz.y = (sint16)(y + delta);
                        }
                    }
                    else
                    {
                        game_progress.CopyCameraAimPosition(actor.pose.pos.component);
                    }
                    MATRIX local_matrix;
                    ResetUnscaledRotation(local_matrix);
                    RotateMatrixRowsX((uint32)(sint32)(sint16)pitch, local_matrix);
                    uint32 angle = (uint32)(sint32)(sint16)yaw - 0x400;
                    RotateMatrixRowsZ(angle, local_matrix);
                    MatrixToEulerAngles(local_matrix, actor.pose.angles.component, 0x15);
                    uint32 distance = state.range;
                    uint32 speed = state.speed;
                    uint32 lifetime;
                    if (speed == 0)
                        lifetime = (sint32)distance < 0 ? 1u : 0xffffffff;
                    else if (distance == 0x80000000 && speed == 0xffffffff)
                        lifetime = 0x80000000;
                    else
                        lifetime = (uint32)((sint32)distance / (sint32)speed);
                    shot.lifetime = lifetime;
                    uint32 launches = ObjectSlot::Checked(player).state.behavior.player.attack_count;
                    ObjectSlot::Checked(player).state.behavior.player.attack_count = launches + 1;
                }
            }
        }
    }
    uint32 player_state = ObjectSlot::Checked(player).state.render.pose.animation;
    bool dec_counter = false;
    if (player_state != 0x22)
    {
        const ControllerButtons *input = sel_controls;
        if ((input->pressed & 0x40) != 0 && player_lifecycle.asset.runtime.travel.launch_phase == 0)
        {
            dec_counter = state.cooldown != 0;
            if (!dec_counter && player_state != 0x30)
                player_lifecycle.asset.runtime.travel.launch_target = (sint16)(6);
        }
    }
    if (!dec_counter)
        dec_counter = state.cooldown != 0;
    if (dec_counter)
    {
        if (ObjectSlot::Checked(player).state.behavior.player.mode == 6)
        {
            uint32 counter = state.cooldown;
            state.cooldown = counter - 1;
        }
        else if (ObjectSlot::Checked(player).state.render.pose.animation == 0x22 && ObjectSlot::Checked(player).state.render.pose.frame < 6)
            state.cooldown = 0;
        uint32 counter = state.cooldown;
        if (counter != 0 && ObjectSlot::Checked(player).state.behavior.player.mode != 6 && ObjectSlot::Checked(player).state.render.pose.animation != 0x22)
            state.cooldown = counter - 1;
    }
    timer = state.ticks - 1;
    state.ticks = timer;
    if (timer == 0)
    {
        ObjectSlot::Checked(player);
        return ObjectSlot::Checked(event_slot).RemoveSpitPower();
    }
    return timer;
}

uint32 GameProgress::CopyCameraAimPosition(sint16 *output) const
{
    FUNCTION_MARKER(0x80052310, "SLUS_008.06");
    if (this->camera_modes.active_mode != 6 || output == 0)
        return 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output[axis] = (sint16)this->camera_aim.position.component[axis];
    }
    return 1;
}
