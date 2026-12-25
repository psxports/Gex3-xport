#include "xport.h"
#include "psx.h"
#include "game_functions.h"

static const DebugMenuRow debug_menu_rows[135] =
{
    {0x00000002, 0x00000000, 0x00000000, "debug menu + cheats off", 0x00000000, 0, &G3Function800129CC, 0},
    {0x00000000, 0x00000000, 0x00000000, "short short stats", 0x04000000, &game_progress.main_flags, 0, 0},
    {0x00000000, 0x00000000, 0x00000000, "short stats", 0x00000004, &game_progress.main_flags, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "collectables menu...", 0x00000000, 0, 0, &debug_menus[8]},
    {0x00000000, 0x00000000, 0x00000000, "stop countdown", 0x00010000, &game_progress.system_flags, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "sound menu...", 0x00000000, 0, 0, &debug_menus[1]},
    {0x00000000, 0x00000000, 0x00000000, "sound debug1", 0x20000000, &game_progress.main_flags, 0, 0},
    {0x00000000, 0x00000000, 0x00000000, "show voice", 0x00020000, &game_progress.system_flags, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "level select menu...", 0x00000000, 0, 0, &debug_menus[2]},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000001, 0x00000000, 0x0000007f, "g music vol", 0x00000000, &game_progress.sound.volume_a, 0, 0},
    {0x00000001, 0x00000000, 0x0000007f, "g sfx vol", 0x00000000, &game_progress.sound.volume_b, 0, 0},
    {0x00000001, 0x00000000, 0x0000007f, "g voice vol", 0x00000000, &game_progress.sound.volume_c, 0, 0},
    {0x00000000, 0x00000000, 0x00000000, "show voice", 0x00020000, &game_progress.system_flags, 0, 0},
    {0x00000002, 0x00000000, 0x00000000, "cleanse me of all musics", 0x00000000, 0, &G3Function8003EF8C, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...", 0x00000000, 0, 0, &debug_menus[3]},
    {0x00000002, 0x00000000, 0x00000000, "snow96", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "clue1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "egypt01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gtown2", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "pirate45", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "war01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "wwgex1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000003, 0x00000000, 0x00000000, "bonus levels...", 0x00000000, 0, 0, &debug_menus[6]},
    {0x00000003, 0x00000000, 0x00000000, "secret levels...", 0x00000000, 0, 0, &debug_menus[7]},
    {0x00000003, 0x00000000, 0x00000000, "hub levels...", 0x00000000, 0, 0, &debug_menus[4]},
    {0x00000003, 0x00000000, 0x00000000, "fly levels...", 0x00000000, 0, 0, &debug_menus[5]},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu 1...", 0x00000000, 0, 0, &debug_menus[2]},
    {0x00000002, 0x00000000, 0x00000000, "myth2", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "anime1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "beane1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "oz01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "city1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "mob01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "endboss1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...", 0x00000000, 0, 0, &debug_menus[3]},
    {0x00000002, 0x00000000, 0x00000000, "gexcave5", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gexcave6", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gexcave7", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gexcave8", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu 2...", 0x00000000, 0, 0, &debug_menus[3]},
    {0x00000002, 0x00000000, 0x00000000, "fly77", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu...", 0x00000000, 0, 0, &debug_menus[2]},
    {0x00000002, 0x00000000, 0x00000000, "dsnw1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "burro1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gator13", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "roo11", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "tank11", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000003, 0x00000000, 0x00000000, "level select menu...", 0x00000000, 0, 0, &debug_menus[2]},
    {0x00000002, 0x00000000, 0x00000000, "fired1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "akuj1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "joyz1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "water16", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[0]},
    {0x00000001, 0x00000000, 0x00000064, "fly coins", 0x00000000, &game_progress.level_item_count, 0, 0},
    {0x00000001, 0x00000000, 0x00000064, "paw coins", 0x00000000, &game_progress.item_count_a, 0, 0},
    {0x00000001, 0x00000000, 0x00000064, "bonus coins", 0x00000000, &game_progress.item_count_b, 0, 0},
    {0x00000001, 0x00000000, 0x00000004, "remotes", 0x00000000, &game_progress.item_count_c, 0, 0},
    {0x00000002, 0x00000000, 0x00000000, "get reward remote", 0x00000000, 0, &G3Function80012954, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main levels...", 0x00000000, 0, 0, &debug_menus[10]},
    {0x00000003, 0x00000000, 0x00000000, "boss levels...", 0x00000000, 0, 0, &debug_menus[11]},
    {0x00000003, 0x00000000, 0x00000000, "bonus levels...", 0x00000000, 0, 0, &debug_menus[12]},
    {0x00000003, 0x00000000, 0x00000000, "secret levels...", 0x00000000, 0, 0, &debug_menus[13]},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[9]},
    {0x00000002, 0x00000000, 0x00000000, "snow96", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "clue1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "egypt01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "war01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gtown2", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "pirate45", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "myth2", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "anime1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "beane1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "city1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "mob01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[9]},
    {0x00000002, 0x00000000, 0x00000000, "wwgex1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "oz01", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "endboss1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[9]},
    {0x00000002, 0x00000000, 0x00000000, "roo11", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "burro1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "dsnw1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "gator11", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "tank11", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[9]},
    {0x00000002, 0x00000000, 0x00000000, "akuj1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "fired1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "water16", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000002, 0x00000000, 0x00000000, "joyz1", 0x00000000, 0, &G3Function80012720, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "watch movies...", 0x00000000, 0, 0, &debug_menus[15]},
    {0x00000003, 0x00000000, 0x00000000, "other movies...", 0x00000000, 0, 0, &debug_menus[16]},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[14]},
    {0x00000002, 0x00000000, 0x00000000, "snow", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "clue", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "egypt", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "war", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "gtown", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "pirate", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "myth", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "beane", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "anime", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "mob", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "city", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "wwgex", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000002, 0x00000000, 0x00000000, "oz", 0x00000000, 0, &G3Function8001278C, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000003, 0x00000000, 0x00000000, "main menu...", 0x00000000, 0, 0, &debug_menus[14]},
    {0x00000002, 0x00000000, 0x00000000, "intro", 0x00000000, 0, &G3Function80012830, 0},
    {0x00000002, 0x00000000, 0x00000000, "ending", 0x00000000, 0, &G3Function80012830, 0},
    {0x00000002, 0x00000000, 0x00000000, "credits", 0x00000000, 0, &G3Function80012830, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
    {0x00000002, 0x00000000, 0x00000000, "hi, den. i miss you. love, dad", 0x00000000, 0, 0, 0},
    {0x00000004, 0x00000000, 0x00000000, 0, 0x00000000, 0, 0, 0},
};

DebugMenu debug_menus[18] =
{
    {0, &debug_menu_rows[0]},
    {0, &debug_menu_rows[10]},
    {0, &debug_menu_rows[17]},
    {0, &debug_menu_rows[31]},
    {0, &debug_menu_rows[41]},
    {0, &debug_menu_rows[48]},
    {0, &debug_menu_rows[52]},
    {0, &debug_menu_rows[60]},
    {0, &debug_menu_rows[67]},
    {0, &debug_menu_rows[74]},
    {0, &debug_menu_rows[79]},
    {0, &debug_menu_rows[92]},
    {0, &debug_menu_rows[97]},
    {0, &debug_menu_rows[104]},
    {0, &debug_menu_rows[110]},
    {0, &debug_menu_rows[113]},
    {0, &debug_menu_rows[128]},
    {0, &debug_menu_rows[133]},
};

DebugMenuState debug_menu_state = {0, &debug_menus[0]};

void DebugMenuState::Initialize()
{
    selected_row = 0;
    current_menu = &debug_menus[0];
    for (uint32 index = 0; index < 18; ++index)
        debug_menus[index].saved_row = 0;
}

static char debug_menu_header[] = "$\t\t@MW\n";

const DebugLevelChoice debug_level_choices[13] =
{
    {"snow", 3},
    {"clue", 4},
    {"egypt", 5},
    {"gtown", 7},
    {"pirate", 8},
    {"war", 6},
    {"myth", 9},
    {"anime", 11},
    {"beane", 10},
    {"city", 13},
    {"mob", 12},
    {"wwgex", 14},
    {"oz", 15},
};

const DebugLevelChoice debug_sequence_choices[3] =
{
    {"intro", 1},
    {"ending", 16},
    {"credits", 2},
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

void DebugMenuState::SaveSelection(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011A84, "SLUS_008.06");
    current_menu->saved_row = selected_row;
}

void DebugMenuState::Update(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80011ac4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 player = r_u32(game + 0x50);
    DebugMenu *base_menu = current_menu;
    uint32 flags = r_u32(player + 0x10);
    w_u32(player + 0x10, flags | 0x100);
    uint32 count = CountRows(base_menu->rows);
    if (count == 0)
        return;
    if (selected_row >= count)
        selected_row = 0;
    debug_menu_header[4] = (char)(count + 0x41);
    uint32 last = count - 1;
    G3TextMeasureOperands operands = {};
    PrintDiagnostic(debug_menu_header, operands);
    const DebugMenuRow *entry = base_menu->rows;
    uint32 row = 0;
    if (entry->kind != 4)
    {
        do
        {
            PrintDiagnostic("\t\t ", operands);
            uint32 selected = selected_row;
            const char *indicator = selected == row ? " >> " : "\t";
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
                uint32 *native_value = entry->value;
                uint32 mask = entry->mask;
                uint32 current = *native_value;
                PrintDiagnostic((current & mask) == mask ? "\t\t\t\t\t\t\t\t\tyes   " : "\t\t\t\t\t\t\t\t\t    no", operands);
            }
            else if (kind == 1)
            {
                uint32 *native_value = entry->value;
                operands.first_glyph = *native_value;
                PrintDiagnostic("\t\t\t\t\t\t\t\t\t\t%d", operands);
            }
            PrintDiagnostic("\n", operands);
            ++entry;
        } while (entry->kind != 4);
    }
    uint32 selected = selected_row;
    uint32 step = 1;
    if (base_menu->rows[selected].kind == 1)
    {
        uint32 held = r_u32(game + 0x70);
        if ((held & 0x200) != 0)
            step = 10;
        else if ((held & 0x400) != 0)
            step = 100;
        else if ((held & 0x800) != 0)
            step = 1000;
    }
    uint32 pressed = r_u32(game + 0x74);
    bool clamp = true;
    if ((pressed & 1) != 0)
    {
        uint32 index = selected_row;
        selected_row = (sint32)index > 0 ? index - 1 : last;
    }
    else if ((pressed & 2) != 0)
    {
        uint32 index = selected_row;
        selected_row = (sint32)index < (sint32)last ? index + 1 : 0;
    }
    else if ((pressed & 4) != 0 || (game_progress.raw_controls[0].pressed & 0x80) != 0)
    {
        uint32 index = selected_row;
        entry = base_menu->rows + index;
        uint32 kind = entry->kind;
        if (kind == 0)
        {
            uint32 *native_value = entry->value;
            uint32 mask = entry->mask;
            uint32 current = *native_value;
            *native_value = current | mask;
        }
        else if (kind == 2 && (game_progress.raw_controls[0].pressed & 0x80) != 0)
        {
            if (entry->action != 0)
                (void)entry->action(frame);
        }
        else
        {
            index = selected_row;
            entry = base_menu->rows + index;
            kind = entry->kind;
            if (kind == 1)
            {
                uint32 *native_value = entry->value;
                uint32 current = *native_value;
                *native_value = current - step;
            }
            else if (kind == 3)
            {
                base_menu->saved_row = index;
                current_menu = entry->submenu;
                uint32 restored = current_menu->saved_row;
                selected_row = restored;
                return;
            }
        }
    }
    else if ((pressed & 8) != 0)
    {
        uint32 index = selected_row;
        entry = base_menu->rows + index;
        uint32 kind = entry->kind;
        if (kind == 0)
        {
            uint32 *native_value = entry->value;
            uint32 mask = entry->mask;
            uint32 current = *native_value;
            *native_value = current & ~mask;
        }
        else if (kind == 1)
        {
            uint32 *native_value = entry->value;
            uint32 current = *native_value;
            *native_value = current + step;
        }
        else
            clamp = false;
    }
    if (clamp)
    {
        uint32 index = selected_row;
        entry = base_menu->rows + index;
        if (entry->kind == 1)
        {
            uint32 *native_value = entry->value;
            uint32 minimum = entry->minimum;
            uint32 current = *native_value;
            if ((sint32)current < (sint32)minimum)
                *native_value = minimum;
            index = selected_row;
            entry = base_menu->rows + index;
            native_value = entry->value;
            uint32 maximum = entry->maximum;
            current = *native_value;
            if ((sint32)maximum < (sint32)current)
                *native_value = maximum;
        }
    }
    if (current_menu == &debug_menus[1])
    {
        audio_state.SetSequenceVolumeOption(0xffffffff);
        audio_state.SetSoundVolumeOption(0xffffffff);
        return;
    }
    return;
}
