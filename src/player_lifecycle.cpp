#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "voice_stream.h"

typedef char ProbeOffsetLayout[sizeof(SVECTOR) == sizeof(Vector3sAux) && offsetof(SVECTOR, vx) == 0 && offsetof(SVECTOR, vy) == 2 && offsetof(SVECTOR, vz) == 4 && offsetof(SVECTOR, pad) == 6 ? 1 : -1];

sint16 PlayerSpeedCurve::operator[](sint32 index) const
{
    if ((uint32)index >= 8)
        abort();
    return samples[index];
}

const PlayerModelDefaults PlayerLifecycle::model_defaults = {
    {0,   0,   100, 0},
    {335, 325, 250, 0}
};

PlayerLifecycle player_lifecycle = {
    {{}, {{0, 0}, true, 0, 0, {PlayerLifecycle::default_object}}, {0, 0, 0}, 0, {}}
};

uint32 PlayerAsset::SelectIdleAnimation(sint32 roll) const
{
    if (roll <= 0)
        return roll == 0 ? 0 : 0xff;
    const IdleAnimationWeights &choices = idle_weights;
    uint32 sum = 0;
    uint32 index = 0;
    while ((sint32)sum < roll)
    {
        if (index >= 8)
        {
            if (choices.terminator != 0)
                abort();
            break;
        }
        sint32 weight = choices.weights[index];
        if (weight == 0)
            break;
        sum += (uint32)weight;
        ++index;
    }
    return (index - 1) & 0xff;
}

LevelModelResource *PlayerAsset::FindDescriptor(uint32 reference)
{
    if (!file.data)
        return 0;
    if (reference == file.address)
        return &resource.desc;
    if (reference == runtime.contact.effect_res_copy)
        return &costume_snapshot.desc;
    return 0;
}

PlayerResource &PlayerAsset::Resource(uint32 address)
{
    if (!file.data || address != file.address)
        abort();
    return resource;
}

CostumeResourceCopy &PlayerAsset::ChangeCopy(uint32 address)
{
    if (!file.data || address != runtime.contact.effect_res_copy)
        abort();
    return costume_snapshot;
}

void PlayerAsset::InitializeState()
{
    if (!file.data || file.bytes < sizeof(resource))
        abort();
    memcpy(&resource, file.data, sizeof(resource));
    const LevelResource &header = resource.desc.resource;
    if (header.models != file.address + offsetof(PlayerResource, models) || header.anims != file.address + offsetof(PlayerResource, anims) || header.anim_sounds != file.address + offsetof(PlayerResource, anim_sounds))
        abort();
    uint32 offset = header.custom_data - file.address;
    if (offset != sizeof(PlayerResource) || offset > file.bytes || file.bytes - offset < sizeof(runtime))
        abort();
    memcpy(&runtime, file.data + offset, sizeof(runtime));
    prev_face = SupportFace::FromFile(runtime.interactions.initial_face);
    uint32 snapshot = runtime.contact.effect_res_copy - file.address;
    if ((snapshot & 3) || snapshot > file.bytes || file.bytes - snapshot < sizeof(costume_snapshot))
        abort();
    memcpy(&costume_snapshot, file.data + snapshot, sizeof(costume_snapshot));
    uint32 commands = runtime.tuning.rot_commands - file.address;
    if (commands != PlayerRotations::offset || commands > file.bytes || file.bytes - commands < sizeof(rots))
        abort();
    memcpy(&rots, file.data + commands, sizeof(rots));

    // costume patches exchange encoded references between the player and level files
    uint32 props = runtime.prop_commands - file.address;
    if ((props & 3) || props > file.bytes || file.bytes - props < sizeof(prop_commands))
        abort();
    memcpy(&prop_commands, file.data + props, sizeof(prop_commands));

    uint32 eyes = runtime.tex_events - file.address;
    if ((eyes & 3) || eyes > file.bytes || file.bytes - eyes < sizeof(eye_offsets))
        abort();
    const uint32 *eye_tracks = (const uint32 *)(file.data + eyes);
    for (uint32 i = 0; i < 83; ++i)
    {
        uint32 track = eye_tracks[i];
        uint32 start = track - file.address;
        if (track && (!start || start >= file.bytes))
            abort();
        eye_offsets[i] = track ? start : 0;
    }

    uint32 choices = runtime.anim_choices - file.address;
    if ((choices & 1) || choices > file.bytes || file.bytes - choices < sizeof(idle_weights))
        abort();
    memcpy(&idle_weights, file.data + choices, sizeof(idle_weights));

    const PlayerSwimming &water = runtime.swimming;
    uint32 dive = water.dive_speeds - file.address;
    if ((dive & 1) || dive > file.bytes || file.bytes - dive < sizeof(swim_speeds) || water.dive_thresholds != water.dive_speeds + offsetof(PlayerSwimSpeeds, dive_thresholds) || water.surface_speeds != water.dive_speeds + offsetof(PlayerSwimSpeeds, surface_speeds) || water.surface_thresholds != water.dive_speeds + offsetof(PlayerSwimSpeeds, surface_thresholds) || water.jump_speeds != water.dive_speeds + offsetof(PlayerSwimSpeeds, jump_speeds))
        abort();
    memcpy(&swim_speeds, file.data + dive, sizeof(swim_speeds));

    uint32 directory = runtime.profiles.entries - file.address;
    if (runtime.profiles.count != profile_count || (directory & 3) || directory > file.bytes || file.bytes - directory < profile_count * sizeof(uint32))
        abort();
    const uint32 *entries = (const uint32 *)(file.data + directory);
    for (uint32 i = 0; i < profile_count; ++i)
    {
        uint32 profile_offset = entries[i] - file.address;
        if ((profile_offset & 3) || profile_offset > file.bytes || file.bytes - profile_offset < sizeof(PlayerProfile))
            abort();
        PlayerProfile &profile = movement_profiles[i];
        memcpy(&profile, file.data + profile_offset, sizeof(profile));
        const PlayerSpeedTables &tables = profile.tables;
        uint32 start = tables.horizontal - file.address;
        if ((start & 1) || start > file.bytes || file.bytes - start < sizeof(PlayerGroundSpeeds) || tables.thresholds != tables.horizontal + offsetof(PlayerGroundSpeeds, thresholds) || tables.jump != tables.horizontal + offsetof(PlayerGroundSpeeds, jump))
            abort();
        memcpy(&ground_speeds[i], file.data + start, sizeof(PlayerGroundSpeeds));
    }
    // startup shares the first profile's curves without applying its other settings
    const PlayerSpeedTables &initial = runtime.tuning.tables;
    const PlayerSpeedTables &profile0_tables = movement_profiles[0].tables;
    if (initial.horizontal != profile0_tables.horizontal || initial.jump != profile0_tables.jump || initial.thresholds != profile0_tables.thresholds)
        abort();
    active_speeds = &ground_speeds[0];
}

void PlayerAsset::ApplyProfile(uint32 index)
{
    PlayerProfiles &profiles = runtime.profiles;
    if (profiles.count <= 0 || index >= (uint32)profiles.count)
        return;
    if (index >= profile_count)
        abort();
    const PlayerProfile &profile = movement_profiles[index];
    active_speeds = &ground_speeds[index];
    PlayerTuning &active = runtime.tuning;
    active.physics = profile.physics;
    active.speed = profile.speed;
    active.tables = profile.tables;
    profiles.action_rate = profile.action_rate;
    profiles.default_rate = profile.default_rate;
    runtime.movement.speed_limit = active_speeds->thresholds[active.speed.count - 1];
}

void PlayerLifecycle::InitializeProbes()
{
    // local contact offsets from SLUS_008.06 at 0x80099e7c
    static const sint16 offsets[probe_count][3] = {
        {0,   0,    128 },
        {0,   0,    0   },
        {-51, 128,  256 },
        {51,  128,  256 },
        {-51, -128, 256 },
        {51,  -128, 256 },
        {51,  -128, 0   },
        {-51, -128, 0   },
        {51,  128,  0   },
        {-51, 128,  0   },
        {-51, 128,  -256},
        {51,  128,  -256},
        {-51, -128, -256},
        {51,  -128, -256},
    };
    for (uint32 index = 0; index < probe_count; ++index)
    {
        probes[index] = PlayerContactProbe();
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            probes[index].offset.component[axis] = offsets[index][axis];
        }
    }
}

PlayerContactProbe &PlayerLifecycle::ActiveProbe()
{
    return probes[1];
}

uint32 PlayerLifecycle::HandleContact(ObjectSlot *event_slot, GameProgress *game, TerrainContactDecision &decision, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006dfb8, "SLUS_008.06");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    uint32 frame = guest_stack - 0x38;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    ObjectSlot::Checked(event_slot);
    uint32 primitive = event_packet.primitive;
    uint32 face = event_packet.other_prim;
    sint32 type = (sint32)event_packet.kind;
    sint32 shape = (sint32)event_packet.other_kind;
    ContactParticipant other = event_packet.other;
    decision.skip = true;
    if (!other.Empty())
    {
        ObjectSlot &other_slot = other.RequireSlot();
        ObjectRenderState &other_actor = other_slot.state.render;
        if ((sint32)level_res.Resource(other_actor.resource)->event_flags < 0)
        {
            uint32 flags = other_actor.flags | 0x80000000;
            other_actor.flags = flags;
            if ((flags & 0x4000000) == 0)
            {
                ObjectEventHandler callback = other_actor.event_handler;
                if (!callback.Empty())
                    callback.Invoke(&other_slot, game, 0x7da, object, frame);
            }
        }
    }
    if (type == 4 && shape == 3)
    {
        uint32 cur_face = event_packet.other_prim;
        uint32 flags = level_res.CollisionFace(cur_face).material;
        uint32 sequence = game_progress.level_bindings.Level().SurfaceMaterial(flags).contact_sequence;
        if (sequence != 0)
            script_suspension.RunObjectScript(&ObjectSlot::Checked(event_slot), sequence + 4, frame);
    }
    uint32 result = player_lifecycle.FilterAndForwardContact(event_slot, game, frame);
    if (result == 0)
        return result;
    PlayerContactProbe *scratch = &player_lifecycle.ActiveProbe();
    event_packet.ResolveNormal(scratch->normal.component);
    result = level_res.ContactSphere(primitive).id;
    if (result != 0)
        return result;
    scratch = &player_lifecycle.ActiveProbe();
    scratch->face = SupportFace::FromFile(face);
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 flags = motion_state.flags;
    uint32 state_flags = asset.runtime.contact.flags;
    flags |= 4;
    state_flags |= 4;
    motion_state.flags = (uint16)(flags);
    asset.runtime.contact.flags = state_flags;
    result = ObjectSlot::Checked(event_slot).state.behavior.player.mode;
    if (result == 0)
    {
        uint32 face_flags = level_res.CollisionFace(face).material;
        result = face_flags & 1;
        if (result == 0)
        {
            result = game_progress.level_bindings.Level().SurfaceMaterial(face_flags).flags & 1;
            if (result != 0)
            {
                uint32 mag = (uint32)asset.runtime.tuning.physics.contact_mag;
                result = player_lifecycle.HitAndLaunchAlongFaceNormal(game, mag, face, frame);
            }
        }
    }
    decision.skip = false;
    return result;
}

struct TravelThreshold
{
    uint16 increment;
    sint16 limit;
    sint16 threshold;
    sint16 parameter;
};

uint32 ObjectSlot::StartPlayerDeathScene(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074490, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x28;
    if ((game_progress.game_flags & 0x20000) == 0 && game_progress.sound.active != 0)
    {
        if ((uint16)((uint32)game_progress.sound.effects_enabled | ((uint32)game_progress.sound.music_enabled << 8)) != 0)
            audio_state.ResetLevelAudio();
    }
    game_progress.death_camera.Start(0x2bc, 64, frame);
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x600;
    if (actor.pose.animation != 0x13)
    {
        flags = actor.event_flags;
        actor.event_flags = flags | 0x02000000;
    }
    flags = game_progress.game_flags;
    game_progress.scene_render_disabled = 1;
    uint32 result = flags | 0x1000;
    game_progress.game_flags = result;
    game_progress.frame_buffers.SetBackgroundColor(0, 0, 0);
    return result;
}

uint32 ObjectSlot::ResolvePlayerDeath(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074994, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    uint32 frame = guest_stack - 0x20;
    uint32 flags = player_motion.flags;
    player_motion.flags = flags & 0xfffffffb;
    player_lifecycle.ResetLevelEquipment(this, frame);
    flags = player_motion.flags;
    if ((flags & 0x4000) == 0)
    {
        if ((flags & 0x80) == 0)
        {
            uint32 count = game_progress.lives;
            game_progress.lives = count - 1;
        }
        uint32 count = game_progress.lives;
        game_progress.hud.Show(0, count);
        uint32 value = game_progress.health_maximum;
        game_progress.health_cur = (uint16)(value);
    }
    game_progress.transition_effect_counter = (uint16)(0x1e);
    game_progress.transition_effect_duration = (uint16)(0x1e);
    game_progress.transition_effect_mode = (uint16)(0);
    game_progress.respawn_reset_word = (game_progress.respawn_reset_word & 0xffff0000) | 10;
    uint32 value = (uint32)player_lifecycle.asset.runtime.interactions.minimum_height;
    game_progress.level_bindings.Level().minimum_height = (sint32)value;
    if ((player_motion.flags & 0x4000) != 0)
    {
        flags = game_progress.game_flags;
        game_progress.game_flags = flags | 1;
        return level_selection.ReturnToCaveOrFly(1, frame);
    }
    if ((sint32)game_progress.lives <= 0)
    {
        flags = game_progress.game_flags;
        game_progress.game_flags = flags | 1;
        return level_selection.ReturnToCaveOrFly(0, frame);
    }
    flags = game_progress.game_flags;
    uint32 result = flags | 0x40000;
    game_progress.game_flags = result;
    return result;
}

uint32 ObjectSlot::DisplacePlayerAndMount(const PlayerDisplacement &delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800777c0, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    uint32 frame = guest_stack - 0x28;
    uint32 result = player_motion.action;
    ObjectRenderState &actor = this->state.render;
    if (result == 0x2000000)
        return result;
    if (delta.translation.axis[0] == 0 && delta.translation.axis[1] == 0 && delta.translation.axis[2] == 0)
        return 0;
    PlayerMovement &motion_state = player_lifecycle.asset.runtime.movement;
    uint32 angle = (uint16)motion_state.heading.current;
    uint32 change = delta.yaw;
    angle += change;
    motion_state.heading.current = (sint16)(angle);
    motion_state.heading.requested = (sint16)(angle);
    for (uint32 coord = 0; coord < 3; ++coord)
    {
        uint32 position = (uint16)actor.pose.pos.component[coord];
        change = delta.translation.axis[coord];
        actor.pose.pos.component[coord] = (sint16)(position + change);
    }
    result = actor.TranslateSegmentMatrices(delta.translation);
    actor.TranslatePreviousMatrices(delta.translation, result);
    ObjectSlot *mount = player_lifecycle.objects.mount;
    if (mount != 0)
    {
        uint32 position = (uint16)mount->state.render.pose.pos.xyz.x;
        change = delta.translation.axis[0];
        mount->state.render.pose.pos.xyz.x = (sint16)(position + change);
        change = delta.translation.axis[1];
        position = (uint16)mount->state.render.pose.pos.xyz.y;
        mount->state.render.pose.pos.xyz.y = (sint16)(position + change);
        change = delta.translation.axis[2];
        position = (uint16)mount->state.render.pose.pos.xyz.z;
        mount->state.render.pose.pos.xyz.z = (sint16)(position + change);
        result = mount->state.render.TranslateSegmentMatrices(delta.translation);
        mount->state.render.TranslatePreviousMatrices(delta.translation, result);
    }
    game_progress.SetCameraGate(0);
    if (player_motion.mode == 6)
    {
        game_progress.camera_modes.ExitLookMode(frame);
    }
    actor.CapturePose();
    actor.prev_pose.angles.euler.aux = actor.pose.angles.euler.aux;
    result = (uint16)actor.pose.scale.xyz.x;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.ground_pos.xyz.x = (sint16)(x);
    actor.ground_pos.xyz.y = (sint16)(y);
    actor.ground_pos.xyz.z = (sint16)(z);
    player_lifecycle.ground_query.kind = 0;
    return result;
}

uint32 ObjectSlot::ResolvePlayerCameraPosition(uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800788cc, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    uint32 frame = guest_stack - 0x20;
    sint32 mode = (sint32)player_motion.action;
    ObjectRenderState &actor = this->state.render;
    uint32 handled = 0;
    if (mode < 0)
    {
        ObjectSlot *mount = player_lifecycle.objects.mount;
        if (mount != 0)
        {
            ObjectEventHandler target = mount->state.render.event_handler;
            if (!target.Empty())
            {
                handled = target.Invoke(mount, &game_progress, 0x7ed, payload, frame) != 0;
            }
        }
    }
    if (handled != 0)
        return 0x8000;
    uint16 *position = game_progress.camera_tracking.position;
    mode = (sint32)player_motion.action;
    if (mode == 0x8000)
    {
        SegmentMatrixSlot matrix = actor.matrices;
        position[0] = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(1))->t[0];
        position[1] = (uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(1))->t[1];
        position[2] = (uint16)((uint16)game_progress.frame_buffers.MatrixSpan(matrix.Advance(1))->t[2] - 0x72);
    }
    else
        game_progress.camera_tracking.CopyObjectPosition(this->state.render.pose, 0);
    uint32 result = position[2] + 0x100;
    position[2] = (uint16)result;
    return result;
}

void ObjectRenderState::HoldLastAnimationFrame()
{
    const AnimationClip &clip = level_res.Resource(resource)->AnimationAt(pose.animation);
    pose.frame = (sint16)((uint16)clip.frame_count - 1);
}

struct PlayerUpdate
{
    uint32 (PlayerLifecycle::*with_controls_and_stack)(ObjectSlot *, const ControllerButtons *, uint32);
    uint32 (PlayerLifecycle::*with_controls)(ObjectSlot *, const ControllerButtons *);
    uint32 (PlayerLifecycle::*with_stack)(ObjectSlot *, uint32);
    uint32 (PlayerLifecycle::*with_object)(ObjectSlot *);
    void (PlayerLifecycle::*procedure)(ObjectSlot *, uint32);

    bool IsBound() const
    {
        return with_controls_and_stack || with_controls || with_stack || with_object || procedure;
    }

    void Run(PlayerLifecycle &player, ObjectSlot *object, const ControllerButtons *controls, uint32 guest_stack) const;

    static const PlayerUpdate modes[9];
    static const PlayerUpdate actions[32];
};

