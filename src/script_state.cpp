#include "level_code_registry.h"
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

void G3TimedScriptPollTarget::Set(uint32 target)
{
    handler = G3FindTimedScriptPoll(target);
    unresolved = handler != 0 ? 0 : target;
}

uint32 G3TimedScriptPollTarget::Original() const
{
    return handler != 0 ? 0x80016f50 : unresolved;
}

uint32 G3TimedScriptPollTarget::Invoke(uint32 object, uint32 payload, uint32 guest_stack) const
{
    if (handler != 0)
        return handler(object, payload, guest_stack);
    return G3DispatchTimedScriptPoll(unresolved, object, payload, guest_stack);
}

G3ScriptSuspensionState script_suspension;
G3ScriptPositionState script_position;

static const uint32 g3_initial_script_command_targets[151] =
{
    0x800152a4, 0x800152d4, 0x800153c8, 0x800154e4, 0x80015510, 0x800154d4,
    0x800154dc, 0x8001543c, 0x800154a4, 0x800155dc, 0x8001553c, 0x800155d4,
    0x80015600, 0x80015614, 0x800157dc, 0x80015644, 0x80015668, 0x8001586c,
    0x800158ac, 0x8001580c, 0x8001583c, 0x8001589c, 0x800158a4, 0x80015ba8,
    0x80015ccc, 0x80015df0, 0x80015e30, 0x80015e64, 0x80015e98, 0x80015ecc,
    0x80015f0c, 0x80015f4c, 0x80015f70, 0x8001609c, 0x80016174, 0x80016248,
    0x80016828, 0x80016888, 0x800168e8, 0x80016908, 0x80016928, 0x80016954,
    0x80016970, 0x8001698c, 0x800169c8, 0x80016a04, 0x80016a24, 0x80016a44,
    0x80016a68, 0x80016aa0, 0x80016ae4, 0x80016b28, 0x80016b6c, 0x80016bdc,
    0x80016dbc, 0x80016de4, 0x80016e20, 0x80016e64, 0x80016ea8, 0x80016ecc,
    0x80016ed4, 0x80016edc, 0x80016f00, 0x80016f24, 0x8001722c, 0x8001725c,
    0x8001727c, 0x800172dc, 0x80017384, 0x800173e0, 0x80017410, 0x800174b4,
    0x80017518, 0x80017598, 0x800175a0, 0x800175a8, 0x800175b0, 0x80017618,
    0x80017958, 0x80017d00, 0x80017d80, 0x80017dc0, 0x80017dc8, 0x80017dd0,
    0x80017e20, 0x80017df8, 0x800174d8, 0x80017e80, 0x80017ee0, 0x80017f40,
    0x800153fc, 0x80016330, 0x80017fd4, 0x80017ff8, 0x80017e40, 0x80017e60,
    0x8001801c, 0x80018034, 0x8001829c, 0x800182bc, 0x80018314, 0x8001836c,
    0x80018474, 0x8001847c, 0x800184cc, 0x80016574, 0x800165b8, 0x80016820,
    0x80018078, 0x80018108, 0x800181ac, 0x80018280, 0x80018508, 0x80018558,
    0x800185a0, 0x800185e4, 0x80018608, 0x8001823c, 0x8001863c, 0x80018688,
    0x80016e20, 0x80016e20, 0x80016c4c, 0x80016cd0, 0x80016d44, 0x80016d80,
    0x800158e4, 0x80015cfc, 0x80015d04, 0x80015d40, 0x800186dc, 0x8001877c,
    0x800187b0, 0x800187dc, 0x8001887c, 0x800188e4, 0x8001893c, 0x800189d4,
    0x80018a40, 0x80018a84, 0x80016310, 0x800183e8, 0x80018980, 0x80018ad4,
    0x80018b1c, 0x80018b90, 0x80018c00, 0x80018cc4, 0x80017fa4, 0x80018c7c,
    0x80018ca4,
};


void G3ScriptSuspensionState::InitializeCommandTargets()
{
    for (uint32 i = 0; i < 151; ++i)
        SetCommandTarget(i, g3_initial_script_command_targets[i]);
}

uint32 G3ScriptSuspensionState::ReadCommandTarget(uint32 index) const
{
    const G3ScriptCommandTarget &target = command_targets[index];
    return target.handler != 0 ? G3OriginalScriptCommandTarget(target.identity_or_unknown) : target.identity_or_unknown;
}

void G3ScriptSuspensionState::SetCommandTarget(uint32 index, uint32 value)
{
    uint32 identity = 0;
    G3ScriptCommandHandler handler = G3FindScriptCommandTarget(value, &identity);
    command_targets[index].handler = handler;
    command_targets[index].identity_or_unknown = handler != 0 ? identity : value;
}

uint32 G3ScriptSuspensionState::InvokeCommandTarget(uint32 index, uint32 object, uint32 command, uint32 guest_stack) const
{
    const G3ScriptCommandTarget &target = command_targets[index];
    if (target.handler != 0)
        return target.handler(object, command, guest_stack);
    return G3DispatchScriptCommand(target.identity_or_unknown, object, command, guest_stack);
}

uint32 G3ScriptSuspensionState::ExecuteCommands(uint32 object, uint32 sequence, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018d1c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 step = 1;
    do
    {
        uint32 flags = game_progress.game_flags;
        if ((flags & 0x40) == 0 || (r_u32(sequence) & 0x80000000) == 0)
        {
            uint32 opcode = r_u32(sequence);
            uint32 target_address = 0x8009d3b8 + ((opcode & 0x7fffffff) << 2);
            if (target_address >= 0x8009d3b8 && target_address < 0x8009d614)
                step = InvokeCommandTarget((target_address - 0x8009d3b8) >> 2, object, sequence, frame);
            else
            {
                uint32 target = ReadVariable((target_address - 0x800a0760) >> 2);
                step = G3DispatchScriptCommand(target, object, sequence, frame);
            }
        }
        sequence += step << 2;
    }
    while (step != 0);
    return 0;
}

