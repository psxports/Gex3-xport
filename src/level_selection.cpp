#include "level_selection.h"
#include "game_functions.h"
#include "psx.h"

static uint32 QueueHighlightCopy(uint32 source, uint32 destination, uint32 dimensions, uint32 order_table)
{
    FUNCTION_MARKER(0x8002cf1c, "SLUS_008.06");
    uint32 buffer = game_progress.frame_buffers.active_packets;
    uint32 packet = r_u32(buffer + 4);
    DR_MOVE *move = (DR_MOVE *)psx_addr(packet, sizeof(DR_MOVE));
    move->code[0] = 0x01000000;
    move->code[1] = 0x80000000;
    move->code[2] = source;
    move->code[3] = destination;
    move->code[4] = dimensions;
    uint32 link = r_u32(order_table);
    move->tag = (link & 0x00ffffff) | 0x05000000;
    w_u32(order_table, packet & 0x00ffffff);
    buffer = game_progress.frame_buffers.active_packets;
    w_u32(buffer + 4, packet + 0x18);
    return buffer;
}

static uint32 MoveSelectionHighlight(uint32 first, uint32 second, uint32 y, uint32 order_table)
{
    FUNCTION_MARKER(0x8002cf7c, "SLUS_008.06");
    uint32 signed_second = (uint32)(sint32)(sint16)(second & 0xffff);
    uint32 signed_y = (uint32)(sint32)(sint16)(y & 0xffff);
    uint32 old_row = (signed_second + signed_y) << 16;
    QueueHighlightCopy(0, old_row | 0x15, 0x200010, order_table);
    QueueHighlightCopy(0, old_row | 0x25, 0x200010, order_table);
    QueueHighlightCopy(0, old_row | 0x35, 0x200010, order_table);
    uint32 signed_first = (uint32)(sint32)(sint16)(first & 0xffff);
    uint32 new_row = (signed_first + signed_y) << 16;
    return QueueHighlightCopy(old_row | 0x15, new_row | 0x15, 0x200030, order_table);
}

struct G3LevelDescriptor
{
    const char *name;
    sint16 title_token;
    sint16 objective_tokens[5];
    uint16 category;
    uint16 icon_number;
    sint16 voice_key;
    sint16 voice_divisor;
    sint16 completion_voice_key;
};

static const G3LevelDescriptor g3_level_descriptors[28] = {
    {"snow96", 75, {103, 104, 131, 132, 133}, 3, 6, 89, 1000, 90},
    {"clue1", 76, {105, 118, 134, 135, 136}, 3, 5, 156, 1000, 157},
    {"egypt01", 77, {106, 118, 137, 138, 139}, 3, 7, 77, 1000, 78},
    {"war01", 80, {109, 121, 146, 147, 148}, 3, 12, 124, 1000, 125},
    {"gtown2", 78, {107, 119, 140, 141, 142}, 3, 15, 221, 1000, 222},
    {"pirate45", 79, {108, 120, 143, 144, 145}, 3, 9, 204, 1000, 205},
    {"myth2", 81, {110, 122, 149, 150, 151}, 3, 14, 173, 1000, 174},
    {"beane1", 83, {112, 118, 155, 156, 157}, 3, 11, 107, 1000, 108},
    {"anime1", 82, {111, 121, 152, 153, 154}, 3, 8, 66, 1000, 67},
    {"mob01", 86, {114, 118, 164, 165, 166}, 3, 16, 146, 1000, 147},
    {"city1", 85, {113, 123, 161, 162, 163}, 3, 10, 133, 1000, 134},
    {"dsnw1", 87, {115, 116, 167, 0, 0}, 0, 20, -1, 1000, -1},
    {"burro1", 92, {115, 116, 168, 0, 0}, 0, 20, -1, 1000, -1},
    {"gator13", 88, {115, 116, 169, 0, 0}, 0, 20, -1, 1000, -1},
    {"roo11", 89, {115, 116, 170, 0, 0}, 0, 20, 186, 1000, 187},
    {"tank11", 90, {115, 116, 171, 0, 0}, 0, 20, -1, 1000, 212},
    {"fired1", 91, {117, 118, 185, 186, 187}, 3, 21, -1, 1000, -1},
    {"akuj1", 93, {117, 118, 185, 186, 187}, 3, 21, -1, 1000, -1},
    {"joyz1", 94, {117, 118, 185, 186, 187}, 3, 21, -1, 1000, -1},
    {"water16", 95, {117, 118, 185, 186, 187}, 3, 21, -1, 1000, -1},
    {"wwgex1", 96, {125, 126, 175, 0, 0}, 0, 17, 229, 1000, -1},
    {"oz01", 97, {127, 128, 176, 0, 0}, 0, 18, -1, 1000, -1},
    {"endboss1", 98, {129, 130, 177, 0, 0}, 0, 19, 211, 1000, -1},
    {"gexcave6", 100, {0, 124, 0, 0, 0}, 1, 0, -1, 1000, -1},
    {"gexcave5", 99, {0, 124, 0, 0, 0}, 0, 0, -1, 1000, -1},
    {"gexcave7", 101, {0, 124, 0, 0, 0}, 0, 0, -1, 1000, -1},
    {"gexcave8", 102, {0, 124, 0, 0, 0}, 0, 0, -1, 1000, -1},
    {"fly77", 0, {0, 0, 0, 0, 0}, 0, 0, -1, 1000, -1},
};

