#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "level_selection.h"
#include "game_functions.h"
#include "psx.h"

uint32 FrameBuffers::QueueHighlightCopy(uint32 source, uint32 destination, uint32 dimensions, uint32 order_table)
{
    FUNCTION_MARKER(0x8002cf1c, "SLUS_008.06");
    uint32 buffer = this->active_packets;
    uint32 packet = this->Page(buffer).next;
    DR_MOVE *move = this->Packets<DR_MOVE>(packet);
    move->code[0] = 0x01000000;
    move->code[1] = 0x80000000;
    move->code[2] = source;
    move->code[3] = destination;
    move->code[4] = dimensions;
    uint32 link = this->Bucket(order_table);
    move->tag = (link & 0x00ffffff) | 0x05000000;
    this->Bucket(order_table) = this->PacketLink(packet);
    buffer = this->active_packets;
    this->Page(buffer).next = packet + 0x18;
    return buffer;
}

uint32 FrameBuffers::MoveSelectionHighlight(uint32 new_row_offset, uint32 old_row_offset, uint32 y, uint32 order_table)
{
    FUNCTION_MARKER(0x8002cf7c, "SLUS_008.06");
    uint32 signed_old_offset = (uint32)(sint32)(sint16)(old_row_offset & 0xffff);
    uint32 signed_y = (uint32)(sint32)(sint16)(y & 0xffff);
    uint32 old_row = (signed_old_offset + signed_y) << 16;
    QueueHighlightCopy(0, old_row | 0x15, 0x200010, order_table);
    QueueHighlightCopy(0, old_row | 0x25, 0x200010, order_table);
    QueueHighlightCopy(0, old_row | 0x35, 0x200010, order_table);
    uint32 signed_new_offset = (uint32)(sint32)(sint16)(new_row_offset & 0xffff);
    uint32 new_row = (signed_new_offset + signed_y) << 16;
    return QueueHighlightCopy(old_row | 0x15, new_row | 0x15, 0x200030, order_table);
}

static const LevelDescriptor level_descs[28] = {
    {"snow96",   75,  {103, 104, 131, 132, 133}, 3, 6,  89,  1000, 90 },
    {"clue1",    76,  {105, 118, 134, 135, 136}, 3, 5,  156, 1000, 157},
    {"egypt01",  77,  {106, 118, 137, 138, 139}, 3, 7,  77,  1000, 78 },
    {"war01",    80,  {109, 121, 146, 147, 148}, 3, 12, 124, 1000, 125},
    {"gtown2",   78,  {107, 119, 140, 141, 142}, 3, 15, 221, 1000, 222},
    {"pirate45", 79,  {108, 120, 143, 144, 145}, 3, 9,  204, 1000, 205},
    {"myth2",    81,  {110, 122, 149, 150, 151}, 3, 14, 173, 1000, 174},
    {"beane1",   83,  {112, 118, 155, 156, 157}, 3, 11, 107, 1000, 108},
    {"anime1",   82,  {111, 121, 152, 153, 154}, 3, 8,  66,  1000, 67 },
    {"mob01",    86,  {114, 118, 164, 165, 166}, 3, 16, 146, 1000, 147},
    {"city1",    85,  {113, 123, 161, 162, 163}, 3, 10, 133, 1000, 134},
    {"dsnw1",    87,  {115, 116, 167, 0, 0},     0, 20, -1,  1000, -1 },
    {"burro1",   92,  {115, 116, 168, 0, 0},     0, 20, -1,  1000, -1 },
    {"gator13",  88,  {115, 116, 169, 0, 0},     0, 20, -1,  1000, -1 },
    {"roo11",    89,  {115, 116, 170, 0, 0},     0, 20, 186, 1000, 187},
    {"tank11",   90,  {115, 116, 171, 0, 0},     0, 20, -1,  1000, 212},
    {"fired1",   91,  {117, 118, 185, 186, 187}, 3, 21, -1,  1000, -1 },
    {"akuj1",    93,  {117, 118, 185, 186, 187}, 3, 21, -1,  1000, -1 },
    {"joyz1",    94,  {117, 118, 185, 186, 187}, 3, 21, -1,  1000, -1 },
    {"water16",  95,  {117, 118, 185, 186, 187}, 3, 21, -1,  1000, -1 },
    {"wwgex1",   96,  {125, 126, 175, 0, 0},     0, 17, 229, 1000, -1 },
    {"oz01",     97,  {127, 128, 176, 0, 0},     0, 18, -1,  1000, -1 },
    {"endboss1", 98,  {129, 130, 177, 0, 0},     0, 19, 211, 1000, -1 },
    {"gexcave6", 100, {0, 124, 0, 0, 0},         1, 0,  -1,  1000, -1 },
    {"gexcave5", 99,  {0, 124, 0, 0, 0},         0, 0,  -1,  1000, -1 },
    {"gexcave7", 101, {0, 124, 0, 0, 0},         0, 0,  -1,  1000, -1 },
    {"gexcave8", 102, {0, 124, 0, 0, 0},         0, 0,  -1,  1000, -1 },
    {"fly77",    0,   {0, 0, 0, 0, 0},           0, 0,  -1,  1000, -1 },
};

