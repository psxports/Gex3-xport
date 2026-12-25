#ifndef G3_SCRIPT_SUSPENSION_H
#define G3_SCRIPT_SUSPENSION_H

#include "xport.h"

struct G3ScriptTextSlot
{
    uint16 x, y, variable_index, mode;
    uint32 text, scale;
};

typedef uint32 (*G3TimedScriptPollHandler)(uint32 object, uint32 payload, uint32 guest_stack);
G3TimedScriptPollHandler G3FindTimedScriptPoll(uint32 target);

struct G3TimedScriptPollTarget
{
    G3TimedScriptPollHandler handler;
    uint32 unresolved;
    void Set(uint32 target);
    uint32 Original() const;
    uint32 Invoke(uint32 object, uint32 payload, uint32 guest_stack) const;
};

struct G3ScriptTimedSlot
{
    uint32 remaining;
    uint32 object_address;
    G3TimedScriptPollTarget poll_target;
    uint32 poll_payload;
    uint32 completion_script;
    uint16 position[3];
    uint16 rotation[4];
    uint16 padding;
    uint32 object_serial;

    uint32 ReadWord(uint32 index) const
    {
        switch (index)
        {
        case 0: return remaining;
        case 1: return object_address;
        case 2: return poll_target.Original();
        case 3: return poll_payload;
        case 4: return completion_script;
        case 5: return (uint32)position[0] | ((uint32)position[1] << 16);
        case 6: return (uint32)position[2] | ((uint32)rotation[0] << 16);
        case 7: return (uint32)rotation[1] | ((uint32)rotation[2] << 16);
        case 8: return (uint32)rotation[3] | ((uint32)padding << 16);
        default: return object_serial;
        }
    }
    void WriteWord(uint32 index, uint32 value)
    {
        switch (index)
        {
        case 0: remaining = value; break;
        case 1: object_address = value; break;
        case 2: poll_target.Set(value); break;
        case 3: poll_payload = value; break;
        case 4: completion_script = value; break;
        case 5: position[0] = (uint16)value; position[1] = (uint16)(value >> 16); break;
        case 6: position[2] = (uint16)value; rotation[0] = (uint16)(value >> 16); break;
        case 7: rotation[1] = (uint16)value; rotation[2] = (uint16)(value >> 16); break;
        case 8: rotation[3] = (uint16)value; padding = (uint16)(value >> 16); break;
        default: object_serial = value; break;
        }
    }
    void Clear()
    {
        remaining = 0;
        object_address = 0;
        poll_target.Set(0);
        poll_payload = 0;
        completion_script = 0;
        position[0] = 0;
        position[1] = 0;
        position[2] = 0;
        rotation[0] = 0;
        rotation[1] = 0;
        rotation[2] = 0;
        rotation[3] = 0;
        padding = 0;
        object_serial = 0;
    }
};

struct G3ScriptThresholdSlot
{
    uint16 threshold;
    uint16 padding;
    uint32 rising;
    uint32 falling;
};

typedef uint32 (*G3ScriptCommandHandler)(uint32 object, uint32 command, uint32 guest_stack);

struct G3ScriptCommandTarget
{
    G3ScriptCommandHandler handler;
    uint32 identity_or_unknown;
};

