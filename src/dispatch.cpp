#include "psx.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "archive_queue.h"
#include "level_code_registry.h"
#include <stdio.h>
#include <stdlib.h>

enum G3ReviewedLevelModule
{
    G3LevelModule_icecube = 0,
    G3LevelModule_fish = 1,
    G3LevelModule_gatgun = 2,
    G3LevelModule_kanga = 3,
    G3LevelModule_morface = 4,
    G3LevelModule_burro = 5,
    G3LevelModule_anigunt = 6,
    G3LevelModule_door = 7,
    G3LevelModule_bouncer = 8,
    G3LevelModule_schest = 9,
    G3LevelModule_cowboy = 10,
    G3LevelModule_barrel = 11,
    G3LevelModule_ebfire = 12,
    G3LevelModule_scannon = 13,
    G3LevelModule_cowboyb = 14,
    G3LevelModule_snow96w = 15,
    G3LevelModule_egen = 16,
    G3LevelModule_snwboard = 17,
    G3LevelModule_tumble = 18,
    G3LevelModule_rahstaf = 19,
    G3LevelModule_attach = 20,
    G3LevelModule_ctimer = 21,
    G3LevelModule_funplat = 22,
    G3LevelModule_sucky = 23,
    G3LevelModule_fxgen = 24,
    G3LevelModule_camel = 25,
    G3LevelModule_plank = 26,
    G3LevelModule_tank = 27,
    G3LevelModule_tracker = 28,
    G3LevelModule_guy = 29,
    G3LevelModule_chicken = 30,
    G3LevelModule_teeter = 31,
    G3LevelModule_spnplat = 32,
    G3LevelModule_hank = 33,
    G3LevelModule_shittrn = 34,
    G3LevelModule_clacker = 35,
    G3LevelModule_litball = 36,
    G3LevelModule_crmbplt = 37,
    G3LevelModule_bird = 38,
    G3LevelModule_mstrdbg = 39,
    G3LevelModule_zipline = 40,
    G3LevelModule_pirate = 41,
    G3LevelModule_rezntro = 42,
    G3LevelModule_pongball = 43,
    G3LevelModule_gxspit = 44,
    G3LevelModule_chunky = 45,
    G3LevelModule_wakball = 46,
    G3LevelModule_brkblok = 47,
    G3LevelModule_scrank = 48,
    G3LevelModule_shooter = 49,
    G3LevelModule_fallobj = 50,
    G3LevelModule_santa = 51,
    G3LevelModule_boinger = 52,
    G3LevelModule_looky = 53,
    G3LevelModule_covrobj = 54,
    G3LevelModule_allwhack = 55,
    G3LevelModule_waterfan = 56,
    G3LevelModule_alfred = 57,
    G3LevelModule_bomber = 58,
    G3LevelModule_cactus = 59,
    G3LevelModule_hitchup = 60,
    G3LevelModule_utaker = 61,
    G3LevelModule_airpod = 62,
    G3LevelModule_btimer = 63,
    G3LevelModule_fallgen = 64,
    G3LevelModule_monster = 65,
    G3LevelModule_g3logo = 66,
    G3LevelModule_chunk = 67,
    G3LevelModule_valtcode = 68,
    G3LevelModule_canball = 69,
    G3LevelModule_launcher = 70,
    G3LevelModule_proxsig = 71,
    G3LevelModule_coin = 72,
    G3LevelModule_gator = 73,
    G3LevelModule_leafgen = 74,
    G3LevelModule_anibomb = 75,
    G3LevelModule_gngcan = 76,
    G3LevelModule_fan = 77,
    G3LevelModule_lennyb = 78,
    G3LevelModule_canbalb = 79,
    G3LevelModule_missile = 80,
    G3LevelModule_tformr = 81
};

