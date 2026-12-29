#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "controller_input.h"
#include "script_suspension.h"
#include "object_pool.h"

// six-byte commands, delays and ramp durations use 12 fractional bits
struct VibrationCommand
{
    uint8 opcode;
    uint8 amplitude;
    sint16 delay;
    sint16 ramp;
};

struct VibrationPattern
{
    const VibrationCommand *commands;
    uint32 count;
};

// unused modes have zero commands but fetch a zero first sample
static const VibrationCommand empty_command = {0, 0, 0, 0};

static const VibrationCommand small_motor[] = {
    {0, 255, 0,    -1},
    {1, 255, 4096, -1},
};

static const VibrationCommand large_motor[] = {
    {4, 255, 0,    -1},
    {2, 255, 0,    -1},
    {2, 0,   4096, -1},
};

static const VibrationCommand both_motors[] = {
    {0, 255, 0,    -1},
    {4, 255, 0,    -1},
    {2, 255, 0,    -1},
    {1, 255, 4096, -1},
    {2, 0,   4096, -1},
};

static const VibrationCommand motor_ramp[] = {
    {4, 255, 0,    -1  },
    {3, 255, 0,    2048},
    {3, 0,   2048, 2048},
    {2, 0,   2048, -1  },
};

static const VibrationPattern vibration_patterns[16] = {
    {small_motor, 2},
    {large_motor, 3},
    {both_motors, 5},
    {motor_ramp,  4},
};

uint32 StartVibrationCommand::Start(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800189d4, "SLUS_008.06");
    sint32 scaled = this->strength * 4096;
    uint32 effect_kind = (uint32)this->kind;
    uint32 sel_mode = (uint32)this->mode;
    uint32 index = (uint32)this->idx;
    uint32 strength_scale = (uint32)this->scale;
    bool should_repeat = this->repeat != 0;
    uint32 motor_strength = (uint32)(sint32)(sint16)(scaled / 1000);
    pad_vibration.StartEffect(effect_kind, sel_mode, index, motor_strength, strength_scale, should_repeat);
    return 4;
}

uint32 StopVibrationCommand::Stop(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018a40, "SLUS_008.06");
    sint32 effect_kind = this->kind;
    if (effect_kind < 0)
        pad_vibration.ResetEffects();
    else
    {
        uint32 index = (uint32)this->idx;
        pad_vibration.StopEffect((uint32)effect_kind, index);
    }
    return 2;
}

uint32 VibrationStrengthCommand::SetStrength(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018a84, "SLUS_008.06");
    sint32 scaled = this->strength * 4096;
    uint32 effect_kind = (uint32)this->kind;
    uint32 index = (uint32)this->idx;
    uint32 motor_strength = (uint32)(sint32)(sint16)(scaled / 1000);
    pad_vibration.SetEffectStrength(effect_kind, index, motor_strength);
    return 3;
}

uint32 VibrationEffect::SpatialStrength() const
{
    FUNCTION_MARKER(0x80081194, "SLUS_008.06");
    const sint16 *position = player_lifecycle.default_slot.state.render.pose.pos.component;
    const sint16 *center = moving_src ? moving_src->pose.pos.component : origin.component;
    uint32 sqs = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 difference = (sint16)(position[axis] - center[axis]);
        sqs += (uint32)(difference * difference);
    }
    sint32 distance = (sint32)FixedSquareRoot(sqs, 0);
    if (outer_radius < distance)
        return 0;
    if (inner_radius >= distance)
        return (uint32)(sint16)strength;
    uint32 numerator = (uint32)(outer_radius - distance) * (uint32)(sint16)strength;
    sint32 quotient = (sint32)numerator / (outer_radius - inner_radius);
    return (uint32)(sint16)quotient;
}

uint32 GameControllerVibration::SupportsVibration()
{
    FUNCTION_MARKER(0x80080fd4, "SLUS_008.06");
    return PadInfoMode((sint32)motor_ports[0], 2, 0) != 0;
}

void GameReplayInput::Initialize()
{
    recording.Clear();
    position = 0;
    buttons = 0;
    remaining = 0;
}

uint32 GameProgress::RestoreReplayVitals()
{
    FUNCTION_MARKER(0x80027168, "SLUS_008.06");
    const PlayerTuning &tuning = player_lifecycle.asset.runtime.tuning;
    this->lives = (uint32)(sint32)tuning.lives;
    this->health_cur = (uint16)tuning.health;
    return (uint16)tuning.health;
}