uint32 ScriptSetVariable(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptSetLevelWord(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptSetTargetValue(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptAndVariables(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptOrVariables(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptXorVariables(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptBranchIfNonzero(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptBranchIfZero(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptBranchIfEqual(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptBranchIfByteEqual(uint32 object, uint32 command, uint32 guest_stack);
uint32 ScriptCallSequence(uint32 object, uint32 command, uint32 guest_stack);

G3ScriptCommandHandler G3FindScriptCommandTarget(uint32 target, uint32 *identity);
uint32 G3OriginalScriptCommandTarget(uint32 identity);

struct G3ScriptSuspensionState
{
    uint32 saved_player_mode;
    uint16 select_next_slot;
    uint16 selected_slot;
    uint32 variables[64];
    G3ScriptCommandTarget command_targets[151];
    uint32 ReadCommandTarget(uint32 index) const;
    void SetCommandTarget(uint32 index, uint32 target);
    uint32 RunObjectScript(uint32 object, uint32 sequence, uint32 guest_stack);
    uint32 ExecuteCommands(uint32 object, uint32 sequence, uint32 guest_stack);
    uint32 InvokeCommandTarget(uint32 index, uint32 object, uint32 command, uint32 guest_stack) const;
    uint32 value_target;
    void InitializeCommandTargets();
    G3ScriptThresholdSlot threshold_slots[16];
    G3ScriptTextSlot text_slots[8];
    G3ScriptTimedSlot timed_slots[16];
    uint32 ResetForLevel(uint32 guest_stack);
    uint32 UpdateTimedScripts(uint32 guest_stack);
    uint32 ScheduleCallback(uint32 object, uint32 kind, uint32 first, uint32 second, uint32 completion_script);
    uint32 RegisterThreshold(uint32 context, uint32 command);
    uint32 CancelThreshold(uint32 context, uint32 command);
    uint32 RegisterPlainText(uint32 context, uint32 command);
    uint32 RegisterWideText(uint32 context, uint32 command);
    uint32 ReadVariable(uint32 index) const;
    void WriteVariable(uint32 index, uint32 value);
    uint32 ApplyWriteList(uint32 writes, uint32 previous_result);
    void ClearTimedSlots()
    {
        for (uint32 i = 0; i < 16; ++i)
            timed_slots[i].Clear();
    }
    void ResetTimedSlots()
    {
        for (uint32 i = 0; i < 16; ++i)
            timed_slots[i].remaining = 0;
    }
    void ClearAuxiliaryVariables()
    {
        for (uint32 i = 56; i < 64; ++i)
            variables[i] = 0;
    }
    void ClearVariables()
    {
        for (uint32 i = 56; i != 0; --i)
            variables[i - 1] = 0;
    }
    void ClearTextSlots()
    {
        for (uint32 i = 0; i < 8; ++i)
        {
            text_slots[i].x = 0; text_slots[i].y = 0;
            text_slots[i].variable_index = 0; text_slots[i].mode = 0;
            text_slots[i].text = 0; text_slots[i].scale = 0;
        }
    }
    void ResetTextSlots()
    {
        for (uint32 i = 0; i < 8; ++i)
        {
            text_slots[i].variable_index = 0; text_slots[i].text = 0;
            text_slots[i].x = 0; text_slots[i].y = 0;
        }
    }
    void ClearThresholdSlots()
    {
        for (uint32 i = 0; i < 16; ++i)
        {
            threshold_slots[i].threshold = 0;
            threshold_slots[i].padding = 0;
            threshold_slots[i].rising = 0;
            threshold_slots[i].falling = 0;
        }
    }
    void ResetThresholdSlots()
    {
        for (uint32 i = 0; i < 16; ++i)
        {
            threshold_slots[i].rising = 0;
            threshold_slots[i].falling = 0;
        }
    }
    void Initialize() { saved_player_mode = 0; select_next_slot = 0; selected_slot = 0xffff; value_target = 0x8003eb28; InitializeCommandTargets(); ClearVariables(); ClearAuxiliaryVariables(); ClearThresholdSlots(); ClearTextSlots(); ClearTimedSlots(); }
};

struct G3ScriptPositionState
{
    uint16 previous[4];
    void Initialize() { for (uint32 i = 0; i < 4; ++i) previous[i] = 0; }
    void SetPackedWord(uint32 index, uint32 value)
    {
        previous[index * 2] = (uint16)value;
        previous[index * 2 + 1] = (uint16)(value >> 16);
    }
};

extern G3ScriptPositionState script_position;

extern G3ScriptSuspensionState script_suspension;

#endif