uint32 PlayerState::SteerDive(const ControllerButtons &controls)
{
    FUNCTION_MARKER(0x8007b618, "SLUS_008.06");
    PlayerHeading &facing = movement.heading;
    uint32 buttons = controls.held;
    uint32 step = (uint16)swimming.turn_step;
    if ((buttons & 0x800) != 0)
        step <<= 1;
    if ((buttons & 4) != 0)
    {
        uint32 angle = (uint16)facing.requested;
        facing.requested = (sint16)(angle + step);
    }
    else if ((buttons & 8) != 0)
    {
        uint32 angle = (uint16)facing.requested;
        facing.requested = (sint16)(angle - step);
    }
    SegmentRotation &rotation = player_lifecycle.asset.rots.commands[0];
    sint16 &pitch = rotation.x;
    bool changed = false;
    if ((controls.held & 1) != 0)
    {
        sint32 angle = pitch;
        uint32 raw = (uint16)pitch;
        if (angle < 0x400)
        {
            pitch = (sint16)(raw + step);
            changed = true;
        }
    }
    if (!changed && (controls.held & 2) != 0)
    {
        sint32 angle = pitch;
        uint32 raw = (uint16)pitch;
        if (angle >= -0x3ff)
        {
            pitch = (sint16)(raw - step);
            changed = true;
        }
    }
    if (!changed && (controls.held & 3) == 0)
    {
        uint32 neutral_step = (uint32)swimming.turn_step;
        StepTowardAngle(pitch, 0, neutral_step);
        uint32 raw = (uint16)pitch;
        pitch = (sint16)(raw & 0xfff);
        sint32 angle = pitch;
        raw = (uint16)pitch;
        if (angle >= 0x800)
            pitch = (sint16)(raw - 0x1000);
    }
    uint32 result = (uint16)facing.requested;
    facing.current = (sint16)(result);
    rotation.y = 0;
    return result;
}

uint32 PlayerState::MoveUnderwater(ObjectPose &pose)
{
    FUNCTION_MARKER(0x8007b75c, "SLUS_008.06");
    SVECTOR input_vector = {0, 0, 0, 0};
    SVECTOR output_vector;
    const PlayerSpeedCurve &thresholds = player_lifecycle.asset.swim_speeds.dive_thresholds;
    PlayerMovement &motion_state = movement;
    sint32 counter = motion_state.speed_counter;
    sint32 threshold = thresholds[0];
    uint32 index = 0;
    if (counter >= threshold)
    {
        do
        {
            index += 1;
            threshold = thresholds[(sint16)index];
        } while (counter >= threshold);
    }
    const PlayerSpeedCurve &speeds = player_lifecycle.asset.swim_speeds.dive_speeds;
    uint32 speed = 0 - (uint16)speeds[(sint16)index];
    input_vector.vy = (sint16)speed;
    if (game_progress.cur_level == 0x13)
        input_vector.vy = (sint16)(speed << 1);
    motion_state.speed_idx = (sint16)(index);
    MATRIX local_matrix;
    SetIdentityRotation(local_matrix);
    uint32 angle = (uint32)player_lifecycle.asset.rots.commands[0].x;
    RotateMatrixRowsX(angle, local_matrix);
    angle = (uint32)motion_state.heading.requested;
    RotateMatrixRowsZ(angle, local_matrix);
    SetMatrixScaleFlag(local_matrix, 0);
    ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
    ObjectTranslation delta = ObjectTranslation::FromVector(output_vector);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = delta.axis[axis];
        uint32 velocity = (uint16)swimming.drift.component[axis];
        delta.axis[axis] = (uint16)(value + velocity);
    }
    sint32 value = swimming.drift.xyz.x;
    sint32 factor = profiles.drift_decay;
    uint32 damped_x = DampVelocityComponent(value, factor);
    value = swimming.drift.xyz.y;
    factor = profiles.drift_decay;
    swimming.drift.xyz.x = (sint16)(damped_x);
    uint32 damped_y = DampVelocityComponent(value, factor);
    value = swimming.drift.xyz.z;
    factor = profiles.drift_decay;
    swimming.drift.xyz.y = (sint16)(damped_y);
    uint32 damped_z = DampVelocityComponent(value, factor);
    swimming.drift.xyz.z = (sint16)(damped_z);
    return pose.Translate(delta);
}

uint32 PlayerState::SwimAtSurface(ObjectPose &pose)
{
    FUNCTION_MARKER(0x8007b918, "SLUS_008.06");
    SVECTOR input_vector = {0, 0, 0, 0};
    SVECTOR output_vector;
    const PlayerSpeedCurve &thresholds = player_lifecycle.asset.swim_speeds.surface_thresholds;
    PlayerMovement &motion_state = movement;
    sint32 counter = motion_state.speed_counter;
    sint32 threshold = thresholds[0];
    uint32 index = 0;
    if (counter >= threshold)
    {
        do
        {
            index += 1;
            threshold = thresholds[(sint16)index];
        } while (counter >= threshold);
    }
    const PlayerSpeedCurve &speeds = player_lifecycle.asset.swim_speeds.surface_speeds;
    uint32 speed = 0 - (uint16)speeds[(sint16)index];
    input_vector.vy = (sint16)speed;
    if (game_progress.cur_level == 0x13)
        input_vector.vy = (sint16)(speed << 1);
    motion_state.speed_idx = (sint16)(index);
    MATRIX local_matrix;
    SetIdentityRotation(local_matrix);
    uint32 angle = (uint32)motion_state.heading.requested;
    RotateMatrixRowsZ(angle, local_matrix);
    SetMatrixScaleFlag(local_matrix, 0);
    ApplyMatrixSV(&local_matrix, &input_vector, &output_vector);
    ObjectTranslation delta = ObjectTranslation::FromVector(output_vector);
    return pose.Translate(delta);
}

uint32 PlayerState::UpdateDiveSpeed(const ControllerButtons &controls)
{
    FUNCTION_MARKER(0x8007ba50, "SLUS_008.06");
    PlayerMovement &motion_state = movement;
    if ((controls.held & 0x80) != 0)
    {
        sint32 limit = motion_state.speed_threshold;
        sint32 current = motion_state.speed_counter;
        uint32 result = (uint16)motion_state.speed_counter + 1;
        if (current < limit - 1)
            motion_state.speed_counter = (sint16)(result);
        return result;
    }
    sint32 current = motion_state.speed_counter;
    sint32 dec = swimming.deceleration;
    uint32 raw_cur = (uint16)motion_state.speed_counter;
    uint32 raw_dec = (uint16)swimming.deceleration;
    uint32 result = raw_cur - raw_dec;
    motion_state.speed_counter = (sint16)(dec < current ? result : 0);
    return result;
}

void PlayerUpdate::Run(PlayerLifecycle &player, ObjectSlot *object, const ControllerButtons *controls, uint32 guest_stack) const
{
    if (with_controls_and_stack)
        (player.*with_controls_and_stack)(object, controls, guest_stack);
    else if (with_controls)
        (player.*with_controls)(object, controls);
    else if (with_stack)
        (player.*with_stack)(object, guest_stack);
    else if (with_object)
        (player.*with_object)(object);
    else if (procedure)
        (player.*procedure)(object, guest_stack);
}

// original modes at 0x8009a154
const PlayerUpdate PlayerUpdate::modes[9] = {
    {0,                                            0, &PlayerLifecycle::UpdatePlayerAction,     0, 0},
    {&PlayerLifecycle::UpdateSurfaceMovement,      0, 0,                                        0, 0},
    {0,                                            0, &PlayerLifecycle::UpdateSurfaceSwimming,  0, 0},
    {&PlayerLifecycle::UpdateUnderwaterSwimming,   0, 0,                                        0, 0},
    {&PlayerLifecycle::UpdatePlayerDeathAnimation, 0, 0,                                        0, 0},
    {0,                                            0, &PlayerLifecycle::UpdatePlayerDeathDelay, 0, 0},
    {&PlayerLifecycle::UpdateLookMode,             0, 0,                                        0, 0},
    {0,                                            0, 0,                                        0, 0},
    {0,                                            0, 0,                                        0, 0},
};

// original actions at 0x8009a178
const PlayerUpdate PlayerUpdate::actions[32] = {
    {&PlayerLifecycle::UpdateIdle,         0,                                              0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateWalk,         0,                                              0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateRun,          0,                                              0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateJump,                   0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateAttack,                 0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateAerialAttack, 0,                                              0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateFall,         0,                                              0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateAerialAttack, 0,                                              0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateBraking,                0,                                       0,                                          0                                   },
    {&PlayerLifecycle::UpdateLanding,      0,                                              0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateContactWalk,            0,                                       0,                                          0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateDustSlide,          0                                   },
    {0,                                    &PlayerLifecycle::UpdateCrouch,                 0,                                       0,                                          0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateCrouchAttack,       0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateStandUp,            0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateLedgeClimb,         0                                   },
    {0,                                    0,                                              &PlayerLifecycle::UpdatePlayerRide,      0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateKnockback,              0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateLowJump,                0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::WaitForSupportFlag,           0,                                       0,                                          0                                   },
    {0,                                    0,                                              &PlayerLifecycle::UpdatePtbugGrab,       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::UpdateKnockback,              0,                                       0,                                          0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateSpinningRecovery,   0                                   },
    {0,                                    &PlayerLifecycle::UpdateRunningTurn,            0,                                       0,                                          0                                   },
    {0,                                    &PlayerLifecycle::ResumeMovementAfterAnimation, 0,                                       0,                                          0                                   },
    {0,                                    0,                                              0,                                       0,                                          &PlayerLifecycle::NotifyActionObject},
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateReleaseFromContact, 0                                   },
    {0,                                    0,                                              &PlayerLifecycle::UpdateRebound,         0,                                          0                                   },
    {0,                                    0,                                              &PlayerLifecycle::ApproachTvScreen,      0,                                          0                                   },
    {0,                                    0,                                              &PlayerLifecycle::UpdateTvTransition,    0,                                          0                                   },
    {0,                                    0,                                              0,                                       &PlayerLifecycle::UpdateFlattenedPlayer,    0                                   },
    {0,                                    0,                                              &PlayerLifecycle::FollowLinkedTransform, 0,                                          0                                   },
};

uint32 ObjectSlot::ApplyPlayerVerticalMotion()
{
    FUNCTION_MARKER(0x8007f214, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    ObjectRenderState &actor = this->state.render;
    uint32 owner = actor.resource;
    uint32 velocity = player_motion.velocity[2];
    uint32 acceleration = player_motion.acceleration[2];
    level_res.Resource(owner);
    uint32 flags = player_motion.ability_flags;
    velocity += acceleration;
    player_motion.velocity[2] = velocity;
    uint32 limit;
    bool clamp;
    if ((flags & 8) != 0 && player_motion.mode == 0 && player_motion.action == 0x40)
    {
        limit = 0 - (uint32)(sint32)player_lifecycle.asset.runtime.travel.fall_limit;
        clamp = (sint32)velocity < (sint32)limit;
    }
    else
    {
        limit = player_motion.speed_limit[2];
        velocity = player_motion.velocity[2];
        limit = 0 - limit;
        clamp = (sint32)velocity < (sint32)limit;
    }
    if (clamp)
        player_motion.velocity[2] = limit;
    if ((player_lifecycle.asset.runtime.movement.flags & 4) != 0 && (sint32)player_motion.velocity[2] < -90)
        player_motion.velocity[2] = 0xffffffa6;
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    uint32 component = (uint16)player_motion.velocity[2];
    uint32 result = position + component;
    actor.pose.pos.xyz.z = (sint16)result;
    return result;
}

uint32 ObjectSlot::ApplyPlayerHorizontalDrag()
{
    FUNCTION_MARKER(0x8007f934, "SLUS_008.06");
    PlayerMotion &motion = this->state.behavior.player;
    ObjectRenderState &actor = this->state.render;
    uint32 result = 0;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        result = motion.velocity[axis];
        if (result == 0)
            continue;
        uint32 position = (uint16)actor.pose.pos.component[axis];
        uint32 component = (uint16)motion.velocity[axis];
        uint32 velocity = motion.velocity[axis];
        actor.pose.pos.component[axis] = (sint16)(position + component);
        sint32 quarter = (sint32)(0 - velocity) >> 2;
        if ((sint32)velocity > 0)
        {
            result = velocity + (uint32)quarter;
            if (quarter >= 0)
                result = velocity - 1;
            motion.velocity[axis] = result;
            if ((sint32)result < 0)
                motion.velocity[axis] = 0;
        }
        else
        {
            result = velocity + (uint32)quarter;
            if (quarter <= 0)
                result = velocity + 1;
            motion.velocity[axis] = result;
            if ((sint32)result > 0)
                motion.velocity[axis] = 0;
        }
    }
    return result;
}

uint32 PlayerLifecycle::DispatchPlayerContact(uint32 kind, uint32 primitive, ObjectSlot *target_object, const sint16 *position, const SVECTOR &delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006f11c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    ContactPacket outgoing = {};
    if (kind == 0)
        return 0;
    if (target_object == 0)
        return 0;
    ObjectEventHandler target = target_object->state.render.event_handler;
    if (target.Empty())
        return 4;
    uint32 type = (uint16)kind;
    outgoing.other_kind = 4;
    outgoing.kind = (sint16)type;
    uint32 value = primitive;
    ObjectSlot *player = &player_lifecycle.default_slot;
    outgoing.primitive = value;
    uint32 resource = player->state.render.resource;
    uint32 model = level_res.Resource(resource)->ModelEntry(0);
    uint32 seg = level_res.Model(model).segs;
    uint32 col = level_res.Segment(seg + 24).col;
    if (col != 0)
    {
        value = level_res.Collision(col).spheres.records;
        outgoing.other_prim = value;
    }
    outgoing.other = ContactParticipant::From(player);
    outgoing.recipient = ContactParticipant::From(target_object);
    outgoing.delta.vx = (sint16)(0u - (uint16)delta.vx);
    outgoing.delta.vy = (sint16)(0u - (uint16)delta.vy);
    outgoing.delta.vz = (sint16)(0u - (uint16)delta.vz);
    value = (uint16)position[0];
    outgoing.projected.vx = (sint16)value;
    outgoing.point.vx = (sint16)value;
    value = (uint16)position[1];
    outgoing.projected.vy = (sint16)value;
    outgoing.point.vy = (sint16)value;
    value = (uint16)position[2];
    outgoing.projected.vz = (sint16)value;
    outgoing.point.vz = (sint16)value;
    ContactDelivery delivery(*target_object, outgoing);
    return target.Invoke(target_object, &game_progress, 3, outgoing, frame);
}

uint16 SavedGroundQuery::FootingMaterial() const
{
    if (kind == 1)
        return level_res.ContactSphere(primitive).reserved_06;
    if (kind == 2 || kind == 3)
        return level_res.CollisionFace(primitive).material;
    if (kind == 5)
        return (uint16)level_res.CollisionBoxes(primitive, 1)->minimum.xyz.y;

    // resetting the kind leaves the previous primitive live for mount footing
    const LoadedArchiveFile &file = level_res.AssetFile(primitive);
    uint32 offset = primitive - file.address;
    if (kind != 0 || !file.data || offset > file.bytes || file.bytes - offset < 8)
        abort();
    uint16 material;
    memcpy(&material, file.data + offset + 6, sizeof(material));
    return material;
}

uint32 PlayerLifecycle::SaveGroundQuery(const CollisionQuery &query)
{
    FUNCTION_MARKER(0x8006F25C, "SLUS_008.06");
    uint32 data = player_lifecycle.default_slot.state.render.private_data;
    SavedGroundQuery &saved = ground_query;
    saved.kind = query.kind;
    saved.primitive = query.primitive;
    saved.target = query.target;
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        saved.normal.component[axis] = query.normal.component[axis];
    }
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        saved.local_point.component[axis] = query.local_point.component[axis];
    }
    saved.flags = query.flags;
    saved.source = query.source;
    return data + 0x15c;
}

uint32 PlayerLifecycle::LatchEventPayload(uint32 payload, uint32 flag)
{
    FUNCTION_MARKER(0x8006f358, "SLUS_008.06");
    uint32 *storage = 0;
    uint32 result = 0;
    if (flag == 2)
    {
        result = 3;
        storage = &asset.runtime.events.speed_idx;
    }
    else if (flag == 4)
    {
        result = 3;
        storage = &asset.runtime.events.vertical_acceleration;
    }
    else if (flag == 8)
        result = 1;
    else if (flag == 1)
    {
        result = 1;
        if (player_lifecycle.CanJump(&player_lifecycle.default_slot) != 0)
        {
            result = 3;
            storage = &asset.runtime.events.jump_speed;
        }
    }
    if (result == 0)
        return 0;
    uint32 flags = asset.runtime.events.flags;
    if ((flags & flag) != 0)
        return result;
    if (storage != 0)
        *storage = payload;
    flags = asset.runtime.events.flags;
    asset.runtime.events.flags = flags | flag;
    return 3;
}

uint32 PlayerLifecycle::LinkObject(ObjectSlot *mount)
{
    FUNCTION_MARKER(0x8006f50c, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 result = player->state.behavior.player.mode;
    if (result != 0)
        return result;
    uint32 flags = player->state.behavior.player.action;
    if ((flags & 0x76400000) != 0)
        return 0x80000000;
    player->state.behavior.player.action = 0x80000000;
    player->state.render.pose.animation = 49;
    player->state.render.pose.frame = 0;
    this->asset.runtime.movement.phase = (sint16)(0);
    objects.mount = mount;
    return 49;
}

uint32 PlayerLifecycle::RecoverContactFromProbePair()
{
    FUNCTION_MARKER(0x80070524, "SLUS_008.06");
    PlayerContactProbe *steering = &this->ActiveProbe();
    uint32 result = steering->face.Result();
    if (result != 0)
        return result;
    result = this->probes[6].face.Result();
    if (result == 0)
        return result;
    result = this->probes[7].face.Result();
    if (result == 0)
        return result;
    uint32 probe7_coord = (uint16)this->probes[7].position.xyz.x;
    uint32 probe6_coord = (uint16)this->probes[6].position.xyz.x;
    uint32 dx = probe7_coord - probe6_coord;
    sint32 x = (sint16)dx;
    sint32 absolute_x = x < 0 ? -x : x;
    probe7_coord = (uint16)this->probes[7].position.xyz.y;
    probe6_coord = (uint16)this->probes[6].position.xyz.y;
    uint32 dy = probe7_coord - probe6_coord;
    sint32 y = (sint16)dy;
    sint32 absolute_y = y < 0 ? -y : y;
    probe7_coord = (uint16)this->probes[7].position.xyz.z;
    probe6_coord = (uint16)this->probes[6].position.xyz.z;
    uint32 dz = probe7_coord - probe6_coord;
    sint32 z = (sint16)dz;
    sint32 absolute_z = z < 0 ? -z : z;
    sint32 ax = (sint16)absolute_x;
    sint32 ay = (sint16)absolute_y;
    sint32 az = (sint16)absolute_z;
    sint32 smallest = ax;
    sint32 middle = ay;
    sint32 largest = az;
    if (ax < ay)
    {
        if (az < ax)
        {
            smallest = az;
            middle = ax;
            largest = ay;
        }
        else if (az < ay)
        {
            middle = az;
            largest = ay;
        }
    }
    else if (az < ay)
    {
        smallest = az;
        middle = ay;
        largest = ax;
    }
    else if (az < ax)
    {
        smallest = ay;
        middle = az;
        largest = ax;
    }
    else
    {
        smallest = ay;
        middle = ax;
    }
    sint32 weighted = largest * 30 + middle * 12 + smallest * 9;
    sint32 divisor = (weighted >= 0 ? weighted : weighted + 7) >> 3;
    if (divisor != 0)
    {
        x = (sint16)(x * 16384 / divisor);
        y = (sint16)(y * 16384 / divisor);
        z = (sint16)(z * 16384 / divisor);
    }
    sint32 nx = probes[6].normal.xyz.x;
    sint32 ny = probes[6].normal.xyz.y;
    sint32 nz = probes[6].normal.xyz.z;
    uint32 cross_z = (uint32)(nx * y) - (uint32)(ny * x);
    cross_z = (uint32)((sint32)cross_z >> 12);
    uint32 cross_x = (uint32)(ny * z) - (uint32)(nz * y);
    cross_x = (uint32)((sint32)cross_x >> 12);
    uint32 cross_y = (uint32)(nx * z) - (uint32)(nz * x);
    cross_y = 0 - (uint32)((sint32)cross_y >> 12);
    const sint16 cross[3] = {(sint16)cross_x, (sint16)cross_y, (sint16)cross_z};
    ObjectPose &pose = player_lifecycle.default_slot.state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 left = probes[6].position.component[axis];
        sint32 right = probes[7].position.component[axis];
        uint16 midpoint = (uint16)(right + ((left - right) >> 1));
        sint32 component = cross[axis];
        sint64 product = (sint64)component * 0x2e8ba2e9;
        sint32 high = (sint32)(product >> 32);
        sint32 offset = (high >> 3) - (component >> 31);
        pose.pos.component[axis] = (sint16)(midpoint + offset);
    }
    steering = &this->ActiveProbe();
    steering->face = this->probes[6].face;
    result = steering->face.Result();
    for (uint32 axis = 0; axis < 4; ++axis)
    {
        steering->normal.component[axis] = this->probes[6].normal.component[axis];
    }
    return result;
}

