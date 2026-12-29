#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

static uint32 ResetMusicFromMenu(uint32)
{
    return audio_state.ResetMusicTicks();
}

static DebugMenuRow debug_menu_rows[135] = {
    {0x00000002, 0x00000000, 0x00000000, "debug menu + cheats off",        0x00000000, 0,                                  &DebugMenuState::ExitAndToggleCheats, 0               },
    {0x00000000, 0x00000000, 0x00000000, "short short stats",              0x04000000, &game_progress.main_flags,          0,                                    0               },
    {0x00000000, 0x00000000, 0x00000000, "short stats",                    0x00000004, &game_progress.main_flags,          0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "collectables menu...",           0x00000000, 0,                                  0,                                    &debug_menus[8] },
    {0x00000000, 0x00000000, 0x00000000, "stop countdown",                 0x00010000, &game_progress.system_flags,        0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "sound menu...",                  0x00000000, 0,                                  0,                                    &debug_menus[1] },
    {0x00000000, 0x00000000, 0x00000000, "sound debug1",                   0x20000000, &game_progress.main_flags,          0,                                    0               },
    {0x00000000, 0x00000000, 0x00000000, "show voice",                     0x00020000, &game_progress.system_flags,        0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "level select menu...",           0x00000000, 0,                                  0,                                    &debug_menus[2] },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000001, 0x00000000, 0x0000007f, "g music vol",                    0x00000000, &game_progress.sound.music_volume,  0,                                    0               },
    {0x00000001, 0x00000000, 0x0000007f, "g sfx vol",                      0x00000000, &game_progress.sound.effect_volume, 0,                                    0               },
    {0x00000001, 0x00000000, 0x0000007f, "g voice vol",                    0x00000000, &game_progress.sound.voice_volume,  0,                                    0               },
    {0x00000000, 0x00000000, 0x00000000, "show voice",                     0x00020000, &game_progress.system_flags,        0,                                    0               },
    {0x00000002, 0x00000000, 0x00000000, "cleanse me of all musics",       0x00000000, 0,                                  &ResetMusicFromMenu,                  0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...",         0x00000000, 0,                                  0,                                    &debug_menus[3] },
    {0x00000002, 0x00000000, 0x00000000, "snow96",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "clue1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "egypt01",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gtown2",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "pirate45",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "war01",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "wwgex1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000003, 0x00000000, 0x00000000, "bonus levels...",                0x00000000, 0,                                  0,                                    &debug_menus[6] },
    {0x00000003, 0x00000000, 0x00000000, "secret levels...",               0x00000000, 0,                                  0,                                    &debug_menus[7] },
    {0x00000003, 0x00000000, 0x00000000, "hub levels...",                  0x00000000, 0,                                  0,                                    &debug_menus[4] },
    {0x00000003, 0x00000000, 0x00000000, "fly levels...",                  0x00000000, 0,                                  0,                                    &debug_menus[5] },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu 1...",         0x00000000, 0,                                  0,                                    &debug_menus[2] },
    {0x00000002, 0x00000000, 0x00000000, "myth2",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "anime1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "beane1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "oz01",                           0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "city1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "mob01",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "endboss1",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...",         0x00000000, 0,                                  0,                                    &debug_menus[3] },
    {0x00000002, 0x00000000, 0x00000000, "gexcave5",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gexcave6",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gexcave7",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gexcave8",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...",         0x00000000, 0,                                  0,                                    &debug_menus[3] },
    {0x00000002, 0x00000000, 0x00000000, "fly77",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu...",           0x00000000, 0,                                  0,                                    &debug_menus[2] },
    {0x00000002, 0x00000000, 0x00000000, "dsnw1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "burro1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gator13",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "roo11",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "tank11",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000003, 0x00000000, 0x00000000, "level select menu...",           0x00000000, 0,                                  0,                                    &debug_menus[2] },
    {0x00000002, 0x00000000, 0x00000000, "fired1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "akuj1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "joyz1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "water16",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[0] },
    {0x00000001, 0x00000000, 0x00000064, "fly coins",                      0x00000000, &game_progress.level_item_count,    0,                                    0               },
    {0x00000001, 0x00000000, 0x00000064, "paw coins",                      0x00000000, &game_progress.paw_coins,           0,                                    0               },
    {0x00000001, 0x00000000, 0x00000064, "bonus coins",                    0x00000000, &game_progress.bonus_coins,         0,                                    0               },
    {0x00000001, 0x00000000, 0x00000004, "remotes",                        0x00000000, &game_progress.remote_count,        0,                                    0               },
    {0x00000002, 0x00000000, 0x00000000, "get reward remote",              0x00000000, 0,                                  &DebugMenuState::AwardRemote,         0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main levels...",                 0x00000000, 0,                                  0,                                    &debug_menus[10]},
    {0x00000003, 0x00000000, 0x00000000, "boss levels...",                 0x00000000, 0,                                  0,                                    &debug_menus[11]},
    {0x00000003, 0x00000000, 0x00000000, "bonus levels...",                0x00000000, 0,                                  0,                                    &debug_menus[12]},
    {0x00000003, 0x00000000, 0x00000000, "secret levels...",               0x00000000, 0,                                  0,                                    &debug_menus[13]},
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[9] },
    {0x00000002, 0x00000000, 0x00000000, "snow96",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "clue1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "egypt01",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "war01",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gtown2",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "pirate45",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "myth2",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "anime1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "beane1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "city1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "mob01",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[9] },
    {0x00000002, 0x00000000, 0x00000000, "wwgex1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "oz01",                           0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "endboss1",                       0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[9] },
    {0x00000002, 0x00000000, 0x00000000, "roo11",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "burro1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "dsnw1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gator11",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "tank11",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[9] },
    {0x00000002, 0x00000000, 0x00000000, "akuj1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "fired1",                         0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "water16",                        0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000002, 0x00000000, 0x00000000, "joyz1",                          0x00000000, 0,                                  &DebugMenuState::SelectDebugLevel,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "watch movies...",                0x00000000, 0,                                  0,                                    &debug_menus[15]},
    {0x00000003, 0x00000000, 0x00000000, "other movies...",                0x00000000, 0,                                  0,                                    &debug_menus[16]},
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[14]},
    {0x00000002, 0x00000000, 0x00000000, "snow",                           0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "clue",                           0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "egypt",                          0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "war",                            0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "gtown",                          0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "pirate",                         0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "myth",                           0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "beane",                          0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "anime",                          0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "mob",                            0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "city",                           0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "wwgex",                          0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "oz",                             0x00000000, 0,                                  &DebugMenuState::SelectLevelMovie,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000003, 0x00000000, 0x00000000, "main menu...",                   0x00000000, 0,                                  0,                                    &debug_menus[14]},
    {0x00000002, 0x00000000, 0x00000000, "intro",                          0x00000000, 0,                                  &DebugMenuState::SelectStoryMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "ending",                         0x00000000, 0,                                  &DebugMenuState::SelectStoryMovie,    0               },
    {0x00000002, 0x00000000, 0x00000000, "credits",                        0x00000000, 0,                                  &DebugMenuState::SelectStoryMovie,    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
    {0x00000002, 0x00000000, 0x00000000, "hi, den. i miss you. love, dad", 0x00000000, 0,                                  0,                                    0               },
    {0x00000004, 0x00000000, 0x00000000, 0,                                0x00000000, 0,                                  0,                                    0               },
};

DebugMenu debug_menus[18] = {
    {0, &debug_menu_rows[0]  },
    {0, &debug_menu_rows[10] },
    {0, &debug_menu_rows[17] },
    {0, &debug_menu_rows[31] },
    {0, &debug_menu_rows[41] },
    {0, &debug_menu_rows[48] },
    {0, &debug_menu_rows[52] },
    {0, &debug_menu_rows[60] },
    {0, &debug_menu_rows[67] },
    {0, &debug_menu_rows[74] },
    {0, &debug_menu_rows[79] },
    {0, &debug_menu_rows[92] },
    {0, &debug_menu_rows[97] },
    {0, &debug_menu_rows[104]},
    {0, &debug_menu_rows[110]},
    {0, &debug_menu_rows[113]},
    {0, &debug_menu_rows[128]},
    {0, &debug_menu_rows[133]},
};

DebugMenuState debug_menu_state = {0, &debug_menus[0]};

DebugMenuRow &DebugMenuState::RemoteRow()
{
    return debug_menu_rows[71];
}

void DebugMenuState::Initialize()
{
    RemoteRow().minimum = 0;
    RemoteRow().maximum = 4;
    sel_row = 0;
    cur_menu = &debug_menus[0];
    for (uint32 index = 0; index < 18; ++index)
    {
        debug_menus[index].saved_row = 0;
    }
}

static char debug_menu_header[] = "$\t\t@MW\n";

struct DebugMovieChoice
{
    const char *name;
    uint32 movie;
};

static const DebugMovieChoice level_movies[13] = {
    {"snow",   3 },
    {"clue",   4 },
    {"egypt",  5 },
    {"gtown",  7 },
    {"pirate", 8 },
    {"war",    6 },
    {"myth",   9 },
    {"anime",  11},
    {"beane",  10},
    {"city",   13},
    {"mob",    12},
    {"wwgex",  14},
    {"oz",     15},
};

static const DebugMovieChoice story_movies[3] = {
    {"intro",   1 },
    {"ending",  16},
    {"credits", 2 },
};

uint32 DebugMenuState::CountRows(const DebugMenuRow *entry)
{
    FUNCTION_MARKER(0x80011A58, "SLUS_008.06");
    uint32 index = 0;
    while (entry != 0)
    {
        uint32 type = entry->kind;
        ++entry;
        if (type == 4)
            break;
        ++index;
    }
    return index;
}

void DebugMenuState::SaveSelection()
{
    FUNCTION_MARKER(0x80011A84, "SLUS_008.06");
    cur_menu->saved_row = sel_row;
}

void DebugMenuState::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011ac4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *player = game_progress.level_bindings.player;
    DebugMenu *base_menu = cur_menu;
    uint32 flags = ObjectSlot::Checked(player).state.render.flags;
    ObjectSlot::Checked(player).state.render.flags = flags | 0x100;
    uint32 count = CountRows(base_menu->rows);
    if (count == 0)
        return;
    if (sel_row >= count)
        sel_row = 0;
    debug_menu_header[4] = (char)(count + 0x41);
    uint32 last = count - 1;
    TextFormatOperands operands = {};
    PrintDiagnostic(debug_menu_header, operands);
    const DebugMenuRow *entry = base_menu->rows;
    uint32 row = 0;
    if (entry->kind != 4)
    {
        do
        {
            PrintDiagnostic("\t\t ", operands);
            uint32 sel = sel_row;
            const char *indicator = sel == row ? " >> " : "\t";
            ++row;
            PrintDiagnostic(indicator, operands);
            const char *text = entry->text;
            ++entry;
            PrintDiagnostic(text, operands);
            PrintDiagnostic("\n", operands);
        } while (entry->kind != 4);
    }
    PrintDiagnostic("$\t\t\n", operands);
    entry = base_menu->rows;
    if (entry->kind != 4)
    {
        do
        {
            PrintDiagnostic("\t\t ", operands);
            uint32 kind = entry->kind;
            if (kind == 0)
            {
                uint32 *native_val = entry->value;
                uint32 mask = entry->mask;
                uint32 current = *native_val;
                PrintDiagnostic((current & mask) == mask ? "\t\t\t\t\t\t\t\t\tyes   " : "\t\t\t\t\t\t\t\t\t    no", operands);
            }
            else if (kind == 1)
            {
                uint32 *native_val = entry->value;
                operands.fmt_arg0 = *native_val;
                PrintDiagnostic("\t\t\t\t\t\t\t\t\t\t%d", operands);
            }
            PrintDiagnostic("\n", operands);
            ++entry;
        } while (entry->kind != 4);
    }
    uint32 sel = sel_row;
    uint32 step = 1;
    if (base_menu->rows[sel].kind == 1)
    {
        uint32 held = game_progress.mapped_controls[0].buttons.held;
        if ((held & 0x200) != 0)
            step = 10;
        else if ((held & 0x400) != 0)
            step = 100;
        else if ((held & 0x800) != 0)
            step = 1000;
    }
    uint32 pressed = game_progress.mapped_controls[0].buttons.pressed;
    bool clamp = true;
    if ((pressed & 1) != 0)
    {
        uint32 index = sel_row;
        sel_row = (sint32)index > 0 ? index - 1 : last;
    }
    else if ((pressed & 2) != 0)
    {
        uint32 index = sel_row;
        sel_row = (sint32)index < (sint32)last ? index + 1 : 0;
    }
    else if ((pressed & 4) != 0 || (game_progress.raw_controls[0].pressed & 0x80) != 0)
    {
        uint32 index = sel_row;
        entry = base_menu->rows + index;
        uint32 kind = entry->kind;
        if (kind == 0)
        {
            uint32 *native_val = entry->value;
            uint32 mask = entry->mask;
            uint32 current = *native_val;
            *native_val = current | mask;
        }
        else if (kind == 2 && (game_progress.raw_controls[0].pressed & 0x80) != 0)
        {
            if (entry->action != 0)
                (void)entry->action(frame);
        }
        else
        {
            index = sel_row;
            entry = base_menu->rows + index;
            kind = entry->kind;
            if (kind == 1)
            {
                uint32 *native_val = entry->value;
                uint32 current = *native_val;
                *native_val = current - step;
            }
            else if (kind == 3)
            {
                base_menu->saved_row = index;
                cur_menu = entry->submenu;
                uint32 restored = cur_menu->saved_row;
                sel_row = restored;
                return;
            }
        }
    }
    else if ((pressed & 8) != 0)
    {
        uint32 index = sel_row;
        entry = base_menu->rows + index;
        uint32 kind = entry->kind;
        if (kind == 0)
        {
            uint32 *native_val = entry->value;
            uint32 mask = entry->mask;
            uint32 current = *native_val;
            *native_val = current & ~mask;
        }
        else if (kind == 1)
        {
            uint32 *native_val = entry->value;
            uint32 current = *native_val;
            *native_val = current + step;
        }
        else
            clamp = false;
    }
    if (clamp)
    {
        uint32 index = sel_row;
        entry = base_menu->rows + index;
        if (entry->kind == 1)
        {
            uint32 *native_val = entry->value;
            uint32 minimum = entry->minimum;
            uint32 current = *native_val;
            if ((sint32)current < (sint32)minimum)
                *native_val = minimum;
            index = sel_row;
            entry = base_menu->rows + index;
            native_val = entry->value;
            uint32 maximum = entry->maximum;
            current = *native_val;
            if ((sint32)maximum < (sint32)current)
                *native_val = maximum;
        }
    }
    if (cur_menu == &debug_menus[1])
    {
        audio_state.SetSequenceVolumeOption(0xffffffff);
        audio_state.SetSoundVolumeOption(0xffffffff);
        return;
    }
    return;
}

uint32 DebugMenuState::SelectLevelMovie(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001278C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = 0;
    do
    {
        uint32 index = debug_menu_state.sel_row;
        const char *text = debug_menu_state.cur_menu->rows[index].text;
        uint32 comparison = (uint32)strcmp(text, level_movies[count].name);
        count += 1;
        if (comparison == 0)
        {
            uint32 movie = level_movies[count - 1].movie;
            game_progress.main_state.movie_idx = movie;
            break;
        }
    } while (count < 13);
    game_progress.main_state.movie_pending = 1;
    level_selection.EnterByIndex(0x17, frame);
    game_progress.play_mode = (uint16)(0);
    return LevelBindings::root;
}

uint32 DebugMenuState::SelectStoryMovie(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012830, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 count = 0;
    do
    {
        uint32 index = debug_menu_state.sel_row;
        const char *text = debug_menu_state.cur_menu->rows[index].text;
        uint32 comparison = (uint32)strcmp(text, story_movies[count].name);
        ++count;
        if (comparison == 0)
        {
            uint32 sel = story_movies[count - 1].movie;
            game_progress.main_state.movie_idx = sel;
            break;
        }
    } while (count < 3);
    game_progress.main_state.movie_pending = 1;
    level_selection.EnterByIndex(0x17, frame);
    game_progress.play_mode = (uint16)(0);
    return LevelBindings::root;
}

uint32 DebugMenuState::AwardRemote(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012954, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *reward = game_progress.AwardLevelPickup(&game_progress, frame);
    uint32 level = game_progress.cur_level;
    uint32 result = level - 20;
    if (level - 11 >= 5)
    {
        result = result < 3 ? 1 : 0;
        if (result == 0)
            return result;
    }
    if (reward == 0)
        return result;
    ObjectEventHandler handler = reward->state.render.event_handler;
    result = handler.Empty() ? 0 : handler.Invoke(reward, &game_progress, 0x7ee, 0, frame);
    return result;
}

uint32 DebugMenuState::ExitAndToggleCheats(uint32)
{
    FUNCTION_MARKER(0x800129cc, "SLUS_008.06");
    game_progress.ResumePlay();
    uint32 flags = game_progress.main_flags;
    game_progress.game_mode = (uint16)(0);
    game_progress.main_flags = flags ^ 0x40000;
    return LevelBindings::root;
}
