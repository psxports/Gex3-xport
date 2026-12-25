#ifndef CINEMATIC_STATE_H
#define CINEMATIC_STATE_H

#include "path_cursor.h"

struct CinematicSequences
{
    uint32 on_done;
    uint32 on_start;
    uint32 camera_path;
    uint32 look_path;
    PathCursor camera_cursor;
    PathCursor rotation_cursor;
    PathCursor look_cursor;
    uint32 allow_skip;
    uint32 sample_delay;
    uint16 prev_sample[3];
    uint32 restore_camera;
    uint16 loop_enabled;
    uint16 loop_start;
    uint32 allow_fast;
    uint32 skip_requested;
    uint32 finished;

    uint32 Configure(uint32 camera, uint32 command, uint32 guest_stack);
    uint32 Update(uint32 object, uint32 game, uint32 guest_stack);
    uint32 ReadPose(uint8 *state, uint32 guest_stack);
    void Reset();
    void StartPlayback(uint32 guest_stack);
    uint32 FinishPlayback(uint32 game, uint32 guest_stack);
    uint32 FastForward(uint32 game, uint32 guest_stack);

    void ClearPlayback()
    {
        camera_cursor.Clear();
        rotation_cursor.Clear();
        look_cursor.Clear();
        allow_skip = 0;
        sample_delay = 0;
        prev_sample[0] = 0;
        prev_sample[1] = 0;
        prev_sample[2] = 0;
        restore_camera = 0;
        loop_enabled = 0;
        loop_start = 0;
        allow_fast = 0;
        skip_requested = 0;
        finished = 0;
    }

    void Clear()
    {
        on_done = 0;
        on_start = 0;
        camera_path = 0;
        look_path = 0;
    }
};

extern CinematicSequences cinematic_sequences;

#endif