uint32 G3IceCubeEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3FishEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3GatgunEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3KangaEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3MorphFaceEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3BurroEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3AniguntEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3DoorEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3BouncerEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3SchestEvent(uint32 object, uint32, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3CowboyEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3BarrelEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3EbfireEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3ScannonEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3CowboyBEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3SnowWeaponEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3EgenEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3SnowboardEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3TumbleEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3RahstafEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3AttachEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3CountdownEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3FunPlatformEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3SuckyEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3EffectGeneratorEvent(uint32 object, uint32, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3CamelEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3PlankEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3TankEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3TrackerEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3GuyEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3ChickenEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3TeeterEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3SpnplatEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3HankEvent0000(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3ShittrnEvent(uint32 object, uint32, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3ClackerEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3LitballEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3CrumblingPlatformEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3BirdEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3MstrdbgEntry0000(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3ZiplineEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3PirateEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3IntroEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3PongballEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3GxSpitEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3ChunkyEvent(uint32 object, uint32, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3WakballEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3BrkblokEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3ScrankEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3ShooterEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3FallingObjectEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3SantaEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3BoingerEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3LookyEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3CoverEvent(uint32 object, uint32, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3AllwhackEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3WaterFanEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3AlfredEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3BomberEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3CactusEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3HitchupEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3UtakerEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3AirpodEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3BombTimerEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3FallgenEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3MonsterEntry0000(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3LogoEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3ChunkEvent(uint32 object, uint32, uint32 message, uint32, uint32 guest_stack);
uint32 G3VaultCodeEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3CannonBallEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3LauncherEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3ProxsigEvent(uint32 object, uint32, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3CoinEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3GatorEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3LeafGeneratorEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3AnimatedBombEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3GangCannonEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack);
uint32 G3FanEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3LennyBEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);
uint32 G3CanbalbEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 module_base, uint32 guest_stack);
uint32 G3MissileEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 module_base, uint32 guest_stack);
uint32 G3TformrEvent(uint32 object, uint32 game, uint32 message, uint32, uint32 guest_stack);

G3NativeLevelEvent G3FindNativeLevelEvent(uint32 identity_id)
{
    switch (identity_id)
    {
    case G3LevelModule_kanga: return G3KangaEvent;
    case G3LevelModule_btimer: return G3BombTimerEvent;
    case G3LevelModule_gator: return G3GatorEvent;
    case G3LevelModule_allwhack: return G3AllwhackEvent;
    case G3LevelModule_barrel: return G3BarrelEvent;
    case G3LevelModule_chunk: return G3ChunkEvent;
    case G3LevelModule_gatgun: return G3GatgunEvent;
    case G3LevelModule_ebfire: return G3EbfireEvent;
    case G3LevelModule_anigunt: return G3AniguntEvent;
    case G3LevelModule_coin: return G3CoinEvent;
    case G3LevelModule_scannon: return G3ScannonEvent;
    case G3LevelModule_spnplat: return G3SpnplatEvent;
    case G3LevelModule_fallobj: return G3FallingObjectEvent;
    case G3LevelModule_litball: return G3LitballEvent;
    case G3LevelModule_egen: return G3EgenEvent;
    case G3LevelModule_ctimer: return G3CountdownEvent;
    case G3LevelModule_launcher: return G3LauncherEvent;
    case G3LevelModule_icecube: return G3IceCubeEvent;
    case G3LevelModule_airpod: return G3AirpodEvent;
    case G3LevelModule_waterfan: return G3WaterFanEvent;
    case G3LevelModule_rezntro: return G3IntroEvent;
    case G3LevelModule_gngcan: return G3GangCannonEvent;
    case G3LevelModule_tformr: return G3TformrEvent;
    case G3LevelModule_santa: return G3SantaEvent;
    case G3LevelModule_utaker: return G3UtakerEvent;
    case G3LevelModule_shooter: return G3ShooterEvent;
    case G3LevelModule_bomber: return G3BomberEvent;
    case G3LevelModule_lennyb: return G3LennyBEvent;
    case G3LevelModule_cowboyb: return G3CowboyBEvent;
    case G3LevelModule_cowboy: return G3CowboyEvent;
    case G3LevelModule_tumble: return G3TumbleEvent;
    case G3LevelModule_plank: return G3PlankEvent;
    case G3LevelModule_fan: return G3FanEvent;
    case G3LevelModule_snow96w: return G3SnowWeaponEvent;
    case G3LevelModule_cactus: return G3CactusEvent;
    case G3LevelModule_bouncer: return G3BouncerEvent;
    case G3LevelModule_burro: return G3BurroEvent;
    case G3LevelModule_camel: return G3CamelEvent;
    case G3LevelModule_tank: return G3TankEvent;
    case G3LevelModule_chicken: return G3ChickenEvent;
    case G3LevelModule_fallgen: return G3FallgenEvent;
    case G3LevelModule_hitchup: return G3HitchupEvent;
    case G3LevelModule_alfred: return G3AlfredEvent;
    case G3LevelModule_scrank: return G3ScrankEvent;
    case G3LevelModule_clacker: return G3ClackerEvent;
    case G3LevelModule_sucky: return G3SuckyEvent;
    case G3LevelModule_attach: return G3AttachEvent;
    case G3LevelModule_rahstaf: return G3RahstafEvent;
    case G3LevelModule_schest: return G3SchestEvent;
    case G3LevelModule_door: return G3DoorEvent;
    case G3LevelModule_fish: return G3FishEvent;
    case G3LevelModule_morface: return G3MorphFaceEvent;
    case G3LevelModule_funplat: return G3FunPlatformEvent;
    case G3LevelModule_tracker: return G3TrackerEvent;
    case G3LevelModule_crmbplt: return G3CrumblingPlatformEvent;
    case G3LevelModule_zipline: return G3ZiplineEvent;
    case G3LevelModule_pongball: return G3PongballEvent;
    case G3LevelModule_gxspit: return G3GxSpitEvent;
    case G3LevelModule_wakball: return G3WakballEvent;
    case G3LevelModule_boinger: return G3BoingerEvent;
    case G3LevelModule_canball: return G3CannonBallEvent;
    default: return 0;
    }
}

G3NativeModuleEvent G3FindNativeModuleEvent(uint32 identity_id)
{
    switch (identity_id)
    {
    case G3LevelModule_snwboard: return G3SnowboardEvent;
    case G3LevelModule_guy: return G3GuyEvent;
    case G3LevelModule_hank: return G3HankEvent0000;
    case G3LevelModule_bird: return G3BirdEvent;
    case G3LevelModule_mstrdbg: return G3MstrdbgEntry0000;
    case G3LevelModule_pirate: return G3PirateEvent;
    case G3LevelModule_brkblok: return G3BrkblokEvent;
    case G3LevelModule_monster: return G3MonsterEntry0000;
    case G3LevelModule_valtcode: return G3VaultCodeEvent;
    case G3LevelModule_leafgen: return G3LeafGeneratorEvent;
    case G3LevelModule_anibomb: return G3AnimatedBombEvent;
    case G3LevelModule_missile: return G3MissileEvent;
    case G3LevelModule_canbalb: return G3CanbalbEvent;
    case G3LevelModule_proxsig: return G3ProxsigEvent;
    case G3LevelModule_g3logo: return G3LogoEvent;
    case G3LevelModule_covrobj: return G3CoverEvent;
    case G3LevelModule_looky: return G3LookyEvent;
    case G3LevelModule_chunky: return G3ChunkyEvent;
    case G3LevelModule_shittrn: return G3ShittrnEvent;
    case G3LevelModule_teeter: return G3TeeterEvent;
    case G3LevelModule_fxgen: return G3EffectGeneratorEvent;
    default: return 0;
    }
}




#include "xport.h"
#include "game_functions.h"
#include <stdio.h>
#include <stdlib.h>

enum G3ReviewedCallbackModule
{
    G3CallbackModule_fxgen = 24,
    G3CallbackModule_chunky = 45,
    G3CallbackModule_brkblok = 47,
    G3CallbackModule_looky = 53,
    G3CallbackModule_covrobj = 54,
    G3CallbackModule_g3logo = 66,
    G3CallbackModule_leafgen = 74,
    G3CallbackModule_canbalb = 79
};

uint32 G3BrkblokFragmentTick(uint32 effect, uint32 pool, uint32 guest_stack);
uint32 G3EffectGeneratorOscillate(uint32 effect, uint32 pool, uint32 guest_stack);
uint32 G3CanbalbCollide(uint32 object, uint32 game, uint32 guest_stack);
uint32 G3ChunkyRender(const uint8 *camera, const uint8 *object, uint8 *packets, uint32 incoming_order_table);
uint32 G3LookyRender(uint32 object, uint32 vertices, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);
uint32 G3CoverRender(uint32 scene, uint32 object, uint32 vertices, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);
uint32 G3LogoRender(uint32 object, uint32 vertices, uint32 packets, uint32 incoming_order_table, uint32 guest_stack);
uint32 G3LeafEffectUpdate(uint32 effect, uint32 pool, uint32 guest_stack);
uint32 G3LeafEffectInitialize(uint32 effect, uint32 callback, uint32 storage, uint32 argument3, const G3EffectInitializeArguments &arguments, uint32 guest_stack);

void G3DispatchObjectRender(uint32 target, uint32 scene, uint32 object, uint32 vertices, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8006c110:
        (void)G3Function8006C110(scene, object, vertices, packets, order_table, guest_stack);
        return;
    default:
        {
            uint32 identity_id;
            uint32 module_base;
            uint32 offset;
            if (level_code_registry.Resolve(target, &identity_id, &module_base, &offset))
            {
                if (identity_id == G3CallbackModule_chunky && offset == 0x86c)
                {
                    (void)G3ChunkyRender((const uint8 *)psx_addr(scene, 32), (const uint8 *)psx_addr(object, 0x144), (uint8 *)psx_addr(packets, 12), order_table);
                    return;
                }
                if (identity_id == G3CallbackModule_looky && offset == 0x36c)
                {
                    (void)G3LookyRender(object, vertices, packets, order_table, guest_stack);
                    return;
                }
                if (identity_id == G3CallbackModule_covrobj && offset == 0x31c)
                {
                    (void)G3CoverRender(scene, object, vertices, packets, order_table, guest_stack);
                    return;
                }
                if (identity_id == G3CallbackModule_g3logo && offset == 0x2b0)
                {
                    (void)G3LogoRender(object, vertices, packets, order_table, guest_stack);
                    return;
                }
            }
            {
#ifndef NDEBUG
            fprintf(stderr, "G3 unresolved object render target %08X\n", (unsigned int)target);
#endif
            }
            abort();
        }
    }
}

uint32 G3DispatchPoolCallback(uint32 target, uint32 effect, uint32 owner, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8001785c:
        return G3Function8001785C(effect, owner, guest_stack);
    case 0x80025644:
        return UpdateTransitionParticle(effect, owner, guest_stack);
    case 0x80039158:
        return UpdateCounterEffect(effect, owner, guest_stack);
    case 0x8004197c:
        return UpdateParticleLifetime(effect, owner);
    case 0x80041de0:
        return UpdateTransformedEffect(effect, owner, guest_stack);
    case 0x800436f0:
        return UpdateObjectShadow(effect, owner);
    case 0x80043f7c:
        return UpdateShrinkingEffect(effect, owner, guest_stack);
    case 0x80044f14:
        return UpdateRisingBubble(effect, owner, guest_stack);
    case 0x80044f7c:
        return UpdateAirpodParticle(effect, owner, guest_stack);
    case 0x8004502c:
        return UpdateWaterFanParticle(effect, owner, guest_stack);
    case 0x8004508c:
        return UpdateWaterImpact(effect, owner);
    case 0x8004512c:
        return UpdateWaterParticle(effect, owner, guest_stack);
    case 0x800456ec:
        return UpdateWaterRipple(effect, owner);
    case 0x800459d8:
        return UpdateLineLifetime(effect, owner);
    default:
        {
            uint32 identity_id;
            uint32 module_base;
            uint32 offset;
            if (level_code_registry.Resolve(target, &identity_id, &module_base, &offset))
            {
                if (identity_id == G3CallbackModule_fxgen && offset == 0x128)
                    return G3EffectGeneratorOscillate(effect, owner, guest_stack);
                if (identity_id == G3CallbackModule_brkblok && offset == 0x85c)
                    return G3BrkblokFragmentTick(effect, owner, guest_stack);
                if (identity_id == G3CallbackModule_leafgen && offset == 0x378)
                    return G3LeafEffectUpdate(effect, owner, guest_stack);
            }
            {
#ifndef NDEBUG
            fprintf(stderr, "G3 unresolved pool callback target %08X\n", (unsigned int)target);
#endif
            }
            abort();
        }
    }
}


static uint32 G3Camera55F18(uint32 object, uint32, uint32 message, uint32 payload, uint32 stack)
{
    return game_progress.HandleCameraTransitionEvent(object, message, payload, stack);
}

static uint32 DispatchDeathCamera(uint32 object, uint32, uint32 message, uint32, uint32 stack)
{
    return HandleDeathCameraEvent(object, message, stack);
}

static uint32 G3Camera5402C(uint32, uint32, uint32, uint32, uint32)
{
    return G3Function8005402C();
}

static uint32 G3Camera551D0(uint32 object, uint32, uint32 message, uint32 payload, uint32 stack)
{
    return G3Function800551D0(object, message, payload, stack);
}

static uint32 G3Camera4E994(uint32 object, uint32, uint32 message, uint32 payload, uint32 stack)
{
    return game_progress.camera_orbit.HandleEvent(object, message, payload);
}

static uint32 G3Camera4E5F8(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 stack)
{
    return game_progress.camera_blend.HandleEvent(object, game, message, payload, stack);
}

static uint32 G3Camera5153C(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 stack)
{
    return game_progress.orbit_camera.HandleEvent(object, game, message, payload, stack);
}

static const G3CameraHandler camera_handlers[22] = {
    G3Function80058298,
    0,
    G3Camera55F18,
    0,
    0,
    G3Function8004F5E4,
    HandleLookCameraEvent,
    DispatchDeathCamera,
    G3Camera5402C,
    0,
    0,
    0,
    0,
    0,
    0,
    G3Camera5402C,
    G3Function80058298,
    G3Camera4E5F8,
    HandlePathCameraEvent,
    G3Camera551D0,
    G3Camera4E994,
    G3Camera5153C
};

G3CameraHandler G3CameraStateHandler(uint32 state)
{
    state &= 0x1fffffff;
    return state < 22 ? camera_handlers[state] : 0;
}

uint32 G3InvokeCameraHandler(G3CameraHandler handler, uint32 object, uint32 game, uint32 message, uint32 payload, uint32 stack)
{
    if (handler == 0)
        abort();
    return handler(object, game, message, payload, stack);
}

uint32 G3DispatchStateEvent(uint32 target, uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8003774c:
        return G3Function8003774C(object, game, message, guest_stack);
    case 0x8003acfc:
        return G3Function8003ACFC(object, game, message, payload, guest_stack);
    case 0x80045cac:
        return collectibles.HandleEvent(object, game, message, payload, guest_stack);
    case 0x8005a2c8:
        return G3Function8005A2C8(object, game, message, payload, guest_stack);
    case 0x80063bb4:
        return G3Function80063BB4(object, game, message, payload, guest_stack);
    case 0x800647a4:
        return G3Function800647A4(object, game, message, payload, guest_stack);
    case 0x800659b0:
        return DispatchObjectGenerator(object, game, message, payload, guest_stack);
    case 0x80065d54:
        return G3Function80065D54(object, game, message, guest_stack);
    case 0x8006b8cc:
        return G3Function8006B8CC(object, game, message, payload, guest_stack);
    case 0x80076450:
        return G3Function80076450(object, game, message, payload, guest_stack);
    case 0x8007801c:
        return player_lifecycle.HandleEvent(object, game, message, payload, guest_stack);
    case 0x8007c5d8:
        return G3Function8007C5D8(object, game, message, payload, guest_stack);
    case 0x80080610:
        return G3Function80080610(object, game, message, guest_stack);
    case 0x8008095c:
        return G3Function8008095C(object, game, message, payload, guest_stack);
    case 0x80081c84:
        return G3Function80081C84(object, game, message, guest_stack);
    case 0x800836b0:
        return G3Function800836B0(object, game, message, guest_stack);
    case 0x80084e1c:
        return G3Function80084E1C(object, game, message, payload, guest_stack);
    case 0x80060074:
        return collision_state.AddContact(object, game, message, payload, guest_stack);
    case 0x80058298:
        return G3Function80058298(object, game, message, payload, guest_stack);
    case 0x8004e5f8:
        return game_progress.camera_blend.HandleEvent(object, game, message, payload, guest_stack);
    case 0x8004e994:
        return game_progress.camera_orbit.HandleEvent(object, message, payload);
    case 0x8004f5e4:
        return G3Function8004F5E4(object, game, message, payload, guest_stack);
    case 0x80050024:
        return HandlePathCameraEvent(object, game, message, payload, guest_stack);
    case 0x8005153c:
        return game_progress.orbit_camera.HandleEvent(object, game, message, payload, guest_stack);
    case 0x8005180c:
        return HandleDeathCameraEvent(object, message, guest_stack);
    case 0x8005235c:
        return HandleLookCameraEvent(object, game, message, payload, guest_stack);
    case 0x8005402c:
        return G3Function8005402C();
    case 0x800551d0:
        return G3Function800551D0(object, message, payload, guest_stack);
    case 0x80055f18:
        return game_progress.HandleCameraTransitionEvent(object, message, payload, guest_stack);
    default:
        {
            uint32 block_offset;
            const LevelCodeBinding *found = level_code_registry.Find(target, &block_offset);
            if (found != 0)
            {
                LevelCodeBinding binding = *found;
                if (block_offset == 0)
                    return binding.Invoke(object, game, message, payload, guest_stack);
                if (binding.identity_id == G3CallbackModule_canbalb && block_offset == 0x27c)
                    return G3CanbalbCollide(object, game, guest_stack);
            }
            {
#ifndef NDEBUG
            fprintf(stderr, "G3 unresolved state event target %08X\n", (unsigned int)target);
#endif
            }
            abort();
        }
    }
}





uint32 G3DispatchTimedObjectCallback(uint32 target, uint32 object, uint32 argument1, uint32 argument2, uint32 effect, uint32 guest_stack)
{
    return G3DispatchStateEvent(target, object, argument1, argument2, effect, guest_stack);
}




void G3DispatchPlayerUpdate(uint32 target, uint32 object, uint32 game, uint32 data, uint32 controls, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8006d8c4:
        (void)G3Function8006D8C4(object, game, data, controls, guest_stack);
        return;
    case 0x80072b0c:
        (void)G3Function80072B0C(object, game, data, controls, guest_stack);
        return;
    case 0x80074600:
        (void)G3Function80074600(object, game, data, controls, guest_stack);
        return;
    case 0x80074888:
        (void)G3Function80074888(object, game, data, guest_stack);
        return;
    case 0x800760f4:
        (void)G3Function800760F4(object, game, data, controls, guest_stack);
        return;
    case 0x800789c0:
        (void)G3Function800789C0(object, game, data, guest_stack);
        return;
    case 0x80078c04:
        (void)G3Function80078C04(object, game, data, controls, guest_stack);
        return;
    case 0x80078de8:
        (void)G3Function80078DE8(object, game, data);
        return;
    case 0x80078e40:
        (void)G3Function80078E40(object, game, data, controls, guest_stack);
        return;
    case 0x80079178:
        (void)G3Function80079178(object, game, data, controls, guest_stack);
        return;
    case 0x800792bc:
        (void)G3Function800792BC(object, game, data, controls, guest_stack);
        return;
    case 0x80079430:
        (void)G3Function80079430(object, game, data, controls, guest_stack);
        return;
    case 0x80079594:
        (void)G3Function80079594(object, game, data, controls, guest_stack);
        return;
    case 0x800796e0:
        (void)G3Function800796E0(object, game, data, controls, guest_stack);
        return;
    case 0x80079a90:
        (void)G3Function80079A90(object, game, data, controls, guest_stack);
        return;
    case 0x80079bc0:
        (void)G3Function80079BC0(object, game, data, controls, guest_stack);
        return;
    case 0x80079e70:
        (void)G3Function80079E70(object, game, data, controls, guest_stack);
        return;
    case 0x80079f40:
        (void)G3Function80079F40(object, game, data, controls, guest_stack);
        return;
    case 0x8007a19c:
        (void)G3Function8007A19C(object, game, data, controls, guest_stack);
        return;
    case 0x8007a2fc:
        (void)G3Function8007A2FC(object, game, data, controls, guest_stack);
        return;
    case 0x8007a5e8:
        (void)G3Function8007A5E8(object, game, data, controls, guest_stack);
        return;
    case 0x8007a708:
        (void)G3Function8007A708(object, game, data);
        return;
    case 0x8007a738:
        (void)G3Function8007A738(object, game, data, controls, guest_stack);
        return;
    case 0x8007a7f0:
        (void)G3Function8007A7F0(object, game, data, controls, guest_stack);
        return;
    case 0x8007a894:
        (void)G3Function8007A894(object, game, data, controls, guest_stack);
        return;
    case 0x8007a9a8:
        (void)G3Function8007A9A8(object, game, data, guest_stack);
        return;
    case 0x8007ac3c:
        (void)G3Function8007AC3C(object, game, data, controls, guest_stack);
        return;
    case 0x8007acf0:
        (void)G3Function8007ACF0(object, game, data, controls, guest_stack);
        return;
    case 0x8007ae0c:
        (void)G3Function8007AE0C(object, game, data, controls, guest_stack);
        return;
    case 0x8007ae78:
        (void)G3Function8007AE78(object, game, data, controls, guest_stack);
        return;
    case 0x8007af30:
        (void)G3Function8007AF30(object, game, data);
        return;
    case 0x8007afbc:
        (void)G3Function8007AFBC(object, game, data);
        return;
    case 0x8007b010:
        (void)G3Function8007B010(object, game, data, guest_stack);
        return;
    case 0x8007bab8:
        (void)G3Function8007BAB8(object, game, data, guest_stack);
        return;
    case 0x8007be98:
        (void)G3Function8007BE98(object, game, data, controls, guest_stack);
        return;
    case 0x8007eff8:
        (void)G3Function8007EFF8(object, game, data, guest_stack);
        return;
    case 0x8008018c:
        (void)G3Function8008018C(object, game, data, guest_stack);
        return;
    default:
        {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved player update target %08X\n", (unsigned int)target);
#endif
        }
        abort();
    }
}


uint32 G3DispatchTerrainRender(uint32 target, uint32 context, uint32 level, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    // The original caller already stores the ordering table at guest_stack + 0x10
    switch (target)
    {
    case 0x80084a64:
        return G3Function80084A64(context, level, camera, packets, guest_stack);
    default:
        {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved terrain render target %08X\n", (unsigned int)target);
#endif
        }
        abort();
    }
}

G3TimedScriptPollHandler G3FindTimedScriptPoll(uint32 target)
{
    return target == 0x80016f50 ? G3Function80016F50 : 0;
}

uint32 G3DispatchTimedScriptPoll(uint32 target, uint32 object, uint32 payload, uint32 guest_stack)
{
    switch (target)
    {
    case 0x80016f50:
        return G3Function80016F50(object, payload, guest_stack);
    default:
        {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved timed script poll target %08X\n", (unsigned int)target);
#endif
        }
        abort();
    }
}

void G3DispatchScriptValue(uint32 target, uint32 key, uint32 value, uint32 command, uint32 selector, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8003eb28:
        G3Function8003EB28();
        return;
    default:
        {
#ifndef NDEBUG
        fprintf(stderr, "G3 unresolved script value target %08X\n", (unsigned int)target);
#endif
        }
        abort();
    }
}

