#ifndef SAVE_SLOTS_H
#define SAVE_SLOTS_H

#include "save_record.h"

enum
{
    SAVE_SLOT_BYTES = 0xe4,
    SAVE_SLOT_COUNT = 3,
    SAVE_FILE_BYTES = 8 + SAVE_SLOT_BYTES * SAVE_SLOT_COUNT
};

struct SaveFile
{
    uint8 header[8];
    SaveRecord records[SAVE_SLOT_COUNT];
};

typedef char SaveFileSizeCheck[(sizeof(SaveFile) == SAVE_FILE_BYTES) ? 1 : -1];
typedef char SaveFileRecordOffsetCheck[(offsetof(SaveFile, records) == 8) ? 1 : -1];

class SaveSlots
{
    SaveFile data;

public:
    sint32 Load();
    sint32 Save();
    SaveRecord *Record(uint32 slot);
    sint32 Validate(uint32 slot);
    sint32 Write(uint32 sel, const SaveRecord &rec);
    sint32 Read(uint32 sel, SaveRecord &rec);
};

#endif