const uint8 *LevelName(uint32 index)
{
    return (const uint8 *)level_descs[index].name;
}

const uint8 *LevelDescriptor::Title(uint32 level, uint32 *text_address, uint32 *count)
{
    FUNCTION_MARKER(0x80038f18, "SLUS_008.06");
    const uint32 level_count = sizeof(level_descs) / sizeof(level_descs[0]);
    if (count != 0)
        *count = level_count;
    if (level >= level_count)
        level = 0;
    uint32 token = (uint32)(sint32)level_descs[level].title_token;
    if (text_address != 0)
        *text_address = GameTextCatalog::OriginalAddress(token);
    return GameTextCatalog::Lookup(token);
}

const LevelDescriptor *LevelDescriptor::Find(uint32 index)
{
    if (index >= sizeof(level_descs) / sizeof(level_descs[0]))
        return 0;
    return &level_descs[index];
}

sint16 LevelSaveLabelToken(uint32 index)
{
    const LevelDescriptor *desc = LevelDescriptor::Find(index);
    return desc ? desc->objective_tokens[0] : 0;
}

uint32 LevelDescriptor::Category(uint32 level)
{
    FUNCTION_MARKER(0x80039010, "SLUS_008.06");
    if (level >= sizeof(level_descs) / sizeof(level_descs[0]))
        level = 0;
    return (uint32)(sint32)(sint16)level_descs[level].category;
}

uint16 LevelIconNumber(uint32 index)
{
    if (index >= 28)
        abort();
    return level_descs[index].icon_number;
}

const BonusLevelCode &BonusLevelCode::ForLevel(uint32 level, uint32 variant)
{
    static const BonusLevelCode codes[] = {
        {9,  "dsnw1___"},
        {10, "dsnw2___"},
        {0,  "________"},
        {5,  "burro1__"},
        {6,  "burro2__"},
        {0,  "________"},
        {3,  "gator1__"},
        {4,  "gator2__"},
        {0,  "________"},
        {0,  "roo1____"},
        {1,  "roo2____"},
        {2,  "roo3____"},
        {7,  "tank1___"},
        {8,  "tank2___"},
        {0,  "________"},
    };
    uint32 index = (level - 11) * 3 + variant;
    if (index >= sizeof(codes) / sizeof(codes[0]))
        abort();
    return codes[index];
}

const uint8 *VaultFlag(uint32 level)
{
    static const char flags[][9] = {"vault1__", "vault2__", "vault3__", "vault4__"};
    if (level - 16 >= 4)
        abort();
    return (const uint8 *)flags[level - 16];
}

LevelSelection level_selection;

void LevelSelection::InitializeDestinations()
{
    static const uint8 initial_cave_name[sizeof(cave_name)] = "gexcave6";
    static const uint8 initial_cave_root[sizeof(cave_root)] = "gexcave";
    static const uint8 initial_fly_name[sizeof(fly_name)] = "fly77";
    static const uint8 initial_fly_root[sizeof(fly_root)] = "fly";
    memcpy(cave_name, initial_cave_name, sizeof(cave_name));
    memcpy(cave_root, initial_cave_root, sizeof(cave_root));
    memcpy(fly_name, initial_fly_name, sizeof(fly_name));
    memcpy(fly_root, initial_fly_root, sizeof(fly_root));
}

