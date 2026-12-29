#ifndef CINEMATIC_STATE_H
#define CINEMATIC_STATE_H

struct ScriptFields;

#include "path_cursor.h"

struct CameraPose;
struct CameraEventPayload;

struct CinematicSequences
{
    uint32 QueryCinematicTime(uint32 guest_stack, TextFormatOperands *operands) const;
    uint32 on_done;
    uint32 on_start;
    uint32 camera_path;
    uint32 look_path;
    PathCursor camera_cursor;
    PathCursor rot_cursor;
    PathCursor look_cursor;
    uint32 allow_skip;
    uint32 restore_camera;
    uint16 loop_enabled;
    uint16 loop_start;
    uint32 allow_fast;
    uint32 skip_requested;
    uint32 finished;

    uint32 SkipCinematic();
    void Reset();
    uint32 Update(uint32 guest_stack);
    void StartPlayback();
    uint32 FinishPlayback(uint32 guest_stack);
    uint32 Configure(ScriptFields fields, uint32 guest_stack);
    uint32 FastForward();
    uint32 ReadPose(CameraPose &pose);
    uint32 CinematicPathTime(uint32 guest_stack, TextFormatOperands *operands) const;
    uint32 RequestCinematicSkip();
    uint32 HandleEvent(uint32 event, const CameraEventPayload &data, uint32 guest_stack);

    void ClearPlayback()
    {
        camera_cursor.Clear();
        rot_cursor.Clear();
        look_cursor.Clear();
        allow_skip = 0;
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
