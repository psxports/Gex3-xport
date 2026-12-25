#ifndef LEVEL_CODE_REGISTRY_H
#define LEVEL_CODE_REGISTRY_H

#include <stdlib.h>
#include <string.h>

#include "xport.h"

struct G3LoadedArchiveFile;
struct G3LevelHeader;

struct LevelBehaviorRecord
{
    uint8 name[8];
    uint32 reserved_08;
    uint32 target;
    uint32 reserved_10;
    // code length during relocation, next record after linking
    uint32 link;
};

typedef char LevelBehaviorRecordSize[sizeof(LevelBehaviorRecord) == 24 ? 1 : -1];

typedef uint32 (*G3NativeLevelEvent)(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
G3NativeLevelEvent G3FindNativeLevelEvent(uint32 identity_id);
typedef uint32 (*G3NativeModuleEvent)(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
G3NativeModuleEvent G3FindNativeModuleEvent(uint32 identity_id);

struct LevelCodeBinding
{
    uint32 identity_id;
    G3NativeLevelEvent native_event;
    G3NativeModuleEvent native_module_event;
    uint32 module_base;
    uint32 code_offset;
    uint32 code_bytes;
    uint32 record_offset;
    uint32 allocation_depth;
    uint32 Invoke(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack) const;
};

class LevelCodeBindings
{
    LevelCodeBinding *entries;
    size_t count;
    size_t capacity;
    LevelCodeBindings(const LevelCodeBindings &);
    LevelCodeBindings &operator=(const LevelCodeBindings &);

public:
    LevelCodeBindings() : entries(0), count(0), capacity(0) {}
    ~LevelCodeBindings() { free(entries); }
    size_t Size() const { return count; }
    bool Empty() const { return count == 0; }
    void Clear() { count = 0; }
    LevelCodeBinding *Begin() { return entries; }
    LevelCodeBinding *End() { return entries == 0 ? 0 : entries + count; }
    LevelCodeBinding &operator[](size_t index) { return entries[index]; }
    void Append(const LevelCodeBinding *source, size_t added)
    {
        if (added == 0) return;
        const size_t maximum = (size_t)-1 / sizeof(LevelCodeBinding);
        if (added > maximum - count) abort();
        size_t needed = count + added;
        if (needed > capacity)
        {
            size_t grown = capacity <= maximum / 2 ? capacity * 2 : maximum;
            if (grown < needed) grown = needed;
            void *allocation = realloc(entries, grown * sizeof(LevelCodeBinding));
            if (allocation == 0) abort();
            entries = (LevelCodeBinding *)allocation;
            capacity = grown;
        }
        memcpy(entries + count, source, added * sizeof(LevelCodeBinding));
        count = needed;
    }
    LevelCodeBinding *Erase(LevelCodeBinding *entry)
    {
        size_t index = entry - entries;
        memmove(entry, entry + 1, (count - index - 1) * sizeof(LevelCodeBinding));
        --count;
        return entries + index;
    }
};

class LevelCodeRegistry
{
    LevelCodeBindings bindings;
    LevelBehaviorRecord *active_records;
    uint32 active_offset;
    uint32 active_bytes;
    uint32 active_depth;
    uint32 LinkRecords(uint32 address);
    uint32 Register(uint32 archive_entry, const G3LoadedArchiveFile &file, uint32 allocation_end, uint32 allocation_depth);
    static uint32 Relocate(const G3LoadedArchiveFile &file, uint32 count);
    static uint32 RelocateBlock(const uint32 *stream, uint32 words, uint8 *data, const LevelBehaviorRecord &record);
    static void Fail(const char *reason, uint32 address);
    static uint32 RamOffset(uint32 address, uint32 bytes);
    static bool Overlaps(uint32 first, uint32 first_bytes, uint32 second, uint32 second_bytes);

public:
    LevelCodeRegistry() : active_records(0), active_offset(0), active_bytes(0), active_depth(0) {}
    static const uint32 builtin_base = 0x800994a0;
    LevelBehaviorRecord builtins[16];
    static uint32 BuiltinOffset(uint32 address)
    {
        if (address < 0x200000 || address - 0x80000000u < 0x800000 || address - 0xa0000000u < 0x800000)
            return (address - builtin_base) & 0x1fffff;
        return 0xffffffff;
    }
    static bool IsBuiltinWord(uint32 address)
    {
        return (address & 3) == 0 && BuiltinOffset(address) < sizeof(LevelBehaviorRecord) * 16;
    }
    void InitializeBuiltins();
    void ReleaseRecords() { active_records = 0; }
    LevelBehaviorRecord &Behavior(uint32 address);
    uint32 LinkBehaviors(G3LevelHeader &level);
    uint32 StartBehaviors(const G3LevelHeader &level, uint32 guest_stack);
    void StopBehaviors(uint32 level, uint32 guest_stack);
    void Reset();
    void InvalidateSpan(uint32 address, uint32 bytes);
    void Pop(uint32 previous_depth);
    G3LevelHeader &Load(const G3LoadedArchiveFile &level, const uint8 *filename, uint32 guest_stack);
    const LevelCodeBinding *Find(uint32 target, uint32 *block_offset);
    bool Resolve(uint32 target, uint32 *identity_id, uint32 *module_base, uint32 *block_offset);
};

extern LevelCodeRegistry level_code_registry;

#endif