sint32 FindLevelIndex(const uint8 *name)
{
    for (uint32 index = 0; index < 0x1c; ++index)
    {
        const uint8 *candidate = LevelName(index);
        uint32 character = 0;
        while (name[character] != 0 && (uint8)LowercaseSignedByte(name[character]) == candidate[character])
        {
            ++character;
        }
        if (name[character] == 0 && candidate[character] == 0)
            return index;
    }
    return -1;
}

static bool LevelPathFits(size_t root_len, size_t level_len)
{
    return root_len <= 63 && level_len <= 31 && level_len * 2 <= 63 - root_len;
}

static void SetLevelArchiveNames(const uint8 *root, const uint8 *level)
{
    uint8 *destination = game_progress.level_archive_base;
    const char prefix[] = "\\g3\\level\\";
    uint32 position = 0;
    while (prefix[position] != 0)
    {
        destination[position] = (uint8)prefix[position];
        ++position;
    }
    for (uint32 index = 0; root[index] != 0; ++index)
    {
        destination[position++] = root[index];
    }
    destination[position++] = '\\';
    for (uint32 index = 0; level[index] != 0; ++index)
    {
        destination[position++] = level[index];
    }
    destination[position++] = '\\';
    for (uint32 index = 0; level[index] != 0; ++index)
    {
        destination[position++] = level[index];
    }
    destination[position] = 0;
    uint8 *outputs[] = {game_progress.level_drm, game_progress.level_vrm, game_progress.level_dat};
    const char *suffixes[] = {".drm", ".vrm", ".dat"};
    for (uint32 item = 0; item < 3; ++item)
    {
        for (uint32 index = 0; index < position; ++index)
        {
            outputs[item][index] = destination[index];
        }
        for (uint32 index = 0; index < 5; ++index)
        {
            outputs[item][position + index] = (uint8)suffixes[item][index];
        }
    }
}

bool LevelSelection::ValidTransition(const uint8 *root, const uint8 *name) const
{
    size_t root_len = strlen((const char *)root);
    if (root_len >= 0x30)
        return false;
    if (root_len != 0 && root[root_len - 1] == '0')
        --root_len;
    if (!LevelPathFits(root_len, strlen((const char *)name)))
        return false;
    sint32 level = FindLevelIndex(name);
    return !((uint32)(level - 23) < 4 && root_len >= sizeof(cave_root));
}

uint8 *SplitLevelName(uint8 *root, uint8 *name, const uint8 *text)
{
    FUNCTION_MARKER(0x800274d8, "SLUS_008.06");
    uint32 character = *text;
    uint32 index = 0;
    while (character != 0 && index < 13)
    {
        name[index] = 0;
        root[index] = 0;
        character = *text;
        if (character == 32 || character == 9 || character == 10 || character == 95)
            break;
        if (character - 48 < 10)
            name[index] = (uint8)character;
        else
        {
            root[index] = (uint8)character;
            character = *text;
            name[index] = (uint8)character;
        }
        ++text;
        character = *text;
        index += 1;
    }
    root[index] = 0;
    name[index] = 0;
    return name + index;
}

uint32 DebugMenuState::SelectDebugLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80012720, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 index = debug_menu_state.sel_row;
    const uint8 *text = (const uint8 *)debug_menu_state.cur_menu->rows[index].text;
    uint8 root[16];
    uint8 name[16];
    SplitLevelName(root, name, text);
    level_selection.EnterLevel(root, name, frame);
    game_progress.play_mode = (uint16)(0);
    return LevelBindings::root;
}

uint32 LevelSelection::EnterDestination(Destination destination, uint32 guest_stack)
{
    const bool cave = destination == Cave;
    const uint8 *root = cave ? cave_root : fly_root;
    uint8 *name = cave ? cave_name : fly_name;
    if (!memchr(root, 0, cave ? sizeof(cave_root) : sizeof(fly_root)))
        root = 0;
    if (!memchr(name, 0, cave ? sizeof(cave_name) : sizeof(fly_name)))
        name = 0;
    return EnterLevel(root, name, guest_stack);
}

uint32 LevelSelection::ReturnToCaveOrFly(uint32 selection, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800245e8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (selection == 0)
        game_progress.ClearSavedPosition();
    return this->EnterDestination(selection != 0 ? LevelSelection::Cave : LevelSelection::Fly, frame);
}

