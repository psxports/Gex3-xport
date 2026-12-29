#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_resources.h"
#include "script_suspension.h"
#include "level_selection.h"

uint32 LevelResourceList::SetObjectMirrorFlags(ScriptFields fields)
{
    FUNCTION_MARKER(0x8002af90, "SLUS_008.06");
    static const uint32 object_word = 0x656a626f;
    static const uint32 clear_word = 0x61656c63;
    static const uint32 set_word = 0x5f746573;
    static const uint32 semi_word = 0x696d6573;
    static const uint32 mirror_word = 0x7272696d;
    uint32 object = 0;
    while (fields.HasField())
    {
        uint32 word = fields.Header().prefix;
        uint32 expected = object_word;
        if (word == expected)
        {
            fields.Next();
            if (!fields.HasField())
                break;
            object = this->FindByName((const uint8 *)&fields.Header());
        }
        else
        {
            expected = clear_word;
            bool clear = word == expected;
            bool sel = clear;
            if (!sel)
            {
                expected = set_word;
                sel = word == expected;
            }
            if (sel)
            {
                word = fields.Value();
                expected = semi_word;
                if (word == expected)
                {
                    memcpy(&word, fields.ValueName() + 4, sizeof(word));
                    expected = mirror_word;
                    if (word == expected && object != 0)
                    {
                        uint32 &flags = this->Resource(object)->event_flags;
                        flags = clear ? flags & 0xff7fffff : flags | 0x00800000;
                    }
                }
            }
        }
        fields.Next();
    }
    return 0;
}

uint32 GameProgress::EvaluateGameStateCommand(ScriptFields fields)
{
    FUNCTION_MARKER(0x80027960, "SLUS_008.06");
    static const uint32 remember_0 = 0x656d6572;
    static const uint32 remember_1 = 0x7265626d;
    static const uint32 forget_0 = 0x67726f66;
    static const uint32 forget_1 = 0x5f5f7465;
    static const uint32 if_word = 0x5f5f6669;
    static const uint32 if_coin_0 = 0x6f636669;
    static const uint32 if_coin_1 = 0x6f626e69;
    static const uint32 call_word = 0x6c6c6163;
    uint32 word = fields.Header().prefix;
    uint32 expected = remember_0;
    if (word == expected)
    {
        word = fields.Header().suffix;
        expected = remember_1;
        if (word == expected)
        {
            this->SetNamedFlag(this, fields.ValueName(), 1);
            return 0;
        }
    }
    word = fields.Header().prefix;
    expected = forget_0;
    if (word == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = forget_1;
        if (header_suffix == expected)
        {
            this->SetNamedFlag(this, fields.ValueName(), 0);
            return 0;
        }
    }
    else
        word = fields.Header().prefix;
    expected = if_word;
    if (word == expected)
    {
        uint32 value;
        uint32 valid = this->ReadNamedFlag(fields.ValueName(), &value, 0);
        if (valid == 0)
            return 0xffffffff;
        if (fields.Find(call_word))
            return value != 0 ? fields.Value() : 0xfffffffe;
        return value != 0 ? 0xfffffffe : 0xffffffff;
    }
    expected = if_coin_0;
    if (word != expected)
        return 0;
    word = fields.Header().suffix;
    expected = if_coin_1;
    if (word != expected)
        return 0;
    uint32 placement = fields.Value();
    if (placement == 0)
        return 0;
    uint32 bit = level_res.Placement(placement).ResourceOrdinal();
    sint32 flags = (sint16)this->ReadScriptCoinMask();
    return (((uint32)(flags >> (bit & 31))) & 1) != 0 ? 0xfffffffe : 0xffffffff;
}

struct CameraPosition
{
    uint16 coords[3];
};

struct CameraEndPosition
{
    uint32 reserved[4];
    CameraPosition position;
};

struct CameraBookmark
{
    CameraPosition position;
    uint16 reserved_06[3];
    uint16 yaw;
};

