#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

static void MonsterMessageFourHook()
{
    FUNCTION_MARKER(0x00000604, "G3L_65");
}

static uint32 MonsterSelectCommandEleven()
{
    FUNCTION_MARKER(0x00006550, "G3L_65");
    return 0xb;
}

static void MonsterSelectionHook()
{
    FUNCTION_MARKER(0x000072d0, "G3L_65");
}

static uint32 MonsterAcceptTerrain()
{
    FUNCTION_MARKER(0x00007304, "G3L_65");
    return 1;
}

static void MonsterResourceDiagnosticHook()
{
    FUNCTION_MARKER(0x00007bc8, "G3L_65");
}

uint32 MonsterState::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    return DispatchEvent(event_slot, game, message, event_data, frame);
}

uint32 MonsterState::DispatchEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000020, "G3L_65");
    uint32 frame = guest_stack - 0x48;
    if (!event_slot)
        return 0;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    MonsterState &state = slot.state.behavior.monster;
    if (!state.cur_model)
        state.cur_model = level_res.Monster(slot.state.render.private_data);
    MonsterModel *model = state.cur_model;
    if (message != 1 && slot.ValidateMonster() == 0)
        return 0;
    if (message != 4 && (state.flags & 0x8000000) != 0)
        return 0;
    if (message == 1)
    {
        slot.InitializeMonster(frame);
        return 1;
    }
    if (message == 4)
    {
        MonsterMessageFourHook();
        return 1;
    }
    if (game_progress.camera_modes.InCinematicMode() != 0)
    {
        if ((model->Attributes().flags & 0x80) == 0)
            return 0;
    }
    if ((state.flags & 0x80) != 0)
    {
        if (message != 2)
            return 0;
        slot.UpdateMonsterDormancy();
        return 1;
    }
    switch (message)
    {
        case 2:
            slot.UpdateMonsterDormancy();
            slot.UpdateMonster(frame);
            return 1;
        case 3:
            slot.HandleMonsterContact(frame);
            return 1;
        case 8:
            return slot.ReceiveMonsterDamage(event_data.damage, event_data.contact);
        case 0x7e4:
        {
            DamagePacket packet;
            packet.InitializeMonsterHit();
            return slot.ReceiveMonsterDamage(&packet, 0);
        }
        case 0x7dd:
            return slot.RequestMonsterRemoval(frame);
        case 0x13:
            slot.RunMonsterProperty("whendie_", frame);
            return 0;
        default:
            return 0;
    }
}

void ObjectSlot::InitializeMonster(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000024c, "G3L_65");
    uint32 frame = guest_stack - 0x28;
    MonsterState &monster = state.behavior.monster;
    uint32 flags = monster.flags;
    ObjectRenderState &actor = state.render;
    MonsterModel *model = monster.cur_model;
    monster.flags = flags & 0xfffffffe;
    if (ValidateMonster() == 0)
        return;
    memset(&monster, 0, sizeof(monster));
    monster.cur_model = model;
    model->InitializeDefaults();
    uint32 source = actor.custom_data;
    if (!source)
        source = model->Attributes().cfg;
    monster.behavior_settings.Load(source);
    uint32 initialized = model->anims.initialized;
    const MonsterConfiguration &cfg = monster.behavior_settings;
    if (initialized == 0)
        model->InitializeChain(actor.resource);
    uint32 minimum = cfg.MinimumMovementLimit();
    monster.has_minimum = (uint8)(minimum != 0 ? 1 : 0);
    monster.command = (uint8)(minimum != 0 ? 1 : 0);
    monster.prev_command = 0x12;
    monster.action = 0x1c;
    monster.displacement_scale = 100;
    monster.phase_scale = 100;
    flags = monster.flags;
    monster.mode = 0;
    monster.turn_result = 0;
    monster.selection = 0xff;
    monster.flags = flags | 0x100;
    monster.health = (sint16)(model->Attributes().health);
    uint32 render_flags = actor.event_flags;
    flags = actor.flags;
    actor.event_flags = render_flags & 0xf7ffffff;
    actor.flags = flags | 0x400;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.before_motion.component[axis] = actor.pose.pos.component[axis];
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.after_motion.component[axis] = actor.pose.pos.component[axis];
    }
    monster.packed_pos.Capture(actor.pose.pos.component);
    ObjectSlot *player = &player_lifecycle.default_slot;
    monster.last_attack = player->state.behavior.player.attack_count - 1;
    if ((actor.flags & 2) != 0)
    {
        monster.command = 15;
        monster.action = 0x1b;
    }
    const uint8 *property = cfg.LookupProperty("usebox__");
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x1000 : flags & 0xffffefff;
    property = cfg.LookupProperty("chkledge");
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x20 : flags & 0xffffffdf;
    property = cfg.LookupProperty("boxonly_");
    flags = monster.flags;
    monster.flags = property != 0 ? flags & 0xffffdfdf : flags | 0x2000;
    property = cfg.LookupProperty("noterain");
    render_flags = actor.event_flags;
    actor.event_flags = property != 0 ? render_flags | 0x20 : render_flags & 0xffffffdf;
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x4000 : flags & 0xffffbfff;
    player = &player_lifecycle.default_slot;
    monster.UpdateSightFlag(actor.pose.pos.component, player->state.render.pose.pos.component, frame);
    if ((model->Attributes().flags & 2) != 0 && (sint8)monster.command == 0)
        this->EnterReducedMonsterList();
    else
        this->EnterPrimaryMonsterList();
    if ((model->Attributes().flags & 0x40) != 0)
        game_progress.hud.Show(10, (uint32)monster.health);
}

void ObjectSlot::UpdateMonster(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000060c, "G3L_65");
    uint32 frame = guest_stack - 0x78;
    MonsterState &monster = state.behavior.monster;
    ObjectRenderState &actor = state.render;
    MonsterModel *model = monster.cur_model;
    const MonsterConfiguration cfg = monster.behavior_settings;
    this->PrepareMonsterPhysics(model, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.before_motion.component[axis] = actor.pose.pos.component[axis];
    }
    MonsterPerception snapshot;
    const ObjectRenderState &perceived = actor;
    snapshot.CaptureMonsterPose(perceived, player_lifecycle.default_slot.state.render);
    snapshot.SelectMonsterPoint(monster);
    monster.UpdateTarget(perceived, snapshot);
    monster.UpdateMovementWatch(actor.pose.pos.component);
    snapshot.remaining_time = 40;
    uint32 iteration = 0;
    while ((sint16)iteration < 15 && (monster.flags & 0x8000000) == 0)
    {
        uint32 mode = model->Attributes().mode;
        uint32 previous = monster.phase;
        uint32 result = monster.ApplyStep(snapshot, actor, mode);
        uint32 current = (uint32)(sint16)monster.phase;
        const MonsterAnimation *clip = monster.animation;
        this->TriggerMonsterFrames((uint32)(sint16)previous, current, clip, frame);
        if (result != 0 || monster.ShouldTransition(snapshot, model, cfg) != 0)
        {
            model = this->ApplyMonsterTransition(snapshot, cfg, model, frame);
            monster.ApplyPoseAnimation(actor.pose);
        }
        ++iteration;
        if (result == 0 && snapshot.remaining_time <= 0)
            break;
    }
    uint32 phase = monster.phase;
    sint32 anim_frame = (sint16)phase / 40;
    uint32 desc = actor.resource;
    actor.pose.frame = (sint16)((uint32)anim_frame & 0xff);
    if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
        actor.PlayAnimationSounds();
    uint32 stagger = ObjectPool::ForLevel().SightStagger(*this);
    monster.StaggerSightCheck(actor.pose.pos.component, snapshot.player.component, stagger, frame);
    monster.UpdateCounters(snapshot, *this);
    this->FinishMonsterPhysics(model, frame);
    if (monster.after_motion.xyz.z < -30000 && actor.pose.pos.xyz.z > 32000)
    {
        (void)monster.selection;
        MonsterSelectionHook();
        monster.selection = 0xff;
        actor.flags = actor.flags & 0xfffffbff;
        monster.flags |= 0x8000000;
    }
    if ((game_progress.system_flags & 1) != 0)
    {
        actor.resource;
        MonsterResourceDiagnosticHook();
    }
    uint32 flags = monster.flags;
    monster.flags = flags & 0xfffffeff;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.after_motion.component[axis] = actor.pose.pos.component[axis];
    }
    if ((monster.flags & 0x8000000) != 0)
        StartDestruction(0, 0, frame);
}

uint32 ObjectSlot::ValidateMonster()
{
    FUNCTION_MARKER(0x00000938, "G3L_65");
    uint32 flags = state.behavior.monster.flags;
    MonsterModel *model = state.behavior.monster.cur_model;
    if ((flags & 1) != 0)
        return 1;
    if (model == 0)
        return 0;
    uint32 identity = model->rec->identity;
    if (identity != 0x12b9b0a1)
        return 0;
    if (model->attributes && model->Attributes().identity != identity)
        return 0;
    if (model->movement && model->movement->identity != identity)
        return 0;
    if (model->maneuver && model->maneuver->identity != identity)
        return 0;
    if (model->alternate && model->alternate->identity != identity)
        return 0;
    if (model->attributes && (sint32)model->Attributes().mode >= 2)
        return 0;
    state.behavior.monster.flags |= 1;
    return 1;
}

static void MonsterActionTwelveHook()
{
    FUNCTION_MARKER(0x00000a30, "G3L_65");
}

void MonsterState::UpdateCounters(const MonsterPerception &snapshot, ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00000a38, "G3L_65");
    uint32 timer = this->action_delay;
    this->action_delay = (uint8)(timer != 0 ? timer - 1 : 0);
    if (this->reduced_timer == 1)
        slot.EnterPrimaryMonsterList();
    timer = this->reduced_timer;
    this->reduced_timer = (uint8)(timer != 0 ? timer - 1 : 0);
    this->UpdateWatch(snapshot.distances[4]);
    uint32 count = this->action_timer + 1;
    this->action_timer = (uint8)(count);
    if ((count & 0xff) >= 30)
    {
        count = this->command_timer;
        if (count != 0xff)
            this->command_timer = (uint8)(count + 1);
        count = this->transition_timer;
        if (count != 0xff)
            this->transition_timer = (uint8)(count + 1);
        this->action_timer = 0;
    }
    timer = this->motion_timer;
    if (timer != 0)
        this->motion_timer = (uint8)(timer - 1);
}

const uint8 *MonsterConfiguration::LookupProperty(const char *name) const
{
    FUNCTION_MARKER(0x00000c60, "G3L_65");
    bool invalid;
    return FindProperty(name, invalid);
}

void ObjectSlot::RunMonsterSequence(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000e7c, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    if (!model->alternate)
        abort();
    uint32 sequence = model->alternate->sequence;
    if (sequence != 0)
        script_suspension.RunObjectScript(this, sequence + 4, frame);
}