static uint32 G3ScriptTarget8001543C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001543C(object, command); }
static uint32 G3ScriptTarget800154A4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800154A4(object, command); }
static uint32 G3ScriptTarget800154D4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800154D4(); }
static uint32 G3ScriptTarget800154DC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800154DC(); }
static uint32 G3ScriptTarget800154E4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800154E4(object, command); }
static uint32 G3ScriptTarget80015510(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015510(object, command); }
static uint32 G3ScriptTarget800155D4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800155D4(); }
static uint32 G3ScriptTarget80015600(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015600(object, command); }
static uint32 G3ScriptTarget80015644(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015644(object, command); }
static uint32 G3ScriptTarget80015668(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015668(object, command); }
static uint32 G3ScriptTarget8001580C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001580C(object, command); }
static uint32 G3ScriptTarget8001583C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001583C(object, command); }
static uint32 G3ScriptTarget8001586C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001586C(object, command); }
static uint32 G3ScriptTarget8001589C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001589C(); }
static uint32 G3ScriptTarget800158A4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800158A4(); }
static uint32 G3ScriptTarget80015CCC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015CCC(object, command); }
static uint32 G3ScriptTarget80015CFC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015CFC(); }
static uint32 G3ScriptTarget80015D04(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015D04(object, command); }
static uint32 G3ScriptTarget80015D40(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015D40(object, command); }
static uint32 G3ScriptTarget80015F4C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80015F4C(object, command); }
static uint32 G3ScriptTarget80016174(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016174(guest_stack); }
static uint32 G3ScriptTarget80016248(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016248(); }
static uint32 G3ScriptTarget80016310(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016310(object, command); }
static uint32 G3ScriptTarget80016820(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016820(); }
static uint32 G3ScriptTarget80016828(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016828(); }
static uint32 G3ScriptTarget80016888(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016888(); }
static uint32 G3ScriptTarget800168E8(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800168E8(object, command); }
static uint32 G3ScriptTarget80016908(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016908(object, command); }
static uint32 G3ScriptTarget80016928(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016928(object); }
static uint32 G3ScriptTarget80016954(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016954(object); }
static uint32 G3ScriptTarget80016970(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016970(object, command); }
static uint32 G3ScriptTarget8001698C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001698C(object, command); }
static uint32 G3ScriptTarget800169C8(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800169C8(object, command); }
static uint32 G3ScriptTarget80016A04(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016A04(object, command); }
static uint32 G3ScriptTarget80016A24(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016A24(object, command); }
static uint32 G3ScriptTarget80016A68(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016A68(object, command); }
static uint32 G3ScriptTarget80016E20(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016E20(object, command); }
static uint32 G3ScriptTarget80016E64(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016E64(object, command); }
static uint32 G3ScriptTarget80016ECC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016ECC(); }
static uint32 G3ScriptTarget80016ED4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016ED4(); }
static uint32 G3ScriptTarget80016F00(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016F00(); }
static uint32 G3ScriptTarget80016F24(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80016F24(); }
static uint32 G3ScriptTarget80017384(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return script_suspension.RegisterThreshold(object, command); }
static uint32 G3ScriptTarget800173E0(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return script_suspension.CancelThreshold(object, command); }
static uint32 G3ScriptTarget800174B4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800174B4(object, command); }
static uint32 G3ScriptTarget80017598(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017598(); }
static uint32 G3ScriptTarget800175A0(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800175A0(); }
static uint32 G3ScriptTarget800175A8(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800175A8(); }
static uint32 G3ScriptTarget80017D00(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017D00(object, command); }
static uint32 G3ScriptTarget80017D80(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return game_progress.StartScriptTransition(command); }
static uint32 G3ScriptTarget80017DC0(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017DC0(); }
static uint32 G3ScriptTarget80017DC8(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017DC8(); }
static uint32 G3ScriptTarget80017E20(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017E20(); }
static uint32 G3ScriptTarget80017E40(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017E40(); }
static uint32 G3ScriptTarget80017E60(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017E60(); }
static uint32 G3ScriptTarget80017FA4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017FA4(object, command); }
static uint32 G3ScriptTarget80017FD4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80017FD4(object, command); }
static uint32 G3ScriptTarget80018034(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return game_progress.SetScriptTransitionColor(command); }
static uint32 G3ScriptTarget80018078(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018078(object, command); }
static uint32 G3ScriptTarget80018108(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018108(object, command); }
static uint32 G3ScriptTarget800181AC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800181AC(object, command); }
static uint32 G3ScriptTarget8001823C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return game_progress.SetScriptLevelTint(command); }
static uint32 G3ScriptTarget80018280(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018280(object, command); }
static uint32 G3ScriptTarget8001836C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return script_suspension.RegisterPlainText(object, command); }
static uint32 G3ScriptTarget800183E8(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return script_suspension.RegisterWideText(object, command); }
static uint32 G3ScriptTarget80018474(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018474(); }
static uint32 G3ScriptTarget8001847C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001847C(object, command); }
static uint32 G3ScriptTarget800184CC(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800184CC(object, command); }
static uint32 G3ScriptTarget80018508(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018508(object, command); }
static uint32 G3ScriptTarget80018558(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018558(object, command); }
static uint32 G3ScriptTarget800185A0(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800185A0(object, command); }
static uint32 G3ScriptTarget800185E4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800185E4(object, command); }
static uint32 G3ScriptTarget8001863C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001863C(object, command); }
static uint32 G3ScriptTarget80018688(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018688(object, command); }
static uint32 G3ScriptTarget8001877C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001877C(object, command); }
static uint32 G3ScriptTarget800187B0(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800187B0(); }
static uint32 G3ScriptTarget8001887C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001887C(object, command); }
static uint32 G3ScriptTarget800188E4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function800188E4(guest_stack); }
static uint32 G3ScriptTarget8001893C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function8001893C(); }
static uint32 G3ScriptTarget80018980(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018980(guest_stack); }
static uint32 G3ScriptTarget80018AD4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018AD4(guest_stack); }
static uint32 G3ScriptTarget80018C7C(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018C7C(object, command); }
static uint32 G3ScriptTarget80018CA4(uint32 object, uint32 command, uint32 guest_stack) { (void)object; (void)command; (void)guest_stack; return G3Function80018CA4(); }

