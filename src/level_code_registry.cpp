#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "level_code_registry.h"
#include "game_functions.h"
#include "archive_queue.h"
#include "voice_stream.h"

// indexed by the reviewed code and relocation identity of each archive record
static const LevelBehaviorDefinition level_behaviors[] = {
    {"icecube_", IceCubeState::HandleEvent,           0                          },
    {"fish____", FishState::HandleEvent,              0                          },
    {"gatgun__", GatgunState::HandleEvent,            0                          },
    {"kanga___", KangaState::HandleEvent,             0                          },
    {"morface_", MorphFaceState::HandleEvent,         0                          },
    {"burro___", BurroState::HandleEvent,             0                          },
    {"anigunt_", AnimatedGunState::HandleEvent,       0                          },
    {"door____", DoorState::HandleEvent,              0                          },
    {"bouncer_", BouncerState::HandleEvent,           0                          },
    {"schest__", ChestState::HandleEvent,             0                          },
    {"cowboy__", DualShotCowboyState::HandleEvent,    0                          },
    {"barrel__", BarrelState::HandleEvent,            0                          },
    {"ebfire__", FireEmitterState::HandleEvent,       0                          },
    {"scannon_", StationaryCannon::HandleEvent,       0                          },
    {"cowboyb_", CowboyState::HandleEvent,            0                          },
    {"snow96w_", SnowWeaponState::HandleEvent,        0                          },
    {"egen____", ObjectGeneratorState::HandleEvent,   0                          },
    {"snwboard", 0,                                   SnowboardState::HandleEvent},
    {"tumble__", TumbleState::HandleEvent,            0                          },
    {"rahstaf_", RahstafState::HandleEvent,           0                          },
    {"attach__", AttachmentState::HandleEvent,        0                          },
    {"ctimer__", CountdownState::HandleEvent,         0                          },
    {"funplat_", TiltingPlatform::HandleEvent,        0                          },
    {"sucky___", SuctionState::HandleEvent,           0                          },
    {"fxgen___", EffectGeneratorState::HandleEvent,   0                          },
    {"camel___", CamelState::HandleEvent,             0                          },
    {"plank___", PlankState::HandleEvent,             0                          },
    {"tank____", TankState::HandleEvent,              0                          },
    {"tracker_", TrackerState::HandleEvent,           0                          },
    {"guy_____", GuyState::HandleEvent,               0                          },
    {"chicken_", ChickenState::HandleEvent,           0                          },
    {"teeter__", TeeterState::HandleEvent,            0                          },
    {"spnplat_", SpinningPlatformState::HandleEvent,  0                          },
    {"hank____", HankBehavior::HandleEvent,           0                          },
    {"shittrn_", ObjectSlot::HandleShittrnEvent,      0                          },
    {"clacker_", ClackerState::HandleEvent,           0                          },
    {"litball_", LitballState::HandleEvent,           0                          },
    {"crmbplt_", CrumblingPlatformState::HandleEvent, 0                          },
    {"bird____", BirdState::HandleEvent,              0                          },
    {"mstrdbg_", MonsterState::DebugHandleEvent,      0                          },
    {"zipline_", ZiplineState::HandleEvent,           0                          },
    {"pirate__", PirateState::HandleEvent,            0                          },
    {"rezntro_", IntroActor::HandleEvent,             0                          },
    {"pongball", PongballState::HandleEvent,          0                          },
    {"gxspit__", SpitProjectileState::HandleEvent,    0                          },
    {"chunky__", FragmentState::HandleEvent,          0                          },
    {"wakball_", WakballState::HandleEvent,           0                          },
    {"brkblok_", BreakableBlockState::HandleEvent,    0                          },
    {"scrank__", ScrankState::HandleEvent,            0                          },
    {"shooter_", ShooterState::HandleEvent,           0                          },
    {"fallobj_", FallingObjectState::HandleEvent,     0                          },
    {"santa___", SantaState::HandleEvent,             0                          },
    {"boinger_", BoingerState::HandleEvent,           0                          },
    {"looky___", LookyState::HandleEvent,             0                          },
    {"covrobj_", CoverState::HandleEvent,             0                          },
    {"allwhack", AllwhackState::HandleEvent,          0                          },
    {"waterfan", WaterFanState::HandleEvent,          0                          },
    {"alfred__", AlfredState::HandleEvent,            0                          },
    {"bomber__", BomberState::HandleEvent,            0                          },
    {"cactus__", CactusState::HandleEvent,            0                          },
    {"hitchup_", HitchupState::HandleEvent,           0                          },
    {"utaker__", UtakerState::HandleEvent,            0                          },
    {"airpod__", AirpodState::HandleEvent,            0                          },
    {"btimer__", BombTimerState::HandleEvent,         0                          },
    {"fallgen_", FallGeneratorState::HandleEvent,     0                          },
    {"monster_", MonsterState::HandleEvent,           0                          },
    {"g3logo__", LogoState::HandleEvent,              0                          },
    {"chunk___", ChunkState::HandleEvent,             0                          },
    {"valtcode", 0,                                   VaultState::HandleEvent    },
    {"canball_", CannonBallState::HandleEvent,        0                          },
    {"launcher", LauncherState::HandleEvent,          0                          },
    {"proxsig_", 0,                                   ProximityState::HandleEvent},
    {"coin____", ObjectSlot::HandleCoinEvent,         0                          },
    {"gator___", GatorState::HandleEvent,             0                          },
    {"leafgen_", LeafGeneratorState::HandleEvent,     0                          },
    {"anibomb_", AnimatedBombState::HandleEvent,      0                          },
    {"gngcan__", GangCannonState::HandleEvent,        0                          },
    {"fan_____", FanState::HandleEvent,               0                          },
    {"lennyb__", LennyBState::HandleEvent,            0                          },
    {"canbalb_", 0,                                   CannonShell::HandleEvent   },
    {"missile_", MissileState::HandleEvent,           0                          },
    {"tformr__", TransformerState::HandleEvent,       0                          },
};

