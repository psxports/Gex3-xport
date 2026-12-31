#ifndef LEVEL_CODE_REGISTRY_H
#define LEVEL_CODE_REGISTRY_H

class GameProgress;

#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "sound_effect.h"
#include "object_pool.h"

struct LoadedArchiveFile;
struct LevelBehaviorSet;
struct LevelHeader;
struct LevelResource;

struct LevelBehaviorRecord
{
    uint8 name[8];
    ObjectEventHandler handler;
    // one-based position in the active list, zero when unlinked
    uint32 ordinal;
};

typedef uint32 (*NativeLevelEvent)(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack);

struct LevelEventState
{
    void LoadProximityScript(uint32 resource);

    uint32 vault_buttons;
    uint32 proximity_script;
    uint32 shell_proj_word;
    SoundEffectState snowboard_sound;
};

typedef uint32 (*StatefulLevelEvent)(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, LevelEventState &shared, uint32 guest_stack);

struct LevelBehaviorDefinition
{
    char name[9];
    uint32 code_bytes;
    NativeLevelEvent native_event;
    StatefulLevelEvent stateful_event;

    bool IsProjectile() const;

    uint32 AlignedSize() const
    {
        return (code_bytes + 3) & ~3u;
    }
};

// copied bindings keep the same state through nested dispatch and registry changes
class LevelEventOwner
{
    struct Instance
    {
        size_t references;
        LevelEventState state;
    };

    Instance *instance;
    void Release();

public:
    LevelEventOwner() : instance(0)
    {
    }

    LevelEventOwner(const LevelEventOwner &other);
    LevelEventOwner &operator=(const LevelEventOwner &other);

    ~LevelEventOwner()
    {
        Release();
    }

    void Initialize();

    LevelEventState &State() const
    {
        return instance->state;
    }
};

struct LevelCodeBinding
{
    const LevelBehaviorDefinition *definition;
    LevelBehaviorRecord behavior;
    bool last_rec;
    uint32 code_offset;
    uint32 code_bytes;
    uint32 rec_offset;
    uint32 allocation_depth;
    LevelEventOwner owner;

    LevelCodeBinding() : definition(0), behavior(), last_rec(false), code_offset(0), code_bytes(0), rec_offset(0), allocation_depth(0)
    {
    }

    uint32 Invoke(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack) const;
};

// handler copies retain the entry across unload and reuse
struct LevelEventEntry
{
    static void *operator new(size_t size);
    static void operator delete(void *storage);

    uint32 offset;
    LevelCodeBinding binding;
    LevelEventEntry *next;
    LevelEventEntry *next_active;
};

class LevelCodeRegistry
{
    static const uint32 builtin_count = 15;
    LevelEventEntry *entries;
    LevelEventEntry *active;
    LevelEventEntry *first_behavior;
    LevelHeader *header;

    struct ResourceLink
    {
        const LevelResource *resource;
        ObjectEventHandler handler;
    };

    // largest resource table in the 29 level files
    ResourceLink links[140];
    uint32 link_count;
    LevelEventEntry *EntryForAllocation(uint32 offset);
    LevelCodeRegistry(const LevelCodeRegistry &);
    LevelCodeRegistry &operator=(const LevelCodeRegistry &);
    static void Unlink(LevelEventEntry *&link);
    const LevelBehaviorRecord &Behavior(uint32 ordinal);

public:
    LevelHeader &BindLevel(const LoadedArchiveFile &level, const uint8 *drm, uint32 guest_stack);

private:
    void Register(const LevelBehaviorSet &set, uint32 base, uint32 allocation_depth);
    static void Fail(const char *reason, uint32 address);
    static bool Overlaps(uint32 range0, uint32 range0_bytes, uint32 range1, uint32 range1_bytes);

public:
    LevelCodeRegistry() : entries(0), active(0), first_behavior(0), header(0), link_count(0)
    {
    }

    ~LevelCodeRegistry();
    void DetachResources();
    void BindResource(const LevelResource &resource, ObjectEventHandler handler);
    ObjectEventHandler ResourceHandler(const LevelResource &resource) const;

private:
    uint32 LinkRecords();

public:
    LevelEventEntry *FindActiveEntry(uint32 token) const;
    uint32 LinkBehaviors(LevelHeader &level);
    uint32 StartBehaviors(const LevelHeader &level, uint32 guest_stack);
    void StopBehaviors(const LevelHeader &level, uint32 guest_stack);
    void Reset();
    void InvalidateSpan(uint32 address, uint32 bytes);
    void Pop(uint32 prev_depth);
    ObjectEventHandler FindBehavior(const uint8 *name);
};

extern LevelCodeRegistry level_code_registry;

#endif
