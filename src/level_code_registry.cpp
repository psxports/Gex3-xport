#include "xport.h"
#include "psx.h"
#include "level_code_registry.h"
#include "game_functions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>



struct LevelResourceRecord
{
    uint32 code_offset;
    uint32 code_bytes;
    uint32 relocation_bytes;
    uint32 identity_id;
};

struct LevelResource
{
    uint32 archive_entry;
    uint32 first_record;
    uint32 record_count;
};

static const LevelResourceRecord level_resource_records[290] =
{
    {216, 1401, 80, 72},
    {1620, 1041, 76, 79},
    {2664, 3948, 104, 45},
    {6612, 1560, 80, 28},
    {8172, 35850, 4080, 39},
    {44024, 1349, 128, 16},
    {45376, 32452, 2692, 65},
    {77828, 3636, 140, 13},
    {456, 2841, 464, 67},
    {3300, 3948, 104, 45},
    {7248, 1824, 104, 69},
    {9072, 1280, 40, 54},
    {10352, 1768, 80, 44},
    {12120, 1401, 80, 72},
    {13524, 2884, 164, 1},
    {16408, 2140, 152, 76},
    {18548, 35481, 4372, 33},
    {54032, 4420, 224, 78},
    {58452, 1736, 80, 52},
    {60188, 3049, 84, 2},
    {63240, 320, 28, 20},
    {63560, 3478, 172, 30},
    {67040, 4556, 548, 49},
    {71596, 2352, 280, 18},
    {73948, 1480, 92, 57},
    {75428, 708, 68, 40},
    {360, 3948, 104, 45},
    {4308, 1768, 80, 44},
    {6076, 1041, 76, 79},
    {7120, 1824, 104, 69},
    {8944, 941, 76, 36},
    {9888, 1736, 80, 52},
    {11624, 1401, 80, 72},
    {13028, 1156, 40, 64},
    {14184, 3049, 84, 2},
    {17236, 6225, 232, 27},
    {23464, 1349, 128, 16},
    {24816, 35481, 4372, 33},
    {60300, 4556, 548, 49},
    {64856, 1480, 92, 57},
    {144, 1401, 80, 72},
    {1548, 3948, 104, 45},
    {5496, 1480, 92, 57},
    {6976, 2073, 400, 21},
    {9052, 5284, 212, 3},
    {72, 1300, 84, 66},
    {1372, 1856, 168, 42},
    {288, 3948, 104, 45},
    {4236, 1560, 80, 28},
    {5796, 35481, 4372, 33},
    {41280, 1140, 44, 23},
    {42420, 1401, 80, 72},
    {43824, 1444, 68, 53},
    {45268, 2073, 400, 21},
    {47344, 2884, 164, 1},
    {50228, 2968, 164, 8},
    {53196, 1480, 92, 57},
    {54676, 2888, 172, 56},
    {192, 1401, 80, 72},
    {1596, 2805, 180, 0},
    {4404, 1768, 80, 44},
    {6172, 1280, 40, 54},
    {7452, 1480, 92, 57},
    {8932, 1849, 108, 63},
    {10784, 336, 32, 35},
    {360, 1768, 80, 44},
    {2128, 1824, 104, 69},
    {3952, 2604, 128, 46},
    {6556, 3948, 104, 45},
    {10504, 1736, 80, 52},
    {12240, 4541, 908, 58},
    {16784, 35481, 4372, 33},
    {52268, 1401, 80, 72},
    {53672, 2073, 400, 21},
    {55748, 4948, 256, 77},
    {60696, 2352, 280, 18},
    {63048, 7648, 424, 38},
    {70696, 1480, 92, 57},
    {72176, 5568, 572, 47},
    {168, 1401, 80, 72},
    {1572, 35481, 4372, 33},
    {37056, 2073, 400, 21},
    {39132, 3478, 172, 30},
    {42612, 2572, 148, 24},
    {45184, 7036, 388, 17},
    {480, 3948, 104, 45},
    {4428, 2805, 180, 0},
    {7236, 1768, 80, 44},
    {9004, 1736, 80, 52},
    {10740, 5568, 572, 47},
    {16308, 1401, 80, 72},
    {17712, 2236, 84, 37},
    {19948, 2073, 400, 21},
    {22024, 4948, 256, 77},
    {26972, 7648, 424, 38},
    {34620, 1048, 60, 31},
    {35668, 35481, 4372, 33},
    {71152, 5265, 412, 11},
    {76420, 3478, 172, 30},
    {79900, 1909, 108, 74},
    {81812, 2572, 148, 24},
    {84384, 32452, 2692, 65},
    {116836, 348, 24, 34},
    {117184, 1480, 92, 57},
    {144, 1401, 80, 72},
    {1548, 1849, 108, 63},
    {3400, 1736, 80, 52},
    {5136, 2420, 100, 22},
    {7556, 2884, 164, 1},
    {168, 1401, 80, 72},
    {1572, 3948, 104, 45},
    {5520, 1041, 76, 79},
    {6564, 2073, 400, 21},
    {8640, 6225, 232, 27},
    {14868, 35481, 4372, 33},
    {408, 1608, 88, 43},
    {2016, 3948, 104, 45},
    {5964, 1824, 104, 69},
    {7788, 35481, 4372, 33},
    {43272, 2733, 144, 70},
    {46008, 1401, 80, 72},
    {47412, 1308, 156, 71},
    {48720, 2884, 164, 1},
    {51604, 1980, 156, 15},
    {53584, 3478, 172, 30},
    {57064, 3781, 248, 51},
    {60848, 5265, 412, 11},
    {66116, 2572, 148, 24},
    {68688, 7036, 388, 17},
    {75724, 348, 24, 34},
    {76072, 1480, 92, 57},
    {288, 3948, 104, 45},
    {4236, 1140, 44, 23},
    {5376, 7648, 424, 38},
    {13024, 3478, 172, 30},
    {16504, 1401, 80, 72},
    {17908, 2073, 400, 21},
    {19984, 32452, 2692, 65},
    {52436, 1736, 80, 52},
    {54172, 2420, 100, 22},
    {56592, 1480, 92, 57},
    {58072, 320, 28, 20},
    {336, 3948, 104, 45},
    {4284, 1560, 80, 28},
    {5844, 1480, 92, 57},
    {7324, 2281, 228, 75},
    {9608, 4948, 256, 77},
    {14556, 3601, 240, 6},
    {18160, 1308, 156, 71},
    {19468, 1733, 152, 32},
    {21204, 1401, 80, 72},
    {22608, 3478, 172, 30},
    {26088, 35481, 4372, 33},
    {61572, 2884, 164, 1},
    {64456, 3580, 328, 81},
    {216, 1401, 80, 72},
    {1620, 1480, 92, 57},
    {3100, 1849, 108, 63},
    {4952, 336, 32, 35},
    {5288, 1736, 80, 52},
    {7024, 5145, 372, 55},
    {12172, 4948, 256, 77},
    {17120, 3478, 172, 30},
    {144, 1401, 80, 72},
    {1548, 3948, 104, 45},
    {5496, 7712, 280, 5},
    {13208, 3478, 172, 30},
    {16688, 2073, 400, 21},
    {360, 1401, 80, 72},
    {1764, 1280, 40, 54},
    {3044, 1768, 80, 44},
    {4812, 1560, 80, 28},
    {6372, 1824, 104, 69},
    {8196, 3478, 172, 30},
    {11676, 3212, 164, 14},
    {14888, 35481, 4372, 33},
    {50372, 3672, 164, 7},
    {54044, 3049, 84, 2},
    {57096, 1444, 80, 60},
    {58540, 5265, 412, 11},
    {63808, 2968, 164, 8},
    {66776, 2352, 280, 18},
    {432, 2281, 228, 75},
    {2716, 3948, 104, 45},
    {6664, 1824, 104, 69},
    {8488, 2720, 180, 59},
    {11208, 1608, 88, 43},
    {12816, 7712, 280, 5},
    {20528, 7648, 424, 38},
    {28176, 3478, 172, 30},
    {31656, 1401, 80, 72},
    {33060, 3916, 192, 10},
    {36976, 2420, 100, 22},
    {39396, 1093, 72, 12},
    {40492, 1444, 80, 60},
    {41936, 35481, 4372, 33},
    {77420, 2968, 164, 8},
    {80388, 3661, 212, 61},
    {84052, 1480, 92, 57},
    {72, 1401, 80, 72},
    {1476, 32452, 2692, 65},
    {168, 1401, 80, 72},
    {1572, 1480, 92, 57},
    {3052, 3948, 104, 45},
    {7000, 2073, 400, 21},
    {9076, 2884, 164, 1},
    {11960, 7341, 372, 73},
    {240, 1401, 80, 72},
    {1644, 3948, 104, 45},
    {5592, 1480, 92, 57},
    {7072, 1041, 76, 79},
    {8116, 1628, 368, 62},
    {9744, 336, 32, 35},
    {10080, 2884, 164, 1},
    {12964, 5265, 412, 11},
    {18232, 1849, 108, 63},
    {408, 2281, 228, 75},
    {2692, 7084, 460, 29},
    {9776, 1804, 132, 50},
    {11580, 1280, 40, 54},
    {12860, 1768, 80, 44},
    {14628, 3948, 104, 45},
    {18576, 6440, 300, 25},
    {25016, 5145, 372, 55},
    {30164, 1401, 80, 72},
    {31568, 1093, 72, 12},
    {32664, 2420, 100, 22},
    {35084, 1156, 40, 64},
    {36240, 436, 44, 19},
    {36676, 7648, 424, 38},
    {44324, 1480, 92, 57},
    {45804, 1972, 100, 4},
    {336, 3948, 104, 45},
    {4284, 1041, 76, 79},
    {5328, 1401, 80, 72},
    {6732, 1528, 296, 26},
    {8260, 7648, 424, 38},
    {15908, 6320, 380, 41},
    {22228, 2352, 280, 18},
    {24580, 5265, 412, 11},
    {29848, 3636, 140, 13},
    {33484, 1484, 80, 9},
    {34968, 908, 60, 48},
    {35876, 1480, 92, 57},
    {37356, 708, 68, 40},
    {288, 1788, 260, 68},
    {2076, 3948, 104, 45},
    {6024, 1401, 80, 72},
    {7428, 2884, 164, 1},
    {10312, 5145, 372, 55},
    {15460, 7648, 424, 38},
    {23108, 1444, 80, 60},
    {24552, 35481, 4372, 33},
    {60036, 1484, 80, 9},
    {61520, 348, 24, 34},
    {61868, 1048, 60, 31},
    {192, 3948, 104, 45},
    {4140, 1401, 80, 72},
    {5544, 35481, 4372, 33},
    {41028, 5145, 372, 55},
    {46176, 2572, 148, 24},
    {48748, 1480, 92, 57},
    {50228, 1788, 260, 68},
    {168, 1788, 260, 68},
    {1956, 3948, 104, 45},
    {5904, 3478, 172, 30},
    {9384, 1401, 80, 72},
    {10788, 1736, 80, 52},
    {12524, 35481, 4372, 33},
    {288, 1788, 260, 68},
    {2076, 3948, 104, 45},
    {6024, 1401, 80, 72},
    {7428, 2073, 400, 21},
    {9504, 3049, 84, 2},
    {12556, 1736, 80, 52},
    {14292, 320, 28, 20},
    {14612, 3478, 172, 30},
    {18092, 2352, 280, 18},
    {20444, 7648, 424, 38},
    {28092, 35481, 4372, 33},
    {264, 1401, 80, 72},
    {1668, 1251, 84, 80},
    {2920, 2281, 228, 75},
    {5204, 2841, 464, 67},
    {8048, 1768, 80, 44},
    {9816, 3948, 104, 45},
    {13764, 1308, 156, 71},
    {15072, 32452, 2692, 65},
    {47524, 3601, 240, 6},
    {51128, 1480, 92, 57}
};