uint32 PlayerLifecycle::TraceOuterProbes(const TerrainHeader &terrain, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800708fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x60;
    CollisionQuery query = {};
    query.flags = 0x5f;
    query.source = &default_slot;
    for (uint32 index = 0; index < 4; ++index)
    {
        PlayerContactProbe &rec = this->probes[index + 6];
        query.point = rec.position.component;
        query.origin = this->probes[index + 2].position.component;
        col_state.QueryObjectBuckets(query, &game_progress, frame);
        uint32 kind = query.kind;
        if (kind == 3)
        {
            uint32 hit = query.primitive;
            rec.face = SupportFace::FromFile(hit);
            hit = query.primitive;
            const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
            uint32 normal = (uint32)level_res.CollisionFace(hit).normal;
            col_state.DecodeNormal(normal, ns, rec.normal.component);
        }
        else if (kind == 2 || kind == 5)
        {
            rec.face = kind == 2 ? SupportFace::FromFile(query.primitive) : SupportFace::Box();
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                rec.normal.component[axis] = query.normal.component[axis];
            }
        }
        else if (kind == 0)
        {
            rec.face = SupportFace();
            rec.normal.xyz.x = (sint16)(0);
            rec.normal.xyz.y = (sint16)(0);
            rec.normal.xyz.z = (sint16)(0);
        }
    }
    for (uint32 index = 0; index < 4; ++index)
    {
        PlayerContactProbe &rec = this->probes[index + 6];
        if (rec.face.Empty())
        {
            query.point = this->probes[index + 10].position.component;
            query.origin = rec.initial_pos.component;
            col_state.QueryObjectBuckets(query, &game_progress, frame);
            uint32 kind = query.kind;
            if (kind == 3)
            {
                uint32 hit = query.primitive;
                rec.face = SupportFace::FromFile(hit);
                hit = query.primitive;
                const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
                uint32 normal = (uint32)level_res.CollisionFace(hit).normal;
                col_state.DecodeNormal(normal, ns, rec.normal.component);
            }
            else if (kind == 2 || kind == 5)
            {
                rec.face = kind == 2 ? SupportFace::FromFile(query.primitive) : SupportFace::Box();
                for (uint32 axis = 0; axis < 4; ++axis)
                {
                    rec.normal.component[axis] = query.normal.component[axis];
                }
            }
            else if (kind == 0)
            {
                rec.face = SupportFace();
                rec.normal.xyz.x = (sint16)(0);
                rec.normal.xyz.y = (sint16)(0);
                rec.normal.xyz.z = (sint16)(0);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 position = (uint16)query.point[axis];
                rec.position.component[axis] = (sint16)(position);
            }
        }
    }
    return 0;
}

uint32 PlayerLifecycle::TracePlayerProbes(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80070b54, "SLUS_008.06");
    uint32 frame = guest_stack - 0xb0;
    CollisionQuery query = {};
    ObjectSlot *view = game_progress.level_bindings.player;
    const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
    ObjectSlot::Checked(view);
    uint32 attempt = 0;
    const SVECTOR contact_delta = {};
    MATRIX local_matrix;
    SetMatrixScaleFlag(local_matrix, 0);
    for (;;)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        const sint16 *src_angles = player->state.render.pose.angles.component;
        BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], local_matrix);
        PlayerContactProbe *state = &this->ActiveProbe();
        if (!state->face.Empty())
        {
            uint32 component = (uint16)state->normal.xyz.x;
            local_matrix.m[0][2] = (sint16)component;
            component = (uint16)state->normal.xyz.y;
            local_matrix.m[1][2] = (sint16)component;
            component = (uint16)state->normal.xyz.z;
            local_matrix.m[2][2] = (sint16)component;
        }
        for (uint32 index = 0; index < 14; ++index)
        {
            PlayerContactProbe &rec = this->probes[index];
            SVECTOR offset_vector;
            memcpy(&offset_vector, rec.offset.component, sizeof(offset_vector));
            SVECTOR rotated_offset;
            ApplyMatrixSV(&local_matrix, &offset_vector, &rotated_offset);
            rec.position.xyz.x = rotated_offset.vx;
            rec.position.xyz.y = rotated_offset.vy;
            rec.position.xyz.z = rotated_offset.vz;
            player = &player_lifecycle.default_slot;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 component = (uint16)rec.position.component[axis];
                uint32 position = (uint16)player->state.render.pose.pos.component[axis];
                rec.position.component[axis] = (sint16)(component + position);
            }
        }
        uint32 column = (uint16)local_matrix.m[0][2];
        state = &this->ActiveProbe();
        uint32 origin = (uint16)state->position.xyz.x;
        state->position.xyz.x = (sint16)(origin - (uint32)((sint32)(column << 16) >> 21));
        column = (uint16)local_matrix.m[1][2];
        origin = (uint16)state->position.xyz.y;
        state->position.xyz.y = (sint16)(origin - (uint32)((sint32)(column << 16) >> 21));
        column = (uint16)local_matrix.m[2][2];
        origin = (uint16)state->position.xyz.z;
        state->position.xyz.z = (sint16)(origin - (uint32)((sint32)(column << 16) >> 21));
        uint32 flags = player->state.render.flags;
        player->state.render.flags = flags | 0x40;
        for (uint32 index = 0; index < 14; ++index)
        {
            PlayerContactProbe &rec = this->probes[index];
            uint32 x = (uint16)rec.position.xyz.x;
            uint32 y = (uint16)rec.position.xyz.y;
            uint32 z = (uint16)rec.position.xyz.z;
            rec.initial_pos.xyz.x = (sint16)(x);
            rec.initial_pos.xyz.y = (sint16)(y);
            rec.initial_pos.xyz.z = (sint16)(z);
        }
        state = &this->ActiveProbe();
        state->face = SupportFace();
        player = &player_lifecycle.default_slot;
        query.point = state->position.component;
        query.origin = this->probes[0].position.component;
        query.flags = 0x7f;
        query.source = player;
        col_state.QueryObjectBuckets(query, &game_progress, frame);
        this->DispatchPlayerContact(query.kind, query.primitive, query.target, query.point, contact_delta, frame);
        uint32 kind = query.kind;
        if (kind == 3)
        {
            state = &this->ActiveProbe();
            uint32 face = query.primitive;
            state->face = SupportFace::FromFile(face);
            face = query.primitive;
            const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
            uint32 normal = (uint32)level_res.CollisionFace(face).normal;
            col_state.DecodeNormal(normal, ns, state->normal.component);
        }
        else if (kind == 2 || kind == 5)
        {
            state = &this->ActiveProbe();
            state->face = kind == 2 ? SupportFace::FromFile(query.primitive) : SupportFace::Box();
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                state->normal.component[axis] = query.normal.component[axis];
            }
        }
        else if (kind == 0)
        {
            state = &this->ActiveProbe();
            state->face = SupportFace();
            state->normal.xyz.x = 0;
            state->normal.xyz.y = 0;
            state->normal.xyz.z = 0;
        }
        this->TraceOuterProbes(terrain, frame);
        PlayerRotations &rots = asset.rots;
        state = &this->ActiveProbe();
        if (state->face.Empty())
        {
            rots.commands[1].x = 0;
            rots.commands[0].x = 0;
            rots.commands[0].y = 0;
        }
        else
        {
            sint16 dirs[3][3];
            uint32 component = (uint16)state->normal.xyz.x;
            dirs[0][0] = (sint16)component;
            component = (uint16)state->normal.xyz.y;
            dirs[0][1] = (sint16)component;
            component = (uint16)state->normal.xyz.z;
            dirs[0][2] = (sint16)component;
            uint32 midpoint67[3];
            uint32 midpoint89[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 even_probe_coord = (uint32)this->probes[6].position.component[axis];
                uint32 odd_probe_coord = (uint32)this->probes[7].position.component[axis];
                uint32 base = (uint16)this->probes[7].position.component[axis];
                uint32 difference = even_probe_coord - odd_probe_coord;
                midpoint67[axis] = base + (uint32)((sint32)difference >> 1);
                dirs[1][axis] = (sint16)midpoint67[axis];
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                origin = (uint16)state->position.component[axis];
                midpoint67[axis] -= origin;
                dirs[1][axis] = (sint16)midpoint67[axis];
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 even_probe_coord = (uint32)this->probes[8].position.component[axis];
                uint32 odd_probe_coord = (uint32)this->probes[9].position.component[axis];
                uint32 base = (uint16)this->probes[9].position.component[axis];
                uint32 difference = even_probe_coord - odd_probe_coord;
                midpoint89[axis] = base + (uint32)((sint32)difference >> 1);
                dirs[2][axis] = (sint16)midpoint89[axis];
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                origin = (uint16)state->position.component[axis];
                midpoint89[axis] -= origin;
                dirs[2][axis] = (sint16)midpoint89[axis];
            }
            for (uint32 pass = 0; pass < 2; ++pass)
            {
                sint16 *local = dirs[pass + 1];
                sint32 absolute_x = pass == 0 ? (sint16)midpoint67[0] : local[0];
                sint32 absolute_y = pass == 0 ? (sint16)midpoint67[1] : local[1];
                sint32 absolute_z = pass == 0 ? (sint16)midpoint67[2] : local[2];
                if (absolute_x < 0)
                    absolute_x = -absolute_x;
                if (absolute_y < 0)
                    absolute_y = -absolute_y;
                if (absolute_z < 0)
                    absolute_z = -absolute_z;
                sint32 minimum = (sint16)absolute_x;
                sint32 middle = (sint16)absolute_y;
                sint32 maximum = (sint16)absolute_z;
                if (minimum > middle)
                {
                    sint32 temporary = minimum;
                    minimum = middle;
                    middle = temporary;
                }
                if (middle > maximum)
                {
                    sint32 temporary = middle;
                    middle = maximum;
                    maximum = temporary;
                }
                if (minimum > middle)
                {
                    sint32 temporary = minimum;
                    minimum = middle;
                    middle = temporary;
                }
                sint32 length = (30 * maximum + 12 * middle + 9 * minimum) / 8;
                if (length != 0)
                {
                    uint32 numerator = (uint32)local[0] << 14;
                    uint32 x = (uint32)((sint32)numerator / length);
                    numerator = (uint32)local[1] << 14;
                    uint32 y = (uint32)((sint32)numerator / length);
                    numerator = (uint32)local[2] << 14;
                    uint32 z = (uint32)((sint32)numerator / length);
                    local[0] = (sint16)x;
                    local[1] = (sint16)y;
                    local[2] = (sint16)z;
                }
            }
            if (!this->probes[6].face.Empty() && !this->probes[7].face.Empty())
            {
                uint32 angle = AngleBetweenDirections(dirs[0], dirs[1]);
                rots.commands[1].x = (sint16)(angle - 0x400);
            }
            else
            {
                rots.commands[1].x = 0;
            }
            if (!this->probes[8].face.Empty() && !this->probes[9].face.Empty())
            {
                uint32 angle = AngleBetweenDirections(dirs[0], dirs[2]);
                uint32 previous = (uint16)rots.commands[1].x;
                angle -= 0x400;
                rots.commands[1].x = (sint16)(previous + angle);
                rots.commands[0].x = (sint16)(0 - angle);
            }
            state = &this->ActiveProbe();
            rots.commands[0].y = 0;
            player = &player_lifecycle.default_slot;
            sint32 target = state->position.xyz.x;
            sint32 current = player->state.render.pose.pos.xyz.x;
            sint32 delta = current - target;
            if (delta < 0)
                delta = -delta;
            if (delta >= 5)
            {
                state = &this->ActiveProbe();
                player = &player_lifecycle.default_slot;
                component = (uint16)state->position.xyz.x;
                player->state.render.pose.pos.xyz.x = (sint16)component;
            }
            for (uint32 axis = 1; axis < 3; ++axis)
            {
                player = &player_lifecycle.default_slot;
                state = &this->ActiveProbe();
                current = player->state.render.pose.pos.component[axis];
                target = state->position.component[axis];
                delta = current - target;
                if (delta < 0)
                    delta = -delta;
                if (delta >= 5)
                {
                    state = &this->ActiveProbe();
                    player = &player_lifecycle.default_slot;
                    component = (uint16)state->position.component[axis];
                    player->state.render.pose.pos.component[axis] = (sint16)component;
                }
            }
        }
        player = &player_lifecycle.default_slot;
        flags = player->state.render.flags;
        state = &this->ActiveProbe();
        player->state.render.flags = flags & 0xffffffbf;
        uint32 result = state->face.Result();
        if (result != 0 || attempt > 0)
            return result;
        this->RecoverContactFromProbePair();
        ++attempt;
        if (attempt >= 2)
            return 0;
    }
}

uint32 PlayerLifecycle::UsesSurfaceRotation(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80071490, "SLUS_008.06");
    if ((ObjectSlot::Checked(event_slot).state.behavior.player.flags & 0x10000000) != 0)
        return 1;
    PlayerContactProbe *scratch = &this->ActiveProbe();
    SupportFace face = scratch->face;
    if (face.Empty())
        return 0;
    return (face.Material() & 0xf) == 4 ? 1 : 0;
}

void PlayerLifecycle::WriteContactPosition(ObjectSlot *event_slot, CameraContact &contact)
{
    FUNCTION_MARKER(0x800714e0, "SLUS_008.06");
    const ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    contact.radius = 0x50;
    if (this->UsesSurfaceRotation(event_slot) != 0)
    {
        uint16 normal[3];
        uint16 scaled[3];
        const PlayerContactProbe &probe = ActiveProbe();
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            normal[axis] = (uint16)probe.normal.component[axis];
        }
        ScaleVectorToLength(scaled, (uint32)(sint16)contact.radius, normal[0], normal[1], normal[2]);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            contact.position[axis] = (uint16)(scaled[axis] + (uint16)actor.pose.pos.component[axis]);
        }
    }
    else
    {
        contact.position[0] = (uint16)actor.pose.pos.xyz.x;
        contact.position[1] = (uint16)actor.pose.pos.xyz.y;
        contact.position[2] = (uint16)(actor.pose.pos.xyz.z + 0x80);
    }
}

uint32 PlayerLifecycle::GetPreviousContactNormal(sint16 *output)
{
    FUNCTION_MARKER(0x800715bc, "SLUS_008.06");
    PlayerContactProbe *state = &player_lifecycle.ActiveProbe();
    if (state->prev_face.Empty())
    {
        output[0] = (sint16)0;
        output[1] = (sint16)0;
        output[2] = (sint16)0x1000;
        return 1;
    }
    uint32 previous = ((uint16)state->normal.xyz.x | ((uint32)(uint16)state->normal.xyz.y << 16));
    uint32 current = ((uint16)state->prev_n.xyz.x | ((uint32)(uint16)state->prev_n.xyz.y << 16));
    if (previous == current)
    {
        sint32 prev_z = state->normal.xyz.z;
        sint32 cur_z = state->prev_n.xyz.z;
        if (prev_z == cur_z)
            return 0;
    }
    uint32 value = (uint16)state->prev_n.xyz.x;
    output[0] = (sint16)value;
    value = (uint16)state->prev_n.xyz.y;
    output[1] = (sint16)value;
    value = (uint16)state->prev_n.xyz.z;
    output[2] = (sint16)value;
    return 1;
}

uint32 PlayerLifecycle::SetHeadingFromSegment(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80071640, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    SVECTOR direction;
    const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(actor.matrices);
    direction.vx = seg.m[0][0];
    direction.vy = seg.m[1][0];
    direction.vz = 0;
    sint32 x = direction.vx;
    sint32 y = direction.vy;
    sint32 absolute_x = x < 0 ? -x : x;
    sint32 absolute_y = y < 0 ? -y : y;
    sint32 smallest = absolute_x;
    sint32 narrowed_x = (sint16)absolute_x;
    sint32 narrowed_y = (sint16)absolute_y;
    sint32 middle = absolute_y;
    sint32 largest = 0;
    if (narrowed_x < narrowed_y)
    {
        if (narrowed_x > 0)
        {
            smallest = 0;
            largest = absolute_y;
            middle = absolute_x;
        }
        else if (narrowed_y > 0)
        {
            largest = absolute_y;
            middle = 0;
        }
    }
    else
    {
        smallest = 0;
        if (narrowed_y > 0)
            largest = absolute_x;
        else
        {
            smallest = absolute_y;
            if (narrowed_x > 0)
            {
                largest = absolute_x;
                middle = 0;
            }
            else
                middle = absolute_x;
        }
    }
    sint32 weighted = (sint16)largest * 30 + (sint16)middle * 12 + (sint16)smallest * 9;
    sint32 divisor = (weighted >= 0 ? weighted : weighted + 7) >> 3;
    if (divisor != 0)
    {
        sint32 normalized_x = direction.vx * 16384 / divisor;
        sint32 normalized_y = direction.vy * 16384 / divisor;
        sint32 normalized_z = direction.vz * 16384 / divisor;
        direction.vx = (sint16)normalized_x;
        direction.vy = (sint16)normalized_y;
        direction.vz = (sint16)normalized_z;
    }
    x = direction.vx;
    y = direction.vy;
    MATRIX local_matrix;
    sint16 angles[4];
    local_matrix.m[0][0] = (sint16)x;
    local_matrix.m[0][1] = (sint16)(0 - (uint32)y);
    local_matrix.m[0][2] = 0;
    local_matrix.m[1][0] = (sint16)y;
    local_matrix.m[1][1] = (sint16)x;
    local_matrix.m[1][2] = 0;
    local_matrix.m[2][0] = 0;
    local_matrix.m[2][1] = 0;
    local_matrix.m[2][2] = 0x1000;
    MatrixToEulerAngles(local_matrix, angles, 0x15);
    uint32 result = (uint32)angles[2];
    PlayerMovement &motion_state = asset.runtime.movement;
    motion_state.heading.current = (sint16)(result);
    motion_state.heading.requested = (sint16)(result);
    return result;
}

