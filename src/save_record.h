#ifndef SAVE_RECORD_H
#define SAVE_RECORD_H

#include <stddef.h>

#include "xport.h"

struct SavePayload
{
    uint32 elapsed;
    uint32 sel;
    uint32 level;
    uint32 seen_sequences;
    uint32 lives;
    uint16 health_cur;
    uint16 health_maximum;
    uint32 paw_coins;
    uint32 bonus_coins;
    uint32 remote_count;
    uint32 fifty_reward_claimed;
    uint32 level_completion_flags;
    uint32 effect_volume;
    uint32 music_volume;
    uint32 voice_volume;
    uint32 vibration_enabled;
    uint32 camera_tracking_enabled;
    uint32 named_flags[4];
    uint32 paw_coin_masks[14];
    uint32 bonus_coin_masks[14];
    uint32 level_marks[7];
    uint32 magic;

    uint32 ApplyOptions(uint32 guest_stack) const;
    uint32 Restore(uint32 mode, uint32 guest_stack) const;
    uint32 Capture();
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
typedef char SavePayloadProgressOffsetCheck[(offsetof(SavePayload, paw_coins) == 0x18) ? 1 : -1];
typedef char SavePayloadOptionsOffsetCheck[(offsetof(SavePayload, effect_volume) == 0x2c) ? 1 : -1];
typedef char SavePayloadNamedFlagsOffsetCheck[(offsetof(SavePayload, named_flags) == 0x40) ? 1 : -1];
typedef char SavePayloadPawMasksOffsetCheck[(offsetof(SavePayload, paw_coin_masks) == 0x50) ? 1 : -1];
typedef char SavePayloadBonusMasksOffsetCheck[(offsetof(SavePayload, bonus_coin_masks) == 0x88) ? 1 : -1];
typedef char SavePayloadMarksOffsetCheck[(offsetof(SavePayload, level_marks) == 0xc0) ? 1 : -1];
typedef char SavePayloadMagicOffsetCheck[(offsetof(SavePayload, magic) == 0xdc) ? 1 : -1];
typedef char SaveRecordPayloadOffsetCheck[(offsetof(SaveRecord, payload) == 4) ? 1 : -1];

#endif