static const LevelResource level_resources[29] =
{
    {14, 0, 8},
    {20, 8, 18},
    {25, 26, 14},
    {29, 40, 5},
    {32, 45, 2},
    {41, 47, 11},
    {42, 58, 7},
    {51, 65, 14},
    {52, 79, 6},
    {59, 85, 19},
    {65, 104, 5},
    {73, 109, 6},
    {79, 115, 16},
    {84, 131, 11},
    {89, 142, 13},
    {90, 155, 8},
    {99, 163, 5},
    {102, 168, 14},
    {103, 182, 17},
    {105, 199, 2},
    {119, 201, 6},
    {124, 207, 9},
    {126, 216, 16},
    {135, 232, 13},
    {140, 245, 11},
    {141, 256, 7},
    {142, 263, 6},
    {143, 269, 11},
    {153, 280, 10}
};

/* Native registry uses the existing XCRT heap */

LevelCodeRegistry level_code_registry;

void LevelCodeRegistry::Fail(const char *reason, uint32 address)
{
    {
#ifndef NDEBUG
    fprintf(stderr, "G3 level code binding failed: %s at %08X\n", reason, (unsigned int)address);
#endif
    }
    abort();
}

uint32 LevelCodeRegistry::RamOffset(uint32 address, uint32 bytes)
{
    uint32 physical = address & 0x1fffffff;
    uint32 segment = address & 0xe0000000;
    if (address >= PSX_DRAM_SIZE && !((segment == 0x80000000 || segment == 0xa0000000) && physical < 0x800000))
        Fail("non-RAM module range", address);
    uint32 offset = physical & (PSX_DRAM_SIZE - 1);
    if (bytes > PSX_DRAM_SIZE - offset)
        Fail("module range crosses RAM boundary", address);
    return offset;
}