struct G3KnownScriptCommand
{
    uint32 original;
    G3ScriptCommandHandler handler;
};

static const G3KnownScriptCommand g3_known_script_commands[149] =
{
    { 0x800152a4, G3Function800152A4 },
    { 0x800152d4, G3Function800152D4 },
    { 0x800153c8, G3Function800153C8 },
    { 0x800153fc, G3Function800153FC },
    { 0x8001543c, G3ScriptTarget8001543C },
    { 0x800154a4, G3ScriptTarget800154A4 },
    { 0x800154d4, G3ScriptTarget800154D4 },
    { 0x800154dc, G3ScriptTarget800154DC },
    { 0x800154e4, G3ScriptTarget800154E4 },
    { 0x80015510, G3ScriptTarget80015510 },
    { 0x8001553c, G3Function8001553C },
    { 0x800155d4, G3ScriptTarget800155D4 },
    { 0x800155dc, G3ScriptSetMinimumHeight },
    { 0x80015600, G3ScriptTarget80015600 },
    { 0x80015614, G3Function80015614 },
    { 0x80015644, G3ScriptTarget80015644 },
    { 0x80015668, G3ScriptTarget80015668 },
    { 0x800157dc, G3Function800157DC },
    { 0x8001580c, G3ScriptTarget8001580C },
    { 0x8001583c, G3ScriptTarget8001583C },
    { 0x8001586c, G3ScriptTarget8001586C },
    { 0x8001589c, G3ScriptTarget8001589C },
    { 0x800158a4, G3ScriptTarget800158A4 },
    { 0x800158ac, G3Function800158AC },
    { 0x800158e4, G3Function800158E4 },
    { 0x80015ba8, G3Function80015BA8 },
    { 0x80015ccc, G3ScriptTarget80015CCC },
    { 0x80015cfc, G3ScriptTarget80015CFC },
    { 0x80015d04, G3ScriptTarget80015D04 },
    { 0x80015d40, G3ScriptTarget80015D40 },
    { 0x80015df0, G3Function80015DF0 },
    { 0x80015e30, G3Function80015E30 },
    { 0x80015e64, G3Function80015E64 },
    { 0x80015e98, G3Function80015E98 },
    { 0x80015ecc, G3Function80015ECC },
    { 0x80015f0c, G3Function80015F0C },
    { 0x80015f4c, G3ScriptTarget80015F4C },
    { 0x80015f70, G3Function80015F70 },
    { 0x8001609c, G3Function8001609C },
    { 0x80016174, G3ScriptTarget80016174 },
    { 0x80016248, G3ScriptTarget80016248 },
    { 0x80016310, G3ScriptTarget80016310 },
    { 0x80016330, G3Function80016330 },
    { 0x80016574, G3Function80016574 },
    { 0x800165b8, G3Function800165B8 },
    { 0x80016820, G3ScriptTarget80016820 },
    { 0x80016828, G3ScriptTarget80016828 },
    { 0x80016888, G3ScriptTarget80016888 },
    { 0x800168e8, G3ScriptTarget800168E8 },
    { 0x80016908, G3ScriptTarget80016908 },
    { 0x80016928, G3ScriptTarget80016928 },
    { 0x80016954, G3ScriptTarget80016954 },
    { 0x80016970, G3ScriptTarget80016970 },
    { 0x8001698c, G3ScriptTarget8001698C },
    { 0x800169c8, G3ScriptTarget800169C8 },
    { 0x80016a04, G3ScriptTarget80016A04 },
    { 0x80016a24, G3ScriptTarget80016A24 },
    { 0x80016a44, ScriptSetVariable },
    { 0x80016a68, G3ScriptTarget80016A68 },
    { 0x80016aa0, ScriptAndVariables },
    { 0x80016ae4, ScriptOrVariables },
    { 0x80016b28, ScriptXorVariables },
    { 0x80016b6c, ScriptBranchIfNonzero },
    { 0x80016bdc, ScriptBranchIfZero },
    { 0x80016c4c, ScriptBranchIfEqual },
    { 0x80016cd0, ScriptBranchIfByteEqual },
    { 0x80016d44, G3Function80016D44 },
    { 0x80016d80, G3Function80016D80 },
    { 0x80016dbc, ScriptCallSequence },
    { 0x80016de4, G3Function80016DE4 },
    { 0x80016e20, G3ScriptTarget80016E20 },
    { 0x80016e64, G3ScriptTarget80016E64 },
    { 0x80016ea8, G3Function80016EA8 },
    { 0x80016ecc, G3ScriptTarget80016ECC },
    { 0x80016ed4, G3ScriptTarget80016ED4 },
    { 0x80016edc, G3Function80016EDC },
    { 0x80016f00, G3ScriptTarget80016F00 },
    { 0x80016f24, G3ScriptTarget80016F24 },
    { 0x8001722c, G3Function8001722C },
    { 0x8001725c, G3Function8001725C },
    { 0x8001727c, G3Function8001727C },
    { 0x800172dc, G3Function800172DC },
    { 0x80017384, G3ScriptTarget80017384 },
    { 0x800173e0, G3ScriptTarget800173E0 },
    { 0x80017410, G3Function80017410 },
    { 0x800174b4, G3ScriptTarget800174B4 },
    { 0x800174d8, G3Function800174D8 },
    { 0x80017518, G3Function80017518 },
    { 0x80017598, G3ScriptTarget80017598 },
    { 0x800175a0, G3ScriptTarget800175A0 },
    { 0x800175a8, G3ScriptTarget800175A8 },
    { 0x800175b0, G3Function800175B0 },
    { 0x80017618, G3Function80017618 },
    { 0x80017958, G3Function80017958 },
    { 0x80017d00, G3ScriptTarget80017D00 },
    { 0x80017d80, G3ScriptTarget80017D80 },
    { 0x80017dc0, G3ScriptTarget80017DC0 },
    { 0x80017dc8, G3ScriptTarget80017DC8 },
    { 0x80017dd0, G3Function80017DD0 },
    { 0x80017df8, G3Function80017DF8 },
    { 0x80017e20, G3ScriptTarget80017E20 },
    { 0x80017e40, G3ScriptTarget80017E40 },
    { 0x80017e60, G3ScriptTarget80017E60 },
    { 0x80017e80, G3Function80017E80 },
    { 0x80017ee0, G3ScriptSetTransitionPlacement },
    { 0x80017f40, G3Function80017F40 },
    { 0x80017fa4, G3ScriptTarget80017FA4 },
    { 0x80017fd4, G3ScriptTarget80017FD4 },
    { 0x80017ff8, ScriptSetLevelWord },
    { 0x8001801c, ScriptSetTargetValue },
    { 0x80018034, G3ScriptTarget80018034 },
    { 0x80018078, G3ScriptTarget80018078 },
    { 0x80018108, G3ScriptTarget80018108 },
    { 0x800181ac, G3ScriptTarget800181AC },
    { 0x8001823c, G3ScriptTarget8001823C },
    { 0x80018280, G3ScriptTarget80018280 },
    { 0x8001829c, G3Function8001829C },
    { 0x800182bc, G3Function800182BC },
    { 0x80018314, G3Function80018314 },
    { 0x8001836c, G3ScriptTarget8001836C },
    { 0x800183e8, G3ScriptTarget800183E8 },
    { 0x80018474, G3ScriptTarget80018474 },
    { 0x8001847c, G3ScriptTarget8001847C },
    { 0x800184cc, G3ScriptTarget800184CC },
    { 0x80018508, G3ScriptTarget80018508 },
    { 0x80018558, G3ScriptTarget80018558 },
    { 0x800185a0, G3ScriptTarget800185A0 },
    { 0x800185e4, G3ScriptTarget800185E4 },
    { 0x80018608, ScriptTrailAnimation },
    { 0x8001863c, G3ScriptTarget8001863C },
    { 0x80018688, G3ScriptTarget80018688 },
    { 0x800186dc, G3Function800186DC },
    { 0x8001877c, G3ScriptTarget8001877C },
    { 0x800187b0, G3ScriptTarget800187B0 },
    { 0x800187dc, G3Function800187DC },
    { 0x8001887c, G3ScriptTarget8001887C },
    { 0x800188e4, G3ScriptTarget800188E4 },
    { 0x8001893c, G3ScriptTarget8001893C },
    { 0x80018980, G3ScriptTarget80018980 },
    { 0x800189d4, G3Function800189D4 },
    { 0x80018a40, G3Function80018A40 },
    { 0x80018a84, G3Function80018A84 },
    { 0x80018ad4, G3ScriptTarget80018AD4 },
    { 0x80018b1c, G3Function80018B1C },
    { 0x80018b90, G3Function80018B90 },
    { 0x80018c00, G3Function80018C00 },
    { 0x80018c7c, G3ScriptTarget80018C7C },
    { 0x80018ca4, G3ScriptTarget80018CA4 },
    { 0x80018cc4, G3Function80018CC4 },
};

