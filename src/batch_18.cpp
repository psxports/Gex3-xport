#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

CinematicSequences cinematic_sequences;

void CinematicSequences::Reset(void)
{
    FUNCTION_MARKER(0x8004EA20, "SLUS_008.06");
    this->ClearPlayback();
    this->Clear();
}

void CinematicSequences::StartPlayback(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004EF14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 result;
    this->ClearPlayback();
    uint32 record = this->camera_path;
    uint32 sample = 0;
    if (record != 0)
    {
        uint32 channel = r_u32(record);
        sample = ResetVectorCursor(channel, this->camera_cursor.bytes);
        record = this->camera_path;
        channel = r_u32(record + 4);
        ResetRotationCursor(channel, this->rotation_cursor.bytes);
    }
    if (sample != 0)
    {
        result = r_u16(sample);
        uint32 second_record = this->look_path;
        this->prev_sample[0] = (uint16)(result);
        result = r_u16(sample + 2);
        this->prev_sample[1] = (uint16)(result);
        result = r_u16(sample + 4);
        this->prev_sample[2] = (uint16)(result);
        if (second_record != 0)
        {
            uint32 channel = r_u32(second_record);
            ResetVectorCursor(channel, this->look_cursor.bytes);
        }
    }
}

uint32 CinematicSequences::FinishPlayback(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004EFCC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    G3Function80016F24();
    uint32 sequence = this->on_done;
    if (sequence != 0)
    {
        this->on_done = 0;
        uint32 player = r_u32(game + 0x50);
        script_suspension.RunObjectScript(player, sequence + 4, frame);
    }
    uint32 result = this->allow_skip;
    if (result != 0)
    {
        result = game_progress.game_root_address;
        uint32 flags = game_progress.game_flags;
        game_progress.game_flags = flags & 0xffffff7f;
    }
    return result;
}

uint32 CinematicSequences::ReadPose(uint8 *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F488, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 record = this->camera_path;
    uint32 sample = 0;
    if (record != 0)
    {
        uint32 channel = r_u32(record);
        sample = ResetVectorCursor(channel, this->camera_cursor.bytes);
    }
    if (sample != 0)
    {
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 coordinate = r_u16(sample + index * 2);
            WriteLe16(state + index * 2, (uint16)coordinate);
        }
    }
    record = this->look_path;
    sample = 0;
    if (record != 0)
    {
        uint32 channel = r_u32(record);
        sample = ResetVectorCursor(channel, this->look_cursor.bytes);
    }
    if (sample != 0)
    {
        for (uint32 index = 0; index < 3; ++index)
        {
            uint32 coordinate = r_u16(sample + index * 2);
            WriteLe16(state + 6 + index * 2, (uint16)coordinate);
        }
    }
    else
    {
        uint32 player = player_lifecycle.object_address;
        uint32 position = player + 0x58;
        uint32 high_address = position + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
        uint32 low_lane = position & 3;
        uint32 low = r_masked_u32(position & 0xfffffffc, (15u << low_lane) & 15);
        uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
        uint32 z = (uint32)r_s16(player + 0x5c);
        WriteLe16(state + 6, (uint16)word);
        WriteLe16(state + 8, (uint16)(word >> 16));
        WriteLe16(state + 0x0a, (uint16)z);
    }
    uint32 result = G3VectorDirectionAndDistance(state + 0x0c, state + 6, state);
    WriteLe16(state + 0x14, (uint16)result);
    WriteLe16(state + 0x16, (uint16)(result >> 16));
    return result;
}

