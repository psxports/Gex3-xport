#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"
#include "archive_directory.h"

G3ArchiveDirectoryState archive_directory;
#include "archive_queue.h"

G3ArchiveQueueState archive_queue;

void G3ArchiveFileView::Clear()
{
    G3LoadedArchiveFile empty = {0};
    file = empty;
    depth = 0;
}

void G3ArchiveFileView::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (file.bytes != 0 && bytes != 0 && (address - file.address < file.bytes || file.address - address < bytes))
        Clear();
}

uint32 G3ArchiveDirectoryState::FileBytes(const uint8 *filename)
{
    FUNCTION_MARKER(0x80064d38, "SLUS_008.06");
    uint32 index = this->FindFile(filename);
    uint32 count = this->count;
    if (index == count)
        return 0;
    return this->entries[index].file_bytes;
}

uint32 G3ArchiveNameHash80065448(const uint8 *filename)
{
    FUNCTION_MARKER(0x80065448, "SLUS_008.06");
    uint32 sum = 0;
    uint32 mixed = 0;
    uint32 index = 0;
    uint32 character = *filename;
    while (character != 0)
    {
        uint32 value = character;
        if (character - 0x61 < 0x1a)
            value &= 0xdf;
        uint32 product = value * index;
        sum += value;
        ++filename;
        ++index;
        character = *filename;
        mixed ^= product;
    }
    return (index << 24) | (sum << 12) | mixed;
}

uint32 G3ArchiveDirectoryState::FindFile(const uint8 *filename)
{
    FUNCTION_MARKER(0x800654ac, "SLUS_008.06");
    uint32 hash = G3ArchiveNameHash80065448(filename);
    uint32 low = 0;
    uint32 high = this->count;
    if ((sint32)high >= 0)
    {
        do
        {
            uint32 sum = low + high;
            uint32 middle = (sum >> 1) | (sum & 0x80000000);
            uint32 candidate = this->entries[middle].name_hash;
            if ((sint32)hash < (sint32)candidate)
                high = middle - 1;
            else
            {
                low = middle + 1;
                if ((sint32)candidate >= (sint32)hash)
                    return middle;
            }
        } while ((sint32)high >= (sint32)low);
    }
    uint32 path_bytes = 0;
    while (filename[path_bytes] != 0)
        ++path_bytes;
    ++path_bytes;
    {
#ifndef NDEBUG
    printf("CD ERROR: file %s not in bigfile\n", (const char *)filename);
#endif
    }
    return this->count;
}

uint32 G3FindArchiveFile800654AC(uint32 filename)
{
    uint32 name_bytes = 0;
    while (r_u8(filename + name_bytes) != 0)
        ++name_bytes;
    return archive_directory.FindFile((const uint8 *)psx_addr(filename, name_bytes + 1));
}

struct G3ArchiveAllocation
{
    G3LoadedArchiveFile file;
    uint32 capacity;
};

static G3ArchiveAllocation G3ReadArchiveFile(const uint8 *filename, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x40;
    while (voice_stream.phase != 0)
    {
        voice_stream.Update(frame);
    }
    uint32 index = archive_directory.FindFile(filename);
    uint32 file_bytes = archive_directory.entries[index].file_bytes;
    uint32 packed_bytes = archive_directory.entries[index].packed_bytes;
    uint32 sectors = (uint32)((sint32)(file_bytes + 0x7ff) >> 11);
    uint32 read_sectors;
    if (packed_bytes != 0)
    {
        ++sectors;
        read_sectors = (uint32)((sint32)(packed_bytes + 0x7ff) >> 11);
    }
    else
        read_sectors = sectors;
    uint32 allocated_bytes = sectors << 11;
    uint32 output = game_progress.mempack.Allocate(allocated_bytes);
#ifndef NDEBUG
    printf("Loading:%s\n", (const char *)filename);
#endif
    uint32 checksum = archive_directory.entries[index].checksum;
    uint32 file_offset = archive_directory.entries[index].file_offset;
    uint32 sector_offset = (uint32)((sint32)file_offset >> 11);
    uint8 *native_output = allocated_bytes != 0 ? (uint8 *)psx_addr(output, allocated_bytes) : 0;
    uint32 request = archive_queue.QueueRead(sector_offset, native_output, allocated_bytes, read_sectors, 1, checksum, packed_bytes);
    G3WaitArchiveRead8002C830(request, frame);
    file_bytes = archive_directory.entries[index].file_bytes;
    if ((sint32)file_bytes < (sint32)allocated_bytes)
        game_progress.mempack.Release(allocated_bytes - file_bytes);
    G3ArchiveAllocation allocation = {{native_output, file_bytes < allocated_bytes ? file_bytes : allocated_bytes, output}, allocated_bytes};
    return allocation;
}