void PlayerLifecycle::ClearReplayRotations()
{
    FUNCTION_MARKER(0x800271C0, "SLUS_008.06");
    ObjectRenderState &actor = this->default_slot.state.render;
    uint32 resource = actor.resource;
    actor.rot_commands.Clear();
    level_res.Resource(resource);
    this->asset.rots.commands[2].x = 0;
}

uint32 GameReplayInput::LoadLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028544, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    game_progress.replay_active = (uint8)(0);
    uint32 pending = game_progress.replay_pending;
    if (pending == 0)
        return pending;
    uint32 archive_idx = archive_directory.FindFile(game_progress.level_dat);
    uint32 archive_count = archive_directory.count;
    if (archive_idx >= archive_count)
    {
        game_progress.replay_pending = 0;
        return 0;
    }
    uint32 file_bytes = archive_directory.entries[archive_idx].file_bytes;
    OwnedArchiveFile replay;
    replay.ReadFile(game_progress.level_dat, frame);
    Initialize();
    buttons = 0xffff;
    if (!replay.file.address || !replay.file.data || file_bytes < 4 || file_bytes > replay.file.bytes)
    {
        game_progress.replay_pending = 0;
        return 0;
    }
    replay.file.bytes = file_bytes;
    recording.Take(replay);
    game_progress.replay_active = (uint8)(1);
    game_progress.replay_pending = (uint8)(0);
    return game_progress.RestoreReplayVitals();
}

uint32 GameReplayInput::ReadRecord(uint32 *buttons_out)
{
    *buttons_out = 0xffff;
    uint32 size = recording.file.bytes;
    if (position > size || size - position < 4)
        return 0x8000;
    const uint8 *rec = recording.file.data + position;
    uint32 count = (uint32)rec[0] | ((uint32)rec[1] << 8);
    *buttons_out = (uint32)rec[2] | ((uint32)rec[3] << 8);
    position += 4;
    return count;
}

uint32 MappedController::ReadCardinalDirections(CardinalDirections &dirs) const
{
    FUNCTION_MARKER(0x800283e8, "SLUS_008.06");
    const CardinalDirections neutral = {0};
    dirs = neutral;
    uint32 blocked = buttons.held & 0xc00;
    if (blocked != 0)
        return blocked;
    dirs.negative_y = (sint32)axis_y < -64;
    dirs.positive_y = (sint32)axis_y >= 65;
    dirs.negative_x = (sint32)axis_x < -64;
    dirs.positive_x = (sint32)axis_x >= 65;
    uint32 count = dirs.negative_y + dirs.positive_y + dirs.negative_x + dirs.positive_x;
    if (count < 2)
        return 1;
    dirs = neutral;
    return 0;
}

void GameControllerRecord::MapGameControls(MappedController &destination, uint32 index)
{
    FUNCTION_MARKER(0x80028004, "SLUS_008.06");
    GameControllerRecord &source = *this;
    uint32 y = source.axis_y;
    uint32 x = source.axis_x;
    if ((sint32)y < -96)
        source.held = source.held | 1;
    else if ((sint32)y >= 97)
        source.held = source.held | 2;
    if ((sint32)x < -96)
        source.held = source.held | 4;
    else if ((sint32)x >= 97)
        source.held = source.held | 8;
    uint32 previous = game_progress.pad_prev_buttons[index];
    uint32 buttons = source.held;
    source.pressed = ~previous & buttons;
    game_progress.pad_prev_buttons[index] = buttons;
    buttons = source.held;
    if ((buttons & 1) != 0)
        y = 0xffffff80;
    else if ((buttons & 2) != 0)
        y = 0x7f;
    buttons = source.held;
    if ((buttons & 4) != 0)
        x = 0xffffff80;
    else if ((buttons & 8) != 0)
        x = 0x7f;
    destination.axis_x = x;
    destination.axis_y = y;
    uint32 flags = game_progress.game_flags;
    if ((flags & 0x10) != 0)
    {
        previous = destination.buttons.held;
        buttons = game_progress.scripted_controls[index].held;
        destination.buttons.pressed = ~previous & buttons;
        buttons = game_progress.scripted_controls[index].held;
        destination.buttons.held = buttons;
        uint32 axis = game_progress.scripted_controls[index].axis_x;
        source.axis_x = axis;
        axis = game_progress.scripted_controls[index].axis_y;
        source.axis_y = axis;
        buttons = game_progress.scripted_controls[index].held;
        if ((buttons & 1) != 0)
            source.axis_y = 0xffffff80;
        else if ((buttons & 2) != 0)
            source.axis_y = 0x7f;
        buttons = game_progress.scripted_controls[index].held;
        if ((buttons & 4) != 0)
        {
            source.axis_x = 0xffffff80;
            return;
        }
        if ((buttons & 8) != 0)
        {
            source.axis_x = 0x7f;
            return;
        }
        return;
    }
    if ((flags & 1) != 0)
    {
        game_progress.ClearMappedControls();
        game_progress.ClearRawControls();
        return;
    }
    buttons = source.held;
    sint32 mode = (sint32)(sint16)game_progress.control_layout;
    uint32 mapped = buttons & 0xffffff1f;
    if (mode == 1)
    {
        if ((buttons & 0x20) != 0)
            mapped |= 0x40;
        if ((buttons & 0x40) != 0)
            mapped |= 0x80;
        if ((buttons & 0x80) != 0)
            mapped |= 0x20;
    }
    else if (mode == 2)
    {
        if ((buttons & 0x20) != 0)
            mapped |= 0x80;
        if ((buttons & 0x40) != 0)
            mapped |= 0x20;
        if ((buttons & 0x80) != 0)
            mapped |= 0x40;
    }
    else if (mode == 0)
        mapped = buttons;
    else
        mapped = source.held;
    previous = destination.buttons.held;
    destination.buttons.held = mapped;
    destination.buttons.pressed = ~previous & mapped;
    buttons = source.held;
    y = 0;
    if ((buttons & 1) != 0)
        y = 0xffffff80;
    else if ((buttons & 2) != 0)
        y = 0x7f;
    buttons = source.held;
    x = 0;
    if ((buttons & 4) != 0)
        x = 0xffffff80;
    else if ((buttons & 8) != 0)
        x = 0x7f;
    if (x != 0 || y != 0)
    {
        source.axis_x = x;
        source.axis_y = y;
        return;
    }
    return;
}