void ObjectSlot::RunMonsterProperty(const char *name, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000eb4, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    const MonsterConfiguration &cfg = this->state.behavior.monster.behavior_settings;
    const uint8 *property = cfg.LookupProperty(name);
    if (property != 0)
    {
        uint32 sequence;
        memcpy(&sequence, property, sizeof(sequence));
        script_suspension.RunObjectScript(this, sequence + 4, frame);
    }
}

uint32 MonsterState::ShouldTransition(const MonsterPerception &snapshot, MonsterModel *model, const MonsterConfiguration &cfg)
{
    FUNCTION_MARKER(0x00000f7c, "G3L_65");
    if ((this->flags & 6) != 0)
    {
        sint32 mode = (sint8)this->action;
        if (mode != 0xc && mode != 0x14)
            return 1;
    }
    if (model != 0)
    {
        const MonsterAlternate *resource = model->alternate;
        if (resource != 0 && (resource->flags & 1) != 0 && this->CheckAlternate(snapshot, *model) != 0)
            return 1;
    }
    if ((this->flags & 0x200000) != 0)
        return 0;
    if ((sint8)this->mode == 0)
    {
        if (this->ShouldWake(snapshot, cfg, model, 70) != 0)
            return 1;
    }
    const MonsterGroupInput input = {snapshot.distances[1], (sint16)snapshot.distances[5], snapshot.angles[0]};
    if ((sint8)this->mode != 1)
        return 0;
    uint32 kind = this->command;
    if (kind - 6 < 2)
    {
        return this->FindGroup(0, input, model, 1, (uint32)(sint8)this->command) != 0 ? 1 : 0;
    }
    if ((sint8)kind != 8)
        return 0;
    uint32 index = (uint32)(sint8)this->trigger_grp;
    const MonsterAnimationGroups &grps = model->grps;
    const MonsterAnimationGroup &grp = grps.Require(index);
    if ((grp.condition->flags & 8) != 0)
        return 0;
    return this->FindGroup(0, input, model, 8, (uint32)(sint8)this->command) != 0 ? 1 : 0;
}

uint32 ObjectSlot::CheckMonsterRange()
{
    FUNCTION_MARKER(0x00001278, "G3L_65");
    uint32 limit = game_progress.level_bindings.Level().fog_far;
    uint32 camera_limit = game_progress.frustum.far_distance;
    if ((sint32)camera_limit < (sint32)limit)
        limit = camera_limit;
    uint16 direction[3];
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    ObjectRenderState &actor = state.render;
    uint32 origin = (uint16)actor.pose.pos.xyz.x;
    direction[0] = (uint16)(coord - origin);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    origin = (uint16)actor.pose.pos.xyz.y;
    uint32 threshold = limit + 2000;
    direction[1] = (uint16)(coord - origin);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    origin = (uint16)actor.pose.pos.xyz.z;
    direction[2] = (uint16)(coord - origin);
    sint32 distance = (sint32)EstimateVectorLength(direction);
    sint32 player_z = player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    sint32 object_z = actor.pose.pos.xyz.z;
    sint32 forced = state.behavior.monster.vertical_vel;
    sint32 height = player_z - object_z;
    if (height < 0)
        height = -height;
    uint32 result = 0;
    bool clear_flag = false;
    if (forced == 0 && (sint8)state.behavior.monster.action != 0xc)
    {
        if (distance >= 4000 || height >= 2000)
        {
            uint32 flags = actor.flags;
            if ((flags & 0x200) == 0)
            {
                result = 1;
                if (distance >= (sint32)threshold && (distance >= 15000 || height >= 8000 || (flags & 2) == 0))
                    clear_flag = true;
            }
        }
    }
    uint32 flags = actor.flags;
    actor.flags = clear_flag ? flags & 0xfffffbff : flags | 0x400;
    return result;
}

uint32 ObjectSlot::UpdateMonsterDormancy()
{
    FUNCTION_MARKER(0x00001408, "G3L_65");
    uint32 result = CheckMonsterRange();
    uint32 flags = state.behavior.monster.flags;
    if ((flags & 0x80) != 0)
    {
        if (result == 0)
        {
            ResumeMonster();
            state.behavior.monster.flags &= 0xffffff7f;
        }
    }
    else if (result == 1)
    {
        SuspendMonster();
        state.behavior.monster.flags |= 0x80;
    }
    return result;
}

void MonsterWatchPosition::Capture(const sint16 *source)
{
    FUNCTION_MARKER(0x0000149c, "G3L_65");
    cell_x = (uint8)((uint16)source[0] >> 4);
    cell_y = (uint8)((uint16)source[1] >> 4);
}

uint32 MonsterWatchPosition::Distance(const sint16 *position) const
{
    FUNCTION_MARKER(0x000014c0, "G3L_65");
    MonsterWatchPosition current;
    current.Capture(position);
    sint32 minor_delta = (sint32)cell_x;
    sint32 cur_x = (sint32)current.cell_x;
    sint32 cur_y = (sint32)current.cell_y;
    minor_delta -= cur_x;
    sint32 major_delta = (sint32)cell_y - cur_y;
    if (minor_delta < 0)
        minor_delta = -minor_delta;
    if (major_delta < 0)
        major_delta = -major_delta;
    if (major_delta < minor_delta)
    {
        sint32 swap = minor_delta;
        minor_delta = major_delta;
        major_delta = swap;
    }
    return (uint32)((major_delta * 30 + minor_delta * 12) >> 1);
}

void MonsterState::UpdateMovementWatch(const sint16 *position)
{
    FUNCTION_MARKER(0x00001550, "G3L_65");
    uint32 timer = this->stall_delay;
    if (timer != 0)
        this->stall_delay = (uint8)(timer - 1);
    if ((this->flags & 0x10) != 0 && this->stall_delay == 0)
    {
        uint32 count = this->stall_count;
        if (count < 0xff)
            this->stall_count = (uint8)(count + 1);
    }
    if ((sint32)this->packed_pos.Distance(position) > 0xa0)
    {
        this->packed_pos.Capture(position);
        this->stall_count = 0;
    }
    if (this->stall_count >= 0x10)
    {
        uint32 flags = this->flags;
        this->stall_count = 0;
        this->stall_delay = 0x3c;
        this->flags = flags | 8;
    }
    this->flags &= 0xffffffef;
}

void ObjectSlot::ChangeMonsterCategory(uint32 index)
{
    FUNCTION_MARKER(0x00001634, "G3L_65");
    UnlinkCategory();
    ObjectPool::ForLevel().LinkCategory(*this, index);
}

uint32 ObjectSlot::MonsterCategory() const
{
    FUNCTION_MARKER(0x00001684, "G3L_65");
    MonsterModel *model = state.behavior.monster.cur_model;
    if (model->Attributes().mode == 1)
        return 0x4c;
    return (state.behavior.monster.flags & 0x2000) != 0 ? 0x5f : 0x5e;
}

void ObjectSlot::ResumeMonster()
{
    FUNCTION_MARKER(0x000016cc, "G3L_65");
    if ((state.behavior.monster.flags & 0x4000000) != 0)
        EnterReducedMonsterList();
    else
        EnterPrimaryMonsterList();
}

void ObjectSlot::SuspendMonster()
{
    FUNCTION_MARKER(0x00001710, "G3L_65");
    ChangeMonsterCategory(0);
}

void ObjectSlot::EnterPrimaryMonsterList()
{
    FUNCTION_MARKER(0x00001730, "G3L_65");
    uint32 index = MonsterCategory();
    ChangeMonsterCategory(index);
    state.behavior.monster.flags &= 0xfbffffff;
}

void ObjectSlot::EnterReducedMonsterList()
{
    FUNCTION_MARKER(0x00001780, "G3L_65");
    uint32 index = MonsterCategory();
    ChangeMonsterCategory(index & 0xffffffb3);
    state.behavior.monster.flags |= 0x4000000;
}

uint32 CollisionState::MonsterSightClear(const sint16 *start, const sint16 *end, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000017e0, "G3L_65");
    uint32 frame = guest_stack - 0x38;
    uint16 start_point[3];
    uint16 end_point[4];
    start_point[0] = (uint16)start[0];
    start_point[1] = (uint16)start[1];
    uint32 start_z = (uint16)start[2];
    start_point[2] = (uint16)(start_z);
    end_point[0] = (uint16)end[0];
    uint32 y = (uint16)end[1];
    start_z += 400;
    end_point[1] = (uint16)(y);
    uint32 end_z = (uint16)end[2];
    start_point[2] = (uint16)(start_z);
    end_point[2] = (uint16)(end_z);
    end_point[2] = (uint16)(end_z + 400);
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    return this->TraceTerrain(world, end_point, start_point, 0, 0, 0x1c00be0, frame) == 0 ? 1 : 0;
}

void MonsterState::UpdateSightFlag(const sint16 *start, const sint16 *end, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001874, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    uint32 clear = col_state.MonsterSightClear(start, end, frame);
    uint32 flag_bits = this->flags;
    this->flags = clear != 0 ? flag_bits | 0x80000 : flag_bits & 0xfff7ffff;
}

void MonsterState::StaggerSightCheck(const sint16 *start, const sint16 *end, uint32 stagger, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000018c0, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    uint32 tick = game_progress.pacing.render_frames & 0xf;
    sint32 remainder = (sint32)stagger % 16;
    if (remainder < 0)
        remainder = -remainder;
    if (tick == (uint32)remainder)
        this->UpdateSightFlag(start, end, frame);
}

void MonsterModel::InitializeChain(uint32 desc)
{
    FUNCTION_MARKER(0x0000191c, "G3L_65");
    MonsterModel *model = this;
    uint32 identity = model->anims.initialized;
    while (identity != 0x26a0d355)
    {
        model->SetupAnimations(desc);
        MonsterModel *next = model->next_model;
        model->anims.initialized = 0x26a0d355;
        if (next)
            model = next;
        identity = model->anims.initialized;
    }
}

void MonsterMotionSample::RotateQuarterTurn()
{
    FUNCTION_MARKER(0x000019a8, "G3L_65");
    uint32 x = translation[0];
    uint32 y = translation[1];
    translation[0] = (uint16)y;
    translation[1] = (uint16)(0 - x);
}

uint32 MonsterAnimation::ResolveClip(MonsterAnimation *animation, uint32 desc)
{
    FUNCTION_MARKER(0x000019c0, "G3L_65");
    if (animation == 0)
        return 0;
    return animation->Resolve(*level_res.Resource(desc));
}

void MonsterAnimationBank::ValidateAnimations(uint32 desc)
{
    FUNCTION_MARKER(0x00001a30, "G3L_65");
    for (uint32 index = 0; index < 48; ++index)
    {
        MonsterAnimation *animation = this->slots[index];
        if (!animation)
            continue;
        if ((MonsterAnimation::ResolveClip(animation, desc) & 0xff) != 0)
            continue;
        this->slots[index] = 0;
    }
}