uint32 PlayerLifecycle::ApplySurfaceRotation(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80071834, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if (this->UsesSurfaceRotation(event_slot) != 0)
    {
        MATRIX *camera_matrix = game_progress.camera_matrices.PrimaryRotation();
        PlayerContactProbe *state = &this->ActiveProbe();
        sint16 *direction = state->normal.component;
        sint16 reference[3];
        if (this->GetPreviousContactNormal(reference) != 0)
            game_progress.AlignCameraToSurface(direction, reference);
        MATRIX local_matrix;
        SetIdentityRotation(local_matrix);
        uint32 angle = (uint32)motion_state.heading.current;
        RotateMatrixRowsZ(angle, local_matrix);
        SetMatrixScaleFlag(local_matrix, 0);
        MulMatrix0(camera_matrix, &local_matrix, &local_matrix);
        return MatrixToEulerAngles(local_matrix, actor.pose.angles.component, 0x15);
    }
    PlayerContactProbe *state = &this->ActiveProbe();
    uint32 result = state->face.Result();
    if (result != 0)
    {
        this->ClearPlayerContacts(event_slot);
        this->SetHeadingFromSegment(event_slot);
        result = (uint16)motion_state.heading.current;
        actor.pose.angles.euler.z = (sint16)result;
    }
    return result;
}

uint32 PlayerLifecycle::SetHeadingFromSurface(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007193c, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint16 dirs[3][3];
    SegmentMatrixSlot matrix = actor.matrices;
    uint32 column_x = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[0][0];
    dirs[0][0] = (sint16)column_x;
    matrix = actor.matrices;
    uint32 column_y = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[1][0];
    dirs[0][1] = (sint16)column_y;
    matrix = actor.matrices;
    PlayerContactProbe *state = &this->ActiveProbe();
    uint32 column_z = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[2][0];
    dirs[0][2] = (sint16)column_z;
    sint16 *direction = state->normal.component;
    uint32 dir_x = (uint32)direction[0];
    uint32 dot = (uint32)(sint32)(sint16)column_x * dir_x;
    uint32 component = (uint32)direction[1];
    dot += (uint32)(sint32)(sint16)column_y * component;
    component = (uint32)direction[2];
    dot += (uint32)(sint32)(sint16)column_z * component;
    dot = (uint32)((sint32)dot >> 12);
    uint32 product = dot * dir_x;
    uint32 x = column_x - (uint32)((sint32)product >> 12);
    dirs[0][0] = (sint16)x;
    component = (uint32)direction[1];
    product = dot * component;
    uint32 y = column_y - (uint32)((sint32)product >> 12);
    dirs[0][1] = (sint16)y;
    component = (uint32)direction[2];
    product = dot * component;
    uint32 z = column_z - (uint32)((sint32)product >> 12);
    dirs[0][2] = (sint16)z;
    bool special_mode = false;
    for (uint32 pass = 0; pass < 3; ++pass)
    {
        sint16 *local = dirs[0];
        if (pass == 1)
        {
            uint32 first_y = (uint32)dirs[0][1];
            component = (uint32)direction[2];
            product = first_y * component;
            uint32 first_z = (uint32)dirs[0][2];
            component = (uint32)direction[1];
            uint32 difference = product - first_z * component;
            uint32 first_x = (uint32)dirs[0][0];
            x = (uint32)((sint32)difference >> 12);
            dirs[1][0] = (sint16)x;
            component = (uint32)direction[2];
            product = first_x * component;
            component = (uint32)direction[0];
            difference = product - first_z * component;
            y = 0 - (uint32)((sint32)difference >> 12);
            dirs[1][1] = (sint16)y;
            component = (uint32)direction[1];
            product = first_x * component;
            component = (uint32)direction[0];
            difference = product - first_y * component;
            z = (uint32)((sint32)difference >> 12);
            dirs[1][2] = (sint16)z;
            local = dirs[1];
        }
        else if (pass == 2)
        {
            if (game_progress.camera_modes.ViewMode() != 1)
                break;
            special_mode = true;
            uint32 dir_z = (uint32)direction[2];
            component = (uint32)direction[0];
            product = dir_z * component;
            x = 0 - (uint32)((sint32)product >> 12);
            dirs[2][0] = (sint16)x;
            component = (uint32)direction[1];
            product = dir_z * component;
            y = 0 - (uint32)((sint32)product >> 12);
            dirs[2][1] = (sint16)y;
            component = (uint32)direction[2];
            product = dir_z * component;
            z = 0x1000 - (uint32)((sint32)product >> 12);
            dirs[2][2] = (sint16)z;
            local = dirs[2];
        }
        sint32 absolute_x = (sint16)x;
        sint32 absolute_y = (sint16)y;
        sint32 absolute_z = (sint16)z;
        if (absolute_x < 0)
            absolute_x = -absolute_x;
        if (absolute_y < 0)
            absolute_y = -absolute_y;
        if (absolute_z < 0)
            absolute_z = -absolute_z;
        sint32 minimum = (sint16)absolute_x;
        sint32 middle = (sint16)absolute_y;
        sint32 maximum = (sint16)absolute_z;
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        if (middle > maximum)
        {
            sint32 temporary = middle;
            middle = maximum;
            maximum = temporary;
        }
        if (minimum > middle)
        {
            sint32 temporary = minimum;
            minimum = middle;
            middle = temporary;
        }
        sint32 length = (30 * maximum + 12 * middle + 9 * minimum) / 8;
        if (length != 0)
        {
            uint32 numerator = (uint32)local[0] << 14;
            uint32 normalized_x = (uint32)((sint32)numerator / length);
            numerator = (uint32)local[1] << 14;
            uint32 normalized_y = (uint32)((sint32)numerator / length);
            numerator = (uint32)local[2] << 14;
            uint32 normalized_z = (uint32)((sint32)numerator / length);
            local[0] = (sint16)normalized_x;
            local[1] = (sint16)normalized_y;
            local[2] = (sint16)normalized_z;
        }
    }
    uint32 result;
    if (special_mode)
    {
        uint32 angle = AngleBetweenDirections(dirs[1], dirs[2]);
        result = (uint32)((sint32)(angle << 16) >> 16) + 0x1800;
    }
    else
    {
        MATRIX local_matrix;
        sint16 angles[4];
        uint32 second_x = (uint16)dirs[1][0];
        uint32 first_x = (uint16)dirs[0][0];
        local_matrix.m[0][1] = (sint16)second_x;
        uint32 first_y = (uint16)dirs[0][1];
        local_matrix.m[0][0] = (sint16)first_x;
        dir_x = (uint16)direction[0];
        uint32 second_y = (uint16)dirs[1][1];
        local_matrix.m[1][0] = (sint16)first_y;
        local_matrix.m[1][1] = (sint16)second_y;
        local_matrix.m[0][2] = (sint16)dir_x;
        uint32 dir_y = (uint16)direction[1];
        uint32 first_z = (uint16)dirs[0][2];
        uint32 second_z = (uint16)dirs[1][2];
        local_matrix.m[2][0] = (sint16)first_z;
        local_matrix.m[2][1] = (sint16)second_z;
        local_matrix.m[1][2] = (sint16)dir_y;
        uint32 dir_z = (uint16)direction[2];
        local_matrix.m[2][2] = (sint16)dir_z;
        MatrixToEulerAngles(local_matrix, angles, 0x15);
        result = (uint32)angles[2];
    }
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.heading.current = (sint16)(result);
    motion_state.heading.requested = (sint16)(result);
    return result;
}

uint32 PlayerLifecycle::CombineProbeNormals(sint16 output[3])
{
    FUNCTION_MARKER(0x8007225c, "SLUS_008.06");
    uint32 found = 0;
    output[0] = (sint16)(0);
    output[1] = (sint16)(0);
    output[2] = (sint16)(0);
    for (uint32 row = 0; row < 10; ++row)
    {
        const PlayerContactProbe &rec = this->probes[row];
        if (!rec.face.Empty())
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 sum = (uint16)output[axis];
                uint32 value = (uint16)rec.normal.component[axis];
                output[axis] = (sint16)(sum + value);
            }
            found = 1;
        }
    }
    if (found == 0)
        return 0;
    sint32 x = output[0];
    sint32 y = output[1];
    sint32 z = output[2];
    sint32 min_component = (sint16)(x < 0 ? -x : x);
    sint32 mid_component = (sint16)(y < 0 ? -y : y);
    sint32 max_component = (sint16)(z < 0 ? -z : z);
    if (min_component > mid_component)
    {
        sint32 swap_component = min_component;
        min_component = mid_component;
        mid_component = swap_component;
    }
    if (mid_component > max_component)
    {
        sint32 swap_component = mid_component;
        mid_component = max_component;
        max_component = swap_component;
    }
    if (min_component > mid_component)
    {
        sint32 swap_component = min_component;
        min_component = mid_component;
        mid_component = swap_component;
    }
    sint32 divisor = (max_component * 30 + mid_component * 12 + min_component * 9) / 8;
    if (divisor != 0)
    {
        uint32 x_bits = (uint32)output[0] << 14;
        uint32 x_result = (uint32)((sint32)x_bits / divisor);
        uint32 y_bits = (uint32)output[1] << 14;
        uint32 y_result = (uint32)((sint32)y_bits / divisor);
        uint32 z_bits = (uint32)output[2] << 14;
        uint32 z_result = (uint32)((sint32)z_bits / divisor);
        output[0] = (sint16)(x_result);
        output[1] = (sint16)(y_result);
        output[2] = (sint16)(z_result);
    }
    return found;
}

uint32 PlayerLifecycle::ClearPlayerContacts(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800726FC, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerContactProbe *owner = &this->ActiveProbe();
    game_progress.camera_matrices.ResetSurfaceRotation(owner->prev_n.component);
    asset.rots.commands[1].x = (sint16)(0);
    asset.rots.commands[0].x = (sint16)(0);
    asset.rots.commands[0].y = (sint16)(0);
    player_motion.action = 0x01000000;
    actor.pose.angles.euler.x = 0;
    actor.pose.angles.euler.y = 0;
    player_motion.mode = 0;
    actor.pose.animation = 38;
    actor.pose.frame = 0;
    for (uint32 index = 0; index < 8; ++index)
    {
        this->probes[index + 6].face = SupportFace();
    }
    owner->prev_face = SupportFace();
    owner->face = SupportFace();
    return 0x80099eb0;
}

uint32 PlayerLifecycle::ValidatePlayerContacts(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800727a4, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x38;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    // contact validation order at 0x800a0294
    static const uint32 selectors[3] = {1, 6, 7};
    for (uint32 attempt = 0; attempt < 2; ++attempt)
    {
        motion_state.flags = (uint16)(motion_state.flags & 0xff80);
        this->TracePlayerProbes(frame);
        for (uint32 selector = 0; selector < 3; ++selector)
        {
            uint32 index = selectors[selector];
            SupportFace face = this->probes[index].face;
            bool valid = false;
            if (!face.Empty())
            {
                uint32 attributes = face.Material();
                bool inspect = true;
                if ((attributes & 1) == 0)
                {
                    inspect = (game_progress.level_bindings.Level().SurfaceMaterial(attributes).flags & 1) == 0;
                    if (inspect)
                        index = selectors[selector];
                }
                if (inspect)
                {
                    face = this->probes[index].face;
                    uint32 shape = face.Material() & 0xf;
                    valid = shape == 4 || shape != 2;
                }
            }
            if (!valid)
                motion_state.flags = (uint16)(motion_state.flags | 0x420);
        }
        if ((motion_state.flags & 0x20) == 0)
            break;
        uint32 x = (uint16)actor.prev_pose.pos.xyz.x;
        uint32 y = (uint16)actor.prev_pose.pos.xyz.y;
        uint32 z = (uint16)actor.prev_pose.pos.xyz.z;
        actor.pose.pos.xyz.x = (sint16)x;
        actor.pose.pos.xyz.y = (sint16)y;
        actor.pose.pos.xyz.z = (sint16)z;
        uint32 rotation = (uint16)asset.runtime.interactions.prev_angles.euler.x;
        PlayerContactProbe *work = &this->ActiveProbe();
        actor.pose.angles.euler.x = (sint16)rotation;
        actor.pose.angles.euler.y = (sint16)((uint16)asset.runtime.interactions.prev_angles.euler.y);
        actor.pose.angles.euler.z = (sint16)((uint16)asset.runtime.interactions.prev_angles.euler.z);
        work->face = asset.prev_face;
        if (!asset.prev_face.Empty())
        {
            work->normal.xyz.x = (sint16)((uint16)asset.runtime.interactions.prev_n.xyz.x);
            work->normal.xyz.y = (sint16)((uint16)asset.runtime.interactions.prev_n.xyz.y);
            work->normal.xyz.z = (sint16)((uint16)asset.runtime.interactions.prev_n.xyz.z);
        }
        uint32 end = (uint16)asset.runtime.tuning.speed.count;
        uint32 key = (uint16)motion_state.speed_limit;
        motion_state.speed_idx = (sint16)(end - 1);
        motion_state.speed_counter = (sint16)(key - 1);
        if (actor.pose.animation == 0xc)
        {
            actor.pose.frame = 0;
            actor.pose.animation = 0xe;
        }
    }
    PlayerContactProbe *work = &this->ActiveProbe();
    uint32 result = work->face.Result();
    asset.prev_face = work->face;
    if (result != 0)
    {
        asset.runtime.interactions.prev_n.xyz.x = (sint16)((uint16)work->normal.xyz.x);
        asset.runtime.interactions.prev_n.xyz.y = (sint16)((uint16)work->normal.xyz.y);
        result = (uint16)work->normal.xyz.z;
        asset.runtime.interactions.prev_n.xyz.z = (sint16)(result);
    }
    return result;
}

uint32 PlayerLifecycle::ApplyHitReaction(ObjectSlot *event_slot, ObjectSlot *player, uint32 mode, uint32 apply_vel)
{
    FUNCTION_MARKER(0x80073854, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 object_y = actor.pose.pos.xyz.y;
    sint32 player_y = ObjectSlot::Checked(player).state.render.pose.pos.xyz.y;
    uint32 delta_y = (uint32)object_y - (uint32)player_y;
    sint32 object_x = actor.pose.pos.xyz.x;
    sint32 player_x = ObjectSlot::Checked(player).state.render.pose.pos.xyz.x;
    uint32 delta_x = (uint32)object_x - (uint32)player_x;
    uint32 angle = Atan2(delta_y, delta_x);
    if (ObjectSlot::Checked(player).state.behavior.player.mode - 1 < 3)
    {
        asset.runtime.jump.damage_timer = (sint16)(0x3c);
        return 0x3c;
    }
    if (event_slot == player)
        ObjectSlot::Checked(player).state.render.pose.animation = 0x10;
    else
    {
        uint32 difference = (angle - 0x400 - (uint16)asset.runtime.movement.heading.current) & 0xfff;
        uint32 threshold = mode != 0 ? 0x401 : 0x200;
        uint32 animation;
        bool directed = true;
        if (difference < threshold || difference > 0x1000 - threshold)
            animation = 0x2f;
        else if (difference > threshold + 0x400 && difference < threshold + 0x800)
            animation = 0x30;
        else
        {
            animation = (game_random.Next() & 1) != 0 ? 0x10 : 0x2c;
            directed = false;
        }
        ObjectSlot::Checked(player).state.render.pose.animation = (uint16)animation;
        if (directed && apply_vel != 0)
        {
            sint16 direction[3] = {(sint16)delta_x, (sint16)delta_y, 0};
            sint32 x = (sint32)(delta_x << 16) >> 16;
            if (x < 0)
                x = -x;
            sint32 y = (sint32)(delta_y << 16) >> 16;
            if (y < 0)
                y = -y;
            sint32 z = direction[2];
            sint32 smallest = x;
            sint32 middle = y;
            sint32 largest = z;
            sint32 signed_x = (sint32)((uint32)x << 16) >> 16;
            sint32 signed_y = (sint32)((uint32)y << 16) >> 16;
            sint32 signed_z = (sint32)((uint32)z << 16) >> 16;
            if (signed_x < signed_y)
            {
                if (signed_z < signed_x)
                {
                    smallest = z;
                    middle = x;
                    largest = y;
                }
                else if (signed_z < signed_y)
                {
                    middle = z;
                    largest = y;
                }
            }
            else if (signed_z < signed_y)
            {
                smallest = z;
                largest = x;
            }
            else if (signed_z < signed_x)
            {
                smallest = y;
                middle = z;
                largest = x;
            }
            else
            {
                smallest = y;
                middle = x;
            }
            smallest = (sint32)((uint32)smallest << 16) >> 16;
            middle = (sint32)((uint32)middle << 16) >> 16;
            largest = (sint32)((uint32)largest << 16) >> 16;
            sint32 weighted = 30 * largest + 12 * middle + 9 * smallest;
            sint32 length = (weighted < 0 ? weighted + 7 : weighted) >> 3;
            if (length != 0)
            {
                sint32 numerator = (sint32)((uint32)(sint32)direction[0] << 14);
                sint32 normalized_x = numerator / length;
                numerator = (sint32)((uint32)(sint32)direction[1] << 14);
                sint32 normalized_y = numerator / length;
                numerator = (sint32)((uint32)(sint32)direction[2] << 14);
                sint32 normalized_z = numerator / length;
                direction[0] = (sint16)normalized_x;
                direction[1] = (sint16)normalized_y;
                direction[2] = (sint16)normalized_z;
            }
            uint32 component = (uint16)direction[0];
            uint32 velocity = 0 - (uint32)((sint32)(component << 16) >> 22);
            ObjectSlot::Checked(player).state.behavior.player.velocity[0] = velocity;
            component = (uint16)direction[1];
            ObjectSlot::Checked(player).state.behavior.player.velocity[2] = 0;
            velocity = 0 - (uint32)((sint32)(component << 16) >> 22);
            ObjectSlot::Checked(player).state.behavior.player.velocity[1] = velocity;
        }
    }
    ObjectSlot::Checked(player).state.behavior.player.action = 0x4000000;
    uint32 result = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
    ObjectSlot::Checked(player).state.render.pose.frame = 0;
    result &= 0xfffffff7;
    ObjectSlot::Checked(player).state.behavior.player.ability_flags = result;
    asset.runtime.interactions.movement_timer = (sint16)(0);
    ObjectSlot::Checked(player).state.render.model_idx = 0;
    return result;
}

uint32 PlayerLifecycle::LoseHealth()
{
    FUNCTION_MARKER(0x80073d44, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    ObjectSlot *linked = objects.ptbug;
    if (linked != 0)
    {
        uint32 result = linked->state.behavior.ptbug.ReleasePtbug();
        objects.ptbug = 0;
        return result;
    }
    if (asset.runtime.jump.launcher_timer != 0)
        player_lifecycle.RemoveActiveSpitPower(player);
    if ((game_progress.main_flags & 0x40000) != 0 || (sint32)(sint16)game_progress.health_cur != 1)
    {
        if ((game_progress.script_flags & 0x400) == 0)
        {
            uint32 count = game_progress.health_cur;
            game_progress.health_cur = (uint16)(count - 1);
        }
    }
    if ((sint32)(sint16)game_progress.health_cur == 0)
    {
        player = &player_lifecycle.default_slot;
        if ((player->state.behavior.player.flags & 0x80) != 0)
            game_progress.health_cur = (uint16)(1);
        else
            player_lifecycle.CheckDeathHeight(player);
    }
    return game_progress.hud.ShowHealth();
}

uint32 PlayerLifecycle::ResolveHit(ObjectSlot *event_slot, GameProgress *game, uint32 mode, uint32 force, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073e44, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 frame = guest_stack - 0x80;
    uint32 flags = player->state.behavior.player.ability_flags;
    uint32 enabled = 1;
    do
    {
        if ((flags & 0x20) != 0)
            break;
        if (ObjectSlot *mount = objects.mount)
        {
            const ContactPacket contact = {};
            const DamagePacket hit = {};
            ObjectEventHandler target = mount->state.render.event_handler;
            if (!target.Empty())
                target.Invoke(mount, game, 8, StateEventPayload(hit, contact), frame);
            break;
        }
        if (player->state.behavior.player.mode == 6)
        {
            if (objects.powerup != 0)
                enabled = 0;
            else
            {
                game_progress.SetCameraGate(0);
                game_progress.camera_modes.ExitLookMode(frame);
            }
        }
        player = &player_lifecycle.default_slot;
        uint32 activity = player->state.behavior.player.mode;
        if (activity != 0 && activity != 2 && activity != 3 && activity != 1 && activity != 6)
            break;
        if (force == 0)
        {
            player = &player_lifecycle.default_slot;
            if ((player->state.behavior.player.action & 0x52642030u) != 0)
                break;
        }
        if (asset.runtime.interactions.countdown != 0)
            break;
        player = &player_lifecycle.default_slot;
        if ((player->state.behavior.player.action & 0x44000000u) != 0)
            break;
        if (asset.runtime.jump.damage_timer != 0)
            break;
        if (objects.action_object != 0)
            break;
        ApplyHitReaction(event_slot, player, mode, enabled);
        LoseHealth();
        asset.runtime.jump.damage_timer = (sint16)(60);
        voice_stream.RequestRandom(8, 5);
        pad_vibration.StartEffect(0, 1, 0xffffffffu, 0x1000, 0x12, false);
    } while (false);
    return (uint32)(sint32)(sint16)game_progress.health_cur;
}

uint32 PlayerLifecycle::ReceiveHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074044, "SLUS_008.06");
    return ResolveHit(event_slot, game, 0, 0, guest_stack - 0x18);
}

