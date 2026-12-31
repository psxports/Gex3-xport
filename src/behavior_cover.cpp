#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "hd.h"
#include "object_pool.h"
#include "level_code_registry.h"
#include "script_suspension.h"

uint32 CoverState::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_54");
    uint32 frame = guest_stack - 0x18;
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).CoverInitialize();
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot::Checked(event_slot).CoverUpdate(frame);
        return 1;
    }
    return message == 4 ? 1 : 0;
}

void ObjectSlot::CoverInitialize()
{
    FUNCTION_MARKER(0x00000078, "G3L_54");
    CoverState &cover = this->state.behavior.cover;
    ObjectRenderState &actor = this->state.render;
    ObjectSlot *parent = actor.parent;
    uint32 resource = actor.resource;
    sint32 model_idx = ObjectSlot::Checked(parent).state.render.model_idx;
    uint32 parent_res = ObjectSlot::Checked(parent).state.render.resource;
    uint32 data = level_res.Resource(resource)->custom_data;
    uint32 model = level_res.Resource(parent_res)->ModelEntry((uint32)model_idx);
    sint32 count = level_res.Model(model).seg_count;
    cover.first_seg = count >= 2 ? 1 : 0;
    cover.last_seg = (uint32)count - 1;
    sint32 divisor = CoverState::SegmentDivisor(data);
    uint32 quotient = divisor == 0 ? (count < 0 ? 1 : 0xffffffff) : (uint32)(count / divisor);
    cover.timer = 0;
    cover.step = quotient + 1;
    parent = actor.parent;
    this->SetDrawHandler(CoverState::DrawSegments);
    uint32 flags = ObjectSlot::Checked(parent).state.render.flags;
    ObjectSlot::Checked(parent).state.render.flags = flags | 0x400;
    flags = actor.flags;
    actor.flags = flags | 0x400;
    flags = actor.event_flags;
    actor.event_flags = flags | 0x02000000;
}

void ObjectSlot::CoverUpdate(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000124, "G3L_54");
    uint32 frame = guest_stack - 0x18;
    CoverState &cover = this->state.behavior.cover;
    uint32 timer = cover.timer + 1;
    cover.timer = timer;
    ObjectRenderState &actor = this->state.render;
    ObjectSlot *parent = actor.parent;
    SegmentMatrixSlot matrices = ObjectSlot::Checked(parent).state.render.matrices;
    if (!matrices.Empty())
    {
        const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrices.Advance((sint32)cover.first_seg));
        actor.pose.SetPositionFromTranslation(transform.t);
    }
    timer = cover.timer;
    if ((sint32)timer < 32)
    {
        uint32 scale = timer << 7;
        actor.pose.scale.xyz.x = (sint16)scale;
        actor.pose.scale.xyz.y = (sint16)scale;
        actor.pose.scale.xyz.z = (sint16)scale;
    }
    bool shrink_cover = false;
    if ((sint32)cover.timer >= 71)
    {
        parent = actor.parent;
        sint32 parent_scale = ObjectSlot::Checked(parent).state.render.pose.scale.xyz.z;
        uint32 scale = (uint16)ObjectSlot::Checked(parent).state.render.pose.scale.xyz.z;
        if (parent_scale < 201)
            shrink_cover = true;
        else
            ObjectSlot::Checked(parent).state.render.pose.scale.xyz.z = (sint16)(scale - 200);
    }
    if (!shrink_cover)
    {
        parent = actor.parent;
        if (ObjectSlot::Checked(parent).state.render.pose.scale.xyz.z >= 201)
            return;
    }
    sint32 cover_scale = actor.pose.scale.xyz.z;
    uint32 scale = (uint16)actor.pose.scale.xyz.z;
    if (cover_scale >= 129)
        actor.pose.scale.xyz.z = (sint16)(scale - 128);
    parent = actor.parent;
    if (ObjectSlot::Checked(parent).state.render.pose.scale.xyz.z >= 201 || actor.pose.scale.xyz.z >= 129)
        return;
    uint32 flags = actor.flags;
    parent = actor.parent;
    actor.flags = flags & 0xfffffbff;
    flags = ObjectSlot::Checked(parent).state.render.flags;
    ObjectSlot::Checked(parent).state.render.flags = flags & 0xfffffbff;
    flags = actor.flags;
    parent = actor.parent;
    actor.flags = flags | 0x10;
    flags = ObjectSlot::Checked(parent).state.render.flags;
    ObjectSlot::Checked(parent).state.render.flags = flags | 0x10;
    flags = actor.flags;
    parent = actor.parent;
    actor.flags = flags | 0x20;
    flags = ObjectSlot::Checked(parent).state.render.flags;
    ObjectSlot::Checked(parent).state.render.flags = flags | 0x20;
    parent = actor.parent;
    ObjectSlot::Checked(parent).RunEventScript(0x40000, frame);
    parent = actor.parent;
    LevelPlacement *intro = ObjectSlot::Checked(parent).state.render.placement;
    if (intro != 0 && (intro->flags & 4) != 0)
        ObjectSlot::Checked(parent).SpawnCounterEffect(frame);
}

