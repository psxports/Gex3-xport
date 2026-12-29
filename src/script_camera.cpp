#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "level_resources.h"
#include "script_suspension.h"

uint32 PathCamera::ConfigureCorridor(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004ff60, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    bool has_angle = false;
    uint32 angle = 0;
    uint32 path = 0;
    if (fields.HasField())
    {
        uint32 angle_key = 0x74736964;
        uint32 path_key = 0x74617369;
        do
        {
            uint32 word = fields.Header().prefix;
            if (word == angle_key)
            {
                angle = (uint16)fields.Value();
                has_angle = true;
            }
            else if (word == path_key)
            {
                uint32 source = fields.Value();
                path = source == 0 ? 0 : level_res.Placement(source).paths;
            }
            fields.Next();
        } while (fields.HasField());
    }
    this->reference = path;
    uint32 result = game_progress.camera_modes.Select(18, frame);
    if (has_angle)
        this->radius = (uint16)angle;
    return result;
}

uint32 GameProgress::SelectScriptCameraMode(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004db64, "SLUS_008.06");
    static const uint32 key_pole = 0x656c6f70;
    static const uint32 key_head = 0x64616568;
    static const uint32 key_corr = 0x72726f63;
    static const uint32 key_defa = 0x61666564;
    static const uint32 key_trai = 0x69617274;
    static const uint32 key_nee = 0x5f65656e;
    uint32 frame = guest_stack - 0x18;
    uint32 mode = this->camera_modes.active_mode;
    if (mode == 20)
        return 20;
    uint32 key = fields.Header().prefix;
    uint32 expected = key_pole;
    if (key == expected)
        return this->ConfigureCameraTransition(fields, frame);
    expected = key_head;
    if (key == expected)
        return this->orbit_camera.Configure(fields, frame);
    expected = key_corr;
    if (key == expected)
        return this->path_camera.ConfigureCorridor(fields, frame);
    expected = key_defa;
    if (key == expected)
        return this->ConfigureDefaultCamera(fields, frame);
    expected = key_trai;
    if (key != expected)
        return 0x8009e978;
    key = fields.Header().suffix;
    expected = key_nee;
    return key == expected ? this->ConfigureManualCamera(fields) : expected;
}

uint32 GameProgress::ConfigureManualCamera(ScriptFields fields)
{
    FUNCTION_MARKER(0x8004dc7c, "SLUS_008.06");
    if (!fields.HasField())
        return 0x800a0000;
    uint32 key = 0x756e616d;
    do
    {
        uint32 word = fields.Header().prefix;
        if (word == key)
        {
            uint32 enabled = fields.Value();
            uint32 flags = this->camera_control_flags;
            this->camera_control_flags = enabled != 0 ? flags | 1 : flags & 0xfffffffe;
        }
        fields.Next();
    } while (fields.HasField());
    return 0;
}

uint32 GameProgress::ApplyCameraControlCommand(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004dd0c, "SLUS_008.06");
    static const uint32 key_lock = 0x6b636f6c;
    static const uint32 key_padding = 0x5f5f5f5f;
    static const uint32 key_pani = 0x696e6170;
    static const uint32 key_c = 0x5f5f5f63;
    static const uint32 key_zoom = 0x6d6f6f7a;
    static const uint32 key_unlo = 0x6f6c6e75;
    static const uint32 key_ck = 0x5f5f6b63;
    static const uint32 key_goto = 0x6f746f67;
    static const uint32 key_zoom2 = 0x6d6f6f7a;
    uint32 frame = guest_stack - 0x18;
    uint32 word = fields.Header().prefix;
    uint32 expected = key_lock;
    bool matched = false;
    if (word == expected)
    {
        word = fields.Header().suffix;
        expected = key_padding;
        matched = word == expected;
    }
    if (matched)
    {
        word = fields.Value();
        expected = key_pani;
        matched = false;
        if (word == expected)
        {
            memcpy(&word, fields.ValueName() + 4, sizeof(word));
            expected = key_c;
            matched = word == expected;
        }
        if (matched)
        {
            uint32 result = this->camera_control_flags | 0x100;
            this->camera_control_flags = result;
            return result;
        }
        word = fields.Value();
        expected = key_zoom;
        if (word != expected)
            return expected;
        uint32 result = this->camera_control_flags | 0x800;
        this->camera_control_flags = result;
        return result;
    }
    word = fields.Header().prefix;
    expected = key_unlo;
    matched = false;
    if (word == expected)
    {
        word = fields.Header().suffix;
        expected = key_ck;
        matched = word == expected;
    }
    if (matched)
    {
        word = fields.Value();
        expected = key_pani;
        matched = false;
        if (word == expected)
        {
            memcpy(&word, fields.ValueName() + 4, sizeof(word));
            expected = key_c;
            matched = word == expected;
        }
        uint32 mask = 0xfffffeff;
        if (!matched)
        {
            word = fields.Value();
            expected = key_zoom;
            if (word != expected)
                return expected;
            mask = 0xfffff7ff;
        }
        uint32 result = this->camera_control_flags & mask;
        this->camera_control_flags = result;
        return result;
    }
    word = fields.Header().prefix;
    expected = key_goto;
    if (word != expected)
        return 0x8009e9b8;
    word = fields.Header().suffix;
    expected = key_zoom2;
    if (word != expected)
        return expected;
    uint32 zoom = fields.Value();
    this->camera_zoom_idx = zoom;
    this->ApplyZoomPreset();
    uint32 mode = this->camera_modes.active_mode;
    CameraHandler target = CameraModes::HandlerFor(mode);
    if (target == 0)
        return 0;
    zoom = this->camera_zoom_idx;
    return CameraModes::Invoke(target, 13, zoom, frame);
}

uint32 GameProgress::ConfigureDefaultCamera(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80057b70, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ScriptFields options = fields;
    if (fields.HasField())
    {
        uint32 mode_key = 0x65657073;
        uint32 fast_key = 0x74736166;
        uint32 slow_key = 0x776f6c73;
        do
        {
            uint32 word = fields.Header().prefix;
            if (word == mode_key)
            {
                uint32 mode = fields.Value();
                if (mode == fast_key)
                    this->camera_modes.transition_mode = 0;
                else if (mode == slow_key)
                    this->camera_modes.transition_mode = 8;
            }
            fields.Next();
        } while (fields.HasField());
    }
    this->camera_modes.Select(16, frame);
    return this->ApplyFollowCameraCommand(options, frame);
}