struct LevelResourceRecord
{
    uint32 code_offset;
    uint32 code_bytes;
    uint32 behavior_idx;
};

struct LevelBehaviorSet
{
    uint32 level_hash;
    uint32 first_rec;
    uint32 rec_count;
    uint32 peak_span;
    uint32 retained_span;
};

static const LevelResourceRecord level_res_recs[290] = {
    {216,    1401,  72},
    {1620,   1041,  79},
    {2664,   3948,  45},
    {6612,   1560,  28},
    {8172,   35850, 39},
    {44024,  1349,  16},
    {45376,  32452, 65},
    {77828,  3636,  13},
    {456,    2841,  67},
    {3300,   3948,  45},
    {7248,   1824,  69},
    {9072,   1280,  54},
    {10352,  1768,  44},
    {12120,  1401,  72},
    {13524,  2884,  1 },
    {16408,  2140,  76},
    {18548,  35481, 33},
    {54032,  4420,  78},
    {58452,  1736,  52},
    {60188,  3049,  2 },
    {63240,  320,   20},
    {63560,  3478,  30},
    {67040,  4556,  49},
    {71596,  2352,  18},
    {73948,  1480,  57},
    {75428,  708,   40},
    {360,    3948,  45},
    {4308,   1768,  44},
    {6076,   1041,  79},
    {7120,   1824,  69},
    {8944,   941,   36},
    {9888,   1736,  52},
    {11624,  1401,  72},
    {13028,  1156,  64},
    {14184,  3049,  2 },
    {17236,  6225,  27},
    {23464,  1349,  16},
    {24816,  35481, 33},
    {60300,  4556,  49},
    {64856,  1480,  57},
    {144,    1401,  72},
    {1548,   3948,  45},
    {5496,   1480,  57},
    {6976,   2073,  21},
    {9052,   5284,  3 },
    {72,     1300,  66},
    {1372,   1856,  42},
    {288,    3948,  45},
    {4236,   1560,  28},
    {5796,   35481, 33},
    {41280,  1140,  23},
    {42420,  1401,  72},
    {43824,  1444,  53},
    {45268,  2073,  21},
    {47344,  2884,  1 },
    {50228,  2968,  8 },
    {53196,  1480,  57},
    {54676,  2888,  56},
    {192,    1401,  72},
    {1596,   2805,  0 },
    {4404,   1768,  44},
    {6172,   1280,  54},
    {7452,   1480,  57},
    {8932,   1849,  63},
    {10784,  336,   35},
    {360,    1768,  44},
    {2128,   1824,  69},
    {3952,   2604,  46},
    {6556,   3948,  45},
    {10504,  1736,  52},
    {12240,  4541,  58},
    {16784,  35481, 33},
    {52268,  1401,  72},
    {53672,  2073,  21},
    {55748,  4948,  77},
    {60696,  2352,  18},
    {63048,  7648,  38},
    {70696,  1480,  57},
    {72176,  5568,  47},
    {168,    1401,  72},
    {1572,   35481, 33},
    {37056,  2073,  21},
    {39132,  3478,  30},
    {42612,  2572,  24},
    {45184,  7036,  17},
    {480,    3948,  45},
    {4428,   2805,  0 },
    {7236,   1768,  44},
    {9004,   1736,  52},
    {10740,  5568,  47},
    {16308,  1401,  72},
    {17712,  2236,  37},
    {19948,  2073,  21},
    {22024,  4948,  77},
    {26972,  7648,  38},
    {34620,  1048,  31},
    {35668,  35481, 33},
    {71152,  5265,  11},
    {76420,  3478,  30},
    {79900,  1909,  74},
    {81812,  2572,  24},
    {84384,  32452, 65},
    {116836, 348,   34},
    {117184, 1480,  57},
    {144,    1401,  72},
    {1548,   1849,  63},
    {3400,   1736,  52},
    {5136,   2420,  22},
    {7556,   2884,  1 },
    {168,    1401,  72},
    {1572,   3948,  45},
    {5520,   1041,  79},
    {6564,   2073,  21},
    {8640,   6225,  27},
    {14868,  35481, 33},
    {408,    1608,  43},
    {2016,   3948,  45},
    {5964,   1824,  69},
    {7788,   35481, 33},
    {43272,  2733,  70},
    {46008,  1401,  72},
    {47412,  1308,  71},
    {48720,  2884,  1 },
    {51604,  1980,  15},
    {53584,  3478,  30},
    {57064,  3781,  51},
    {60848,  5265,  11},
    {66116,  2572,  24},
    {68688,  7036,  17},
    {75724,  348,   34},
    {76072,  1480,  57},
    {288,    3948,  45},
    {4236,   1140,  23},
    {5376,   7648,  38},
    {13024,  3478,  30},
    {16504,  1401,  72},
    {17908,  2073,  21},
    {19984,  32452, 65},
    {52436,  1736,  52},
    {54172,  2420,  22},
    {56592,  1480,  57},
    {58072,  320,   20},
    {336,    3948,  45},
    {4284,   1560,  28},
    {5844,   1480,  57},
    {7324,   2281,  75},
    {9608,   4948,  77},
    {14556,  3601,  6 },
    {18160,  1308,  71},
    {19468,  1733,  32},
    {21204,  1401,  72},
    {22608,  3478,  30},
    {26088,  35481, 33},
    {61572,  2884,  1 },
    {64456,  3580,  81},
    {216,    1401,  72},
    {1620,   1480,  57},
    {3100,   1849,  63},
    {4952,   336,   35},
    {5288,   1736,  52},
    {7024,   5145,  55},
    {12172,  4948,  77},
    {17120,  3478,  30},
    {144,    1401,  72},
    {1548,   3948,  45},
    {5496,   7712,  5 },
    {13208,  3478,  30},
    {16688,  2073,  21},
    {360,    1401,  72},
    {1764,   1280,  54},
    {3044,   1768,  44},
    {4812,   1560,  28},
    {6372,   1824,  69},
    {8196,   3478,  30},
    {11676,  3212,  14},
    {14888,  35481, 33},
    {50372,  3672,  7 },
    {54044,  3049,  2 },
    {57096,  1444,  60},
    {58540,  5265,  11},
    {63808,  2968,  8 },
    {66776,  2352,  18},
    {432,    2281,  75},
    {2716,   3948,  45},
    {6664,   1824,  69},
    {8488,   2720,  59},
    {11208,  1608,  43},
    {12816,  7712,  5 },
    {20528,  7648,  38},
    {28176,  3478,  30},
    {31656,  1401,  72},
    {33060,  3916,  10},
    {36976,  2420,  22},
    {39396,  1093,  12},
    {40492,  1444,  60},
    {41936,  35481, 33},
    {77420,  2968,  8 },
    {80388,  3661,  61},
    {84052,  1480,  57},
    {72,     1401,  72},
    {1476,   32452, 65},
    {168,    1401,  72},
    {1572,   1480,  57},
    {3052,   3948,  45},
    {7000,   2073,  21},
    {9076,   2884,  1 },
    {11960,  7341,  73},
    {240,    1401,  72},
    {1644,   3948,  45},
    {5592,   1480,  57},
    {7072,   1041,  79},
    {8116,   1628,  62},
    {9744,   336,   35},
    {10080,  2884,  1 },
    {12964,  5265,  11},
    {18232,  1849,  63},
    {408,    2281,  75},
    {2692,   7084,  29},
    {9776,   1804,  50},
    {11580,  1280,  54},
    {12860,  1768,  44},
    {14628,  3948,  45},
    {18576,  6440,  25},
    {25016,  5145,  55},
    {30164,  1401,  72},
    {31568,  1093,  12},
    {32664,  2420,  22},
    {35084,  1156,  64},
    {36240,  436,   19},
    {36676,  7648,  38},
    {44324,  1480,  57},
    {45804,  1972,  4 },
    {336,    3948,  45},
    {4284,   1041,  79},
    {5328,   1401,  72},
    {6732,   1528,  26},
    {8260,   7648,  38},
    {15908,  6320,  41},
    {22228,  2352,  18},
    {24580,  5265,  11},
    {29848,  3636,  13},
    {33484,  1484,  9 },
    {34968,  908,   48},
    {35876,  1480,  57},
    {37356,  708,   40},
    {288,    1788,  68},
    {2076,   3948,  45},
    {6024,   1401,  72},
    {7428,   2884,  1 },
    {10312,  5145,  55},
    {15460,  7648,  38},
    {23108,  1444,  60},
    {24552,  35481, 33},
    {60036,  1484,  9 },
    {61520,  348,   34},
    {61868,  1048,  31},
    {192,    3948,  45},
    {4140,   1401,  72},
    {5544,   35481, 33},
    {41028,  5145,  55},
    {46176,  2572,  24},
    {48748,  1480,  57},
    {50228,  1788,  68},
    {168,    1788,  68},
    {1956,   3948,  45},
    {5904,   3478,  30},
    {9384,   1401,  72},
    {10788,  1736,  52},
    {12524,  35481, 33},
    {288,    1788,  68},
    {2076,   3948,  45},
    {6024,   1401,  72},
    {7428,   2073,  21},
    {9504,   3049,  2 },
    {12556,  1736,  52},
    {14292,  320,   20},
    {14612,  3478,  30},
    {18092,  2352,  18},
    {20444,  7648,  38},
    {28092,  35481, 33},
    {264,    1401,  72},
    {1668,   1251,  80},
    {2920,   2281,  75},
    {5204,   2841,  67},
    {8048,   1768,  44},
    {9816,   3948,  45},
    {13764,  1308,  71},
    {15072,  32452, 65},
    {47524,  3601,  6 },
    {51128,  1480,  57},
};

