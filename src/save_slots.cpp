#include <string.h>

#include "save_slots.h"
#include "game_functions.h"

sint32 SaveSlots::Load()
{
    sint32 bytes = xport_load(&data, sizeof(data));
    if (bytes == SAVE_SLOT_BYTES)
    {
        memmove(&data.records[0], &data, SAVE_SLOT_BYTES);
        memset(&data.records[1], 0, sizeof(data.records) - sizeof(data.records[0]));
        memcpy(data.header, "G3S3\1\0\0\0", sizeof(data.header));
        return 1;
    }
    if (bytes == SAVE_FILE_BYTES && memcmp(data.header, "G3S3\1\0\0\0", sizeof(data.header)) == 0)
        return 1;
    memset(&data, 0, sizeof(data));
    memcpy(data.header, "G3S3\1\0\0\0", sizeof(data.header));
    return bytes <= 0 ? bytes : -2;
}

sint32 SaveSlots::Save()
{
    return xport_save(&data, sizeof(data));
}

SaveRecord *SaveSlots::Record(uint32 slot)
{
    return &data.records[slot];
}

sint32 SaveSlots::Validate(uint32 slot)
{
    const SaveRecord &record = *Record(slot);
    if (record.present == 0)
        return 0;
    return record.Valid() ? 1 : -2;
}

sint32 SaveSlots::Write(uint32 selected, const SaveRecord &record)
{
    if (selected >= SAVE_SLOT_COUNT)
        return -2;
    sint32 result = this->Load();
    if (result < 0)
        return result;
    *this->Record(selected) = record;
    return this->Save();
}

sint32 SaveSlots::Read(uint32 selected, SaveRecord &record)
{
    if (selected >= SAVE_SLOT_COUNT)
        return -2;
    sint32 result = this->Load();
    if (result <= 0)
        return result;
    record = *this->Record(selected);
    return this->Validate(selected);
}
