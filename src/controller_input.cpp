#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"

uint32 GameControllerVibration::PortByte(uint32 offset) const
{
    if (offset < 4) return motor_ports[offset];
    if (offset - 4 < 8) return motor_alignment[offset - 4];
    return r_u8(0x800a0340 + offset);
}

void GameReplayInput::Initialize()
{
    free(data);
    data = 0;
    size = 0;
    position = 0;
    buttons = 0;
    remaining = 0;
}

uint32 GameReplayInput::LoadLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028544, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    game_progress.replay_active = (uint8)(0);
    uint32 pending = game_progress.replay_pending;
    if (pending == 0)
        return pending;
    uint32 archive_index = archive_directory.FindFile(game_progress.level_dat);
    uint32 archive_count = archive_directory.count;
    if (archive_index >= archive_count)
    {
        game_progress.replay_pending = 0;
        return 0;
    }
    uint32 file_bytes = archive_directory.entries[archive_index].file_bytes;
    G3LoadedArchiveFile file = G3LoadFileByNativeName(game_progress.level_dat, frame);
    const uint8 *data = file.address != 0 && file_bytes <= file.bytes ? file.data : 0;
    if (!Start(data, file_bytes))
    {
        game_progress.replay_pending = 0;
        return 0;
    }
    game_progress.replay_active = (uint8)(1);
    game_progress.replay_pending = (uint8)(0);
    return G3Function80027168(game_progress.game_root_address);
}

bool GameReplayInput::Start(const uint8 *source, uint32 bytes)
{
    uint8 *buffer = 0;
    if (source != 0 && bytes >= 4)
    {
        buffer = (uint8 *)malloc(bytes);
        if (buffer != 0)
            memcpy(buffer, source, bytes);
    }
    free(data);
    data = buffer;
    size = buffer != 0 ? bytes : 0;
    position = 0;
    buttons = 0xffff;
    remaining = 0;
    return buffer != 0;
}

uint32 GameReplayInput::ReadRecord(uint32 *buttons_out)
{
    *buttons_out = 0xffff;
    if (position > size || size - position < 4)
        return 0x8000;
    const uint8 *record = data + position;
    uint32 count = (uint32)record[0] | ((uint32)record[1] << 8);
    *buttons_out = (uint32)record[2] | ((uint32)record[3] << 8);
    position += 4;
    return count;
}

