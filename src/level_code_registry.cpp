#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "level_code_registry.h"
#include "game_functions.h"
#include "archive_queue.h"
#include "voice_stream.h"

// original module sizes preserve allocation offsets used by event tokens
namespace
{
const LevelBehaviorDefinition ice_cube = {"icecube_", 2805, IceCubeState::HandleEvent, 0};
const LevelBehaviorDefinition fish = {"fish____", 2884, FishState::HandleEvent, 0};
const LevelBehaviorDefinition gatgun = {"gatgun__", 3049, GatgunState::HandleEvent, 0};
const LevelBehaviorDefinition kanga = {"kanga___", 5284, KangaState::HandleEvent, 0};
const LevelBehaviorDefinition morph_face = {"morface_", 1972, MorphFaceState::HandleEvent, 0};
const LevelBehaviorDefinition burro = {"burro___", 7712, BurroState::HandleEvent, 0};
const LevelBehaviorDefinition animated_gun = {"anigunt_", 3601, AnimatedGunState::HandleEvent, 0};
const LevelBehaviorDefinition door = {"door____", 3672, DoorState::HandleEvent, 0};
const LevelBehaviorDefinition bouncer = {"bouncer_", 2968, BouncerState::HandleEvent, 0};
const LevelBehaviorDefinition chest = {"schest__", 1484, ChestState::HandleEvent, 0};
const LevelBehaviorDefinition dual_shot_cowboy = {"cowboy__", 3916, DualShotCowboyState::HandleEvent, 0};
const LevelBehaviorDefinition barrel = {"barrel__", 5265, BarrelState::HandleEvent, 0};
const LevelBehaviorDefinition fire_emitter = {"ebfire__", 1093, FireEmitterState::HandleEvent, 0};
const LevelBehaviorDefinition stationary_cannon = {"scannon_", 3636, StationaryCannon::HandleEvent, 0};
const LevelBehaviorDefinition cowboy = {"cowboyb_", 3212, CowboyState::HandleEvent, 0};
const LevelBehaviorDefinition snow_weapon = {"snow96w_", 1980, SnowWeaponState::HandleEvent, 0};
const LevelBehaviorDefinition object_generator = {"egen____", 1349, ObjectGeneratorState::HandleEvent, 0};
const LevelBehaviorDefinition snowboard = {"snwboard", 7036, 0, SnowboardState::HandleEvent};
const LevelBehaviorDefinition tumble = {"tumble__", 2352, TumbleState::HandleEvent, 0};
const LevelBehaviorDefinition rahstaf = {"rahstaf_", 436, RahstafState::HandleEvent, 0};
const LevelBehaviorDefinition attachment = {"attach__", 320, AttachmentState::HandleEvent, 0};
const LevelBehaviorDefinition countdown = {"ctimer__", 2073, CountdownState::HandleEvent, 0};
const LevelBehaviorDefinition tilting_platform = {"funplat_", 2420, TiltingPlatform::HandleEvent, 0};
const LevelBehaviorDefinition suction = {"sucky___", 1140, SuctionState::HandleEvent, 0};
const LevelBehaviorDefinition effect_generator = {"fxgen___", 2572, EffectGeneratorState::HandleEvent, 0};
const LevelBehaviorDefinition camel = {"camel___", 6440, CamelState::HandleEvent, 0};
const LevelBehaviorDefinition plank = {"plank___", 1528, PlankState::HandleEvent, 0};
const LevelBehaviorDefinition tank = {"tank____", 6225, TankState::HandleEvent, 0};
const LevelBehaviorDefinition tracker = {"tracker_", 1560, TrackerState::HandleEvent, 0};
const LevelBehaviorDefinition guy = {"guy_____", 7084, GuyState::HandleEvent, 0};
const LevelBehaviorDefinition chicken = {"chicken_", 3478, ChickenState::HandleEvent, 0};
const LevelBehaviorDefinition teeter = {"teeter__", 1048, TeeterState::HandleEvent, 0};
const LevelBehaviorDefinition spinning_platform = {"spnplat_", 1733, SpinningPlatformState::HandleEvent, 0};
const LevelBehaviorDefinition hank = {"hank____", 35481, HankBehavior::HandleEvent, 0};
const LevelBehaviorDefinition shittrn = {"shittrn_", 348, ObjectSlot::HandleShittrnEvent, 0};
const LevelBehaviorDefinition clacker = {"clacker_", 336, ClackerState::HandleEvent, 0};
const LevelBehaviorDefinition litball = {"litball_", 941, LitballState::HandleEvent, 0};
const LevelBehaviorDefinition crumbling_platform = {"crmbplt_", 2236, CrumblingPlatformState::HandleEvent, 0};
const LevelBehaviorDefinition bird = {"bird____", 7648, BirdState::HandleEvent, 0};
const LevelBehaviorDefinition monster_debug = {"mstrdbg_", 35850, MonsterState::DebugHandleEvent, 0};
const LevelBehaviorDefinition zipline = {"zipline_", 708, ZiplineState::HandleEvent, 0};
const LevelBehaviorDefinition pirate = {"pirate__", 6320, PirateState::HandleEvent, 0};
const LevelBehaviorDefinition intro_actor = {"rezntro_", 1856, IntroActor::HandleEvent, 0};
const LevelBehaviorDefinition pongball = {"pongball", 1608, PongballState::HandleEvent, 0};
const LevelBehaviorDefinition spit_projectile = {"gxspit__", 1768, SpitProjectileState::HandleEvent, 0};
const LevelBehaviorDefinition fragment = {"chunky__", 3948, FragmentState::HandleEvent, 0};
const LevelBehaviorDefinition wakball = {"wakball_", 2604, WakballState::HandleEvent, 0};
const LevelBehaviorDefinition breakable_block = {"brkblok_", 5568, BreakableBlockState::HandleEvent, 0};
const LevelBehaviorDefinition scrank = {"scrank__", 908, ScrankState::HandleEvent, 0};
const LevelBehaviorDefinition shooter = {"shooter_", 4556, ShooterState::HandleEvent, 0};
const LevelBehaviorDefinition falling_object = {"fallobj_", 1804, FallingObjectState::HandleEvent, 0};
const LevelBehaviorDefinition santa = {"santa___", 3781, SantaState::HandleEvent, 0};
const LevelBehaviorDefinition boinger = {"boinger_", 1736, BoingerState::HandleEvent, 0};
const LevelBehaviorDefinition looky = {"looky___", 1444, LookyState::HandleEvent, 0};
const LevelBehaviorDefinition cover = {"covrobj_", 1280, CoverState::HandleEvent, 0};
const LevelBehaviorDefinition allwhack = {"allwhack", 5145, AllwhackState::HandleEvent, 0};
const LevelBehaviorDefinition water_fan = {"waterfan", 2888, WaterFanState::HandleEvent, 0};
const LevelBehaviorDefinition alfred = {"alfred__", 1480, AlfredState::HandleEvent, 0};
const LevelBehaviorDefinition bomber = {"bomber__", 4541, BomberState::HandleEvent, 0};
const LevelBehaviorDefinition cactus = {"cactus__", 2720, CactusState::HandleEvent, 0};
const LevelBehaviorDefinition hitchup = {"hitchup_", 1444, HitchupState::HandleEvent, 0};
const LevelBehaviorDefinition utaker = {"utaker__", 3661, UtakerState::HandleEvent, 0};
const LevelBehaviorDefinition airpod = {"airpod__", 1628, AirpodState::HandleEvent, 0};
const LevelBehaviorDefinition bomb_timer = {"btimer__", 1849, BombTimerState::HandleEvent, 0};
const LevelBehaviorDefinition fall_generator = {"fallgen_", 1156, FallGeneratorState::HandleEvent, 0};
const LevelBehaviorDefinition monster = {"monster_", 32452, MonsterState::HandleEvent, 0};
const LevelBehaviorDefinition logo = {"g3logo__", 1300, LogoState::HandleEvent, 0};
const LevelBehaviorDefinition chunk = {"chunk___", 2841, ChunkState::HandleEvent, 0};
const LevelBehaviorDefinition vault = {"valtcode", 1788, 0, VaultState::HandleEvent};
const LevelBehaviorDefinition cannon_ball = {"canball_", 1824, CannonBallState::HandleEvent, 0};
const LevelBehaviorDefinition launcher = {"launcher", 2733, LauncherState::HandleEvent, 0};
const LevelBehaviorDefinition proximity = {"proxsig_", 1308, 0, ProximityState::HandleEvent};
const LevelBehaviorDefinition coin = {"coin____", 1401, ObjectSlot::HandleCoinEvent, 0};
const LevelBehaviorDefinition gator = {"gator___", 7341, GatorState::HandleEvent, 0};
const LevelBehaviorDefinition leaf_generator = {"leafgen_", 1909, LeafGeneratorState::HandleEvent, 0};
const LevelBehaviorDefinition animated_bomb = {"anibomb_", 2281, AnimatedBombState::HandleEvent, 0};
const LevelBehaviorDefinition gang_cannon = {"gngcan__", 2140, GangCannonState::HandleEvent, 0};
const LevelBehaviorDefinition fan = {"fan_____", 4948, FanState::HandleEvent, 0};
const LevelBehaviorDefinition lenny_b = {"lennyb__", 4420, LennyBState::HandleEvent, 0};
const LevelBehaviorDefinition cannon_shell = {"canbalb_", 1041, 0, CannonShell::HandleEvent};
const LevelBehaviorDefinition missile = {"missile_", 1251, MissileState::HandleEvent, 0};
const LevelBehaviorDefinition transformer = {"tformr__", 3580, TransformerState::HandleEvent, 0};
} // namespace

