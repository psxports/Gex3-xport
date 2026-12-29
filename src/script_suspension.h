#ifndef SCRIPT_SUSPENSION_H
#define SCRIPT_SUSPENSION_H

#include <stddef.h>
#include <stdlib.h>

#include "xport.h"
#include "script_records.h"
#include "archive_directory.h"

const LoadedArchiveFile &ScriptFile(uint32 address);

template <class Command>
inline const Command &ScriptCommand(uint32 address)
{
    const LoadedArchiveFile &file = ScriptFile(address);
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(Command))
        abort();
    return *(const Command *)(file.data + offset);
}

struct ScriptFieldHeader
{
    uint32 prefix;
    uint32 suffix;
    uint32 words;
};

struct ScriptBounds
{
    uint32 words[3];
};

struct ScriptFields
{
    ScriptFields(uint32 address, const ScriptFieldHeader &grp)
    {
        const LoadedArchiveFile &file = ScriptFile(address);
        uint32 offset = address - file.address;
        if (grp.words < 3 || offset > file.bytes || grp.words > (file.bytes - offset) / 4)
            abort();
        current = file.data + offset + sizeof(ScriptFieldHeader);
        remaining = grp.words - 3;
    }

    bool HasField() const
    {
        return remaining != 0;
    }

    const ScriptFieldHeader &Header() const
    {
        if (remaining < 3)
            abort();
        return *(const ScriptFieldHeader *)current;
    }

    void Next()
    {
        uint32 step = Header().words;
        if (step < 3 || step > remaining)
            abort();
        current += step * 4;
        remaining -= step;
    }

    // speed can take the name of the following field as its value
    uint32 Value() const
    {
        if (remaining < 4)
            abort();
        return *(const uint32 *)(current + sizeof(ScriptFieldHeader));
    }

    const uint8 *ValueName() const
    {
        if (remaining < 5)
            abort();
        return current + sizeof(ScriptFieldHeader);
    }

    const ScriptBounds &Bounds() const
    {
        if (remaining < 6)
            abort();
        return *(const ScriptBounds *)(current + sizeof(ScriptFieldHeader));
    }

    bool Find(uint32 prefix);

private:
    const uint8 *current;
    uint32 remaining;
};

typedef char ScriptFieldLayout[sizeof(ScriptFieldHeader) == 12 && sizeof(ScriptBounds) == 12 ? 1 : -1];

struct TextFormatOperands;

struct ScriptTextSlot
{
    sint16 x, y, variable_idx;
    uint16 mode;
    uint32 text, scale;

    void Queue(bool prev_output, TextFormatOperands &operands) const;
};

struct ScriptTimedSlot
{
    uint32 remaining;
    ObjectSlot *owner;
    typedef uint32 (ScriptControlsCommand::*PollHandler)() const;
    PollHandler poll;
    uint32 controls_reference;
    uint32 completion_script;
    uint16 position[3];
    uint16 rotation[4];
    uint32 object_serial;

    void Clear()
    {
        remaining = 0;
        owner = 0;
        poll = 0;
        controls_reference = 0;
        completion_script = 0;
        position[0] = 0;
        position[1] = 0;
        position[2] = 0;
        rotation[0] = 0;
        rotation[1] = 0;
        rotation[2] = 0;
        rotation[3] = 0;
        object_serial = 0;
    }
};

struct ScriptThresholdSlot
{
    uint16 threshold;
    uint32 rising;
    uint32 falling;

    void Cancel()
    {
        rising = 0;
        falling = 0;
    }
};

struct ScriptSuspensionState
{
    uint32 saved_player_mode;
    uint16 select_next_slot;
    uint16 sel_slot;

    enum
    {
        command_count = 151,
        level_variable_count = 56,
        variable_count = 64,
        text_count = 8,
        timer_count = 16,
        threshold_count = 16
    };

