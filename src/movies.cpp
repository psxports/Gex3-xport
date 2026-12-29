#include <stdio.h>
#include <stdlib.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"
#include "archive_queue.h"

struct MovieEntry
{
    const char *name;
    sint16 next;
};

static const MovieEntry movies[] = {
    {"\\EIDOS.STR;1",              -1},
    {"\\INTRO.STR;1",              -1},
    {"\\CREDITS.STR;1",            -1},
    {"\\SNOW96.STR;1",             -1},
    {"\\CLUE1.STR;1",              -1},
    {"\\EGYPT01.STR;1",            -1},
    {"\\WAR01.STR;1",              -1},
    {"\\GTOWN2.STR;1",             -1},
    {"\\PIRATE45.STR;1",           -1},
    {"\\MYTH2.STR;1",              -1},
    {"\\BEANE1.STR;1",             -1},
    {"\\ANIME1.STR;1",             -1},
    {"\\MOB01.STR;1",              -1},
    {"\\CITY1.STR;1",              -1},
    {"\\WWGEX1.STR;1",             -1},
    {"\\OZ01.STR;1",               -1},
    {"\\END.STR;1",                2 },
    {"\\CLACKER1.STR;1",           -1},
    {"\\CLACKER2.STR;1",           -1},
    {"\\CLACKER3.STR;1",           -1},
    {"\\SCANS.STR;1",              -1},
    {"\\COMPLETE.STR;1",           2 },
    {"\\KAINDEMO\\KAINDEMO.STR;1", -1},
};

static const MovieEntry &MovieDescriptor(uint32 index)
{
    const uint32 count = sizeof(movies) / sizeof(movies[0]);
    XASSERT(index < count);
    if (index >= count)
        abort();
    return movies[index];
}

static sint32 PlayFullscreenMovie(const char *movie)
{
    // adapt the original ISO pathname to the extracted DATA tree
    char path[80] = "DATA/";
    uint32 input = movie[0] == '\\' ? 1 : 0;
    uint32 output = 5;
    for (;; ++input)
    {
        uint32 value = (uint8)movie[input];
        if (value == 0 || value == ';')
            break;
        if (output + 1 >= sizeof(path))
        {
#ifndef NDEBUG
            fprintf(stderr, "Fullscreen movie pathname is too long\n");
#endif
            return -1;
        }
        path[output++] = value == '\\' ? '/' : (char)value;
    }
    path[output] = 0;
    switch (xport_fmv_play(path))
    {
        case 1:
            return 0;
        case 2:
            return 1;
        default:
#ifndef NDEBUG
            fprintf(stderr, "Fullscreen movie playback failed: %s\n", path);
#endif
            return -1;
    }
}

// preserve the original allocation peak, queue ordering and loading screen updates
static void ReserveMovieWorkspace(uint32 bytes, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x40;
    while (voice_stream.phase != 0)
    {
        voice_stream.Update();
    }
    uint32 allocation = (bytes + 0x7ff & 0xfffff800) + 0x800;
    game_progress.mempack.Allocate(allocation);
    uint32 barrier = archive_queue.QueueBarrier();
    game_progress.WaitForArchiveRead(barrier, frame);
    game_progress.mempack.Release(allocation - bytes);
}

uint32 MainState::PlayMovie(uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x68;
    uint32 index = movie_idx;
    const char *movie = MovieDescriptor(index).name;
#ifndef NDEBUG
    if (index != 0)
        printf("Playing Movie: \"%s\"\n", movie);
#endif
    // original BIGFILE entries 72 and 71, unpacked sizes
    const uint32 relocation_bytes = 3824;
    const uint32 player_bytes = 84512;
    game_progress.mempack.Push();
    if (previous == 6)
    {
        game_progress.mempack.Allocate(relocation_bytes);
        game_progress.mempack.Allocate(player_bytes);
    }
    else
    {
        ReserveMovieWorkspace(relocation_bytes, frame);
        ReserveMovieWorkspace(player_bytes, frame);
        game_progress.level_bindings.level_status = LevelBindings::NoLevel;
    }
    (uint32) DrawSync(0);
    VSync(0);
    if (index != 0)
        PlayFullscreenMovie(movie);
    game_progress.mempack.Pop();
    index = movie_idx;
    sint32 next = MovieDescriptor(index).next;
    if (next < 0)
        current = 3;
    else if (index == 0x10)
    {
        if ((sint32)game_progress.remote_count >= 0x32)
            movie_idx = 0x15;
        else
            movie_idx = (uint32)next;
    }
    else
        movie_idx = (uint32)next;
    return game_progress.frame_buffers.PresentDisplay();
}