uint32 GameControllerRecord::MapButtons(uint32 current, uint32 previous)
{
    FUNCTION_MARKER(0x800285D0, "SLUS_008.06");
    const uint32 raw_bits[14] = {0x10, 0x80, 0x20, 0x40, 0x1000, 0x8000, 0x2000, 0x4000, 0x400, 0x800, 0x100, 0x200, 8, 1};
    const uint32 game_bits[14] = {1, 4, 8, 2, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x4000, 0x8000};
    uint32 result = previous & 1;
    for (uint32 button = 0; button < 14; ++button)
    {
        uint32 raw = raw_bits[button];
        uint32 mapped = game_bits[button];
        if ((current & raw) == 0)
        {
            uint32 held = this->held;
            this->held = held | mapped;
            if ((previous & raw) != 0)
            {
                uint32 pressed = this->pressed | mapped;
                this->pressed = pressed;
                if (button == 13)
                    result = pressed;
            }
        }
        else if ((previous & raw) == 0)
        {
            uint32 released = this->released | mapped;
            this->released = released;
            if (button == 13)
                result = released;
        }
    }
    return result;
}

static uint32 RemapControllerButtons(uint32 buttons)
{
    FUNCTION_MARKER(0x80028A78, "SLUS_008.06");
    uint32 pressed = ~buttons;
    uint32 mapped = (pressed & 0x0800) << 1 | (pressed & 0x0400) << 5;
    mapped |= (pressed & 0x0200) << 1;
    mapped |= (pressed & 0x8000) >> 6;
    mapped |= (pressed & 0x1000) >> 1;
    return ~(mapped | pressed & 0x61f9) & 0xffff;
}

uint32 GameProgress::InitializeControllers()
{
    FUNCTION_MARKER(0x80028498, "SLUS_008.06");
    PadInitDirect(pad_packets[0].bytes, pad_packets[1].bytes);
    xport_input_init();
    pad_vibration.BindFirstPadMotors();
    PadStartCom();
    const InactiveController empty = {};
    inactive_controls = empty;
    pad_packets[0].Clear();
    pad_packets[1].Clear();
    pad_snapshot[0].SetButtons(0xffff);
    pad_snapshot[0].bytes[0] = 0;
    pad_snapshot[1].SetButtons(0xffff);
    pad_snapshot[1].bytes[0] = 0;
    return 0xffff;
}