sint32 LevelSelection::PrepareArchiveNames(const uint8 *root, const uint8 *level_name)
{
    FUNCTION_MARKER(0x80027348, "SLUS_008.06");
    if (!LevelPathFits(strlen((const char *)root), strlen((const char *)level_name)))
        return -1;
    SetLevelArchiveNames(root, level_name);
    return FindLevelIndex(level_name);
}

uint32 LevelSelection::EnterByIndex(uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027584, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint8 root[16];
    uint8 name[16];
    SplitLevelName(root, name, LevelName(index));
    return EnterLevel(root, name, frame);
}

uint32 LevelSelection::StartNextReplay(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800275e0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    game_progress.replay_pending = (uint8)(1);
    uint32 state = this->NextReplayLevel();
    return this->EnterByIndex(state, frame);
}

uint32 LevelSelection::EnterLevel(const uint8 *root, uint8 *name, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80027644, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 result = (sint32)(sint16)game_progress.session_mode;
    if (result != 0)
        return result;
    if (root == 0 || name == 0)
        return 0xffffffff;
    if (!ValidTransition(root, name))
        return 0xffffffff;
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags | 1;
    player_lifecycle.ResetLevelEquipment(game_progress.level_bindings.player, frame);
    audio_state.ResetLevelAudio();
    if (!ValidTransition(root, name))
        return 0xffffffff;
    uint8 root_name[0x30];
    uint32 length = 0;
    do
    {
        root_name[length] = root[length];
    } while (root_name[length++] != 0);
    --length;
    if (length != 0 && root_name[length - 1] == '0')
        root_name[--length] = 0;
    sint32 level = PrepareArchiveNames(root_name, name);
    uint32 mode = (sint32)(sint16)game_progress.session_mode;
    if (mode == 0)
    {
        uint32 previous = game_progress.cur_level;
        game_progress.cur_level = (uint16)(level);
        game_progress.prev_level = (uint16)(previous);
    }
    game_progress.transition_pending = (uint16)(1);
    uint8 *cursor = name;
    while (*cursor != 0)
    {
        uint32 converted = LowercaseSignedByte(*cursor);
        *cursor++ = (uint8)converted;
    }
    uint32 comparison = (uint32)strcmp((const char *)name, "map8");
    game_progress.session_mode = (uint16)(comparison == 0 ? 2 : 1);
    result = (uint32)(level - 23) < 4;
    if (result != 0)
    {
        if (length >= sizeof(cave_root))
            return 0xffffffff;
        memcpy(cave_root, root_name, length + 1);
        size_t bytes = strlen((const char *)name) + 1;
        if (bytes > sizeof(cave_name))
            return 0xffffffff;
        if (name != cave_name)
            memmove(cave_name, name, bytes);
        return 0x8009d670;
    }
    return result;
}

uint32 LevelSelection::RowPosition(uint32 selection, uint32 count)
{
    FUNCTION_MARKER(0x8002d03c, "SLUS_008.06");
    static const uint16 two_rows[2] = {0x72, 0xa6};
    static const uint16 three_rows[3] = {100, 140, 180};
    uint32 value;
    if ((count & 0xffff) < 2)
        value = 0x78;
    else if ((sint16)(count & 0xffff) == 2)
        value = two_rows[(sint16)(selection & 0xffff)];
    else
        value = three_rows[(sint16)(selection & 0xffff)];
    return (uint32)(sint32)(sint16)((value - 9) & 0xffff);
}

uint32 LevelSelection::Advance(uint32 count)
{
    FUNCTION_MARKER(0x8002d550, "SLUS_008.06");
    sint32 maximum = (sint16)(count & 0xffff);
    --maximum;
    sint32 selection = (sint32)(sint16)sel_row;
    uint32 raw_selection = (uint32)sel_row;
    uint32 result = raw_selection + 1;
    if (selection < maximum)
        sel_row = (uint16)(result);
    else
        sel_row = (uint16)(0);
    return result;
}

