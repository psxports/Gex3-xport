#ifndef SAVE_RECORD_H
#define SAVE_RECORD_H

#include <stddef.h>

#include "xport.h"

struct SavePayload
{
    uint32 elapsed;
    uint32 selected;
    uint32 level;
    uint32 session_value;
    uint32 quantity;
    uint16 player_stat_a;
    uint16 player_stat_b;
    uint32 progress[5];
    uint32 options[5];
    uint32 counters[4];
    uint32 level_state_a[14];
    uint32 level_state_b[14];
    uint32 level_flags[7];
    uint32 magic;

    uint32 Capture(uint32 guest_stack);
    uint32 ApplyOptions(uint32 game, uint32 guest_stack) const;
    uint32 Restore(uint32 mode, uint32 guest_stack) const;
};

struct SaveRecord
{
    uint16 present;
    uint16 checksum;
    SavePayload payload;

    uint32 Checksum() const;
    bool Valid() const;
};

typedef char SavePayloadSizeCheck[(sizeof(SavePayload) == 0xe0) ? 1 : -1];
typedef char SaveRecordSizeCheck[(sizeof(SaveRecord) == 0xe4) ? 1 : -1];
typedef char SavePayloadProgressOffsetCheck[(offsetof(SavePayload, progress) == 0x18) ? 1 : -1];
typedef char SavePayloadOptionsOffsetCheck[(offsetof(SavePayload, options) == 0x2c) ? 1 : -1];
typedef char SavePayloadCountersOffsetCheck[(offsetof(SavePayload, counters) == 0x40) ? 1 : -1];
typedef char SavePayloadLevelAOffsetCheck[(offsetof(SavePayload, level_state_a) == 0x50) ? 1 : -1];
typedef char SavePayloadLevelBOffsetCheck[(offsetof(SavePayload, level_state_b) == 0x88) ? 1 : -1];
typedef char SavePayloadFlagsOffsetCheck[(offsetof(SavePayload, level_flags) == 0xc0) ? 1 : -1];
typedef char SavePayloadMagicOffsetCheck[(offsetof(SavePayload, magic) == 0xdc) ? 1 : -1];
typedef char SaveRecordPayloadOffsetCheck[(offsetof(SaveRecord, payload) == 4) ? 1 : -1];

#endif