bool LevelCodeRegistry::Overlaps(uint32 first, uint32 first_bytes, uint32 second, uint32 second_bytes)
{
    return first_bytes != 0 && second_bytes != 0 && first < second + second_bytes && second < first + first_bytes;
}

void LevelCodeRegistry::Reset()
{
    bindings.Clear();
    active_records = 0;
    active_bytes = 0;
}

void LevelCodeRegistry::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0 || (bindings.Empty() && active_records == 0))
        return;
    uint32 offset = RamOffset(address, bytes);
    if (active_records != 0 && Overlaps(offset, bytes, active_offset, active_bytes))
        active_records = 0;
    LevelCodeBinding *entry = bindings.Begin();
    while (entry != bindings.End())
    {
        if (Overlaps(offset, bytes, entry->code_offset, entry->code_bytes) ||
            Overlaps(offset, bytes, entry->record_offset, 24))
            entry = bindings.Erase(entry);
        else
            ++entry;
    }
}

void LevelCodeRegistry::Pop(uint32 previous_depth)
{
    if (previous_depth == 0)
        return;
    if (active_records != 0 && active_depth >= previous_depth)
        active_records = 0;
    LevelCodeBinding *entry = bindings.Begin();
    while (entry != bindings.End())
    {
        if (entry->allocation_depth >= previous_depth)
            entry = bindings.Erase(entry);
        else
            ++entry;
    }
}

