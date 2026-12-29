#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "level_code_registry.h"
#include "script_suspension.h"

NamedResourceTable named_res;
LevelResourceList level_res;

// behavior settings borrow the current level file for one event
static uint8 *BehaviorData(uint32 address, uint32 bytes, uint32 alignment)
{
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = address - file.address;
    if (!file.data || offset % alignment || bytes > file.bytes || offset > file.bytes - bytes)
        return 0;
    return file.data + offset;
}

const LevelLighting &LevelHeader::Lighting() const
{
    const LevelLighting *table = (const LevelLighting *)BehaviorData(lighting, sizeof(LevelLighting), 4);
    if (!table)
        abort();
    return *table;
}

ObjectLighting &LevelLighting::Row(uint32 index) const
{
    if (index >= count || index > (0xffffffffu - rows) / sizeof(ObjectLighting))
        abort();
    ObjectLighting *row = (ObjectLighting *)BehaviorData(rows + index * (uint32)sizeof(ObjectLighting), sizeof(ObjectLighting), 4);
    if (!row)
        abort();
    return *row;
}

const SnowWeaponSettings &SnowWeaponSettings::FromLevel(uint32 address)
{
    const SnowWeaponSettings *settings = (const SnowWeaponSettings *)BehaviorData(address, sizeof(SnowWeaponSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

SnowWeaponSettings &LevelPlacement::SnowWeapon()
{
    if (settings_kind == Unloaded)
    {
        settings.snow_weapon = SnowWeaponSettings::FromLevel(custom_data);
        settings_kind = SnowWeaponLoaded;
    }
    else if (settings_kind != SnowWeaponLoaded)
        abort();
    return settings.snow_weapon;
}

const TransformerBounds &TransformerBounds::FromLevel(uint32 address)
{
    const TransformerBounds *bounds = (const TransformerBounds *)BehaviorData(address, sizeof(TransformerBounds), 2);
    if (!bounds)
        abort();
    return *bounds;
}

const ChickenSettings &ChickenSettings::FromLevel(uint32 address)
{
    const ChickenSettings *settings = (const ChickenSettings *)BehaviorData(address, sizeof(ChickenSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

BirdSettings &BirdSettings::FromLevel(uint32 address)
{
    BirdSettings *settings = (BirdSettings *)BehaviorData(address, sizeof(BirdSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

const TimedGeneratorSettings &TimedGeneratorSettings::FromLevel(uint32 address)
{
    const TimedGeneratorSettings *settings = (const TimedGeneratorSettings *)BehaviorData(address, sizeof(TimedGeneratorSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

PathTracks &PathTracks::FromLevel(uint32 address)
{
    PathTracks *tracks = (PathTracks *)BehaviorData(address, sizeof(PathTracks), 4);
    if (!tracks)
        abort();
    return *tracks;
}

const PathChannel &PathChannel::FromLevel(uint32 address)
{
    const PathChannel *path = (const PathChannel *)BehaviorData(address, sizeof(PathChannel), 4);
    if (!path)
        abort();
    return *path;
}

const VectorPathKey &PathChannel::VectorKey(sint32 index) const
{
    uint32 address = points + (uint32)index * (uint32)sizeof(VectorPathKey);
    const VectorPathKey *key = (const VectorPathKey *)BehaviorData(address, sizeof(VectorPathKey), 4);
    if (!key)
        abort();
    return *key;
}

const RotationPathKey &PathChannel::RotationKey(sint32 index) const
{
    uint32 address = points + (uint32)index * (uint32)sizeof(RotationPathKey);
    const RotationPathKey *key = (const RotationPathKey *)BehaviorData(address, sizeof(RotationPathKey), 2);
    if (!key)
        abort();
    return *key;
}

sint16 PathChannel::Duration(sint32 index) const
{
    return format == 1 ? RotationKey(index).duration : VectorKey(index).duration;
}

void PathChannel::SeekEnd(PathCursor *cursor, uint32 channel) const
{
    if (count <= 0)
        abort();
    uint32 index = (uint32)count - 1;
    cursor->seg = (uint16)index;
    uint32 duration = (uint16)(channel == 0 ? VectorKey(index).duration : RotationKey(index).duration);
    uint32 fraction = cursor->time_and_mode;
    cursor->time_and_mode = (uint16)((fraction & 1) | ((duration - 1) << 1));
}

void IntroActor::Load(uint32 res_data, uint32 placement_data)
{
    mode = 0;
    if (res_data)
    {
        const uint32 *selection = (const uint32 *)BehaviorData(res_data, sizeof(uint32), 4);
        if (!selection)
            abort();
        mode = *selection;
    }
    counter = 0;
    parameters[1] = 0;
    trigger = 0;
    parameters[0] = 0;
    if ((sint32)mode >= 3)
        mode = 0;
    if (mode == 2 && placement_data)
    {
        const uint32 *values = (const uint32 *)BehaviorData(placement_data, 3 * sizeof(uint32), 4);
        if (!values)
            abort();
        parameters[1] = values[2];
        trigger = values[0];
        parameters[0] = values[1];
    }
}

const PlatformSettings &PlatformSettings::FromLevel(uint32 address)
{
    const PlatformSettings *settings = (const PlatformSettings *)BehaviorData(address, sizeof(PlatformSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

PlatformSettings &LevelPlacement::Platform()
{
    if (settings_kind == Unloaded)
    {
        settings.platform = PlatformSettings::FromLevel(custom_data);
        settings_kind = PlatformLoaded;
    }
    else if (settings_kind != PlatformLoaded)
        abort();
    return settings.platform;
}

void LogoState::Initialize(uint32 address)
{
    static const LogoSettings defaults = {0, 0x100, 0x28, 0x444, 0x578};
    const LogoSettings *source = address ? (const LogoSettings *)BehaviorData(address, sizeof(LogoSettings), 4) : &defaults;
    if (!source)
        abort();
    finished = 0;
    counter = 0;
    settings = *source;
}

const VaultSettings &VaultSettings::FromLevel(uint32 address)
{
    const VaultSettings *settings = (const VaultSettings *)BehaviorData(address, sizeof(VaultSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

const VaultCombination &VaultSettings::Combination(uint32 index) const
{
    if (combinations <= 0 || index >= (uint32)combinations)
        abort();
    const VaultCombination *entries = (const VaultCombination *)BehaviorData(table, (uint32)combinations * sizeof(VaultCombination), 4);
    if (!entries)
        abort();
    return entries[index];
}

sint32 CoverState::SegmentDivisor(uint32 address)
{
    const sint32 *divisor = (const sint32 *)BehaviorData(address, sizeof(sint32), 4);
    if (!divisor)
        abort();
    return *divisor;
}

void LookyState::LoadScriptIndex(uint32 address)
{
    if (!address)
    {
        script_idx = -1;
        return;
    }
    const sint32 *index = (const sint32 *)BehaviorData(address, sizeof(sint32), 4);
    if (!index)
        abort();
    script_idx = *index;
}

AllwhackSettings *AllwhackSettings::FromLevel(uint32 address)
{
    return address ? (AllwhackSettings *)BehaviorData(address, sizeof(AllwhackSettings), 2) : 0;
}

struct MonsterAnimationList
{
    const uint32 *entries;
    uint32 count;

    static MonsterAnimationList FromLevel(uint32 address);
};

MonsterAnimationList MonsterAnimationList::FromLevel(uint32 address)
{
    MonsterAnimationList list = {0, 0};
    if (!address)
        return list;
    list.entries = (const uint32 *)BehaviorData(address, 4, 4);
    if (!list.entries)
        abort();
    const LoadedArchiveFile &file = level_res.file;
    uint32 capacity = (file.bytes - (address - file.address)) / 4;
    while (list.count < capacity && list.entries[list.count])
    {
        ++list.count;
    }
    if (list.count == capacity)
        abort();
    return list;
}

void MonsterAnimationGroups::Load(uint32 address)
{
    MonsterAnimationList grps = MonsterAnimationList::FromLevel(address);
    if (grps.count > capacity)
        abort();
    present = grps.entries != 0;
    count = grps.count;
    for (uint32 i = 0; i < count; ++i)
    {
        MonsterAnimationGroup &grp = entries[i];
        uint32 sequence = grps.entries[i];
        uint32 condition = MonsterSequence::FromLevel(sequence).condition;
        if (condition)
        {
            grp.condition = &MonsterGroupCondition::FromLevel(condition);
            if (grp.condition->kind == 0)
                grp.range = &MonsterGroupRange::FromLevel(condition + 8);
            else if (grp.condition->kind == 2)
                grp.required_flags = MonsterFlagCondition::FromLevel(condition).required_flags;
        }
        MonsterAnimationList clips = MonsterAnimationList::FromLevel(sequence + 8);
        if (clips.count > MonsterAnimationGroup::capacity)
            abort();
        grp.count = clips.count;
        for (uint32 index = 0; index < grp.count; ++index)
        {
            grp.clips[index] = level_res.MonsterClip(clips.entries[index]);
        }
    }
}

const MonsterAnimationGroup *MonsterAnimationGroups::At(uint32 index) const
{
    if (!present || index == count)
        return 0;
    if (index > count)
        abort();
    return &entries[index];
}

const MonsterAnimationGroup &MonsterAnimationGroups::Require(uint32 index) const
{
    const MonsterAnimationGroup *grp = At(index);
    if (!grp || !grp->condition)
        abort();
    return *grp;
}

MonsterAnimation *MonsterAnimationGroup::Clip(uint32 index) const
{
    if (index == count)
        return 0;
    if (index > count)
        abort();
    return clips[index];
}

const MonsterAttributes &MonsterAttributes::FromLevel(uint32 address)
{
    const MonsterAttributes *data = (const MonsterAttributes *)BehaviorData(address, sizeof(MonsterAttributes), 4);
    if (!data)
        abort();
    return *data;
}

void MonsterConfiguration::Load(uint32 address)
{
    if (!address)
    {
        limits.wake_range = 2500;
        limits.reserved_04 = 1000;
        limits.movement_limit = 2000;
        limits.home_limit = 4000;
        properties = 0;
        available = 0;
        return;
    }
    const uint8 *data = BehaviorData(address, sizeof(MonsterLimits) + 4, 4);
    if (!data)
        abort();
    memcpy(&limits, data, sizeof(limits));
    properties = data + sizeof(limits);
    const LoadedArchiveFile &file = level_res.file;
    available = file.bytes - (address - file.address) - (uint32)sizeof(limits);
}

void MonsterModel::InitializeDefaults()
{
    if (!attributes)
    {
        defaults.damage_divisor = 100;
        defaults.mode = 1;
        defaults.health = 1;
        defaults.reserved_0a = 0;
        memcpy(defaults.name, "none____", 8);
        defaults.identity = 0x12b9b0a1;
        attributes = &defaults;
    }
}

const uint8 *MonsterConfiguration::FindProperty(const char *name, bool &invalid) const
{
    invalid = false;
    if (!properties)
        return 0;
    uint32 cursor = 0;
    if (*(const uint32 *)properties == 0x12b9b0a1)
        cursor += 4;
    if (available - cursor < 8 || memcmp(properties + cursor, "xtrainfo", 8) != 0)
        return 0;
    cursor += 8;
    while (cursor <= available && available - cursor >= 8)
    {
        const uint8 *tag = properties + cursor;
        if (memcmp(tag, "end_____", 8) == 0)
            return 0;
        if (memcmp(tag, name, 8) == 0)
        {
            uint32 bytes = memcmp(tag, "usebox__", 8) == 0 ? sizeof(MovementBounds) : 4;
            if (available - cursor - 8 < bytes)
                abort();
            return tag + 8;
        }
        if (memcmp(tag, "whendie_", 8) == 0 || memcmp(tag, "whenhit_", 8) == 0 || memcmp(tag, "sig_", 4) == 0)
            cursor += 12;
        else if (memcmp(tag, "chkledge", 8) == 0 || memcmp(tag, "noterain", 8) == 0 || memcmp(tag, "boxonly_", 8) == 0)
            cursor += 8;
        else if (memcmp(tag, "usebox__", 8) == 0)
            cursor += 20;
        else
        {
            invalid = true;
            return 0;
        }
    }
    abort();
    return 0;
}

const MonsterSequence &MonsterSequence::FromLevel(uint32 address)
{
    const MonsterSequence *sequence = (const MonsterSequence *)BehaviorData(address, sizeof(MonsterSequence), 4);
    if (!sequence)
        abort();
    return *sequence;
}

const MonsterAnimation &MonsterAnimation::Checked(const MonsterAnimation *clip)
{
    if (!clip)
        abort();
    return *clip;
}

const MonsterAttributes &MonsterModel::Attributes() const
{
    if (!attributes)
        abort();
    return *attributes;
}

MonsterModel *LevelResourceList::Monster(uint32 address)
{
    if (!address)
        return 0;
    const MonsterModelRecord *rec = (const MonsterModelRecord *)BehaviorData(address, sizeof(MonsterModelRecord), 4);
    if (!rec)
        abort();
    for (uint32 i = 0; i < monster_model_count; ++i)
    {
        if (monster_models[i].rec == rec)
            return &monster_models[i];
    }
    if (monster_model_count >= monster_model_capacity)
        abort();
    // register before following cyclic alternate links
    MonsterModel &model = monster_models[monster_model_count++];
    memset(&model, 0, sizeof(model));
    model.rec = rec;
    model.defaults = rec->default_attrib;
    model.anims.initialized = rec->initial_status;
    if (rec->identity != 0x12b9b0a1)
        return &model;
    if (rec->attributes)
        model.attributes = &MonsterAttributes::FromLevel(rec->attributes);
    if (model.attributes && model.attributes->identity != rec->identity)
        return &model;
    if (rec->movement)
        model.movement = &MonsterMovement::FromLevel(rec->movement);
    if (model.movement && model.movement->identity != rec->identity)
        return &model;
    if (rec->maneuver)
        model.maneuver = &MonsterManeuver::FromLevel(rec->maneuver);
    if (model.maneuver && model.maneuver->identity != rec->identity)
        return &model;
    if (rec->alternate)
        model.alternate = &MonsterAlternate::FromLevel(rec->alternate);
    if (model.alternate && model.alternate->identity != rec->identity)
        return &model;
    model.grps.Load(rec->srcs.grps);
    if (model.alternate)
    {
        if (model.alternate->weights)
            model.alternate_weights = &MonsterDecisionWeights::FromLevel(model.alternate->weights);
        model.next_model = Monster(model.alternate->model);
    }
    return &model;
}

MonsterAnimation *LevelResourceList::MonsterClip(uint32 address)
{
    if (!address)
        return 0;
    const MonsterAnimation *source = (const MonsterAnimation *)BehaviorData(address, sizeof(MonsterAnimation), 4);
    if (!source)
        abort();
    for (uint32 i = 0; i < monster_clip_count; ++i)
    {
        if (clip_srcs[i] == source)
            return &monster_clips[i];
    }
    if (monster_clip_count >= monster_clip_capacity)
        abort();
    uint32 index = monster_clip_count++;
    clip_srcs[index] = source;
    monster_clips[index] = *source;
    return &monster_clips[index];
}

const MonsterFrameEvent &MonsterFrameEvent::FromLevel(uint32 address)
{
    const MonsterFrameEvent *data = (const MonsterFrameEvent *)BehaviorData(address, sizeof(MonsterFrameEvent), 4);
    if (!data)
        abort();
    return *data;
}

const MonsterFlagEvent &MonsterFlagEvent::FromLevel(uint32 address)
{
    const MonsterFlagEvent *data = (const MonsterFlagEvent *)BehaviorData(address + 0x8, sizeof(MonsterFlagEvent), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterPropertyEvent &MonsterPropertyEvent::FromLevel(uint32 address)
{
    const MonsterPropertyEvent *data = (const MonsterPropertyEvent *)BehaviorData(address + 0x8, sizeof(MonsterPropertyEvent), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterRepeatEvent &MonsterRepeatEvent::FromLevel(uint32 address)
{
    const MonsterRepeatEvent *data = (const MonsterRepeatEvent *)BehaviorData(address + 0x8, sizeof(MonsterRepeatEvent), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterDamageEvent &MonsterDamageEvent::FromLevel(uint32 address)
{
    const MonsterDamageEvent *data = (const MonsterDamageEvent *)BehaviorData(address + 0x8, sizeof(MonsterDamageEvent), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterSpawnEvent &MonsterSpawnEvent::FromLevel(uint32 address)
{
    const MonsterSpawnEvent *data = (const MonsterSpawnEvent *)BehaviorData(address + 0x8, sizeof(MonsterSpawnEvent), 2);
    if (!data)
        abort();
    return *data;
}

uint32 MonsterAnimation::Resolve(const LevelResource &resource)
{
    if (sequence < 0 || sequence >= resource.anim_count)
        return 0;
    if (last_frame == -1)
    {
        last_frame = (sint16)((uint16)resource.AnimationAt(sequence).frame_count - 1);
    }
    return 1;
}

bool MonsterAnimationBank::Bind(uint32 entry, bool &finished)
{
    // module tables at monster +7c44 and mstrdbg +8440
    static const struct AnimationBinding
    {
        char name[9];
        uint8 slot;
    } bindings[] = {
        {"idle____", 0 },
        {"forward_", 5 },
        {"turnl___", 7 },
        {"turnr___", 8 },
        {"gethit__", 11},
        {"death___", 12},
        {"sleep___", 2 },
        {"forage__", 13},
        {"wake____", 3 },
        {"gotoslep", 4 },
        {"reverse_", 6 },
        {"wander__", 1 },
        {"wndrtrnl", 9 },
        {"wndrtrnr", 10},
        {"mnvrstrt", 14},
        {"mnvrfrwd", 15},
        {"mnvrtrnl", 16},
        {"mnvrtrnr", 17},
        {"mnvrend_", 18},
        {"birth___", 19},
        {"tnswitch", 22},
        {"tnswtch2", 23},
        {"towalk__", 24},
        {"fromwalk", 25},
    };

    const uint8 *name = BehaviorData(entry, 8, 4);
    if (!name)
        abort();
    finished = memcmp(name, "end_____", 8) == 0;
    if (finished)
        return false;
    for (uint32 index = 0; index < sizeof(bindings) / sizeof(bindings[0]); ++index)
    {
        if (memcmp(name, bindings[index].name, 8) == 0)
        {
            slots[bindings[index].slot] = level_res.MonsterClip(entry + 8);
            return true;
        }
    }
    return false;
}

uint32 MonsterAnimationBank::BuildDefaults()
{
    if (!slots[0])
    {
        defaults[0].last_frame = -1;
        defaults[0].rate = 100;
        defaults[0].turn_divisor = 80;
        defaults[0].reserved_0a = 1;
        slots[0] = &defaults[0];
    }
    if (!slots[5])
    {
        defaults[1] = *slots[0];
        defaults[1].motion_x = 300;
        slots[5] = &defaults[1];
    }
    if (!slots[11])
        slots[11] = &defaults[0];
    defaults[5] = *slots[0];
    defaults[4] = *slots[5];
    defaults[4].rate = (sint16)(defaults[4].rate * 60 / 100);
    defaults[6] = *slots[5];
    uint32 negative = 0 - (uint32)defaults[6].rate;
    defaults[6].rate = (sint16)negative;
    return negative;
}

void MonsterAnimationBank::BindDefaults()
{
    if (!slots[2])
        slots[2] = &defaults[5];
    if (!slots[1])
        slots[1] = &defaults[4];
    if (!slots[6])
        slots[6] = &defaults[6];
    if (!slots[23])
        slots[23] = slots[22];
}

const MonsterDecisionWeights &MonsterDecisionWeights::FromLevel(uint32 address)
{
    const MonsterDecisionWeights *data = (const MonsterDecisionWeights *)BehaviorData(address, sizeof(MonsterDecisionWeights), 2);
    if (!data)
        abort();
    return *data;
}

PlacementCommandHeader &LevelPlacement::CommandHeader()
{
    if (settings_kind == Unloaded)
    {
        const PlacementCommandHeader *data = (const PlacementCommandHeader *)BehaviorData(custom_data, sizeof(PlacementCommandHeader), 2);
        if (!data)
            abort();
        settings.header = *data;
        settings_kind = HeaderSettings;
    }
    else if (settings_kind != HeaderSettings)
        abort();
    return settings.header;
}

const PatrolPoint &PatrolPoint::FromLevel(uint32 path, sint32 index, sint32 count)
{
    if (index < 0 || index >= count || count > 0x7fff)
        abort();
    const PatrolPoint *points = (const PatrolPoint *)BehaviorData(path, count * sizeof(PatrolPoint), 2);
    if (!points)
        abort();
    return points[index];
}

EnvironmentMap &LevelHeader::Environment(uint32 index) const
{
    if (index > environment_count || index >= 0xffffffffu / sizeof(EnvironmentMap))
        abort();
    EnvironmentMap *maps = (EnvironmentMap *)BehaviorData(environment_maps, (index + 1) * sizeof(EnvironmentMap), 4);
    if (!maps)
        abort();
    return maps[index];
}

void LevelHeader::SelectHudEnvironment() const
{
    // the hud reads the fourth record even in files declaring fewer layers
    uint8 *data = BehaviorData(environment_maps, 4 * sizeof(EnvironmentMap), 4);
    if (!data)
        abort();
    memcpy(data, data + 3 * sizeof(EnvironmentMap), sizeof(EnvironmentMap));
}

ObjectEventHandler LevelResource::Handler() const
{
    return level_code_registry.ResourceHandler(*this);
}

uint32 LevelResource::LevelModelAddress(sint32 index) const
{
    if (index < 0 || index >= model_count)
        abort();
    return ModelEntry((uint32)index);
}

uint32 LevelResource::ModelEntry(uint32 index) const
{
    const PlayerAsset &asset = player_lifecycle.asset;
    if (this == &asset.resource.desc.resource || this == &asset.costume_snapshot.desc.resource)
    {
        if (index >= 16)
            abort();
        return level_res.ModelTable(*this, index + 1)[index];
    }
    // a detail group or a costume can select a different row in the same file
    const LoadedArchiveFile &owner = level_res.AssetFile(models);
    uint32 offset = models + (index << 2) - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(uint32))
        abort();
    return *(const uint32 *)(owner.data + offset);
}

EndTvSettings &EndTvSettings::FromLevel(uint32 address)
{
    EndTvSettings *settings = (EndTvSettings *)BehaviorData(address, sizeof(EndTvSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

const LevelTvSettings &LevelTvSettings::FromLevel(uint32 address)
{
    const LevelTvSettings *settings = (const LevelTvSettings *)BehaviorData(address, sizeof(LevelTvSettings), 2);
    if (!settings || !memchr(settings->name, 0, sizeof(settings->name)))
        abort();
    return *settings;
}

const BonusCodeSymbols &BonusCodeSymbols::FromLevel(uint32 resource, uint32 row)
{
    uint32 settings = level_res.Resource(resource)->custom_data;

    struct BonusCodeSettings
    {
        uint32 reserved[5];
        uint32 symbols;
    };

    const BonusCodeSettings *data = (const BonusCodeSettings *)BehaviorData(settings, sizeof(BonusCodeSettings), 4);
    if (!data || row >= 11)
        abort();
    const uint8 *symbols = BehaviorData(data->symbols, row * 12 + sizeof(BonusCodeSymbols), 1);
    if (!symbols)
        abort();
    return *(const BonusCodeSymbols *)(symbols + row * 12);
}

const PtbugSettings &PtbugSettings::FromLevel(uint32 address)
{
    const PtbugSettings *settings = (const PtbugSettings *)BehaviorData(address, sizeof(PtbugSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

const PowerTvSettings &PowerTvSettings::FromLevel(uint32 address)
{
    const PowerTvSettings *settings = (const PowerTvSettings *)BehaviorData(address, sizeof(PowerTvSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

uint32 PowerTvSettings::CheckpointScript(uint32 address)
{
    const uint32 *data = (const uint32 *)BehaviorData(address, 8, 4);
    if (!data)
        abort();
    return data[1];
}

uint32 PowerTvSettings::SpitPowerTicks(uint32 address)
{
    const uint32 *data = (const uint32 *)BehaviorData(address, 12, 4);
    if (!data)
        abort();
    return data[2];
}

const AnimationClip *LevelResource::FindAnimation(uint32 index) const
{
    // costume patches can select a clip from a different file
    const PlayerAsset &asset = player_lifecycle.asset;
    uint32 address;
    if (this == &asset.resource.desc.resource)
    {
        if (index >= 83)
            abort();
        address = asset.resource.anims[index];
    }
    else if (this == &asset.costume_snapshot.desc.resource)
    {
        if (index >= 90)
            abort();
        address = asset.costume_snapshot.anims[index];
    }
    else
    {
        const LoadedArchiveFile &table = level_res.AssetFile(anims);
        uint32 row = anims + (index << 2) - table.address;
        if (!table.data || (row & 3) || row > table.bytes || table.bytes - row < sizeof(uint32))
            abort();
        address = *(const uint32 *)(table.data + row);
    }
    if (!address)
        return 0;
    const LoadedArchiveFile &owner = level_res.AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) || offset > owner.bytes || owner.bytes - offset < sizeof(AnimationClip))
        abort();
    return (const AnimationClip *)(owner.data + offset);
}

const AnimationClip &LevelResource::AnimationAt(uint32 index) const
{
    const AnimationClip *clip = FindAnimation(index);
    if (!clip)
        abort();
    return *clip;
}

sint16 LevelResource::LevelAnimationFrames(sint32 index) const
{
    if (index < 0 || index >= anim_count)
        abort();
    return AnimationAt((uint32)index).frame_count;
}

FishSettings *FishSettings::FromLevel(uint32 address)
{
    if (!address)
        return 0;
    FishSettings *settings = (FishSettings *)BehaviorData(address, sizeof(FishSettings), 2);
    if (!settings)
        abort();
    return settings;
}

FanActivity *FanActivity::FromLevel(uint32 address)
{
    if (!address)
        return 0;
    FanActivity *activity = (FanActivity *)BehaviorData(address, sizeof(FanActivity), 4);
    if (!activity)
        abort();
    return activity;
}

const FanSettings &FanSettings::FromLevel(uint32 address)
{
    const FanSettings *settings = (const FanSettings *)BehaviorData(address, sizeof(FanSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

bool LevelPropertyKey::IsEnd() const
{
    return prefix == PropertyEndFirst && suffix == PropertyEndSecond;
}

bool LevelPropertyKey::Matches(const uint8 *name) const
{
    return memcmp(this, name, sizeof(LevelPropertyKey)) == 0;
}

const FallGeneratorSettings &FallGeneratorSettings::FromLevel(uint32 address)
{
    const FallGeneratorSettings *settings = (const FallGeneratorSettings *)BehaviorData(address, sizeof(FallGeneratorSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

FallGeneratorRow &FallGeneratorSettings::Row(sint32 index) const
{
    if (index < 0 || index >= count)
        abort();
    FallGeneratorRow *table = (FallGeneratorRow *)BehaviorData(rows, (uint32)count * sizeof(FallGeneratorRow), 4);
    if (!table)
        abort();
    return table[index];
}

CowboyPlacement &LevelPlacement::Cowboy()
{
    if (settings_kind == Unloaded)
    {
        const CowboyPlacement *data = (const CowboyPlacement *)BehaviorData(custom_data, sizeof(CowboyPlacement), 2);
        if (!data)
            abort();
        settings.cowboy = *data;
        settings_kind = CowboySettingsLoaded;
    }
    else if (settings_kind != CowboySettingsLoaded)
        abort();
    return settings.cowboy;
}

const MissileSettings &MissileSettings::FromLevel(uint32 address)
{
    const MissileSettings *settings = (const MissileSettings *)BehaviorData(address, sizeof(MissileSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

const TeeterSettings &TeeterSettings::FromLevel(uint32 address)
{
    static const TeeterSettings defaults = {1, 320, 10, 300};
    if (!address)
        return defaults;
    const TeeterSettings *settings = (const TeeterSettings *)BehaviorData(address, sizeof(TeeterSettings), 2);
    if (!settings)
        abort();
    return *settings;
}

const ProximityBand *ProximityBand::FromLevel(uint32 address, uint32 &count)
{
    const uint32 *header = (const uint32 *)BehaviorData(address, sizeof(uint32), 4);
    if (!header)
        abort();
    count = *header;
    const LoadedArchiveFile &file = level_res.file;
    uint32 available = file.bytes - (address - file.address) - sizeof(uint32);
    if (count > available / sizeof(ProximityBand))
        abort();
    return (const ProximityBand *)(header + 1);
}

const BombTimerSettings &BombTimerSettings::FromLevel(uint32 address)
{
    const BombTimerSettings *settings = (const BombTimerSettings *)BehaviorData(address, sizeof(BombTimerSettings), 4);
    if (!settings)
        abort();
    return *settings;
}

DualShotSettings &LevelResourceList::DualShotProfile(const LevelResource &resource)
{
    if (!dual_shot_res)
    {
        const DualShotSettings *data = (const DualShotSettings *)BehaviorData(resource.custom_data, sizeof(DualShotSettings), 2);
        if (!data)
            abort();
        dual_shot_profile = *data;
        dual_shot_res = &resource;
    }
    else if (dual_shot_res != &resource)
        abort();
    return dual_shot_profile;
}

DualShotPlacement &LevelPlacement::DualShot()
{
    if (settings_kind == Unloaded)
    {
        const DualShotPlacement *data = (const DualShotPlacement *)BehaviorData(custom_data, sizeof(DualShotPlacement), 2);
        if (!data)
            abort();
        settings.dual_shot = *data;
        settings_kind = DualShotSettingsLoaded;
    }
    else if (settings_kind != DualShotSettingsLoaded)
        abort();
    return settings.dual_shot;
}

CowboySettings &LevelResourceList::CowboyProfile(const LevelResource &resource)
{
    if (!cowboy_res)
    {
        const CowboySettings *data = (const CowboySettings *)BehaviorData(resource.custom_data, sizeof(CowboySettings), 2);
        if (!data)
            abort();
        cowboy_profile = *data;
        cowboy_res = &resource;
    }
    else if (cowboy_res != &resource)
        abort();
    return cowboy_profile;
}

const CrumblingPlatformSettings &CrumblingPlatformSettings::FromLevel(uint32 address)
{
    const CrumblingPlatformSettings *data = (const CrumblingPlatformSettings *)BehaviorData(address, sizeof(CrumblingPlatformSettings), 2);
    if (!data)
        abort();
    return *data;
}

const TrackerSettings &TrackerSettings::FromLevel(uint32 address)
{
    const TrackerSettings *data = (const TrackerSettings *)BehaviorData(address, sizeof(TrackerSettings), 4);
    if (!data)
        abort();
    return *data;
}

const BoingerSettings &BoingerSettings::FromLevel(uint32 address)
{
    const BoingerSettings *data = (const BoingerSettings *)BehaviorData(address, sizeof(BoingerSettings), 4);
    if (!data)
        abort();
    return *data;
}

const MonsterMovement &MonsterMovement::FromLevel(uint32 address)
{
    const MonsterMovement *data = (const MonsterMovement *)BehaviorData(address, sizeof(MonsterMovement), 4);
    if (!data)
        abort();
    return *data;
}

const MonsterManeuver &MonsterManeuver::FromLevel(uint32 address)
{
    const MonsterManeuver *data = (const MonsterManeuver *)BehaviorData(address, sizeof(MonsterManeuver), 4);
    if (!data)
        abort();
    return *data;
}

const MonsterAlternate &MonsterAlternate::FromLevel(uint32 address)
{
    const MonsterAlternate *data = (const MonsterAlternate *)BehaviorData(address, sizeof(MonsterAlternate), 4);
    if (!data)
        abort();
    return *data;
}

const MonsterGroupCondition &MonsterGroupCondition::FromLevel(uint32 address)
{
    const MonsterGroupCondition *data = (const MonsterGroupCondition *)BehaviorData(address, sizeof(MonsterGroupCondition), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterFlagCondition &MonsterFlagCondition::FromLevel(uint32 address)
{
    const MonsterFlagCondition *data = (const MonsterFlagCondition *)BehaviorData(address, sizeof(MonsterFlagCondition), 2);
    if (!data)
        abort();
    return *data;
}

const MonsterGroupRange &MonsterGroupRange::FromLevel(uint32 address)
{
    const MonsterGroupRange *data = (const MonsterGroupRange *)BehaviorData(address, sizeof(MonsterGroupRange), 2);
    if (!data)
        abort();
    return *data;
}

GuySettings *GuySettings::FromLevel(uint32 address)
{
    return address ? (GuySettings *)BehaviorData(address, sizeof(GuySettings), 2) : 0;
}

bool RideSpeeds::Load(sint16 count, uint32 limits, uint32 distances)
{
    if (count <= 0)
        return false;
    thresholds = (const sint16 *)BehaviorData(limits, count * 2, 2);
    strides = (const uint16 *)BehaviorData(distances, count * 2, 2);
    return thresholds && strides;
}

sint16 RideSpeeds::Index(sint16 speed) const
{
    // acceleration stops one unit below the last threshold
    sint16 index = 0;
    while (speed >= thresholds[index])
    {
        ++index;
    }
    return index;
}

bool MountProfile::Load(uint32 address, bool uses_anims)
{
    data = (const MountSettings *)BehaviorData(address, sizeof(MountSettings), 4);
    if (!data || !speeds.Load(data->speed_count, data->thresholds, data->strides))
        return false;
    jumps = (const uint16 *)BehaviorData(data->jumps, data->speed_count * 2, 2);
    anims = uses_anims ? BehaviorData(data->anims, 10, 1) : 0;
    return jumps && (!uses_anims || anims) && data->jump_idx < data->speed_count;
}

bool SnowboardProfile::Load(uint32 address)
{
    data = (const SnowboardSettings *)BehaviorData(address, sizeof(SnowboardSettings), 4);
    if (!data || !speeds.Load(data->speed_count, data->thresholds, data->strides))
        return false;
    jumps = (const uint16 *)BehaviorData(data->jumps, data->speed_count * 2, 2);
    return jumps && data->jump_idx < data->speed_count;
}

const CannonSettings *CannonSettings::FromResource(uint32 address)
{
    return (const CannonSettings *)BehaviorData(address, sizeof(CannonSettings), 4);
}

bool TankProfile::Load(uint32 address)
{
    data = (const TankSettings *)BehaviorData(address, sizeof(TankSettings), 4);
    if (!data || !speeds.Load(data->speed_count, data->thresholds, data->strides))
        return false;
    anims = BehaviorData(data->anims, 3, 1);
    return anims != 0;
}

uint32 NamedResourceTable::Get(NamedResourceSlot slot) const
{
    if ((uint32)slot >= ResourceCount)
        abort();
    return values[slot];
}

void NamedResourceTable::Set(NamedResourceSlot slot, uint32 value)
{
    if ((uint32)slot >= ResourceCount)
        abort();
    values[slot] = value;
}

static const char *const named_res_names[] = {
    "box_____", "sphere__", "shadow__", "shadow2_", "shadow3_", "hud_____", "flame___", "puffa___", "splata__", "dbg_cam_", "whack___", "fonts___", "gexeyes_", "pufstar_", "ptbug___", "coinfly_", "coinbon_", "coinpaw_", "sunglass", "waterfx_", "dbgfont_", "icecube_", "introfx_", "btimer__", "smokeb__", "starz___", "mapicon_", "spitpowr", "gxspit__", "spitpowr", "ammo____", "spitpowi", "gxspiti_", "spitpowf", "gxspitf_", "gatpoof_", "gathole_", "gexhead_", "fxgreen_", "remred__", "bossbar_",
};

typedef char NamedResourceNameCountCheck[sizeof(named_res_names) / sizeof(named_res_names[0]) == ResourceCount ? 1 : -1];

TerrainNode &LevelResourceList::Node(uint32 address) const
{
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(TerrainNode))
        abort();
    return *(TerrainNode *)(file.data + offset);
}

CollisionNormals LevelResourceList::Normals(uint32 address, uint32 count) const
{
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 1) != 0 || offset > owner.bytes || count > (owner.bytes - offset) / sizeof(PackedCollisionNormal))
        abort();
    CollisionNormals result = {(const PackedCollisionNormal *)(owner.data + offset), count};
    return result;
}

const LevelCollisionFace *LevelResourceList::TerrainFaces(const TerrainHeader &terrain, const TerrainNode &leaf) const
{
    if (!leaf.face_count)
        return 0;
    uint32 offset = terrain.faces - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || terrain.face_count > (file.bytes - offset) / sizeof(LevelCollisionFace))
        abort();
    uint32 delta = leaf.first_child_or_faces - terrain.faces;
    uint32 first_face_idx = delta / sizeof(LevelCollisionFace);
    if (delta % sizeof(LevelCollisionFace) != 0 || first_face_idx > terrain.face_count || leaf.face_count > terrain.face_count - first_face_idx)
        abort();
    return (const LevelCollisionFace *)(file.data + offset) + first_face_idx;
}

TerrainVertex *LevelResourceList::TerrainVertices(const TerrainHeader &terrain) const
{
    uint32 offset = terrain.vertices - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || terrain.vertex_count > (file.bytes - offset) / sizeof(TerrainVertex))
        abort();
    return (TerrainVertex *)(file.data + offset);
}

uint32 LevelResourceList::TerrainSequence(const TerrainHeader &terrain, uint32 index) const
{
    uint32 offset = terrain.sequences - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || index >= terrain.sequence_count || terrain.sequence_count > (file.bytes - offset) / sizeof(uint32))
        abort();
    return ((const uint32 *)(file.data + offset))[index];
}

const VisibilityNode &LevelResourceList::Visibility(uint32 address) const
{
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(VisibilityNode))
        abort();
    return *(const VisibilityNode *)(file.data + offset);
}

const VisibilityChildren &LevelResourceList::Children(uint32 node) const
{
    // branches store two child offsets in place of the leaf count and trailing data
    uint32 offset = node - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < 0x14 + sizeof(VisibilityChildren))
        abort();
    return *(const VisibilityChildren *)(file.data + offset + 0x14);
}

const uint32 *LevelResourceList::VisibilityEntries(uint32 address, sint16 count) const
{
    if (count == 0)
        return 0;
    uint32 offset = address - file.address;
    if (!file.data || count < 0 || (offset & 3) != 0 || offset > file.bytes || (uint32)count > (file.bytes - offset) / sizeof(uint32))
        abort();
    return (const uint32 *)(file.data + offset);
}

LevelLight *LevelResourceList::FindLight(uint32 address) const
{
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(LevelLight))
        return 0;
    return (LevelLight *)(file.data + offset);
}

LevelLight &LevelResourceList::Light(uint32 address) const
{
    LevelLight *light = FindLight(address);
    if (!light)
        abort();
    return *light;
}

const SpotlightParameters &LevelResourceList::Spotlight(const LevelLight &source) const
{
    uintptr offset = (uintptr)&source - (uintptr)file.data;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(LevelLight) + sizeof(SpotlightParameters))
        abort();
    return *(const SpotlightParameters *)(file.data + offset + sizeof(LevelLight));
}

const TerrainHeader &LevelResourceList::Terrain(uint32 address) const
{
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(TerrainHeader))
        abort();
    return *(const TerrainHeader *)(file.data + offset);
}

LevelHeader &LevelResourceList::Header() const
{
    if (!file.data || file.bytes < sizeof(LevelHeader))
        abort();
    return *(LevelHeader *)file.data;
}

const LevelSurfaceMaterial *LevelHeader::SurfaceMaterials() const
{
    const uint8 *data = BehaviorData(materials, 16 * sizeof(LevelSurfaceMaterial), 4);
    if (!data)
        abort();
    return (const LevelSurfaceMaterial *)data;
}

const LevelSurfaceMaterial &LevelHeader::SurfaceMaterial(uint32 face_flags) const
{
    return SurfaceMaterials()[(face_flags >> 5) & 15];
}

const char *LevelResourceList::DiagnosticName(uint32 address) const
{
    uint32 offset = address - file.address;
    if (!file.data || offset >= file.bytes || !memchr(file.data + offset, 0, file.bytes - offset))
        abort();
    return (const char *)file.data + offset;
}

const uint8 *LevelResourceList::Name(uint32 address) const
{
    uint32 offset = address - file.address;
    if (file.data && file.bytes >= 8 && offset <= file.bytes - 8)
        return file.data + offset;
    const LoadedArchiveFile &player = player_lifecycle.asset.file;
    offset = address - player.address;
    if (!player.data || player.bytes < 8 || offset > player.bytes - 8)
        abort();
    return player.data + offset;
}

const MovementBounds *MovementBounds::FromCommand(uint32 payload)
{
    if (!payload)
        return 0;
    const uint8 *data = BehaviorData(payload, sizeof(MovementBounds), 2);
    if (!data)
        abort();
    return (const MovementBounds *)data;
}

uint32 MovementBounds::ClampXY(sint16 (&position)[3]) const
{
    uint32 changed = 0;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        sint16 &coord = position[axis];
        if (coord < lower.component[axis])
            coord = lower.component[axis];
        else if (coord > upper.component[axis])
            coord = upper.component[axis];
        else
            continue;
        changed = 1;
    }
    return changed;
}

SceneGroup *LevelResourceList::SceneGroups(uint32 address, uint32 count) const
{
    if (count == 0)
        return 0;
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || count > (file.bytes - offset) / sizeof(SceneGroup))
        abort();
    return (SceneGroup *)(file.data + offset);
}

const PlacementGroup &PlacementGroup::Checked(const PlacementGroup *grp)
{
    if (!grp)
        abort();
    return *grp;
}

PlacementList LevelResourceList::ReadPlacementList(uint32 address) const
{
    const uint32 *words = (const uint32 *)BehaviorData(address, sizeof(uint32), 4);
    if (!words)
        abort();
    PlacementList grp;
    grp.count = words[0];
    uint32 available = file.bytes - (address - file.address) - sizeof(uint32);
    if (grp.count > available / sizeof(uint32))
        abort();
    grp.members = words + 1;
    return grp;
}

void LevelResourceList::LoadPlacements()
{
    platform_count = 0;
    monster_model_count = 0;
    monster_clip_count = 0;
    cowboy_res = 0;
    dual_shot_res = 0;
    const LevelHeader &level = Header();
    uint32 offset = level.placements - file.address;
    if (level.placement_count > placement_capacity || (offset & 3) || offset > file.bytes || level.placement_count > (file.bytes - offset) / sizeof(PlacementRecord))
        abort();

    const PlacementRecord *records = (const PlacementRecord *)(file.data + offset);
    for (uint32 i = 0; i < level.placement_count; ++i)
    {
        const PlacementRecord &rec = records[i];
        LevelPlacement &entry = placements[i];
        entry.resource = rec.resource;
        entry.grp = 0;
        memcpy(entry.rotation, rec.rotation, sizeof(entry.rotation));
        entry.rot_aux = rec.rot_aux;
        memcpy(entry.position, rec.position, sizeof(entry.position));
        entry.flags = rec.flags;
        entry.custom_data = rec.custom_data;
        entry.paths = rec.paths;
        entry.event_sequences = rec.event_sequences;
        entry.item_count = rec.item_count;
        entry.item_id = rec.item_id;
        entry.restore_data = rec.restore_data;
        entry.object = 0;
        entry.settings_kind = LevelPlacement::Unloaded;
        entry.hank.loaded = false;
        entry.hank.health_loaded = false;
        entry.file_reference = level.placements + i * (uint32)sizeof(PlacementRecord);
    }

    // resolve shared groups only after every placement has a stable address
    uint32 srcs[grp_capacity];
    uint32 grp_count = 0;
    uint32 member_count = 0;
    for (uint32 i = 0; i < level.placement_count; ++i)
    {
        uint32 source = records[i].grp;
        if (!source)
            continue;
        uint32 index = 0;
        while (index < grp_count && srcs[index] != source)
        {
            ++index;
        }
        if (index == grp_count)
        {
            const PlacementList list = ReadPlacementList(source);
            if (grp_count == grp_capacity || list.count > member_capacity - member_count)
                abort();
            srcs[grp_count++] = source;
            grps[index].count = list.count;
            grps[index].members = members + member_count;
            for (uint32 j = 0; j < list.count; ++j)
            {
                uint32 address = list.members[j];
                members[member_count++] = address ? &Placement(address) : 0;
            }
        }
        placements[i].grp = &grps[index];
    }
}

LevelPlacement &LevelPlacement::Checked(LevelPlacement *entry)
{
    if (!entry)
        abort();
    return *entry;
}

LevelPlacement &LevelResourceList::Placement(uint32 address)
{
    const LevelHeader &level = Header();
    uint32 offset = address - level.placements;
    uint32 index = offset / sizeof(PlacementRecord);
    if (offset % sizeof(PlacementRecord))
        abort();
    return PlacementAt(index);
}

LevelPlacement &LevelResourceList::PlacementAt(uint32 index)
{
    if (index >= placement_capacity || index >= Header().placement_count)
        abort();
    return placements[index];
}

uint32 ObjectSlot::AttachmentCount() const
{
    LevelPlacement *intro = state.render.placement;
    const PlacementGroup *entries = intro ? intro->grp : 0;
    return entries ? entries->count : 0;
}

ObjectSlot *ObjectSlot::FindAttachedObject(sint32 index) const
{
    LevelPlacement *intro = state.render.placement;
    const PlacementGroup *entries = intro ? intro->grp : 0;
    if (entries == 0)
        return 0;
    const PlacementGroup &grp = *entries;
    sint32 count = (sint32)grp.count;
    if (index < 0 || index >= count)
        return 0;
    LevelPlacement *entry = grp.members[index];
    return entry ? entry->object : 0;
}

uint32 ObjectSlot::FindAttachmentIndex() const
{
    LevelPlacement *intro = state.render.placement;
    const PlacementGroup *entries = intro ? intro->grp : 0;
    if (entries == 0)
        return 0;
    const PlacementGroup &grp = *entries;
    sint32 count = (sint32)grp.count;
    uint32 result = 0xffffffff;
    sint32 index = 0;
    while (index < count)
    {
        LevelPlacement *entry = grp.members[index];
        if (entry && entry->object == this)
            result = (uint32)index;
        ++index;
    }
    return result;
}

bool LevelResourceList::UsesFixedExtents(const LevelModel &model) const
{
    if (model.seg_count != 1)
        return false;
    // the original probes two words beyond the single segment
    const LoadedArchiveFile &owner = AssetFile(model.segs);
    uint32 offset = model.segs - owner.address;
    if (!owner.data || (offset & 3) || offset > owner.bytes || owner.bytes - offset < 40)
        abort();
    const ModelSegment &seg = *(const ModelSegment *)(owner.data + offset);
    const uint32 *following = (const uint32 *)(owner.data + offset + sizeof(ModelSegment));
    return following[1] == 1 && following[3] == 0 && seg.col == 0;
}

void ModelSegment::CheckProjectionRange(uint32 vertex_count, uint32 &remaining) const
{
    if (first_vertex < 0 || last_vertex < first_vertex || (uint32)last_vertex >= vertex_count)
        abort();
    uint32 length = last_vertex - first_vertex + 1;
    if (length > remaining)
        abort();
    remaining -= length;
}

ModelSegment &LevelResourceList::Segment(uint32 address) const
{
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(ModelSegment))
        abort();
    return *(ModelSegment *)(owner.data + offset);
}

const SegmentCollision &LevelResourceList::Collision(uint32 address) const
{
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(SegmentCollision))
        abort();
    return *(const SegmentCollision *)(owner.data + offset);
}

const LevelCollisionFace &LevelResourceList::CollisionFace(uint32 address) const
{
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(LevelCollisionFace))
        abort();
    return *(const LevelCollisionFace *)(owner.data + offset);
}

CollisionSphere *LevelResourceList::CollisionSpheres(const CollisionArray &array) const
{
    const LoadedArchiveFile &owner = AssetFile(array.records);
    uint32 offset = array.records - owner.address;
    if (!owner.data || !array.count || (offset & 3) != 0 || offset > owner.bytes || array.count > (owner.bytes - offset) / sizeof(CollisionSphere))
        abort();
    return (CollisionSphere *)(owner.data + offset);
}

CollisionBox *LevelResourceList::CollisionBoxes(uint32 address, uint32 count) const
{
    uint32 offset = address - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || count > (file.bytes - offset) / sizeof(CollisionBox))
        abort();
    return (CollisionBox *)(file.data + offset);
}

const CollisionSphere &LevelResourceList::ContactSphere(uint32 address) const
{
    const CollisionArray sphere = {1, address};
    return *CollisionSpheres(sphere);
}

const uint32 *LevelResourceList::ModelTable(const LevelResource &resource, uint32 count) const
{
    const PlayerAsset &asset = player_lifecycle.asset;
    if (&resource == &asset.resource.desc.resource)
    {
        if (count > 2)
            abort();
        return asset.resource.models;
    }
    if (&resource == &asset.costume_snapshot.desc.resource)
    {
        if (count > 16)
            abort();
        return asset.costume_snapshot.models;
    }
    const LoadedArchiveFile &owner = AssetFile(resource.models);
    uint32 offset = resource.models - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || count > (owner.bytes - offset) / sizeof(uint32))
        abort();
    return (const uint32 *)(owner.data + offset);
}

ModelTextureFrame *LevelResourceList::FindModelTexture(uint32 address) const
{
    // a player face can reference an eye material from the level
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(ModelTextureFrame))
        return 0;
    return (ModelTextureFrame *)(owner.data + offset);
}

ModelTextureFrame &LevelResourceList::ModelTexture(uint32 address) const
{
    ModelTextureFrame *texture = FindModelTexture(address);
    if (!texture)
        abort();
    return *texture;
}

const ModelTextureFrame &LevelResourceList::AnimationFrame(const ModelTextureFrame &base, uint32 index) const
{
    const LoadedArchiveFile &player = player_lifecycle.asset.file;
    const LoadedArchiveFile &owner = (uintptr)&base - (uintptr)player.data < player.bytes ? player : file;
    uintptr offset = (uintptr)&base - (uintptr)owner.data;
    if (!owner.data || offset >= owner.bytes || owner.bytes - offset < sizeof(base))
        abort();
    // keep the wrapped frame displacement in the relocated file format
    uint32 material = owner.address + (uint32)offset;
    return ModelTexture(material + 0x10 + (index << 4));
}

const uint32 *LevelResourceList::VertexColors(const LevelModel &model) const
{
    const LoadedArchiveFile &owner = AssetFile(model.vertex_colors);
    uint32 offset = model.vertex_colors - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || model.vertex_count > (owner.bytes - offset) / sizeof(uint32))
        abort();
    return (const uint32 *)(owner.data + offset);
}

ModelFace *LevelResourceList::Faces(uint32 address, uint32 count) const
{
    if (count == 0)
        return 0;
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || count > (owner.bytes - offset) / sizeof(ModelFace))
        abort();
    return (ModelFace *)(owner.data + offset);
}

ModelVertex *LevelResourceList::Vertices(uint32 address, uint32 count) const
{
    if (!count)
        return 0;
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || count > (owner.bytes - offset) / sizeof(ModelVertex))
        abort();
    return (ModelVertex *)(owner.data + offset);
}

LevelModel &LevelResourceList::Model(uint32 address) const
{
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) || offset > owner.bytes || owner.bytes - offset < sizeof(LevelModel))
        abort();
    return *(LevelModel *)(owner.data + offset);
}

const LoadedArchiveFile &LevelResourceList::AssetFile(uint32 reference) const
{
    // costume patches can link the two archives, each reader validates its own span
    const LoadedArchiveFile &player = player_lifecycle.asset.file;
    return reference - player.address < player.bytes ? player : file;
}

LevelModelResource &LevelResourceList::ModelResource(uint32 address) const
{
    LevelModelResource *desc = player_lifecycle.asset.FindDescriptor(address);
    if (desc)
        return *desc;
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) || offset > owner.bytes || owner.bytes - offset < sizeof(LevelModelResource))
        abort();
    return *(LevelModelResource *)(owner.data + offset);
}

LevelResource *LevelResourceList::Resource(uint32 address) const
{
    LevelModelResource *desc = player_lifecycle.asset.FindDescriptor(address);
    if (desc)
        return &desc->resource;
    const LoadedArchiveFile &owner = AssetFile(address);
    uint32 offset = address - owner.address;
    if (!owner.data || (offset & 3) || offset > owner.bytes || owner.bytes - offset < sizeof(LevelResource))
        abort();
    return (LevelResource *)(owner.data + offset);
}

void NamedResourceTable::Populate()
{
    for (uint32 index = 0; index < ResourceCount; ++index)
    {
        uint32 resource = level_res.FindByName((const uint8 *)named_res_names[index]);
        values[index] = resource;
    }
    uint32 icon = Get(ResourceMapicon);
    if (icon == 0)
    {
        icon = level_res.FindByName((const uint8 *)"mapiconb");
        Set(ResourceMapicon, icon);
        if (icon == 0)
        {
            icon = level_res.FindByName((const uint8 *)"mapiconc");
            Set(ResourceMapicon, icon);
            if (icon == 0)
            {
                icon = level_res.FindByName((const uint8 *)"mapicond");
                Set(ResourceMapicon, icon);
            }
        }
    }
}

bool LevelResourceCursor::Next(uint32 sentinel, uint32 &address)
{
    if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(uint32))
        abort();
    address = *(const uint32 *)(file.data + offset);
    offset += sizeof(uint32);
    // zero entries are holes, only the table's own address ends the list
    return address != sentinel;
}

uint32 LevelResourceList::FindEntry(const uint8 *name, uint32 encoded_name) const
{
    uint32 table = game_progress.level_bindings.Level().resources;
    LevelResourceCursor cursor(file, table);
    for (;;)
    {
        uint32 address;
        if (!cursor.Next(table, address))
            return 0;
        if (address == 0)
            continue;
        const uint8 *candidate = Name(Resource(address)->name);
        if (name == 0)
            name = Name(encoded_name);
        if (memcmp(name, candidate, 8) == 0)
            return address;
    }
}

uint32 LevelResourceList::FindByCommandName(uint32 name) const
{
    return FindEntry(0, name);
}

uint32 LevelResourceList::FindByOptionalName(uint32 name) const
{
    if (name == 0)
        return 0;
    return FindByName(Name(name));
}

ObjectSlot *NamedResourceTable::Spawn(ObjectSlot *event_slot, NamedResourceSlot slot, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8002A6F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 resource = Get(slot);
    if (resource != 0)
        return ObjectPool::SpawnResourceObject(event_slot, resource, frame);
    return 0;
}

void NamedResourceTable::Clear()
{
    FUNCTION_MARKER(0x8003ac34, "SLUS_008.06");
    for (uint32 index = 0; index < ResourceCount; ++index)
    {
        values[index] = 0;
    }
}

struct PropertyCommandEntry
{
    uint8 name[9];
    uint32 command_words;
};

static const PropertyCommandEntry property_commands[19] = {
    {"xtrainfo", 2},
    {"whendie_", 3},
    {"noledge_", 2},
    {"noterain", 2},
    {"ranges__", 7},
    {"velocity", 3},
    {"wait4tl_", 2},
    {"aniwandr", 3},
    {"typename", 4},
    {"antgofrm", 3},
    {"time____", 3},
    {"radius__", 3},
    {"boxrange", 5},
    {"maxchild", 3},
    {"sigkeys_", 3},
    {"numcoll_", 3},
    {"unbrkble", 2},
    {"accl____", 3},
    {"________", 0},
};

uint32 LevelPropertyKey::SkipCommand(uint32 &cursor)
{
    FUNCTION_MARKER(0x80085b84, "SLUS_008.06");
    const LevelPropertyKey &key = ScriptCommand<LevelPropertyKey>(cursor);
    if (key.prefix == PropertyCommandPrefix)
    {
        cursor += 8;
        return 1;
    }
    if (key.prefix == PropertyValuePrefix || key.prefix == PropertyPointerPrefix || key.prefix == PropertyValuesPrefix)
    {
        cursor += 12;
        return 1;
    }
    for (uint32 index = 0; property_commands[index].command_words != 0; ++index)
    {
        const PropertyCommandEntry &entry = property_commands[index];
        if (key.Matches(entry.name))
        {
            cursor += entry.command_words << 2;
            return 1;
        }
    }
    return 0;
}

bool GameProgress::FindPropertyValue(uint32 commands, const uint8 *name, uint32 *value, const uint8 **res_name)
{
    FUNCTION_MARKER(0x80085ab0, "SLUS_008.06");
    this->property_lookup_exhausted = 0;
    if (commands == 0)
        return false;
    for (;;)
    {
        const LevelPropertyKey &key = ScriptCommand<LevelPropertyKey>(commands);
        if (key.IsEnd())
            return false;
        if (key.Matches(name))
        {
            // flag properties have no payload
            if (value)
                *value = ScriptCommand<LevelValueProperty>(commands).value;
            if (res_name)
                *res_name = level_res.Name(commands + (uint32)sizeof(LevelPropertyKey));
            return true;
        }
        if (!LevelPropertyKey::SkipCommand(commands))
        {
            this->property_lookup_exhausted = 1;
            return false;
        }
    }
}

void LevelPlacement::ProtectFromRemoval()
{
    flags |= 0x2000;
    if (object)
        object->state.render.flags |= 0x400;
}

void LevelPlacement::AllowRemoval()
{
    ObjectSlot *child = object;
    flags &= 0xffffdfff;
    if (child)
        child->state.render.flags &= 0xfffffbff;
}

void LevelPlacement::Disable(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800151D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 previous = flags;
    flags = previous | 0x80;
    ObjectSlot *recipient = object;
    if (recipient == 0 || (previous & 0x80) != 0)
        return;
    ObjectEventHandler target = recipient->state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(recipient, &game_progress, 22, 0, frame);
    }
}

void LevelPlacement::Enable(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015238, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 previous = flags;
    ObjectSlot *recipient = object;
    flags = previous & 0xffffff7f;
    if (recipient == 0 || (previous & 0x80) == 0)
        return;
    ObjectEventHandler target = recipient->state.render.event_handler;
    if (!target.Empty())
    {
        target.Invoke(recipient, &game_progress, 23, 0, frame);
    }
}

ObjectSlot *LevelPlacement::Spawn(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80029938, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 cur_flags = this->flags;
    uint32 original_res = this->resource;
    if ((cur_flags & 0x18) != 0)
        return this->object;
    if (original_res == 0)
        return 0;
    ObjectSlot *slot = ObjectPool::ForLevel().Acquire();
    if (!slot)
        return 0;
    slot->Initialize(original_res);
    uint32 anims = level_res.Resource(original_res)->anims;
    if (anims != 0 && slot->AllocateAnimation() == 0)
    {
        ObjectPool::ForLevel().Release(*slot);
        return 0;
    }
    cur_flags = this->flags;
    this->object = slot;
    this->flags = cur_flags | 8;
    ObjectRenderState &actor = slot->state.render;
    actor.placement = this;
    actor.custom_data = this->custom_data;
    actor.Place(*this);
    actor.InitializeExtents();
    uint32 desc = actor.resource;
    cur_flags = level_res.Resource(desc)->flags;
    if ((cur_flags & 0x100) != 0)
        slot->CreateObjectShadow(frame);
    actor.SetUnitScale();
    cur_flags = this->flags;
    if ((cur_flags & 0x200) != 0)
    {
        actor.flags |= 0x20000000;
    }
    cur_flags = this->flags;
    if ((cur_flags & 0x2000) != 0)
    {
        actor.flags |= 0x400;
    }
    desc = this->resource;
    cur_flags = level_res.Resource(desc)->flags;
    if ((cur_flags & 0x80) != 0)
    {
        actor.event_flags |= 8;
    }
    desc = this->resource;
    cur_flags = level_res.Resource(desc)->flags;
    if ((cur_flags & 0x800) != 0)
    {
        actor.flags |= 0x800;
    }
    if (slot->FindPaths(0) == 0)
    {
        cur_flags = actor.flags;
        actor.flags = (cur_flags & 0xfdffffff) | 0x100000;
    }
    uint32 component = this->rot_aux;
    actor.light_idx = (sint16)(component);
    ObjectPool::ForLevel().InsertInCategory(*slot);
    actor.event_handler = level_res.Resource(original_res)->Handler();
    desc = this->resource;
    cur_flags = level_res.Resource(desc)->flags;
    if ((cur_flags & 0x1000) != 0)
    {
        const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
        static const uint16 axis_extent[3][3] = {
            {0,     0,     0xff00},
            {0,     0x100, 0     },
            {0x100, 0,     0     },
        };
        uint16 lower[4];
        uint16 upper[4];
        uint16 upper_original[3];
        uint32 axis = 0;
        do
        {
            for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
            {
                uint32 axis_pos = (uint16)actor.pose.pos.component[component_idx];
                uint32 radius = axis_extent[axis][component_idx];
                lower[component_idx] = (uint16)(axis_pos - radius);
            }
            for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
            {
                uint32 axis_pos = (uint16)actor.pose.pos.component[component_idx];
                uint32 radius = axis_extent[axis][component_idx];
                upper[component_idx] = (uint16)(axis_pos + radius);
            }
            for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
            {
                upper_original[component_idx] = upper[component_idx];
            }
            col_state.TraceObjectTerrain(terrain, upper, lower, slot, frame);
            if (actor.surface.Present())
                break;
            col_state.TraceObjectTerrain(terrain, lower, upper_original, slot, frame);
            if (actor.surface.Present())
                break;
            axis += 1;
        } while (axis < 3);
    }
    slot->DispatchInitialization(frame);
    cur_flags = level_res.Resource(original_res)->event_flags;
    if ((cur_flags & 0x20000000) != 0)
        slot->RunEventScript(0x20000000, frame);
    return slot;
}

ObjectSlot *LevelPlacement::SpawnGroup(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002A930, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const PlacementGroup *list = this->grp;
    if (list == 0)
        return this->Spawn(frame);
    ObjectSlot *result = 0;
    uint32 remaining = list->count;
    uint32 index = 0;
    while (remaining != 0)
    {
        const PlacementGroup &members_grp = *list;
        if ((uint32)index >= members_grp.count)
            abort();
        LevelPlacement *entry = members_grp.members[index];
        ++index;
        if (entry != 0)
            result = entry->Spawn(frame);
        remaining -= 1;
    }
    return result;
}

uint32 LevelPlacement::SpawnIfNearby(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002AA0C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 desc = resource;
    uint32 squared[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 origin = (uint16)game_progress.camera_aim.position.component[axis];
        uint32 delta = (uint32)(sint16)(position[axis] - origin);
        squared[axis] = delta * delta;
    }
    uint32 result = squared[0] + squared[1];
    uint32 distance = result + squared[2];
    if (desc != 0)
    {
        uint32 radius = (uint32)level_res.Resource(desc)->activation_radius;
        uint32 limit = radius * radius;
        result = (sint32)distance < (sint32)limit ? 1 : 0;
        if (result != 0)
            return PackedObjectIdentity::From(this->SpawnGroup(frame)).identity;
    }
    return result;
}

uint32 LevelResourceList::StartPlacements(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002ab10, "SLUS_008.06");
    uint32 flags = game_progress.main_flags;
    uint32 frame = guest_stack - 0x20;
    if ((flags & 0x10) != 0)
        return flags & 0x10;
    uint32 count = Header().placement_count;
    for (uint32 i = 0; i < count; ++i)
    {
        LevelPlacement &entry = PlacementAt(i);
        uint32 desc = entry.resource;
        if (desc != 0)
        {
            ObjectEventHandler target = Resource(desc)->Handler();
            if (!target.Empty())
            {
                target.Invoke(0, &game_progress, 12, entry, frame);
            }
        }
    }
    return 0;
}

uint32 LevelResourceList::ResetPlacements(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002abb8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = Header().placement_count;
    for (uint32 i = 0; i < count; ++i)
    {
        LevelPlacement &entry = PlacementAt(i);
        uint32 desc = entry.resource;
        if (desc != 0)
        {
            ObjectEventHandler target = Resource(desc)->Handler();
            if (!target.Empty())
            {
                target.Invoke(0, &game_progress, 5, entry, frame);
            }
        }
    }
    return 0;
}

uint32 LevelResourceList::FindByName(const uint8 *name) const
{
    FUNCTION_MARKER(0x8003aa48, "SLUS_008.06");
    return name != 0 ? FindEntry(name, 0) : 0;
}

uint32 LevelResourceList::InitializeLinks(const LevelHeader &level, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8003aadc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    LevelResourceCursor cursor(file, level.resources);
    uint32 idx = 0;
    uint32 offset = level.name - file.address;
    while (offset < file.bytes && file.data[offset] != 0x5f)
    {
        file.data[offset] |= 0x20;
        ++idx;
        offset = level.name + idx - file.address;
    }
    if (offset >= file.bytes)
        abort();
    named_res.Populate();
    for (;;)
    {
        uint32 address;
        uint32 sentinel = level.resources;
        if (!cursor.Next(sentinel, address))
            return sentinel;
        if (address != 0)
        {
            LevelResource *resource = Resource(address);
            ObjectEventHandler target = level_code_registry.FindBehavior(Name(resource->behavior_name));
            level_code_registry.BindResource(*resource, target);
            if (!target.Empty())
            {
                target.Invoke(0, &game_progress, 15, address, frame);
            }
        }
    }
}

uint32 LevelResourceList::MarkActive(const LevelHeader &level) const
{
    FUNCTION_MARKER(0x8003ac68, "SLUS_008.06");
    LevelResourceCursor cursor(file, level.resources);
    for (;;)
    {
        uint32 address;
        if (!cursor.Next(level.resources, address))
            return address;
        if (address != 0)
        {
            LevelResource *resource = Resource(address);
            if ((resource->flags & 0x40000000) != 0)
                resource->flags |= 2;
        }
    }
}

uint32 LevelResourceList::LinkLevelResources(const LevelHeader &level, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8003acc8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    named_res.Clear();
    this->InitializeLinks(level, frame);
    return this->MarkActive(level);
}

PlatformMotion &LevelResourceList::Platform(uint32 payload)
{
    for (uint32 i = 0; i < platform_count; ++i)
    {
        if (platforms[i].command_payload == payload)
            return platforms[i];
    }
    const PlatformMotionRecord *rec = (const PlatformMotionRecord *)BehaviorData(payload, sizeof(PlatformMotionRecord), 4);
    if (!rec || platform_count >= platform_capacity)
        abort();
    PlatformMotion &motion = platforms[platform_count++];
    motion = PlatformMotion();
    motion.command_payload = payload;
    motion.tilt_limit = rec->tilt_limit;
    motion.speed_limit = rec->speed_limit;
    motion.mag = rec->mag;
    return motion;
}

PlatformMotion &PlatformMotion::Checked(PlatformMotion *motion)
{
    if (!motion)
        abort();
    return *motion;
}

const BarrelProfile &BarrelProfile::FromLevel(uint32 address)
{
    const BarrelProfile *value = (const BarrelProfile *)BehaviorData(address, sizeof(BarrelProfile), 4);
    if (!value)
        abort();
    return *value;
}

const BarrelPlacement &BarrelPlacement::FromLevel(uint32 address)
{
    const BarrelPlacement *value = (const BarrelPlacement *)BehaviorData(address, sizeof(BarrelPlacement), 2);
    if (!value)
        abort();
    return *value;
}

const BarrelBounds &BarrelBounds::FromLevel(uint32 address)
{
    const BarrelBounds *value = (const BarrelBounds *)BehaviorData(address + 4, sizeof(BarrelBounds), 2);
    if (!value)
        abort();
    return *value;
}

static uint8 *PlacementPositionStorage(uint32 address)
{
    uint8 *position = BehaviorData(address, 6, 1);
    if (!position)
        abort();
    return position;
}

void LevelPlacement::SavePosition() const
{
    if (restore_data)
        memmove(PlacementPositionStorage(restore_data), position, sizeof(position));
}

void LevelPlacement::RestorePositions(const char *behavior)
{
    const LevelHeader &level = game_progress.level_bindings.Level();
    uint32 count = level.placement_count;
    for (uint32 index = 0; index < count; ++index)
    {
        LevelPlacement &entry = level_res.PlacementAt(index);
        if (entry.resource && entry.restore_data)
        {
            const LevelResource &resource = *level_res.Resource(entry.resource);
            if (memcmp(level_res.Name(resource.behavior_name), behavior, 8) == 0)
                memmove(entry.position, PlacementPositionStorage(entry.restore_data), sizeof(entry.position));
        }
    }
}

uint32 LevelPlacement::ResetFlags()
{
    FUNCTION_MARKER(0x8002ac44, "SLUS_008.06");
    sint32 count = (sint32)game_progress.level_bindings.Level().placement_count;
    if (count <= 0)
        return level_res.file.address;
    for (sint32 index = 0; index < count; ++index)
    {
        LevelPlacement &placement = level_res.PlacementAt(index);
        uint32 flags = placement.flags;
        if ((flags & 0x10) != 0)
        {
            uint32 desc = placement.resource;
            if (desc != 0 && (level_res.Resource(desc)->flags & 0x100000) == 0)
                placement.flags = (flags & 0xffffffef) | 0x4000;
        }
    }
    return 0;
}

uint32 LevelPlacement::ResourceOrdinal() const
{
    FUNCTION_MARKER(0x80039DFC, "SLUS_008.06");
    const LevelHeader &level = game_progress.level_bindings.Level();
    uint32 count = 0;
    for (uint32 i = 0; i < level.placement_count; ++i)
    {
        const LevelPlacement &current = level_res.PlacementAt(i);
        if (&current == this)
            return count;
        if (current.resource == this->resource)
            ++count;
    }
    abort();
}

uint32 ObjectSlot::SetLevelCheckpoint(uint32 script)
{
    FUNCTION_MARKER(0x80039e48, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *settings = actor.placement;
    uint32 angle = (uint32)(sint32)(sint16)LevelPlacement::Checked(settings).rotation[2];
    uint32 cosine = FixedCosine(angle);
    uint32 offset = (uint32)((sint32)(cosine << 8) >> 12);
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    game_progress.level_bindings.Level().start_position[0] = (uint16)(position + offset);
    settings = actor.placement;
    angle = (uint32)(sint32)(sint16)LevelPlacement::Checked(settings).rotation[2];
    uint32 sine = FixedSine(angle);
    offset = (uint32)((sint32)(sine << 8) >> 12);
    position = (uint16)actor.pose.pos.xyz.y;
    game_progress.level_bindings.Level().start_position[1] = (uint16)(position + offset);
    position = (uint16)actor.pose.pos.xyz.z;
    game_progress.level_bindings.Level().start_position[2] = (uint16)(position);
    game_progress.level_bindings.Level().start_script = script;
    collectibles.SaveCheckpoint();
    return 0;
}

uint32 LevelModelResource::SelectDetailModel(sint16 model_idx, uint32 depth) const
{
    FUNCTION_MARKER(0x800338e4, "SLUS_008.06");
    uint32 index = (uint32)model_idx;
    uint32 thresholds = this->detail_thresholds;
    if (thresholds != 0)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = thresholds - file.address;
        if (!file.data || (offset & 1) != 0 || offset > file.bytes || file.bytes - offset < 2)
            abort();
        const uint16 *table = (const uint16 *)(file.data + offset);
        uint32 count = table[0];
        if (count > (file.bytes - offset - 2) / 2)
            abort();
        sint32 signed_depth = (sint32)(depth << 16) >> 16;
        for (uint32 step = 0; step < count; ++step)
        {
            if ((sint16)table[step + 1] >= signed_depth)
                break;
            index += (uint32)(sint16)this->resource.model_count;
        }
    }
    return this->resource.ModelEntry(index);
}