bool LevelBehaviorDefinition::IsProjectile() const
{
    return this == &cannon_ball || this == &cannon_shell || this == &spit_projectile || this == &missile || this == &pongball || this == &litball || this == &wakball || this == &animated_bomb;
}

static const uint32 rec_bytes = 24;

struct LevelBehaviorSet
{
    enum
    {
        max_behaviors = 19
    };

    uint32 level_hash;
    uint32 peak_span;
    const LevelBehaviorDefinition *behaviors[max_behaviors];

    uint32 Count() const
    {
        uint32 count = 0;
        while (count < max_behaviors && behaviors[count])
        {
            ++count;
        }
        return count;
    }

    // include the terminating record and the trailing word
    uint32 RetainedSpan() const
    {
        uint32 count = Count();
        uint32 bytes = (count + 1) * rec_bytes + 4;
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 size = behaviors[i]->AlignedSize();
            if (!size || bytes > peak_span || size > peak_span - bytes)
                abort();
            bytes += size;
        }
        return bytes;
    }
};

static const LevelBehaviorSet behavior_sets[] = {
    // oz01.drm
    {0x1a78c174, 94208,  {&coin, &cannon_shell, &fragment, &tracker, &monster_debug, &object_generator, &monster, &stationary_cannon}                                                                                                                 },
    // mob01.drm
    {0x1d82b152, 88064,  {&chunk, &fragment, &cannon_ball, &cover, &spit_projectile, &coin, &fish, &gang_cannon, &hank, &lenny_b, &boinger, &gatgun, &attachment, &chicken, &shooter, &tumble, &alfred, &zipline}                                     },
    // war01.drm
    {0x1d84f784, 77824,  {&fragment, &spit_projectile, &cannon_shell, &cannon_ball, &litball, &boinger, &coin, &fall_generator, &gatgun, &tank, &object_generator, &hank, &shooter, &alfred}                                                          },
    // roo11.drm
    {0x1d86321e, 20480,  {&coin, &fragment, &alfred, &countdown, &kanga}                                                                                                                                                                              },
    // fly77.drm
    {0x1d86c165, 8192,   {&logo, &intro_actor}                                                                                                                                                                                                        },
    // clue1.drm
    {0x1e8ac0ad, 67584,  {&fragment, &tracker, &hank, &suction, &coin, &looky, &countdown, &fish, &bouncer, &alfred, &water_fan}                                                                                                                      },
    // akuj1.drm
    {0x1e8b2163, 16384,  {&coin, &ice_cube, &spit_projectile, &cover, &alfred, &bomb_timer, &clacker}                                                                                                                                                 },
    // city1.drm
    {0x1e8dcbfa, 90112,  {&spit_projectile, &cannon_ball, &wakball, &fragment, &boinger, &bomber, &hank, &coin, &countdown, &fan, &tumble, &bird, &alfred, &breakable_block}                                                                          },
    // dsnw1.drm
    {0x1e8e5bee, 63488,  {&coin, &hank, &countdown, &chicken, &effect_generator, &snowboard}                                                                                                                                                          },
    // myth2.drm
    {0x1e8f94ef, 135168, {&fragment, &ice_cube, &spit_projectile, &boinger, &breakable_block, &coin, &crumbling_platform, &countdown, &fan, &bird, &teeter, &hank, &barrel, &chicken, &leaf_generator, &effect_generator, &monster, &shittrn, &alfred}},
    // joyz1.drm
    {0x1e915807, 16384,  {&coin, &bomb_timer, &boinger, &tilting_platform, &fish}                                                                                                                                                                     },
    // tank11.drm
    {0x2091d12a, 61440,  {&coin, &fragment, &cannon_shell, &countdown, &tank, &hank}                                                                                                                                                                  },
    // snow96.drm
    {0x209828fb, 90112,  {&pongball, &fragment, &cannon_ball, &hank, &launcher, &coin, &proximity, &fish, &snow_weapon, &chicken, &santa, &barrel, &effect_generator, &snowboard, &shittrn, &alfred}                                                  },
    // beane1.drm
    {0x21942000, 67584,  {&fragment, &suction, &bird, &chicken, &coin, &countdown, &monster, &boinger, &tilting_platform, &alfred, &attachment}                                                                                                       },
    // anime1.drm
    {0x2196f1dd, 79872,  {&fragment, &tracker, &alfred, &animated_bomb, &fan, &animated_gun, &proximity, &spinning_platform, &coin, &chicken, &hank, &fish, &transformer}                                                                             },
    // fired1.drm
    {0x2196fd40, 26624,  {&coin, &alfred, &bomb_timer, &clacker, &boinger, &allwhack, &fan, &chicken}                                                                                                                                                 },
    // burro1.drm
    {0x219cfe4f, 24576,  {&coin, &fragment, &burro, &chicken, &countdown}                                                                                                                                                                             },
    // gtown1.drm
    {0x219de2ae, 79872,  {&coin, &cover, &spit_projectile, &tracker, &cannon_ball, &chicken, &cowboy, &hank, &door, &gatgun, &hitchup, &barrel, &bouncer, &tumble}                                                                                    },
    // gtown2.drm
    {0x219e0295, 98304,  {&animated_bomb, &fragment, &cannon_ball, &cactus, &pongball, &burro, &bird, &chicken, &coin, &dual_shot_cowboy, &tilting_platform, &fire_emitter, &hitchup, &hank, &bouncer, &utaker, &alfred}                              },
    // wwgex1.drm
    {0x219e7686, 40960,  {&coin, &monster}                                                                                                                                                                                                            },
    // gator13.drm
    {0x23a0ee47, 26624,  {&coin, &alfred, &fragment, &countdown, &fish, &gator}                                                                                                                                                                       },
    // water16.drm
    {0x23a26b5d, 26624,  {&coin, &fragment, &alfred, &cannon_shell, &airpod, &clacker, &fish, &barrel, &bomb_timer}                                                                                                                                   },
    // egypt01.drm
    {0x23a2cc76, 55296,  {&animated_bomb, &guy, &falling_object, &cover, &spit_projectile, &fragment, &camel, &allwhack, &coin, &fire_emitter, &tilting_platform, &fall_generator, &rahstaf, &bird, &alfred, &morph_face}                             },
    // pirate45.drm
    {0x26af00e9, 45056,  {&fragment, &cannon_shell, &coin, &plank, &bird, &pirate, &tumble, &barrel, &stationary_cannon, &chest, &scrank, &alfred, &zipline}                                                                                          },
    // gexcave5.drm
    {0x27b4294b, 73728,  {&vault, &fragment, &coin, &fish, &allwhack, &bird, &hitchup, &hank, &chest, &shittrn, &teeter}                                                                                                                              },
    // gexcave6.drm
    {0x27b44906, 63488,  {&fragment, &coin, &hank, &allwhack, &effect_generator, &alfred, &vault}                                                                                                                                                     },
    // gexcave7.drm
    {0x27b4697d, 57344,  {&vault, &fragment, &chicken, &coin, &boinger, &hank}                                                                                                                                                                        },
    // gexcave8.drm
    {0x27b48964, 75776,  {&vault, &fragment, &coin, &countdown, &gatgun, &boinger, &attachment, &chicken, &tumble, &bird, &hank}                                                                                                                      },
    // endboss1.drm
    {0x27b5b463, 61440,  {&coin, &missile, &animated_bomb, &chunk, &spit_projectile, &fragment, &proximity, &monster, &animated_gun, &alfred}                                                                                                         },
};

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