uint32 GameProgress::PollControllers(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028AC4, "SLUS_008.06");
    GameControllerRecord *output = raw_controls;
    uint32 frame = guest_stack - 0x20;
    output[0].held = 0;
    output[1].held = 0;
    output[0].released = 0;
    output[1].released = 0;
    uint16 polled_buttons[2] = {0, 0};
    output[0].axis_x = 0;
    output[0].axis_y = 0;
    output[1].axis_x = 0;
    output[1].axis_y = 0;
    if (this->replay_active != 0)
    {
        uint32 delay = this->transition_remaining;
        if ((sint32)delay > 0)
            return delay;
        if (this->replay_input.remaining == 0)
        {
            uint32 buttons;
            uint32 count = this->replay_input.ReadRecord(&buttons);
            this->replay_input.remaining = (uint16)count;
            this->replay_input.buttons = (uint16)buttons;
            if (count == 0x8000)
            {
                this->replay_input.buttons = 0xffff;
                this->replay_input.remaining = 0x7fff;
                level_selection.EnterDestination(LevelSelection::Fly, frame);
                player_lifecycle.ClearReplayRotations();
                this->replay_active = (uint8)(0);
            }
            count = this->replay_input.remaining;
            if (count > 0x8000)
            {
                this->pad_snapshot[0].bytes[0] = 0xff;
                this->replay_input.remaining = (uint16)(count & 0x7fff);
            }
            else
                this->pad_snapshot[0].bytes[0] = 0;
        }
        uint32 buttons = this->replay_input.buttons;
        this->pad_snapshot[0].SetButtons(buttons);
        uint32 count = this->replay_input.remaining;
        uint32 elapsed = this->pacing.render_frames;
        this->replay_input.remaining = (uint16)(count - 1);
        if (elapsed >= 5 && pad_packets[0].bytes[0] == 0 && (~pad_packets[0].Buttons() & 0x7fff) != 0)
        {
            level_selection.EnterDestination(LevelSelection::Fly, frame);
            player_lifecycle.ClearReplayRotations();
            this->replay_active = (uint8)(0);
        }
    }
    else
    {
        for (uint32 controller = 0; controller < 2; ++controller)
        {
            this->pad_snapshot[controller] = pad_packets[controller];
        }
    }
    if (this->pad_snapshot[0].bytes[0] != 0xff)
    {
        uint32 buttons = this->pad_snapshot[0].Buttons();
        polled_buttons[0] = (uint16)buttons;
        uint32 old_type = this->pad_type[0];
        this->pad_missing_count = 0;
        if (old_type == 0x53)
        {
            buttons = polled_buttons[0];
            polled_buttons[0] = (uint16)RemapControllerButtons(buttons);
        }
        buttons = polled_buttons[0];
        uint32 previous = this->pad_prev_raw_buttons[0];
        output[0].MapButtons(buttons, previous);
        uint32 type = this->pad_snapshot[0].bytes[1];
        buttons = polled_buttons[0];
        this->pad_type[0] = (uint8)type;
        this->pad_prev_raw_buttons[0] = (uint16)buttons;
        if (type == 0x73 || type == 0x53)
        {
            uint32 x = this->pad_snapshot[0].bytes[6];
            uint32 y = this->pad_snapshot[0].bytes[7];
            if (x - 0x4a < 0x6d)
                x = 0x80;
            if (y - 0x4a < 0x6d)
                y = 0x80;
            output[0].axis_x = x - 0x80;
            output[0].axis_y = y - 0x80;
        }
    }
    else
    {
        sint32 mode = (sint32)(sint16)this->play_mode;
        if (mode == 0 || mode == 6)
        {
            uint32 missing = this->pad_missing_count;
            this->pad_missing_count = missing + 1;
        }
    }
    if (this->pad_snapshot[1].bytes[0] == 0xff)
        return 0xff;
    uint32 buttons = this->pad_snapshot[1].Buttons();
    polled_buttons[1] = (uint16)buttons;
    uint32 old_type = this->pad_type[1];
    if (old_type == 0x53)
    {
        buttons = polled_buttons[1];
        polled_buttons[1] = (uint16)RemapControllerButtons(buttons);
    }
    buttons = polled_buttons[1];
    uint32 previous = this->pad_prev_raw_buttons[1];
    output[1].MapButtons(buttons, previous);
    uint32 type = this->pad_snapshot[1].bytes[1];
    buttons = polled_buttons[1];
    this->pad_type[1] = (uint8)type;
    this->pad_prev_raw_buttons[1] = (uint16)buttons;
    if (type != 0x73 && type != 0x53)
        return 0x73;
    uint32 x = this->pad_snapshot[1].bytes[6];
    uint32 y = this->pad_snapshot[1].bytes[7];
    if (x - 0x61 < 0x3f)
        x = 0x80;
    if (y - 0x61 < 0x3f)
        y = 0x80;
    output[1].axis_x = x - 0x80;
    output[1].axis_y = y - 0x80;
    return y - 0x80;
}

