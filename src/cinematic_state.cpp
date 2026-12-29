#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "level_resources.h"
#include "script_suspension.h"

CinematicSequences cinematic_sequences;

uint32 CinematicSequences::QueryCinematicTime(uint32 guest_stack, TextFormatOperands *operands) const
{
    FUNCTION_MARKER(0x8004d880, "SLUS_008.06");
    return CinematicPathTime(guest_stack - 0x18, operands);
}

uint32 CinematicSequences::SkipCinematic()
{
    FUNCTION_MARKER(0x8004dafc, "SLUS_008.06");
    return RequestCinematicSkip();
}

void CinematicSequences::Reset(void)
{
    FUNCTION_MARKER(0x8004EA20, "SLUS_008.06");
    this->ClearPlayback();
    this->Clear();
}

uint32 CinematicSequences::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004EA60, "SLUS_008.06");
    uint32 frame = guest_stack - 0xa8;
    uint32 rec = this->camera_path;
    uint32 second_rec = this->look_path;
    CameraPose pose;
    bool finished = rec == 0;
    if (!finished)
        finished = PathTracks::FromLevel(rec).position == 0;
    if (!finished)
    {
        uint32 sequence = this->on_start;
        if (sequence != 0)
        {
            this->on_start = 0;
            ObjectSlot *player = game_progress.level_bindings.player;
            script_suspension.RunObjectScript(player, sequence + 4, frame);
        }
        if (this->allow_skip != 0)
        {
            uint32 buttons = game_progress.raw_controls[0].held;
            if ((buttons & 0x4000) != 0 || this->skip_requested != 0)
            {
                this->skip_requested = 0;
                finished = true;
            }
            else
                this->FastForward();
        }
        if (!finished)
        {
            uint32 path = PathTracks::FromLevel(rec).position;
            sint16 sample_data[4];
            const sint16 *sample = this->camera_cursor.SampleForward(PathChannel::Optional(path), sample_data);
            if (sample == 0)
            {
                if ((sint16)this->loop_enabled != 0)
                {
                    camera_cursor.seg = loop_start;
                    camera_cursor.time_and_mode = camera_cursor.time_and_mode & 1;
                    path = PathTracks::FromLevel(rec).position;
                    sample = this->camera_cursor.SampleForward(PathChannel::Optional(path), sample_data);
                }
                finished = sample == 0;
            }
            if (!finished)
            {
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    pose.position[axis] = (uint16)sample[axis];
                }
                if (second_rec != 0)
                {
                    path = PathTracks::FromLevel(second_rec).position;
                    sint16 second_sample_data[4];
                    const sint16 *second_sample = this->look_cursor.SampleForward(PathChannel::Optional(path), second_sample_data);
                    if (second_sample == 0)
                    {
                        if ((sint16)this->loop_enabled != 0)
                        {
                            look_cursor.seg = loop_start;
                            look_cursor.time_and_mode = look_cursor.time_and_mode & 1;
                            path = PathTracks::FromLevel(second_rec).position;
                            second_sample = this->look_cursor.SampleForward(PathChannel::Optional(path), second_sample_data);
                        }
                        finished = second_sample == 0;
                    }
                    if (!finished)
                    {
                        for (uint32 index = 0; index < 3; ++index)
                        {
                            uint32 coord = (uint16)second_sample[index];
                            pose.pivot[index] = (uint16)coord;
                        }
                    }
                }
                else
                {
                    const ObjectPose &player = player_lifecycle.default_slot.state.render.pose;
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        pose.pivot[axis] = (uint16)player.pos.component[axis];
                    }
                }
            }
        }
    }
    if (finished)
    {
        if (this->restore_camera != 0)
        {
            uint32 count = game_progress.camera_modes.history_count;
            if (count != 0 && count <= 4)
            {
                uint32 mode = game_progress.camera_modes.active_mode;
                CameraHandler cur_target = CameraModes::HandlerFor(mode);
                if (cur_target != 0)
                {
                    uint32 prev_mode = game_progress.camera_modes.history[count - 1];
                    CameraHandler prev_target = CameraModes::HandlerFor(prev_mode);
                    CameraModes::Invoke(prev_target, 23, 0, frame);
                }
            }
        }
        this->finished = 1;
        game_progress.camera_modes.Pop(frame);
        this->FinishPlayback(frame);
        uint32 mode = game_progress.camera_modes.active_mode;
        CameraHandler target = CameraModes::HandlerFor(mode);
        if (target == 0)
            return 0;
        return CameraModes::Invoke(target, 1, 0, frame);
    }
    ComputeDirectionAndDistance(pose.angles, pose.pivot, pose.position);
    uint32 path = PathTracks::FromLevel(rec).rotation;
    if (path != 0)
    {
        uint32 available = this->rot_cursor.Advance(PathChannel::Optional(path));
        if (available == 0)
        {
            if ((sint16)this->loop_enabled != 0)
            {
                rot_cursor.seg = loop_start;
                rot_cursor.time_and_mode = rot_cursor.time_and_mode & 1;
                path = PathTracks::FromLevel(rec).rotation;
                available = this->rot_cursor.Advance(PathChannel::Optional(path));
            }
            if (available == 0)
                return game_progress.ApplyCameraPose(pose);
        }
        path = PathTracks::FromLevel(rec).rotation;
        sint16 rotation[4];
        const PathChannel &rot_track = PathChannel::FromLevel(path);
        if (rot_track.format != 1 || !this->rot_cursor.Interpolate(&rot_track, rotation))
            abort();
        MATRIX rot_matrix;
        BuildRotationMatrix((uint16)rotation[0], (uint16)rotation[1], (uint16)rotation[2], rot_matrix);
        MATRIX basis;
        MATRIX inverse;
        for (uint32 row = 0; row < 3; ++row)
        {
            basis.m[row][0] = rot_matrix.m[row][0];
            basis.m[row][1] = (sint16)(0u - (uint16)rot_matrix.m[row][2]);
            basis.m[row][2] = rot_matrix.m[row][1];
        }
        TransposeMatrix(&basis, &inverse);
        sint16 angles[4];
        MatrixToEulerAngles(inverse, angles, 0x15);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.angles[axis] = (uint16)(0u - (uint16)angles[axis]);
        }
    }
    return game_progress.ApplyCameraPose(pose);
}