void MonsterAnimation::Clear()
{
    FUNCTION_MARKER(0x00001abc, "G3L_65");
    memset(this, 0, sizeof(*this));
}

void MonsterAnimationBank::ClearSlots()
{
    FUNCTION_MARKER(0x00001aec, "G3L_65");
    memset(this->slots, 0, sizeof(this->slots));
}

void MonsterModel::BindNamedAnimations(MonsterModel *model)
{
    FUNCTION_MARKER(0x00001b24, "G3L_65");
    if (!model)
        return;
    uint32 entry = model->rec->srcs.named;
    if (!entry)
        return;
    MonsterAnimationBank &bank = model->anims;
    for (;;)
    {
        bool finished;
        bank.Bind(entry, finished);
        if (finished)
            return;
        entry += 0x20;
    }
}

void MonsterAnimationBank::ClearDefaultAnimations()
{
    FUNCTION_MARKER(0x00002060, "G3L_65");
    for (uint32 index = 0; index < 15; ++index)
    {
        this->defaults[index].Clear();
    }
}

void MonsterAnimationBank::BuildModelDefaults()
{
    FUNCTION_MARKER(0x000020b0, "G3L_65");
    this->BuildDefaults();
}

void MonsterAnimationBank::BindModelDefaults()
{
    FUNCTION_MARKER(0x00002238, "G3L_65");
    this->BindDefaults();
}

void MonsterAnimationGroup::ValidateGroup(const MonsterAnimationGroup *grp, uint32 desc)
{
    FUNCTION_MARKER(0x0000229c, "G3L_65");
    if (!grp)
        return;
    for (uint32 index = 0; index < grp->count; ++index)
    {
        MonsterAnimation::ResolveClip(grp->clips[index], desc);
    }
}

void MonsterModel::ValidateGroups(uint32 desc) const
{
    FUNCTION_MARKER(0x0000231c, "G3L_65");
    const MonsterAnimationGroups &clip_grps = this->grps;
    for (uint32 index = 0; index < clip_grps.count; ++index)
    {
        MonsterAnimationGroup::ValidateGroup(&clip_grps.entries[index], desc);
    }
}

void MonsterModel::SetupAnimations(uint32 desc)
{
    FUNCTION_MARKER(0x00002380, "G3L_65");
    MonsterAnimationBank &bank = this->anims;
    bank.ClearSlots();
    MonsterModel::BindNamedAnimations(this);
    bank.ClearDefaultAnimations();
    bank.BuildModelDefaults();
    bank.BindModelDefaults();
    bank.ValidateAnimations(desc);
    this->ValidateGroups(desc);
}

const MonsterAnimation *MonsterModel::LookupAnimation(uint32 kind, uint32 grp_idx, uint32 clip_idx) const
{
    FUNCTION_MARKER(0x000023ec, "G3L_65");
    if (kind != 0x15)
    {
        if (kind >= 48)
            abort();
        return this->anims.slots[kind];
    }
    const MonsterAnimationGroups &anim_grps = this->grps;
    const MonsterAnimationGroup *grp = anim_grps.At(grp_idx);
    return grp ? grp->Clip(clip_idx) : 0;
}

uint32 MonsterAnimation::AdvanceFrame(sint16 &step, uint16 &position, uint32 scale) const
{
    FUNCTION_MARKER(0x0000244c, "G3L_65");
    sint32 frame_rate = this->rate;
    sint32 factor = frame_rate * (sint16)scale / 100;
    uint32 amount = (uint32)step * (uint32)factor;
    sint32 delta = (sint32)amount / 100;
    uint32 value = position + (uint32)delta;
    position = (uint16)value;
    uint32 limit;
    bool clamp;
    if (factor >= 0)
    {
        sint32 maximum = this->last_frame;
        limit = (uint32)((maximum + 1) * 40 - 1);
        clamp = (sint32)(limit << 16) < (sint32)(value << 16);
    }
    else
    {
        sint32 minimum = this->first_frame;
        limit = (uint32)(minimum * 40);
        clamp = (sint32)(value << 16) < (sint32)(limit << 16);
    }
    if (clamp)
        position = (uint16)limit;
    step = 0;
    return clamp ? 1 : 0;
}

void MonsterAnimation::SampleMotion(uint32 time, MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x00002524, "G3L_65");
    uint32 speed_bits = (uint16)this->rate;
    sint32 elapsed = (sint16)time;
    output.Clear();
    sint32 scaled_turn = (sint16)((uint32)this->turn * 11);
    sint32 numerator = scaled_turn * elapsed;
    uint32 end = (uint16)this->last_frame;
    uint32 begin = (uint16)this->first_frame;
    sint32 span = (sint16)(end - begin + 1);
    sint32 divisor = (sint16)(span * 40);
    sint32 quotient;
    if (divisor == 0)
        quotient = numerator < 0 ? 1 : -1;
    else if (numerator == (sint32)0x80000000 && divisor == -1)
        quotient = numerator;
    else
        quotient = numerator / divisor;
    sint32 speed = (sint16)speed_bits;
    output.rotation[2] = (uint16)((uint32)((sint16)quotient * speed / 100));
    numerator = this->motion_x * elapsed;
    if (divisor == 0)
        quotient = numerator < 0 ? 1 : -1;
    else if (numerator == (sint32)0x80000000 && divisor == -1)
        quotient = numerator;
    else
        quotient = numerator / divisor;
    output.translation[0] = (uint16)((uint32)((sint16)quotient * speed / 100));
    numerator = this->motion_y * elapsed;
    if (divisor == 0)
        quotient = numerator < 0 ? 1 : -1;
    else if (numerator == (sint32)0x80000000 && divisor == -1)
        quotient = numerator;
    else
        quotient = numerator / divisor;
    output.translation[1] = (uint16)((uint32)((sint16)quotient * speed / 100));
    output.RotateQuarterTurn();
}

void MonsterMotionSample::ScaleTranslation(const sint16 *scale)
{
    FUNCTION_MARKER(0x000026a0, "G3L_65");
    sint32 x = (sint16)translation[0];
    sint32 factor = scale[0];
    sint32 product = x * factor;
    if (product < 0)
        product += 0xfff;
    sint32 y = (sint16)translation[1];
    translation[0] = (uint16)((uint32)(product >> 12));
    factor = scale[1];
    product = y * factor;
    if (product < 0)
        product += 0xfff;
    sint32 z = (sint16)translation[2];
    translation[1] = (uint16)((uint32)(product >> 12));
    factor = scale[2];
    product = z * factor;
    if (product < 0)
        product += 0xfff;
    translation[2] = (uint16)((uint32)(product >> 12));
}

void MonsterAnimation::TotalMotion(MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x0000271c, "G3L_65");
    output.Clear();
    uint32 scaled_turn = (uint32)this->turn * 11;
    output.rotation[2] = (uint16)scaled_turn;
    output.translation[0] = (uint16)this->motion_x;
    output.translation[1] = (uint16)this->motion_y;
    output.RotateQuarterTurn();
}

void MonsterModel::LookupMotion(uint32 kind, uint32 grp_idx, uint32 clip_idx, MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x00002784, "G3L_65");
    const MonsterAnimation *animation = this->LookupAnimation(kind, grp_idx, clip_idx);
    if (animation == 0)
    {
        output.Clear();
    }
    else
        animation->TotalMotion(output);
}

uint32 MonsterState::SelectAnimation(MonsterModel *model)
{
    FUNCTION_MARKER(0x000027ec, "G3L_65");
    uint32 kind = (uint32)(sint8)this->action;
    uint32 first_index = (uint32)(sint8)this->trigger_grp;
    uint32 second_index = (uint32)(sint8)this->trigger_idx;
    const MonsterAnimation *animation = model->LookupAnimation(kind, first_index, second_index);
    if (animation != 0)
    {
        this->animation = animation;
        const MonsterAnimation &clip = *animation;
        sint32 direction = clip.rate;
        uint32 value;
        if (direction >= 0)
            value = (uint32)(clip.first_frame * 40);
        else
            value = (uint32)((clip.last_frame + 1) * 40 - 1);
        this->phase = (uint16)value;
    }
    return animation != 0 ? 1 : 0;
}

void MonsterProjectSeparation(sint16 *output, const sint16 *vector, const sint16 *normal)
{
    FUNCTION_MARKER(0x00002888, "G3L_65");
    uint32 dot = normal[0] * vector[0];
    dot += normal[1] * vector[1];
    dot += normal[2] * vector[2];
    uint32 length = FixedVectorLength(normal[0], normal[1], normal[2]);
    if ((sint32)dot < 0)
    {
        uint32 mag = 0;
        if (length != 0)
        {
            mag = dot == 0x80000000 && length == 0xffffffff ? 0x80000000 : (uint32)((sint32)dot / (sint32)length);
            if ((sint32)mag < 0)
                mag = 0 - mag;
        }
        uint32 product_x = normal[0] * mag;
        uint32 quotient_x = length == 0 ? ((sint32)product_x < 0 ? 1 : 0xffffffff) : product_x == 0x80000000 && length == 0xffffffff ? 0x80000000 : (uint32)((sint32)product_x / (sint32)length);
        uint32 product_y = normal[1] * mag;
        uint32 quotient_y = length == 0 ? ((sint32)product_y < 0 ? 1 : 0xffffffff) : product_y == 0x80000000 && length == 0xffffffff ? 0x80000000 : (uint32)((sint32)product_y / (sint32)length);
        uint32 product_z = normal[2] * mag;
        uint32 quotient_z = length == 0 ? ((sint32)product_z < 0 ? 1 : 0xffffffff) : product_z == 0x80000000 && length == 0xffffffff ? 0x80000000 : (uint32)((sint32)product_z / (sint32)length);
        sint32 proj_x = quotient_x;
        if (proj_x < -32767)
            proj_x = -32767;
        if (proj_x > 32767)
            proj_x = 32767;
        sint32 proj_y = quotient_y;
        if (proj_y < -32767)
            proj_y = -32767;
        if (proj_y > 32767)
            proj_y = 32767;
        sint32 proj_z = quotient_z;
        if (proj_z < -32767)
            proj_z = -32767;
        if (proj_z > 32767)
            proj_z = 32767;
        output[0] = (sint16)(vector[0] + (uint32)proj_x);
        uint32 position = (uint16)vector[1];
        uint32 offset = (uint16)proj_y;
        output[1] = (sint16)(position + offset);
        position = (uint16)vector[2];
        offset = (uint16)proj_z;
        output[2] = (sint16)(position + offset);
    }
    else
    {
        output[0] = vector[0];
        output[1] = vector[1];
        output[2] = vector[2];
    }
}