uint32 G3ScriptSuspensionState::RunObjectScript(uint32 object, uint32 sequence, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018de0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return ExecuteCommands(object, sequence, frame);
}

uint32 ScriptSetVariable(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80016A44, "SLUS_008.06");
    uint32 index = r_u32(command + 4);
    uint32 value = r_u32(command + 8);
    script_suspension.WriteVariable(index, value);
    return 3;
}

uint32 ScriptSetLevelWord(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80017FF8, "SLUS_008.06");
    uint32 index = r_u32(command + 4);
    uint32 game = game_progress.game_root_address;
    uint32 value = r_u32(command + 8);
    game_progress.WriteScriptLevelWord(game, index, value);
    return 3;
}

uint32 ScriptSetTargetValue(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x8001801c, "SLUS_008.06");
    uint32 target = r_u32(command + 4);
    uint32 value = r_u32(command + 8);
    uint32 destination = target + 4;
    if ((destination & 3) == 0)
        script_suspension.WriteVariable((destination - 0x800a0760) >> 2, value);
    else
        w_u32(destination, value);
    return 3;
}

uint32 ScriptAndVariables(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80016aa0, "SLUS_008.06");
    uint32 destination = r_u8(command + 4);
    uint32 first = r_u8(command + 5);
    uint32 second = r_u8(command + 6);
    uint32 left = script_suspension.ReadVariable(first);
    uint32 right = script_suspension.ReadVariable(second);
    script_suspension.WriteVariable(destination, left & right);
    return 2;
}

uint32 ScriptOrVariables(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80016ae4, "SLUS_008.06");
    uint32 destination = r_u8(command + 4);
    uint32 first = r_u8(command + 5);
    uint32 second = r_u8(command + 6);
    uint32 left = script_suspension.ReadVariable(first);
    uint32 right = script_suspension.ReadVariable(second);
    script_suspension.WriteVariable(destination, left | right);
    return 2;
}

uint32 ScriptXorVariables(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80016b28, "SLUS_008.06");
    uint32 destination = r_u8(command + 4);
    uint32 first = r_u8(command + 5);
    uint32 second = r_u8(command + 6);
    uint32 left = script_suspension.ReadVariable(first);
    uint32 right = script_suspension.ReadVariable(second);
    script_suspension.WriteVariable(destination, left ^ right);
    return 2;
}

static uint32 BranchToSequence(uint32 object, uint32 sequence, bool taken, uint32 frame)
{
    if (taken)
    {
        if (sequence == 0)
            return 3;
        script_suspension.RunObjectScript(object, sequence, frame);
        return 0;
    }
    return sequence != 0 ? 3 : 0;
}

uint32 ScriptBranchIfNonzero(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016B6C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = r_u8(command + 4);
    uint32 value = script_suspension.ReadVariable(index);
    uint32 sequence = r_u32(command + 8);
    return BranchToSequence(object, sequence, value != 0, frame);
}

uint32 ScriptBranchIfZero(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016bdc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = r_u8(command + 4);
    uint32 value = script_suspension.ReadVariable(index);
    uint32 sequence = r_u32(command + 8);
    return BranchToSequence(object, sequence, value == 0, frame);
}

uint32 ScriptBranchIfEqual(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016c4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 first = r_u8(command + 4);
    uint32 second = r_u8(command + 5);
    uint32 left = script_suspension.ReadVariable(first);
    uint32 right = script_suspension.ReadVariable(second);
    uint32 sequence = r_u32(command + 8);
    return BranchToSequence(object, sequence, left == right, frame);
}

uint32 ScriptBranchIfByteEqual(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016CD0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = r_u8(command + 4);
    uint32 expected = r_u8(command + 5);
    uint32 value = script_suspension.ReadVariable(index);
    uint32 sequence = r_u32(command + 8);
    return BranchToSequence(object, sequence, value == expected, frame);
}

uint32 ScriptCallSequence(uint32 object, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016DBC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 sequence = r_u32(command + 4);
    script_suspension.RunObjectScript(object, sequence + 4, frame);
    return 2;
}

