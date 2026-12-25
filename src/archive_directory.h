#ifndef G3_ARCHIVE_DIRECTORY_H
#define G3_ARCHIVE_DIRECTORY_H

#include "xport.h"

// borrowed until the memory pack releases this file
struct G3LoadedArchiveFile
{
    uint8 *data;
    uint32 bytes;
    uint32 address;
};

struct G3ArchiveFileView
{
    G3LoadedArchiveFile file;
    uint32 depth;

    void Clear();
    void InvalidateSpan(uint32 address, uint32 bytes);
};

struct G3ArchiveDirectoryEntry
{
    uint32 name_hash;
    uint32 file_bytes;
    uint32 packed_bytes;
    uint32 file_offset;
    uint32 checksum;
    uint32 unknown;
};

typedef char G3ArchiveEntrySize[sizeof(G3ArchiveDirectoryEntry) == 24 ? 1 : -1];

struct G3ArchiveDirectoryState
{
    uint32 count;
    uint32 sector_base;
    G3ArchiveDirectoryEntry entries[342];

    uint32 FileBytes(const uint8 *filename);
    uint32 FindFile(const uint8 *filename);

    void Initialize()
    {
        count = 0;
        sector_base = 0;
        G3ArchiveDirectoryEntry empty = {0};
        for (uint32 index = 0; index < 342; ++index)
        {
            entries[index] = empty;
        }
    }
};

extern G3ArchiveDirectoryState archive_directory;

#endif