uint32 CinematicSequences::Update(uint32 object, uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004EA60, "SLUS_008.06");
    uint32 frame = guest_stack - 0xa8;
    uint32 record = this->camera_path;
    uint32 second_record = this->look_path;
    bool finished = record == 0;
    if (!finished)
        finished = r_u32(record) == 0;
    if (!finished)
    {
        uint32 sequence = this->on_start;
        if (sequence != 0)
        {
            this->on_start = 0;
            uint32 player = r_u32(game + 0x50);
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
                this->FastForward(game, frame);
        }
        if (!finished)
        {
            uint32 path = r_u32(record);
            uint8 sample_data[8];
            const uint8 *sample = SamplePathForward(path, this->camera_cursor.bytes, sample_data, frame);
            if (sample == 0)
            {
                if ((sint16)this->loop_enabled != 0)
                {
                    uint32 restart = this->loop_start;
                    WriteLe16(this->camera_cursor.bytes, (uint16)restart);
                    uint32 cursor = (ReadLe16(this->camera_cursor.bytes) | ((uint32)ReadLe16(this->camera_cursor.bytes + 2) << 16));
                    WriteLe16(this->camera_cursor.bytes, (uint16)cursor);
                    WriteLe16(this->camera_cursor.bytes + 2, (uint16)((cursor & 0x1ffff) >> 16));
                    path = r_u32(record);
                    sample = SamplePathForward(path, this->camera_cursor.bytes, sample_data, frame);
                }
                finished = sample == 0;
            }
            if (!finished)
            {
                if (this->sample_delay == 0)
                {
                    for (uint32 index = 0; index < 3; ++index)
                    {
                        uint32 coordinate = ReadLe16(sample + index * 2);
                        w_u16(frame + 0x10 + index * 2, coordinate);
                    }
                }
                else
                {
                    uint32 x = this->prev_sample[0];
                    uint32 y = this->prev_sample[1];
                    uint32 z = this->prev_sample[2];
                    w_u16(frame + 0x10, x);
                    w_u16(frame + 0x12, y);
                    w_u16(frame + 0x14, z);
                }
                if (this->sample_delay != 0)
                {
                    for (uint32 index = 0; index < 3; ++index)
                    {
                        uint32 coordinate = ReadLe16(sample + index * 2);
                        this->prev_sample[index] = (uint16)coordinate;
                    }
                }
                else if (second_record != 0)
                {
                    path = r_u32(second_record);
                    uint8 second_sample_data[8];
                    const uint8 *second_sample = SamplePathForward(path, this->look_cursor.bytes, second_sample_data, frame);
                    if (second_sample == 0)
                    {
                        if ((sint16)this->loop_enabled != 0)
                        {
                            uint32 restart = this->loop_start;
                            WriteLe16(this->look_cursor.bytes, (uint16)restart);
                            uint32 cursor = (ReadLe16(this->look_cursor.bytes) | ((uint32)ReadLe16(this->look_cursor.bytes + 2) << 16));
                            WriteLe16(this->look_cursor.bytes, (uint16)cursor);
                    WriteLe16(this->look_cursor.bytes + 2, (uint16)((cursor & 0x1ffff) >> 16));
                            path = r_u32(second_record);
                            second_sample = SamplePathForward(path, this->look_cursor.bytes, second_sample_data, frame);
                        }
                        finished = second_sample == 0;
                    }
                    if (!finished)
                    {
                        for (uint32 index = 0; index < 3; ++index)
                        {
                            uint32 coordinate = ReadLe16(second_sample + index * 2);
                            w_u16(frame + 0x16 + index * 2, coordinate);
                        }
                    }
                }
                else
                {
                    uint32 player = player_lifecycle.object_address;
                    uint32 position = player + 0x58;
                    uint32 high_address = position + 3;
                    uint32 high_lane = high_address & 3;
                    uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                    uint32 low_lane = position & 3;
                    uint32 low = r_masked_u32(position & 0xfffffffc, (15u << low_lane) & 15);
                    uint32 word = low_lane == 0 ? low : (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
                    uint32 z = (uint32)r_s16(player + 0x5c);
                    high_address = frame + 0x19;
                    high_lane = high_address & 3;
                    w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1u << (high_lane + 1)) - 1);
                    uint32 low_address = frame + 0x16;
                    low_lane = low_address & 3;
                    w_masked_u32(low_address & 0xfffffffc, word << (low_lane * 8), (15u << low_lane) & 15);
                    w_u16(frame + 0x1a, z);
                }
            }
        }
    }
    if (finished)
    {
        if (this->restore_camera != 0)
        {
            uint32 count = game_progress.camera_history_count;
            if (count != 0 && count <= 4)
            {
                uint32 mode = game_progress.camera_current_state;
                G3CameraHandler current_target = G3CameraStateHandler(mode);
                if (current_target != 0)
                {
                    uint32 previous_mode = game_progress.camera_history[count - 1];
                    uint32 current_game = game_progress.game_root_address;
                    G3CameraHandler previous_target = G3CameraStateHandler(previous_mode);
                    G3InvokeCameraHandler(previous_target, object, current_game, 23, 0, frame);
                }
            }
        }
        this->finished = 1;
        G3Function80013C54(object, frame);
        uint32 mode_argument = game_progress.camera_current_state;
        (void)mode_argument;
        this->FinishPlayback(game, frame);
        uint32 mode = game_progress.camera_current_state;
        G3CameraHandler target = G3CameraStateHandler(mode);
        if (target == 0)
            return 0;
        uint32 current_game = game_progress.game_root_address;
        return G3InvokeCameraHandler(target, object, current_game, 1, 0, frame);
    }
    uint32 result = G3VectorDirectionAndDistance((uint8 *)psx_addr(frame + 0x1c, 6), (const uint8 *)psx_addr(frame + 0x16, 6), (const uint8 *)psx_addr(frame + 0x10, 6));
    w_u32(frame + 0x24, result);
    uint32 path = r_u32(record + 4);
    if (path != 0)
    {
        uint32 available = AdvancePathCursor(path, this->rotation_cursor.bytes);
        if (available == 0)
        {
            if ((sint16)this->loop_enabled != 0)
            {
                uint32 restart = this->loop_start;
                WriteLe16(this->rotation_cursor.bytes, (uint16)restart);
                uint32 cursor = (ReadLe16(this->rotation_cursor.bytes) | ((uint32)ReadLe16(this->rotation_cursor.bytes + 2) << 16));
                WriteLe16(this->rotation_cursor.bytes, (uint16)cursor);
                    WriteLe16(this->rotation_cursor.bytes + 2, (uint16)((cursor & 0x1ffff) >> 16));
                path = r_u32(record + 4);
                available = AdvancePathCursor(path, this->rotation_cursor.bytes);
            }
            if (available == 0)
                return game_progress.ApplyCameraPose(object, (const uint8 *)psx_addr(frame + 0x10, 20));
        }
        path = r_u32(record + 4);
        uint8 rotation[8];
        for (uint32 index = 0; index < 8; ++index)
            rotation[index] = r_u8(frame + 0x28 + index);
        InterpolatePath(path, this->rotation_cursor.bytes, rotation, frame);
        uint8 rotation_matrix[20];
        BuildRotationMatrix(rotation, rotation_matrix);
        uint32 first = ReadLe16(rotation_matrix + 0x00);
        uint32 second = ReadLe16(rotation_matrix + 0x06);
        uint32 third = ReadLe16(rotation_matrix + 0x0c);
        uint32 fourth = ReadLe16(rotation_matrix + 0x0e);
        w_u16(frame + 0x50, first);
        first = ReadLe16(rotation_matrix + 0x04);
        w_u16(frame + 0x56, second);
        second = ReadLe16(rotation_matrix + 0x0a);
        w_u16(frame + 0x5c, third);
        third = ReadLe16(rotation_matrix + 0x08);
        w_u16(frame + 0x52, 0u - first);
        first = ReadLe16(rotation_matrix + 0x10);
        w_u16(frame + 0x58, 0u - second);
        second = ReadLe16(rotation_matrix + 0x02);
        w_u16(frame + 0x60, fourth);
        w_u16(frame + 0x5a, third);
        w_u16(frame + 0x5e, 0u - first);
        w_u16(frame + 0x54, second);
        TransposeMatrix((MATRIX *)psx_addr(frame + 0x50, 18), (MATRIX *)psx_addr(frame + 0x70, 18));
        G3MatrixToAngles((const uint8 *)psx_addr(frame + 0x70, 18), (uint8 *)psx_addr(frame + 0x28, 8), 0x15);
        first = r_u16(frame + 0x28);
        second = r_u16(frame + 0x2c);
        w_u16(frame + 0x1c, 0u - first);
        first = r_u16(frame + 0x2a);
        w_u16(frame + 0x20, 0u - second);
        w_u16(frame + 0x1e, 0u - first);
    }
    return game_progress.ApplyCameraPose(object, (const uint8 *)psx_addr(frame + 0x10, 20));
}