uint32 LevelSelection::Update(uint32 incoming_fmt_arg1, uint32 incoming_fmt_arg2, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002d588, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 level = game_progress.cur_level;
    uint32 count = LevelDescriptor::Category(level);
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 saved_flags = game_progress.game_flags;
    if ((count << 16) == 0)
        count = 1;
    game_progress.game_flags = 0;
    game_progress.UpdateControllers(incoming_fmt_arg1, incoming_fmt_arg2, frame);
    game_progress.game_flags = saved_flags;
    const ControllerButtons *controls = &game_progress.mapped_controls[0].buttons;
    uint32 direction = controls->pressed;
    uint32 previous = (uint32)sel_row;
    if ((direction & 1) != 0)
    {
        if ((sint32)(previous << 16) > 0)
            sel_row = (uint16)(previous - 1);
        else
            sel_row = (uint16)(0);
    }
    else if ((direction & 2) != 0)
    {
        sint32 signed_prev = (sint16)previous;
        sint32 signed_count = (sint16)(count & 0xffff);
        uint32 next = signed_prev < signed_count - 1 ? previous + 1 : count - 1;
        sel_row = (uint16)(next);
    }
    level = game_progress.cur_level;
    if (level - 0x10 < 4)
    {
        uint32 first_unlocked, second_unlocked;
        game_progress.ReadNamedFlag((const uint8 *)"gotrex__", &first_unlocked, 0);
        game_progress.ReadNamedFlag((const uint8 *)"gotcuz__", &second_unlocked, 0);
        sint32 selection = (sint32)(sint16)sel_row;
        if (selection == 1)
        {
            if (first_unlocked == 0)
            {
                direction = controls->pressed;
                if ((direction & 2) != 0)
                    this->Advance((uint32)(sint32)(sint16)(count & 0xffff));
                else
                    sel_row = (uint16)(0);
                selection = (sint32)(sint16)sel_row;
            }
        }
        if (selection == 2)
        {
            if (second_unlocked == 0)
            {
                direction = controls->pressed;
                if ((direction & 2) != 0)
                {
                    sel_row = (uint16)(first_unlocked != 0 ? 1 : 0);
                }
                else
                    this->Advance((uint32)(sint32)(sint16)(count & 0xffff));
            }
        }
    }
    uint32 signed_prev = (uint32)(sint32)(sint16)previous;
    sint32 selection = (sint32)(sint16)sel_row;
    if ((sint32)signed_prev != selection)
        audio_state.PlayDefaultEffect(0x829, 0);
    selection = (sint32)(sint16)sel_row;
    uint32 signed_count = (uint32)(sint32)(sint16)(count & 0xffff);
    uint32 cur_row = this->RowPosition((uint32)selection, signed_count);
    uint32 prev_row = this->RowPosition(signed_prev, signed_count);
    cur_row = (uint32)(sint32)(sint16)(cur_row & 0xffff);
    prev_row = (uint32)(sint32)(sint16)(prev_row & 0xffff);
    if (cur_row != prev_row)
    {
        game_progress.frame_buffers.MoveSelectionHighlight(cur_row, prev_row, 0, order_table);
        game_progress.frame_buffers.MoveSelectionHighlight(cur_row, prev_row, 0x100, order_table);
    }
    uint32 result = game_progress.raw_controls[0].pressed & 0x80;
    if (result != 0)
    {
        audio_state.PlayDefaultEffect(0x827, 0);
        selection = (sint32)(sint16)sel_row;
        game_progress.level_entry_state = (uint32)(selection + 1);
        result = 0x100;
        game_progress.frame_buffers.background.h = (sint16)(result);
    }
    return result;
}

uint32 LevelSelection::InitializeStartupLevel()
{
    FUNCTION_MARKER(0x8002da7c, "SLUS_008.06");
    uint32 flags = game_progress.main_flags;
    game_progress.main_flags = flags | 0x40000;
    sint32 level = PrepareArchiveNames((const uint8 *)"fly", (const uint8 *)"fly77");
    game_progress.cur_level = (uint16)(level);
    game_progress.level_start_flag = (uint8)(1);
    game_progress.script_level_vals[5] = (game_progress.script_level_vals[5] & 0x00ffffffu) | 0x01000000u;
    game_progress.level_entry_state = 0xffffffff;
    flags = game_progress.main_flags | 0x80000;
    game_progress.main_flags = flags;
    return flags;
}

uint32 LowercaseSignedByte(uint32 character)
{
    return ((sint8)tolower((unsigned char)character));
}