void GamePadSnapshot::Clear()
{
    for (uint32 index = 0; index < 34; ++index)
    {
        bytes[index] = 0;
    }
}

uint16 GamePadSnapshot::Buttons() const
{
    return (uint16)((uint32)bytes[2] | ((uint32)bytes[3] << 8));
}

void GamePadSnapshot::SetButtons(uint32 value)
{
    bytes[2] = (uint8)value;
    bytes[3] = (uint8)(value >> 8);
}

static const uint16 code_sequence_10[] = {0x2, 0x1, 0x4, 0x4, 0x10, 0x8, 0x2};
static const uint16 code_sequence_11[] = {0x4, 0x10, 0x1, 0x2, 0x8, 0x8};
static const uint16 code_sequence_12[] = {0x1, 0x40, 0x8, 0x1, 0x4, 0x8, 0x2};
static const uint16 code_sequence_13[] = {0x2, 0x8, 0x4, 0x40, 0x1, 0x8};
static const uint16 code_sequence_14[] = {0x2, 0x8, 0x10, 0x8, 0x2, 0x8, 0x1, 0x40, 0x1};

struct CodeSequenceDefinition
{
    const uint16 *buttons;
    uint16 length;
};

static const CodeSequenceDefinition code_sequence_definitions[15] = {
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {0,                0},
    {code_sequence_10, 7},
    {code_sequence_11, 6},
    {code_sequence_12, 7},
    {code_sequence_13, 6},
    {code_sequence_14, 9},
};

CodeSequenceRecognizer code_sequence_recognizer = {};
GameControllerVibration pad_vibration;

void CodeSequenceRecognizer::Initialize()
{
    for (uint32 index = 0; index < 15; ++index)
    {
        progress[index].position = 0;
        progress[index].ready = 0;
    }
    prev_buttons = 0;
}

uint32 CodeSequenceRecognizer::Activate(uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011430, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (index >= 15)
        return 0;
    if (index == 12)
        game_progress.main_flags ^= 0x40000;
    else
        game_progress.script_flags ^= uint32(1) << index;
    uint32 bit = uint32(1) << (index & 0x1f);
    if (bit == 1)
    {
        game_progress.ScriptAwardExtraLife(frame);
    }
    else if (bit == 2 || bit == 4 || bit == 8)
    {
        uint32 movie = bit == 2 ? 0x11 : (bit == 4 ? 0x12 : 0x13);
        game_progress.main_state.movie_idx = movie;
        game_progress.main_state.movie_pending = 1;
        return level_selection.EnterByIndex(0x17, frame);
    }
    else if (bit == 0x10)
        debug_menu_state.cur_menu = &debug_menus[14];
    else if (bit == 0x20 || bit == 0x40 || bit == 0x80)
    {
        const uint8 *name = (const uint8 *)(bit == 0x20 ? "gotcuz__" : (bit == 0x40 ? "gotrex__" : "gottrt__"));
        game_progress.SetNamedFlag(&game_progress, name, 1);
        name = (const uint8 *)(bit == 0x20 ? "cuzactv_" : (bit == 0x40 ? "rexactv_" : "trtactv_"));
        game_progress.SetNamedFlag(&game_progress, name, 1);
    }
    else if (bit == 0x100)
    {
        game_progress.health_maximum = (uint16)(8);
        game_progress.health_cur = (uint16)(8);
        game_progress.hud.Show(7, 8);
    }
    else if (bit == 0x200)
    {
        uint32 lives = game_progress.lives + 0x0a;
        game_progress.lives = lives;
        if ((sint32)lives >= 0x64)
            game_progress.lives = 0x63;
        uint32 data = named_res.Get(ResourceGexhead);
        ObjectPool::SpawnResourceObject(game_progress.level_bindings.player, data, frame);
    }
    else if (bit == 0x800)
        debug_menu_state.cur_menu = &debug_menus[9];
    else if (bit == 0x1000)
    {
#ifndef NDEBUG
        fputs("internal code!\n", stdout);
#endif
        debug_menu_state.cur_menu = &debug_menus[0];
    }
    else if (bit == 0x4000)
        debug_menu_state.cur_menu = &debug_menus[17];
    return 1;
}

uint32 CodeSequenceRecognizer::MarkReady(uint32 index)
{
    FUNCTION_MARKER(0x800116dc, "SLUS_008.06");
    progress[index].ready = 1;
    return 1;
}