void LevelCodeRegistry::DetachResources()
{
    header = 0;
    first_behavior = 0;
    link_count = 0;
}

void LevelCodeRegistry::BindResource(const LevelResource &resource, ObjectEventHandler handler)
{
    for (uint32 i = 0; i < link_count; ++i)
    {
        if (links[i].resource == &resource)
        {
            links[i].handler = handler;
            return;
        }
    }
    if (link_count >= sizeof(links) / sizeof(links[0]))
        Fail("too many level resources", link_count);
    links[link_count].resource = &resource;
    links[link_count].handler = handler;
    ++link_count;
}

ObjectEventHandler LevelCodeRegistry::ResourceHandler(const LevelResource &resource) const
{
    for (uint32 i = 0; i < link_count; ++i)
    {
        if (links[i].resource == &resource)
            return links[i].handler;
    }
    return ObjectEventHandler::None();
}

bool LevelCodeRegistry::Overlaps(uint32 range0, uint32 range0_bytes, uint32 range1, uint32 range1_bytes)
{
    return range0_bytes != 0 && range1_bytes != 0 && (range0 - range1 < range1_bytes || range1 - range0 < range0_bytes);
}

void *LevelEventEntry::operator new(size_t size)
{
    void *storage = malloc(size);
    if (!storage)
        abort();
    return storage;
}