G3LoadedArchiveFile G3LoadFileByNativeName(const uint8 *filename, uint32 guest_stack)
{
    return G3ReadArchiveFile(filename, guest_stack).file;
}

uint32 G3RelocateObjectOffsets(const uint8 *table, uint32 table_bytes, uint8 *object, uint32 object_bytes, uint32 data_offset, uint32 data, uint32 base)
{
    FUNCTION_MARKER(0x800351ec, "SLUS_008.06");
    uint32 cursor = 0;
    if (cursor < table_bytes)
    {
        do
        {
            const uint8 *word = table + cursor;
            uint32 offset;
            memcpy(&offset, word, sizeof(offset));
            if ((sint32)offset < 0)
                offset += 3;
            uint32 aligned = (uint32)((sint32)offset >> 2) << 2;
            uint32 address = data + aligned;
            uint32 target_offset = data_offset + aligned;
            uint8 *target = object != 0 && target_offset <= object_bytes && object_bytes - target_offset >= 4
                ? object + target_offset : (uint8 *)psx_addr(address, 4);
            uint32 value;
            memcpy(&value, target, sizeof(value));
            cursor += 4;
            value += base;
            memcpy(target, &value, sizeof(value));
        } while (cursor < table_bytes);
    }
    return 0;
}

static G3LoadedArchiveFile G3FinishLoadObject(uint8 *object, uint32 allocation_bytes, const G3LoadedArchiveFile &source_file)
{
    uint32 file = source_file.address;
    uint32 count;
    memcpy(&count, object, sizeof(count));
    uint32 rounded = count + 0x200;
    if ((sint32)rounded < 0)
        rounded = count + 0x3ff;
    uint32 sectors = (uint32)((sint32)rounded >> 9);
    uint32 words = sectors << 9;
    uint32 bytes = sectors << 11;
    uint32 table_address = file + 4;
    uint32 table_end = table_address + (count << 2);
    uint32 table_bytes = table_address < table_end ? table_end - table_address : 0;
    const uint8 *table = table_bytes == 0 ? 0 : object != 0 && allocation_bytes >= 4 && table_bytes <= allocation_bytes - 4
        ? object + 4 : (const uint8 *)psx_addr(table_address, table_bytes);
    G3RelocateObjectOffsets(table, table_bytes, object, allocation_bytes, bytes, file + bytes, file);
    uint32 size = game_progress.mempack.last_allocation_size;
    uint32 end = file + (((uint32)((sint32)size >> 2) - words) << 2);
    if (file < end)
    {
        uint32 copy_bytes = end - file;
        bool within_object = object != 0 && copy_bytes <= allocation_bytes && bytes <= allocation_bytes && copy_bytes <= allocation_bytes - bytes;
        uint8 *destination = within_object ? object : (uint8 *)psx_addr(file, copy_bytes);
        const uint8 *source = within_object ? object + bytes : (const uint8 *)psx_addr(file + bytes, copy_bytes);
        memmove(destination, source, copy_bytes);
    }
    game_progress.mempack.Release(words << 2);
    uint32 payload_bytes = bytes <= source_file.bytes ? source_file.bytes - bytes : 0;
    G3LoadedArchiveFile payload = {object, payload_bytes, file};
    return payload;
}



G3LoadedArchiveFile G3LoadObjectByNativeName(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002c760, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    G3ArchiveAllocation allocation = G3ReadArchiveFile(filename, frame);
    // compaction uses the sector padding before the next memory pack allocation
    uint32 allocation_bytes = game_progress.mempack.last_allocation_size;
    uint32 mapped_bytes = allocation_bytes >= 4 ? allocation_bytes : 4;
    uint8 *object = mapped_bytes <= allocation.capacity ? allocation.file.data
        : (uint8 *)psx_addr(allocation.file.address, mapped_bytes);
    return G3FinishLoadObject(object, allocation_bytes, allocation.file);
}

static char g3_bigfile_path[260];

uint32 G3ArchiveQueueState::ClearPending(void)
{
    FUNCTION_MARKER(0x80064de8, "SLUS_008.06");
    uint32 pending = this->receive_pending;
    if (pending != 0)
        this->receive_pending = 0;
    return pending;
}