uint32 CodeSequenceRecognizer::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800116f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode == 6)
    {
        uint32 buttons = game_progress.raw_controls[0].held;
        if ((buttons & 0x0c00) != 0)
        {
            uint32 pressed = (uint16)game_progress.raw_controls[0].pressed & 0xf3ff;
            uint32 previous = prev_buttons;
            if (previous == 0 && pressed != 0)
            {
                uint32 index = 0;
                do
                {
                    const CodeSequenceDefinition &sequence = code_sequence_definitions[index];
                    if (sequence.buttons != 0)
                    {
                        uint32 position = progress[index].position;
                        uint32 expected = sequence.buttons[position];
                        progress[index].position = (uint8)((expected & pressed) != 0 ? position + 1 : 0);
                        position = progress[index].position;
                        sint32 length = sequence.length;
                        if ((sint32)position == length)
                            MarkReady(index);
                    }
                    ++index;
                } while (index < 0x0f);
            }
            prev_buttons = (uint32)(sint32)(sint16)pressed;
        }
    }
    uint32 index = 0;
    do
    {
        uint32 ready = progress[index].ready;
        if (ready != 0)
        {
            progress[index].ready = 0;
            progress[index].position = 0;
            uint32 reset = 0;
            do
            {
                progress[reset].position = 0;
                ++reset;
            } while (reset < 0x0f);
            audio_state.PlayEffect(0x802, 0x74, 0x40, 0x64);
            Activate(index, frame);
        }
        ++index;
    } while (index < 0x0f);
    return 0;
}

void GameProgress::ClearControllerAuxiliary(void)
{
    FUNCTION_MARKER(0x80028f78, "SLUS_008.06");
    this->pad_auxiliary = 0;
}

void GameProgress::UpdateControllers(uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028f84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (this->replay_active != 0)
    {
        game_text_state.QueueCenteredText(GameTextCatalog::Lookup(0x44), GameTextCatalog::OriginalAddress(0x44), 0xd8, incoming_fmt_arg1, incoming_fmt_arg2, 0);
    }
    uint32 state = this->pacing.render_frames;
    GameControllerRecord *input = this->raw_controls;
    if (state == 0)
        this->pad_auxiliary = 0;
    this->PollControllers(frame);
    input[0].MapGameControls(mapped_controls[0], 0);
    input[1].MapGameControls(mapped_controls[1], 1);
}

void GameControllerVibration::DisableVibration(void)
{
    FUNCTION_MARKER(0x80081010, "SLUS_008.06");
    this->enabled = 0;
}

uint32 GameControllerVibration::EnableVibration(void)
{
    FUNCTION_MARKER(0x8008101c, "SLUS_008.06");
    this->enabled = 1;
    return 1;
}

uint32 GameControllerVibration::VibrationEnabled(void)
{
    FUNCTION_MARKER(0x8008102c, "SLUS_008.06");
    return this->enabled;
}

void GameControllerVibration::PauseEffects()
{
    FUNCTION_MARKER(0x80081038, "SLUS_008.06");
    for (uint32 grp = 0; grp != 2; ++grp)
    {
        this->motor_output[grp][1] = 0;
        this->motor_output[grp][0] = 0;
        for (uint32 index = 0; index != 4; ++index)
        {
            VibrationEffect &effect = effects[grp][index];
            uint32 flags = effect.flags;
            if ((flags & 1) != 0)
                effect.flags = (uint16)(flags | 4);
        }
    }
}

void GameControllerVibration::ResumeEffects()
{
    FUNCTION_MARKER(0x800810A8, "SLUS_008.06");
    for (uint32 grp = 0; grp != 2; ++grp)
    {
        for (uint32 index = 0; index != 4; ++index)
        {
            VibrationEffect &effect = effects[grp][index];
            uint32 flags = effect.flags;
            effect.flags = (uint16)(flags & 0xfffb);
        }
    }
}

uint32 GameControllerVibration::ResetEffects(void)
{
    FUNCTION_MARKER(0x800810fc, "SLUS_008.06");
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        this->active[bank] = 0;
        for (uint32 slot = 0; slot < 4; ++slot)
        {
            effects[bank][slot].flags = 0;
        }
    }
    return 1;
}

uint32 GameControllerVibration::ResetMotorState(void)
{
    FUNCTION_MARKER(0x80081154, "SLUS_008.06");
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        this->active[bank] = 0;
        this->motor_output[bank][2] = 0;
        this->motor_output[bank][1] = 0;
        this->motor_output[bank][0] = 0;
    }
    return 1;
}

