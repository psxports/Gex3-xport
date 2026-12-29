#ifndef ARCHIVE_QUEUE_H
#define ARCHIVE_QUEUE_H

#include "xport.h"

struct ArchiveRequest
{
    uint8 *input;
    uint32 input_capacity;
    uint8 *output;
    uint32 output_capacity;
    uint32 sector_offset;
    uint32 sectors;
    uint32 status;
    uint32 expected_checksum;
    uint32 checksum_mode;
    uint32 packed_bytes;

    bool ReadBigfile() const;
};

struct ArchiveQueueState
{
    ArchiveRequest requests[4];
    ArchiveRequest *current;
    uint32 consumer_idx;
    uint32 producer_idx;
    uint32 checksum;
    uint32 checksum_cursor;
    uint32 receive_pending;
    uint32 receive_sectors;
    uint32 received_sectors;
    uint32 unpack_input;
    uint32 unpack_output;
    uint32 unpack_bits;
    uint32 unpack_flags;
    uint32 unpack_pending;
    uint32 unpack_remaining;

    uint32 ReinitializeFileIo();
    uint32 ClearPending();
    uint32 QueueRawSectors(uint32 sector_offset, uint8 *input, uint32 capacity, uint32 sectors);
    uint32 QueueBarrier();
    void CompleteRequest();
    uint32 ChecksumSectors(uint32 mode, uint32 sectors);
    uint32 Pump();
    uint32 QueueRead(uint32 sector_offset, uint8 *output, uint32 capacity, uint32 sectors, uint32 checksum_mode, uint32 expected_checksum, uint32 packed_bytes);
    uint32 QueueFileSectors(const uint8 *filename, uint32 sector, uint8 *destination, uint32 mode);
    uint32 UnpackStream(uint32 bytes, uint32 margin);
    uint32 RequestStatus(uint32 request);

    void Initialize()
    {
        current = &requests[0];
        for (uint32 index = 0; index < 4; ++index)
        {
            requests[index].input = 0;
            requests[index].input_capacity = 0;
            requests[index].output = 0;
            requests[index].output_capacity = 0;
            requests[index].sector_offset = 0;
            requests[index].sectors = 0;
            requests[index].status = 0;
            requests[index].expected_checksum = 0;
            requests[index].checksum_mode = 0;
            requests[index].packed_bytes = 0;
        }
        consumer_idx = 0;
        producer_idx = 0;
        checksum = 0;
        checksum_cursor = 0;
        receive_pending = 0;
        receive_sectors = 0;
        received_sectors = 0;
        unpack_input = 0;
        unpack_output = 0;
        unpack_bits = 0;
        unpack_flags = 0;
        unpack_pending = 0;
        unpack_remaining = 0;
    }
};

extern ArchiveQueueState archive_queue;

#endif
