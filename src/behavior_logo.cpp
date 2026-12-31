#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"
#include "object_pool.h"

uint32 LogoState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_66");
    if (message == 1)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.logo.Bind(slot);
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot &slot = ObjectSlot::Checked(event_slot);
        slot.state.behavior.logo.Update(slot);
        return 1;
    }
    return 0;
}

void LogoState::Bind(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000005c, "G3L_66");
    ObjectRenderState &actor = slot.state.render;
    uint32 resource = actor.resource;
    this->Initialize(level_res.Resource(resource)->custom_data);
    slot.SetDrawHandler(LogoState::DrawLogo);
    uint32 flags = actor.flags;
    uint32 secondary = actor.render_flags;
    actor.pose.frame = 0;
    actor.flags = flags | 0xc00;
    actor.render_flags = secondary | 0x400;
    if (this->settings.kind == 0)
        intro_sequence.title_logo = &slot;
}

void LogoState::Update(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x0000012c, "G3L_66");
    uint32 counter = ++this->counter;
    if ((sint32)counter >= 0x97 && this->settings.kind == 2)
    {
        slot.RequestRemoval();
        return;
    }
    slot.state.render.pose.PositionLogo();
    ObjectRenderState &actor = slot.state.render;
    uint32 resource = actor.resource;
    const LevelResource &desc = *level_res.Resource(resource);
    if (!desc.anims)
        return;
    sint32 current = actor.pose.frame;
    sint32 count = desc.LevelAnimationFrames(0);
    if (current + 1 < count)
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    else
        this->finished = 1;
}

void ObjectPose::PositionLogo()
{
    FUNCTION_MARKER(0x000001e8, "G3L_66");
    SVECTOR input_vector = {0, -120, 980, 0};
    MATRIX inverse;
    SetMatrixScaleFlag(inverse, 0);
    InvertTransform(inverse, game_progress.camera_matrices.view);
    SVECTOR transformed;
    ApplyMatrixSV(&inverse, &input_vector, &transformed);
    uint32 component = (uint16)transformed.vx;
    uint32 origin = (uint16)game_progress.camera_aim.position.xyz.x;
    this->pos.xyz.x = (sint16)(component + origin);
    component = (uint16)transformed.vy;
    origin = (uint16)game_progress.camera_aim.position.xyz.y;
    this->pos.xyz.y = (sint16)(component + origin);
    component = (uint16)transformed.vz;
    origin = (uint16)game_progress.camera_aim.position.xyz.z;
    this->pos.xyz.z = (sint16)(component + origin);
}

uint32 LogoState::DrawLogo(const MATRIX &, ObjectSlot &owner, uint32 packets, uint32 incoming_order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000002b0, "G3L_66");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x90;
    LogoState &state = owner.state.behavior.logo;
    uint32 resource = actor.resource;
    sint32 model_idx = actor.model_idx;
    uint32 screen_x = state.settings.screen_x;
    uint32 screen_y = state.settings.screen_y;
    sint32 scale = state.settings.scale;
    uint32 model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    uint16 rotation[3] = {0, 0, 0};
    rotation[0] = state.settings.rotation;
    sint16 saved_pos[3];
    sint16 saved_angles[4];
    memcpy(saved_pos, actor.pose.pos.component, sizeof(saved_pos));
    memcpy(saved_angles, actor.pose.angles.component, sizeof(saved_angles));
    resource = actor.resource;
    actor.pose.pos.xyz.x = (sint16)(0);
    actor.pose.pos.xyz.y = (sint16)(0);
    actor.pose.pos.xyz.z = (sint16)(0);
    actor.pose.angles.euler.x = (sint16)(0);
    actor.pose.angles.euler.y = (sint16)(0);
    actor.pose.angles.euler.z = (sint16)(0);
    if (level_res.Resource(resource)->anims != 0)
    {
        SegmentMatrixSlot matrices = actor.matrices;
        owner.BuildAnimatedSegments(resource, matrices, model);
    }
    else
    {
        SegmentMatrixSlot matrices = actor.matrices;
        actor.BuildSegments(matrices, level_res.Model(model));
    }
    memcpy(actor.pose.pos.component, saved_pos, sizeof(saved_pos));
    memcpy(actor.pose.angles.component, saved_angles, sizeof(saved_angles));
    resource = actor.resource;
    model_idx = actor.model_idx;
    model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    sint32 time = actor.tex_time;
    uint32 sequence = level_res.Model(model).tex_anim;
    TextureTrack::AnimateModelTextures(sequence, (uint32)time, 0, 0);
    actor.SetObjectLightMatrices(0);
    MATRIX camera_matrix = {0};
    BuildRotationMatrix(rotation[0], rotation[1], rotation[2], camera_matrix);
    uint32 half_scale = (uint32)scale + ((uint32)scale >> 31);
    half_scale = (uint32)((sint32)half_scale >> 1);
    uint32 scales[3] = {(uint32)scale, (uint32)scale, half_scale};
    ScaleRotationColumns(camera_matrix, scales);
    uint32 shifted_x = (screen_x - 0x100) << 16;
    uint32 centered_x = (uint32)((sint32)shifted_x >> 16) + (shifted_x >> 31);
    centered_x = (uint32)((sint32)centered_x >> 1);
    uint32 shifted_y = (screen_y - 0x78) << 16;
    camera_matrix.t[0] = (sint32)centered_x;
    uint32 centered_y = (uint32)((sint32)shifted_y >> 16) + (shifted_y >> 31);
    camera_matrix.t[2] = (sint32)200;
    uint32 order_table = incoming_order_table;
    centered_y = (uint32)((sint32)centered_y >> 1);
    camera_matrix.t[1] = (sint32)centered_y;
    hd_capture_actor(actor, model, 0, 0, &camera_matrix);
    actor.RenderProjectedModel(camera_matrix, packets, order_table, 0, 1200, frame, 0);
    return 0;
}