void LevelEventEntry::operator delete(void *storage)
{
    free(storage);
}

LevelCodeRegistry::~LevelCodeRegistry()
{
    while (entries)
    {
        LevelEventEntry *entry = entries;
        entries = entry->next;
        delete entry;
    }
}

void LevelCodeRegistry::Unlink(LevelEventEntry *&link)
{
    LevelEventEntry *entry = link;
    link = entry->next_active;
    entry->next_active = 0;
    entry->binding = LevelCodeBinding();
}

void LevelCodeRegistry::Reset()
{
    DetachResources();
    while (active)
    {
        Unlink(active);
    }
}

void LevelCodeRegistry::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0 || !active)
        return;
    uint32 offset = address - game_progress.mempack.base;
    LevelEventEntry **link = &active;
    while (*link)
    {
        const LevelCodeBinding &binding = (*link)->binding;
        if (Overlaps(offset, bytes, binding.code_offset, binding.code_bytes) || Overlaps(offset, bytes, binding.rec_offset, binding.last_rec ? 2 * rec_bytes : rec_bytes))
            Unlink(*link);
        else
            link = &(*link)->next_active;
    }
}

void LevelCodeRegistry::Pop(uint32 prev_depth)
{
    if (prev_depth == 0)
        return;
    LevelEventEntry **link = &active;
    while (*link)
    {
        if ((*link)->binding.allocation_depth >= prev_depth)
            Unlink(*link);
        else
            link = &(*link)->next_active;
    }
}