G3ScriptCommandHandler G3FindScriptCommandTarget(uint32 target, uint32 *identity)
{
    for (uint32 i = 0; i < 149; ++i)
    {
        if (g3_known_script_commands[i].original == target)
        {
            *identity = i;
            return g3_known_script_commands[i].handler;
        }
    }
    return 0;
}

uint32 G3OriginalScriptCommandTarget(uint32 identity)
{
    return g3_known_script_commands[identity].original;
}

uint32 G3DispatchScriptCommand(uint32 target, uint32 object, uint32 command, uint32 guest_stack)
{
    uint32 identity;
    G3ScriptCommandHandler handler = G3FindScriptCommandTarget(target, &identity);
    if (handler != 0)
        return handler(object, command, guest_stack);
#ifndef NDEBUG
    fprintf(stderr, "G3 unresolved script command target %08X\n", (unsigned int)target);
#endif
    abort();
}

uint32 G3DispatchFailure(const char *operation, uint32 target)
{
    {
#ifndef NDEBUG
    fprintf(stderr, "G3 unresolved %s target %08X\n", operation, (unsigned int)target);
#endif
    }
    abort();
}

uint32 G3DispatchModelDecoder(uint32 target, AnimationChannelDecoder &reader, AnimationChannel &destination)
{
    switch (target)
    {
    case 0x80030e9c:
        return reader.DecodeSamples(destination);
    case 0x80030ec8:
        return reader.DecodeConstant(destination);
    case 0x80030f00:
        return reader.DecodeDelta(destination);
    case 0x80030f58:
        return reader.DecodeSegments(destination);
    default:
        return G3DispatchFailure("model decoder", target);
    }
}

