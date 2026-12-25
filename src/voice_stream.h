#ifndef G3_VOICE_STREAM_H
#define G3_VOICE_STREAM_H

#include "xport.h"

struct G3VoiceQueueEntry
{
    sint32 next;
    uint16 key;
    uint16 mode;
};

struct G3VoiceAttributes
{
    uint32 voices;
    uint32 mask;
    uint16 left;
    uint16 right;
    uint16 pitch;
    uint32 start;
    uint32 attack_mode;
    uint32 sustain_mode;
    uint32 release_mode;
    uint16 attack;
    uint16 decay;
    uint16 sustain;
    uint16 release;
    uint16 level;
    uint16 adsr_1;
    uint16 adsr_2;
};

struct G3VoiceStreamState
{
    G3VoiceAttributes attributes;
    uint8 pause_count;
    uint8 pause_pending;
    uint8 active;
    uint8 mode;
    uint32 phase;
    uint32 debug_row;
    uint32 debug_line;
    uint32 selected_entry_index;
    uint16 rows[1148];
    uint32 voice_mask;
    uint32 current_key;
    uint32 previous_key;
    uint8 buffer[0x2800];
    G3VoiceQueueEntry queue[8];
    sint32 free_head;
    sint32 pending_head;
    uint32 queue_count;
    uint16 default_key;
    uint16 default_divisor;
    uint16 override_values[3];
    uint16 selected_key;
    uint16 selected_voice;
    uint32 archive_request_index;
    uint32 reset_value;
    uint32 first_sector;
    uint32 started_field;
    uint32 next_sector;
    uint32 transfer_bank;
    uint32 next_transfer_field;
    uint32 reads_remaining;
    uint32 next_read_field;

    uint32 ApplyVoiceAttributes();
    uint32 SetVoiceMask(uint32 request);
    uint32 Request(uint32 key, uint32 enabled, uint32 guest_stack);
    uint32 CanPlayMode(uint32 mode);
    uint32 CanPlay();
    uint32 StopVoices();
    uint32 RequestPause();
    uint32 Resume();
    void SetDefault(uint32 first, uint32 second);
    uint32 ClearDefault();

    uint32 QueueRequest(uint32 key, uint32 mode, uint32 guest_stack);
    uint32 StartEntry(uint32 key, uint32 index, uint32 guest_stack);
    uint32 SelectEntry(uint32 key, uint32 index, uint32 guest_stack);
    uint32 TakeRequest(uint32 key_output, uint32 mode_output, uint32 guest_stack);
    uint32 RequestRandom(uint32 key, uint32 divisor, uint32 guest_stack);
    uint32 ClearPauseCount();
    uint32 InitializePlayback();
    uint32 ResetPlayback();

    uint32 Update(uint32 guest_stack);
    uint32 StartTransferPlayback(uint32 guest_stack);

    void InitializeLevelVoices(uint32 game);
    uint32 UpdateAmbientVoices(uint32 game, uint32 guest_stack);

    void InitializeRows();
    uint32 RowOffset(uint32 key) const;

    void ResetQueue()
    {
        free_head = -1;
        pending_head = -1;
        queue_count = 0;
        for (sint32 index = 0; index < 8; ++index)
        {
            queue[index].next = free_head;
            free_head = index;
        }
    }

    void Initialize()
    {
        attributes.voices = 0;
        attributes.mask = 0;
        attributes.left = 0;
        attributes.right = 0;
        attributes.pitch = 0;
        attributes.start = 0;
        attributes.attack_mode = 0;
        attributes.sustain_mode = 0;
        attributes.release_mode = 0;
        attributes.attack = 0;
        attributes.decay = 0;
        attributes.sustain = 0;
        attributes.release = 0;
        attributes.level = 0;
        attributes.adsr_1 = 0;
        attributes.adsr_2 = 0;
        pause_count = 0;
        pause_pending = 0;
        active = 0;
        mode = 0;
        phase = 0;
        debug_row = 0;
        debug_line = 0;
        selected_entry_index = 0;
        InitializeRows();
        voice_mask = 0;
        current_key = 0;
        previous_key = 0;
        for (uint32 index = 0; index < sizeof(buffer); ++index)
            buffer[index] = 0;
        free_head = -1;
        pending_head = -1;
        queue_count = 0;
        for (uint32 index = 0; index < 8; ++index)
        {
            queue[index].next = -1;
            queue[index].key = 0;
            queue[index].mode = 0;
        }
        default_key = 0;
        default_divisor = 0;
        for (uint32 index = 0; index < 3; ++index)
            override_values[index] = 0;
        selected_key = 0;
        selected_voice = 0;
        archive_request_index = 0;
        reset_value = 0;
        first_sector = 0;
        started_field = 0;
        next_sector = 0;
        transfer_bank = 0;
        next_transfer_field = 0;
        reads_remaining = 0;
        next_read_field = 0;
    }
};

extern G3VoiceStreamState voice_stream;

#endif