uint32 G3ScriptSuspensionState::ReadVariable(uint32 index) const
{
    uint32 address = 0x800a0760 + (index << 2);
    if (G3PlayerModelDefaults::Contains(address))
    {
        uint32 offset = address - G3PlayerModelDefaults::address;
        uint32 word;
        memcpy(&word, (const uint8 *)&player_lifecycle.model_defaults + offset, sizeof(word));
        return word;
    }
    uint32 size;
    uint8 *item = collectibles.ScriptWord(address, size);
    if (item != 0)
    {
        uint32 word = 0;
        memcpy(&word, item, size);
        if (size == 2)
            word |= (uint32)r_u16(address + 2) << 16;
        return word;
    }
    uint32 *object_field = game_progress.level_bindings.ScriptField(address);
    if (object_field == 0)
        object_field = object_pool.ScriptField(address);
    if (object_field != 0)
        return *object_field;
    if (LevelCodeRegistry::IsBuiltinWord(address))
    {
        uint32 word;
        memcpy(&word, (const uint8 *)level_code_registry.builtins + LevelCodeRegistry::BuiltinOffset(address), sizeof(word));
        return word;
    }
    if (G3AudioState::IsDecodedWord(address))
    {
        return ReadLe32((const uint8 *)&audio_state.decoded_event + G3AudioState::DecodedOffset(address));
    }
    if (G3AudioState::IsMixerWord(address))
    {
        return ReadLe32((const uint8 *)&audio_state.mixer_storage + G3AudioState::MixerOffset(address));
    }
    if (address == 0x800a3d8c)
        return game_progress.main_state.movie_workspace_address;
    if (address - FrameBuffers::display_base < sizeof(game_progress.frame_buffers.display_pages))
    {
        return ReadLe32((const uint8 *)&game_progress.frame_buffers.display_pages + (address - FrameBuffers::display_base));
    }
    if (address - FrameBuffers::draw_base < sizeof(game_progress.frame_buffers.draw_pages))
    {
        return ReadLe32((const uint8 *)&game_progress.frame_buffers.draw_pages + (address - FrameBuffers::draw_base));
    }
    if (address >= 0x800a3db4 && address <= 0x800aa6a8)
    {
        uint32 *frame_field = game_progress.ScriptFrameField(address - 0x800a3db4);
        if (frame_field != 0)
            return *frame_field;
    }
    if (address >= 0x8009604c && address < 0x80096140 && (address - 0x8009604c) % 12 == 0)
        return game_progress.frame_snapshots[(address - 0x8009604c) / 12];
    if (address >= 0x800aa7b0 && address < 0x800aa7cc) return game_progress.main_state.Word((address - 0x800aa7b0) >> 2);
    if (level_selection.OwnsTransitionStringAddress(address))
    {
        uint32 value;
        memcpy(&value, level_selection.TransitionSpan(address, sizeof(value)), sizeof(value));
        return value;
    }
    if (address == 0x8009d668) return level_selection.cave_root_address;
    if (address == 0x8009d66c) return level_selection.cave_name_address;
    if (address == 0x8009d684) return level_selection.fly_root_address;
    if (address == 0x8009d688) return level_selection.fly_name_address;
    if (address == 0x800a0284) return player_lifecycle.contact_workspace_address;
    if (address == 0x8009ebd8) return game_progress.camera_timed_workspace_address;
    if (address == 0x8009ea44) return game_progress.camera_options;
    if (address == 0x80097048) return game_progress.game_root_address;
    if (address >= 0x800991f4 && address < 0x800994a0) return audio_state.pitch_words[(address - 0x800991f4) >> 2];
    if (address == 0x8009efa0) return collision_state.plane_test_mode;
    if (address >= 0x8009ee14 && address < 0x8009ef94) return collision_state.bucket_indices[(address - 0x8009ee14) >> 2];
    if (address >= 0x8009edf4 && address < 0x8009ee04) return game_progress.camera_effect_defaults[(address - 0x8009edf4) >> 2];
    if (address >= 0x8009ede0 && address < 0x8009edf4) return game_progress.camera_limits[(address - 0x8009ede0) >> 2];
    if (address == 0x800a0340) return ReadLe32(controller_vibration.motor_ports);
    if (address >= 0x800a0344 && address < 0x800a034c) return ReadLe32(controller_vibration.motor_alignment + address - 0x800a0344);
    if (address >= 0x8009ec50 && address < 0x8009ec94) return game_progress.camera_tuning[(address - 0x8009ec50) >> 2];
    if (address == 0x80098ff0) return audio_state.buffer_address;
    if (address >= 0x80097714 && address <= 0x80097754 && ((address - 0x80097714) & 7) == 0) return main_state_targets.Read((address - 0x80097714) >> 3);
    if (address == 0x8009d82c) return (uint32)game_progress.replay_input.buttons | ((uint32)game_progress.replay_input.remaining << 16);
    if (address == 0x8009d844) return (uint32)game_progress.controller_previous_raw_buttons[0] | ((uint32)game_progress.controller_previous_raw_buttons[1] << 16);
    if (address >= 0x8009d6b4 && address < 0x8009d6c4)
    {
        const G3SoundEffectState &effect = game_progress.level_sound_effect;
        switch (address - 0x8009d6b4)
        {
        case 0: return effect.handle;
        case 4: return (uint32)effect.sound | ((uint32)effect.radius << 16);
        case 8: return (uint32)effect.pitch | ((uint32)effect.volume << 16);
        default: return (uint32)effect.flags | ((uint32)game_progress.level_sound_effect_tail << 16);
        }
    }
    if (address == 0x8009d628) return game_text_state.render_mode;
    if (address == 0x8009d62c) return game_text_state.large_depth;
    if (address == 0x8009d6a4) return game_text_state.font_resource_address;
    if (address == 0x8009d824) return game_random.Current();
    if (address == 0x8009d828) return secondary_game_random.Current();
    if (address == 0x8009d848) return game_progress.next_object_serial;
    if (address == 0x800a04a8) return game_progress.property_lookup_exhausted;
    if (address == 0x800a029c) return (uint16)game_progress.default_puff_size.vx | ((uint32)(uint16)game_progress.default_puff_size.vy << 16);
    if (address == 0x800a02a0) return (uint16)game_progress.default_puff_size.vz | ((uint32)(uint16)game_progress.default_puff_size.pad << 16);
    if (address >= 0x800a01fc && address < 0x800a0210)
    {
        uint32 offset = address - 0x800a01fc;
        return (uint32)game_progress.results_scene.text[offset] | ((uint32)game_progress.results_scene.text[offset + 1] << 8) |
            ((uint32)game_progress.results_scene.text[offset + 2] << 16) | ((uint32)game_progress.results_scene.text[offset + 3] << 24);
    }
    if (address >= 0x800a01f4 && address < 0x800a01fc) return game_progress.results_scene.effect_origin[(address - 0x800a01f4) >> 2];
    if (address >= 0x800a019c && address < 0x800a01d0) return game_progress.results_scene.positions[(address - 0x800a019c) >> 2];
    if (address >= 0x800a2a6c && address < 0x800a2a8c) return game_progress.results_scene.ReadWord(address - 0x800a2a6c);
    if (address == 0x8009da44) return leaf_effect.scale;
    if (address == 0x8009da48) return leaf_effect.phase;
    if (address >= 0x8009da4c && address < 0x8009da88)
    {
        uint32 index = (address - 0x8009da4c) >> 1;
        return (uint32)leaf_effect.curve[index] | ((uint32)leaf_effect.curve[index + 1] << 16);
    }
    if (address == 0x8009d354)
        return value_target;
    if (address >= 0x8009d3b8 && address < 0x8009d614)
        return ReadCommandTarget((address - 0x8009d3b8) >> 2);
    if (address == 0x8009d344 || address == 0x8009d348)
    {
        uint32 component = (address - 0x8009d344) >> 1;
        return (uint32)script_position.previous[component] | ((uint32)script_position.previous[component + 1] << 16);
    }
    if (address == 0x8009d34c)
        return saved_player_mode;
    if (address == 0x8009d350)
        return (uint32)select_next_slot | ((uint32)selected_slot << 16);
    if (address >= 0x800a0760 && address < 0x800a0860)
        return variables[(address - 0x800a0760) >> 2];
    if (address == 0x8009efc4)
        return player_lifecycle.object_address;
    if (address >= 0x800a0860 && address < 0x800a08e0)
    {
        uint32 offset = address - 0x800a0860;
        const G3ScriptTextSlot &slot = text_slots[offset / 16];
        switch (offset % 16)
        {
        case 0: return (uint32)slot.x | ((uint32)slot.y << 16);
        case 4: return (uint32)slot.variable_index | ((uint32)slot.mode << 16);
        case 8: return slot.text;
        default: return slot.scale;
        }
    }
    if (address >= 0x800a08e0 && address < 0x800a0b60)
    {
        uint32 offset = address - 0x800a08e0;
        return timed_slots[offset / 40].ReadWord((offset % 40) >> 2);
    }
    if (address >= 0x800a0b60 && address < 0x800a0c20)
    {
        uint32 offset = address - 0x800a0b60;
        const G3ScriptThresholdSlot &slot = threshold_slots[offset / 12];
        switch (offset % 12)
        {
        case 0: return (uint32)slot.threshold | ((uint32)slot.padding << 16);
        case 4: return slot.rising;
        default: return slot.falling;
        }
    }
    return r_u32(address);
}