void MonsterPlanarVelocity::Deflect(const sint16 *delta)
{
    FUNCTION_MARKER(0x00002b34, "G3L_65");
    sint16 input[3];
    sint16 projected[3];
    uint32 bits = speed_x;
    input[0] = (sint16)((uint32)(sint8)bits);
    bits = speed_y;
    input[2] = (sint16)(0);
    input[1] = (sint16)((uint32)(sint8)bits);
    MonsterProjectSeparation(projected, input, delta);
    sint32 x = projected[0];
    uint32 x_bits = (uint16)projected[0];
    if (x < -127)
        x_bits = (uint32)-127;
    else if (x >= 127)
        x_bits = 127;
    sint32 y = projected[1];
    uint32 y_bits = (uint16)projected[1];
    projected[0] = (sint16)(x_bits);
    if (y < -127)
        y_bits = (uint32)-127;
    else if (y >= 127)
        y_bits = 127;
    bits = (uint8)projected[0];
    projected[1] = (sint16)(y_bits);
    speed_x = (uint8)(bits);
    speed_y = (uint8)projected[1];
}

void DamagePacket::InitializeMonsterHit()
{
    FUNCTION_MARKER(0x000031f8, "G3L_65");
    memset(this, 0, sizeof(*this));
    damage = 1;
}

uint32 MonsterState::CheckBehaviorFlags(MonsterModel *model)
{
    FUNCTION_MARKER(0x0000322c, "G3L_65");
    uint32 flags = this->flags;
    uint32 res_flags = model->Attributes().flags;
    uint32 result = (flags & 0x4000000) != 0 ? 1 : 0;
    if ((res_flags & 8) != 0 && (flags & 0x800000) == 0)
        result = 1;
    if ((this->flags & 0x400000) != 0)
        result = 1;
    return result;
}

uint32 ObjectSlot::ReceiveMonsterDamage(const DamagePacket *packet, const ContactPacket *impact)
{
    FUNCTION_MARKER(0x00003284, "G3L_65");
    MonsterState &monster = this->state.behavior.monster;
    MonsterModel *model = monster.cur_model;
    if (packet == 0)
        return 0;
    if (impact != 0)
    {
        ContactParticipant attacker = impact->recipient;
        ObjectSlot *player = &player_lifecycle.default_slot;
        if (attacker.Matches(player))
        {
            uint32 serial = player_lifecycle.default_slot.state.behavior.player.attack_count;
            uint32 previous = monster.last_attack;
            if (serial == previous)
                return 0;
            monster.last_attack = serial;
        }
    }
    if (monster.CheckBehaviorFlags(model) != 0)
        return 0;
    if ((sint8)monster.command == 0xa)
        return 0;
    if ((model->Attributes().flags & 0x20) == 0)
    {
        if ((monster.flags & 0x200000) != 0)
            return 0;
        if (monster.action_delay != 0)
            return 0;
    }
    uint32 flags = model->Attributes().flags;
    uint32 damage = (uint16)packet->damage;
    if ((flags & 0x10) != 0 && packet->kind != 1)
        damage = 0;
    CollisionVector velocity;
    uint32 divisor = model->Attributes().damage_divisor;
    if ((sint32)divisor <= 0)
    {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    }
    else
    {
        uint32 numerator = packet->impulse.x;
        uint32 quotient = (uint32)((sint32)numerator / (sint32)divisor);
        velocity.x = quotient;
        numerator = packet->impulse.y;
        divisor = model->Attributes().damage_divisor;
        quotient = divisor == 0 ? ((sint32)numerator < 0 ? 1 : 0xffffffff) : numerator == 0x80000000 && divisor == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)divisor);
        velocity.y = quotient;
        numerator = packet->impulse.z;
        divisor = model->Attributes().damage_divisor;
        quotient = divisor == 0 ? ((sint32)numerator < 0 ? 1 : 0xffffffff) : numerator == 0x80000000 && divisor == 0xffffffff ? 0x80000000 : (uint32)((sint32)numerator / (sint32)divisor);
        velocity.z = quotient;
    }
    velocity.ScaleKnockback();
    monster.velocity.speed_x = (uint8)velocity.x;
    monster.velocity.speed_y = (uint8)velocity.y;
    monster.vertical_vel = (sint16)velocity.z;
    sint32 health = monster.health;
    uint32 health_bits = (uint16)monster.health;
    if (health > 0)
        monster.health = (sint16)(health_bits - damage);
    if (monster.health < 0)
        monster.health = 0;
    if ((model->Attributes().flags & 0x40) != 0)
        game_progress.hud.Show(10, (uint32)monster.health);
    if (monster.health == 0)
        monster.flags |= 2;
    else
    {
        sint32 threshold = model->Attributes().threshold;
        if ((sint16)damage < threshold)
            return 1;
        monster.flags |= 4;
    }
    return 1;
}

uint32 ObjectSlot::RequestMonsterRemoval(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000035fc, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    uint32 desc = this->state.render.resource;
    if ((level_res.ModelResource(desc).render_flags & 1) != 0)
        this->SpawnIceCube(0, frame);
    this->state.behavior.monster.flags |= 0x400;
    return 1;
}

void MonsterFloor::TraceFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003650, "G3L_65");
    uint32 frame = guest_stack - 0x40;
    uint16 lower[4] = {0};
    uint16 upper[3];
    ObjectRenderState &actor = slot.state.render;
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    lower[0] = (uint16)actor.pose.pos.xyz.x;
    lower[1] = (uint16)actor.pose.pos.xyz.y;
    lower[2] = (uint16)((uint16)actor.pose.pos.xyz.z - bottom);
    upper[0] = (uint16)actor.pose.pos.xyz.x;
    upper[1] = (uint16)actor.pose.pos.xyz.y;
    upper[2] = (uint16)((uint16)actor.pose.pos.xyz.z + top);
    uint32 flags = actor.event_flags;
    uint32 mask = (flags & 0x20) != 0 ? 0xfffffff7 : 0x1c00be0;
    uint32 face = col_state.TraceTerrain(world, lower, upper, 1, 0, mask, frame);
    this->face = face;
    if (face != 0)
    {
        this->kind = 1;
        const CollisionNormals ns = level_res.Normals(world.ns, world.n_count);
        uint32 index = (uint32)level_res.CollisionFace(face).normal;
        col_state.DecodeNormal(index, ns, this->normal.component);
        memcpy(this->position.component, lower, sizeof(this->position.component));
    }
}

void MonsterFloor::BoxFloor(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00003750, "G3L_65");
    ObjectRenderState &actor = slot.state.render;
    const MonsterConfiguration &cfg = slot.state.behavior.monster.behavior_settings;
    const MovementBounds *box = (const MovementBounds *)cfg.LookupProperty("usebox__");
    if (!box)
        abort();
    this->kind = 2;
    this->face = 0;
    this->normal.xyz.x = 0;
    this->normal.xyz.y = 0;
    this->normal.xyz.z = 0x1000;
    this->position.xyz.x = actor.pose.pos.xyz.x;
    this->position.xyz.y = actor.pose.pos.xyz.y;
    this->position.xyz.z = box->lower.xyz.z;
}

void MonsterFloor::QueryFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000037d8, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    if ((slot.state.behavior.monster.flags & 0x1000) == 0)
        this->TraceFloor(slot, top, bottom, frame);
    else
    {
        this->BoxFloor(slot);
    }
}

void MonsterFloor::QueryTerrain(ObjectSlot &slot, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003820, "G3L_65");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x40;
    uint16 lower[4] = {0};
    uint16 upper[3];
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    lower[0] = (uint16)actor.pose.pos.xyz.x;
    lower[1] = (uint16)actor.pose.pos.xyz.y;
    lower[2] = (uint16)((uint16)actor.pose.pos.xyz.z - bottom);
    upper[0] = (uint16)this->position.xyz.x;
    upper[1] = (uint16)this->position.xyz.y;
    upper[2] = (uint16)((uint16)this->position.xyz.z + 10);
    uint32 face = col_state.TraceTerrain(world, lower, upper, 0, 0, 0x1c00bea, frame);
    this->face = face;
    if (face != 0)
    {
        this->kind = 1;
        const CollisionNormals ns = level_res.Normals(world.ns, world.n_count);
        col_state.DecodeNormal((uint32)level_res.CollisionFace(face).normal, ns, this->normal.component);
        memcpy(this->position.component, lower, sizeof(this->position.component));
    }
}

void ObjectSlot::CaptureMonsterFloor(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003908, "G3L_65");
    uint32 frame = guest_stack - 0x38;
    uint16 lower[4];
    uint16 upper[3];
    ObjectRenderState &actor = this->state.render;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    lower[0] = (uint16)(x);
    lower[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    lower[2] = (uint16)(z);
    upper[0] = (uint16)((uint16)actor.pose.pos.xyz.x);
    upper[1] = (uint16)((uint16)actor.pose.pos.xyz.y);
    uint32 top = (uint16)actor.pose.pos.xyz.z;
    lower[2] = (uint16)(z - 0x500);
    upper[2] = (uint16)(top);
    upper[2] = (uint16)(top + 0x100);
    uint32 face = col_state.TraceTerrain(world, lower, upper, 0, 0, 0xff3fff3f, frame);
    if (face != 0)
    {
        actor.surface.SetFace(face);
        memcpy(actor.terrain_pos.component, lower, sizeof(actor.terrain_pos.component));
    }
}

void ObjectSlot::ResolveMonsterFloor(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000039c8, "G3L_65");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x48;
    MonsterState &monster = this->state.behavior.monster;
    MonsterFloor floor = {0};
    floor.QueryFloor(*this, 0x100, 0x500, frame);
    bool grounded = false;
    if (floor.kind != 0)
    {
        sint32 z = actor.pose.pos.xyz.z;
        sint32 floor_z = floor.position.xyz.z;
        if (z - floor_z < 31 && monster.vertical_vel < 10)
        {
            actor.pose.pos.xyz.z = floor.position.xyz.z;
            grounded = true;
        }
    }
    if (grounded)
        monster.vertical_vel = (sint16)(0);
    else
    {
        uint32 velocity = (uint16)monster.vertical_vel - 9;
        monster.vertical_vel = (sint16)(velocity);
        if ((sint16)velocity < -100)
            monster.vertical_vel = -100;
    }
    sint32 velocity = monster.vertical_vel;
    sint32 step = (sint32)(sint16)game_progress.movement_step;
    sint32 movement = velocity * step / 40;
    actor.pose.pos.xyz.z = (sint16)((uint16)actor.pose.pos.xyz.z + (uint32)movement);
    actor.floor_face = SupportFace::FromFile(floor.kind ? floor.face : 0);
    uint32 desc = actor.resource;
    if ((level_res.Resource(desc)->flags & 0x200) == 0 || floor.kind == 0)
        return;
    if ((model->Attributes().flags & 1) != 0)
    {
        floor.kind = 0;
        floor.QueryTerrain(*this, 0x500, frame);
    }
    uint32 kind = floor.kind;
    if (kind == 0)
        return;
    if (kind == 1)
    {
        uint32 face = floor.face;
        if ((level_res.CollisionFace(face).material & 0x801) == 0x800)
            actor.flags = actor.flags | 0x200000;
    }
    memcpy(actor.surface_n.component, floor.normal.component, sizeof(floor.normal.component));
    memcpy(actor.ground_pos.component, floor.position.component, sizeof(floor.position.component));
}