static bool G3ReadBigfileRequest(G3ArchiveRequest *request)
{
    uint64 offset = (uint64)request->sector_offset * 0x800;
    uint64 bytes = (uint64)request->sectors * 0x800;
    if (g3_bigfile_path[0] == 0 || offset > LONG_MAX || bytes > 0xffffffff)
    {
        {
#ifndef NDEBUG
        fprintf(stderr, "BIGFILE read has an invalid path or range\n");
#endif
        }
        return false;
    }
    FILE *file = xport_fopen(g3_bigfile_path, "rb");
    if (file == 0)
    {
        {
#ifndef NDEBUG
        fprintf(stderr, "BIGFILE open failed: %s\n", g3_bigfile_path);
#endif
        }
        return false;
    }
    long length = -1;
    bool valid = fseek(file, 0, SEEK_END) == 0;
    if (valid)
        length = ftell(file);
    valid = valid && length >= 0 && offset <= (uint64)length && bytes <= (uint64)length - offset;
    if (valid)
        valid = fseek(file, (long)offset, SEEK_SET) == 0;
    size_t received = 0;
    if (valid && bytes != 0)
    {
        if (request->input != 0 && bytes <= request->input_capacity)
            received = xport_fread(request->input, 1, (size_t)bytes, file);
        valid = received == (size_t)bytes;
#if !defined(XPORT_XCRT)
        valid = valid && ferror(file) == 0;
#endif
    }
    if (fclose(file) != 0)
        valid = false;
    if (!valid)
        {
#ifndef NDEBUG
        fprintf(stderr, "BIGFILE seek/range/read failed: %s, sector %u, sectors %u, received %u\n", g3_bigfile_path, request->sector_offset, request->sectors, (uint32)received);
#endif
        }
    return valid;
}

uint32 G3ArchiveQueueState::QueueRead(uint32 sector_offset, uint8 *output, uint32 capacity, uint32 sectors, uint32 checksum_mode, uint32 expected_checksum, uint32 packed_bytes)
{
    FUNCTION_MARKER(0x800652c8, "SLUS_008.06");
    uint32 index = this->producer_index;
    G3ArchiveRequest *request = &this->requests[index];
    while (request->status != 0)
    {
        this->Pump();
    }
    request->sectors = sectors;
    // packed input occupies the final sectors of the output allocation
    uint32 input_bytes = sectors << 11;
    request->input = output != 0 && input_bytes <= capacity ? output + (capacity - input_bytes) : 0;
    request->input_capacity = input_bytes;
    request->output = output;
    request->output_capacity = capacity;
    request->sector_offset = sector_offset;
    request->status = 1;
    request->checksum_mode = checksum_mode;
    request->expected_checksum = expected_checksum;
    request->packed_bytes = packed_bytes;
    index = this->producer_index;
    this->producer_index = (index + 1) & 3;
    this->Pump();
    return index;
}

uint32 G3ArchiveQueueState::QueueRawSectors(uint32 sector_offset, uint8 *input, uint32 capacity, uint32 sectors)
{
    uint32 index = this->producer_index;
    G3ArchiveRequest *request = &this->requests[index];
    while (request->status != 0)
    {
        this->Pump();
    }
    request->sectors = sectors;
    request->input = input;
    request->input_capacity = capacity;
    request->output = 0;
    request->output_capacity = 0;
    request->sector_offset = sector_offset;
    request->status = 1;
    request->checksum_mode = 0;
    request->expected_checksum = 0;
    request->packed_bytes = 0;
    this->producer_index = (index + 1) & 3;
    this->Pump();
    return index;
}