uint32 G3DispatchNearestPoint(uint32 target, uint8 *output, const uint8 *start, const uint8 *end, const uint8 *point, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8005fc70:
        return G3Function8005FC70(output, start, end, point);
    default:
        return G3DispatchFailure("nearest point", target);
    }
}

uint32 G3DispatchLinePlane(uint32 target, uint8 *output, const uint8 *start, const uint8 *end, const uint8 *normal, uint32 plane, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8005f518:
        return G3Function8005F518(output, start, end, normal, plane, guest_stack);
    default:
        return G3DispatchFailure("line plane", target);
    }
}

uint32 G3DispatchPolygonRender(uint32 target, uint32 model, uint32 vertices, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    switch (target)
    {
    case 0x80063c6c:
        return G3Function80063C6C(model, vertices, packets, order_table, guest_stack);
    default:
        return G3DispatchFailure("polygon renderer", target);
    }
}

void G3DispatchSceneRender(uint32 target, uint32 scene, uint32 camera, uint32 packets, uint32 order_table, uint32 guest_stack)
{
    switch (target)
    {
    case 0x8001ce1c:
        (void)G3Function8001CE1C(scene, camera, packets, order_table);
        return;
    default:
        (void)G3DispatchFailure("scene renderer", target);
    }
}

uint32 G3DispatchPrimitiveRender(uint32 target, const uint8 *model, const uint8 *object, const uint8 *vertices, const uint8 *matrix, uint32 packets, uint32 order_table)
{
    switch (target)
    {
    case 0x80019fc8:
        return G3Function80019FC8(model, object, vertices, matrix, packets, order_table);
    default:
        return G3DispatchFailure("primitive renderer", target);
    }
}

sint32 G3NativeMainEvent(void)
{
    return (sint32)G3EventCallback8002EBE0();
}

sint32 G3NativeClockEvent(void)
{
    game_progress.clock.OnCounter();
    return 0;
}

// Preserve the original fifth word already stored by the two-phase owner
uint32 G3DispatchObjectEvent(uint32 target, uint32 object, uint32 game, uint32 message, uint32 payload, uint32 phase, uint32 guest_stack)
{
    return G3DispatchStateEvent(target, object, game, message, payload, guest_stack);
}


// The original audio callback uses the same four-word call carrier contract
uint32 G3DispatchAudioParameter(uint32 target, uint32 owner, uint32 channel, uint32 parameter, uint32 value, uint32 guest_stack)
{
    return G3DispatchStateEvent(target, owner, channel, parameter, value, guest_stack);
}