void ObjectSlot::PrepareMonsterPhysics(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003f9c, "G3L_65");
    uint32 frame = guest_stack - 0x28;
    MonsterState &monster = this->state.behavior.monster;
    ObjectRenderState &actor = this->state.render;
    if (monster.NeedsPhysics(actor.pose.pos.component, monster.before_motion.component))
    {
        if (model->Attributes().mode != 1)
            this->ResolveMonsterFloor(model, frame);
        if ((monster.flags & 0x100) != 0)
            this->CaptureMonsterFloor(frame);
    }
    actor.flags = actor.flags | 0x8000000;
}

void ObjectSlot::FinishMonsterPhysics(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004094, "G3L_65");
    uint32 frame = guest_stack - 0x20;
    MonsterState &monster = this->state.behavior.monster;
    ObjectRenderState &actor = this->state.render;
    if (monster.NeedsPhysics(actor.pose.pos.component, monster.after_motion.component))
    {
        if (model->Attributes().mode != 1)
            monster.ResolveSides(*this, frame);
    }
}

MonsterModel *ObjectSlot::ApplyMonsterTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000414c, "G3L_65");
    uint32 frame = guest_stack - 0x30;
    MonsterState &monster = this->state.behavior.monster;
    uint32 flags = monster.flags;
    uint32 count = 0;
    while ((flags & 0x8000000) == 0)
    {
        monster.PrepareState(snapshot, cfg, model);
        uint32 sel = monster.SelectAnimation(model);
        model = monster.ApplyTransition(snapshot, cfg, model, *this, frame);
        ++count;
        if ((sel & 0xff) != 0 || count >= 15)
            break;
        flags = monster.flags;
    }
    return model;
}

void MonsterState::PrepareState(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004230, "G3L_65");
    uint32 count = 0;
    for (;;)
    {
        uint32 previous = this->command;
        this->PrepareMode(snapshot, cfg, model);
        this->DispatchMode(snapshot, cfg, model);
        sint32 current = (sint8)this->command;
        if ((sint8)previous == current)
            break;
        this->ClearBehaviorFlag();
        if (++count >= 15)
            break;
    }
    this->DispatchCommand(snapshot, model);
}

void MonsterState::PrepareMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x000042e0, "G3L_65");
    sint32 mode = (sint8)this->mode;
    uint32 previous = this->mode;
    if (mode == 0)
    {
        if (this->ShouldWake(snapshot, cfg, model, 100) != 0)
            this->mode = 1;
    }
    else if (mode == 1 && (sint8)this->command == 0x10)
        this->mode = 0;
    mode = (sint8)this->mode;
    if (mode != (sint8)previous)
    {
        this->flags &= 0xfeffffff;
        mode = (sint8)this->mode;
        if (mode == 1)
        {
            this->command = 0xd;
            this->action = 0x1b;
        }
        else if (mode == 0)
        {
            this->command = 0xe;
            this->action = 0x1b;
        }
    }
}

void MonsterState::DispatchMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x000043b4, "G3L_65");
    sint32 mode = (sint8)this->mode;
    if (mode == 1)
        this->UpdateActiveMode(snapshot, cfg, model);
    else if (mode == 0)
        this->UpdateIdleMode();
}

void MonsterState::UpdateActiveMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x000043fc, "G3L_65");
    uint32 previous = this->command;
    this->SelectPursuitCommand(snapshot, cfg, model);
    uint32 kind = this->command;
    if (kind - 6 < 2 && kind != previous && (sint8)previous != 9 && (sint8)previous != 10 && (sint8)previous != 8)
    {
        this->command_timer = 0;
        this->action_count = 0;
        this->transition_count = 0;
    }
}

void MonsterState::UpdateIdleMode()
{
    FUNCTION_MARKER(0x0000447c, "G3L_65");
    sint32 mode = (sint8)this->command;
    uint32 next = this->command;
    bool check_completion = true;
    if (mode == 1)
    {
        if ((this->flags & 0x1000000) != 0)
            next = 2;
    }
    else if (mode == 2 || mode == 0xe || mode == 0xf)
    {
        if ((sint8)this->action == 0x1c)
            next = this->has_minimum;
        else
            check_completion = false;
    }
    if (check_completion && (sint8)this->action == 0x1c)
    {
        this->command = (uint8)(next);
        this->action = 0x1b;
        this->command_changed = 0;
        return;
    }
    if ((sint8)next != (sint8)this->command)
        this->command_changed = 1;
}

void MonsterState::DispatchCommand(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004520, "G3L_65");
    sint32 kind = (sint8)this->command;
    switch (kind)
    {
        case 0:
            this->StartActionTwo();
            break;
        case 1:
            this->ChooseWanderAction(snapshot, model);
            break;
        case 2:
            this->FinishCommandTwo();
            break;
        case 4:
        case 5:
            this->ResetAction();
            break;
        case 6:
        case 7:
        case 0xc:
            this->SelectVectorAction(snapshot, model);
            break;
        case 8:
            this->AdvanceTriggerAction(model);
            break;
        case 9:
            this->AdvanceActionEleven();
            break;
        case 0xa:
            this->AdvanceActionTwelve();
            break;
        case 0xb:
            this->FinishCommandEleven();
            break;
        case 0xd:
            this->AdvanceActionThree();
            break;
        case 0xe:
            this->SelectActionFour();
            break;
        case 0xf:
            this->SelectActionNineteen();
            break;
        case 0x11:
            this->SelectActionByFlag();
            break;
    }
}

void MonsterState::ClearBehaviorFlag()
{
    FUNCTION_MARKER(0x00004660, "G3L_65");
    this->flags &= 0xfeffffff;
}

MonsterModel *MonsterState::ApplyTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004678, "G3L_65");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x28;
    if ((sint8)this->command == 0x11 && this->action - (uint32)0x16 < 2)
    {
        slot.RunMonsterSequence(model, frame);
        model = model->next_model;
        if (!model)
            abort();
        this->cur_model = model;
        this->command_timer = 0;
        this->transition_timer = 0;
        this->action_count = 0;
        this->transition_count = 0;
    }
    uint32 flags = this->flags;
    this->displacement_scale = 100;
    this->phase_scale = 100;
    this->motion_timer = 0;
    this->flags = flags & 0xff3f7fff;
    actor.event_flags = actor.event_flags & 0xf7ffffff;
    sint32 mode = (sint8)this->action;
    if (mode == 0xc)
    {
        MonsterActionTwelveHook();
        mode = (sint8)this->action;
    }
    if (mode == 0x14)
    {
        (void)this->selection;
        MonsterSelectionHook();
        this->selection = 0xff;
        slot.RunMonsterProperty("whendie_", frame);
        actor.flags = actor.flags & 0xfffffbff;
        this->flags |= 0x8000000;
    }
    sint32 kind;
    if ((model->Attributes().flags & 2) != 0)
    {
        mode = (sint8)this->action;
        if (mode == 2)
        {
            slot.EnterReducedMonsterList();
            kind = (sint8)this->command;
        }
        else
        {
            kind = (sint8)this->command;
            if (kind == 0xd && mode == 3)
            {
                slot.EnterPrimaryMonsterList();
                kind = (sint8)this->command;
            }
        }
    }
    else
        kind = (sint8)this->command;
    if (kind == 0x11)
        this->flags &= 0xffefffff;
    kind = (sint8)this->command;
    if (kind == 6)
        this->flags &= 0xfffff7ff;
    else if (kind == 7)
        this->flags |= 0x800;
    if ((sint8)this->action == 0x20)
    {
        kind = (sint8)this->command;
        if (kind == 1)
        {
            uint32 minimum = cfg.MinimumMovementLimit();
            uint32 result = this->SetRandomTargetAroundHome(snapshot.home.component, minimum);
            this->turn_result = (uint8)(result);
        }
        else if (kind == 2)
        {
            uint32 minimum = cfg.MinimumMovementLimit();
            this->SetTargetBeyondHome(actor.pose.pos.component, snapshot.home.component, minimum);
        }
        else if (kind == 0xb)
            this->UpdatePath(snapshot, model);
    }
    flags = this->flags;
    if ((flags & 0x200000) != 0)
    {
        uint32 count = this->transition_count;
        this->flags = flags & 0xfffffffb;
        if (count != 0xff)
            this->transition_count = (uint8)(count + 1);
        slot.RunMonsterProperty("whenhit_", frame);
        if ((sint8)this->action == 0x1c)
            this->action_delay = 8;
    }
    if ((sint8)this->command == 0xa && (sint8)this->action == 0xc)
        slot.RunMonsterProperty("whenhit_", frame);
    if (this->command >= 3)
        this->flags &= 0xffffffbf;
    if ((sint8)this->command == 1 && (sint8)this->action == 0xd)
        this->command_step = (uint8)(this->command_step + 1);
    if (MonsterAnimation::FindTrigger(0, this->animation) != 0)
    {
        actor.event_flags = actor.event_flags | 0x8000000;
        uint32 count = this->action_count;
        if (count != 0xff)
            this->action_count = (uint8)(count + 1);
    }
    MonsterAnimation::FindTrigger(1, this->animation);
    this->motion_timer = 0;
    if ((sint8)this->command == 0xb)
    {
        mode = (sint8)this->action;
        if (mode != 0xe)
        {
            if (mode == 0x20)
                slot.EnterReducedMonsterList();
            else if (mode == 0x12)
                slot.EnterPrimaryMonsterList();
        }
        if ((sint8)this->command == 0xb)
            this->transition_timer = 0;
    }
    return model;
}