void G3ScriptSuspensionState::WriteVariable(uint32 index, uint32 value)
{
    uint32 address = 0x800a0760 + (index << 2);
    if (G3PlayerModelDefaults::Contains(address))
    {
        uint32 offset = address - G3PlayerModelDefaults::address;
        memcpy((uint8 *)&player_lifecycle.model_defaults + offset, &value, sizeof(value));
        return;
    }
    uint32 size;
    uint8 *item = collectibles.ScriptWord(address, size);
    if (item != 0)
    {
        memcpy(item, &value, size);
        if (size == 2)
            w_u16(address + 2, value >> 16);
        return;
    }
    uint32 *object_field = game_progress.level_bindings.ScriptField(address);
    if (object_field == 0)
        object_field = object_pool.ScriptField(address);
    if (object_field != 0)
    {
        *object_field = value;
        return;
    }
    if (LevelCodeRegistry::IsBuiltinWord(address))
    {
        memcpy((uint8 *)level_code_registry.builtins + LevelCodeRegistry::BuiltinOffset(address), &value, sizeof(value));
        return;
    }
    if (G3AudioState::IsDecodedWord(address))
    {
        WriteLe32((uint8 *)&audio_state.decoded_event + G3AudioState::DecodedOffset(address), value);
        return;
    }
    if (G3AudioState::IsMixerWord(address))
    {
        WriteLe32((uint8 *)&audio_state.mixer_storage + G3AudioState::MixerOffset(address), value);
        return;
    }
    if (address == 0x800a3d8c)
    {
        game_progress.main_state.movie_workspace_address = value;
        return;
    }
    if (address - FrameBuffers::display_base < sizeof(game_progress.frame_buffers.display_pages))
    {
        WriteLe32((uint8 *)&game_progress.frame_buffers.display_pages + (address - FrameBuffers::display_base), value);
        return;
    }
    if (address - FrameBuffers::draw_base < sizeof(game_progress.frame_buffers.draw_pages))
    {
        WriteLe32((uint8 *)&game_progress.frame_buffers.draw_pages + (address - FrameBuffers::draw_base), value);
        return;
    }
    if (address >= 0x800a3db4 && address <= 0x800aa6a8)
    {
        uint32 *frame_field = game_progress.ScriptFrameField(address - 0x800a3db4);
        if (frame_field != 0)
        {
            *frame_field = value;
            return;
        }
    }
    if (address >= 0x8009604c && address < 0x80096140 && (address - 0x8009604c) % 12 == 0)
    {
        game_progress.frame_snapshots[(address - 0x8009604c) / 12] = value;
        return;
    }
    if (address >= 0x800aa7b0 && address < 0x800aa7cc) { game_progress.main_state.Word((address - 0x800aa7b0) >> 2) = value; return; }
    if (level_selection.OwnsTransitionStringAddress(address))
    {
        memcpy(level_selection.TransitionSpan(address, sizeof(value)), &value, sizeof(value));
        return;
    }
    if (address == 0x8009d668) { level_selection.cave_root_address = value; return; }
    if (address == 0x8009d66c) { level_selection.cave_name_address = value; return; }
    if (address == 0x8009d684) { level_selection.fly_root_address = value; return; }
    if (address == 0x8009d688) { level_selection.fly_name_address = value; return; }
    if (address == 0x800a0284) { player_lifecycle.contact_workspace_address = value; return; }
    if (address == 0x8009ebd8) { game_progress.camera_timed_workspace_address = value; return; }
    if (address == 0x8009ea44) { game_progress.camera_options = value; return; }
    if (address == 0x80097048) { game_progress.game_root_address = value; return; }
    if (address >= 0x800991f4 && address < 0x800994a0) { audio_state.pitch_words[(address - 0x800991f4) >> 2] = value; return; }
    if (address == 0x8009efa0) { collision_state.plane_test_mode = value; return; }
    if (address >= 0x8009ee14 && address < 0x8009ef94) { collision_state.bucket_indices[(address - 0x8009ee14) >> 2] = value; return; }
    if (address >= 0x8009edf4 && address < 0x8009ee04) { game_progress.camera_effect_defaults[(address - 0x8009edf4) >> 2] = value; return; }
    if (address >= 0x8009ede0 && address < 0x8009edf4) { game_progress.camera_limits[(address - 0x8009ede0) >> 2] = value; return; }
    if (address == 0x800a0340) { WriteLe32(controller_vibration.motor_ports, value); return; }
    if (address >= 0x800a0344 && address < 0x800a034c) { WriteLe32(controller_vibration.motor_alignment + address - 0x800a0344, value); return; }
    if (address >= 0x8009ec50 && address < 0x8009ec94) { game_progress.camera_tuning[(address - 0x8009ec50) >> 2] = value; return; }
    if (address == 0x80098ff0) { audio_state.buffer_address = value; return; }
    if (address >= 0x80097714 && address <= 0x80097754 && ((address - 0x80097714) & 7) == 0) { main_state_targets.Set((address - 0x80097714) >> 3, value); return; }
    if (address == 0x8009d82c) { game_progress.replay_input.buttons = (uint16)value; game_progress.replay_input.remaining = (uint16)(value >> 16); return; }
    if (address == 0x8009d844) { game_progress.controller_previous_raw_buttons[0] = (uint16)value; game_progress.controller_previous_raw_buttons[1] = (uint16)(value >> 16); return; }
    if (address >= 0x8009d6b4 && address < 0x8009d6c4)
    {
        G3SoundEffectState &effect = game_progress.level_sound_effect;
        switch (address - 0x8009d6b4)
        {
        case 0: effect.handle = value; break;
        case 4: effect.sound = (uint16)value; effect.radius = (uint16)(value >> 16); break;
        case 8: effect.pitch = (uint16)value; effect.volume = (uint16)(value >> 16); break;
        default: effect.flags = (uint16)value; game_progress.level_sound_effect_tail = (uint16)(value >> 16); break;
        }
        return;
    }
    if (address == 0x8009d628) { game_text_state.render_mode = value; return; }
    if (address == 0x8009d62c) { game_text_state.large_depth = value; return; }
    if (address == 0x8009d6a4) { game_text_state.font_resource_address = value; return; }
    if (address == 0x8009d824) { game_random.Seed(value); return; }
    if (address == 0x8009d828) { secondary_game_random.Seed(value); return; }
    if (address == 0x8009d848) { game_progress.next_object_serial = value; return; }
    if (address == 0x800a04a8) { game_progress.property_lookup_exhausted = value; return; }
    if (address == 0x800a029c) { game_progress.default_puff_size.vx = (sint16)value; game_progress.default_puff_size.vy = (sint16)(value >> 16); return; }
    if (address == 0x800a02a0) { game_progress.default_puff_size.vz = (sint16)value; game_progress.default_puff_size.pad = (sint16)(value >> 16); return; }
    if (address >= 0x800a01fc && address < 0x800a0210)
    {
        uint32 offset = address - 0x800a01fc;
        for (uint32 i = 0; i < 4; ++i) game_progress.results_scene.text[offset + i] = (uint8)(value >> (i * 8));
        return;
    }
    if (address >= 0x800a01f4 && address < 0x800a01fc) { game_progress.results_scene.effect_origin[(address - 0x800a01f4) >> 2] = value; return; }
    if (address >= 0x800a019c && address < 0x800a01d0) { game_progress.results_scene.positions[(address - 0x800a019c) >> 2] = value; return; }
    if (address >= 0x800a2a6c && address < 0x800a2a8c) { game_progress.results_scene.WriteWord(address - 0x800a2a6c, value); return; }
    if (address == 0x8009da44) { leaf_effect.scale = value; return; }
    if (address == 0x8009da48) { leaf_effect.phase = value; return; }
    if (address >= 0x8009da4c && address < 0x8009da88)
    {
        uint32 index = (address - 0x8009da4c) >> 1;
        leaf_effect.curve[index] = (uint16)value;
        leaf_effect.curve[index + 1] = (uint16)(value >> 16);
        return;
    }
    if (address == 0x8009d354)
    {
        value_target = value;
        return;
    }
    if (address >= 0x8009d3b8 && address < 0x8009d614)
    {
        SetCommandTarget((address - 0x8009d3b8) >> 2, value);
        return;
    }
    if (address == 0x8009d344 || address == 0x8009d348)
    {
        script_position.SetPackedWord((address - 0x8009d344) >> 2, value);
        return;
    }
    if (address == 0x8009d34c)
    {
        saved_player_mode = value;
        return;
    }
    if (address == 0x8009d350)
    {
        select_next_slot = (uint16)value;
        selected_slot = (uint16)(value >> 16);
        return;
    }
    if (address >= 0x800a0760 && address < 0x800a0860)
    {
        variables[(address - 0x800a0760) >> 2] = value;
        return;
    }
    if (address == 0x8009efc4)
    {
        player_lifecycle.object_address = value;
        return;
    }
    if (address >= 0x800a0860 && address < 0x800a08e0)
    {
        uint32 offset = address - 0x800a0860;
        G3ScriptTextSlot &slot = text_slots[offset / 16];
        switch (offset % 16)
        {
        case 0: slot.x = (uint16)value; slot.y = (uint16)(value >> 16); break;
        case 4: slot.variable_index = (uint16)value; slot.mode = (uint16)(value >> 16); break;
        case 8: slot.text = value; break;
        default: slot.scale = value; break;
        }
        return;
    }
    if (address >= 0x800a08e0 && address < 0x800a0b60)
    {
        uint32 offset = address - 0x800a08e0;
        timed_slots[offset / 40].WriteWord((offset % 40) >> 2, value);
        return;
    }
    if (address >= 0x800a0b60 && address < 0x800a0c20)
    {
        uint32 offset = address - 0x800a0b60;
        G3ScriptThresholdSlot &slot = threshold_slots[offset / 12];
        switch (offset % 12)
        {
        case 0: slot.threshold = (uint16)value; slot.padding = (uint16)(value >> 16); break;
        case 4: slot.rising = value; break;
        default: slot.falling = value; break;
        }
        return;
    }
    w_u32(address, value);
}