void G3BigfileInitialize80064900(const char *filename)
{
    FUNCTION_MARKER(0x80064900, "SLUS_008.06");
    g3_bigfile_path[0] = 0;
    char path[260] = "DATA/";
    uint32 input = filename[0] == '\\' ? 1 : 0;
    uint32 output = 5;
    for (;; ++input)
    {
        uint32 value = (uint8)filename[input];
        if (value == 0 || value == ';')
            break;
        if (output + 1 >= sizeof(path))
            {
#ifndef NDEBUG
        printf("BIGFILE path is too long\n");
#endif
        return;
    }
        path[output++] = value == '\\' ? '/' : (char)value;
    }
    path[output] = 0;
    size_t file_bytes = 0;
    if (!xport_file_size(path, &file_bytes))
        {
#ifndef NDEBUG
        printf("CD ERROR: bigfile '%s' not found\n", path);
#endif
        return;
    }
    if (file_bytes < 0x2000)
        {
#ifndef NDEBUG
        printf("BIGFILE directory is truncated: %s\n", path);
#endif
        return;
    }
    memcpy(g3_bigfile_path, path, output + 1);
    archive_queue.receive_pending = 0;
    // Archive offsets are relative to the extracted file
    archive_directory.sector_base = 0;
    for (uint32 index = 0; index < 4; ++index)
        archive_queue.requests[index].status = 0;
    archive_queue.current = &archive_queue.requests[0];
    archive_queue.consumer_index = 0;
    archive_queue.producer_index = 0;
    game_progress.mempack.Push();
    game_progress.mempack.Allocate(0x2000);
    uint8 buffer[0x2000];
    uint32 queued = archive_queue.QueueRawSectors(0, buffer, sizeof(buffer), 4);
    while (archive_queue.requests[queued].status != 0)
    {
        archive_queue.Pump();
    }
    game_progress.mempack.Pop();
    uint32 entries;
    memcpy(&entries, buffer, sizeof(entries));
    if (entries > (0x2000 - 4) / 24)
        {
#ifndef NDEBUG
        printf("BIGFILE directory count exceeds its read buffer\n");
#endif
        return;
    }
    archive_directory.count = entries;
    memcpy(archive_directory.entries, buffer + 4, entries * sizeof(G3ArchiveDirectoryEntry));
}

uint32 G3ArchiveQueueState::ChecksumSectors(uint32 mode, uint32 sectors)
{
    FUNCTION_MARKER(0x80064ea8, "SLUS_008.06");
    uint32 count;
    uint32 stride;
    if (mode == 1)
    {
        count = sectors << 9;
        stride = 4;
    }
    else if (mode == 2)
    {
        count = sectors;
        stride = 0x800;
    }
    else
        return 2;
    if ((sint32)count <= 0)
        return 2;
    uint32 index = 0;
    do
    {
        ++index;
        uint32 cursor = this->checksum_cursor;
        uint32 sum = this->checksum;
        uint32 capacity = current->input_capacity;
        if (cursor > capacity || capacity - cursor < 4)
        {
            current->status = 4;
            return 2;
        }
        uint32 word;
        memcpy(&word, current->input + cursor, sizeof(word));
        this->checksum_cursor = cursor + stride;
        this->checksum = sum + word;
    } while ((sint32)index < (sint32)count);
    return 0;
}

enum ArchiveBarrierStatus
{
    BarrierQueued = 5,
    BarrierActive = 6
};

uint32 G3ArchiveQueueState::QueueBarrier()
{
    uint32 index = producer_index;
    while (requests[index].status != 0)
    {
        Pump();
    }
    requests[index].status = BarrierQueued;
    producer_index = (index + 1) & 3;
    Pump();
    return index;
}

void G3ArchiveQueueState::CompleteRequest()
{
    current->input = 0;
    current->input_capacity = 0;
    current->output = 0;
    current->output_capacity = 0;
    current->status = 0;
    consumer_index = (consumer_index + 1) & 3;
    current = &requests[consumer_index];
}