void MonsterState::SelectPursuitCommand(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004a9c, "G3L_65");
    const MonsterGroupInput input = {snapshot.distances[1], (sint16)snapshot.distances[5], snapshot.angles[0]};
    sint32 sel = (sint8)this->command;
    uint32 flags;
    sint32 selection;
    if (sel != 0x11 && this->CheckAlternate(snapshot, *model) != 0)
    {
        sel = 0x11;
        goto CommitSelection;
    }
    flags = this->flags;
    if ((flags & 0x200002) == 2)
    {
        this->action = 0x1c;
        (void)this->selection;
        MonsterSelectionHook();
        sel = 10;
        this->selection = 0xff;
        goto CommitSelection;
    }
    if ((flags & 4) != 0)
    {
        if ((model->Attributes().flags & 0x100) == 0 && (flags & 0x200000) == 0)
        {
            sel = 9;
            this->action = 0x1c;
            goto CommitSelection;
        }
    }
    selection = (sint8)(this->command - 4);
    switch (selection)
    {
        case 0:
            if (this->ShouldWake(snapshot, cfg, model, 100) != 0)
                goto WakeSelection;
            if ((sint8)this->action != 0x1c)
                goto MarkChange;
            sel = 0xc;
            goto StoreTransition;
        case 1:
            if (this->CheckWake(snapshot, cfg, model) == 0)
            {
                sel = 4;
                break;
            }
            if (this->watch_frames >= 0x3d)
            {
                sel = 4;
                break;
            }
            if ((sint8)this->action == 0x1c)
                goto DefaultSelection;
            {
                uint32 health = (uint32)this->health;
                if (this->CheckSpecial(snapshot, model, health) != 0)
                {
                    sel = (sint32)MonsterSelectCommandEleven();
                    break;
                }
                uint32 candidate = model->SelectPursuitCommand();
                if (this->FindGroup(0, input, model, 0, candidate) != 0)
                    sel = (sint32)candidate;
            }
            break;
        case 2:
        case 3:
            if (this->CheckWake(snapshot, cfg, model) == 0)
            {
                sel = model->Attributes().mode == 1 ? 0xc : 4;
                break;
            }
            if ((this->flags & 8) != 0)
            {
                sel = 5;
                break;
            }
            {
                uint32 health = (uint32)this->health;
                uint32 change = selection == 2 ? this->CheckRetreat(snapshot, model, health) : this->CheckAdvance(snapshot, model, health);
                if (change != 0)
                {
                    sel = selection == 2 ? 7 : 6;
                    break;
                }
                health = (uint32)this->health;
                if (this->CheckSpecial(snapshot, model, health) != 0)
                {
                    sel = (sint32)MonsterSelectCommandEleven();
                    break;
                }
                uint32 previous = (uint32)(sint8)this->command;
                if (this->FindGroup(&this->trigger_grp, input, model, 0, previous) != 0)
                    sel = 8;
            }
            break;
        case 4:
            if ((sint8)this->action == 0x1c)
            {
                sel = (sint8)this->prev_command;
                goto StoreTransition;
            }
            uint8 grp_idx;
            if (this->FindGroup(&grp_idx, input, model, 0, (uint32)(sint8)this->command) != 0)
            {
                uint32 index = (uint32)(sint8)grp_idx;
                const MonsterAnimationGroups &grps = model->grps;
                uint32 previous = (uint32)(sint8)this->trigger_grp;
                sint32 priority = grps.Require(index).condition->priority;
                sint32 old_priority = grps.Require(previous).condition->priority;
                if (old_priority < priority)
                    this->command_changed = 1;
            }
            break;
        case 5:
        {
            sint32 previous = (sint8)this->prev_command;
            if (previous == 6)
                sel = 6;
            else if (previous == 7)
                sel = 7;
            else
                goto DefaultSelection;
        }
        break;
        case 6:
            sel = 10;
            break;
        case 7:
            if ((sint8)this->action == 0x1c)
                goto DefaultSelection;
            goto MarkChange;
        case 8:
            if (this->ShouldWake(snapshot, cfg, model, 100) != 0)
                goto WakeSelection;
            if ((this->flags & 8) != 0)
            {
                sel = 4;
                break;
            }
            {
                uint32 distance = snapshot.distances[0];
                sint32 minimum = (sint32)cfg.MinimumMovementLimit();
                if (minimum > 400)
                {
                    minimum = (sint32)cfg.MinimumMovementLimit();
                    if ((sint32)distance < minimum)
                        sel = 0x10;
                }
                else if (distance < 400)
                    sel = 0x10;
            }
            break;
        case 9:
            if ((sint8)this->action == 0x1c)
                goto WakeSelection;
            goto MarkChange;
        case 0xd:
            goto DefaultSelection;
    }
    goto CommitSelection;
WakeSelection:
{
    if (model->Attributes().mode != 1 && this->AcceptTerrain() == 0)
    {
        sel = 5;
        goto CommitSelection;
    }
}
DefaultSelection:
    sel = (sint32)model->SelectPursuitCommand();
CommitSelection:
    if ((sint8)this->action != 0x1c)
        goto MarkChange;
StoreTransition:
{
    uint32 previous = this->command;
    this->command = (uint8)((uint32)sel);
    this->action = 0x1b;
    this->command_changed = 0;
    this->prev_command = (uint8)(previous);
}
    return;
MarkChange:
    if (sel != (sint8)this->command)
        this->command_changed = 1;
}

void MonsterState::ResetAction()
{
    FUNCTION_MARKER(0x00004fec, "G3L_65");
    this->flags &= 0xfffffff7;
    this->action = 0x1c;
}

void MonsterState::SelectVectorAction(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00005008, "G3L_65");
    uint32 kind = (uint32)(sint8)this->command;
    uint32 previous = (uint32)(sint8)this->prev_command;
    uint32 mode = (uint32)(sint8)this->vector_status;
    uint32 distance = model->SelectDistance(kind, previous, mode);
    const MonsterBearing bearing = this->SelectBearing(snapshot);
    uint32 angle = (uint32)bearing.angle;
    uint32 target_distance = bearing.distance;
    uint32 old_command = (uint32)(sint8)this->action;
    uint32 next = model->SelectMovementCommand(angle, target_distance, distance & 0xffff, old_command);
    uint32 changed = this->command_changed;
    this->action = (uint8)(next);
    if (changed != 0)
        this->action = 0x1c;
}

void MonsterState::StartActionTwo()
{
    FUNCTION_MARKER(0x0000509c, "G3L_65");
    this->action = 2;
}

void MonsterState::SelectActionFour()
{
    FUNCTION_MARKER(0x000050a8, "G3L_65");
    this->action = (uint8)((sint8)this->action == 0x1b ? 4 : 0x1c);
}

void MonsterState::SelectActionNineteen()
{
    FUNCTION_MARKER(0x000050cc, "G3L_65");
    this->action = (uint8)((sint8)this->action == 0x1b ? 0x13 : 0x1c);
}

void MonsterState::AdvanceActionTwelve()
{
    FUNCTION_MARKER(0x000050f0, "G3L_65");
    sint32 mode = (sint8)this->action;
    if (mode == 0xc)
        this->action = 0x14;
    else if (mode == 0x1b)
    {
        this->flags |= 0x200000;
        this->action = 0xc;
    }
}

void MonsterState::AdvanceActionEleven()
{
    FUNCTION_MARKER(0x0000514c, "G3L_65");
    sint32 mode = (sint8)this->action;
    if (mode == 0x1b)
    {
        this->flags |= 0x200000;
        this->action = 0xb;
    }
    else if (mode == 0xb)
        this->action = (uint8)((this->flags & 4) != 0 ? 0x1b : 0x1d);
    else if (mode == 0x1d)
    {
        this->flags &= 0xffdfffff;
        this->action = 0x1c;
    }
}

void MonsterState::SelectActionByFlag()
{
    FUNCTION_MARKER(0x000051e4, "G3L_65");
    sint32 mode = (sint8)this->action;
    if (mode == 0x16 || mode == 0x17)
        this->action = 0x1c;
    else if (mode == 0x1b)
        this->action = (uint8)((this->flags & 0x800) != 0 ? 0x17 : 0x16);
}

void MonsterState::AdvanceActionThree()
{
    FUNCTION_MARKER(0x0000524c, "G3L_65");
    sint32 mode = (sint8)this->action;
    if (mode == 0x1b)
        this->action = 3;
    else if (mode == 3)
        this->action = 0x1c;
}

void MonsterState::FinishCommandTwo()
{
    FUNCTION_MARKER(0x000054b4, "G3L_65");
    this->action = 0x1c;
}

void MonsterState::FinishCommandEleven()
{
    FUNCTION_MARKER(0x000054c0, "G3L_65");
    this->action = 0x1c;
}

void MonsterState::AdvanceTriggerAction(MonsterModel *model)
{
    FUNCTION_MARKER(0x000054cc, "G3L_65");
    sint32 kind = (sint8)this->action;
    if (kind == 0x1b)
    {
        this->action = 0x15;
        uint32 index = (uint32)(sint8)this->trigger_grp;
        this->trigger_idx = 0;
        const MonsterAnimationGroups &grps = model->grps;
        const MonsterAnimationGroup &grp = grps.Require(index);
        if (grp.condition->kind == 2 && (grp.required_flags & 2) != 0)
            this->flags |= 0x200000;
        return;
    }
    if (kind == 0x15)
    {
        if (this->command_changed != 0)
        {
            const MonsterAnimation *animation = this->animation;
            if ((MonsterAnimation::Checked(animation).flags & 1) != 0)
            {
                this->action = 0x1d;
                return;
            }
        }
        uint32 next = (uint32)((sint8)this->trigger_idx + 1);
        uint32 index = (uint32)(sint8)this->trigger_grp;
        uint32 count = model->GroupClipCount(index);
        const MonsterAnimation *animation = this->animation;
        uint32 trigger = MonsterAnimation::FindTrigger(2, animation);
        if (trigger != 0)
        {
            const MonsterRepeatEvent &loop = MonsterRepeatEvent::FromLevel(trigger);
            sint32 condition = loop.condition;
            bool repeat = condition == 0;
            if (!repeat && condition == 1)
                repeat = (this->flags & 0x8000) != 0;
            if (repeat)
                next = (uint32)loop.index;
        }
        this->trigger_idx = (uint8)(next);
        if ((sint8)next >= (sint32)count)
            this->action = 0x1d;
        return;
    }
    if (kind != 0x1d)
        return;
    uint32 index = (uint32)(sint8)this->trigger_grp;
    const MonsterAnimationGroups &grps = model->grps;
    const MonsterAnimationGroup &grp = grps.Require(index);
    if (grp.condition->kind == 2 && (grp.required_flags & 1) != 0)
        this->flags &= 0xfffffbff;
    uint32 flags = this->flags;
    this->flags = flags & 0xffdfffff;
    this->action = 0x1c;
}

static uint32 MonsterAngleBand(uint32 angle)
{
    FUNCTION_MARKER(0x000056d4, "G3L_65");
    sint32 mag = (sint16)angle;
    if (mag < 0)
        mag = -mag;
    mag = (sint16)mag;
    if (mag < 0x200)
        return 0xfffffff6;
    return mag < 0x600 ? 0 : 10;
}

uint32 MonsterState::SelectAlternate(const MonsterPerception &snapshot, const MonsterDecisionWeights &weights, uint32 difference, uint32 counter)
{
    FUNCTION_MARKER(0x00005718, "G3L_65");
    sint32 base = weights.base;
    uint32 angle = (uint32)snapshot.angles[5];
    sint32 band = (sint16)MonsterAngleBand(angle);
    sint32 band_factor = weights.angle_band;
    uint32 score = (uint32)base + (uint32)(band * band_factor);
    sint32 counter_factor = weights.timer;
    score += counter * (uint32)counter_factor;
    sint32 health_factor = weights.health_loss;
    score += (uint32)((sint16)difference * health_factor);
    sint32 random = (sint32)game_random.Next();
    sint32 random_factor = weights.random;
    uint32 random_score = (uint32)((random % 20 - 10) * random_factor);
    uint32 distance = snapshot.distances[1];
    sint32 distance_factor = weights.distance;
    sint32 distance_score = (sint32)(distance * (uint32)distance_factor);
    sint32 offset = (sint16)snapshot.distances[5];
    sint32 offset_factor = weights.height;
    if (offset < 0)
        offset = -offset;
    sint32 offset_score = offset * offset_factor;
    uint32 first_count = this->transition_count;
    sint32 first_factor = weights.transitions;
    uint32 first_score = first_count * (uint32)first_factor;
    uint32 second_count = this->action_count;
    sint32 second_factor = weights.actions;
    score += random_score;
    score += (uint32)(distance_score >> 8);
    score += (uint32)(offset_score >> 8);
    score += first_score;
    return score + second_count * (uint32)second_factor;
}

