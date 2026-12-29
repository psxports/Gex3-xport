#include <string.h>
#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "archive_directory.h"
#include "costume_state.h"

uint32 ObjectEventSequence::FindEventSequence(uint32 entries, uint32 mask)
{
    FUNCTION_MARKER(0x800192D8, "SLUS_008.06");
    while (entries != 0)
    {
        const ObjectEventSequence &entry = ScriptCommand<ObjectEventSequence>(entries);
        if (entry.mask == 0)
            return 0;
        if ((entry.mask & mask) != 0)
            return entry.script != 0 ? entry.script + 4 : 0;
        entries += sizeof(ObjectEventSequence);
    }
    return 0;
}

uint32 ObjectSlot::FindEventScript(uint32 mask)
{
    FUNCTION_MARKER(0x8001932C, "SLUS_008.06");
    ObjectRenderState &actor = state.render;
    if (mask == 0)
        return 0;
    uint32 result = 0;
    LevelPlacement *placement = actor.placement;
    if (placement != 0)
    {
        uint32 entries = LevelPlacement::Checked(placement).event_sequences;
        if (entries != 0)
            result = ObjectEventSequence::FindEventSequence(entries, mask);
    }
    if (result != 0)
        return result;
    uint32 resource = actor.resource;
    uint32 flags = level_res.Resource(resource)->event_flags;
    bool search = (flags & 0x203fc000) != 0;
    if (!search)
    {
        uint32 secondary = level_res.ModelResource(resource).render_flags;
        search = (secondary & 0x200) != 0 || (flags & 0x40000000) != 0;
    }
    if (search)
    {
        resource = actor.resource;
        uint32 entries = level_res.ModelResource(resource).event_sequences;
        if (entries != 0)
            return ObjectEventSequence::FindEventSequence(entries, mask);
    }
    return 0;
}

void LevelResourceList::ApplyPlacementCommand(ScriptFields fields, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002AD3C, "SLUS_008.06");
    static const uint32 no_remove_0 = 0x65726f6e;
    static const uint32 no_remove_1 = 0x65766f6d;
    static const uint32 yes_remove_0 = 0x72736579;
    static const uint32 yes_remove_1 = 0x766f6d65;
    static const uint32 dude_0 = 0x65647564;
    static const uint32 dude_1 = 0x5f5f5f5f;
    static const uint32 action_0 = 0x69746361;
    static const uint32 action_1 = 0x5f5f6e6f;
    static const uint32 death_0 = 0x74616564;
    static const uint32 birth_0 = 0x74726962;
    static const uint32 death_birth_1 = 0x5f5f5f68;
    uint32 frame = guest_stack - 0x18;
    uint32 command = fields.Header().prefix;
    uint32 expected = no_remove_0;
    if (command == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = no_remove_1;
        if (header_suffix == expected)
        {
            uint32 placement = fields.Value();
            if (placement)
                this->Placement(placement).ProtectFromRemoval();
            return;
        }
    }
    command = fields.Header().prefix;
    expected = yes_remove_0;
    if (command == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = yes_remove_1;
        if (header_suffix == expected)
        {
            uint32 placement = fields.Value();
            if (placement)
                this->Placement(placement).AllowRemoval();
            return;
        }
    }
    else
        command = fields.Header().prefix;
    expected = dude_0;
    if (command == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = dude_1;
        if (header_suffix == expected)
        {
            uint32 placement = fields.Value();
            if (placement == 0)
                return;
            ObjectSlot *object = this->Placement(placement).object;
            if (object == 0)
                return;
            fields.Next();
            command = fields.Header().prefix;
            expected = action_0;
            if (command != expected)
                return;
            header_suffix = fields.Header().suffix;
            expected = action_1;
            if (header_suffix != expected)
                return;
            uint32 sequence = fields.Value();
            script_suspension.RunObjectScript(object, sequence + 4, frame);
            return;
        }
    }
    command = fields.Header().prefix;
    expected = death_0;
    if (command == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = death_birth_1;
        if (header_suffix == expected)
        {
            uint32 placement = fields.Value();
            if (placement != 0)
            {
                LevelPlacement &entry = this->Placement(placement);
                entry.AllowRemoval();
                if (entry.object)
                    entry.object->StartDestruction(0, 0, frame);
            }
            return;
        }
    }
    else
        command = fields.Header().prefix;
    expected = birth_0;
    if (command == expected)
    {
        uint32 header_suffix = fields.Header().suffix;
        expected = death_birth_1;
        if (header_suffix == expected)
        {
            uint32 placement = fields.Value();
            if (placement != 0)
            {
                LevelPlacement &entry = this->Placement(placement);
                entry.flags &= 0xfffffe7f;
                entry.Spawn(frame);
            }
        }
    }
}