uint32 PlayerLifecycle::ForceContactHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074068, "SLUS_008.06");
    return ResolveHit(event_slot, game, 1, 1, guest_stack - 0x18);
}

uint32 PlayerLifecycle::ForceHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007408c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return ResolveHit(event_slot, game, 1, 1, frame);
}

uint32 PlayerLifecycle::FlattenFromHit(ObjectSlot *event_slot, GameProgress *game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800740bc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 result = (uint32)(sint32)(sint16)game_progress.health_cur;
    uint32 flags = player->state.behavior.player.action;
    if ((flags & 0xc6400000) != 0)
        return result;
    if (asset.runtime.jump.damage_timer != 0)
        return result;
    if (objects.action_object != 0)
        return result;
    sint32 height = player->state.render.pose.pos.xyz.z;
    sint32 target_height = player->state.render.ground_pos.xyz.z;
    if (height - 0x500 >= target_height)
        return result;
    result = ForceHit(player, game, frame);
    if (result == 0)
        return result;
    player->state.render.pose.animation = 0;
    player->state.behavior.player.action = 0x40000000;
    player->state.render.pose.scale.xyz.z = 0;
    asset.runtime.interactions.scale_delay = (sint16)(payload);
    asset.runtime.movement.phase = (sint16)(0);
    uint32 value = (uint16)player->state.render.ground_pos.xyz.z;
    player->state.render.pose.pos.xyz.z = (sint16)value;
    const ObjectPose &pose = player->state.render.pose;
    PlayerInteractions &links = asset.runtime.interactions;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        links.held_pos.component[axis] = pose.pos.component[axis];
    }
    return result;
}

uint32 PlayerLifecycle::StunWithStars(ObjectSlot *event_slot, GameProgress *game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074194, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 result = (uint32)(sint32)(sint16)game_progress.health_cur;
    uint32 flags = player->state.behavior.player.action;
    if ((flags & 0xc6400000) != 0)
        return result;
    if (asset.runtime.jump.damage_timer != 0)
        return result;
    if (objects.action_object != 0)
        return result;
    sint32 height = player->state.render.pose.pos.xyz.z;
    sint32 target_height = player->state.render.ground_pos.xyz.z;
    if (height - 0x500 >= target_height)
        return result;
    result = ForceHit(player, game, frame);
    if (result == 0)
        return result;
    player->SpawnStars(0x14, 0x2000, 0xd, 0x2000, 0x28, frame);
    player->state.render.pose.animation = 0x28;
    player->state.behavior.player.action = 0x400000;
    asset.runtime.interactions.scale_delay = (sint16)(payload);
    asset.runtime.movement.phase = (sint16)(0);
    uint32 new_height = (uint16)player->state.render.ground_pos.xyz.z;
    player->state.render.pose.pos.xyz.z = (sint16)new_height;
    const ObjectPose &pose = player->state.render.pose;
    PlayerInteractions &links = asset.runtime.interactions;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        links.held_pos.component[axis] = pose.pos.component[axis];
    }
    return result;
}

uint32 PlayerLifecycle::LaunchFromHit(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007429c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 result = (uint32)(sint32)(sint16)game_progress.health_cur;
    uint32 flags = player->state.behavior.player.action;
    if (flags == 0x02000000)
        return result;
    result = ForceHit(player, game, frame);
    if (result == 0)
        return result;
    player_lifecycle.BeginKnockback();
    player = &player_lifecycle.default_slot;
    PlayerMovement &motion_state = asset.runtime.movement;
    motion_state.velocity.xyz.x = (sint16)(0);
    motion_state.velocity.xyz.y = (sint16)(0);
    motion_state.velocity.xyz.z = (sint16)(0);
    motion_state.acceleration.xyz.x = (sint16)(0);
    motion_state.acceleration.xyz.y = (sint16)(0);
    motion_state.acceleration.xyz.z = (sint16)(0);
    uint32 height = (uint16)player->state.render.pose.pos.xyz.z;
    player->state.behavior.player.velocity[2] = 0x3c;
    uint32 delta = (uint16)player->state.behavior.player.velocity[2];
    player->state.behavior.player.action = 0x200000;
    player->state.render.pose.animation = 0x2e;
    player->state.render.pose.pos.xyz.z = (sint16)(height + delta);
    uint32 index = (uint16)asset.runtime.tuning.speed.count;
    const PlayerSpeedCurve &table = asset.active_speeds->thresholds;
    index -= 1;
    motion_state.speed_idx = (sint16)(index);
    uint32 value = (uint16)table[(sint16)index];
    motion_state.speed_counter = (sint16)(value - 1);
    return result;
}

uint32 PlayerLifecycle::HandleDamage(ObjectSlot *event_slot, GameProgress *game, const DamagePacket &packet, const ContactPacket *contact, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074380, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (contact && contact->other_kind == 1)
    {
        uint32 desc = contact->other_prim;
        if (level_res.ContactSphere(desc).id == 9)
            return 9;
    }
    uint32 result = ObjectSlot::Checked(event_slot).state.behavior.player.ability_flags & 0x20;
    if (result != 0)
        return result;
    uint32 command = (uint32)packet.kind;
    if (command >= 10)
        return 0x80010000;
    switch (command)
    {
        case 0:
            return ReceiveHit(event_slot, game, frame);
        case 3:
            return FlattenFromHit(event_slot, game, 0x14, frame);
        case 4:
            return StunWithStars(event_slot, game, 0x14, frame);
        case 7:
            return LaunchFromHit(event_slot, game, frame);
        case 8:
            return ForceHit(event_slot, game, frame);
        case 9:
            return ForceContactHit(event_slot, game, frame);
        default:
            return 0x8007445c;
    }
}

uint32 PlayerLifecycle::BeginDeathDelay(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80074598, "SLUS_008.06");
    ObjectSlot::Checked(event_slot).state.behavior.player.mode = 5;
    uint32 mode = game_progress.lives;
    death_delay = mode == 1 ? 0xd4 : 0x5a;
    if ((game_progress.game_flags & 0x20000) != 0)
        death_delay = 0x1e;
    uint32 count = game_progress.level_event_count;
    game_progress.level_event_count = count + 1;
    return voice_stream.Request(0x121, 3);
}

uint32 PlayerLifecycle::UpdatePlayerDeathAnimation(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074600, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x20;
    if ((this->asset.runtime.movement.flags & 1) != 0)
        player_motion.velocity[2] = 0;
    this->SetActionGravity(event_slot, controls);
    ObjectSlot::Checked(event_slot).ApplyPlayerVerticalMotion();
    bool bypass = false;
    bool transition = false;
    if (actor.pose.animation == 0x13)
    {
        if ((sint32)(sint16)game_progress.transition_effect_counter < -1)
            bypass = true;
        else
            transition = true;
    }
    else if ((actor.event_flags & 0x10) != 0 || (player_motion.flags & 4) != 0)
        transition = true;
    else if (actor.pose.frame >= 0x14)
    {
        if ((game_progress.game_flags & 0x200) == 0 && !actor.surface.Present())
            ObjectSlot::Checked(event_slot).StartPlayerDeathScene(frame);
        if (actor.pose.frame >= 0x14)
        {
            game_progress.frame_buffers.SetBackgroundColor(0, 0, 0);
        }
    }
    if (transition)
    {
        uint32 flags = player_motion.flags;
        player_motion.flags = flags | 0x04800000;
        ObjectSlot::Checked(event_slot).StartPlayerDeathScene(frame);
        actor.HoldLastAnimationFrame();
        this->BeginDeathDelay(event_slot);
    }
    if (!bypass && actor.pose.animation != 0x13)
    {
        uint32 flags = actor.event_flags;
        actor.event_flags = flags | 0x02000000;
    }
    uint32 flags = actor.flags;
    uint32 animation = actor.pose.animation;
    actor.flags = flags & 0xfffff7ff;
    if (animation == 0x13)
    {
        if (game_progress.camera_modes.Current() != 2)
        {
            CameraAim &aim = game_progress.camera_aim;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                ApproachCoordinate(aim.position.component[axis], (uint32)actor.pose.pos.component[axis], 0x40);
            }
            uint16 angles[3];
            const sint16 *origin = actor.pose.pos.component;
            ComputeDirectionAngles(angles, aim.position.xyz.x - origin[0], aim.position.xyz.y - origin[1], aim.position.xyz.z - origin[2]);
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                aim.target_angles.component[axis] = (sint16)angles[axis];
            }
            StepTowardAngle(aim.angles.euler.x, (uint32)aim.target_angles.euler.x, 0x40);
            StepTowardAngle(aim.angles.euler.z, (uint32)aim.target_angles.euler.z, 0x40);
        }
    }
    uint32 result = (uint32)this->asset.runtime.travel.air;
    if ((sint32)result >= 0)
        return result;
    game_text_state.QueueLargeDepth(0x140);
    TextFormatOperands operands;
    game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(0x49), 0x60, 0, 0, &operands);
    return game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(0x4a), 0x90, operands.fmt_arg1, operands.fmt_arg2, 0);
}

uint32 PlayerLifecycle::UpdatePlayerDeathDelay(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074888, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x20;
    uint32 flags = game_progress.main_flags;
    game_progress.main_flags = flags | 0x08000000;
    flags = actor.event_flags;
    actor.event_flags = flags | 0x00800000;
    actor.HoldLastAnimationFrame();
    player_lifecycle.UpdatePlayerProps(ObjectSlot::Checked(event_slot));
    uint32 result = this->death_delay - 1;
    this->death_delay = result;
    if ((sint32)result >= 0)
        return result;
    uint32 color = game_progress.level_bindings.Level().background_color[0];
    game_progress.frame_buffers.background.rgbc.r = (uint8)(color);
    color = game_progress.level_bindings.Level().background_color[1];
    game_progress.frame_buffers.background.rgbc.g = (uint8)(color);
    color = game_progress.level_bindings.Level().background_color[2];
    game_progress.frame_buffers.background.rgbc.b = (uint8)(color);
    ObjectSlot::Checked(event_slot).ResolvePlayerDeath(frame);
    flags = actor.event_flags;
    actor.event_flags = flags & 0xff7fffff;
    flags = game_progress.game_flags;
    result = flags & 0xfffdffff;
    game_progress.game_flags = result;
    return result;
}

uint32 PlayerLifecycle::ResetControls()
{
    FUNCTION_MARKER(0x80074b6c, "SLUS_008.06");
    ground_query = SavedGroundQuery();
    uint32 value = game_progress.level_bindings.Level().start_heading;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.heading.current = (sint16)(value);
    value = game_progress.level_bindings.Level().start_heading;
    motion_state.heading.requested = (sint16)(value);
    return value;
}

uint32 PlayerLifecycle::ResetMotion(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80074bd0, "SLUS_008.06");
    ObjectSlot *slot = event_slot;
    if (!slot || slot == &object_pool.timed_slot)
        abort();
    PlayerMotion &player_motion = slot->state.behavior.player;
    uint32 mode = player_motion.flags;
    ObjectRenderState &actor = slot->state.render;
    uint32 flags = actor.flags;
    player_motion.flags = mode & 0x04000080;
    uint32 properties = actor.event_flags;
    actor.flags = flags & 0x18320487;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.event_flags = properties & 0x40;
    flags = actor.flags;
    actor.ground_pos.xyz.y = (sint16)(y);
    player_motion.ability_flags = 0;
    actor.placement = 0;
    actor.matrices.Clear();
    actor.pose.angles.euler.x = 0;
    actor.pose.angles.euler.y = 0;
    actor.ground_pos.xyz.x = (sint16)(x);
    actor.ground_pos.xyz.z = (sint16)(z);
    properties = actor.event_flags;
    flags = (flags & 0xffbff6ff) | 0x480;
    actor.flags = flags;
    actor.event_flags = properties | 0x48;
    actor.flags = flags | 0x20000;
    properties = actor.event_flags;
    actor.event_flags = properties | 0x08000000;
    uint32 rotation = game_progress.level_bindings.Level().start_heading;
    actor.SetUnitScale();
    slot->links.previous = 0;
    actor.pose.angles.euler.z = (sint16)rotation;
    slot->links.next = 0;
    slot->links.category.previous = 0;
    slot->links.category.next = 0;
    slot->links.category_bound = true;
    player_motion.velocity[0] = 0;
    player_motion.velocity[1] = 0;
    player_motion.velocity[2] = 0;
    player_motion.acceleration[2] = 0;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    actor.model_idx = 0;
    actor.tex_time = 0;
    player_motion.mode = 0;
    player_motion.action = 2;
    uint32 index = (uint32)(sint32)asset.runtime.tuning.speed.count;
    const PlayerSpeedCurve &table = asset.active_speeds->horizontal;
    uint32 value = (uint32)(sint32)table[(sint32)index - 1];
    player_motion.speed_limit[0] = value;
    player_motion.speed_limit[1] = value;
    value = (uint32)(sint32)asset.runtime.tuning.physics.vertical_limit;
    const ObjectEventHandler player_handler = {ObjectEventHandler::on_player, 0};
    actor.event_handler = player_handler;
    actor.light_idx = 0;
    actor.anim_accumulator = 0;
    slot->SetDrawHandler(PlayerLifecycle::DrawPlayerProps);
    player_motion.speed_limit[2] = value;
    uint32 desc = actor.resource;
    actor.rot_commands.Bind(asset.rots.commands);
    uint32 model = level_res.Resource(desc)->ModelEntry(0);
    level_res.Model(model).radius = 480;
    desc = actor.resource;
    model = level_res.Resource(desc)->ModelEntry(0);
    LevelModel &player_model = level_res.Model(model);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        player_model.center[axis] = model_defaults.center[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        player_model.half_extent[axis] = model_defaults.half_extent[axis];
    }
    value = model_defaults.half_extent[0];
    actor.half_extent[0] = (uint16)value;
    value = model_defaults.half_extent[1];
    actor.half_extent[1] = (uint16)value;
    value = model_defaults.half_extent[2];
    actor.surface.SetFace(0);
    actor.half_extent[2] = (uint16)value;
    return value;
}

uint32 PlayerLifecycle::PlaceAtLevelStart(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x80074e08, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 saved_pos = game_progress.HasSavedPosition();
    if (saved_pos != 0)
    {
        uint32 value = game_progress.saved_pos[0];
        actor.pose.pos.xyz.x = (sint16)value;
        value = game_progress.saved_pos[1];
        actor.pose.pos.xyz.y = (sint16)value;
        value = game_progress.saved_pos[2];
        actor.pose.pos.xyz.z = (sint16)value;
        value = game_progress.saved_pos[3];
        game_progress.level_bindings.Level().start_heading = (uint16)value;
    }
    else
    {
        uint32 flags = game_progress.main_flags;
        if ((flags & 0x8000) != 0)
        {
            uint32 value = (uint16)game_progress.script_level_vals[4];
            actor.pose.pos.xyz.x = (sint16)value;
            value = (uint16)(game_progress.script_level_vals[4] >> 16);
            actor.pose.pos.xyz.y = (sint16)value;
            value = (uint16)game_progress.script_level_vals[5];
            actor.pose.pos.xyz.z = (sint16)value;
            game_progress.level_bindings.Level().minimum_height = -65536;
        }
        else
        {
            uint32 value = game_progress.level_bindings.Level().start_position[0];
            actor.pose.pos.xyz.x = (sint16)value;
            value = game_progress.level_bindings.Level().start_position[1];
            actor.pose.pos.xyz.y = (sint16)value;
            value = game_progress.level_bindings.Level().start_position[2];
            actor.pose.pos.xyz.z = (sint16)value;
        }
    }
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.prev_pose.pos.xyz.x = (sint16)x;
    actor.prev_pose.pos.xyz.y = (sint16)y;
    actor.prev_pose.pos.xyz.z = (sint16)z;
    return x;
}

uint32 PlayerLifecycle::FinishInitialization()
{
    FUNCTION_MARKER(0x80074f28, "SLUS_008.06");
    default_slot.AllocateAnimation();
    level_res.FindByName((const uint8 *)"intro___");
    return default_slot.ApplyEyeMaterials(0);
}