const uint8 *G3LevelName(uint32 index)
{
    return (const uint8 *)g3_level_descriptors[index].name;
}

sint16 G3LevelTitleToken(uint32 index)
{
    return g3_level_descriptors[index].title_token;
}

sint16 G3LevelSaveLabelToken(uint32 index)
{
    return g3_level_descriptors[index].objective_tokens[0];
}

sint16 G3LevelObjectiveToken(uint32 level, uint32 field)
{
    return g3_level_descriptors[level].objective_tokens[field];
}

uint16 G3LevelCategory(uint32 index)
{
    return g3_level_descriptors[index].category;
}

uint16 G3LevelIconNumber(uint32 index)
{
    return g3_level_descriptors[index].icon_number;
}

sint16 G3LevelVoiceKey(uint32 index)
{
    return g3_level_descriptors[index].voice_key;
}

sint16 G3LevelVoiceDivisor(uint32 index)
{
    return g3_level_descriptors[index].voice_divisor;
}

sint16 G3LevelCompletionVoiceKey(uint32 index)
{
    return g3_level_descriptors[index].completion_voice_key;
}

LevelSelection level_selection;

bool LevelSelection::OwnsTransitionStringAddress(uint32 address) const
{
    return (address >= 0x8009d670 && address < 0x8009d684) ||
           (address >= 0x8009d68c && address < 0x8009d698);
}

bool LevelSelection::TouchesTransitionStrings(uint32 address, uint32 bytes) const
{
    uint64 end = (uint64)address + bytes;
    return bytes != 0 && (((uint64)address < 0x8009d684 && end > 0x8009d670) ||
                          ((uint64)address < 0x8009d698 && end > 0x8009d68c));
}

uint8 *LevelSelection::TransitionRegion(uint32 address, uint32 *remaining)
{
    uint8 *base;
    uint32 start;
    uint32 size;
    if (address >= 0x8009d670 && address < 0x8009d67c)
        { base = cave_name; start = 0x8009d670; size = sizeof(cave_name); }
    else if (address >= 0x8009d67c && address < 0x8009d684)
        { base = cave_root; start = 0x8009d67c; size = sizeof(cave_root); }
    else if (address >= 0x8009d68c && address < 0x8009d694)
        { base = fly_name; start = 0x8009d68c; size = sizeof(fly_name); }
    else if (address >= 0x8009d694 && address < 0x8009d698)
        { base = fly_root; start = 0x8009d694; size = sizeof(fly_root); }
    else
        return 0;
    uint32 offset = address - start;
    *remaining = size - offset;
    return base + offset;
}

uint8 *LevelSelection::TransitionString(uint32 address)
{
    uint32 remaining = 0;
    uint8 *text = TransitionRegion(address, &remaining);
    if (text != 0)
    {
        for (uint32 i = 0; i < remaining; ++i)
            if (text[i] == 0) return text;
        return 0;
    }
    return (uint8 *)psx_addr(address, G3StringLength8008929C(address) + 1);
}

uint8 *LevelSelection::TransitionSpan(uint32 address, uint32 bytes)
{
    uint32 remaining = 0;
    uint8 *data = TransitionRegion(address, &remaining);
    if (data != 0)
        return bytes <= remaining ? data : 0;
    if (TouchesTransitionStrings(address, bytes))
        return 0;
    return (uint8 *)psx_addr(address, bytes);
}