LevelHeader &LevelCodeRegistry::BindLevel(const LoadedArchiveFile &level, const uint8 *drm, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002c704, "SLUS_008.06");
    uint32 hash = ArchiveDirectoryState::HashName(drm);
    const LevelBehaviorSet *set = 0;
    for (uint32 i = 0; i < sizeof(behavior_sets) / sizeof(behavior_sets[0]); ++i)
    {
        if (behavior_sets[i].level_hash == hash)
        {
            set = &behavior_sets[i];
            break;
        }
    }
    if (!set)
        Fail("unknown level behavior set", hash);
    if (level.bytes < sizeof(LevelHeader) || (level.address & 3) != 0)
        Fail("invalid level header", level.address);

    // preserve loading frames and address allocation without reading executable bytes
    uint32 load_frame = guest_stack - 0x18 - 0x30 - 0x40;
    while (voice_stream.phase != 0)
    {
        voice_stream.Update();
    }
    uint32 base = game_progress.mempack.Allocate(set->peak_span);
    uint32 request = archive_queue.QueueBarrier();
    game_progress.WaitForArchiveRead(request, load_frame);
    game_progress.mempack.Release(set->peak_span - set->RetainedSpan());
    DetachResources();
    header = (LevelHeader *)level.data;
    Register(*set, base, game_progress.mempack.depth);
    (uint32) DrawSync(0);
    EnterGameCriticalSection();
    FlushCache();
    ExitGameCriticalSection();
    return *header;
}