G3LevelHeader &LevelCodeRegistry::Load(const G3LoadedArchiveFile &level, const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002c704, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 archive_entry = archive_directory.FindFile(filename);
    G3LoadedArchiveFile module = G3LoadObjectByNativeName(filename, frame);
    if (level.bytes < sizeof(G3LevelHeader) || (level.address & 3) != 0)
        Fail("invalid level header", level.address);
    G3LevelHeader &header = *(G3LevelHeader *)level.data;
    header.behaviors = module.address;
    uint32 depth = game_progress.mempack.depth;
    uint32 count = Register(archive_entry, module, game_progress.mempack.Cursor(depth), depth);
    active_records = (LevelBehaviorRecord *)module.data;
    active_offset = RamOffset(module.address, module.bytes);
    active_bytes = (count + 1) * sizeof(LevelBehaviorRecord);
    active_depth = depth;
    uint32 bytes = Relocate(module, count);
    game_progress.mempack.Release(bytes);
    (uint32)DrawSync(0);
    G3EnterCritical8008A05C();
    FlushCache();
    G3ExitCritical8008A03C();
    return header;
}

uint32 LevelCodeRegistry::Register(uint32 archive_entry, const G3LoadedArchiveFile &file, uint32 allocation_end, uint32 allocation_depth)
{
    uint32 module = file.address;
    uint32 root = RamOffset(module, file.bytes);
    uint32 end = root + file.bytes;
    if ((module & 3) != 0 || file.bytes < sizeof(LevelBehaviorRecord) || end > RamOffset(allocation_end, 0))
        Fail("invalid module allocation", module);
    const LevelBehaviorRecord *records = (const LevelBehaviorRecord *)file.data;
    uint32 count = 0;
    while (records[count].target != 0)
    {
        ++count;
        if (count >= file.bytes / sizeof(LevelBehaviorRecord))
            Fail("missing module sentinel", module);
    }
    if (count == 0)
        return 0;
    uint32 sentinel = root + count * 24;
    const LevelResource *resource = 0;
    for (uint32 i = 0; i < 29; ++i)
    {
        if (level_resources[i].archive_entry == archive_entry)
        {
            resource = &level_resources[i];
            break;
        }
    }
    if (resource == 0 || count != resource->record_count)
        Fail("unknown level resource or record count", module);
    uint32 relocation = records[count].link;
    uint32 relocation_offset = RamOffset(relocation, 4);
    if ((relocation_offset & 3) != 0 || relocation_offset < sentinel + 24 || relocation_offset > end - 4)
        Fail("invalid relocation region", relocation);
    LevelCodeBindings pending;
    for (uint32 record = root; record < sentinel; record += 24)
    {
        uint32 descriptor = module + record - root;
        uint32 idx = (record - root) / 24;
        uint32 code = records[idx].target;
        uint32 code_bytes = records[idx].link;
        uint32 code_offset = RamOffset(code, code_bytes);
        if (code_offset < sentinel + 24 || code_offset > relocation_offset || code_bytes > relocation_offset - code_offset)
            Fail("invalid code extent", code);
        uint32 relocation_start = RamOffset(relocation, 4);
        if (relocation_start < relocation_offset || relocation_start > end - 4) Fail("invalid relocation cursor", relocation);
        uint32 relocation_bytes = *(const uint32 *)(file.data + (relocation_start - root));
        if ((relocation_bytes & 3) != 0 || relocation_bytes > end - relocation_start - 4)
            Fail("invalid relocation extent", relocation);
        const LevelResourceRecord *source = &level_resource_records[resource->first_record + idx];
        if (code_offset - root != source->code_offset || code_bytes != source->code_bytes || relocation_bytes != source->relocation_bytes)
            Fail("level resource record layout differs", descriptor);
        LevelCodeBinding binding;
        binding.identity_id = source->identity_id;
        binding.native_event = G3FindNativeLevelEvent(binding.identity_id);
        binding.native_module_event = G3FindNativeModuleEvent(binding.identity_id);
        binding.module_base = code;
        binding.code_offset = code_offset;
        binding.code_bytes = code_bytes;
        binding.record_offset = record;
        binding.allocation_depth = allocation_depth;
        for (uint32 i = 0; i < pending.Size(); ++i)
        {
            if (Overlaps(binding.code_offset, binding.code_bytes, pending[i].code_offset, pending[i].code_bytes))
                Fail("overlapping module code records", code);
        }
        pending.Append(&binding, 1);
        relocation += relocation_bytes + 4;
    }
    uint32 final_offset = RamOffset(relocation, 4);
    if (final_offset < relocation_offset || final_offset > end - 4 || *(const uint32 *)(file.data + (final_offset - root)) != 0)
        Fail("missing final relocation stream", relocation);
    for (uint32 i = 0; i < pending.Size(); ++i)
    {
        InvalidateSpan(pending[i].module_base, pending[i].code_bytes);
        InvalidateSpan(module + pending[i].record_offset - root, 24);
    }
    bindings.Append(pending.Begin(), pending.Size());
    return count;
}