uint32 G3ScriptSuspensionState::ApplyWriteList(uint32 writes, uint32 previous_result)
{
    FUNCTION_MARKER(0x80018e00, "SLUS_008.06");
    if (writes == 0)
        return previous_result;
    uint32 result = (writes & 3) == 0 ? ReadVariable((writes - 0x800a0760) >> 2) : r_u32(writes);
    while (result != 0)
    {
        uint32 destination = (writes & 3) == 0 ? ReadVariable((writes - 0x800a0760) >> 2) : r_u32(writes);
        uint32 value = (writes & 3) == 0 ? ReadVariable((writes + 4 - 0x800a0760) >> 2) : r_u32(writes + 4);
        writes += 8;
        if ((destination & 3) == 0)
            WriteVariable((destination - 0x800a0760) >> 2, value);
        else
            w_u32(destination, value);
        result = (writes & 3) == 0 ? ReadVariable((writes - 0x800a0760) >> 2) : r_u32(writes);
    }
    return result;
}

uint32 G3ScriptSuspensionState::ScheduleCallback(uint32 object, uint32 kind, uint32 first, uint32 second, uint32 completion_script)
{
    FUNCTION_MARKER(0x80015304, "SLUS_008.06");
    uint32 slot = 0x800a08e0;
    uint32 index = 0;
    while (slot < 0x800a0b60)
    {
        G3ScriptTimedSlot &record = timed_slots[index];
        uint32 active = record.remaining;
        if (active == 0)
        {
            record.remaining = kind;
            record.object_address = object;
            record.poll_target.Set(first);
            record.poll_payload = second;
            record.completion_script = completion_script;
            uint32 source = object + 0x58;
            uint32 high_address = source + 3;
            uint32 high_lane = high_address & 3;
            uint32 low_lane = source & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
            uint32 low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
            uint32 packed = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            uint32 last_component = (uint32)r_s16(object + 0x5c);
            record.position[0] = (uint16)packed;
            record.position[1] = (uint16)(packed >> 16);
            record.position[2] = (uint16)last_component;
            uint32 words[2];
            for (uint32 word = 0; word < 2; ++word)
            {
                source = object + 0x60 + (word << 2);
                high_address = source + 3;
                high_lane = high_address & 3;
                low_lane = source & 3;
                high = r_masked_u32(high_address & 0xfffffffc, (1u << (high_lane + 1)) - 1);
                low = r_masked_u32(source & 0xfffffffc, (15u << low_lane) & 15);
                words[word] = (high << ((3 - high_lane) * 8)) | (low >> (low_lane * 8));
            }
            for (uint32 word = 0; word < 2; ++word)
            {
                record.rotation[word * 2] = (uint16)words[word];
                record.rotation[word * 2 + 1] = (uint16)(words[word] >> 16);
            }
            uint32 identity = r_u32(object + 0x38);
            sint32 select = (sint16)select_next_slot;
            record.object_serial = identity;
            if (select != 0)
            {
                selected_slot = (uint16)index;
                select_next_slot = 0;
            }
            return 0;
        }
        slot += 0x28;
        index += 1;
    }
    return 0;
}