void LevelCodeRegistry::Register(const LevelBehaviorSet &set, uint32 base, uint32 allocation_depth)
{
    MemPack &pack = game_progress.mempack;
    uint32 root = base - pack.base;
    uint32 end = pack.Cursor(allocation_depth) - pack.base;
    uint32 count = set.Count();
    uint32 span = set.RetainedSpan();
    if (!count || (base & 3) || root > end || end > pack.capacity || span > end - root)
        Fail("invalid behavior allocation", base);
    LevelCodeBinding pending[LevelBehaviorSet::max_behaviors];
    uint32 offset = root + (count + 1) * rec_bytes;
    for (uint32 idx = 0; idx < count; ++idx)
    {
        LevelCodeBinding &binding = pending[idx];
        binding.definition = set.behaviors[idx];
        memcpy(binding.behavior.name, binding.definition->name, sizeof(binding.behavior.name));
        binding.last_rec = idx + 1 == count;
        binding.code_offset = offset;
        ObjectEventHandler handler = {ObjectEventHandler::level_module, EntryForAllocation(binding.code_offset)};
        binding.behavior.handler = handler;
        binding.code_bytes = binding.definition->code_bytes;
        offset += binding.definition->AlignedSize();
        binding.rec_offset = root + idx * rec_bytes;
        binding.allocation_depth = allocation_depth;
        if (binding.definition->stateful_event)
        {
            binding.owner.Initialize();
            // the shell sweep loads the relocated callback bits into GTE control register 4
            if (binding.definition->stateful_event == CannonShell::HandleEvent)
                binding.owner.State().shell_proj_word = binding.behavior.handler.Token() + 0x27c;
        }
    }
    for (uint32 i = 0; i < count; ++i)
    {
        InvalidateSpan(base + (pending[i].code_offset - root), pending[i].code_bytes);
        InvalidateSpan(base + i * rec_bytes, rec_bytes);
    }
    first_behavior = pending[0].behavior.handler.entry;
    LevelEventEntry **tail = &active;
    while (*tail)
    {
        tail = &(*tail)->next_active;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        LevelEventEntry *entry = pending[i].behavior.handler.entry;
        if (!entry || entry->binding.code_bytes)
            Fail("invalid behavior entry", pending[i].behavior.handler.Token());
        entry->binding = pending[i];
        *tail = entry;
        tail = &entry->next_active;
    }
}

