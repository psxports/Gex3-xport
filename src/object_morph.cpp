#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"

uint32 MorphState::HandleEvent(ObjectSlot *event_slot, uint32 message)
{
    FUNCTION_MARKER(0x8006b8cc, "SLUS_008.06");
    if (message != 2)
        return 0;
    ObjectSlot &effect = ObjectSlot::Checked(event_slot);
    effect.state.behavior.morph.Update(effect);
    return 1;
}

uint32 MorphState::Spawn(ObjectSlot *source, ObjectSlot *target, uint16 layer, sint16 delay, sint16 fade, sint16 hold, uint16 options, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b90c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 resource = level_res.FindByName((const uint8 *)"morph___");
    if ((options & 1) != 0)
    {
        ObjectSlot *previous = source;
        source = target;
        target = previous;
    }
    if (resource == 0 || source == 0 || target == 0)
        return 0;
    if (delay <= 0)
        delay = 1;
    if (fade <= 0)
        fade = 1;
    if (hold <= 0)
        hold = 1;
    ObjectSlot *created = ObjectPool::SpawnResourceObject(source, resource, frame);
    if (created == 0)
        return 0;
    ObjectState &created_state = created->state;
    MorphState &state = created_state.behavior.morph;
    state.source = source;
    state.target = target;
    state.weight = 0x1000;
    state.layer = layer;
    state.delay = (uint16)delay;
    state.fade = (uint16)fade;
    state.hold = (uint16)hold;
    state.src_flags = 0;
    state.target_flags = 0;
    state.step = (uint16)(0x1000 / fade);
    ObjectRenderState &src = source->state.render;
    state.src_categories = src.EnabledCategoryMask();
    ObjectRenderState &dst = target->state.render;
    state.target_categories = dst.EnabledCategoryMask();
    source->SetCategoryFlags(0x1f000);
    target->SetCategoryFlags(0x1f000);
    if ((src.flags & 0x400) != 0)
        state.src_flags |= 2;
    if ((dst.flags & 0x400) != 0)
        state.target_flags |= 2;
    if ((src.flags & 0x800) != 0)
        state.src_flags |= 1;
    if ((dst.flags & 0x800) != 0)
        state.target_flags |= 1;
    if ((options & 2) != 0)
        state.src_flags |= 4;
    state.target_flags |= options & 4;
    state.src_flags |= options & 0x18;
    state.target_flags |= options & 0x18;
    ObjectRenderState &effect = created_state.render;
    effect.render_flags |= 8;
    effect.flags |= 0x400;
    src.flags |= 0x400;
    dst.flags |= 0x400;
    effect.flags |= 0x800;
    src.flags |= 0x800;
    dst.flags |= 0x800;
    state.SyncPose(effect, *source, *target);
    return PackedObjectIdentity::From(created).identity;
}

uint32 MorphState::Update(ObjectSlot &effect)
{
    FUNCTION_MARKER(0x8006bbf4, "SLUS_008.06");
    ObjectSlot &from = ObjectSlot::Checked(source);
    ObjectSlot &to = ObjectSlot::Checked(target);
    SyncPose(effect.state.render, from, to);
    uint32 flags = from.state.render.flags;
    from.state.render.flags = flags | 0x800;
    flags = to.state.render.flags;
    to.state.render.flags = flags | 0x800;
    if ((this->target_flags & 0x10) != 0)
    {
        sint32 angle = to.state.render.pose.angles.euler.z;
        sint32 shifted = angle + 0x400;
        sint32 adjusted = shifted >= 0 ? shifted : angle + 0x13ff;
        uint32 multiple = (uint32)(adjusted >> 12) << 12;
        to.state.render.pose.angles.euler.z = (sint16)((uint32)shifted - multiple);
    }
    sint32 timer = (sint16)this->delay;
    uint32 unsigned_timer = this->delay;
    if (timer > 0)
    {
        this->delay = (uint16)(unsigned_timer - 1);
        this->weight = (uint16)(0x1000);
        return 0x1000;
    }
    timer = (sint16)this->fade;
    unsigned_timer = this->fade;
    uint32 result = unsigned_timer - 1;
    if (timer > 0)
    {
        uint32 scale = this->step;
        uint32 product = scale * result;
        this->fade = (uint16)(result);
        this->weight = (uint16)(product);
        return result;
    }
    timer = (sint16)this->hold;
    unsigned_timer = this->hold;
    result = unsigned_timer - 1;
    if (timer > 0)
    {
        this->hold = (uint16)(result);
        this->weight = (uint16)(0);
        return result;
    }
    if ((this->target_flags & 0x10) != 0)
    {
        to.state.render.pose.animation = 1;
        to.state.render.pose.frame = 0;
    }
    return Finish(effect, from, to);
}

uint32 MorphState::SyncPose(ObjectRenderState &effect, ObjectSlot &from, ObjectSlot &to) const
{
    FUNCTION_MARKER(0x8006bd2c, "SLUS_008.06");
    uint32 player = PlayerLifecycle::default_object;
    bool use_target = &to == &player_lifecycle.default_slot;
    const ObjectPose &pose = (use_target ? to : from).state.render.pose;
    ObjectPose &peer = (use_target ? from : to).state.render.pose;
    for (uint32 pass = (this->src_flags & 8) != 0 ? 1 : 0; pass < 2; ++pass)
    {
        ObjectPose &dst = pass == 0 ? peer : effect.pose;
        for (uint32 i = 0; i < 3; ++i)
        {
            dst.pos.component[i] = pose.pos.component[i];
        }
        for (uint32 i = 0; i < 4; ++i)
        {
            dst.angles.component[i] = pose.angles.component[i];
        }
    }
    return player;
}

uint32 MorphState::Finish(ObjectSlot &effect, ObjectSlot &from, ObjectSlot &to)
{
    FUNCTION_MARKER(0x8006be58, "SLUS_008.06");
    ObjectRenderState &actor = effect.state.render;
    uint32 flags = actor.flags;
    actor.flags = flags & 0xfffffbff;
    uint32 saved = this->src_flags;
    if ((saved & 2) == 0)
    {
        flags = from.state.render.flags;
        from.state.render.flags = flags & 0xfffffbff;
    }
    if ((this->target_flags & 2) == 0)
    {
        flags = to.state.render.flags;
        to.state.render.flags = flags & 0xfffffbff;
    }
    if ((this->src_flags & 1) == 0)
    {
        flags = from.state.render.flags;
        from.state.render.flags = flags & 0xfffff7ff;
    }
    if ((this->target_flags & 1) == 0)
    {
        flags = to.state.render.flags;
        to.state.render.flags = flags & 0xfffff7ff;
    }
    uint32 mask = this->src_categories;
    from.ClearCategoryFlags(mask);
    mask = this->target_categories;
    to.ClearCategoryFlags(mask);
    if ((this->src_flags & 4) != 0 && (from.state.render.flags & 0x400) == 0)
        from.RequestRemoval();
    if ((this->target_flags & 4) != 0 && (to.state.render.flags & 0x400) == 0)
        to.RequestRemoval();
    return effect.RequestRemoval();
}