uint32 LevelCodeRegistry::Relocate(const G3LoadedArchiveFile &file, uint32 count)
{
    FUNCTION_MARKER(0x80039980, "SLUS_008.06");
    const LevelBehaviorRecord *records = (const LevelBehaviorRecord *)file.data;
    uint32 cursor = records[count].link;
    uint32 start = cursor;
    uint32 root = RamOffset(file.address, file.bytes);
    uint32 idx = 0;
    while (cursor != 0)
    {
        uint32 offset = RamOffset(cursor, 4) - root;
        if ((offset & 3) != 0 || offset > file.bytes - 4)
            Fail("invalid relocation header", cursor);
        const uint32 *stream = (const uint32 *)(file.data + offset);
        uint32 bytes = stream[0];
        if (bytes == 0)
            break;
        if (idx >= count || bytes > file.bytes - offset - 4)
            Fail("invalid relocation stream", cursor);
        const LevelBehaviorRecord &record = records[idx];
        uint32 code_offset = RamOffset(record.target, record.link) - root;
        RelocateBlock(stream + 1, bytes >> 2, file.data + code_offset, record);
        cursor += stream[0] + 4;
        ++idx;
    }
    return cursor - start;
}

uint32 LevelCodeRegistry::RelocateBlock(const uint32 *stream, uint32 words, uint8 *data, const LevelBehaviorRecord &record)
{
    FUNCTION_MARKER(0x800398bc, "SLUS_008.06");
    uint32 code = record.target;
    uint32 jump_base = (code << 4) >> 6;
    uint32 idx = 0;
    while (idx < words)
    {
        uint32 entry = stream[idx++];
        if (entry == 0xffffffff)
            return entry;
        uint32 offset = entry & 0xfffffffc;
        uint32 kind = entry & 3;
        uint32 width = kind == 1 || kind == 2 ? 2 : 4;
        if (offset > record.link || width > record.link - offset)
            Fail("invalid relocation target", code + offset);
        uint8 *target = data + offset;
        if (kind == 1)
        {
            if (idx == words)
                Fail("missing relocation addend", code + offset);
            uint32 addend = stream[idx++];
            uint16 high = (uint16)((code + addend + 0x8000) >> 16);
            memcpy(target, &high, sizeof(high));
        }
        else if (kind == 2)
        {
            uint16 low;
            memcpy(&low, target, sizeof(low));
            low = (uint16)(low + code);
            memcpy(target, &low, sizeof(low));
        }
        else
        {
            uint32 value;
            memcpy(&value, target, sizeof(value));
            value += kind == 0 ? code : jump_base;
            memcpy(target, &value, sizeof(value));
        }
    }
    Fail("unterminated relocation stream", code);
    return 0xffffffff;
}