uint32 CinematicSequences::FastForward(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004F3D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 result = this->allow_skip;
    if (result == 0)
        return result;
    result = this->allow_fast;
    if (result == 0)
        return result;
    result = game_progress.raw_controls[0].held & 0xf0;
    if (result == 0)
        return result;
    uint8 sample[8];
    uint32 record = this->camera_path;
    if (record != 0)
    {
        uint32 path = r_u32(record);
        SamplePathForward(path, this->camera_cursor.bytes, sample, frame);
        result = this->camera_path;
        path = r_u32(result + 4);
        if (path != 0)
            result = SamplePathForward(path, this->rotation_cursor.bytes, sample, frame) != 0 ? 0x800a2118 : 0;
    }
    record = this->look_path;
    if (record != 0)
    {
        uint32 path = r_u32(record);
        result = SamplePathForward(path, this->look_cursor.bytes, sample, frame) != 0 ? 0x800a2118 : 0;
    }
    return result;
}

uint32 G3Function80061078(uint8 *output, const uint8 *position, const uint8 *target, uint32 radius, uint32 argument4, uint32 argument5, uint32 argument6, uint32 argument7, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80061078, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint8 workspace[36];
    uint8 previous[6];
    for (uint32 byte = 0; byte < 6; ++byte)
        workspace[byte] = position[byte];
    workspace[6] = (uint8)radius;
    workspace[7] = (uint8)(radius >> 8);
    for (uint32 byte = 0; byte < 6; ++byte)
        previous[byte] = target[byte];
    uint32 context_words[7] = {frame + 0x18, frame + 0x40, 0x80060074, 0, 0, argument4, 0};
    for (uint32 index = 0; index < 7; ++index)
    {
        uint32 value = context_words[index];
        for (uint32 byte = 0; byte < 4; ++byte)
            workspace[8 + index * 4 + byte] = (uint8)(value >> (byte * 8));
    }
    return collision_state.Query(output, workspace + 8, workspace, previous, argument4, argument5, argument6, argument7, frame);
}

uint32 G3Function8005402C(void)
{
    FUNCTION_MARKER(0x8005402C, "SLUS_008.06");
    return 0;
}