uint32 LevelCodeBinding::Invoke(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack) const
{
    if (definition && definition->native_event)
        return definition->native_event(event_slot, game, message, event_data, guest_stack);
    if (definition && definition->stateful_event)
        return definition->stateful_event(event_slot, game, message, event_data, owner.State(), guest_stack);
#ifndef NDEBUG
    fprintf(stderr, "G3 unresolved level behavior %.8s\n", definition ? definition->name : "<none>");
#endif
    abort();
}

LevelEventEntry *LevelCodeRegistry::FindActiveEntry(uint32 token) const
{
    for (LevelEventEntry *entry = active; entry; entry = entry->next_active)
    {
        if (entry->binding.behavior.handler.Token() == token)
            return entry;
    }
    return 0;
}

LevelEventEntry *LevelCodeRegistry::EntryForAllocation(uint32 offset)
{
    for (LevelEventEntry *entry = entries; entry; entry = entry->next)
    {
        if (entry->offset == offset)
            return entry;
    }
    LevelEventEntry *entry = new LevelEventEntry;
    entry->offset = offset;
    entry->next = entries;
    entry->next_active = 0;
    entries = entry;
    return entry;
}

const LevelCodeBinding *ObjectEventHandler::Binding() const
{
    return entry && entry->binding.code_bytes ? &entry->binding : 0;
}

void LevelEventOwner::Release()
{
    if (instance && --instance->references == 0)
        free(instance);
    instance = 0;
}

void LevelEventOwner::Initialize()
{
    Release();
    instance = (Instance *)malloc(sizeof(Instance));
    if (!instance)
        abort();
    instance->references = 1;
    instance->state.vault_buttons = 0;
    instance->state.proximity_script = 0;
    instance->state.shell_proj_word = 0;
    instance->state.snowboard_sound.Clear();
}

LevelEventOwner::LevelEventOwner(const LevelEventOwner &other) : instance(other.instance)
{
    if (instance)
        ++instance->references;
}

LevelEventOwner &LevelEventOwner::operator=(const LevelEventOwner &other)
{
    if (instance != other.instance)
    {
        Release();
        instance = other.instance;
        if (instance)
            ++instance->references;
    }
    return *this;
}

const LevelBehaviorRecord &LevelCodeRegistry::Behavior(uint32 ordinal)
{
    static const LevelBehaviorRecord builtins[builtin_count + 1] = {
        {{'d', 'e', 'r', 'e', 'z', '_', '_', '_'}, {ObjectEventHandler::on_timed_tex, 0},      1 },
        {{'e', 't', 'v', 'b', 'u', 't', 'n', '_'}, {ObjectEventHandler::on_parent_contact, 0}, 2 },
        {{'g', 'e', 'n', 'e', 'r', 'i', 'c', '_'}, {ObjectEventHandler::on_generic_object, 0}, 3 },
        {{'g', 'e', 'n', 'g', 'e', 'n', '_', '_'}, {ObjectEventHandler::on_generator, 0},      4 },
        {{'m', 'o', 'r', 'p', 'h', '_', '_', '_'}, {ObjectEventHandler::on_morph, 0},          5 },
        {{'p', 'o', 'w', 'e', 'r', 't', 'v', '_'}, {ObjectEventHandler::on_power_tv, 0},       6 },
        {{'p', 't', 'b', 'u', 'g', '_', '_', '_'}, {ObjectEventHandler::on_ptbug, 0},          7 },
        {{'r', 'e', 'm', 'r', 'e', 'd', '_', '_'}, {ObjectEventHandler::on_r_remote, 0},       8 },
        {{'r', 'e', 'w', 'a', 'r', 'd', '_', '_'}, {ObjectEventHandler::on_pickup_effect, 0},  9 },
        {{'s', 't', 'a', 'r', 'z', '_', '_', '_'}, {ObjectEventHandler::on_stars, 0},          10},
        {{'t', 'v', 'e', 'n', 'd', '_', '_', '_'}, {ObjectEventHandler::on_end_tv, 0},         11},
        {{'c', 'h', 'a', 'n', 'g', 'e', 'x', '_'}, {ObjectEventHandler::on_costume_change, 0}, 12},
        {{'c', 'o', 'l', 'l', 'e', 'c', 't', '_'}, {ObjectEventHandler::on_collectible, 0},    13},
        {{'l', 'v', 'l', 't', 'v', '_', '_', '_'}, {ObjectEventHandler::on_level_tv, 0},       14},
        {{'s', 'p', 'i', 't', 'p', 'o', 'w', 'r'}, {ObjectEventHandler::on_spit_power, 0},     15},
        {{0},                                      {ObjectEventHandler::empty, 0},             0 },
    };
    if (ordinal != 0 && ordinal <= builtin_count)
        return builtins[ordinal - 1];
    for (LevelEventEntry *entry = active; entry; entry = entry->next_active)
    {
        const LevelCodeBinding &binding = entry->binding;
        if (binding.behavior.ordinal == 0)
            continue;
        if (ordinal == binding.behavior.ordinal)
            return binding.behavior;
        if (binding.last_rec && ordinal == binding.behavior.ordinal + 1)
            return builtins[builtin_count];
    }
    Fail("unregistered behavior ordinal", ordinal);
    abort();
}