uint32 G3ScriptSuspensionState::RegisterThreshold(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x80017384, "SLUS_008.06");
    uint32 index = r_u16(command + 4);
    uint32 first = r_u32(command + 8);
    uint32 second = r_u32(command + 0x0c);
    uint32 setting = r_u16(command + 6);
    if (index < 16)
    {
        G3ScriptThresholdSlot &slot = threshold_slots[index];
        slot.threshold = (uint16)setting;
        if (first != 0)
            slot.rising = first + 4;
        if (second != 0)
            slot.falling = second + 4;
    }
    return 4;
}

uint32 G3ScriptSuspensionState::CancelThreshold(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x800173e0, "SLUS_008.06");
    uint32 index = (uint32)r_s16(command + 4);
    if (index < 16)
    {
        threshold_slots[index].rising = 0;
        threshold_slots[index].falling = 0;
    }
    else
    {
        uint32 slot = 0x800a0b60 + index * 12;
        WriteVariable((slot + 4 - 0x800a0760) >> 2, 0);
        WriteVariable((slot + 8 - 0x800a0760) >> 2, 0);
    }
    return 2;
}

uint32 G3ScriptSuspensionState::RegisterPlainText(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x8001836c, "SLUS_008.06");
    for (uint32 slot_index = 0; slot_index < 8; ++slot_index)
    {
        G3ScriptTextSlot &slot = text_slots[slot_index];
        if (slot.text != 0)
            continue;
        uint32 value = r_u16(command + 0xa);
        slot.mode = 0;
        slot.variable_index = (uint16)value;
        uint32 index = (uint32)r_s16(command + 0xa);
        uint32 initial = (uint32)r_s16(command + 8);
        WriteVariable(index, initial);
        value = r_u16(command + 4);
        slot.x = (uint16)value;
        value = r_u16(command + 6);
        slot.y = (uint16)value;
        value = r_u32(command + 0xc);
        slot.text = value;
        return 4;
    }
    return 4;
}

