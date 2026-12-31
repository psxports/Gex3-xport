#include "xport.h"
#include "hd.h"
#include "object_pool.h"
#include "game_functions.h"

HdCameraHistory hd_camera;

void FrameClock::Reset(uint64 now)
{
    cursor = sampled = now;
}

uint32 FrameClock::Begin(uint64 now, bool &reset)
{
    // distinguish a single suspension from accumulated render load
    reset = now < sampled || now - sampled > 30;
    if (reset)
    {
        Reset(now);
        return 0;
    }
    sampled = now;
    uint64 due = (now - cursor) / 2;
    return due > 4 ? 4 : (uint32)due;
}

void FrameClock::Commit()
{
    cursor += 2;
}

float FrameClock::Phase(uint64 now, float fraction) const
{
    if (now < cursor)
        return 0.0f;
    if (now - cursor >= 2)
        return 1.0f;
    return ((float)(now - cursor) + fraction) * 0.5f;
}

void HdCameraHistory::Capture(const GameProgress &game)
{
    previous = current;
    const CameraAim &aim = game.camera_aim;
    current.position.vx = (float)aim.position.xyz.x;
    current.position.vy = (float)aim.position.xyz.y;
    current.position.vz = (float)aim.position.xyz.z;
    bool alternate = (game.main_flags & 8) != 0;
    current.mode = alternate ? 0xffffffff : game.camera_modes.ViewMode();
    MATRIXF rotation;
    IdentityMatrixf(&rotation);
    if (!current.mode)
    {
        const MATRIX &surface = *game.camera_matrices.active_rot;
        for (uint32 row = 0; row < 3; ++row)
        {
            for (uint32 col = 0; col < 3; ++col)
            {
                rotation.m[row][col] = surface.m[col][row] / 4096.0f;
            }
        }
    }
    float angles[3];
    const LevelHeader &level = game.level_bindings.Level();
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint16 angle = alternate ? (sint16)game.camera_vectors[1][axis] : aim.angles.component[axis];
        angles[axis] = -angle * RAD12;
        current.scale[axis] = (sint16)game.camera_coefficients[axis] / 4096.0f;
        output.background[axis] = level.background_color[axis] / 255.0f;
        output.terrain_color[axis] = level.far_color[axis] / 255.0f;
        output.object_color[axis] = level.background_far_color[axis] / 255.0f;
    }
    RotMatrixZf(angles[2], &rotation);
    RotMatrixYf(angles[1], &rotation);
    RotMatrixXf(angles[0], &rotation);
    // convert the game's z-up coordinates to right, down, forward
    RotMatrixXf(1024.0f * RAD12, &rotation);
    MatrixQuatf(&rotation, &current.rotation);
    current.focal_length = (float)game.frustum.scr_distance;
    output.far_clip = (float)game.frustum.far_distance;
    output.fog_near = (float)level.fog_near;
    output.fog_far = (float)level.fog_far;
    output.fog_overlay = (sint16)level.blend != -1 && level.fog_far > level.fog_near;
    if (!valid || previous.mode != current.mode || hd_discontinuity(current.position.vx - previous.position.vx, current.position.vy - previous.position.vy, current.position.vz - previous.position.vz, output.far_clip))
        previous = current;
    valid = true;
}

static float Interpolate(float a, float b, float phase)
{
    return a + (b - a) * phase;
}

void HdCameraHistory::Sample(float phase)
{
    if (!valid)
        return;
    QUATF orientation;
    SlerpQuatf(&previous.rotation, &current.rotation, phase, &orientation);
    QuatMatrixf(&orientation, &output.view);
    output.position.vx = Interpolate(previous.position.vx, current.position.vx, phase);
    output.position.vy = Interpolate(previous.position.vy, current.position.vy, phase);
    output.position.vz = Interpolate(previous.position.vz, current.position.vz, phase);
    VECTORF offset = {-output.position.vx, -output.position.vy, -output.position.vz};
    VECTORF translation;
    ApplyMatrixf(&output.view, &offset, &translation);
    TransMatrixf(&output.view, &translation);
    output.focal_length = Interpolate(previous.focal_length, current.focal_length, phase);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        output.scale[axis] = Interpolate(previous.scale[axis], current.scale[axis], phase);
    }
}