uint32 MonsterState::CheckAdvance(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x00005870, "G3L_65");
    uint32 base = model->Attributes().health;
    const MonsterMovement *settings = model->movement;
    uint32 difference = base - health;
    if (settings == 0)
        return 1;
    uint32 narrowed = (uint32)(sint16)difference;
    uint32 result = this->SelectAlternate(snapshot, settings->advance, narrowed, this->command_timer);
    if ((sint32)result < 0)
        return 0;
    settings = model->movement;
    MonsterDecisionWeights opposite = settings->retreat;
    opposite.timer = 0;
    opposite.random = 0;
    opposite.transitions = 0;
    opposite.actions = 0;
    result = this->SelectAlternate(snapshot, opposite, narrowed, this->command_timer);
    return result >> 31;
}

uint32 MonsterState::CheckRetreat(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x00005994, "G3L_65");
    uint32 base = model->Attributes().health;
    const MonsterMovement *settings = model->movement;
    uint32 difference = base - health;
    if (settings == 0)
        return 0;
    uint32 narrowed = (uint32)(sint16)difference;
    uint32 result = this->SelectAlternate(snapshot, settings->retreat, narrowed, this->command_timer);
    if ((sint32)result < 0)
        return 0;
    settings = model->movement;
    MonsterDecisionWeights opposite = settings->advance;
    opposite.timer = 0;
    opposite.random = 0;
    opposite.transitions = 0;
    opposite.actions = 0;
    result = this->SelectAlternate(snapshot, opposite, narrowed, this->command_timer);
    return result >> 31;
}

uint32 MonsterState::CheckSpecial(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x00005ab0, "G3L_65");
    uint32 base = model->Attributes().health;
    const MonsterManeuver *settings = model->maneuver;
    uint32 difference = base - health;
    if (settings == 0)
        return 0;
    uint32 result = this->SelectAlternate(snapshot, settings->weights, (uint32)(sint16)difference, this->transition_timer);
    return ~result >> 31;
}

uint32 MonsterState::CheckAlternate(const MonsterPerception &snapshot, const MonsterModel &model)
{
    FUNCTION_MARKER(0x00005b0c, "G3L_65");
    uint32 base = model.Attributes().health;
    uint32 health = (uint16)this->health;
    uint32 difference = base - health;
    const MonsterAlternate *alternate = model.alternate;
    if (alternate == 0)
        return 0;
    if ((this->flags & 0x100000) != 0)
        return 1;
    const MonsterDecisionWeights *table = model.alternate_weights;
    if (table == 0)
        return 0;
    uint32 counter = this->command_timer;
    sint32 result = (sint32)this->SelectAlternate(snapshot, *table, (uint32)(sint16)difference, counter);
    return result < 0 ? 0 : 1;
}

uint32 MonsterState::AcceptTerrain()
{
    FUNCTION_MARKER(0x00005ba4, "G3L_65");
    this->flags;
    return MonsterAcceptTerrain() & 0xff;
}

uint32 MonsterState::ShouldWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 percent)
{
    FUNCTION_MARKER(0x00005bd0, "G3L_65");
    uint32 range = cfg.limits.wake_range;
    sint32 product = (sint32)(range * percent);
    sint32 threshold = product / 100;
    if ((this->flags & 6) != 0)
        return 1;
    if (this->CheckWake(snapshot, cfg, model) == 0)
        return 0;
    uint32 flag_bits = this->flags;
    if ((flag_bits & 0x40) != 0)
        return 1;
    if ((flag_bits & 0x1000000) != 0)
    {
        if ((model->Attributes().flags & 2) == 0)
            return 1;
    }
    if ((sint8)this->mode == 0 && (sint8)this->command == 0xf)
        return 0;
    if (this->CheckWake(snapshot, cfg, model) == 0)
        return 0;
    if ((sint32)snapshot.distances[1] >= threshold)
        return 0;
    return this->watch_frames < 0x3d ? 1 : 0;
}

uint32 MonsterState::CheckWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00005d20, "G3L_65");
    sint32 limit = cfg.limits.home_limit;
    uint32 distance = snapshot.distances[4];
    if (limit < (sint32)distance)
        return 0;
    uint32 flags = this->flags;
    if ((flags & 0x1000) == 0)
        return 1;
    if (model->Attributes().mode == 1)
        return 1;
    if ((flags & 0x40000) != 0)
        return 1;
    const MovementBounds *box = (const MovementBounds *)cfg.LookupProperty("usebox__");
    if (!box)
        abort();
    sint32 coord = snapshot.player.xyz.x;
    sint32 maximum = box->upper.xyz.x;
    if (maximum < coord)
        return 0;
    if (coord < box->lower.xyz.x)
        return 0;
    coord = snapshot.player.xyz.y;
    maximum = box->upper.xyz.y;
    if (maximum < coord)
        return 0;
    if (coord < box->lower.xyz.y)
        return 0;
    maximum = box->upper.xyz.z;
    coord = snapshot.player.xyz.z;
    if (maximum + 0x280 < coord)
        return 0;
    if (coord < box->lower.xyz.z - 0x280)
        return 0;
    return 1;
}

uint32 MonsterConfiguration::MinimumMovementLimit() const
{
    FUNCTION_MARKER(0x00005e34, "G3L_65");
    const MonsterLimits &ranges = this->limits;
    return (uint32)(ranges.home_limit < ranges.movement_limit ? ranges.home_limit : ranges.movement_limit);
}

static uint32 MonsterIsPositiveHalfword(uint32 value)
{
    FUNCTION_MARKER(0x000062fc, "G3L_65");
    return (sint32)(value << 16) > 0 ? 1 : 0;
}

uint32 MonsterModel::CheckDisplacement(uint32 distance) const
{
    FUNCTION_MARKER(0x00006308, "G3L_65");
    MonsterMotionSample motion;
    this->LookupMotion(6, 0, 0, motion);
    uint32 length = EstimateVectorLength(motion.translation);
    sint32 threshold = (sint32)(0 - length - 100);
    return (sint16)distance < threshold ? 1 : 0;
}

uint32 MonsterModel::SelectMovementCommand(uint32 angle, uint32 distance, uint32 threshold, uint32 previous) const
{
    FUNCTION_MARKER(0x0000635c, "G3L_65");
    uint32 difference = distance - threshold;
    uint32 command = this->SelectTurn(5, (uint32)(sint16)angle) & 0xff;
    if (command == 5)
    {
        uint32 narrowed = (uint32)(sint16)difference;
        if (MonsterIsPositiveHalfword(narrowed) == 0)
        {
            if (this->CheckDisplacement(narrowed) != 0)
                command = 6;
            else
                command = (threshold & 0xffff) == 0 ? 5 : 0;
        }
    }
    if (previous != 5 && previous != 0x18 && command == 5)
    {
        if (this->LookupAnimation(0x18, 0, 0) != 0)
            command = 0x18;
    }
    else if (previous != 0 && previous != 0x19 && command == 0)
    {
        if (this->LookupAnimation(0x19, 0, 0) != 0)
            command = 0x19;
    }
    return (uint32)(sint8)command;
}

void MonsterState::UpdatePath(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00006488, "G3L_65");
    if (!model->maneuver)
        abort();
    uint32 kind = model->maneuver->kind;
    if (kind == 1)
        this->ExtendPath(snapshot, 0);
    else if (kind == 2)
    {
        sint32 random = (sint32)game_random.Next();
        sint32 angle = (random % 2 * 2 - 1) * 0x2aa;
        this->ExtendPath(snapshot, (uint32)(sint16)angle);
    }
    else
    {
        this->SetRandomTargetAroundHome(snapshot.home.component, 4000);
    }
}

uint32 MonsterModel::SelectPursuitCommand() const
{
    FUNCTION_MARKER(0x00006558, "G3L_65");
    const MonsterMovement *resource = this->movement;
    if (resource == 0)
        return 6;
    return resource->pursuit_mode == 1 ? 7 : 6;
}

uint32 MonsterModel::SelectDistance(uint32 kind, uint32 previous, uint32 mode) const
{
    FUNCTION_MARKER(0x00006594, "G3L_65");
    const MonsterMovement *settings = this->movement;
    bool close = kind == 6 || (kind == 8 && previous == 6);
    if (!close && kind != 7 && (kind != 8 || previous != 7))
    {
        if (kind != 5 || mode != 2)
            return 0;
        close = this->SelectPursuitCommand() == 6;
    }
    if (close)
        return settings == 0 ? 200 : settings->close_distance;
    return settings == 0 ? 1200 : settings->far_distance;
}

uint32 MonsterModel::CanTurn(uint32 kind, uint32 angle) const
{
    FUNCTION_MARKER(0x00006d20, "G3L_65");
    const MonsterAnimation *animation = this->LookupAnimation(kind, 0, 0);
    if (animation == 0)
        return 0;
    MonsterMotionSample motion;
    animation->TotalMotion(motion);
    sint32 target = (sint16)angle;
    sint32 step = (sint16)motion.rotation[2];
    sint32 mag = target < 0 ? -target : target;
    sint32 step_mag = step < 0 ? -step : step;
    if (step_mag >= mag)
        return 0;
    return (target < 0) == (step < 0) ? 1 : 0;
}

uint32 MonsterModel::SelectTurn(uint32 kind, uint32 angle) const
{
    FUNCTION_MARKER(0x00006dd4, "G3L_65");
    uint32 turn_kind0;
    uint32 turn_kind1;
    if (kind == 5)
    {
        turn_kind0 = 7;
        turn_kind1 = 8;
    }
    else if (kind == 1)
    {
        turn_kind0 = 9;
        turn_kind1 = 10;
    }
    else if (kind == 0xf)
    {
        turn_kind0 = 0x10;
        turn_kind1 = 0x11;
    }
    else
        return kind & 0xff;
    uint32 narrowed_angle = (uint32)(sint16)angle;
    if (this->CanTurn(turn_kind0, narrowed_angle) != 0)
        return turn_kind0 & 0xff;
    if (this->CanTurn(turn_kind1, narrowed_angle) != 0)
        return turn_kind1 & 0xff;
    return kind & 0xff;
}