uint32 G3ScriptSuspensionState::RegisterWideText(uint32 context, uint32 command)
{
    FUNCTION_MARKER(0x800183e8, "SLUS_008.06");
    for (uint32 slot_index = 0; slot_index < 8; ++slot_index)
    {
        G3ScriptTextSlot &slot = text_slots[slot_index];
        if (slot.text != 0)
            continue;
        uint32 value = r_u16(command + 0xa);
        slot.mode = 1;
        slot.variable_index = (uint16)value;
        uint32 index = (uint32)r_s16(command + 0xa);
        uint32 initial = (uint32)r_s16(command + 8);
        WriteVariable(index, initial);
        value = r_u16(command + 4);
        slot.x = (uint16)value;
        value = r_u16(command + 6);
        slot.y = (uint16)value;
        value = r_u32(command + 0xc);
        slot.text = value;
        value = r_u32(command + 0x10);
        slot.scale = value;
        return 5;
    }
    return 5;
}

uint32 G3ScriptSuspensionState::ResetForLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800150a8, "SLUS_008.06");
    this->ResetTimedSlots();
    this->ResetThresholdSlots();
    this->ResetTextSlots();
    this->ClearVariables();
    uint32 player = player_lifecycle.object_address;
    uint32 words[2];
    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 source = player + 0x58 + i * 4;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low_lane = source & 3;
        uint32 low = r_masked_u32(source & 0xfffffffc, (15 << low_lane) & 15);
        words[i] = low_lane == 0 ? low : (high << ((4 - low_lane) * 8)) | (low >> (low_lane * 8));
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        script_position.SetPackedWord(i, words[i]);
        script_position.SetPackedWord(i, words[i]);
    }
    return player;
}

static void G3ScriptFirstPlainText(uint32 text, uint32 guest_stack, G3TextMeasureOperands *operands)
{
    w_u32(guest_stack, text);
    w_u32(guest_stack + 4, 0);
    w_u32(guest_stack + 8, 0);
    w_u32(guest_stack, text);
    G3Function80023030(text != 0 ? (const uint8 *)psx_addr(text, G3StringLength8008929C(text) + 1) : 0, text, 0, guest_stack + 4, 0, guest_stack - 0x18, operands);
}