uint32 PlayerLifecycle::InitializeModel(ObjectSlot *event_slot, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074f64, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = (uint32)(sint32)asset.runtime.tuning.speed.count;
    const PlayerSpeedCurve &table = asset.active_speeds->thresholds;
    sint32 start = asset.runtime.tuning.speed.interval_start;
    uint32 value = (uint16)table[(sint32)index - 1];
    sint32 finish = asset.runtime.tuning.speed.interval_end;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.speed_limit = (sint16)(value);
    sint32 divisor = motion_state.speed_limit;
    sint32 difference = finish - start;
    uint32 interval = divisor != 0 ? (uint32)(difference / divisor) : (difference < 0 ? uint32(1) : uint32(0xffffffff));
    sint32 short_interval = (sint16)(interval & 0xffff);
    uint32 phase = short_interval != 0 ? (uint32)(start / short_interval) : (start < 0 ? uint32(1) : uint32(0xffffffff));
    index = (uint32)(sint32)asset.runtime.tuning.speed.count;
    const PlayerSpeedCurve &dive = asset.swim_speeds.dive_thresholds;
    value = (uint16)dive[(sint32)index - 1];
    motion_state.speed_interval = (sint16)(interval);
    motion_state.speed_threshold = (sint16)(value);
    motion_state.speed_phase = (sint16)(phase);
    asset.rots.commands[1].x = (sint16)(0);
    asset.rots.commands[2].x = (sint16)(0);
    asset.rots.commands[0].x = (sint16)(0);
    asset.rots.commands[0].y = (sint16)(0);
    motion_state.flags = (uint16)(145);
    objects.ride = 0;
    objects.powerup = 0;
    asset.runtime.equipment.powerup_seg = (sint16)(0);
    objects.ptbug = 0;
    objects.mount = 0;
    objects.look_target = 0;
    motion_state.speed_counter = (sint16)(0);
    motion_state.input_heading = (sint16)(0);
    asset.runtime.body.speed_scale = (sint16)(4096);
    objects.action_object = 0;
    objects.platform = 0;
    objects.sequence_tv = 0;
    asset.runtime.water.face = 0;
    asset.runtime.water.counter = 0;
    asset.runtime.water.reserved = 0;
    asset.runtime.travel.threshold_parameter = (sint16)(0);
    asset.runtime.travel.threshold_counter = (sint16)(0);
    asset.runtime.travel.speed_cap = (sint16)(4096);
    asset.runtime.travel.launch_phase = (sint16)(0);
    asset.runtime.travel.launch_target = (sint16)(0);
    asset.runtime.jump.damage_timer = (sint16)(0);
    asset.runtime.travel.pending_displacement.xyz.x = (sint16)(0);
    asset.runtime.travel.pending_displacement.xyz.y = (sint16)(0);
    asset.runtime.travel.pending_displacement.xyz.z = (sint16)(0);
    value = (uint32)game_progress.level_bindings.Level().minimum_height;
    asset.runtime.swimming.drift.xyz.x = (sint16)(0);
    asset.runtime.swimming.drift.xyz.y = (sint16)(0);
    asset.runtime.swimming.drift.xyz.z = (sint16)(0);
    asset.runtime.models.model1 = 0;
    asset.runtime.models.original_model1 = 0;
    asset.runtime.models.model2 = 0;
    asset.runtime.models.original_model2 = 0;
    asset.runtime.interactions.minimum_height = (sint32)(value);
    uint32 desc = ObjectSlot::Checked(event_slot).state.render.resource;
    PlayerContactProbe *owner = &player_lifecycle.ActiveProbe();
    uint32 model = level_res.Resource(desc)->ModelEntry(0);
    asset.runtime.models.model0 = model;
    asset.runtime.models.original_model0 = model;
    owner->prev_face = SupportFace();
    owner->face = SupportFace();
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags & 0xffffffea;
    sint32 current = asset.runtime.tuning.health;
    sint32 previous = (sint32)(sint16)game_progress.health_maximum;
    uint32 cur_bits = (uint16)asset.runtime.tuning.health;
    uint32 prev_bits = game_progress.health_maximum;
    value = current < previous ? prev_bits : cur_bits;
    game_progress.health_maximum = (uint16)(value);
    game_progress.health_cur = (uint16)(value);
    game_progress.level_item_count = 0;
    uint32 lives = game_progress.lives;
    if (lives == 0)
    {
        value = (uint32)(sint32)asset.runtime.tuning.lives;
        game_progress.lives = value;
    }
    uint32 name = state + 0x48;
    if (name != 0)
    {
        uint32 resource = level_res.FindByName((const uint8 *)asset.runtime.props[0].name);
        if (resource != 0)
        {
            ObjectEventHandler target = level_res.Resource(resource)->Handler();
            if (!target.Empty())
            {
                target.Invoke(0, &game_progress, 1, 0, frame);
            }
        }
    }
    uint32 initialized = costume_state.model_parts_initialized;
    if (initialized == 0)
    {
        costume_state.model_parts_initialized = 1;
        costume_state.DiscoverModelParts();
        costume_state.DetachModelParts();
    }
    return costume_state.BindModelParts();
}

uint32 PlayerLifecycle::InitializeForLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800751b4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *object = &player_lifecycle.default_slot;
    uint32 state = object->state.render.private_data;
    this->PlaceAtLevelStart(object);
    this->ResetMotion(object);
    this->ResetControls();
    this->InitializeModel(object, state, frame);
    return this->FinishInitialization();
}

uint32 PlayerLifecycle::ResetForLevel(ObjectSlot *event_slot, const LevelHeader &level_header)
{
    FUNCTION_MARKER(0x80075218, "SLUS_008.06");
    ObjectSlot::Checked(event_slot);
    this->MoveToLevelStart(event_slot, level_header);
    this->ResetMotion(event_slot);
    return this->ResetControls();
}

uint32 PlayerLifecycle::FollowMovingObject(GameProgress *game, ObjectRenderState &platform, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80076d3c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 result = platform.flags & 0x800000;
    if (result == 0)
        return result;
    ObjectSlot *controlled = game_progress.level_bindings.player;
    ObjectRenderState &rider = ObjectSlot::Checked(controlled).state.render;
    uint16 original_pos[3];
    uint16 differences[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        original_pos[axis] = (uint16)rider.pose.pos.component[axis];
        uint32 previous = (uint16)rider.prev_pose.pos.component[axis];
        differences[axis] = (uint16)(original_pos[axis] - previous);
    }
    MATRIX *seg = 0;
    if (level_res.Resource(platform.resource)->anims == 0)
    {
        MATRIX orientation;
        SetMatrixScaleFlag(orientation, 0);
        BuildRotationMatrix(platform.pose.angles.euler.x, platform.pose.angles.euler.y, platform.pose.angles.euler.z, orientation);
        SVECTOR platform_offset;
        ApplyMatrixSV(&orientation, &this->asset.runtime.jump.local_contact, &platform_offset);
        rider.pose.pos.xyz.x = platform_offset.vx;
        rider.pose.pos.xyz.y = platform_offset.vy;
        rider.pose.pos.xyz.z = platform_offset.vz;
        uint32 angle = (uint32)platform.pose.angles.euler.z;
        this->FollowPlatformHeading(angle);
    }
    else
    {
        uint32 index = (uint32)this->asset.runtime.travel.platform_seg;
        seg = game_progress.frame_buffers.MatrixSpan(platform.matrices.Advance((sint32)index));
        SVECTOR platform_offset;
        ApplyMatrixSV(seg, &this->asset.runtime.jump.local_contact, &platform_offset);
        rider.pose.pos.xyz.x = platform_offset.vx;
        rider.pose.pos.xyz.y = platform_offset.vy;
        rider.pose.pos.xyz.z = platform_offset.vz;
        sint16 angles[4];
        MatrixToEulerAngles(*seg, angles, 0x15);
        uint32 angle = (uint32)(sint32)angles[2];
        this->FollowPlatformHeading(angle);
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 offset = seg ? (uint16)seg->t[axis] : (uint16)platform.pose.pos.component[axis];
        uint32 position = (uint16)rider.pose.pos.component[axis];
        rider.pose.pos.component[axis] = (sint16)(position + offset + differences[axis]);
    }
    ObjectSlot *mount = this->objects.mount;
    if (!mount)
        return 0;
    ObjectTranslation offset;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = (uint16)rider.pose.pos.component[axis];
        offset.axis[axis] = (uint16)(position - original_pos[axis]);
    }
    ObjectEventHandler handler = mount->state.render.event_handler;
    result = handler.Empty() ? 0 : handler.Invoke(mount, game, 0x7e2, offset, frame);
    return result;
}

uint32 PlayerLifecycle::RecordPlayerContactTransform(ObjectSlot &platform)
{
    FUNCTION_MARKER(0x800770a0, "SLUS_008.06");
    ContactPacket &event_packet = platform.contact.Current();
    ObjectSlot *player = game_progress.level_bindings.player;
    ContactParticipant owner = event_packet.other;
    if (!owner.Matches(player))
        return 4;
    if ((sint32)event_packet.other_kind != 4)
        return 4;
    ObjectSlot::Checked(game_progress.level_bindings.player);
    ObjectRenderState &actor = platform.state.render;
    SegmentMatrixSlot matrix = actor.matrices;
    uint32 prev_idx = (uint16)this->asset.runtime.travel.platform_seg;
    this->asset.runtime.travel.platform_seg = (sint16)(0);
    uint32 resource = actor.resource;
    if (level_res.Resource(resource)->anims != 0)
    {
        uint32 index = actor.FindContactSegment(event_packet.primitive);
        matrix = matrix.Advance((sint16)index);
        this->asset.runtime.travel.platform_seg = (sint16)(index);
    }
    bool update = true;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if (motion_state.input_heading == 0)
    {
        uint32 flags = this->asset.runtime.contact.flags;
        if ((flags & 2) != 0 && this->objects.platform == &platform && this->asset.runtime.travel.platform_seg == ((sint32)(prev_idx << 16) >> 16) && (flags & 4) == 0)
            update = false;
    }
    if (update)
    {
        MATRIX inverse;
        const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrix);
        InvertTransform(inverse, transform);
        uint32 flags = this->asset.runtime.contact.flags;
        bool incremental = (flags & 2) != 0 && this->objects.platform == &platform && this->asset.runtime.travel.platform_seg == ((sint32)(prev_idx << 16) >> 16) && (flags & 0x14) == 0;
        if (incremental)
        {
            const sint16 *delta = this->asset.runtime.travel.displacement.component;
            uint32 delta_xy = (uint16)delta[0] | ((uint32)(uint16)delta[1] << 16);
            uint32 delta_z_pad = (uint16)delta[2] | ((uint32)(uint16)delta[3] << 16);
            VECTOR displacement = RotatePackedVector(inverse.m, delta_xy, delta_z_pad);
            uint32 position = (uint16)this->asset.runtime.jump.local_contact.vx;
            this->asset.runtime.jump.local_contact.vx = (sint16)(position + (uint16)displacement.vx);
            position = (uint16)this->asset.runtime.jump.local_contact.vy;
            this->asset.runtime.jump.local_contact.vy = (sint16)(position + (uint16)displacement.vy);
        }
        uint32 contact_xy = (uint16)event_packet.point.vx | ((uint32)(uint16)event_packet.point.vy << 16);
        uint32 contact_z_pad = (uint16)event_packet.point.vz | ((uint32)(uint16)event_packet.point.pad << 16);
        VECTOR local = RotatePackedVector(inverse.m, contact_xy, contact_z_pad);
        if (!incremental)
        {
            this->asset.runtime.jump.local_contact.vx = (sint16)((uint16)inverse.t[0] + (uint16)local.vx);
            this->asset.runtime.jump.local_contact.vy = (sint16)((uint16)inverse.t[1] + (uint16)local.vy);
        }
        this->asset.runtime.jump.local_contact.vz = (sint16)((uint16)inverse.t[2] + (uint16)local.vz);
        uint32 angle = (uint16)motion_state.heading.current;
        motion_state.contact_heading = (sint16)(angle);
        sint16 angles[4];
        MatrixToEulerAngles(transform, angles, 0x15);
        angle = (uint16)angles[2];
        motion_state.platform_heading = (sint16)(angle);
    }
    uint32 flags = this->asset.runtime.contact.flags;
    this->asset.runtime.contact.flags = flags | 1;
    uint32 result = actor.flags | 0x800000;
    actor.flags = result;
    this->objects.platform = &platform;
    return result;
}

uint32 PlayerLifecycle::SetPendingDisplacement(const ObjectTranslation &vector)
{
    FUNCTION_MARKER(0x80077648, "SLUS_008.06");
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        asset.runtime.travel.pending_displacement.component[axis] = (sint16)vector.axis[axis];
    }
    return vector.axis[2];
}

uint32 PlayerLifecycle::ApplyPendingDisplacement()
{
    FUNCTION_MARKER(0x8007767C, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    const sint16 *delta = asset.runtime.travel.pending_displacement.component;
    if (delta[0] == 0 && delta[1] == 0 && delta[2] == 0)
        return 0;
    player = &player_lifecycle.default_slot;
    uint32 amount = (uint16)delta[0];
    uint32 position = (uint16)player->state.render.pose.pos.xyz.x;
    player->state.render.pose.pos.xyz.x = (sint16)(position + amount);
    position = (uint16)player->state.render.pose.pos.xyz.y;
    amount = (uint16)delta[1];
    player->state.render.pose.pos.xyz.y = (sint16)(position + amount);
    position = (uint16)player->state.render.pose.pos.xyz.z;
    amount = (uint16)delta[2];
    uint32 result = position + amount;
    player->state.render.pose.pos.xyz.z = (sint16)result;
    ObjectSlot *mount = objects.mount;
    if (mount != 0)
    {
        position = (uint16)mount->state.render.pose.pos.xyz.x;
        amount = (uint16)delta[0];
        mount->state.render.pose.pos.xyz.x = (sint16)(position + amount);
        amount = (uint16)delta[1];
        position = (uint16)mount->state.render.pose.pos.xyz.y;
        mount->state.render.pose.pos.xyz.y = (sint16)(position + amount);
        amount = (uint16)delta[2];
        position = (uint16)mount->state.render.pose.pos.xyz.z;
        result = position + amount;
        mount->state.render.pose.pos.xyz.z = (sint16)(result);
    }
    asset.runtime.travel.pending_displacement.xyz.x = (sint16)(0);
    asset.runtime.travel.pending_displacement.xyz.y = (sint16)(0);
    asset.runtime.travel.pending_displacement.xyz.z = (sint16)(0);
    return result;
}

void PlayerLifecycle::ProcessPendingMovementAndSequence(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007776C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    this->ApplyPendingDisplacement();
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 sequence = player->state.render.pending_sequence;
    if (sequence != 0)
    {
        script_suspension.RunObjectScript(player, sequence, frame);
        player = &player_lifecycle.default_slot;
        player->state.render.pending_sequence = 0;
    }
}

uint32 PlayerLifecycle::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800779B0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *object = game_progress.level_bindings.player;
    uint32 object_flags = ObjectSlot::Checked(object).state.render.flags;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    const ControllerButtons *controls = (object_flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    uint32 flags = game_progress.main_flags;
    if ((flags & 0x8000) != 0)
    {
        game_progress.level_bindings.Level().minimum_height = -65536;
        flags = game_progress.main_flags;
        game_progress.main_flags = flags & 0xffff7fff;
    }
    if ((sint32)game_progress.lives <= 0)
        return 6;
    if ((sint32)(sint16)game_progress.play_mode == 6)
        return 1;
    if ((sint32)(sint16)game_progress.game_mode == 1)
    {
        game_progress.camera_modes.UpdatePlayerInput(ObjectSlot::Checked(object), frame);
        motion_state.speed_counter = (sint16)(0);
        motion_state.speed_idx = (sint16)(0);
        uint32 state = ObjectSlot::Checked(object).state.behavior.player.action;
        if (state == 0x20000000)
            return this->UpdateTvTransition(object, frame);
        return 0x20000000;
    }
    uint32 flags14 = ObjectSlot::Checked(object).state.render.event_flags;
    uint32 flags128 = ObjectSlot::Checked(object).state.behavior.player.flags;
    ObjectSlot::Checked(object).state.render.event_flags = flags14 & 0xffffffef;
    ObjectSlot::Checked(object).state.behavior.player.flags = flags128 & 0xfbffffff;
    uint32 value = (uint16)this->asset.runtime.interactions.prev_pos.xyz.x;
    uint32 animation = ObjectSlot::Checked(object).state.render.pose.animation;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.x = (sint16)value;
    value = (uint16)this->asset.runtime.interactions.prev_pos.xyz.y;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.y = (sint16)value;
    value = (uint16)this->asset.runtime.interactions.prev_pos.xyz.z;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.z = (sint16)value;
    bool advance = true;
    uint32 rate;
    if (animation == 12 && (this->asset.runtime.contact.flags & 1) == 0)
        rate = 30;
    else if (ObjectSlot::Checked(object).state.behavior.player.mode == 1 && ObjectSlot::Checked(object).state.behavior.player.action == 0x01000000)
        rate = 1001;
    else if (ObjectSlot::Checked(object).state.behavior.player.mode == 0 && (ObjectSlot::Checked(object).state.behavior.player.action & 6) != 0)
        rate = this->asset.runtime.profiles.action_rate;
    else
    {
        uint32 state = ObjectSlot::Checked(object).state.behavior.player.mode;
        rate = 0xffffffff;
        if (state - 2 >= 2)
        {
            if (ObjectSlot::Checked(object).state.behavior.player.action == 0x80000000 && state != 4)
                advance = false;
            else
                rate = this->asset.runtime.profiles.default_rate;
        }
    }
    if (advance)
        ObjectSlot::Checked(object).state.render.AdvanceAnimationWithWrapEvent(rate);
    flags = this->asset.runtime.contact.flags;
    uint32 cleared = flags & 0xffffffeb;
    this->asset.runtime.contact.flags = cleared;
    this->asset.runtime.contact.flags = (flags & 1) != 0 ? cleared | 2 : cleared & 0xfffffffd;
    flags = this->asset.runtime.contact.flags;
    this->asset.runtime.contact.flags = flags & 0xfffffffe;
    flags = ObjectSlot::Checked(object).state.behavior.player.flags;
    sint32 height = ObjectSlot::Checked(object).state.render.pose.pos.xyz.z;
    sint32 prev_height = ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.z;
    flags &= 0xffffffdf;
    ObjectSlot::Checked(object).state.behavior.player.flags = flags;
    ObjectSlot::Checked(object).state.behavior.player.flags = prev_height < height ? flags | 0x80000000 : flags & 0x7fffffff;
    uint32 x = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.xyz.x;
    uint32 y = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.xyz.y;
    uint32 z = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.xyz.z;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.x = (sint16)x;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.y = (sint16)y;
    ObjectSlot::Checked(object).state.render.prev_pose.pos.xyz.z = (sint16)z;
    this->asset.runtime.interactions.prev_pos.xyz.x = (sint16)(x);
    value = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.xyz.y;
    this->asset.runtime.interactions.prev_pos.xyz.y = (sint16)(value);
    value = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.xyz.z;
    this->asset.runtime.interactions.prev_pos.xyz.z = (sint16)(value);
    value = (uint16)ObjectSlot::Checked(object).state.render.pose.angles.euler.x;
    this->asset.runtime.interactions.prev_angles.euler.x = (sint16)(value);
    value = (uint16)ObjectSlot::Checked(object).state.render.pose.angles.euler.y;
    this->asset.runtime.interactions.prev_angles.euler.y = (sint16)(value);
    value = (uint16)ObjectSlot::Checked(object).state.render.pose.angles.euler.z;
    this->asset.runtime.interactions.prev_angles.euler.z = (sint16)(value);
    player_lifecycle.PositionAttachedPowerup(object);
    player_lifecycle.UpdatePlayerProps(ObjectSlot::Checked(object));
    this->TickDamageFlash(object);
    costume_state.ResetPlayerModelChannels();
    uint32 channel = this->asset.runtime.channels.col[2];
    uint32 key = this->asset.runtime.body.sphere_height;
    CollisionSphere &sphere = *level_res.CollisionSpheres(level_res.Collision(channel).spheres);
    sphere.SetPlayerBodySphere(key, 102);
    ObjectSlot::Checked(object).state.render.rot_commands.Bind(asset.rots.commands);
    this->asset.runtime.travel.displacement.xyz.x = (sint16)(0);
    this->asset.runtime.travel.displacement.xyz.y = (sint16)(0);
    this->asset.runtime.travel.displacement.xyz.z = (sint16)(0);
    uint32 state = ObjectSlot::Checked(object).state.behavior.player.mode;
    if (state < 9 && PlayerUpdate::modes[state].IsBound())
    {
        if (state != 0)
        {
            flags = ObjectSlot::Checked(object).state.behavior.player.ability_flags;
            ObjectSlot::Checked(object).state.behavior.player.ability_flags = flags & 0xfffffff7;
        }
        PlayerUpdate::modes[state].Run(*this, object, controls, frame);
    }
    uint32 result = game_progress.lives;
    if ((sint32)result <= 0)
        return result;
    result = ObjectSlot::Checked(object).state.behavior.player.flags & 0x04000000;
    if (result != 0)
        return result;
    game_progress.camera_modes.UpdatePlayerInput(ObjectSlot::Checked(object), frame);
    if (((motion_state.flags & 1) != 0 && ObjectSlot::Checked(object).state.behavior.player.action != 0x10000) || ObjectSlot::Checked(object).state.behavior.player.mode == 1)
    {
        flags = ObjectSlot::Checked(object).state.render.flags;
        ObjectSlot::Checked(object).state.render.flags = flags & 0xfffffeff;
    }
    bool state_captured = false;
    if ((game_progress.main_flags & 0x08000010) == 0)
    {
        sint32 timer = this->asset.runtime.jump.launcher_timer;
        uint32 raw_timer = (uint16)this->asset.runtime.jump.launcher_timer;
        if (timer > 0 && ObjectSlot::Checked(object).state.behavior.player.mode != 7)
        {
            uint32 next = raw_timer - 1;
            this->asset.runtime.jump.launcher_timer = (sint16)(next);
            if ((next << 16) == 0)
                player_lifecycle.RemoveActiveSpitPower(object);
        }
        if (this->asset.runtime.interactions.countdown > 0)
        {
            state = ObjectSlot::Checked(object).state.behavior.player.mode;
            if (state == 7)
                state_captured = true;
            else
            {
                uint32 counter = this->asset.runtime.interactions.sound_counter;
                uint32 pattern = this->asset.runtime.interactions.sound_interval;
                uint32 next = counter + 1;
                this->asset.runtime.interactions.sound_counter = (uint16)(next);
                if (((sint32)(next << 16) >> 16) == (sint32)(pattern >> 8))
                {
                    ObjectSlot::Checked(object).state.render.PlaySpatialSound(0x819, 0, 250, 2500);
                    pattern = this->asset.runtime.interactions.sound_interval;
                    this->asset.runtime.interactions.sound_counter = (uint16)(0);
                    if ((pattern >> 8) >= 4)
                        this->asset.runtime.interactions.sound_interval = (uint16)(pattern - 0x55);
                }
                next = (uint16)this->asset.runtime.interactions.countdown - 1;
                this->asset.runtime.interactions.countdown = (sint16)(next);
                if ((next << 16) == 0)
                {
                    ObjectSlot::Checked(object).state.render.PlaySpatialSound(0x806, 0xffffff80, 100, 2500);
                    player_lifecycle.RemoveActiveSpitPower(object);
                }
            }
        }
    }
    if (!state_captured)
        state = ObjectSlot::Checked(object).state.behavior.player.mode;
    if (state != 1)
    {
        value = motion_state.flags;
        motion_state.flags = (uint16)(value & 0xff80);
    }
    state = ObjectSlot::Checked(object).state.behavior.player.mode;
    if (state - 4 >= 2)
    {
        height = ObjectSlot::Checked(object).state.render.pose.pos.xyz.z;
        sint32 floor = game_progress.level_bindings.Level().minimum_height;
        if (height < floor)
            player_lifecycle.BeginDeathFade(object, frame);
    }
    player_lifecycle.UpdateVoiceAndLaunchRotations(object);
    flags = ObjectSlot::Checked(object).state.behavior.player.flags;
    ObjectSlot::Checked(object).state.behavior.player.flags = flags & 0xbffffdff;
    flags = this->asset.runtime.events.flags;
    this->asset.runtime.events.flags = flags & 0xfffffff7;
    if ((sint32)(sint16)game_progress.health_cur == 1)
        game_progress.hud.ShowHealth();
    return ObjectSlot::Checked(object).UpdateCharacterTextures();
}

uint32 PlayerLifecycle::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, StateEventPayload data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007801c, "SLUS_008.06");
    uint32 payload = data.value;
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *controlled = &player_lifecycle.default_slot;
    switch (message)
    {
        case 2:
            Update(frame);
            return 3;
        case 3:
            player_lifecycle.HandlePlayerCollision(event_slot, game, frame);
            return 3;
        case 6:
            return 3;
        case 8:
        {
            ObjectSlot *mount = objects.mount;
            if (mount == 0)
            {
                if (data.damage)
                    HandleDamage(event_slot, game, *data.damage, data.contact, frame);
            }
            else
            {
                ObjectEventHandler target = mount->state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(mount, game, 8, data, frame);
            }
            return 3;
        }
        case 13:
            if (!data.displacement)
                abort();
            ObjectSlot::Checked(event_slot).DisplacePlayerAndMount(*data.displacement, frame);
            return 3;
        case 14:
            if (!data.terrain_contact)
                abort();
            this->HandleContact(event_slot, game, *data.terrain_contact, frame);
            return 3;
        case 1001:
            this->LinkObject(event_slot);
            return 3;
        case 1002:
            FollowMovingObject(game, ObjectSlot::Checked(data.platform).state.render, frame);
            return 3;
        case 1003:
            RecordPlayerContactTransform(ObjectSlot::Checked(data.platform));
            return 3;
        case 1004:
            return this->LatchEventPayload(payload, 1);
        case 1005:
            return this->LatchEventPayload(payload, 2);
        case 1006:
            return this->LatchEventPayload(payload, 4);
        case 1007:
            return this->LatchEventPayload(payload, 8);
        case 1008:
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint16 &drift = asset.runtime.swimming.drift.component[axis];
                drift = (sint16)(drift + data.translation->axis[axis]);
            }
            return 3;
        case 1009:
            if (payload != 0)
                abort();
            WritePlayerLookAngles(event_slot, data.look_angles);
            return 3;
        case 1010:
            ApplyPlayerThresholdCommand(event_slot, game, payload, frame);
            return 3;
        case 1011:
        {
            asset.runtime.travel.speed_cap = ScriptCommand<sint16>(payload);
            return 3;
        }
        case 2018:
        {
            PlayerDisplacement delta = {*data.translation, 0};
            controlled->DisplacePlayerAndMount(delta, frame);
            return 3;
        }
        case 2019:
            this->SetPendingDisplacement(*data.translation);
            return 3;
        case 2024:
            if (data.camera_contact)
            {
                WriteContactPosition(event_slot, *data.camera_contact);
                data.camera_contact->received = true;
            }
            return 3;
        case 2029:
            ObjectSlot::Checked(event_slot).ResolvePlayerCameraPosition(payload, frame);
            return 3;
        default:
            return 0;
    }
}