uint32 LevelSelection::Update(uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002d588, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 saved_game = game_progress.game_root_address;
    uint32 level = game_progress.current_level;
    uint32 count = G3Function80039010(level);
    uint32 game = game_progress.game_root_address;
    uint32 order_table = game_progress.frame_buffers.active_order_table;
    uint32 saved_flags = game_progress.game_flags;
    if ((count << 16) == 0)
        count = 1;
    game_progress.game_flags = 0;
    game_progress.UpdateControllers(saved_game, incoming_second_glyph, incoming_third_glyph, frame);
    game = game_progress.game_root_address;
    game_progress.game_flags = saved_flags;
    uint32 controls = saved_game + 0x70;
    uint32 direction = r_u32(controls + 4);
    uint32 previous = (uint32)selected_row;
    if ((direction & 1) != 0)
    {
        if ((sint32)(previous << 16) > 0)
            selected_row = (uint16)(previous - 1);
        else
            selected_row = (uint16)(0);
    }
    else if ((direction & 2) != 0)
    {
        sint32 signed_previous = (sint16)previous;
        sint32 signed_count = (sint16)(count & 0xffff);
        uint32 next = signed_previous < signed_count - 1 ? previous + 1 : count - 1;
        selected_row = (uint16)(next);
    }
    game = game_progress.game_root_address;
    level = game_progress.current_level;
    if (level - 0x10 < 4)
    {
        uint32 first_unlocked, second_unlocked;
        game_progress.ReadNamedFlag(game, (const uint8 *)"gotrex__", &first_unlocked, 0);
        game = game_progress.game_root_address;
        game_progress.ReadNamedFlag(game, (const uint8 *)"gotcuz__", &second_unlocked, 0);
        sint32 selection = (sint32)(sint16)selected_row;
        if (selection == 1)
        {
            if (first_unlocked == 0)
            {
                direction = r_u32(controls + 4);
                if ((direction & 2) != 0)
                    this->Advance((uint32)(sint32)(sint16)(count & 0xffff));
                else
                    selected_row = (uint16)(0);
                selection = (sint32)(sint16)selected_row;
            }
        }
        if (selection == 2)
        {
            if (second_unlocked == 0)
            {
                direction = r_u32(controls + 4);
                if ((direction & 2) != 0)
                {
                    selected_row = (uint16)(first_unlocked != 0 ? 1 : 0);
                }
                else
                    this->Advance((uint32)(sint32)(sint16)(count & 0xffff));
            }
        }
    }
    uint32 signed_previous = (uint32)(sint32)(sint16)previous;
    sint32 selection = (sint32)(sint16)selected_row;
    if ((sint32)signed_previous != selection)
        G3Function8003F128(0x829, 0);
    selection = (sint32)(sint16)selected_row;
    uint32 signed_count = (uint32)(sint32)(sint16)(count & 0xffff);
    uint32 current_row = this->RowPosition((uint32)selection, signed_count);
    uint32 previous_row = this->RowPosition(signed_previous, signed_count);
    current_row = (uint32)(sint32)(sint16)(current_row & 0xffff);
    previous_row = (uint32)(sint32)(sint16)(previous_row & 0xffff);
    if (current_row != previous_row)
    {
        MoveSelectionHighlight(current_row, previous_row, 0, order_table);
        MoveSelectionHighlight(current_row, previous_row, 0x100, order_table);
    }
    uint32 result = game_progress.raw_controls[0].pressed & 0x80;
    if (result != 0)
    {
        G3Function8003F128(0x827, 0);
        selection = (sint32)(sint16)selected_row;
        game_progress.level_entry_state = (uint32)(selection + 1);
        result = 0x100;
        game_progress.frame_buffers.background->h = (sint16)(result);
    }
    return result;
}

uint32 LevelSelection::Advance(uint32 count)
{
    FUNCTION_MARKER(0x8002d550, "SLUS_008.06");
    sint32 maximum = (sint16)(count & 0xffff);
    --maximum;
    sint32 selection = (sint32)(sint16)selected_row;
    uint32 raw_selection = (uint32)selected_row;
    uint32 result = raw_selection + 1;
    if (selection < maximum)
        selected_row = (uint16)(result);
    else
        selected_row = (uint16)(0);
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
