#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"
#include "script_suspension.h"

uint32 ObjectSlot::BeginLinkedRide(ObjectSlot *ride)
{
    FUNCTION_MARKER(0x8007e6b0, "SLUS_008.06");
    if ((this->state.behavior.player.flags & 1) != 0 || ride == 0)
        return 0;
    ObjectSlot &linked = *ride;
    LevelPlacement *desc = linked.state.render.placement;
    if (LevelPlacement::Checked(desc).paths == 0)
        return 0;
    uint32 owner = linked.state.render.resource;
    const LevelResource &resource = *level_res.Resource(owner);
    bool matches = memcmp(level_res.Name(resource.behavior_name), "zipline_", 8) == 0;
    if (matches)
        return this->BeginZiplineRide(linked);
    return this->BeginSwing(linked);
}

uint32 ObjectSlot::UpdateLinkedRide(ObjectSlot &linked)
{
    FUNCTION_MARKER(0x8007e758, "SLUS_008.06");
    uint32 owner = linked.state.render.resource;
    const LevelResource &resource = *level_res.Resource(owner);
    bool matches = memcmp(level_res.Name(resource.behavior_name), "zipline_", 8) == 0;
    if (matches)
        return this->UpdateZiplineRide(linked);
    return this->UpdateSwing(linked);
}