uint32 LevelCodeRegistry::LinkRecords()
{
    FUNCTION_MARKER(0x80039884, "SLUS_008.06");
    uint32 offset = first_behavior->binding.rec_offset;
    uint32 count = 0;
    for (LevelEventEntry *entry = active; entry; entry = entry->next_active)
    {
        LevelCodeBinding &binding = entry->binding;
        if ((!count && entry != first_behavior) || binding.rec_offset != offset)
        {
            binding.behavior.ordinal = 0;
            continue;
        }
        ++count;
        binding.behavior.ordinal = builtin_count + count;
        if (binding.last_rec)
            return (uint32)(sint32)(sint16)(count & 0xffff);
        offset += rec_bytes;
    }
    Fail("unregistered level behavior", offset);
    abort();
}

uint32 LevelCodeRegistry::LinkBehaviors(LevelHeader &level)
{
    FUNCTION_MARKER(0x80039a3c, "SLUS_008.06");
    if (header != &level || !first_behavior || !first_behavior->binding.code_bytes)
        Fail("missing level behaviors", 0);
    uint32 records = game_progress.mempack.base + first_behavior->binding.rec_offset;
    LinkRecords();
    return records;
}

uint32 LevelCodeRegistry::StartBehaviors(const LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039aa4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 rec = header == &level ? 1 : 0;
    uint32 result = game_progress.main_flags & 0x10;
    if (result != 0)
        return result;
    while (rec != 0)
    {
        ObjectEventHandler handler = Behavior(rec).handler;
        result = handler.Token();
        if (handler.Empty())
            break;
        result = handler.Invoke(0, &game_progress, 10, 0, frame);
        rec = Behavior(rec).ordinal + 1;
    }
    return result;
}

void LevelCodeRegistry::StopBehaviors(const LevelHeader &level, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80039b18, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 rec = header == &level ? 1 : 0;
    while (rec != 0)
    {
        ObjectEventHandler handler = Behavior(rec).handler;
        if (handler.Empty())
            break;
        handler.Invoke(0, &game_progress, 11, 0, frame);
        rec = Behavior(rec).ordinal + 1;
    }
}

ObjectEventHandler LevelCodeRegistry::FindBehavior(const uint8 *name)
{
    FUNCTION_MARKER(0x80039b78, "SLUS_008.06");
    uint32 rec = header == &game_progress.level_bindings.Level() ? 1 : 0;
    while (rec != 0)
    {
        const LevelBehaviorRecord &behavior = Behavior(rec);
        if (behavior.handler.Empty())
            return ObjectEventHandler::None();
        if (memcmp(behavior.name, name, sizeof(behavior.name)) == 0)
            return behavior.handler;
        rec = behavior.ordinal + 1;
    }
    return ObjectEventHandler::None();
}