uint32 G3ScriptSuspensionState::UpdateTimedScripts(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018e40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x190;
    uint32 player = player_lifecycle.object_address;
    uint32 position = player + 0x58;
    G3FillMemory80086094(frame + 0x10, 0, 0x158);
    bool text_outputs = false;
    G3TextMeasureOperands operands;
    for (uint32 slot = 0; slot < 8; ++slot)
    {
        uint32 index = (uint32)(sint16)this->text_slots[slot].variable_index;
        if ((sint32)this->ReadVariable(index) <= 0)
            continue;
        if (this->text_slots[slot].text == 0)
            continue;
        uint32 x = (uint32)(sint16)this->text_slots[slot].x << 9;
        x = (uint32)((sint32)x / 100);
        game_text_state.normal_x = x;
        uint32 y = (uint32)(sint16)this->text_slots[slot].y * 240;
        y = (uint32)((sint32)y / 100);
        game_text_state.normal_y = y;
        uint32 product = (x - 256) * this->text_slots[slot].scale;
        uint32 scaled = (uint32)((sint32)product / 320) + 256;
        game_text_state.large_x = scaled;
        product = (y - 120) * this->text_slots[slot].scale;
        scaled = (uint32)((sint32)product / 320) + 120;
        game_text_state.large_y = scaled;
        if ((sint16)this->text_slots[slot].mode != 0)
        {
            uint32 width = (uint32)(sint16)(uint16)this->text_slots[slot].scale;
            G3Function80021A74(width);
            uint32 text = this->text_slots[slot].text;
            G3TextPrintWideNative((const uint8 *)"%s\n", 0x8009d614, text, 0, 0, frame, &operands);
        }
        else
        {
            uint32 text = this->text_slots[slot].text;
            if (text_outputs)
                G3Function80020CBC((text) != 0 ? (const uint8 *)psx_addr(text, G3StringLength8008929C(text) + 1) : 0, text, operands.first_glyph, operands.second_glyph, operands.third_glyph, frame, &operands);
            else
                G3ScriptFirstPlainText(text, frame, &operands);
        }
        text_outputs = true;
        index = (uint32)(sint16)this->text_slots[slot].variable_index;
        uint32 value = this->ReadVariable(index);
        this->WriteVariable(index, value - 1);
        index = (uint32)(sint16)this->text_slots[slot].variable_index;
        if ((sint32)this->ReadVariable(index) <= 0)
            this->text_slots[slot].text = 0;
    }
    for (uint32 slot = 0x800a08e0; slot < 0x800a0b60; slot += 0x28)
    {
        G3ScriptTimedSlot &record = this->timed_slots[(slot - 0x800a08e0) / 40];
        if ((sint32)record.remaining <= 0)
            continue;
        uint32 object = record.object_address;
        uint32 expected = record.object_serial;
        uint32 identity = r_u32(object + 0x38);
        uint32 selected = frame + 0x10;
        if (identity == expected)
            selected = object;
        else
        {
            uint32 high_address;
            uint32 high_lane;
            uint32 low_lane;
            uint32 packed = (uint32)record.position[0] | ((uint32)record.position[1] << 16);
            uint32 last = (uint32)(sint32)(sint16)record.position[2];
            uint32 destination = frame + 0x68;
            high_address = destination + 3;
            high_lane = high_address & 3;
            low_lane = destination & 3;
            w_masked_u32(high_address & 0xfffffffc, packed >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
            w_masked_u32(destination & 0xfffffffc, packed << (low_lane * 8), (15 << low_lane) & 15);
            w_u16(frame + 0x6c, last);
            uint32 words[2];
            for (uint32 word = 0; word < 2; ++word)
            {
                words[word] = (uint32)record.rotation[word * 2] | ((uint32)record.rotation[word * 2 + 1] << 16);
            }
            for (uint32 word = 0; word < 2; ++word)
            {
                destination = frame + 0x70 + (word << 2);
                high_address = destination + 3;
                high_lane = high_address & 3;
                low_lane = destination & 3;
                w_masked_u32(high_address & 0xfffffffc, words[word] >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
                w_masked_u32(destination & 0xfffffffc, words[word] << (low_lane * 8), (15 << low_lane) & 15);
            }
            w_u32(selected + 0x38, 0xffffffff);
        }
        G3TimedScriptPollTarget callback = record.poll_target;
        if (callback.Original() != 0)
        {
            uint32 payload = record.poll_payload;
            if (payload != 0 && callback.Invoke(selected, payload, frame) != 0)
            {
                uint32 value = record.remaining;
                record.remaining = value + 1;
            }
        }
        uint32 value = record.remaining - 1;
        record.remaining = value;
        if (value != 0)
            continue;
        sint32 tagged = (sint16)this->selected_slot;
        if (tagged != -1)
        {
            uint32 ordinal = (slot - 0x800a08e0) * 0xcccccccd;
            if (((sint32)ordinal >> 3) == tagged)
                this->selected_slot = 0xffff;
        }
        uint32 sequence = record.completion_script;
        if (sequence != 0)
            script_suspension.RunObjectScript(selected, sequence, frame);
    }
    for (uint32 slot = 0; slot < 16; ++slot)
    {
        uint32 sequence = this->threshold_slots[slot].rising;
        if (sequence != 0)
        {
            sint32 previous = (sint16)script_position.previous[2];
            sint32 threshold = (sint16)this->threshold_slots[slot].threshold;
            if (previous < threshold)
            {
                sint32 current = r_s16(position + 4);
                if (current >= threshold)
                {
                    player = player_lifecycle.object_address;
                    script_suspension.RunObjectScript(player, sequence, frame);
                }
            }
        }
        sequence = this->threshold_slots[slot].falling;
        if (sequence != 0)
        {
            sint32 previous = (sint16)script_position.previous[2];
            sint32 threshold = (sint16)this->threshold_slots[slot].threshold;
            if (previous >= threshold)
            {
                sint32 current = r_s16(position + 4);
                if (current < threshold)
                {
                    player = player_lifecycle.object_address;
                    script_suspension.RunObjectScript(player, sequence, frame);
                }
            }
        }
    }
    player = player_lifecycle.object_address;
    uint32 value = r_u16(player + 0x58);
    script_position.previous[0] = (uint16)value;
    value = r_u16(player + 0x5a);
    script_position.previous[1] = (uint16)value;
    value = r_u16(player + 0x5c);
    script_position.previous[2] = (uint16)value;
    return value;
}

uint32 G3ScriptSetMinimumHeight(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x800155DC, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    uint32 resource = r_u32(game + 0x48);
    uint32 value = r_u32(command + 4);
    level_resources.Header(resource).minimum_height = (sint32)value;
    return 2;
}

uint32 G3ScriptSetTransitionPlacement(uint32, uint32 command, uint32)
{
    FUNCTION_MARKER(0x80017EE0, "SLUS_008.06");
    uint32 placement = r_u32(command + 8);
    if (placement != 0 && level_resources.Placement(placement).object == 0)
        return 3;
    uint32 game = game_progress.game_root_address;
    uint32 value = r_u32(command + 4);
    game_progress.transition_remaining = value;
    value = r_u32(command + 4);
    if ((sint32)value < 0)
        value = 0u - value;
    game_progress.transition_duration = value;
    placement = r_u32(command + 8);
    if (game == G3LevelBindings::root)
        game_progress.level_bindings.transition_placement = placement;
    else
        w_u32(game + 0x68bc, placement);
    return 3;
}