void G3DispatchAudioFade(uint32 target, uint32 guest_stack)
{
    switch (target)
    {
    case 0x80011f98:
        (void)G3Function80011F98();
        return;
    case 0x800126bc:
        (void)G3Function800126BC();
        return;
    case 0x800126c4:
        (void)G3Function800126C4();
        return;
    case 0x800126cc:
        (void)G3Function800126CC();
        return;
    case 0x800126d4:
        (void)G3Function800126D4();
        return;
    case 0x800126dc:
        (void)G3Function800126DC();
        return;
    case 0x800126ec:
        (void)G3Function800126EC();
        return;
    case 0x800126f4:
        (void)game_progress.frame_buffers.MeasurePacketBytes();
        return;
    case 0x8001294c:
        (void)G3Function8001294C();
        return;
    case 0x80012a14:
        (void)G3Function80012A14();
        return;
    case 0x80012f94:
        (void)G3Function80012F94();
        return;
    case 0x80012f9c:
        (void)G3Function80012F9C();
        return;
    case 0x80014900:
        (void)G3Function80014900();
        return;
    case 0x800154d4:
        (void)G3Function800154D4();
        return;
    case 0x800154dc:
        (void)G3Function800154DC();
        return;
    case 0x800155d4:
        (void)G3Function800155D4();
        return;
    case 0x8001589c:
        (void)G3Function8001589C();
        return;
    case 0x800158a4:
        (void)G3Function800158A4();
        return;
    case 0x80015cfc:
        (void)G3Function80015CFC();
        return;
    case 0x80016248:
        (void)G3Function80016248();
        return;
    case 0x80016820:
        (void)G3Function80016820();
        return;
    case 0x80016828:
        (void)G3Function80016828();
        return;
    case 0x80016888:
        (void)G3Function80016888();
        return;
    case 0x80016ecc:
        (void)G3Function80016ECC();
        return;
    case 0x80016ed4:
        (void)G3Function80016ED4();
        return;
    case 0x80016f00:
        (void)G3Function80016F00();
        return;
    case 0x80017598:
        (void)G3Function80017598();
        return;
    case 0x800175a0:
        (void)G3Function800175A0();
        return;
    case 0x800175a8:
        (void)G3Function800175A8();
        return;
    case 0x80017dc0:
        (void)G3Function80017DC0();
        return;
    case 0x80017dc8:
        (void)G3Function80017DC8();
        return;
    case 0x80017e20:
        (void)G3Function80017E20();
        return;
    case 0x80017e40:
        (void)G3Function80017E40();
        return;
    case 0x80017e60:
        (void)G3Function80017E60();
        return;
    case 0x80018474:
        (void)G3Function80018474();
        return;
    case 0x800187b0:
        (void)G3Function800187B0();
        return;
    case 0x8001893c:
        (void)G3Function8001893C();
        return;
    case 0x80018ca4:
        (void)G3Function80018CA4();
        return;
    case 0x80019440:
        (void)G3ClearBss80019440();
        return;
    case 0x8001947c:
        (void)game_progress.clock.OnCounter();
        return;
    case 0x80020a04:
        (void)game_text_state.Initialize();
        return;
    case 0x80021aac:
        (void)G3Function80021AAC();
        return;
    case 0x80022dec:
        (void)game_text_state.RestoreQueue();
        return;
    case 0x80026438:
        (void)G3Function80026438();
        return;
    case 0x80026904:
        (void)G3Function80026904();
        return;
    case 0x80027fdc:
        (void)secondary_game_random.Next();
        return;
    case 0x80028498:
        (void)G3Function80028498();
        return;
    case 0x80028524:
        (void)G3Function80028524();
        return;
    case 0x80028f78:
        (void)G3Function80028F78();
        return;
    case 0x8002b484:
        (void)G3Function8002B484();
        return;
    case 0x8002daec:
        (void)game_progress.frame_buffers.PresentDisplay();
        return;
    case 0x8002dcc4:
        (void)game_progress.clock.Start();
        return;
    case 0x8002dd34:
        (void)game_progress.OnVBlank();
        return;
    case 0x8002dda8:
        (void)game_progress.OnDrawComplete();
        return;
    case 0x8002e218:
        (void)G3Function8002E218();
        return;
    case 0x8002ebe0:
        (void)G3EventCallback8002EBE0();
        return;
    case 0x8002ed54:
        (void)G3Function8002ED54();
        return;
    case 0x80030414:
        (void)InitializeAnimationPools();
        return;
    case 0x80033950:
        (void)G3Function80033950();
        return;
    case 0x8003525c:
        (void)voice_stream.CanPlay();
        return;
    case 0x80035348:
        (void)voice_stream.InitializePlayback();
        return;
    case 0x8003556c:
        (void)voice_stream.StopVoices();
        return;
    case 0x800356e4:
        (void)voice_stream.ResetPlayback();
        return;
    case 0x80035a80:
        (void)voice_stream.RequestPause();
        return;
    case 0x80035aa4:
        (void)voice_stream.Resume();
        return;
    case 0x80035ac8:
        (void)voice_stream.ClearPauseCount();
        return;
    case 0x80036158:
        (void)voice_stream.ClearDefault();
        return;
    case 0x800361d4:
        (void)G3Function800361D4();
        return;
    case 0x8003ac34:
        named_resources.Clear();
        return;
    case 0x8003e30c:
        (void)G3Function8003E30C();
        return;
    case 0x8003eb28:
        (void)G3Function8003EB28();
        return;
    case 0x8003ece0:
        (void)G3Function8003ECE0();
        return;
    case 0x8003ef1c:
        (void)audio_state.ResetLevelAudio();
        return;
    case 0x80046ad0:
        (void)game_progress.hud.Reset();
        return;
    case 0x80048130:
        (void)game_progress.mempack.Init();
        return;
    case 0x8004829c:
        (void)game_progress.mempack.Push();
        return;
    case 0x80048320:
        (void)game_progress.mempack.Pop();
        return;
    case 0x800487dc:
        (void)audio_state.Shutdown();
        return;
    case 0x80049040:
        (void)audio_state.ReverbMode();
        return;
    case 0x80049060:
        (void)audio_state.ReverbDepth();
        return;
    case 0x80049080:
        (void)audio_state.WaitForSampleTransfer();
        return;
    case 0x800490bc:
        (void)audio_state.EnableBankReverb();
        return;
    case 0x80049144:
        (void)audio_state.ClearBankReverb();
        return;
    case 0x8004917c:
        (void)audio_state.SequenceCount();
        return;
    case 0x80049434:
        (void)audio_state.ClearSequences();
        return;
    case 0x80049a60:
        (void)audio_state.PauseVoices();
        return;
    case 0x80049b20:
        (void)audio_state.ClearVoicePause();
        return;
    case 0x80049b44:
        (void)audio_state.ResumeVoices();
        return;
    case 0x80049df4:
        (void)G3Function80049DF4();
        return;
    case 0x8004aa4c:
        (void)G3Function8004AA4C();
        return;
    case 0x8004aaac:
        (void)G3Function8004AAAC();
        return;
    case 0x8004aafc:
        (void)G3Function8004AAFC();
        return;
    case 0x8004ac30:
        (void)G3Function8004AC30();
        return;
    case 0x8004adc4:
        (void)G3Function8004ADC4();
        return;
    case 0x8004adcc:
        (void)G3Function8004ADCC();
        return;
    case 0x8004ae40:
        (void)G3Function8004AE40();
        return;
    case 0x8004af30:
        (void)G3Function8004AF30();
        return;
    case 0x8004af38:
        (void)G3Function8004AF38();
        return;
    case 0x8004b1a4:
        (void)G3Function8004B1A4();
        return;
    case 0x8004b1ac:
        (void)G3Function8004B1AC();
        return;
    case 0x8004b1b4:
        (void)G3Function8004B1B4();
        return;
    case 0x8004b1bc:
        (void)G3Function8004B1BC();
        return;
    case 0x8004b1dc:
        (void)G3Function8004B1DC();
        return;
    case 0x8004b1e4:
        (void)G3Function8004B1E4();
        return;
    case 0x8004b1ec:
        (void)G3Function8004B1EC();
        return;
    case 0x8004b1f4:
        (void)G3Function8004B1F4();
        return;
    case 0x8004b1fc:
        (void)G3Function8004B1FC();
        return;
    case 0x8004b204:
        (void)G3Function8004B204();
        return;
    case 0x8004b20c:
        (void)G3Function8004B20C();
        return;
    case 0x8004b3a0:
        (void)G3Function8004B3A0();
        return;
    case 0x8004b3dc:
        (void)G3Function8004B3DC();
        return;
    case 0x8004b3e4:
        (void)G3Function8004B3E4();
        return;
    case 0x8004b658:
        (void)G3Function8004B658();
        return;
    case 0x8004b660:
        (void)G3Function8004B660();
        return;
    case 0x8004b668:
        (void)G3Function8004B668();
        return;
    case 0x8004b670:
        (void)G3Function8004B670();
        return;
    case 0x8004bc18:
        (void)audio_state.EnqueueStopAll();
        return;
    case 0x8004c380:
        (void)audio_state.StopAllSounds();
        return;
    case 0x8004d9b0:
        (void)G3Function8004D9B0();
        return;
    case 0x8004d9e0:
        (void)G3Function8004D9E0();
        return;
    case 0x8004dae4:
        (void)G3Function8004DAE4();
        return;
    case 0x8004dafc:
        (void)G3Function8004DAFC();
        return;
    case 0x8004db1c:
        (void)G3Function8004DB1C();
        return;
    case 0x8004dc44:
        (void)G3Function8004DC44();
        return;
    case 0x8004df3c:
        (void)G3Function8004DF3C();
        return;
    case 0x8004f5d4:
        (void)G3Function8004F5D4();
        return;
    case 0x80051864:
        (void)ResetLookCamera();
        return;
    case 0x800520cc:
        (void)IsLookCameraReady();
        return;
    case 0x800524e4:
        (void)game_progress.CancelCameraSearch();
        return;
    case 0x80055194:
        (void)G3Function80055194();
        return;
    case 0x80055580:
        (void)game_progress.ResetCameraTransition();
        return;
    case 0x80056064:
        (void)G3Function80056064();
        return;
    case 0x80056464:
        (void)G3Function80056464();
        return;
    case 0x80056924:
        (void)game_progress.CameraTransitionActive();
        return;
    case 0x80058b54:
        (void)G3Function80058B54();
        return;
    case 0x80060044:
        (void)collision_state.ResetContacts();
        return;
    case 0x80064de8:
        (void)archive_queue.ClearPending();
        return;
    case 0x800657c0:
        (void)intro_sequence.Reset();
        return;
    case 0x80066e98:
        (void)G3GetCardCoreSize80066E98();
        return;
    case 0x80067940:
        (void)G3Function80067940();
        return;
    case 0x80067c7c:
        (void)G3Function80067C7C();
        return;
    case 0x80067f64:
        (void)G3Function80067F64();
        return;
    case 0x8006898c:
        (void)G3GetMemoryCardSize8006898C();
        return;
    case 0x800697d0:
        (void)G3GetSaveContextSize800697D0();
        return;
    case 0x8006a624:
        (void)G3Function8006A624();
        return;
    case 0x8006a6bc:
        (void)G3Function8006A6BC();
        return;
    case 0x8006b2f4:
        (void)G3SaveDataSize8006B2F4();
        return;
    case 0x8006d4c8:
        (void)G3Function8006D4C8();
        return;
    case 0x8006db98:
        (void)costume_state.DetachModelParts();
        return;
    case 0x8006dc34:
        (void)costume_state.BindModelParts();
        return;
    case 0x800752b8:
        (void)particle_trails.Reserve();
        return;
    case 0x800752d8:
        (void)particle_trails.Reset();
        return;
    case 0x800760c0:
        (void)InitializeFollowMotion();
        return;
    case 0x80081010:
        (void)G3Function80081010();
        return;
    case 0x8008101c:
        (void)G3Function8008101C();
        return;
    case 0x8008102c:
        (void)G3Function8008102C();
        return;
    case 0x800810fc:
        (void)controller_vibration.ResetEffects();
        return;
    case 0x80081154:
        (void)controller_vibration.ResetMotorState();
        return;
    case 0x80081c58:
        (void)G3Function80081C58();
        return;
    case 0x80094f54:
        (void)G3ConsoleFlush80094F54();
        return;
    default:
        break;
    }
    uint32 identity_id;
    uint32 module_base;
    uint32 offset;
    if (level_code_registry.Resolve(target, &identity_id, &module_base, &offset))
    {
        if (identity_id == 15 && offset == 0x710)
        {
            (void)G3SnowWeaponContact();
            return;
        }
        if (identity_id == 39 && offset == 0x3d8)
        {
            (void)G3MstrdbgNoop03D8();
            return;
        }
        if (identity_id == 39 && offset == 0x8bc)
        {
            (void)G3MstrdbgNoop08BC();
            return;
        }
        if (identity_id == 39 && offset == 0x7e48)
        {
            (void)G3MstrdbgNoop7E48();
            return;
        }
        if (identity_id == 39 && offset == 0x7e7c)
        {
            (void)G3MstrdbgAccept7E7C();
            return;
        }
        if (identity_id == 56 && offset == 0xb10)
        {
            (void)G3WaterFanCollide();
            return;
        }
        if (identity_id == 60 && offset == 0x59c)
        {
            (void)G3HitchupCollide();
            return;
        }
        if (identity_id == 65 && offset == 0x604)
        {
            (void)G3MonsterNoop0604();
            return;
        }
        if (identity_id == 65 && offset == 0xa30)
        {
            (void)G3MonsterNoop0A30();
            return;
        }
        if (identity_id == 65 && offset == 0x6550)
        {
            (void)G3MonsterConstant6550();
            return;
        }
        if (identity_id == 65 && offset == 0x72d0)
        {
            (void)G3MonsterNoop72D0();
            return;
        }
        if (identity_id == 65 && offset == 0x7304)
        {
            (void)G3MonsterConstant7304();
            return;
        }
        if (identity_id == 65 && offset == 0x7bc8)
        {
            (void)G3MonsterNoop7BC8();
            return;
        }
        if (identity_id == 67 && offset == 0x55c)
        {
            (void)G3ChunkNoOperation();
            return;
        }
        if (identity_id == 77 && offset == 0x12e4)
        {
            (void)G3FanFinish();
            return;
        }
    }
    (void)G3DispatchFailure("audio fade without reviewed zero-argument ABI", target);
}

