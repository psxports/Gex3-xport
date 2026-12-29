#ifndef ARCHIVE_DIRECTORY_H
#define ARCHIVE_DIRECTORY_H

#include "xport.h"

// borrowed until the owning allocation is released
struct LoadedArchiveFile
{
    uint8 *data;
    uint32 bytes;
    uint32 address;

    uint32 RelocateObjectOffsets(uint32 count, uint32 data_offset);
    static uint32 LoadLevelTextures(const uint8 *filename, uint32 guest_stack);
    uint32 UploadTim(uint32 bank, uint32 pal_x, uint32 pal_y) const;
    uint32 UploadLoadingImage(uint32 x, uint32 y, uint32 width, uint32 height) const;
};

struct OwnedArchiveFile
{
    LoadedArchiveFile file;
    uint32 capacity;

    OwnedArchiveFile();
    ~OwnedArchiveFile();
    void ReadSectors(const uint8 *filename, uint32 guest_stack);
    void ReadFile(const uint8 *filename, uint32 guest_stack);
    void ReleasePadding() const;
    void Take(OwnedArchiveFile &source);
    void Clear();

private:
    OwnedArchiveFile(const OwnedArchiveFile &);
    OwnedArchiveFile &operator=(const OwnedArchiveFile &);
};

struct ObjectArchive : private OwnedArchiveFile
{
    using OwnedArchiveFile::file;
    uint32 depth;

    ObjectArchive() : depth(0)
    {
    }

    void LoadObject(const uint8 *filename, uint32 guest_stack);

    void Clear();
    void Detach();
    void InvalidateSpan(uint32 address, uint32 bytes);
};

struct ArchiveDirectoryEntry
{
    uint32 name_hash;
    uint32 file_bytes;
    uint32 packed_bytes;
    uint32 file_offset;
    uint32 checksum;
    uint32 unknown;
};

typedef char ArchiveEntrySize[sizeof(ArchiveDirectoryEntry) == 24 ? 1 : -1];

struct ArchiveDirectoryState
{
    uint32 count;
    uint32 sector_base;
    ArchiveDirectoryEntry entries[342];
    char bigfile_path[260];

    void LoadDirectory(const char *filename);
    uint32 FileBytes(const uint8 *filename);

    uint32 FileSector(const uint8 *filename);
    static uint32 HashName(const uint8 *filename);
    uint32 FindFile(const uint8 *filename);

    void Initialize()
    {
        count = 0;
        sector_base = 0;
        ArchiveDirectoryEntry empty = {0};
        for (uint32 index = 0; index < 342; ++index)
        {
            entries[index] = empty;
        }
    }
};

extern ArchiveDirectoryState archive_directory;

#endif