void CinematicSequences::StartPlayback()
{
    FUNCTION_MARKER(0x8004EF14, "SLUS_008.06");
    this->ClearPlayback();
    if (camera_path == 0)
        return;
    const PathTracks &tracks = PathTracks::FromLevel(camera_path);
    uint32 sample = camera_cursor.ResetVector(tracks.position);
    rot_cursor.ResetRotation(tracks.rotation);
    if (sample != 0)
    {
        (void)PathChannel::FromLevel(tracks.position).VectorKey(0);
        if (look_path != 0)
        {
            look_cursor.ResetVector(PathTracks::FromLevel(look_path).position);
        }
    }
}

uint32 CinematicSequences::FinishPlayback(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004EFCC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    game_progress.ScriptClearCinematicFlags();
    uint32 sequence = this->on_done;
    if (sequence != 0)
    {
        this->on_done = 0;
        ObjectSlot *player = game_progress.level_bindings.player;
        script_suspension.RunObjectScript(player, sequence + 4, frame);
    }
    uint32 result = this->allow_skip;
    if (result != 0)
    {
        result = LevelBindings::root;
        uint32 flags = game_progress.game_flags;
        game_progress.game_flags = flags & 0xffffff7f;
    }
    return result;
}

uint32 CinematicSequences::Configure(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004f044, "SLUS_008.06");
    static const uint32 key_isat = 0x74617369;
    static const uint32 key_look = 0x6b6f6f6c;
    static const uint32 key_spee = 0x65657073;
    static const uint32 key_when = 0x6e656877;
    static const uint32 key_atst = 0x74737461;
    static const uint32 key_fast = 0x74736166;
    static const uint32 key_nofa = 0x61666f6e;
    static const uint32 key_padding = 0x5f5f5f5f;
    static const uint32 key_done = 0x656e6f64;
    static const uint32 key_art = 0x5f747261;
    static const uint32 key_slow = 0x776f6c73;
    static const uint32 key_nosk = 0x6b736f6e;
    static const uint32 key_ip = 0x5f5f7069;
    static const uint32 key_st = 0x5f5f7473;
    static const uint32 key_keep = 0x7065656b;
    static const uint32 key_loop = 0x706f6f6c;
    static const uint32 key_back = 0x6b636162;
    uint32 frame = guest_stack - 0x38;
    uint32 when_done = 0;
    uint32 at_start = 0;
    uint32 allow_skip = 1;
    uint32 allow_fast = 1;
    uint32 extra = 0;
    uint32 loop_val = 0;
    uint32 loop_enabled = 0;
    this->Clear();
    if (fields.HasField())
    {
        uint32 is_at_key = key_isat;
        uint32 look_key = key_look;
        uint32 mode_key = key_spee;
        uint32 done_key = key_when;
        uint32 start_key = key_atst;
        uint32 first_mode = key_fast;
        uint32 no_fast_key = key_nofa;
        do
        {
            uint32 word = fields.Header().prefix;
            uint32 header_suffix;
            uint32 expected;
            uint32 value;
            if (word == is_at_key)
            {
                header_suffix = fields.Header().suffix;
                expected = key_padding;
                if (header_suffix == expected)
                {
                    value = fields.Value();
                    if (value != 0)
                        value = level_res.Placement(value).paths;
                    this->camera_path = value;
                    goto next_rec;
                }
                word = fields.Header().prefix;
            }
            if (word == look_key)
            {
                value = fields.Value();
                if (value != 0)
                    value = level_res.Placement(value).paths;
                this->look_path = value;
                goto next_rec;
            }
            if (word == done_key)
            {
                header_suffix = fields.Header().suffix;
                expected = key_done;
                if (header_suffix == expected)
                {
                    when_done = fields.Value();
                    goto next_rec;
                }
            }
            word = fields.Header().prefix;
            if (word == start_key)
            {
                header_suffix = fields.Header().suffix;
                expected = key_art;
                if (header_suffix == expected)
                {
                    at_start = fields.Value();
                    goto next_rec;
                }
            }
            word = fields.Header().prefix;
            if (word == mode_key)
            {
                value = fields.Value();
                if (value == first_mode)
                    game_progress.camera_modes.transition_mode = 0;
                else
                {
                    expected = key_slow;
                    if (value == expected)
                        game_progress.camera_modes.transition_mode = 8;
                }
                goto next_rec;
            }
            expected = key_nosk;
            if (word == expected)
            {
                header_suffix = fields.Header().suffix;
                expected = key_ip;
                if (header_suffix == expected)
                {
                    allow_skip = 0;
                    goto next_rec;
                }
            }
            word = fields.Header().prefix;
            if (word == no_fast_key)
            {
                header_suffix = fields.Header().suffix;
                expected = key_st;
                if (header_suffix == expected)
                {
                    allow_fast = 0;
                    goto next_rec;
                }
            }
            word = fields.Header().prefix;
            expected = key_keep;
            if (word == expected)
            {
                extra = 1;
                goto next_rec;
            }
            expected = key_loop;
            if (word == expected)
            {
                header_suffix = fields.Header().suffix;
                expected = key_back;
                if (header_suffix == expected)
                {
                    loop_val = (uint16)fields.Value();
                    loop_enabled = 1;
                }
            }
        next_rec:
            fields.Next();
        } while (fields.HasField());
    }
    uint32 result = this->camera_path;
    if (result == 0)
        return result;
    game_progress.ScriptSetCinematicFlags();
    result = game_progress.camera_modes.Select(5, frame);
    if (result == 0)
        return game_progress.ScriptClearCinematicFlags();
    this->on_done = when_done;
    this->on_start = at_start;
    this->allow_skip = allow_skip;
    this->allow_fast = allow_fast;
    this->restore_camera = extra;
    this->loop_enabled = loop_enabled;
    this->loop_start = loop_val;
    uint32 flags = game_progress.game_flags;
    if (allow_skip != 0)
    {
        result = flags | 0x80;
        game_progress.game_flags = result;
    }
    else
    {
        game_progress.game_flags = flags & 0xffffff7f;
        result = LevelBindings::root;
    }
    return result;
}