    uint32 variables[variable_count];
    uint32 ResetForLevel();
    uint32 ResetScriptAuxiliaryVariables();
    uint32 ScheduleCallback(ObjectSlot *object, uint32 frames, ScriptTimedSlot::PollHandler poll, uint32 controls_reference, uint32 completion_script);
    uint32 DelayFrames(ObjectSlot *object, const ScriptDelay &args, uint32 reference);
    uint32 DelayUntilFrame(ObjectSlot *object, const ScriptDelay &args, uint32 reference);
    uint32 DispatchNamedScriptCommand(ObjectSlot *object, uint32 command, uint32 guest_stack);
    uint32 ScriptSuspendAllPlacements(uint32 guest_stack);
    uint32 ScriptResumeAllPlacements();
    uint32 SetVariable(const ScriptAssignment &args);
    uint32 AndVariables(const ScriptLogic &args);
    uint32 OrVariables(const ScriptLogic &args);
    uint32 XorVariables(const ScriptLogic &args);
    uint32 BranchIfNonzero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 BranchIfZero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 BranchIfEqual(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 BranchIfByteEqual(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 CallSequence(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack);
    uint32 AddVariables(const ScriptLogic &args);
    uint32 SubtractVariables(const ScriptLogic &args);
    uint32 JumpDirect(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack);
    uint32 CallDirect(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack);
    uint32 ScheduleControls(ObjectSlot *object, const ScriptControlsCommand &args, uint32 reference);
    uint32 BranchToSequence(ObjectSlot *object, uint32 sequence, bool taken, uint32 frame);
    uint32 DispatchValue(const ScriptValueCommand &args);
    static const uint8 command_keys[7][12];
    static const uint8 chunk_res_key[12];
    static uint32 InvalidValueTarget(uint32 selector);
    ScriptThresholdSlot threshold_slots[threshold_count];
    ScriptTextSlot text_slots[text_count];
    ScriptTimedSlot timed_slots[timer_count];
    uint32 RegisterThreshold(const ThresholdCommand &args);
    uint32 CancelThreshold(const CancelThresholdCommand &args);
    uint32 BranchOnPlacementFlags(ObjectSlot *object, const PlacementBranchCommand &args, uint32 guest_stack);
    uint32 JumpIfNonzero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 JumpIfZero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack);
    uint32 RegisterPlainText(uint32 command);
    uint32 RegisterWideText(uint32 command);
    uint32 ExecuteCommands(ObjectSlot *object, uint32 sequence, uint32 guest_stack);
    void StartCaption(ScriptTextSlot &slot, const ScriptTextCommand &args, uint16 mode);
    uint32 RunObjectScript(ObjectSlot *object, uint32 sequence, uint32 guest_stack);
    uint32 UpdateTimedScripts(uint32 guest_stack);

    uint32 &Variable(uint32 index)
    {
        index &= 0x3fffffff;
        if (index >= variable_count)
            abort();
        return variables[index];
    }

    void ClearTimedSlots()
    {
        for (uint32 i = 0; i < timer_count; ++i)
        {
            timed_slots[i].Clear();
        }
    }

    void ResetTimedSlots()
    {
        for (uint32 i = 0; i < timer_count; ++i)
        {
            timed_slots[i].remaining = 0;
        }
    }

    void ClearAuxiliaryVariables()
    {
        for (uint32 i = level_variable_count; i < variable_count; ++i)
        {
            variables[i] = 0;
        }
    }

    void ClearVariables()
    {
        for (uint32 i = level_variable_count; i != 0; --i)
        {
            variables[i - 1] = 0;
        }
    }

    void ClearTextSlots()
    {
        for (uint32 i = 0; i < text_count; ++i)
        {
            text_slots[i].x = 0;
            text_slots[i].y = 0;
            text_slots[i].variable_idx = 0;
            text_slots[i].mode = 0;
            text_slots[i].text = 0;
            text_slots[i].scale = 0;
        }
    }

    void ResetTextSlots()
    {
        for (uint32 i = 0; i < text_count; ++i)
        {
            text_slots[i].variable_idx = 0;
            text_slots[i].text = 0;
            text_slots[i].x = 0;
            text_slots[i].y = 0;
        }
    }

    void ClearThresholdSlots()
    {
        for (uint32 i = 0; i < threshold_count; ++i)
        {
            threshold_slots[i].threshold = 0;
            threshold_slots[i].Cancel();
        }
    }

    void ResetThresholdSlots()
    {
        for (uint32 i = 0; i < threshold_count; ++i)
        {
            threshold_slots[i].Cancel();
        }
    }

    void Initialize()
    {
        saved_player_mode = 0;
        select_next_slot = 0;
        sel_slot = 0xffff;
        ClearVariables();
        ClearAuxiliaryVariables();
        ClearThresholdSlots();
        ClearTextSlots();
        ClearTimedSlots();
    }
};

struct ScriptPositionState
{
    uint16 previous[4];

    void Initialize()
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            previous[i] = 0;
        }
    }
};

extern ScriptPositionState script_pos;

extern ScriptSuspensionState script_suspension;

#endif