static const LevelBehaviorSet behavior_sets[29] = {
    {0x1a78c174, 0,   8,  94208,  81468 }, // oz01.drm
    {0x1d82b152, 8,   18, 88064,  76140 }, // mob01.drm
    {0x1d84f784, 26,  14, 77824,  66340 }, // war01.drm
    {0x1d86321e, 40,  5,  20480,  14340 }, // roo11.drm
    {0x1d86c165, 45,  2,  8192,   3232  }, // fly77.drm
    {0x1e8ac0ad, 47,  11, 67584,  57568 }, // clue1.drm
    {0x1e8b2163, 58,  7,  16384,  11124 }, // akuj1.drm
    {0x1e8dcbfa, 65,  14, 90112,  77748 }, // city1.drm
    {0x1e8e5bee, 79,  6,  63488,  52224 }, // dsnw1.drm
    {0x1e8f94ef, 85,  19, 135168, 118668}, // myth2.drm
    {0x1e915807, 104, 5,  16384,  10444 }, // joyz1.drm
    {0x2091d12a, 109, 6,  61440,  50356 }, // tank11.drm
    {0x209828fb, 115, 16, 90112,  77556 }, // snow96.drm
    {0x21942000, 131, 11, 67584,  58396 }, // beane1.drm
    {0x2196f1dd, 142, 13, 79872,  68040 }, // anime1.drm
    {0x2196fd40, 155, 8,  26624,  20604 }, // fired1.drm
    {0x219cfe4f, 163, 5,  24576,  18768 }, // burro1.drm
    {0x219de2ae, 168, 14, 79872,  69132 }, // gtown1.drm
    {0x219e0295, 182, 17, 98304,  85536 }, // gtown2.drm
    {0x219e7686, 199, 2,  40960,  33932 }, // wwgex1.drm
    {0x23a0ee47, 201, 6,  26624,  19308 }, // gator13.drm
    {0x23a26b5d, 207, 9,  26624,  20088 }, // water16.drm
    {0x23a2cc76, 216, 16, 55296,  47780 }, // egypt01.drm
    {0x26af00e9, 232, 13, 45056,  38068 }, // pirate45.drm
    {0x27b4294b, 245, 11, 73728,  62920 }, // gexcave5.drm
    {0x27b44906, 256, 7,  63488,  52020 }, // gexcave6.drm
    {0x27b4697d, 263, 6,  57344,  48012 }, // gexcave7.drm
    {0x27b48964, 269, 11, 75776,  63580 }, // gexcave8.drm
    {0x27b5b463, 280, 10, 61440,  52612 }, // endboss1.drm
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
    for (uint32 i = 0; i < 29; ++i)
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
    game_progress.mempack.Release(set->peak_span - set->retained_span);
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
    if ((base & 3) || root > end || end > pack.capacity || set.retained_span > end - root)
        Fail("invalid behavior allocation", base);
    // largest group in the 29 archive descriptors
    LevelCodeBinding pending[19];
    if (!set.rec_count || set.rec_count > sizeof(pending) / sizeof(pending[0]))
        Fail("oversized behavior group", base);
    for (uint32 idx = 0; idx < set.rec_count; ++idx)
    {
        const LevelResourceRecord &source = level_res_recs[set.first_rec + idx];
        if (source.behavior_idx >= sizeof(level_behaviors) / sizeof(level_behaviors[0]) || !source.code_bytes || (source.code_offset & 3) || source.code_offset < (set.rec_count + 1) * rec_bytes || source.code_offset > set.retained_span || source.code_bytes > set.retained_span - source.code_offset)
            Fail("invalid behavior descriptor", base + idx * rec_bytes);
        LevelCodeBinding &binding = pending[idx];
        binding.definition = &level_behaviors[source.behavior_idx];
        memcpy(binding.behavior.name, binding.definition->name, sizeof(binding.behavior.name));
        binding.last_rec = idx + 1 == set.rec_count;
        binding.code_offset = root + source.code_offset;
        ObjectEventHandler handler = {ObjectEventHandler::level_module, EntryForAllocation(binding.code_offset)};
        binding.behavior.handler = handler;
        binding.code_bytes = source.code_bytes;
        binding.rec_offset = root + idx * rec_bytes;
        binding.allocation_depth = allocation_depth;
        if (binding.definition->stateful_event)
        {
            binding.owner.Initialize();
            // the shell sweep loads the relocated callback bits into GTE control register 4
            if (binding.definition->stateful_event == CannonShell::HandleEvent)
                binding.owner.State().shell_proj_word = binding.behavior.handler.Token() + 0x27c;
        }
        for (uint32 i = 0; i < idx; ++i)
        {
            if (Overlaps(binding.code_offset, binding.code_bytes, pending[i].code_offset, pending[i].code_bytes))
                Fail("overlapping module code records", binding.behavior.handler.Token());
        }
    }
    for (uint32 i = 0; i < set.rec_count; ++i)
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
    for (uint32 i = 0; i < set.rec_count; ++i)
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
    unsigned int module_idx = definition ? (unsigned int)(definition - level_behaviors) : 0;
    fprintf(stderr, "G3 unresolved level module identity %u\n", module_idx);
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