uint32 LevelCodeBinding::Invoke(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack) const
{
    if (native_event != 0)
        return native_event(object, game, message, payload, guest_stack);
    if (native_module_event != 0)
        return native_module_event(object, game, message, payload, module_base, guest_stack);
#ifndef NDEBUG
    fprintf(stderr, "G3 unresolved level module identity %u\n", (unsigned int)identity_id);
#endif
    abort();
}

const LevelCodeBinding *LevelCodeRegistry::Find(uint32 target, uint32 *block_offset)
{
    uint32 physical = target & 0x1fffffff;
    uint32 segment = target & 0xe0000000;
    if (target >= PSX_DRAM_SIZE && !((segment == 0x80000000 || segment == 0xa0000000) && physical < 0x800000))
        return 0;
    uint32 offset = physical & (PSX_DRAM_SIZE - 1);
    for (uint32 i = 0; i < bindings.Size(); ++i)
    {
        const LevelCodeBinding *binding = &bindings[i];
        if (offset >= binding->code_offset && offset - binding->code_offset < binding->code_bytes)
        {
            *block_offset = offset - binding->code_offset;
            return binding;
        }
    }
    return 0;
}

bool LevelCodeRegistry::Resolve(uint32 target, uint32 *identity_id, uint32 *module_base, uint32 *block_offset)
{
    const LevelCodeBinding *binding = Find(target, block_offset);
    if (binding == 0) return false;
    *identity_id = binding->identity_id;
    *module_base = binding->module_base;
    return true;
}