uint32 GameProgress::ApplyFollowCameraCommand(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057c44, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    static const uint32 keys[15][2] = {
        {0x706d756a, 0x65766f6d}, // Jumpmove
        {0x706d756a, 0x746c6974}, // Jumptilt
        {0x74736964, 0x5f78616d}, // Distmax_
        {0x6f746f67, 0x5f6d6163}, // Gotocam_
        {0x6f746f67, 0x5f736f70}, // Gotopos_
        {0x6f746f67, 0x70646e65}, // Gotoendp
        {0x73657270, 0x69647465}, // Presetdi
        {0x6d627573, 0x5f65646f}, // Submode_
        {0x6d697773, 0x6c696563}, // Swimceil
        {0x6c6c6f63, 0x5f656469}, // Collide_
        {0x6f626f6e, 0x5f5f5f78}, // Nobox___
        {0x726f6f64, 0x6e65706f}, // Dooropen
        {0x726f6f64, 0x736f6c63}, // Doorclos
        {0x6d697773, 0x75726874}, // Swimthru
        {0x6e727574, 0x69646172}, // Turnradi
    };
    uint32 word = 0;
    bool prev_first_match = false;
    for (uint32 operation = 0; operation < 15; ++operation)
    {
        if (operation == 0 || (operation & 1) != 0 || !prev_first_match)
            word = fields.Header().prefix;
        uint32 expected = keys[operation][0];
        prev_first_match = word == expected;
        if (!prev_first_match)
            continue;
        uint32 header_suffix = fields.Header().suffix;
        expected = keys[operation][1];
        if (header_suffix != expected)
            continue;
        switch (operation)
        {
            case 0:
            {
                this->camera_heading_override = (uint32)(1);
                uint32 result = (uint16)this->camera_aim.saved_angles.euler.x;
                this->follow_camera.motion_pitch = (uint16)(result);
                return result;
            }
            case 1:
                this->camera_heading_override = (uint32)(0);
                return 0x800a0000;
            case 2:
            {
                uint32 distance = fields.Value();
                uint32 current = this->follow_camera.motion_radius;
                if ((sint32)distance >= (sint32)current)
                    return 0;
                this->follow_camera.motion_radius = (uint32)(distance);
                uint32 value = (uint16)fields.Value();
                this->follow_camera.motion_distance = (uint16)(value);
                value = fields.Value();
                this->follow_camera.motion_radius_prev = (uint32)(value);
                return value;
            }
            case 3:
            {
                uint32 result = this->HasSavedPosition();
                if (result != 0)
                    return result;
                uint32 source = fields.Value();
                if (source == 0)
                    return 0;
                uint32 target_angle = ScriptCommand<CameraBookmark>(source).yaw;
                uint32 cur_angle = (uint16)this->camera_aim.saved_angles.euler.z;
                return this->follow_camera.RotateAroundTarget((sint16)(target_angle - cur_angle), frame);
            }
            case 4:
            case 5:
            {
                uint32 result = this->HasSavedPosition();
                if (result != 0)
                    return result;
                uint32 source = fields.Value();
                if (source == 0)
                    return 0;
                const uint16 *position = operation == 4 ? ScriptCommand<CameraPosition>(source).coords : ScriptCommand<CameraEndPosition>(source).position.coords;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    uint32 value = position[axis];
                    this->camera_aim.position.component[axis] = (sint16)(value);
                }
                return this->follow_camera.ResetAfterDisplacement();
            }
            case 6:
            {
                uint32 tilt = this->camera_base_pitch;
                uint32 distance = this->camera_base_distance;
                this->follow_camera.motion_distance = (uint16)(distance);
                this->follow_camera.motion_pitch = (uint16)(tilt);
                uint32 result = FollowCamera::HeightFromPitch((uint32)(sint32)(sint16)tilt, (uint32)(sint32)(sint16)distance);
                this->follow_camera.motion_height = (uint16)(result);
                return result;
            }
            case 7:
            {
                uint32 mode = fields.Value();
                expected = 0x6f736261;
                if (mode == expected)
                {
                    this->camera_tracking_mode = (uint32)(2);
                    return 2;
                }
                expected = 0x6c6c6f66;
                this->camera_tracking_mode = (uint32)(mode == expected ? 1 : 0);
                return 1;
            }
            case 8:
            case 13:
            {
                uint32 result = fields.Value() == 0;
                if (operation == 8)
                    this->camera_horizontal_lock = result;
                else
                    this->camera_vertical_lock = result;
                return result;
            }
            case 9:
            {
                uint32 result = this->camera_control_flags | 0x200;
                this->camera_control_flags = result;
                ScriptBounds bounds = fields.Bounds();
                for (uint32 index = 0; index < 3; ++index)
                {
                    this->SetCameraClipWord(index, bounds.words[index]);
                }
                return result;
            }
            case 10:
            case 11:
            case 12:
            {
                uint32 flags = this->camera_control_flags;
                uint32 result = operation == 10 ? flags & 0xfffffdff : (operation == 11 ? flags | 0x400 : flags & 0xfffffbff);
                this->camera_control_flags = result;
                return result;
            }
            case 14:
            {
                uint32 mode = fields.Value();
                expected = 0x68676974;
                uint32 result = mode == expected ? 1638 : 2340;
                this->camera_turn_scale = (uint32)(result);
                return result;
            }
        }
    }
    return prev_first_match ? 0x800a0000 : 0x8009edb0;
}

uint32 ScriptSuspensionState::DispatchNamedScriptCommand(ObjectSlot *object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800158e4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const ScriptFieldHeader &grp = ScriptCommand<ScriptFieldHeader>(command + 4);
    ScriptFields fields(command + 4, grp);
    uint32 count = grp.words;
    for (uint32 operation = 0; operation < 7; ++operation)
    {
        if (memcmp(&grp, command_keys[operation], 8) != 0)
            continue;
        switch (operation)
        {
            case 0:
                cinematic_sequences.Configure(fields, frame);
                break;
            case 1:
                game_progress.SelectScriptCameraMode(fields, frame);
                break;
            case 2:
                game_progress.ApplyFollowCameraCommand(fields, frame);
                break;
            case 3:
                game_progress.ApplyCameraControlCommand(fields, frame);
                break;
            case 4:
                level_res.ApplyPlacementCommand(fields, frame);
                break;
            case 5:
                level_res.SetObjectMirrorFlags(fields);
                break;
            case 6:
            {
                uint32 branch = game_progress.EvaluateGameStateCommand(fields);
                if (branch == 0xffffffff)
                    return 0;
                if (branch != 0 && branch != 0xfffffffe)
                    this->RunObjectScript(object, branch + 4, frame);
                break;
            }
        }
        return count + 1;
    }
    return count + 1;
}