uint32 PlayerLifecycle::MoveToLevelStart(ObjectSlot *event_slot, const LevelHeader &level_header)
{
    FUNCTION_MARKER(0x8007835c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    player_motion.action = 2;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    actor.pose.animation = (uint16)8;
    uint32 mode = player_motion.flags;
    uint32 flags = actor.flags;
    player_motion.ability_flags = 0;
    player_motion.mode = 0;
    actor.pose.frame = 0;
    actor.light_idx = 0;
    player_motion.velocity[2] = 0;
    player_motion.flags = mode & 0x04000080;
    uint32 properties = actor.event_flags;
    actor.flags = flags & 0x18320487;
    PlayerContactProbe *related = &player_lifecycle.ActiveProbe();
    actor.event_flags = properties & 0x40;
    related->face = SupportFace();
    ObjectTranslation displacement;
    uint32 target = level_header.start_position[0];
    uint32 current = (uint16)actor.pose.pos.xyz.x;
    displacement.axis[0] = (uint16)(target - current);
    target = level_header.start_position[1];
    current = (uint16)actor.pose.pos.xyz.y;
    displacement.axis[1] = (uint16)(target - current);
    target = level_header.start_position[2];
    current = (uint16)actor.pose.pos.xyz.z;
    displacement.axis[2] = (uint16)(target - current);
    uint32 result = ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(displacement);
    ObjectSlot::Checked(event_slot).state.render.TranslatePreviousMatrices(displacement, result);
    flags = game_progress.game_flags;
    game_progress.game_mode = (uint16)(0);
    game_progress.game_flags = flags & 0xffffffee;
    target = level_header.start_position[0];
    actor.pose.pos.xyz.x = (sint16)target;
    target = level_header.start_position[1];
    actor.pose.pos.xyz.y = (sint16)target;
    target = level_header.start_position[2];
    actor.pose.pos.xyz.z = (sint16)target;
    target = level_header.start_position[0];
    actor.prev_pose.pos.xyz.x = (sint16)target;
    target = level_header.start_position[1];
    actor.prev_pose.pos.xyz.y = (sint16)target;
    target = level_header.start_position[2];
    actor.prev_pose.pos.xyz.z = (sint16)target;
    target = level_header.start_position[0];
    actor.ground_pos.xyz.x = (sint16)(target);
    target = level_header.start_position[1];
    actor.ground_pos.xyz.y = (sint16)(target);
    target = level_header.start_position[2];
    actor.SetUnitScale();
    actor.pose.angles.euler.x = 0;
    actor.pose.angles.euler.y = 0;
    actor.ground_pos.xyz.z = (sint16)(target);
    uint32 angle = game_progress.level_bindings.Level().start_heading;
    actor.pose.angles.euler.z = (sint16)angle;
    angle = game_progress.level_bindings.Level().start_heading;
    this->asset.runtime.movement.heading.current = (sint16)(angle);
    objects.platform = 0;
    asset.runtime.water.face = 0;
    asset.runtime.water.counter = 0;
    asset.runtime.water.reserved = 0;
    asset.runtime.travel.threshold_parameter = (sint16)(0);
    asset.runtime.travel.threshold_counter = (sint16)(0);
    asset.runtime.travel.speed_cap = (sint16)(4096);
    asset.runtime.jump.damage_timer = (sint16)(60);
    flags = game_progress.game_flags;
    uint32 saved_mode = game_progress.health_maximum;
    game_progress.game_flags = flags & 0xfffffffb;
    game_progress.health_cur = (uint16)(saved_mode);
    game_progress.hud.ShowPawCoins();
    return game_progress.hud.ShowHealth();
}

uint32 PlayerLifecycle::UpdateFlattenedPlayer(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007af30, "SLUS_008.06");
    PlayerMovement &motion = this->asset.runtime.movement;
    const PlayerInteractions &links = this->asset.runtime.interactions;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    sint32 index = motion.phase - links.scale_delay;
    if (index >= 0 && index < recovery_scale_count)
        actor.pose.scale.xyz.z = (sint16)recovery_scale_curve[index];

    motion.phase = (sint16)(motion.phase + 1);
    uint32 result = 1;
    if (motion.phase == links.scale_delay + 23)
    {
        ObjectSlot::Checked(event_slot).state.behavior.player.action = 1;
        actor.pose.scale.xyz.z = 0x1000;
        motion.speed_idx = 0;
        motion.speed_counter = 0;
        result = 0x1000;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        actor.pose.pos.component[axis] = links.held_pos.component[axis];
    }
    return result;
}

uint32 PlayerLifecycle::UpdateSurfaceSwimming(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007bab8, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x28;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 flags = motion_state.flags;
    motion_state.flags = (uint16)(flags | 1);
    this->UpdateSteering(event_slot);
    const ControllerButtons *controls = &game_progress.inactive_controls.buttons;
    if ((actor.flags & 0x100) == 0)
        controls = &game_progress.mapped_controls[0].buttons;
    flags = actor.event_flags;
    actor.event_flags = flags | 0x40;
    this->UpdateSpeedIndex(event_slot);
    this->asset.runtime.SwimAtSurface(actor.pose);
    uint32 heading = (uint16)motion_state.heading.current;
    bool contact = actor.surface.Present();
    actor.pose.angles.euler.z = (sint16)heading;
    bool reset = false;
    if (contact && (actor.render_flags & 1) == 0)
    {
        sint32 position = actor.terrain_pos.xyz.z;
        sint32 offset = this->asset.runtime.swimming.surface_depth;
        sint32 limit = actor.ground_pos.xyz.z;
        reset = position - offset < limit;
    }
    if (!reset)
        reset = (player_motion.ability_flags & 0x100) != 0;
    if (reset)
    {
        player_motion.mode = 0;
        player_motion.action = 1;
        actor.pose.animation = 0;
        actor.pose.frame = 0;
        player_motion.velocity[2] = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            actor.pose.pos.component[axis] = actor.ground_pos.component[axis];
        }
        flags = player_motion.ability_flags;
        player_motion.ability_flags = flags & 0xfffffeff;
    }
    bool engage = false;
    if ((controls->pressed & 0x80) != 0)
    {
        sint32 position = actor.terrain_pos.xyz.z;
        sint32 offset = this->asset.runtime.swimming.surface_depth;
        sint32 current = actor.pose.pos.xyz.z;
        sint32 distance = current - (position - offset);
        if (distance < 0)
            distance = (position - offset) - current;
        engage = distance < 20;
    }
    if (engage)
    {
        uint32 raw_idx = (uint16)this->asset.runtime.tuning.speed.count;
        const PlayerSpeedCurve &thresholds = this->asset.swim_speeds.surface_thresholds;
        sint32 index = (sint32)(raw_idx << 16) >> 17;
        motion_state.speed_idx = (sint16)((uint32)index);
        uint32 threshold = (uint16)thresholds[index];
        motion_state.speed_counter = (sint16)(threshold - 1);
        index = motion_state.speed_idx;
        const PlayerSpeedCurve &speeds = this->asset.swim_speeds.jump_speeds;
        uint32 speed = (uint32)(sint32)speeds[index];
        player_motion.mode = 0;
        player_motion.velocity[2] = speed;
        this->BeginJump(event_slot);
    }
    else if ((controls->pressed & 0x800) != 0)
    {
        contact = actor.surface.Present();
        if (contact)
        {
            uint32 surface = actor.TerrainMaterial();
            uint32 material = game_progress.level_bindings.Level().SurfaceMaterial(surface).flags;
            if ((material & 0x400) == 0)
            {
                player_motion.mode = 3;
                player_motion.action = 1;
                actor.pose.animation = 0x35;
                actor.pose.frame = 0;
                uint32 speed = (uint32)(sint32)this->asset.runtime.swimming.dive_speed;
                uint32 position = (uint16)actor.terrain_pos.xyz.z;
                player_motion.velocity[2] = speed;
                this->asset.runtime.water.surface_height = (sint16)(position);
                if (game_progress.camera_modes.Current() != 2)
                {
                    game_progress.camera_modes.Request(0, frame);
                    game_progress.camera_modes.SetFlags(0x100);
                }
                uint32 pos_key = (uint32)(sint32)this->asset.runtime.water.surface_height;
                game_progress.SetCameraCeilingOverride(1, pos_key);
                uint32 duration = (uint16)this->asset.runtime.profiles.air_capacity;
                this->asset.runtime.swimming.drift.xyz.x = (sint16)(0);
                this->asset.runtime.swimming.drift.xyz.y = (sint16)(0);
                this->asset.runtime.swimming.drift.xyz.z = (sint16)(0);
                this->asset.runtime.travel.air = (sint16)(duration);
            }
        }
    }
    if (player_motion.mode != 2)
        return 2;
    if (player_motion.action == 2)
    {
        actor.pose.animation = 0x3a;
        this->TryStopMoving(event_slot, controls);
    }
    if (player_motion.action == 1)
    {
        actor.pose.animation = 0x39;
        if (motion_state.input_heading != 0 && (sint32)(sint16)game_progress.play_mode == 0)
        {
            player_motion.action = 2;
            actor.pose.animation = 0x3a;
            actor.pose.frame = 0;
        }
    }
    sint32 previous = this->asset.runtime.travel.water_height;
    uint32 acceleration = (uint32)(sint32)this->asset.runtime.swimming.buoyancy;
    uint32 velocity = player_motion.velocity[2];
    sint32 captured_offset = this->asset.runtime.swimming.surface_depth;
    velocity += acceleration;
    player_motion.velocity[2] = velocity;
    uint32 raw_height = (uint16)actor.pose.pos.xyz.z;
    uint32 low_vel = (uint16)player_motion.velocity[2];
    sint32 position = actor.terrain_pos.xyz.z;
    uint32 new_height = raw_height + low_vel;
    bool previously_below = position - captured_offset < previous;
    actor.pose.pos.xyz.z = (sint16)new_height;
    position = actor.terrain_pos.xyz.z;
    sint32 offset = this->asset.runtime.swimming.surface_depth;
    sint32 signed_height = (sint32)(new_height << 16) >> 16;
    bool overshoot = position - offset < signed_height;
    bool clamp = overshoot && !previously_below;
    if (!clamp)
    {
        sint32 speed = (sint32)player_motion.velocity[2];
        clamp = speed >= 0 && overshoot;
    }
    if (clamp)
    {
        uint32 raw_pos = (uint16)actor.terrain_pos.xyz.z;
        uint32 raw_offset = (uint16)this->asset.runtime.swimming.surface_depth;
        player_motion.velocity[2] = 0;
        actor.pose.pos.xyz.z = (sint16)(raw_pos - raw_offset);
    }
    raw_height = (uint16)actor.pose.pos.xyz.z;
    this->asset.runtime.travel.water_height = (sint16)(raw_height);
    position = actor.terrain_pos.xyz.z;
    sint32 height = actor.pose.pos.xyz.z;
    uint32 linked = this->asset.runtime.channels.col[2];
    sint32 key = position - height;
    CollisionSphere &sphere = *level_res.CollisionSpheres(level_res.Collision(linked).spheres);
    offset = this->asset.runtime.swimming.surface_depth;
    sint32 additional = this->asset.runtime.body.sphere_height;
    key -= offset;
    key += additional;
    sphere.SetPlayerBodySphere((uint32)key, 0x8c);
    return (uint32)offset;
}