void GameControllerRecord::MapGameControls(uint32 output, uint32 index)
{
    FUNCTION_MARKER(0x80028004, "SLUS_008.06");
    uint32 offset = index * 20u;
    GameControllerRecord &source = *this;
    uint32 destination = output + offset;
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
    uint32 previous = game_progress.controller_previous_buttons[index];
    uint32 buttons = source.held;
    source.pressed = ~previous & buttons;
    game_progress.controller_previous_buttons[index] = buttons;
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
    uint32 game = game_progress.game_root_address;
    w_u32(destination + 0x0c, x);
    w_u32(destination + 0x10, y);
    uint32 flags = game_progress.game_flags;
    if ((flags & 0x10) != 0)
    {
        previous = r_u32(destination);
        buttons = game_progress.scripted_controls[index].held;
        w_u32(destination + 4, ~previous & buttons);
        buttons = game_progress.scripted_controls[index].held;
        w_u32(destination, buttons);
        game = game_progress.game_root_address;
        uint32 axis = game_progress.scripted_controls[index].axis_x;
        source.axis_x = axis;
        axis = game_progress.scripted_controls[index].axis_y;
        source.axis_y = axis;
        buttons = game_progress.scripted_controls[index].held;
        if ((buttons & 1) != 0)
            source.axis_y = 0xffffff80;
        else if ((buttons & 2) != 0)
            source.axis_y = 0x7f;
        game = game_progress.game_root_address;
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
        G3FillMemory80086094(game + 0x70, 0, 0x28);
        game = game_progress.game_root_address;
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
    previous = r_u32(destination);
    w_u32(destination, mapped);
    w_u32(destination + 4, ~previous & mapped);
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

uint32 G3RemapControllerButtons(uint32 buttons)
{
    FUNCTION_MARKER(0x80028A78, "SLUS_008.06");
    uint32 pressed = ~buttons;
    uint32 mapped = ((pressed & 0x0800) << 1) | ((pressed & 0x0400) << 5);
    mapped |= (pressed & 0x0200) << 1;
    mapped |= (pressed & 0x8000) >> 6;
    mapped |= (pressed & 0x1000) >> 1;
    return ~(mapped | (pressed & 0x61f9)) & 0xffff;
}

uint32 GameProgress::PollControllers(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028AC4, "SLUS_008.06");
    GameControllerRecord *output = raw_controls;
    uint32 frame = guest_stack - 0x20;
    output[0].held = 0;
    output[1].held = 0;
    uint32 game = game_progress.game_root_address;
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
                uint32 root = level_selection.fly_root_address;
                uint32 name = level_selection.fly_name_address;
                this->replay_input.buttons = 0xffff;
                this->replay_input.remaining = 0x7fff;
                G3Function80027644(level_selection.TransitionString(root), level_selection.TransitionString(name), game, frame);
                G3Function800271C0();
                uint32 current_game = game_progress.game_root_address;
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
        game = game_progress.game_root_address;
        this->pad_snapshot[0].SetButtons(buttons);
        uint32 count = this->replay_input.remaining;
        uint32 elapsed = this->render_frames;
        this->replay_input.remaining = (uint16)(count - 1);
        if (elapsed >= 5 && r_u8(0x800a0cbc) == 0 && (~r_u16(0x800a0cbe) & 0x7fff) != 0)
        {
            uint32 root = level_selection.fly_root_address;
            uint32 name = level_selection.fly_name_address;
            G3Function80027644(level_selection.TransitionString(root), level_selection.TransitionString(name), game, frame);
            G3Function800271C0();
            uint32 current_game = game_progress.game_root_address;
            this->replay_active = (uint8)(0);
        }
    }
    else
    {
        for (uint32 controller = 0; controller < 2; ++controller)
        {
            uint32 source = controller == 0 ? 0x800a0cbc : 0x800a0d04;
            this->pad_snapshot[controller].CopyFromDevice(source);
        }
    }
    if (this->pad_snapshot[0].bytes[0] != 0xff)
    {
        uint32 buttons = this->pad_snapshot[0].Buttons();
        polled_buttons[0] = (uint16)buttons;
        uint32 old_type = this->controller_type[0];
        this->controller_missing_count = 0;
        if (old_type == 0x53)
        {
            buttons = polled_buttons[0];
            polled_buttons[0] = (uint16)G3RemapControllerButtons(buttons);
        }
        buttons = polled_buttons[0];
        uint32 previous = this->controller_previous_raw_buttons[0];
        output[0].MapButtons(buttons, previous);
        uint32 type = this->pad_snapshot[0].bytes[1];
        buttons = polled_buttons[0];
        this->controller_type[0] = (uint8)type;
        this->controller_previous_raw_buttons[0] = (uint16)buttons;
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
        game = game_progress.game_root_address;
        sint32 mode = (sint32)(sint16)this->play_mode;
        if (mode == 0 || mode == 6)
        {
            uint32 missing = this->controller_missing_count;
            this->controller_missing_count = missing + 1;
        }
    }
    if (this->pad_snapshot[1].bytes[0] == 0xff)
        return 0xff;
    uint32 buttons = this->pad_snapshot[1].Buttons();
    polled_buttons[1] = (uint16)buttons;
    uint32 old_type = this->controller_type[1];
    if (old_type == 0x53)
    {
        buttons = polled_buttons[1];
        polled_buttons[1] = (uint16)G3RemapControllerButtons(buttons);
    }
    buttons = polled_buttons[1];
    uint32 previous = this->controller_previous_raw_buttons[1];
    output[1].MapButtons(buttons, previous);
    uint32 type = this->pad_snapshot[1].bytes[1];
    buttons = polled_buttons[1];
    this->controller_type[1] = (uint8)type;
    this->controller_previous_raw_buttons[1] = (uint16)buttons;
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

void GameProgress::UpdateControllers(uint32 game, uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80028f84, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    if (this->replay_active != 0)
    {
        G3Function80023448(G3NativeText(0x44), G3OriginalTextAddress(0x44), 0xd8, incoming_second_glyph, incoming_third_glyph, frame, 0);
    }
    uint32 state = this->render_frames;
    GameControllerRecord *input = this->raw_controls;
    if (state == 0)
        this->controller_auxiliary = 0;
    this->PollControllers(frame);
    uint32 output = game + 0x70;
    input[0].MapGameControls(output, 0);
    input[1].MapGameControls(output, 1);
}

void GamePadSnapshot::Clear()
{
    for (uint32 index = 0; index < 34; ++index)
        bytes[index] = 0;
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

void GamePadSnapshot::CopyFromDevice(uint32 source)
{
    for (uint32 block = 0; block < 2; ++block)
    {
        uint32 words[4];
        for (uint32 index = 0; index < 4; ++index)
            words[index] = r_u32(source + index * 4);
        for (uint32 index = 0; index < 4; ++index)
            for (uint32 byte = 0; byte < 4; ++byte)
                bytes[block * 16 + index * 4 + byte] = (uint8)(words[index] >> (byte * 8));
        source += 0x10;
    }
    uint32 tail = (uint32)r_s16(source);
    bytes[32] = (uint8)tail;
    bytes[33] = (uint8)(tail >> 8);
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

static const CodeSequenceDefinition code_sequence_definitions[15] =
{
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {code_sequence_10, 7},
    {code_sequence_11, 6},
    {code_sequence_12, 7},
    {code_sequence_13, 6},
    {code_sequence_14, 9},
};

CodeSequenceRecognizer code_sequence_recognizer = {};
GameControllerVibration controller_vibration;

void CodeSequenceRecognizer::Initialize()
{
    for (uint32 index = 0; index < 15; ++index)
    {
        progress[index].position = 0;
        progress[index].ready = 0;
    }
    previous_buttons = 0;
}

uint32 CodeSequenceRecognizer::MarkReady(uint32 index)
{
    FUNCTION_MARKER(0x800116dc, "SLUS_008.06");
    progress[index].ready = 1;
    return 1;
}

uint32 CodeSequenceRecognizer::Update(uint32 game, uint32 guest_stack)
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
            uint32 previous = previous_buttons;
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
            previous_buttons = (uint32)(sint32)(sint16)pressed;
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
            G3Function8003F1C4(0x802, 0x74, 0x40, 0x64);
            Activate(index, frame);
        }
        ++index;
    } while (index < 0x0f);
    return 0;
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
        uint32 object = player_lifecycle.object_address;
        G3Function80018CC4(object, 0, frame);
    }
    else if (bit == 2 || bit == 4 || bit == 8)
    {
        uint32 level = bit == 2 ? 0x11 : (bit == 4 ? 0x12 : 0x13);
        game_progress.main_state.choice = level;
        game_progress.main_state.pending = 1;
        return G3Function80027584(0x17, frame);
    }
    else if (bit == 0x10)
        debug_menu_state.current_menu = &debug_menus[14];
    else if (bit == 0x20 || bit == 0x40 || bit == 0x80)
    {
        const uint8 *name = (const uint8 *)(bit == 0x20 ? "gotcuz__" : (bit == 0x40 ? "gotrex__" : "gottrt__"));
        uint32 game = game_progress.game_root_address;
        game_progress.SetNamedFlag(game, name, 1);
        name = (const uint8 *)(bit == 0x20 ? "cuzactv_" : (bit == 0x40 ? "rexactv_" : "trtactv_"));
        game = game_progress.game_root_address;
        game_progress.SetNamedFlag(game, name, 1);
    }
    else if (bit == 0x100)
    {
        uint32 game = game_progress.game_root_address;
        game_progress.health_maximum = (uint16)(8);
        game_progress.health_current = (uint16)(8);
        game_progress.hud.Show(7, 8);
    }
    else if (bit == 0x200)
    {
        uint32 game = game_progress.game_root_address;
        uint32 lives = game_progress.lives + 0x0a;
        game_progress.lives = lives;
        if ((sint32)lives >= 0x64)
            game_progress.lives = 0x63;
        game = game_progress.game_root_address;
        uint32 data = named_resources.Get(G3ResourceGexhead);
        uint32 object = r_u32(game + 0x50);
        G3SpawnResourceObject(object, data, frame);
    }
    else if (bit == 0x800)
        debug_menu_state.current_menu = &debug_menus[9];
    else if (bit == 0x1000)
    {
#ifndef NDEBUG
        fputs("internal code!\n", stdout);
#endif
        debug_menu_state.current_menu = &debug_menus[0];
    }
    else if (bit == 0x4000)
        debug_menu_state.current_menu = &debug_menus[17];
    return 1;
}
