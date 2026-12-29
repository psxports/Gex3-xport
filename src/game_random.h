#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H

#include "xport.h"

class GameRandom
{
    uint32 state;

public:
    uint32 AnimatedBombOffset(uint32 bound);

    void Initialize()
    {
        state = 0;
    }

    uint32 Current() const
    {
        return state;
    }

    void Seed(uint32 value);
    uint32 Next();
};

class SecondaryGameRandom
{
    uint32 state;

public:
    void Initialize()
    {
        state = 0;
    }

    uint32 Current() const
    {
        return state;
    }

    void Seed(uint32 value);
    uint32 Next();
};

extern GameRandom game_random;
extern SecondaryGameRandom secondary_game_random;

#endif