void MonsterState::SetTargetBeyondHome(const sint16 (&origin)[3], const sint16 (&home)[3], uint32 minimum)
{
    FUNCTION_MARKER(0x00006e98, "G3L_65");
    uint16 direction[3];
    uint16 scaled[3];
    uint32 x = (uint16)home[0];
    uint32 ox = (uint16)origin[0];
    direction[0] = (uint16)(x - ox);
    uint32 y = (uint16)home[1];
    uint32 oy = (uint16)origin[1];
    direction[1] = (uint16)(y - oy);
    uint32 oz = (uint16)origin[2];
    uint32 z = (uint16)home[2];
    direction[2] = (uint16)(z - oz);
    ScaleVectorToLength(scaled, (uint32)(sint16)minimum, direction[0], direction[1], direction[2]);
    x = (uint16)home[0];
    uint32 delta = scaled[0];
    this->target.xyz.x = (sint16)(x + delta);
    y = (uint16)home[1];
    delta = scaled[1];
    this->target.xyz.y = (sint16)(y + delta);
    z = (uint16)home[2];
    delta = scaled[2];
    this->target.xyz.z = (sint16)(z + delta);
}

uint32 MonsterState::SetRandomTargetAroundHome(const sint16 (&home)[3], uint32 minimum)
{
    FUNCTION_MARKER(0x00006f44, "G3L_65");
    uint32 distance = (sint32)minimum < 301 ? 0 : minimum - 300;
    sint32 random = (sint32)game_random.Next();
    sint32 angle = random % 4096;
    uint16 displacement[3];
    displacement[0] = 0;
    displacement[1] = 0;
    displacement[2] = 0;
    displacement[0] = (uint16)distance;
    RotateVectorXY(displacement, (uint32)(sint16)angle);
    uint32 position = (uint16)home[0];
    uint32 delta = displacement[0];
    this->target.xyz.x = (sint16)(position + delta);
    position = (uint16)home[1];
    delta = displacement[1];
    this->target.xyz.y = (sint16)(position + delta);
    position = (uint16)home[2];
    delta = displacement[2];
    this->target.xyz.z = (sint16)(position + delta);
    return 0;
}

uint32 MonsterGroupRange::MatchBounds(const MonsterGroupInput &input) const
{
    FUNCTION_MARKER(0x0000730c, "G3L_65");
    if ((sint32)input.distance < this->minimum_distance || (sint32)input.distance > this->maximum_distance)
        return 0;
    if (input.angle < this->minimum_angle * 11 || input.angle > this->maximum_angle * 11)
        return 0;
    return input.height >= this->minimum_height && input.height <= this->maximum_height ? 1 : 0;
}

uint32 MonsterState::MatchFlags(uint16 flag_bits) const
{
    FUNCTION_MARKER(0x000073b8, "G3L_65");
    if ((flag_bits & 1) != 0 && (this->flags & 0x400) != 0)
        return 1;
    if ((flag_bits & 2) == 0)
        return 0;
    return (this->flags & 4) != 0 ? 1 : 0;
}

uint32 MonsterState::MatchGroup(const MonsterAnimationGroup &grp, const MonsterGroupInput &input, uint32 mask, uint32 previous) const
{
    FUNCTION_MARKER(0x00007414, "G3L_65");
    if (!grp.condition)
        return 0;
    const MonsterGroupCondition &condition = *grp.condition;
    if ((mask & 1) != 0 && (condition.flags & 1) == 0)
        return 0;
    if ((mask & 8) != 0 && (condition.flags & 8) == 0)
        return 0;
    if (previous == 6 && (condition.flags & 2) != 0)
        return 0;
    if (previous == 7 && (condition.flags & 2) == 0)
        return 0;
    if ((condition.flags & 4) != 0 && (this->flags & 0x80000) == 0)
        return 0;
    if (condition.kind == 0)
        return grp.range->MatchBounds(input);
    if (condition.kind == 2)
        return this->MatchFlags(grp.required_flags);
    return 0;
}

uint32 MonsterState::FindGroup(uint8 *output, const MonsterGroupInput &input, MonsterModel *model, uint32 mask, uint32 previous) const
{
    FUNCTION_MARKER(0x0000751c, "G3L_65");
    const MonsterAnimationGroups &grps = model->grps;
    for (uint32 index = 0; index < grps.count && index < 10; ++index)
    {
        if (this->MatchGroup(grps.entries[index], input, mask, previous) != 0)
        {
            if (output)
                *output = (uint8)index;
            return 1;
        }
    }
    return 0;
}

uint32 MonsterModel::GroupClipCount(uint32 index) const
{
    FUNCTION_MARKER(0x00007618, "G3L_65");
    const MonsterAnimationGroups &clip_grps = this->grps;
    const MonsterAnimationGroup *grp = clip_grps.At(index);
    return grp ? grp->count : 0;
}

uint32 MonsterAnimation::FindTrigger(uint32 kind, const MonsterAnimation *animation)
{
    FUNCTION_MARKER(0x00007670, "G3L_65");
    if (animation == 0)
        return 0;
    uint32 trigger = animation->triggers;
    for (uint32 index = 0; trigger != 0 && index < 20; ++index)
    {
        if ((uint32)MonsterFrameEvent::FromLevel(trigger).kind == kind)
            return trigger;
        trigger = MonsterFrameEvent::FromLevel(trigger).next;
    }
    return 0;
}

void MonsterState::SpawnTrigger(uint32 trigger, ObjectSlot &owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000076c4, "G3L_65");
    uint32 frame = guest_stack - 0x38;
    const MonsterSpawnEvent &spawn = MonsterSpawnEvent::FromLevel(trigger);
    sint32 count = spawn.count;
    if (count <= 0)
        count = 1;
    uint32 resource = level_res.FindByOptionalName(trigger + 0x10);
    if (resource == 0)
        return;
    for (sint32 index = 0; index < count; ++index)
    {
        ObjectSlot *child = ObjectPool::SpawnResourceObject(&owner, resource, frame);
        if (child != 0)
        {
            uint32 heading = (uint16)owner.state.render.pose.angles.euler.z;
            uint16 delta[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                delta[axis] = (uint16)((uint16)spawn.offset.component[axis]);
            }
            RotateVectorXY(delta, (uint32)(sint16)(heading - 0x400));
            ObjectRenderState &actor = child->state.render;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 position = (uint16)actor.pose.pos.component[axis];
                actor.pose.pos.component[axis] = (sint16)(position + delta[axis]);
            }
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                actor.initial_pos.component[axis] = actor.pose.pos.component[axis];
            }
        }
    }
    uint32 counter = this->action_count;
    if (counter != 0xff)
        this->action_count = (uint8)(counter + 1);
}

void PlayerLifecycle::ApplyMonsterFlag(uint32 trigger)
{
    FUNCTION_MARKER(0x00007808, "G3L_65");
    sint32 enabled = (sint16)MonsterFlagEvent::FromLevel(trigger).flags;
    ObjectSlot *player = &this->default_slot;
    uint32 flags = player->state.render.flags;
    player->state.behavior.player.mode = enabled != 0 ? 7 : 0;
    player->state.render.flags = enabled != 0 ? flags | 0x800 : flags & 0xfffff7ff;
}

void PlayerLifecycle::TakeMonsterHit(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007858, "G3L_65");
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = &this->default_slot;
    this->asset.runtime.jump.damage_timer = (sint16)(0);
    player->state.behavior.player.action = player->state.behavior.player.action & 0x39bfffff;
    DamagePacket packet;
    packet.InitializeMonsterHit();
    player = &this->default_slot;
    packet.kind = 3;
    ObjectEventHandler target = player->state.render.event_handler;
    if (!target.Empty())
        target.Invoke(player, &game_progress, 8, packet, frame);
}

void MonsterState::ApplyTriggerFlags(uint32 trigger)
{
    FUNCTION_MARKER(0x000078cc, "G3L_65");
    uint32 flag_bits = MonsterFlagEvent::FromLevel(trigger).flags;
    uint32 mask;
    if ((flag_bits & 2) != 0)
        mask = 0x800000;
    else if ((flag_bits & 1) != 0)
        mask = 0x400000;
    else if ((flag_bits & 4) != 0)
        mask = 0x100000;
    else
        return;
    this->flags = this->flags | mask;
}

void ObjectSlot::TriggerMonsterProperty(uint32 trigger, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007920, "G3L_65");
    uint32 frame = guest_stack - 0x18;
    this->RunMonsterProperty(MonsterPropertyEvent::FromLevel(trigger).name, frame);
}

uint32 MonsterAnimation::CrossedFrame(uint32 previous, uint32 current, uint32 trigger_time) const
{
    FUNCTION_MARKER(0x00007948, "G3L_65");
    sint32 before = (sint16)previous;
    sint32 after = (sint16)current;
    sint32 start = this->first_frame * 40;
    sint32 end = this->last_frame * 40;
    sint32 time = (sint16)trigger_time;
    if (before < after && time <= after)
    {
        if (before < time)
            return 1;
        if ((sint16)start == time && before == (sint16)start)
            return 1;
        if (time < (sint16)start)
            return 1;
    }
    if (after >= before || time < after)
        return 0;
    if (time == (sint16)end)
        return before >= time ? 1 : 0;
    return time < before ? 1 : 0;
}

void ObjectSlot::TriggerMonsterFrame(uint32 previous, uint32 current, uint32 trigger, const MonsterAnimation &clip, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007a3c, "G3L_65");
    uint32 frame = guest_stack - 0x20;
    const MonsterFrameEvent &event = MonsterFrameEvent::FromLevel(trigger);
    sint32 trigger_frame = event.frame;
    uint32 time = (uint32)(sint16)(trigger_frame * 40);
    if (clip.CrossedFrame((uint32)(sint16)previous, (uint32)(sint16)current, time) == 0)
        return;
    sint32 kind = event.kind;
    switch (kind)
    {
        case 1:
        {
            ObjectSlot &owner = *this;
            owner.state.behavior.monster.SpawnTrigger(trigger, owner, frame);
            break;
        }
        case 3:
            player_lifecycle.ApplyMonsterFlag(trigger);
            break;
        case 4:
            player_lifecycle.TakeMonsterHit(frame);
            break;
        case 5:
            this->state.behavior.monster.ApplyTriggerFlags(trigger);
            break;
        case 6:
            this->TriggerMonsterProperty(trigger, frame);
            break;
    }
}

void ObjectSlot::TriggerMonsterFrames(uint32 previous, uint32 current, const MonsterAnimation *clip, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007b2c, "G3L_65");
    uint32 frame = guest_stack - 0x38;
    uint32 trigger = 0;
    uint32 count = 0;
    if (clip != 0)
        trigger = clip->triggers;
    while (trigger != 0 && count < 20)
    {
        this->TriggerMonsterFrame((uint32)(sint16)previous, (uint32)(sint16)current, trigger, *clip, frame);
        trigger = MonsterFrameEvent::FromLevel(trigger).next;
        ++count;
    }
}
