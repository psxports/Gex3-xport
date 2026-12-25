#include <stdio.h>
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "voice_stream.h"
#include "archive_queue.h"

struct G3MovieDescriptor
{
    const char *name;
    sint16 next;
};

static const G3MovieDescriptor g3_movies[23] =
{
    { "\\EIDOS.STR;1", -1 },
    { "\\INTRO.STR;1", -1 },
    { "\\CREDITS.STR;1", -1 },
    { "\\SNOW96.STR;1", -1 },
    { "\\CLUE1.STR;1", -1 },
    { "\\EGYPT01.STR;1", -1 },
    { "\\WAR01.STR;1", -1 },
    { "\\GTOWN2.STR;1", -1 },
    { "\\PIRATE45.STR;1", -1 },
    { "\\MYTH2.STR;1", -1 },
    { "\\BEANE1.STR;1", -1 },
    { "\\ANIME1.STR;1", -1 },
    { "\\MOB01.STR;1", -1 },
    { "\\CITY1.STR;1", -1 },
    { "\\WWGEX1.STR;1", -1 },
    { "\\OZ01.STR;1", -1 },
    { "\\END.STR;1", 2 },
    { "\\CLACKER1.STR;1", -1 },
    { "\\CLACKER2.STR;1", -1 },
    { "\\CLACKER3.STR;1", -1 },
    { "\\SCANS.STR;1", -1 },
    { "\\COMPLETE.STR;1", 2 },
    { "\\KAINDEMO\\KAINDEMO.STR;1", -1 },
};

static sint32 G3PlayFullscreenMovie(const uint8 *movie, uint32 guest_movie)
{
    // adapt the original ISO pathname to the extracted DATA tree
    char path[80] = "DATA/";
    uint32 input = (movie != 0 ? movie[0] : r_u8(guest_movie)) == '\\' ? 1 : 0;
    uint32 output = 5;
    for (;; ++input)
    {
        uint32 value = movie != 0 ? movie[input] : r_u8(guest_movie + input);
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
static uint32 ReserveMovieWorkspace(uint32 bytes, uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x40;
    while (voice_stream.phase != 0)
    {
        voice_stream.Update(frame);
    }
    uint32 allocation = ((bytes + 0x7ff) & 0xfffff800u) + 0x800;
    uint32 base = game_progress.mempack.Allocate(allocation);
    uint32 barrier = archive_queue.QueueBarrier();
    G3WaitArchiveRead8002C830(barrier, frame);
    game_progress.mempack.Release(allocation - bytes);
    return base;
}

uint32 G3MainState::PlayMovie(uint32 guest_stack)
{
    uint32 frame = guest_stack - 0x68;
    uint32 index = choice;
    const uint8 *movie = 0;
    uint32 guest_movie = 0;
    uint32 name_bytes = 0;
    if (index < 23)
        movie = (const uint8 *)g3_movies[index].name;
    else
    {
        guest_movie = 0x80097050 + (((index << 3) + index) << 3);
        while (r_u8(guest_movie + name_bytes) != 0)
        {
            ++name_bytes;
        }
        ++name_bytes;
    }
#ifndef NDEBUG
    if (index != 0)
        printf("Playing Movie: \"%s\"\n", movie != 0 ? (const char *)movie : (const char *)psx_addr(guest_movie, name_bytes));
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
        movie_workspace_address = ReserveMovieWorkspace(player_bytes, frame);
        w_u32(game_progress.game_root_address + 0x48, 0);
    }
    (uint32)DrawSync(0);
    VSync(0);
    if (index != 0)
        G3PlayFullscreenMovie(movie, guest_movie);
    game_progress.mempack.Pop();
    index = choice;
    sint32 next;
    if (index < 23)
        next = g3_movies[index].next;
    else
    {
        uint32 descriptor = 0x80097050 + (((index << 3) + index) << 3);
        next = r_s16(descriptor + 0x46);
    }
    if (next < 0)
        current = 3;
    else if (index == 0x10)
    {
        if ((sint32)game_progress.item_count_c >= 0x32)
            choice = 0x15;
        else
            choice = (uint32)(sint32)g3_movies[16].next;
    }
    else
        choice = (uint32)next;
    return game_progress.frame_buffers.PresentDisplay();
}
