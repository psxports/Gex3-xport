#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"
#include "script_suspension.h"

uint32 LookyState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_53");
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).state.behavior.looky.Initialize(event_slot);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot::Checked(event_slot).state.behavior.looky.Update(event_slot);
        return 1;
    }
    return 0;
}

void LookyState::Initialize(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x0000005c, "G3L_53");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 data = actor.custom_data;
    counter = 0;
    screen_x = 0x200;
    screen_y = 250;
    scale = 7000;
    angles[0] = 1000;
    angles[1] = 0;
    angles[2] = 0;
    entering = 0;
    enabled = 1;
    LoadScriptIndex(data);
    uint32 flags = actor.flags;
    actor.layer = 0;
    event_slot->SetDrawHandler(Render);
    actor.flags = flags | 0xc00;
    if (enabled == 0)
        actor.render_flags = actor.render_flags | 0x400;
}

void LookyState::Update(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x000000f8, "G3L_53");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PositionAtCamera(actor.pose);
    settled = 0;
    actor.layer = 0;
    ++counter;
    if (script_idx > 0)
    {
        uint32 index = (uint32)script_idx;
        uint32 hidden = script_suspension.Variable(index);
        if (hidden != 0)
            return;
    }
    if (enabled == 0)
        return;
    if (game_progress.camera_modes.Current() != 6)
    {
        actor.render_flags = actor.render_flags & 0xfffffbff;
        entering = 0;
        return;
    }
    if (game_progress.camera_modes.LookModeReady() != 0)
    {
        actor.render_flags = actor.render_flags | 0x400;
        if (entering != 0)
        {
            uint32 pitch = (uint32)angles[2] + 0x60;
            angles[2] = (uint16)pitch;
            if ((sint32)(pitch << 16) > 0)
                angles[2] = 0;
            uint32 height = (uint32)screen_y - 10;
            screen_y = (uint16)height;
            if (((sint32)(height << 16) >> 16) < 250)
                screen_y = 250;
            uint32 width = (uint32)screen_x - 28;
            screen_x = (uint16)width;
            if (((sint32)(width << 16) >> 16) < 0x200)
                screen_x = 0x200;
        }
        else
        {
            entering = 1;
            angles[2] = 0xfc00;
            screen_y = 340;
            screen_x = 0x300;
        }
    }
    if (angles[2] == 0 && screen_x == 0x200 && screen_y == 250)
    {
        settled = 1;
        actor.layer = 0x100;
    }
}

void LookyState::PositionAtCamera(ObjectPose &pose)
{
    FUNCTION_MARKER(0x000002a4, "G3L_53");
    SVECTOR input_vector = {0, -120, 980, 0};
    MATRIX inverse;
    SetMatrixScaleFlag(inverse, 0);
    InvertTransform(inverse, game_progress.camera_matrices.view);
    SVECTOR transformed;
    ApplyMatrixSV(&inverse, &input_vector, &transformed);
    uint32 x = (uint16)transformed.vx;
    uint32 cx = (uint16)game_progress.camera_aim.position.xyz.x;
    pose.pos.xyz.x = (sint16)(x + cx);
    uint32 y = (uint16)transformed.vy;
    uint32 cy = (uint16)game_progress.camera_aim.position.xyz.y;
    pose.pos.xyz.y = (sint16)(y + cy);
    uint32 z = (uint16)transformed.vz;
    uint32 cz = (uint16)game_progress.camera_aim.position.xyz.z;
    pose.pos.xyz.z = (sint16)(z + cz);
}

uint32 LookyState::Render(const MATRIX &, ObjectSlot &owner, uint32 packets, uint32 incoming_order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000036c, "G3L_53");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x88;
    uint32 desc = actor.resource;
    uint32 index = (uint32)actor.model_idx;
    LookyState &state = owner.state.behavior.looky;
    uint32 model = level_res.Resource(desc)->ModelEntry(index);
    uint32 width = state.screen_x;
    uint32 height = state.screen_y;
    uint32 scale = state.scale;
    sint16 saved_pos[3];
    sint16 saved_angles[4];
    memcpy(saved_pos, actor.pose.pos.component, sizeof(saved_pos));
    memcpy(saved_angles, actor.pose.angles.component, sizeof(saved_angles));
    uint16 rotation[3];
    rotation[0] = state.angles[0];
    rotation[1] = state.angles[1];
    rotation[2] = state.angles[2];
    desc = actor.resource;
    actor.pose.pos.xyz.x = (sint16)(0);
    actor.pose.pos.xyz.y = (sint16)(0);
    actor.pose.pos.xyz.z = (sint16)(0);
    actor.pose.angles.euler.x = (sint16)(0);
    actor.pose.angles.euler.y = (sint16)(0);
    actor.pose.angles.euler.z = (sint16)(0);
    uint32 animated = level_res.Resource(desc)->anims;
    SegmentMatrixSlot matrices = actor.matrices;
    if (animated != 0)
        owner.BuildAnimatedSegments(desc, matrices, model);
    else
        actor.BuildSegments(matrices, level_res.Model(model));
    memcpy(actor.pose.pos.component, saved_pos, sizeof(saved_pos));
    memcpy(actor.pose.angles.component, saved_angles, sizeof(saved_angles));
    desc = actor.resource;
    index = (uint32)actor.model_idx;
    model = level_res.Resource(desc)->ModelEntry(index);
    uint32 time = (uint32)actor.tex_time;
    uint32 sequence = level_res.Model(model).tex_anim;
    TextureTrack::AnimateModelTextures(sequence, time, 0, 0);
    actor.SetObjectLightMatrices(0);
    MATRIX camera_matrix = {0};
    BuildRotationMatrix(rotation[0], rotation[1], rotation[2], camera_matrix);
    uint32 half_scale = (uint32)((sint32)(scale + (scale >> 31)) >> 1);
    uint32 scales[3] = {scale, scale, half_scale};
    ScaleRotationColumns(camera_matrix, scales);
    uint32 horizontal = width - 0x100;
    uint32 vertical = height - 0x78;
    horizontal = (uint32)((sint32)(horizontal << 16) >> 16);
    vertical = (uint32)((sint32)(vertical << 16) >> 16);
    camera_matrix.t[0] = (sint32)(horizontal + (horizontal >> 31)) >> 1;
    camera_matrix.t[2] = 200;
    uint32 order_table = incoming_order_table;
    camera_matrix.t[1] = (sint32)(vertical + (vertical >> 31)) >> 1;
    hd_capture_actor(actor, model, 0, 0, &camera_matrix);
    actor.RenderProjectedModel(camera_matrix, packets, order_table, 0, 1200, frame, 0);
    return 0;
}