uint32 GameControllerVibration::Update()
{
    FUNCTION_MARKER(0x800812a0, "SLUS_008.06");
    for (uint32 controller = 0; controller < 2; ++controller)
    {
        uint32 port = motor_ports[controller];
        uint32 supported = (uint32)PadInfoMode((sint32)port, 2, 0);
        uint32 force = 0;

        if (supported != 0)
        {
            this->active[controller] = 1;
            uint32 state = (uint32)PadGetState((sint32)port);
            uint32 motor = 0;
            uint32 total = 0;
            for (uint32 slot = 0; slot < 4; ++slot)
            {
                VibrationEffect &effect = effects[controller][slot];
                if ((effect.flags & 5) != 1)
                    continue;
                uint32 timer = effect.timer - 1;
                for (;;)
                {
                    effect.timer = (uint16)(timer);
                    if ((sint32)(timer << 16) >= 0)
                        break;
                    const VibrationCommand &command = effect.commands[effect.cursor];
                    switch (command.opcode)
                    {
                        case 0:
                            effect.motor = 1;
                            break;
                        case 1:
                            effect.motor = 0;
                            break;
                        case 2:
                        {
                            uint32 flags = effect.flags;
                            effect.flags = (uint16)(flags & 0xfff7);
                            uint32 amplitude = (uint32)command.amplitude << 6;
                            effect.amplitude = (uint16)(amplitude);
                            break;
                        }
                        case 3:
                        {
                            sint32 duration = command.ramp;
                            sint32 speed = (sint16)effect.scale;
                            sint32 product = duration * speed;
                            uint32 target = (uint32)command.amplitude << 6;
                            uint32 scaled = (uint32)(product >> 12);
                            sint32 steps = (sint32)(scaled << 16) >> 16;
                            if (steps > 0)
                            {
                                uint32 current = effect.amplitude;
                                uint32 difference = target - current;
                                sint32 delta = (sint32)(difference << 16) >> 16;
                                uint32 increment = (uint32)(delta / steps);
                                effect.target = (uint16)(target);
                                effect.remaining = (uint16)(scaled);
                                effect.increment = (uint16)(increment);
                            }
                            else
                                effect.amplitude = (uint16)(target);
                            uint32 flags = effect.flags;
                            effect.flags = (uint16)(flags | 8);
                            break;
                        }
                        case 4:
                            force = 1;
                            break;
                        default:
                            break;
                    }
                    uint32 next = effect.cursor + 1;
                    if (next >= effect.count)
                    {
                        if ((effect.flags & 2) == 0)
                        {
                            effect.flags = 0;
                            break;
                        }
                        next = 0;
                    }
                    sint32 duration = effect.commands[next].delay;
                    sint32 speed = (sint16)effect.scale;
                    sint32 product = duration * speed;
                    effect.cursor = next;
                    timer = (uint32)(product >> 12);
                    effect.timer = (uint16)(timer);
                    --timer;
                }
                if ((effect.flags & 8) != 0)
                {
                    uint32 remaining = effect.remaining - 1;
                    effect.remaining = (uint16)(remaining);
                    if ((sint32)(remaining << 16) <= 0)
                    {
                        uint32 flags = effect.flags;
                        uint32 target = effect.target;
                        effect.flags = (uint16)(flags & 0xfff7);
                        effect.amplitude = (uint16)(target);
                    }
                    else
                    {
                        uint32 current = effect.amplitude;
                        uint32 increment = effect.increment;
                        effect.amplitude = (uint16)(current + increment);
                    }
                }
                uint32 amplitude = (effect.flags & 0x10) ? effect.SpatialStrength() : effect.strength;
                sint32 enabled = (sint16)effect.motor;
                if (enabled != 0 && (sint32)(amplitude << 16) > 0)
                    motor = 1;
                sint32 strength = (sint16)effect.amplitude;
                sint32 scale = (sint32)(amplitude << 16) >> 16;
                total += (uint32)((strength * scale) >> 12);
                if ((total & 0xffff) >= 0x3fc1)
                    total = 0x3fc0;
            }
            if (force != 0)
                total = 0x3fc0;
            uint8 *output = this->motor_output[controller];
            if (this->enabled != 0)
            {
                output[0] = (uint8)motor;
                output[1] = (uint8)(total >> 6);
            }
            else
            {
                output[1] = 0;
                output[0] = 0;
            }
            sint32 state_code = (sint16)state;
            if (state_code == 1)
                output[2] = 0;
            if (output[2] == 0)
            {
                uint32 saved_port = port;
                PadSetAct((sint32)saved_port, output, 2);
                if (state_code == 2)
                    output[2] = 1;
                if (state_code == 6 && PadSetActAlign((sint32)saved_port, this->motor_alignment) != 0)
                    output[2] = 1;
            }
        }
        else if (this->active[controller] != 0)
        {
            for (uint32 slot = 0; slot < 4; ++slot)
            {
                effects[controller][slot].flags = 0;
            }
            this->active[controller] = 0;
        }
    }
    uint32 mode = (uint32)PadInfoMode(0, 3, 0);
    uint32 previous = this->prev_mode;
    if (mode != previous)
    {
        this->prev_mode = mode;
        this->ResetMotorState();
    }
    return 1;
}