uint32 CoverState::DrawSegments(const MATRIX &scene, ObjectSlot &owner, uint32 packets, uint32 incoming_order_table, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000031c, "G3L_54");
    uint32 frame = guest_stack - 0x50;
    ObjectRenderState &actor = owner.state.render;
    ObjectSlot *parent = actor.parent;
    SegmentMatrixSlot matrices = ObjectSlot::Checked(parent).state.render.matrices;
    uint32 order_table = incoming_order_table;
    CoverState &cover = owner.state.behavior.cover;
    if (matrices.Empty())
        return 0;
    if (actor.matrices.Empty())
        return 0;
    uint32 resource = actor.resource;
    sint32 model_idx = actor.model_idx;
    sint32 original_time = actor.tex_time;
    uint32 component = (uint16)actor.pose.pos.xyz.x;
    uint32 model = level_res.Resource(resource)->ModelEntry((uint32)model_idx);
    uint16 saved_pos[3];
    saved_pos[0] = (uint16)component;
    saved_pos[1] = (uint16)actor.pose.pos.xyz.y;
    saved_pos[2] = (uint16)actor.pose.pos.xyz.z;
    uint32 index = cover.first_seg;
    uint32 last = cover.last_seg;
    while ((sint32)index <= (sint32)last)
    {
        uint32 time = (uint16)actor.tex_time + 1;
        actor.tex_time = (sint16)time;
        uint32 sequence = level_res.Model(model).tex_anim;
        TextureTrack::AnimateModelTextures(sequence, (uint32)(sint32)(sint16)time, 0, 0);
        parent = actor.parent;
        matrices = ObjectSlot::Checked(parent).state.render.matrices;
        const MATRIX &transform = *game_progress.frame_buffers.MatrixSpan(matrices.Advance((sint32)index));
        actor.pose.SetPositionFromTranslation(transform.t);
        MATRIX &output = *game_progress.frame_buffers.MatrixSpan(actor.matrices);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            output.t[axis] = actor.pose.pos.component[axis];
        }
        hd_capture_actor(actor, model, 0, index + 1);
        actor.RenderProjectedModel(scene, packets, order_table, 0, 0, frame, 0);
        uint32 step = cover.step;
        last = cover.last_seg;
        index += step;
    }
    actor.tex_time = (sint16)((uint32)original_time);
    uint32 sequence = level_res.Model(model).tex_anim;
    TextureTrack::AnimateModelTextures(sequence, (uint32)original_time, 0, 0);
    actor.pose.pos.xyz.x = (sint16)(saved_pos[0]);
    actor.pose.pos.xyz.y = (sint16)(saved_pos[1]);
    actor.pose.pos.xyz.z = (sint16)(saved_pos[2]);
    return 0;
}