void LevelCodeRegistry::InitializeBuiltins()
{
    static const LevelBehaviorRecord initial[16] = {
        {{'d', 'e', 'r', 'e', 'z', '_', '_', '_'}, 0, 0x80063bb4, 0, 0},
        {{'e', 't', 'v', 'b', 'u', 't', 'n', '_'}, 0, 0x800647a4, 0, 0},
        {{'g', 'e', 'n', 'e', 'r', 'i', 'c', '_'}, 0, 0x8003acfc, 0, 0},
        {{'g', 'e', 'n', 'g', 'e', 'n', '_', '_'}, 0, 0x800659b0, 0, 0},
        {{'m', 'o', 'r', 'p', 'h', '_', '_', '_'}, 0, 0x8006b8cc, 0, 0},
        {{'p', 'o', 'w', 'e', 'r', 't', 'v', '_'}, 0, 0x80076450, 0, 0},
        {{'p', 't', 'b', 'u', 'g', '_', '_', '_'}, 0, 0x8007c5d8, 0, 0},
        {{'r', 'e', 'm', 'r', 'e', 'd', '_', '_'}, 0, 0x80080610, 0, 0},
        {{'r', 'e', 'w', 'a', 'r', 'd', '_', '_'}, 0, 0x8008095c, 0, 0},
        {{'s', 't', 'a', 'r', 'z', '_', '_', '_'}, 0, 0x800836b0, 0, 0},
        {{'t', 'v', 'e', 'n', 'd', '_', '_', '_'}, 0, 0x80084e1c, 0, 0},
        {{'c', 'h', 'a', 'n', 'g', 'e', 'x', '_'}, 0, 0x8005a2c8, 0, 0},
        {{'c', 'o', 'l', 'l', 'e', 'c', 't', '_'}, 0, 0x80045cac, 0, 0},
        {{'l', 'v', 'l', 't', 'v', '_', '_', '_'}, 0, 0x80065d54, 0, 0},
        {{'s', 'p', 'i', 't', 'p', 'o', 'w', 'r'}, 0, 0x80081c84, 0, 0},
        {{0}, 0, 0, 0, 0}
    };
    memcpy(builtins, initial, sizeof(builtins));
}

LevelBehaviorRecord &LevelCodeRegistry::Behavior(uint32 address)
{
    uint32 offset = BuiltinOffset(address);
    if (offset < sizeof(builtins) && offset % sizeof(LevelBehaviorRecord) == 0)
        return builtins[offset / sizeof(LevelBehaviorRecord)];
    uint32 record = RamOffset(address, sizeof(LevelBehaviorRecord)) - active_offset;
    if (active_records != 0 && record < active_bytes && record % sizeof(LevelBehaviorRecord) == 0)
        return active_records[record / sizeof(LevelBehaviorRecord)];
    // a redirected list may refer to a different loaded module
    return *(LevelBehaviorRecord *)psx_addr(address, sizeof(LevelBehaviorRecord));
}

uint32 LevelCodeRegistry::LinkRecords(uint32 address)
{
    FUNCTION_MARKER(0x80039884, "SLUS_008.06");
    uint32 count = 0;
    while (Behavior(address).target != 0)
    {
        uint32 next = address + 24;
        Behavior(address).link = next;
        address = next;
        ++count;
    }
    return (uint32)(sint32)(sint16)(count & 0xffff);
}

uint32 LevelCodeRegistry::LinkBehaviors(G3LevelHeader &level)
{
    FUNCTION_MARKER(0x80039a3c, "SLUS_008.06");
    LinkRecords(level.behaviors);
    uint32 count = LinkRecords(builtin_base);
    uint32 idx = (uint32)(sint32)(sint16)(count & 0xffff) - 1;
    uint32 records = level.behaviors;
    Behavior(builtin_base + idx * 24).link = records;
    level.behaviors = builtin_base;
    return records;
}

uint32 LevelCodeRegistry::StartBehaviors(const G3LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039aa4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 record = level.behaviors;
    uint32 result = game_progress.main_flags & 0x10;
    if (result != 0)
        return result;
    while (record != 0)
    {
        uint32 target = Behavior(record).target;
        result = target;
        if (target == 0)
            break;
        result = G3DispatchStateEvent(target, 0, game_progress.game_root_address, 10, 0, frame);
        record = Behavior(record).link;
    }
    return result;
}

void LevelCodeRegistry::StopBehaviors(uint32 level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039b18, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 record = level_resources.Header(level).behaviors;
    while (record != 0)
    {
        uint32 target = Behavior(record).target;
        if (target == 0)
            break;
        G3DispatchStateEvent(target, 0, game_progress.game_root_address, 11, 0, frame);
        record = Behavior(record).link;
    }
}