uint32 ObjectSlot::BeginSwing(ObjectSlot &linked)
{
    FUNCTION_MARKER(0x8007e7c0, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    audio_state.SetScriptVariable(0x7d, 1);
    ObjectRenderState &anchor = linked.state.render;
    SwingState &swing = linked.state.behavior.swing;
    sint32 initial_y = anchor.pose.pos.xyz.y;
    swing.movement = 1;
    swing.aligned = 0;
    uint32 rider_x = (uint32)actor.pose.pos.xyz.x;
    uint32 rider_z = (uint32)actor.pose.pos.xyz.z;
    uint32 linked_z = (uint32)anchor.pose.pos.xyz.z;
    uint32 linked_x = (uint32)anchor.pose.pos.xyz.x;
    uint32 angle = AngleFromXY(rider_z - linked_z, rider_x - linked_x);
    swing.angle = (uint32)((sint32)(angle << 16) >> 16);
    swing.amplitude = 0x4b0;
    uint32 saved_y = (uint32)initial_y;
    swing.target_y = saved_y;
    sint32 object_y = actor.pose.pos.xyz.y;
    swing.vertical_step = object_y < initial_y ? 0x80 : 0xffffff80;
    uint32 mag = swing.angle;
    if ((sint32)mag < 0)
        mag = 0 - mag;
    swing.angle_step = (sint32)mag < 0x401 ? 0x88 : 0xffffff78;
    actor.pose.animation = 0x31;
    uint32 flags = actor.event_flags;
    actor.pose.frame = 0;
    actor.event_flags = flags & 0xffffffef;
    return 1;
}

uint32 ObjectSlot::UpdateSwing(ObjectSlot &linked)
{
    FUNCTION_MARKER(0x8007e92c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    ObjectRenderState &anchor = linked.state.render;
    SwingState &swing = linked.state.behavior.swing;
    uint32 y = (uint32)actor.pose.pos.xyz.y;
    uint32 target_y = swing.target_y;
    uint32 distance = y - target_y;
    if ((sint32)distance < 0)
        distance = target_y - y;
    if ((sint32)distance < 0x40 && swing.angle == 0x400)
    {
        audio_state.SetScriptVariable(0x7d, 0);
        swing.movement = 0xffffffff;
        return 0;
    }
    if (swing.aligned == 0)
    {
        uint32 angle = swing.angle;
        uint32 step = swing.angle_step;
        swing.angle = (angle + step) & 0xfff;
    }
    y = (uint16)actor.pose.pos.xyz.y;
    uint32 vertical_step = (uint16)swing.vertical_step;
    actor.pose.pos.xyz.y = (sint16)(y + vertical_step);
    uint32 angle = swing.angle;
    uint32 cosine = FixedCosine(angle);
    uint32 product = cosine * 2000;
    uint32 ox = (uint16)anchor.pose.pos.xyz.x;
    actor.pose.pos.xyz.x = (sint16)(ox + (uint32)((sint32)product >> 12));
    angle = swing.angle;
    uint32 sine = FixedSine(angle);
    uint32 amplitude = swing.amplitude;
    product = amplitude * sine;
    sint32 cur_y = actor.pose.pos.xyz.y;
    uint32 oz = (uint16)anchor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(oz + (uint32)((sint32)product >> 12) - 0xc8);
    sint32 limit_y = (sint32)swing.target_y;
    bool clamp = false;
    if (limit_y < cur_y)
        clamp = (sint32)swing.vertical_step > 0;
    else if (cur_y < limit_y)
        clamp = (sint32)swing.vertical_step < 0;
    if (clamp)
    {
        uint32 height = (uint16)swing.target_y;
        actor.pose.pos.xyz.y = (sint16)height;
    }
    angle = swing.angle;
    uint32 step = swing.angle_step;
    if ((sint32)angle < 0)
        angle = 0 - angle;
    distance = angle - 0x400;
    if ((sint32)distance < 0)
        distance = 0 - distance;
    if ((sint32)step < 0)
        step = 0 - step;
    if ((sint32)distance < (sint32)step)
    {
        ox = (uint16)anchor.pose.pos.xyz.x;
        swing.angle = 0x400;
        actor.pose.pos.xyz.x = (sint16)ox;
        swing.aligned = 1;
    }
    return 1;
}

uint32 ObjectSlot::BeginZiplineRide(ObjectSlot &linked)
{
    FUNCTION_MARKER(0x8007eb0c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    LevelPlacement &desc = LevelPlacement::Checked(linked.state.render.placement);
    uint32 paths = desc.paths;
    PathTracks &tracks = PathTracks::FromLevel(paths);
    uint32 channel = tracks.position;
    uint32 point = tracks.cursors[0].ResetVector(channel);
    if (point == 0)
        return 0;
    const VectorPathKey &start_key = PathChannel::FromLevel(channel).VectorKey(0);
    ApproachPathPoint(actor.pose.pos.component, start_key.sample.component, 0x10000);
    if (tracks.rotation != 0)
    {
        channel = tracks.position;
        uint32 key = tracks.cursors[0].VectorElapsedTime(PathChannel::Optional(channel), 0, 0);
        channel = tracks.rotation;
        tracks.cursors[1].Seek(channel, key & 0xffff);
        channel = tracks.rotation;
        tracks.cursors[1].Interpolate(PathChannel::Optional(channel), actor.pose.angles.component);
    }
    actor.pose.animation = 0x41;
    uint32 flags = actor.event_flags;
    actor.pose.frame = 0;
    actor.event_flags = flags & 0xffffffef;
    game_progress.camera_modes.SetFlags(6);
    return 1;
}

uint32 ObjectSlot::UpdateZiplineRide(ObjectSlot &linked)
{
    FUNCTION_MARKER(0x8007ec48, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *desc = linked.state.render.placement;
    uint32 anim_id = actor.pose.animation;
    uint32 paths = LevelPlacement::Checked(desc).paths;
    uint32 result = 0;
    if (anim_id == 0x41)
    {
        uint32 flags = actor.flags;
        uint32 mode = actor.event_flags;
        actor.flags = flags | 0x100;
        result = 1;
        if ((mode & 0x10) != 0)
        {
            actor.event_flags = mode & 0xffffffef;
            actor.pose.animation = 0x42;
            actor.pose.frame = 0;
        }
    }
    else
    {
        PathTracks &tracks = PathTracks::FromLevel(paths);
        uint32 channel = tracks.position;
        if (channel != 0)
        {
            sint16 prev_sample[4];
            sint16 next_sample[4];
            const PathChannel *track = &PathChannel::FromLevel(channel);
            uint32 have_prev = tracks.cursors[0].Interpolate(track, prev_sample);
            uint32 direction = player_motion.flags;
            uint32 moved;
            if ((direction & 2) != 0)
                moved = tracks.cursors[0].Retreat(track);
            else
                moved = tracks.cursors[0].Advance(track);
            if (moved != 0)
            {
                if (tracks.cursors[0].Interpolate(track, next_sample) != 0 && have_prev)
                {
                    uint32 next = (uint16)next_sample[0];
                    uint32 previous = (uint16)prev_sample[0];
                    uint32 dx = next - previous;
                    sint32 sx = (sint16)dx;
                    next = (uint16)next_sample[1];
                    previous = (uint16)prev_sample[1];
                    uint32 dy = next - previous;
                    sint32 sy = (sint16)dy;
                    next = (uint16)next_sample[2];
                    previous = (uint16)prev_sample[2];
                    uint32 dz = next - previous;
                    sint32 sz = (sint16)dz;
                    result = 1;
                    uint32 sum = (uint32)(sx * sx) + (uint32)(sy * sy) + (uint32)(sz * sz);
                    if (sum != 0)
                    {
                        sint16 target[3];
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            target[axis] = next_sample[axis];
                        }
                        ApproachPathPoint(actor.pose.pos.component, target, sum << 2);
                        uint32 current = (uint16)actor.pose.pos.xyz.x;
                        previous = (uint16)actor.prev_pose.pos.xyz.x;
                        dx = current - previous;
                        sx = (sint16)dx;
                        current = (uint16)actor.pose.pos.xyz.y;
                        previous = (uint16)actor.prev_pose.pos.xyz.y;
                        dy = current - previous;
                        sy = (sint16)dy;
                        previous = (uint16)actor.prev_pose.pos.xyz.z;
                        current = (uint16)actor.pose.pos.xyz.z;
                        dz = current - previous;
                        sum = (uint32)(sx * sx) + (uint32)(sy * sy);
                        uint32 length;
                        if ((sint32)sum > 0x08000000)
                        {
                            uint32 root = FixedSquareRoot12(sum);
                            if ((sint32)root < 0)
                                root += 0x3f;
                            length = (uint32)((sint32)root >> 6);
                        }
                        else if ((sint32)sum > 0x80000)
                        {
                            uint32 root = FixedSquareRoot(sum << 4, 4) + 8;
                            length = (uint32)((sint32)root >> 4);
                        }
                        else
                        {
                            uint32 root = FixedSquareRoot12(sum << 12);
                            length = (uint32)((sint32)root >> 12);
                        }
                        uint32 y = (uint32)sy;
                        uint32 x = (uint32)sx;
                        uint32 angle = AngleFromXY(y, x);
                        uint32 yaw = (uint32)((sint32)(angle << 16) >> 16) + 0x400;
                        uint32 z = (uint32)(sint16)dz;
                        angle = AngleFromXY(0 - z, length);
                        uint32 pitch = (uint32)((sint32)(angle << 16) >> 16);
                        MATRIX local_matrix;
                        sint16 angles[4];
                        SetIdentityRotation(local_matrix);
                        RotateMatrixRowsY(pitch, local_matrix);
                        RotateMatrixRowsZ(yaw, local_matrix);
                        MatrixToEulerAngles(local_matrix, angles, 0x15);
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            uint32 value = (uint16)angles[axis];
                            actor.pose.angles.component[axis] = (sint16)value;
                        }
                    }
                }
            }
            if ((game_progress.mapped_controls[0].buttons.pressed & 0x80) != 0 || moved == 0)
            {
                uint32 current = (uint16)actor.pose.pos.xyz.x;
                uint32 previous = (uint16)actor.prev_pose.pos.xyz.x;
                uint32 dx = current - previous;
                result = 0;
                current = (uint16)actor.pose.pos.xyz.y;
                previous = (uint16)actor.prev_pose.pos.xyz.y;
                uint32 dy = (uint32)(sint16)(current - previous);
                player_motion.velocity[0] = (uint32)(sint16)dx;
                actor.pose.animation = 0x43;
                uint32 flags = actor.event_flags;
                actor.pose.frame = 0;
                player_motion.velocity[1] = dy;
                uint32 height = (uint16)actor.pose.pos.xyz.z;
                actor.event_flags = flags & 0xffffffef;
                actor.pose.pos.xyz.z = (sint16)(height - 0xc8);
            }
        }
    }
    if (result == 0)
    {
        game_progress.camera_modes.ClearFlags(2);
        game_progress.camera_modes.ClearFlags(4);
    }
    return result;
}

struct SwingReleaseHeader
{
    uint32 kind;
};

struct SwingRelease
{
    SwingReleaseHeader header;
    uint32 reserved;
    uint32 script;
};

uint32 PlayerLifecycle::UpdatePlayerRide(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007eff8, "SLUS_008.06");
    ObjectSlot &rider = ObjectSlot::Checked(event_slot);
    PlayerMotion &player_motion = rider.state.behavior.player;
    ObjectRenderState &actor = rider.state.render;
    uint32 frame = guest_stack - 0x30;
    ObjectSlot &ride = ObjectSlot::Checked(objects.ride);
    if (rider.UpdateLinkedRide(ride) != 0)
    {
        uint32 flags = actor.flags;
        uint32 mode = player_motion.flags;
        uint32 result = flags | 0x100;
        player_motion.flags = mode | 1;
        actor.flags = result;
        result |= 0x400000;
        actor.flags = result;
        return result;
    }
    uint32 flags = actor.flags;
    actor.flags = flags & 0xfffffeff;
    uint32 mode = player_motion.flags;
    flags = actor.flags;
    player_motion.flags = mode & 0xfffffffe;
    actor.flags = flags & 0xffbfffff;
    ObjectSlot &linked = ObjectSlot::Checked(objects.ride);
    uint32 owner = linked.state.render.resource;
    const uint8 *name = level_res.Name(level_res.Resource(owner)->behavior_name);
    bool matches = memcmp(name, "zipline_", 8) == 0;
    if (matches)
    {
        ZiplineDetachQuery detach;
        ObjectEventHandler target = linked.state.render.event_handler;
        if (!target.Empty())
        {
            target.Invoke(&linked, &game_progress, 1000, detach, frame);
            target = linked.state.render.event_handler;
            if (!target.Empty())
                target.Invoke(&linked, &game_progress, 1001, detach, frame);
        }
        if (detach.script != 0)
            script_suspension.RunObjectScript(&linked, detach.script + 4, frame);
    }
    else
    {
        uint32 desc = linked.state.render.custom_data;
        if (desc != 0)
        {
            uint32 kind = ScriptCommand<SwingReleaseHeader>(desc).kind;
            if (kind != 0 && kind < 0xb)
            {
                uint32 sequence = ScriptCommand<SwingRelease>(desc).script;
                script_suspension.RunObjectScript(&linked, sequence + 4, frame);
            }
        }
    }
    player_motion.action = 1;
    actor.pose.animation = 0x13;
    actor.pose.frame = 0;
    actor.pose.angles.euler.x = 0;
    actor.pose.angles.euler.y = 0;
    actor.pose.angles.euler.z = 0;
    return 0x13;
}

uint32 ObjectSlot::BeginPlayerRide()
{
    FUNCTION_MARKER(0x8007f1a4, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    ObjectRenderState &actor = this->state.render;
    ObjectSlot *linked = player_lifecycle.objects.ride;
    if (this->BeginLinkedRide(linked) == 0)
        return 0x10000;
    player_motion.action = 0x10000;
    uint32 flags = actor.flags;
    uint32 mode = player_motion.flags;
    player_motion.velocity[2] = 0;
    player_motion.velocity[1] = 0;
    player_motion.velocity[0] = 0;
    player_motion.acceleration[2] = 0;
    player_motion.acceleration[1] = 0;
    player_motion.acceleration[0] = 0;
    uint32 result = flags | 0x100;
    actor.flags = result;
    player_motion.flags = mode | 1;
    return result;
}

uint32 ZiplineState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_40");
    uint32 frame = guest_stack - 0x18;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).state.behavior.zipline.Initialize(event_slot);
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).state.behavior.zipline.Update();
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).state.behavior.zipline.Collide(event_slot, frame);
            return 1;
        case 1000:
            if (!event_data.zipline_detach)
                abort();
            event_data.zipline_detach->script = ObjectSlot::Checked(event_slot).state.behavior.zipline.detach_script;
            return 1;
        case 1001:
        {
            ZiplineState &state = ObjectSlot::Checked(event_slot).state.behavior.zipline;
            uint32 sound = state.sound_handle;
            if (sound != 0)
            {
                audio_state.StopEffect(sound);
                state.sound_handle = 0;
            }
            return 1;
        }
        default:
            return 0;
    }
}

