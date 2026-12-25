#include "game_random.h"
#include "psx.h"

GameRandom game_random;
SecondaryGameRandom secondary_game_random;

void GameRandom::Seed(uint32 value)
{
    FUNCTION_MARKER(0x80027f9c, "SLUS_008.06");
    state = value;
}

uint32 GameRandom::Next()
{
    uint32 seed = state;
    uint32 result = (uint32)psyq_rand_next(&seed);
    state = seed;
    return result;
}

void SecondaryGameRandom::Seed(uint32 value)
{
    state = value;
}

uint32 SecondaryGameRandom::Next()
{
    FUNCTION_MARKER(0x80027fdc, "SLUS_008.06");
    uint32 seed = state;
    uint32 result = (uint32)psyq_rand_next(&seed);
    state = seed;
    return result;
}