uint32 CinematicSequences::FastForward()
{
    FUNCTION_MARKER(0x8004F3D4, "SLUS_008.06");
    uint32 result = this->allow_skip;
    if (result == 0)
        return result;
    result = this->allow_fast;
    if (result == 0)
        return result;
    result = game_progress.raw_controls[0].held & 0xf0;
    if (result == 0)
        return result;
    sint16 sample[4];
    uint32 rec = this->camera_path;
    if (rec != 0)
    {
        uint32 path = PathTracks::FromLevel(rec).position;
        this->camera_cursor.SampleForward(PathChannel::Optional(path), sample);
        result = this->camera_path;
        path = PathTracks::FromLevel(result).rotation;
        if (path != 0)
            result = this->rot_cursor.SampleForward(PathChannel::Optional(path), sample) != 0 ? 0x800a2118 : 0;
    }
    rec = this->look_path;
    if (rec != 0)
    {
        uint32 path = PathTracks::FromLevel(rec).position;
        result = this->look_cursor.SampleForward(PathChannel::Optional(path), sample) != 0 ? 0x800a2118 : 0;
    }
    return result;
}

uint32 CinematicSequences::ReadPose(CameraPose &pose)
{
    FUNCTION_MARKER(0x8004F488, "SLUS_008.06");
    uint32 channel = camera_path != 0 ? PathTracks::FromLevel(camera_path).position : 0;
    if (!camera_path || !camera_cursor.ResetVector(channel))
        abort();
    const VectorPathKey &start = PathChannel::FromLevel(channel).VectorKey(0);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.position[axis] = (uint16)start.sample.component[axis];
    }
    channel = look_path != 0 ? PathTracks::FromLevel(look_path).position : 0;
    if (look_path != 0 && look_cursor.ResetVector(channel) != 0)
    {
        const VectorPathKey &start_key = PathChannel::FromLevel(channel).VectorKey(0);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.pivot[axis] = (uint16)start_key.sample.component[axis];
        }
    }
    else
    {
        const ObjectPose &player = player_lifecycle.default_slot.state.render.pose;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.pivot[axis] = (uint16)player.pos.component[axis];
        }
    }
    uint32 result = ComputeDirectionAndDistance(pose.angles, pose.pivot, pose.position);
    pose.distance = result;
    return result;
}