uint32 G3ArchiveQueueState::Pump(void)
{
    FUNCTION_MARKER(0x80064f44, "SLUS_008.06");
    G3ArchiveRequest *request = this->current;
    // start and finish on separate pumps to retain the loading frame
    if (request->status == BarrierQueued)
    {
        request->status = BarrierActive;
        return 0;
    }
    if (request->status == BarrierActive)
    {
        CompleteRequest();
        request = current;
    }
    else if (request->status == 3)
    {
        uint32 total = request->sectors;
        if (this->received_sectors != total)
            return 0;
        uint32 sectors = this->receive_sectors;
        if (sectors != 0)
        {
            this->receive_sectors = 0;
            if (request->checksum_mode != 0)
                this->ChecksumSectors(request->checksum_mode, sectors);
            if (request->status != 4 && request->packed_bytes != 0)
            {
                uint32 pending = this->unpack_pending;
                uint32 limit = this->unpack_remaining;
                uint32 bytes = (sectors << 11) + pending;
                if ((sint32)limit < (sint32)bytes)
                    bytes = limit;
                uint32 residue = this->UnpackStream(bytes, 4);
                limit = this->unpack_remaining;
                this->unpack_pending = residue;
                this->unpack_remaining = limit + residue - bytes;
            }
        }
        uint32 pending = this->unpack_pending;
        if (request->status != 4 && pending != 0)
            this->unpack_pending = this->UnpackStream(pending, 1);
        bool checksum_ok = true;
        if (request->checksum_mode != 0)
        {
            uint32 sum = this->checksum;
            checksum_ok = sum == request->expected_checksum;
        }
        if (!checksum_ok)
        {
#ifndef NDEBUG
            printf("CD ERROR: checksum error\n");
#endif
            request->status = 4;
        }
        if (request->status != 4)
        {
            CompleteRequest();
            request = this->current;
        }
    }
    else if (request->status == 1)
    {
        request->status = 3;
        this->received_sectors = 0;
        uint32 sectors = request->sectors;
        if (request->packed_bytes != 0)
        {
            this->unpack_input = 0;
            this->unpack_bits = 0;
            this->unpack_pending = 0;
            this->unpack_output = 0;
            uint32 bytes = request->packed_bytes;
            this->unpack_remaining = bytes;
        }
        this->checksum = 0;
        this->checksum_cursor = 0;
        sectors = request->sectors;
        this->receive_sectors = sectors;
        this->receive_pending = 1;
        this->ClearPending();
        // publish sectors only after the complete file range arrives
        if (G3ReadBigfileRequest(request))
            this->received_sectors = request->sectors;
        else
            request->status = 4;
    }
    if (request->status == 4)
    {
        {
#ifndef NDEBUG
        printf("CD ERROR: seek/read/checksum error\n");
#endif
        }
        request->status = 1;
        return 1;
    }
    return request->status == 3 ? 0 : 0x800b0000;
}

uint32 G3ArchiveQueueState::UnpackStream(uint32 bytes, uint32 margin)
{
    FUNCTION_MARKER(0x80065554, "SLUS_008.06");
    uint32 input = this->unpack_input;
    uint32 output = this->unpack_output;
    uint32 bits = this->unpack_bits;
    uint32 flags = this->unpack_flags;
    const uint8 *src = current->input;
    uint8 *dst = current->output;
    uint32 capacity = current->input_capacity;
    uint32 output_capacity = current->output_capacity;
    if (input > capacity || bytes > capacity - input || src == 0 || dst == 0)
    {
        current->status = 4;
        return 0;
    }
    uint32 end = input + bytes;
    while (input <= end && end - input >= margin)
    {
        if (bits == 0)
        {
            if (capacity - input < 2)
            {
                current->status = 4;
                return 0;
            }
            flags = (uint32)src[input] | ((uint32)src[input + 1] << 8);
            input += 2;
            bits = 16;
        }
        if ((flags & 1) != 0)
        {
            if (capacity - input < 2)
            {
                current->status = 4;
                return 0;
            }
            uint32 header = src[input++];
            uint32 distance = ((header & 0xf0) << 4) + src[input++];
            uint32 copies = (header & 0x0f) + 1;
            if (distance > output || output > output_capacity || copies > output_capacity - output)
            {
                current->status = 4;
                return 0;
            }
            uint32 source = output - distance;
            // overlapping back references consume the bytes just written
            do
            {
                dst[output++] = dst[source++];
                --copies;
            } while (copies != 0);
        }
        else
        {
            if (input == capacity || output >= output_capacity)
            {
                current->status = 4;
                return 0;
            }
            dst[output++] = src[input++];
        }
        flags >>= 1;
        --bits;
    }
    uint32 residue = end - input;
    this->unpack_input = input;
    this->unpack_output = output;
    this->unpack_bits = bits;
    this->unpack_flags = flags;
    if ((sint32)residue < 0)
        return 0;
    return residue;
}

uint32 G3ArchiveQueueState::RequestStatus(uint32 request)
{
    FUNCTION_MARKER(0x80065650, "SLUS_008.06");
    return this->requests[request].status;
}

uint32 G3ArchiveQueueState::QueueFileSectors(const uint8 *filename, uint32 sector, uint8 *destination, uint32 mode)
{
    FUNCTION_MARKER(0x800653cc, "SLUS_008.06");
    uint32 index = archive_directory.FindFile(filename);
    sint32 offset = (sint32)archive_directory.entries[index].file_offset;
    uint32 start = (uint32)(offset >> 11) + sector;
    return this->QueueRawSectors(start, destination, mode == 5 ? 0x2800 : 0x2000, mode);
}