VibrationEffect *GameControllerVibration::FindEffect(uint32 kind, uint32 index, bool allocate)
{
    FUNCTION_MARKER(0x80081754, "SLUS_008.06");
    sint16 id = (sint16)index;
    if (id < 0 && !allocate)
        return 0;
    VibrationEffect *bank = effects[(uint16)kind];
    VibrationEffect *slot = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        if ((bank[i].flags & 1) != 0)
        {
            if (id >= 0 && bank[i].index == id)
            {
                slot = &bank[i];
                break;
            }
        }
        else if (allocate && !slot)
            slot = &bank[i];
    }
    if (slot && allocate)
    {
        slot->flags = 1;
        slot->index = id < 0 ? -1 : id;
        slot->strength = 0x1000;
        slot->amplitude = 0;
        slot->motor = 0;
        slot->scale = 30;
    }
    return slot;
}

uint32 GameControllerVibration::StartEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 scale, bool repeat)
{
    FUNCTION_MARKER(0x8008194c, "SLUS_008.06");
    if ((uint16)kind >= 2 || (uint16)mode >= 16)
        return 0;
    VibrationEffect *effect = FindEffect(kind, index, true);
    if (!effect)
        return 0;
    if (repeat)
        effect->flags |= 2;
    sint32 amount = (sint16)strength;
    effect->strength = (uint16)(amount < 0 ? 0 : amount >= 0x1000 ? 0x1000 : amount);
    if ((sint16)scale > 0)
        effect->scale = (sint16)scale;
    const VibrationPattern &pattern = vibration_patterns[(uint16)mode];
    effect->commands = pattern.commands ? pattern.commands : &empty_command;
    effect->count = pattern.count;
    effect->cursor = 0;
    sint32 delay = effect->commands[0].delay;
    cur_effect = effect;
    effect->timer = (uint16)((delay * effect->scale) >> 12);
    return 1;
}

uint32 GameControllerVibration::StartSpatialEffect(uint32 mode, uint32 strength, uint32 scale, const ObjectRenderState &source, uint32 radius, uint32 inner_radius, bool follow_src)
{
    FUNCTION_MARKER(0x80081a90, "SLUS_008.06");
    if ((sint16)radius <= 0)
        return 1;
    if (!StartEffect(0, mode, 0xffffffff, strength, scale, false))
        return 0;
    VibrationEffect &effect = *cur_effect;
    effect.outer_radius = (sint16)radius;
    effect.inner_radius = (sint16)inner_radius;
    effect.flags |= 0x10;
    effect.moving_src = follow_src ? &source : 0;
    if (!follow_src)
        effect.origin = source.pose.pos;
    return 1;
}

uint32 GameControllerVibration::StopEffect(uint32 kind, uint32 index)
{
    FUNCTION_MARKER(0x80081b7c, "SLUS_008.06");
    if ((kind & 0xffff) >= 2)
        return 0;
    VibrationEffect *slot = FindEffect(kind, index, false);
    if (slot == 0)
        return 0;
    slot->flags = 0;
    this->cur_effect = slot;
    return 1;
}

uint32 GameControllerVibration::SetEffectStrength(uint32 kind, uint32 index, uint32 strength)
{
    FUNCTION_MARKER(0x80081bd4, "SLUS_008.06");
    if ((kind & 0xffff) >= 2)
        return 0;
    VibrationEffect *slot = FindEffect(kind, index, false);
    if (slot == 0)
        return 0;
    sint32 signed_strength = (sint16)strength;
    uint32 value = signed_strength < 0 ? 0 : signed_strength >= 0x1000 ? 0x1000 : strength;
    slot->strength = (uint16)value;
    this->cur_effect = slot;
    return 1;
}

void GameControllerVibration::BindFirstPadMotors(void)
{
    FUNCTION_MARKER(0x80081c58, "SLUS_008.06");
    PadSetAct(0, this->motor_output[0], 2);
}