extern "C" void g3_main_8002ebe8(uint32 guest_stack, uint32 guest_return)
{
    (void)G3Main8002EBE8(guest_stack);
}

uint32 G3StateWait8002E8F4(G3MainState *state)
{
    FUNCTION_MARKER(0x8002e8f4, "SLUS_008.06");
    uint32 game = game_progress.game_root_address;
    if (game_progress.elapsed_fields >= 151)
    {
        state->current = 6;
        state->choice = 0;
    }
    return 6;
}

uint32 G3StateExit8002EBCC(G3MainState *state)
{
    FUNCTION_MARKER(0x8002ebcc, "SLUS_008.06");
    state->exit_requested = 1;
    return 1;
}

void G3StateIdle8002EBD8(void)
{
    FUNCTION_MARKER(0x8002ebd8, "SLUS_008.06");
}

static void G3MainNoop(G3MainState *state, uint32 guest_stack) { (void)state; (void)guest_stack; G3Function8002E218(); }
static void G3MainStartup(G3MainState *state, uint32 guest_stack) { (void)G3StateStartup8002E220(state, guest_stack); }
static void G3MainRun(G3MainState *state, uint32 guest_stack) { (void)G3StateRun8002E370(state, 0, 0, guest_stack); }
static void G3MainLoad(G3MainState *state, uint32 guest_stack) { (void)G3StateLoad8002E61C(state, guest_stack); }
static void G3MainWarning(G3MainState *state, uint32 guest_stack) { (void)G3StateWarning8002E7EC(state, guest_stack); }
static void G3MainWait(G3MainState *state, uint32 guest_stack) { (void)guest_stack; (void)G3StateWait8002E8F4(state); }
static void G3MainMovie(G3MainState *state, uint32 guest_stack) { (void)state->PlayMovie(guest_stack); }
static void G3MainExit(G3MainState *state, uint32 guest_stack) { (void)guest_stack; (void)G3StateExit8002EBCC(state); }
static void G3MainIdle(G3MainState *state, uint32 guest_stack) { (void)state; (void)guest_stack; G3StateIdle8002EBD8(); }

struct G3KnownMainStateTarget
{
    uint32 original;
    G3MainStateHandler handler;
};

static const G3KnownMainStateTarget g3_known_main_states[9] =
{
    { 0x8002e218, G3MainNoop }, { 0x8002e220, G3MainStartup },
    { 0x8002e370, G3MainRun }, { 0x8002e61c, G3MainLoad },
    { 0x8002e7ec, G3MainWarning }, { 0x8002e8f4, G3MainWait },
    { 0x8002e924, G3MainMovie }, { 0x8002ebcc, G3MainExit },
    { 0x8002ebd8, G3MainIdle }
};

static sint32 G3FindMainStateTarget(uint32 target)
{
    for (uint32 i = 0; i < 9; ++i)
        if (g3_known_main_states[i].original == target)
            return (sint32)i;
    return -1;
}

G3MainStateTargets main_state_targets;

void G3MainStateTargets::Initialize()
{
    for (uint32 i = 0; i < 9; ++i)
    {
        handlers[i].handler = g3_known_main_states[i].handler;
        handlers[i].identity = i;
        handlers[i].unresolved = 0;
    }
}

uint32 G3MainStateTargets::Read(uint32 index) const
{
    if (handlers[index].handler != 0)
        return g3_known_main_states[handlers[index].identity].original;
    return handlers[index].unresolved;
}

void G3MainStateTargets::Set(uint32 index, uint32 target)
{
    sint32 match = G3FindMainStateTarget(target);
    if (match >= 0)
    {
        handlers[index].handler = g3_known_main_states[match].handler;
        handlers[index].identity = (uint32)match;
        handlers[index].unresolved = 0;
        return;
    }
    handlers[index].handler = 0;
    handlers[index].unresolved = target;
}

void G3MainStateTargets::Invoke(uint32 index, G3MainState *state, uint32 guest_stack) const
{
    if (handlers[index].handler != 0)
        handlers[index].handler(state, guest_stack);
    else
        (void)G3DispatchFailure("main state", handlers[index].unresolved);
}

void G3DispatchMainState(uint32 target, G3MainState *state, uint32 guest_stack)
{
    sint32 match = G3FindMainStateTarget(target);
    if (match >= 0)
        g3_known_main_states[match].handler(state, guest_stack);
    else
        (void)G3DispatchFailure("main state", target);
}



sint32 G3NativeAudioEvent(void)
{
    return (sint32)audio_state.Tick();
}

uint32 G3DispatchAllocatedVoice(uint32 target, uint32 mask)
{
    switch (target)
    {
    case 0x80035250: return voice_stream.SetVoiceMask(mask);
    default: return G3DispatchFailure("allocated voice", target);
    }
}