uint32 PlayerLifecycle::UpdateUnderwaterSwimming(ObjectSlot *event_slot, const ControllerButtons *controls, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007be98, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x38;
    if (game_progress.camera_modes.InCinematicMode() == 0 && (game_progress.system_flags & 0x10000) == 0)
    {
        uint32 level = game_progress.cur_level;
        if (level != 0x13 || (game_progress.pacing.render_frames & 1) != 0)
        {
            uint32 remaining = (uint16)this->asset.runtime.travel.air;
            this->asset.runtime.travel.air = (sint16)(remaining - 1);
        }
        if (this->asset.runtime.travel.air <= 0)
        {
            this->asset.runtime.travel.air = (sint16)(0);
            if ((game_progress.main_flags & 0x40000) != 0)
            {
                return player_lifecycle.CheckDeathHeight(game_progress.level_bindings.player);
            }
        }
    }
    if (actor.pose.animation != 0x35)
    {
        if ((game_progress.system_flags & 0x10000) == 0)
            DrawPlayerCountdownBar();
        this->asset.runtime.SteerDive(*controls);
        controls = &game_progress.inactive_controls.buttons;
        if ((actor.flags & 0x100) == 0)
            controls = &game_progress.mapped_controls[0].buttons;
        uint32 flags = actor.event_flags;
        actor.event_flags = flags | 0x40;
        this->asset.runtime.UpdateDiveSpeed(*controls);
        this->asset.runtime.MoveUnderwater(actor.pose);
        uint32 heading = (uint16)this->asset.runtime.movement.heading.current;
        actor.pose.angles.euler.z = (sint16)heading;
    }
    bool transition = false;
    if (actor.surface.Present())
    {
        if ((actor.render_flags & 1) == 0)
        {
            uint32 position = (uint16)actor.terrain_pos.xyz.z;
            this->asset.runtime.water.surface_height = (sint16)(position);
        }
        if (actor.surface.Present() && (actor.render_flags & 1) == 0)
        {
            sint32 offset = this->asset.runtime.swimming.surface_depth;
            sint32 saved = this->asset.runtime.water.surface_height;
            sint32 height = actor.pose.pos.xyz.z;
            if (saved - offset * 4 < height)
                transition = actor.pose.animation != 0x35;
        }
    }
    if (!transition)
    {
        sint32 height = actor.pose.pos.xyz.z;
        sint32 saved = this->asset.runtime.water.surface_height;
        if (saved < height)
            transition = actor.pose.animation == 0x35;
        if (!transition)
            transition = (player_motion.ability_flags & 0x100) != 0;
    }
    if (transition)
    {
        player_motion.action = 1;
        player_motion.mode = 2;
        actor.pose.animation = 0x39;
        actor.pose.frame = 0;
        uint32 saved = (uint16)this->asset.runtime.water.surface_height;
        uint32 offset = (uint16)this->asset.runtime.swimming.surface_depth;
        actor.pose.pos.xyz.z = (sint16)(saved - offset);
        this->asset.rots.commands[0].x = (sint16)(0);
        uint32 height = (uint16)actor.pose.pos.xyz.z;
        this->asset.runtime.travel.water_height = (sint16)(height);
        if (game_progress.camera_modes.Current() != 2)
        {
            game_progress.camera_modes.ClearFlags(0x100);
            game_progress.camera_modes.Request(0, frame);
        }
        game_progress.SetCameraCeilingOverride(0, 0);
    }
    if (player_motion.mode == 3)
    {
        uint32 motion = player_motion.action;
        if (motion == 0x10)
        {
            this->UpdateAttack(event_slot, controls);
            motion = player_motion.action;
        }
        if (motion == 2)
        {
            if ((actor.event_flags & 0x10) != 0)
            {
                uint32 buttons = controls->held;
                actor.pose.animation = (uint16)((buttons & 0xf) != 0 ? 0x3c : 0x3b);
            }
            if ((controls->pressed & 0x20) != 0)
                this->TryAttack(event_slot, controls);
            else if ((controls->held & 0x80) == 0)
                player_motion.action = 1;
        }
        bool direct_delay = false;
        if (player_motion.action == 1)
        {
            if ((actor.event_flags & 0x10) != 0)
            {
                if (actor.pose.animation == 0x35)
                {
                    SegmentMatrixSlot base_matrix = actor.matrices;
                    SegmentMatrixSlot rest = actor.matrices;
                    uint32 coord = (uint16)game_progress.frame_buffers.MatrixSpan(base_matrix.Advance(1))->t[0];
                    actor.pose.pos.xyz.x = (sint16)coord;
                    coord = (uint16)game_progress.frame_buffers.MatrixSpan(rest.Advance(1))->t[1];
                    actor.pose.pos.xyz.y = (sint16)coord;
                    coord = (uint16)game_progress.frame_buffers.MatrixSpan(rest.Advance(1))->t[2];
                    actor.pose.pos.xyz.z = (sint16)coord;
                }
                actor.pose.animation = 0x38;
            }
            if (actor.pose.animation == 0x35)
                direct_delay = true;
            else
            {
                if ((controls->pressed & 0x20) != 0)
                    this->TryAttack(event_slot, controls);
                else if ((controls->held & 0x80) != 0)
                {
                    player_motion.action = 2;
                    actor.pose.animation = 0x3b;
                    actor.pose.frame = 0;
                }
            }
        }
        bool advance = true;
        if ((direct_delay || actor.pose.animation == 0x35) && actor.pose.frame < 15)
            advance = false;
        if (advance)
        {
            uint32 velocity = player_motion.velocity[2];
            if ((sint32)velocity < 0)
            {
                uint32 acceleration = (uint32)(sint32)this->asset.runtime.swimming.buoyancy;
                player_motion.velocity[2] = velocity + acceleration;
            }
            else
            {
                if (actor.pose.animation == 0x35)
                {
                    for (uint32 count = 0; count < 16; ++count)
                    {
                        uint32 random = game_random.Next();
                        uint32 position = (uint16)actor.pose.pos.xyz.x;
                        uint16 particle_pos[3];
                        particle_pos[0] = (uint16)(position + (random & 0x7f) - 0x3f);
                        random = game_random.Next();
                        position = (uint16)actor.pose.pos.xyz.y;
                        particle_pos[1] = (uint16)(position + (random & 0x7f) - 0x3f);
                        random = game_random.Next();
                        position = (uint16)actor.pose.pos.xyz.z;
                        particle_pos[2] = (uint16)(position + (random & 0x7f) - 0x3f);
                        uint32 surface_height = (uint32)(sint32)this->asset.runtime.water.surface_height;
                        game_progress.effect_pool.SpawnRisingBubble(particle_pos, surface_height);
                    }
                }
                player_motion.velocity[2] = 0;
            }
            uint32 height = (uint16)actor.pose.pos.xyz.z;
            uint32 low_vel = (uint16)player_motion.velocity[2];
            actor.pose.pos.xyz.z = (sint16)(height + low_vel);
        }
    }
    uint32 linked = this->asset.runtime.channels.col[2];
    uint32 key = (uint32)(sint32)this->asset.runtime.body.sphere_height;
    CollisionSphere &sphere = *level_res.CollisionSpheres(level_res.Collision(linked).spheres);
    sphere.SetPlayerBodySphere(key - 0x40, 0x8c);
    if (actor.matrices.Empty())
        return 0;
    uint32 random = game_random.Next();
    if ((random & 7) != 0)
        return 0x800a0000;
    random = game_random.Next();
    uint32 position = (uint16)game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance(14))->t[0];
    uint16 particle_pos[3];
    particle_pos[0] = (uint16)(position + (random & 0x1f) - 0xf);
    random = game_random.Next();
    position = (uint16)game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance(14))->t[1];
    particle_pos[1] = (uint16)(position + (random & 0x1f) - 0xf);
    position = (uint16)game_progress.frame_buffers.MatrixSpan(actor.matrices.Advance(14))->t[2];
    particle_pos[2] = (uint16)(position + 0x20);
    uint32 surface_height = (uint32)(sint32)this->asset.runtime.water.surface_height;
    return game_progress.effect_pool.SpawnRisingBubble(particle_pos, surface_height);
}

uint32 PlayerLifecycle::CheckLedgeSegment(const sint16 *start, sint16 *end, uint32 mode, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007d2f0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    CollisionQuery query = {};
    ObjectSlot *player = &player_lifecycle.default_slot;
    query.origin = start;
    query.flags = 0x3f;
    query.point = end;
    query.source = player;
    uint32 flags = player->state.render.flags;
    player->state.render.flags = flags | 0x40;
    col_state.QueryObjectBuckets(query, &game_progress, frame);
    player = &player_lifecycle.default_slot;
    flags = player->state.render.flags;
    player->state.render.flags = flags & 0xffffffbf;
    bool terrain = false;
    if (mode != 0)
    {
        if (query.normal.xyz.z < 0xfc3)
            return 0;
        uint32 kind = query.kind;
        bool allowed = false;
        if (kind - 2 < 2)
        {
            uint32 face = query.primitive;
            uint32 material = level_res.CollisionFace(face).material & 0x1f;
            allowed = ((0xc400c4 >> material) & 1) == 0;
        }
        if (!allowed && kind == 5)
        {
            uint32 face = query.primitive;
            allowed = (level_res.CollisionBoxes(face, 1)->flags & 0x2000) != 0;
        }
        if (!allowed)
            return 0;
        kind = query.kind;
        if (kind == 3)
            terrain = true;
        else
        {
            ObjectSlot *owner = query.target;
            SegmentMatrixSlot matrix = ObjectSlot::Checked(owner).state.render.matrices;
            if ((sint16)MatrixScaleFlag(*game_progress.frame_buffers.MatrixSpan(matrix)) == 1)
                return 0;
            terrain = query.kind == 3;
        }
    }
    else
    {
        if (query.kind == 0)
            return 0;
        terrain = query.kind == 3;
    }
    if (terrain)
    {
        uint32 face = query.primitive;
        uint32 material = level_res.CollisionFace(face).material;
        uint32 entry = game_progress.level_bindings.Level().SurfaceMaterial(material).flags;
        if ((entry & 0x200) != 0)
            return 0;
    }
    if (mode == 0)
        return 1;
    uint32 kind = query.kind;
    if (kind == 2 || kind == 5)
    {
        ObjectSlot *owner = query.target;
        objects.ledge_owner = owner;
        owner = query.target;
        uint32 resource = ObjectSlot::Checked(owner).state.render.resource;
        if (resource == 0)
            return 1;
        return (level_res.Resource(resource)->flags & 0x2000) != 0 ? 1 : 0;
    }
    objects.ledge_owner = 0;
    return 1;
}

uint32 PlayerLifecycle::TryGrabLedge(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007d4ec, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x48;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 result = motion_state.flags & 1;
    if (result != 0)
        return result;
    result = player_motion.flags & 0x81000000;
    if (result != 0)
        return result;
    sint16 forward[3];
    sint16 origin[3];
    sint16 endpoint[4] = {0};
    sint16 ledge_height;
    sint32 height = actor.pose.pos.xyz.z;
    sint32 ground = actor.ground_pos.xyz.z;
    result = height - ground < 0x201 ? 1 : 0;
    if (result != 0)
        return result;
    sint32 angle = motion_state.heading.current;
    uint32 cosine = FixedCosine((uint32)(angle - 0x400));
    uint32 product = cosine * 368;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    forward[0] = (sint16)(x + (uint32)((sint32)product >> 12));
    angle = motion_state.heading.current;
    uint32 sine = FixedSine((uint32)(angle - 0x400));
    product = sine * 368;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    forward[1] = (sint16)(y + (uint32)((sint32)product >> 12));
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    forward[2] = (sint16)(z);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        origin[axis] = forward[axis];
    }
    z = (uint16)origin[2];
    origin[2] = (sint16)(z + 0x96);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        endpoint[axis] = forward[axis];
    }
    result = this->CheckLedgeSegment(origin, endpoint, 1, frame);
    if (result == 0)
        return result;
    ledge_height = endpoint[2];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        origin[axis] = actor.pose.pos.component[axis];
    }
    z = (uint16)origin[2];
    origin[2] = (sint16)(z + 0x96);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        endpoint[axis] = forward[axis];
    }
    z = (uint16)endpoint[2];
    endpoint[2] = (sint16)(z + 0x96);
    result = this->CheckLedgeSegment(origin, endpoint, 0, frame);
    if (result != 0)
    {
        objects.ledge_owner = 0;
        return result;
    }
    z = (uint16)ledge_height;
    actor.pose.pos.xyz.z = (sint16)z;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        origin[axis] = actor.pose.pos.component[axis];
    }
    z = (uint16)origin[2];
    origin[2] = (sint16)(z - 0x20);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        endpoint[axis] = forward[axis];
    }
    z = (uint16)actor.pose.pos.xyz.z;
    endpoint[2] = (sint16)(z - 0x20);
    result = this->CheckLedgeSegment(origin, endpoint, 0, frame);
    if (result != 0)
    {
        angle = motion_state.heading.current;
        cosine = FixedCosine((uint32)(angle - 0x400));
        product = cosine * 240;
        x = (uint16)endpoint[0];
        actor.pose.pos.xyz.x = (sint16)(x - (uint32)((sint32)product >> 12));
        angle = motion_state.heading.current;
        sine = FixedSine((uint32)(angle - 0x400));
        product = sine * 240;
        y = (uint16)endpoint[1];
        actor.pose.pos.xyz.y = (sint16)(y - (uint32)((sint32)product >> 12));
    }
    uint32 flags = actor.flags;
    player_motion.action = 0x8000;
    player_motion.mode = 0;
    actor.pose.animation = 0x1f;
    actor.pose.frame = 0;
    player_motion.velocity[2] = 0;
    player_motion.acceleration[2] = 0;
    actor.flags = flags | 0x100;
    result = asset.runtime.tuning.rot_commands;
    motion_state.speed_counter = (sint16)(0);
    motion_state.speed_idx = (sint16)(0);
    asset.rots.commands[0].y = (sint16)(0);
    return result;
}

void PlayerLifecycle::WritePlayerLookAngles(ObjectSlot *event_slot, PlayerLookAngles *output) const
{
    FUNCTION_MARKER(0x8007de64, "SLUS_008.06");
    ObjectSlot::Checked(event_slot);
    if (output == 0)
        return;
    if (this->objects.look_target != 0)
    {
        uint16 value = (uint16)this->asset.runtime.water.look_pitch;
        output->angles[1] = 0;
        output->angles[0] = value;
        value = (uint16)this->asset.runtime.models.look_yaw;
        output->angles[2] = value;
    }
    else
    {
        output->angles[0] = 0;
        output->angles[1] = 0;
        output->angles[2] = 0;
    }
}

uint32 PlayerLifecycle::TrySetNearbyLookTarget(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007E100, "SLUS_008.06");
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    uint32 result = PackedObjectIdentity::From(objects.look_target).identity;
    if (result != 0)
        return result;
    player = &player_lifecycle.default_slot;
    uint16 direction[3];
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 position = (uint16)ObjectSlot::Checked(event_slot).state.render.pose.pos.component[component];
        uint32 origin = (uint16)ObjectSlot::Checked(player).state.render.pose.pos.component[component];
        direction[component] = (uint16)(position - origin);
    }
    uint32 distance = EstimateVectorLength(direction);
    result = (sint32)distance < 2000 ? 1 : 0;
    if (result != 0)
    {
        objects.look_target = event_slot;
        asset.runtime.models.look_yaw = (sint16)(0);
        asset.runtime.water.look_pitch = (sint16)(0);
    }
    return result;
}

uint32 PlayerLifecycle::UpdatePlayerAction(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8008018c, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    uint32 frame = guest_stack - 0x28;
    this->UpdateSteering(event_slot);
    uint32 object_flags = actor.flags;
    const ControllerButtons *controls = (object_flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
    uint32 motion = player_motion.action;
    uint32 flags = actor.event_flags;
    uint32 selector = 0;
    motion >>= 1;
    actor.event_flags = flags | 0x40;
    while (motion != 0)
    {
        motion >>= 1;
        ++selector;
    }
    if (selector < 0x20)
        PlayerUpdate::actions[selector].Run(*this, event_slot, controls, frame);
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if ((motion_state.flags & 1) != 0 && (player_motion.action & 0x260088) == 0)
        player_motion.velocity[2] = 0;
    motion = player_motion.action;
    if ((motion & 0xf2410000) == 0)
    {
        if (motion != 0x8000)
            this->SetActionGravity(event_slot, controls);
        if ((motion_state.flags & 1) != 0)
            this->UpdateSpeedIndex(event_slot);
        this->MovePlayerRelativeToCamera(event_slot);
        uint32 angle = (uint16)motion_state.heading.current;
        actor.pose.angles.euler.z = (sint16)angle;
    }
    if ((player_motion.action & 0xf2400000) == 0)
    {
        ObjectSlot::Checked(event_slot).ApplyPlayerVerticalMotion();
        player_lifecycle.TryEnterSurfaceMovement(event_slot);
    }
    if (player_motion.mode == 1)
    {
        PlayerContactProbe *contact = &this->ActiveProbe();
        contact->prev_face = contact->face;
    }
    else
    {
        PlayerContactProbe *contact = &this->ActiveProbe();
        contact->prev_face = SupportFace();
        contact->face = SupportFace();
    }
    PlayerContactProbe *contact = &this->ActiveProbe();
    contact->RememberNormal();
    flags = motion_state.flags;
    motion_state.flags = (uint16)((flags & 1) != 0 ? flags | 0x100 : flags & 0xfeff);
    if ((player_motion.action & 0x01028613) != 0)
    {
        this->asset.rots.commands[0].y = (sint16)(0);
    }
    this->asset.rots.commands[1].x = (sint16)(0);
    this->asset.rots.commands[0].x = (sint16)(0);
    if ((game_progress.game_flags & 0x10) == 0 && (player_motion.flags & 0x20000000) != 0)
    {
        game_progress.hud.ShowPawCoins();
        uint32 value = game_progress.lives;
        game_progress.hud.Show(0, value);
        game_progress.hud.ShowHealth();
        flags = player_motion.flags;
        player_motion.flags = flags & 0xdfffffff;
    }
    if ((game_progress.script_flags & 0x2000) != 0 && (controls->pressed & 0x8000) != 0 && voice_stream.CanPlay() != 0 && voice_stream.active == 0)
    {
        uint32 key = voice_stream.debug_row;
        uint32 text = voice_stream.RowOffset(key);
        uint32 length = (uint32)(sint16)voice_stream.rows[text];
        uint32 line = voice_stream.debug_line;
        if (line == length)
        {
            uint32 next = key + 1;
            voice_stream.debug_line = 0;
            voice_stream.debug_row = next;
            if (next == 0x126)
                voice_stream.debug_row = 0;
        }
        key = voice_stream.debug_row;
        line = voice_stream.debug_line;
        voice_stream.active = (uint8)(1);
        voice_stream.StartEntry(key, line);
        line = voice_stream.debug_line;
        voice_stream.cur_key = (uint32)(0xffffffff);
        voice_stream.mode = (uint8)(0);
        voice_stream.debug_line = line + 1;
    }
    this->TrackLookTarget(event_slot);
    uint32 result = player_motion.ability_flags & 0x20;
    if (result != 0)
        return particle_trails.UpdateAnimation(ObjectSlot::Checked(event_slot));
    return result;
}

uint32 PlayerLifecycle::ApplyPlayerThresholdCommand(ObjectSlot *event_slot, GameProgress *game, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080544, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *mount = this->objects.mount;
    if (mount != 0)
    {
        ObjectEventHandler target = mount->state.render.event_handler;
        if (target.Empty())
            return target.Token();
        return target.Invoke(mount, game, 0x3f2, command, frame);
    }
    const TravelThreshold &args = ScriptCommand<TravelThreshold>(command);
    PlayerTravel &travel = this->asset.runtime.travel;
    travel.threshold_limit = args.limit;
    travel.threshold_parameter = args.parameter;
    travel.threshold_counter = (sint16)((uint16)travel.threshold_counter + args.increment);
    if (args.limit < travel.threshold_counter)
        travel.threshold_counter = args.limit;
    sint32 clamped = travel.threshold_counter;
    sint32 threshold = args.threshold;
    if (threshold >= clamped)
        return 0;
    uint32 result = game_progress.main_flags & 0x40000;
    if (result == 0)
        return result;
    return this->CheckDeathHeight(event_slot);
}
