#include <stdlib.h>
#include <string.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"
#include "level_selection.h"

uint32 G3Function8006C914(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006c914, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 level = game_progress.current_level;
    uint32 previous_count = game_progress.item_count_c;
    uint32 previous_flags = game_progress.level_completion_flags;
    uint32 result = 0;
    if (level - 11 < 5)
    {
        uint32 lives = game_progress.lives;
        game_progress.fifty_reward_claimed = 1;
        ++lives;
        game_progress.lives = lives;
        if (lives == 100)
            game_progress.lives = 99;
        uint32 player = r_u32(game + 0x50);
        uint32 data = named_resources.Get(G3ResourceGexhead);
        G3SpawnResourceObject(player, data, frame);
    }
    else if (((level - 20) & 0xffff) < 3)
    {
        uint32 shift = game_progress.current_level & 31;
        game_progress.level_completion_flags = previous_flags | (uint32(1) << shift);
        result = G3Function8006C6B4(game, 0, frame);
        uint32 player = player_lifecycle.object_address;
        w_u16(player + 0x6e, 0);
        w_u32(player + 0x154, 0x02000000);
        if (game_progress.current_level == 22)
            game_progress.item_count_c = game_progress.item_count_c + 1;
    }
    else
    {
        uint32 repeat = 1;
        if (level < 28)
        {
            uint32 shift = game_progress.current_level & 31;
            uint32 bit = uint32(1) << shift;
            if ((previous_flags & bit) == 0)
            {
                repeat = 0;
                uint32 count = game_progress.item_count_c;
                game_progress.level_completion_flags = previous_flags | bit;
                game_progress.item_count_c = count + 1;
            }
        }
        result = G3Function8006C6B4(game, repeat, frame);
    }
    uint32 camera = r_u32(game + 0x4c);
    G3Function80051FE4(camera, frame);
    G3Function8006C774(game, previous_count, previous_flags, frame);
    return result;
}