uint32 ObjectSlot::RunEventScript(uint32 mask, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800193f8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 sequence = FindEventScript(mask);
    if (sequence != 0)
        script_suspension.RunObjectScript(this, sequence, frame);
    return sequence;
}

void IgnoreDirectScriptValue(void)
{
    FUNCTION_MARKER(0x800361d4, "SLUS_008.06");
}

void IgnoreSelectedScriptValue(void)
{
    FUNCTION_MARKER(0x8003eb28, "SLUS_008.06");
}

bool ScriptFields::Find(uint32 prefix)
{
    FUNCTION_MARKER(0x80027904, "SLUS_008.06");
    while (HasField())
    {
        if (Header().prefix == prefix)
            return true;
        Next();
    }
    return false;
}

void PlayerLifecycle::RemoveActiveSpitPower(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800737E4, "SLUS_008.06");
    ObjectSlot::Checked(event_slot);
    ObjectSlot *linked = this->objects.powerup;
    if (linked == 0)
        return;
    ObjectSlot &powerup = *linked;
    uint32 desc = powerup.state.render.resource;
    const uint8 *name = level_res.Name(level_res.Resource(desc)->behavior_name);
    if (memcmp(name, "spitpowr", 8) == 0)
        powerup.RemoveSpitPower();
}

void PlayerLifecycle::PositionAttachedPowerup(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800775F4, "SLUS_008.06");
    ObjectSlot *linked = this->objects.powerup;
    if (linked == 0)
        return;
    uint32 seg = this->asset.runtime.equipment.powerup_seg;
    SegmentMatrixSlot matrices = ObjectSlot::Checked(event_slot).state.render.matrices;
    SegmentMatrixSlot matrix = matrices.Advance((sint32)seg);
    uint32 value = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->t[0];
    ObjectPose &pose = linked->state.render.pose;
    pose.pos.xyz.x = (sint16)value;
    value = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->t[1];
    pose.pos.xyz.y = (sint16)value;
    value = (uint16)game_progress.frame_buffers.MatrixSpan(matrix)->t[2];
    pose.pos.xyz.z = (sint16)value;
}

sint16 LevelCommandParameters::operator[](uint32 index) const
{
    if (index >= available)
        abort();
    return values[index];
}

uint32 LevelCommandParameters::ScriptAddress() const
{
    if (available < 2)
        abort();
    uint32 script;
    memcpy(&script, values, sizeof(script));
    return script;
}

void LevelCommandParameters::CopyVector(sint16 (&output)[3]) const
{
    if (available < 3)
        abort();
    memmove(output, values, sizeof(output));
}

uint32 LevelCommandCursor::Find(uint16 wanted, uint16 stop)
{
    FUNCTION_MARKER(0x80085d40, "SLUS_008.06");
    while (Next() != 0)
    {
        if (kind == stop)
            return 0;
        if (kind == wanted)
            return 1;
    }
    return 0;
}

uint32 LevelCommandCursor::Next()
{
    FUNCTION_MARKER(0x80085dfc, "SLUS_008.06");
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = next_address - file.address;
    if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < 4)
        abort();
    uint32 header;
    memcpy(&header, file.data + offset, sizeof(header));
    next_address += 4;
    if (header == 0xffffffff)
        return 0;

    size = (uint16)header;
    kind = (uint16)(header >> 16);
    payload = next_address;
    // fixed fields can extend into the padding of a command
    parameters.values = (const sint16 *)(file.data + offset + 4);
    parameters.available = (file.bytes - offset - 4) / sizeof(sint16);
    // a zero tag carries its value in the size field and has no payload
    uint32 units = (uint32)((sint32)(((uint32)size + 3) << 16) >> 18);
    if (kind == 0)
        units = 0;
    next_address += (uint32)((sint32)(units << 16) >> 14);
    return 1;
}