void ZiplineState::Configure(uint32 commands)
{
    FUNCTION_MARKER(0x000000c4, "G3L_40");
    LevelCommandCursor command(commands);
    if (commands == 0)
        return;
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        if (kind == 0x25)
        {
            this->attach_script = command.parameters.ScriptAddress();
        }
        else if (kind == 0x26)
        {
            this->detach_script = command.parameters.ScriptAddress();
        }
        else if (kind == 0x27)
        {
            this->cooldown = (uint16)command.parameters[0];
        }
    }
}

void ZiplineState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x00000180, "G3L_40");
    this->detach_script = 0;
    this->attach_script = 0;
    this->cooldown = 60;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 resource = actor.resource;
    uint32 commands = level_res.Resource(resource)->custom_data;
    Configure(commands);
    commands = actor.custom_data;
    Configure(commands);
    uint32 flags = actor.flags;
    actor.flags = flags | 0x00100c00;
    this->timer = 0;
    this->sound_handle = 0;
}

void ZiplineState::Update()
{
    FUNCTION_MARKER(0x000001f8, "G3L_40");
    if (this->timer > 0)
        --this->timer;
}

void ZiplineState::Collide(ObjectSlot *event_slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000218, "G3L_40");
    uint32 frame = guest_stack - 0x28;
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 flags = ObjectSlot::Checked(player).state.behavior.player.flags;
    if ((flags & 1) != 0)
        return;
    if (this->timer != 0)
        return;
    uint32 script = this->attach_script;
    if (script != 0)
        script_suspension.RunObjectScript(&ObjectSlot::Checked(event_slot), script + 4, frame);
    this->timer = (sint16)this->cooldown;
    player_lifecycle.objects.ride = event_slot;
    flags = ObjectSlot::Checked(player).state.behavior.player.flags;
    ObjectSlot::Checked(player).state.behavior.player.flags = flags & 0xfffffffd;
    ObjectSlot::Checked(player).BeginPlayerRide();
    uint32 sound = audio_state.PlayDefaultEffect(0x934, 0);
    this->sound_handle = sound;
}