uint32 CinematicSequences::CinematicPathTime(uint32 guest_stack, TextFormatOperands *operands) const
{
    FUNCTION_MARKER(0x8004f584, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 mode = game_progress.camera_modes.active_mode;
    if (mode != 5)
        return 0xffffffff;
    uint32 desc = camera_path;
    uint32 path = PathTracks::FromLevel(desc).position;
    if (operands != 0)
        operands->fmt_arg0 = 0x800a22c0;
    // text measurement observes the original temporary cursor address
    uint32 text_dst = frame - 0x20 + 0x10;
    return camera_cursor.VectorElapsedTime(PathChannel::Optional(path), text_dst, operands) & 0xffff;
}

uint32 CinematicSequences::RequestCinematicSkip()
{
    FUNCTION_MARKER(0x8004f5d4, "SLUS_008.06");
    skip_requested = 1;
    return 1;
}

uint32 CinematicSequences::HandleEvent(uint32 event, const CameraEventPayload &data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F5E4, "SLUS_008.06");
    uint32 payload = data.value;
    uint32 frame = guest_stack - 0x20;
    switch (event)
    {
        case 0:
            this->StartPlayback();
            return 1;
        case 1:
            this->Update(frame);
            return 1;
        case 2:
            if (this->finished == 0)
            {
                uint32 count = game_progress.camera_modes.history_count;
                if (count != 0 && count <= 4)
                {
                    --count;
                    game_progress.camera_modes.history_count = count;
                    game_progress.camera_modes.history[count] = 0;
                }
                this->FinishPlayback(frame);
            }
            return 1;
        case 4:
            this->ReadPose(*data.pose);
            return 1;
        case 6:
            this->Reset();
            return 1;
        case 7:
            return 1;
        case 11:
        {
            game_progress.camera_modes.Pop(frame);
            uint32 mode = game_progress.camera_modes.active_mode;
            CameraHandler target = CameraModes::HandlerFor(mode);
            if (target != 0)
            {
                CameraModes::Invoke(target, 11, (uint16)payload, frame);
            }
            return 1;
        }
        case 24:
            return payload == 19 || payload == 6;
        default:
            return 0;
    }
}
