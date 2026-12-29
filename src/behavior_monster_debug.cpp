#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"
#include "level_code_registry.h"

static void DebugMonsterSelectionHook(void)
{
    FUNCTION_MARKER(0x00007e48, "G3L_39");
}

static uint32 DebugMonsterAcceptTerrain(void)
{
    FUNCTION_MARKER(0x00007e7c, "G3L_39");
    return 1;
}

void MstrdbgExtraAnimationDiagnostic(uint32 name)
{
    static const char message[] = "Unrecognized extra animation %s\n";
    const char *label = level_res.DiagnosticName(name);
#ifndef NDEBUG
    fprintf(stdout, message, label);
#endif
    PrintDiagnostic(message, label);
}

uint32 MonsterState::DebugHandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    return DebugDispatchEvent(event_slot, game, message, event_data, frame);
}

void ObjectSlot::DebugInitializeMonster(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000020, "G3L_39");
    uint32 frame = guest_stack - 0x28;
    MonsterState &monster = state.behavior.monster;
    uint32 flags = monster.flags;
    ObjectRenderState &actor = state.render;
    MonsterModel *model = monster.cur_model;
    monster.flags = flags & 0xfffffffe;
    if (DebugValidateMonster() == 0)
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
        model->DebugInitializeChain(actor.resource);
    uint32 minimum = cfg.DebugMinimumMovementLimit();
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
    monster.packed_pos.DebugCapture(actor.pose.pos.component);
    ObjectSlot *player = &player_lifecycle.default_slot;
    monster.last_attack = player->state.behavior.player.attack_count - 1;
    if ((actor.flags & 2) != 0)
    {
        monster.command = 15;
        monster.action = 0x1b;
    }
    const uint8 *property = cfg.DebugLookupProperty("usebox__");
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x1000 : flags & 0xffffefff;
    property = cfg.DebugLookupProperty("chkledge");
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x20 : flags & 0xffffffdf;
    property = cfg.DebugLookupProperty("boxonly_");
    flags = monster.flags;
    monster.flags = property != 0 ? flags & 0xffffdfdf : flags | 0x2000;
    property = cfg.DebugLookupProperty("noterain");
    render_flags = actor.event_flags;
    actor.event_flags = property != 0 ? render_flags | 0x20 : render_flags & 0xffffffdf;
    flags = monster.flags;
    monster.flags = property != 0 ? flags | 0x4000 : flags & 0xffffbfff;
    player = &player_lifecycle.default_slot;
    monster.DebugUpdateSightFlag(actor.pose.pos.component, player->state.render.pose.pos.component, frame);
    if ((model->Attributes().flags & 2) != 0 && (sint8)monster.command == 0)
        this->DebugEnterReducedMonsterList();
    else
        this->DebugEnterPrimaryMonsterList();
    if ((model->Attributes().flags & 0x40) != 0)
        game_progress.hud.Show(10, (uint32)monster.health);
}

static void DebugMonsterMessageFourHook(void)
{
    FUNCTION_MARKER(0x000003d8, "G3L_39");
}

void ObjectSlot::DebugUpdateMonster(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000003e0, "G3L_39");
    uint32 frame = guest_stack - 0x78;
    MonsterState &monster = state.behavior.monster;
    uint32 is = 0;
    ObjectRenderState &actor = state.render;
    MonsterModel *model = monster.cur_model;
    const MonsterConfiguration cfg = monster.behavior_settings;
    this->DebugUpdateMonsterFloor(model, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.before_motion.component[axis] = actor.pose.pos.component[axis];
    }
    MonsterPerception snapshot;
    const ObjectRenderState &perceived = actor;
    snapshot.CaptureDebugMonsterPose(perceived, player_lifecycle.default_slot.state.render);
    snapshot.SelectDebugMonsterPoint(monster);
    monster.DebugUpdateTarget(perceived, snapshot);
    monster.DebugUpdateMovementWatch(actor.pose.pos.component);
    snapshot.remaining_time = 40;
    while ((sint16)is < 15)
    {
        if ((monster.flags & 0x8000000) != 0)
            break;
        uint32 kind = model->Attributes().mode;
        uint32 prev_time = monster.phase;
        uint32 stepped = monster.DebugApplyStep(snapshot, actor, kind);
        uint32 cur_time = (uint32)(sint16)monster.phase;
        const MonsterAnimation *clip = monster.animation;
        this->DebugTriggerMonsterFrames((uint32)(sint16)prev_time, cur_time, clip, frame);
        if (stepped != 0 || monster.DebugNeedsDecision(snapshot, model, cfg) != 0)
        {
            model = this->DebugApplyMonsterDecision(snapshot, cfg, model, frame);
            monster.ApplyPoseAnimation(actor.pose);
        }
        ++is;
        if (stepped == 0 && snapshot.remaining_time <= 0)
            break;
    }
    uint32 time = monster.phase;
    uint32 desc = actor.resource;
    actor.pose.frame = (sint16)((uint32)((sint16)time / 40) & 0xff);
    if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
        actor.PlayAnimationSounds();
    uint32 stagger = ObjectPool::ForLevel().SightStagger(*this);
    monster.DebugStaggerSightCheck(actor.pose.pos.component, snapshot.player.component, stagger, frame);
    monster.DebugUpdateCounters(snapshot, *this);
    this->DebugFinishMonsterPhysics(model, frame);
    if (monster.after_motion.xyz.z < -30000 && actor.pose.pos.xyz.z > 32000)
    {
        (void)monster.selection;
        DebugMonsterSelectionHook();
        monster.selection = 0xff;
        actor.flags = actor.flags & 0xfffffbff;
        monster.flags |= 0x8000000;
    }
    if ((sint16)is == 15)
        PrintDiagnostic("enemy brain error\n");
    if ((game_progress.system_flags & 1) != 0)
        monster.DebugPrintState(actor.resource, model);
    uint32 flags = monster.flags;
    monster.flags = flags & 0xfffffeff;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        monster.after_motion.component[axis] = actor.pose.pos.component[axis];
    }
    if ((monster.flags & 0x8000000) != 0)
        StartDestruction(0, 0, frame);
}

uint32 ObjectSlot::DebugValidateMonster()
{
    FUNCTION_MARKER(0x0000072c, "G3L_39");
    MonsterState &monster = state.behavior.monster;
    uint32 flags = monster.flags;
    ObjectRenderState &actor = state.render;
    MonsterModel *settings = monster.cur_model;
    if ((flags & 1) != 0)
        return 1;
    static const char *const errors[] = {0, "%s needs a .tun file\n", "%s tune data not in correct format\n", "%s basic tune data not in correct format\n", "%s mode switch tune data not in correct format\n", "%s maneuver tune data not in correct format\n", "%s extra tune file data not in correct format\n"};
    uint32 diagnostic = 0;
    if (settings == 0)
        diagnostic = 1;
    else if (settings->rec->identity != 0x12b9b0a1)
        diagnostic = 2;
    else
    {
        const MonsterAttributes *basic = settings->attributes;
        if (basic != 0 && basic->identity != 0x12b9b0a1)
            diagnostic = 3;
        else
        {
            const MonsterMovement *modes = settings->movement;
            if (modes != 0 && modes->identity != 0x12b9b0a1)
                diagnostic = 4;
            else
            {
                const MonsterManeuver *maneuver = settings->maneuver;
                if (maneuver != 0 && maneuver->identity != 0x12b9b0a1)
                    diagnostic = 5;
                else
                {
                    const MonsterAlternate *extra = settings->alternate;
                    if (extra != 0 && extra->identity != 0x12b9b0a1)
                        diagnostic = 6;
                }
            }
        }
    }
    if (diagnostic != 0)
    {
        uint32 desc = actor.resource;
        uint32 name = level_res.Resource(desc)->name;
        PrintDiagnostic(errors[diagnostic], level_res.DiagnosticName(name));
        return 0;
    }
    const MonsterAttributes *basic = settings->attributes;
    if (basic != 0 && (sint32)basic->mode >= 2)
    {
        PrintDiagnostic("Unknown movement type for walker enemy");
        return 0;
    }
    flags = monster.flags;
    monster.flags = flags | 1;
    return 1;
}

static void DebugMonsterActionTwelveHook(void)
{
    FUNCTION_MARKER(0x000008bc, "G3L_39");
}

void MonsterState::DebugUpdateCounters(const MonsterPerception &snapshot, ObjectSlot &slot)
{
    FUNCTION_MARKER(0x000008c4, "G3L_39");
    uint32 count = this->action_delay;
    this->action_delay = (uint8)(count != 0 ? count - 1 : 0);
    if (this->reduced_timer == 1)
        slot.DebugEnterPrimaryMonsterList();
    count = this->reduced_timer;
    this->reduced_timer = (uint8)(count != 0 ? count - 1 : 0);
    this->UpdateWatch(snapshot.distances[4]);
    count = this->action_timer + 1;
    this->action_timer = (uint8)(count);
    if ((count & 0xff) >= 0x1e)
    {
        uint32 command_ticks = this->command_timer;
        if (command_ticks != 0xff)
            this->command_timer = (uint8)(command_ticks + 1);
        uint32 transition_ticks = this->transition_timer;
        if (transition_ticks != 0xff)
            this->transition_timer = (uint8)(transition_ticks + 1);
        this->action_timer = 0;
    }
    count = this->motion_timer;
    if (count != 0)
        this->motion_timer = (uint8)(count - 1);
}

const uint8 *MonsterConfiguration::DebugLookupProperty(const char *name) const
{
    FUNCTION_MARKER(0x00000aec, "G3L_39");
    bool invalid;
    const uint8 *property = FindProperty(name, invalid);
    if (invalid)
    {
        static const char message[] = "xtrainfo in bad format for enemy\n";
        PrintDiagnostic(message);
#ifndef NDEBUG
        fputs((const char *)message, stdout);
#endif
    }
    return property;
}

void ObjectSlot::DebugRunMonsterSequence(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000d6c, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    if (!model->alternate)
        abort();
    uint32 sequence = model->alternate->sequence;
    if (sequence != 0)
        script_suspension.RunObjectScript(this, sequence + 4, frame);
}

void ObjectSlot::DebugRunMonsterProperty(const char *name, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000da4, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    const MonsterConfiguration &cfg = this->state.behavior.monster.behavior_settings;
    const uint8 *property = cfg.DebugLookupProperty(name);
    if (property != 0)
    {
        uint32 sequence;
        memcpy(&sequence, property, sizeof(sequence));
        script_suspension.RunObjectScript(this, sequence + 4, frame);
    }
}

uint32 MonsterState::DebugNeedsDecision(const MonsterPerception &snapshot, MonsterModel *settings, const MonsterConfiguration &cfg)
{
    FUNCTION_MARKER(0x00000e6c, "G3L_39");
    if ((this->flags & 6) != 0)
    {
        sint32 command = (sint8)this->action;
        if (command != 0xc && command != 0x14)
            return 1;
    }
    if (settings != 0)
    {
        const MonsterAlternate *alternate = settings->alternate;
        if (alternate != 0 && (alternate->flags & 1) != 0)
        {
            if (this->DebugCheckAlternate(snapshot, *settings) != 0)
                return 1;
        }
    }
    if ((this->flags & 0x200000) != 0)
        return 0;
    if ((sint8)this->mode == 0)
    {
        if (this->DebugShouldWake(snapshot, cfg, settings, 0x46) != 0)
            return 1;
    }
    const MonsterGroupInput input = {snapshot.distances[1], (sint16)snapshot.distances[5], snapshot.angles[0]};
    if ((sint8)this->mode != 1)
        return 0;
    uint32 mode = this->command;
    if (mode - 6 < 2)
    {
        uint32 cur_mode = (uint32)(sint8)this->command;
        return this->DebugFindGroup(0, input, settings, 1, cur_mode) != 0 ? 1 : 0;
    }
    if ((sint8)mode != 8)
        return 0;
    sint32 index = (sint8)this->trigger_grp;
    const MonsterAnimationGroups &grps = settings->grps;
    const MonsterAnimationGroup &grp = grps.Require((uint32)index);
    if ((grp.condition->flags & 8) != 0)
        return 0;
    uint32 cur_mode = (uint32)(sint8)this->command;
    return this->DebugFindGroup(0, input, settings, 8, cur_mode) != 0 ? 1 : 0;
}

uint32 ObjectSlot::DebugCheckMonsterRange()
{
    FUNCTION_MARKER(0x00001168, "G3L_39");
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

uint32 ObjectSlot::DebugUpdateMonsterDormancy()
{
    FUNCTION_MARKER(0x000012f8, "G3L_39");
    MonsterState &monster = state.behavior.monster;
    uint32 result = DebugCheckMonsterRange();
    uint32 flags = monster.flags;
    if ((flags & 0x80) != 0)
    {
        if (result != 0)
            goto diagnostic;
        DebugResumeMonster();
        monster.flags &= 0xffffff7f;
    }
    else if (result == 1)
    {
        DebugSuspendMonster();
        monster.flags |= 0x80;
    }
    if ((monster.flags & 0x80) == 0)
        return result;
diagnostic:
    if ((game_progress.system_flags & 1) != 0)
    {
        uint32 desc = state.render.resource;
        PrintDiagnostic("  ----- %s - hibernating\n", level_res.DiagnosticName(level_res.Resource(desc)->name));
    }
    return result;
}

uint32 MonsterWatchPosition::DebugCapture(const sint16 *position)
{
    FUNCTION_MARKER(0x000013d4, "G3L_39");
    uint32 x = (uint16)position[0];
    cell_x = (uint8)(x >> 4);
    uint32 y = (uint16)position[1];
    cell_y = (uint8)(y >> 4);
    return y >> 4;
}

uint32 MonsterWatchPosition::DebugDistance(const sint16 *position) const
{
    FUNCTION_MARKER(0x000013f8, "G3L_39");
    MonsterWatchPosition current;
    current.DebugCapture(position);
    uint32 packed_x = cell_x;
    uint32 x = current.cell_x;
    uint32 y = current.cell_y;
    sint32 dx = (sint32)packed_x - (sint32)x;
    uint32 packed_y = cell_y;
    if (dx < 0)
        dx = -dx;
    sint32 dy = (sint32)packed_y - (sint32)y;
    if (dy < 0)
        dy = -dy;
    if (dy < dx)
    {
        sint32 prev_x = dx;
        dx = dy;
        dy = prev_x;
    }
    return (uint32)((dy * 30 + dx * 12) >> 1);
}

void MonsterState::DebugUpdateMovementWatch(const sint16 *position)
{
    FUNCTION_MARKER(0x00001488, "G3L_39");
    uint32 countdown = this->stall_delay;
    if (countdown != 0)
        this->stall_delay = (uint8)(countdown - 1);
    if ((this->flags & 0x10) != 0 && this->stall_delay == 0)
    {
        uint32 stalled = this->stall_count;
        if (stalled < 0xff)
            this->stall_count = (uint8)(stalled + 1);
    }
    uint32 distance = this->packed_pos.DebugDistance(position);
    if ((sint32)distance >= 0xa1)
    {
        this->packed_pos.DebugCapture(position);
        this->stall_count = 0;
    }
    if (this->stall_count >= 0x10)
    {
        uint32 flags = this->flags;
        this->stall_count = 0;
        this->stall_delay = 0x3c;
        this->flags = flags | 8;
    }
    uint32 flags = this->flags;
    this->flags = flags & 0xffffffef;
}

uint32 ObjectSlot::DebugChangeMonsterCategory(uint32 index)
{
    FUNCTION_MARKER(0x0000156c, "G3L_39");
    UnlinkCategory();
    return ObjectPool::ForLevel().LinkCategory(*this, index);
}

uint32 ObjectSlot::DebugMonsterCategory() const
{
    FUNCTION_MARKER(0x000015bc, "G3L_39");
    MonsterModel *model = state.behavior.monster.cur_model;
    uint32 kind = model->Attributes().mode;
    if (kind == 1)
        return 0x4c;
    uint32 flags = state.behavior.monster.flags;
    return (flags & 0x2000) != 0 ? 0x5f : 0x5e;
}

uint32 ObjectSlot::DebugResumeMonster()
{
    FUNCTION_MARKER(0x00001604, "G3L_39");
    uint32 flags = state.behavior.monster.flags;
    if ((flags & 0x4000000) != 0)
        return DebugEnterReducedMonsterList();
    return DebugEnterPrimaryMonsterList();
}

uint32 ObjectSlot::DebugSuspendMonster()
{
    FUNCTION_MARKER(0x00001648, "G3L_39");
    return DebugChangeMonsterCategory(0);
}

uint32 ObjectSlot::DebugEnterPrimaryMonsterList()
{
    FUNCTION_MARKER(0x00001668, "G3L_39");
    uint32 kind = DebugMonsterCategory();
    DebugChangeMonsterCategory(kind);
    uint32 flags = state.behavior.monster.flags;
    flags &= 0xfbffffff;
    state.behavior.monster.flags = flags;
    return flags;
}

uint32 ObjectSlot::DebugEnterReducedMonsterList()
{
    FUNCTION_MARKER(0x000016b8, "G3L_39");
    uint32 kind = DebugMonsterCategory();
    DebugChangeMonsterCategory(kind & 0xffffffb3);
    uint32 flags = state.behavior.monster.flags;
    flags |= 0x4000000;
    state.behavior.monster.flags = flags;
    return flags;
}

uint32 CollisionState::DebugMonsterSightClear(const sint16 *start, const sint16 *end, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00001718, "G3L_39");
    uint32 frame = guest_stack - 0x38;
    uint16 start_point[3];
    uint16 end_point[4];
    uint32 value = (uint16)start[0];
    start_point[0] = (uint16)(value);
    value = (uint16)start[1];
    start_point[1] = (uint16)(value);
    uint32 start_z = (uint16)start[2];
    start_point[2] = (uint16)(start_z);
    value = (uint16)end[0];
    end_point[0] = (uint16)(value);
    value = (uint16)end[1];
    end_point[1] = (uint16)(value);
    uint32 end_z = (uint16)end[2];
    start_point[2] = (uint16)(start_z + 0x190);
    end_point[2] = (uint16)(end_z);
    end_point[2] = (uint16)(end_z + 0x190);
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    return this->TraceTerrain(world, end_point, start_point, 0, 0, 0x1c00be0, frame) == 0 ? 1 : 0;
}

uint32 MonsterState::DebugUpdateSightFlag(const sint16 *start, const sint16 *end, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000017ac, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    uint32 visible = col_state.DebugMonsterSightClear(start, end, frame);
    uint32 flag_bits = this->flags;
    flag_bits = visible != 0 ? flag_bits | 0x80000 : flag_bits & 0xfff7ffff;
    this->flags = flag_bits;
    return flag_bits;
}

void MonsterState::DebugStaggerSightCheck(const sint16 *start, const sint16 *end, uint32 stagger, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000017f8, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    uint32 tick = game_progress.pacing.render_frames & 0xf;
    sint32 remainder = (sint32)stagger % 16;
    if (remainder < 0)
        remainder = -remainder;
    if (tick == (uint32)remainder)
        this->DebugUpdateSightFlag(start, end, frame);
}

void MonsterModel::DebugInitializeChain(uint32 resource)
{
    FUNCTION_MARKER(0x00001854, "G3L_39");
    MonsterModel *settings = this;
    if (settings->anims.initialized == 0x26a0d355)
        return;
    do
    {
        settings->DebugSetupAnimations(resource);
        MonsterModel *next = settings->next_model;
        settings->anims.initialized = 0x26a0d355;
        if (next)
            settings = next;
    } while (settings->anims.initialized != 0x26a0d355);
}

uint32 MonsterMotionSample::DebugRotateQuarterTurn()
{
    FUNCTION_MARKER(0x000018e0, "G3L_39");
    uint32 x = translation[0];
    uint32 y = translation[1];
    uint32 negative_x = 0 - x;
    translation[0] = (uint16)y;
    translation[1] = (uint16)negative_x;
    return negative_x;
}

uint32 MonsterAnimation::DebugResolveClip(MonsterAnimation *animation, uint32 desc)
{
    FUNCTION_MARKER(0x000018f8, "G3L_39");
    if (animation == 0)
        return 0;
    return animation->Resolve(*level_res.Resource(desc));
}

void MonsterAnimationBank::DebugValidateAnimations(uint32 desc)
{
    FUNCTION_MARKER(0x00001968, "G3L_39");
    for (uint32 index = 0; index < 48; ++index)
    {
        MonsterAnimation *animation = this->slots[index];
        if (!animation)
            continue;
        if ((MonsterAnimation::DebugResolveClip(animation, desc) & 0xff) != 0)
            continue;
        this->slots[index] = 0;
#ifndef NDEBUG
        sint32 number = animation->sequence;
        uint32 name = level_res.Resource(desc)->name;
        const char *label = level_res.DiagnosticName(name);
        fprintf(stdout, "animation number %d doesnt exist ", number);
        fprintf(stdout, "for object %s\n", label);
#endif
    }
}

uint32 MonsterAnimation::DebugClear()
{
    FUNCTION_MARKER(0x00001a24, "G3L_39");
    memset(this, 0, sizeof(*this));
    return 0;
}

uint32 MonsterAnimationBank::DebugClearSlots()
{
    FUNCTION_MARKER(0x00001a54, "G3L_39");
    memset(this->slots, 0, sizeof(this->slots));
    return 0;
}

void MonsterModel::DebugBindNamedAnimations(MonsterModel *settings)
{
    FUNCTION_MARKER(0x00001a8c, "G3L_39");
    if (!settings)
        return;
    uint32 entry = settings->rec->srcs.named;
    if (!entry)
        return;
    MonsterAnimationBank &bank = settings->anims;
    for (;;)
    {
        bool finished;
        bool bound = bank.Bind(entry, finished);
        if (finished)
            return;
        if (!bound)
            MstrdbgExtraAnimationDiagnostic(entry);
        entry += 0x20;
    }
}

uint32 MonsterAnimationBank::DebugClearDefaultAnimations()
{
    FUNCTION_MARKER(0x00002008, "G3L_39");
    for (uint32 index = 0; index < 15; ++index)
    {
        this->defaults[index].DebugClear();
    }
    return 0;
}

uint32 MonsterAnimationBank::DebugBuildModelDefaults()
{
    FUNCTION_MARKER(0x00002058, "G3L_39");
    return this->BuildDefaults();
}

void MonsterAnimationBank::DebugBindModelDefaults()
{
    FUNCTION_MARKER(0x000021e0, "G3L_39");
    this->BindDefaults();
}

void MonsterAnimationGroup::DebugValidateGroup(const MonsterAnimationGroup *grp, uint32 desc)
{
    FUNCTION_MARKER(0x00002244, "G3L_39");
    if (!grp)
        return;
    for (uint32 index = 0; index < grp->count; ++index)
    {
        MonsterAnimation::DebugResolveClip(grp->clips[index], desc);
    }
}

void MonsterModel::DebugValidateGroups(uint32 desc) const
{
    FUNCTION_MARKER(0x000022c4, "G3L_39");
    const MonsterAnimationGroups &clip_grps = this->grps;
    for (uint32 index = 0; index < clip_grps.count; ++index)
    {
        MonsterAnimationGroup::DebugValidateGroup(&clip_grps.entries[index], desc);
    }
}

void MonsterModel::DebugSetupAnimations(uint32 resource)
{
    FUNCTION_MARKER(0x00002328, "G3L_39");
    MonsterAnimationBank &bank = this->anims;
    bank.DebugClearSlots();
    MonsterModel::DebugBindNamedAnimations(this);
    bank.DebugClearDefaultAnimations();
    bank.DebugBuildModelDefaults();
    bank.DebugBindModelDefaults();
    bank.DebugValidateAnimations(resource);
    this->DebugValidateGroups(resource);
}

const MonsterAnimation *MonsterModel::DebugLookupAnimation(uint32 kind, uint32 grp_idx, uint32 clip_idx) const
{
    FUNCTION_MARKER(0x00002394, "G3L_39");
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

uint32 MonsterAnimation::DebugAdvanceFrame(sint16 &step, uint16 &position, uint32 scale) const
{
    FUNCTION_MARKER(0x000023f4, "G3L_39");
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

void MonsterAnimation::DebugSampleMotion(uint32 time, MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x000024cc, "G3L_39");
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
    output.DebugRotateQuarterTurn();
}

void MonsterMotionSample::DebugScaleTranslation(const sint16 *scale)
{
    FUNCTION_MARKER(0x00002648, "G3L_39");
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

void MonsterAnimation::DebugTotalMotion(MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x000026c4, "G3L_39");
    output.Clear();
    uint32 scaled_turn = (uint32)this->turn * 11;
    output.rotation[2] = (uint16)scaled_turn;
    output.translation[0] = (uint16)this->motion_x;
    output.translation[1] = (uint16)this->motion_y;
    output.DebugRotateQuarterTurn();
}

void MonsterModel::DebugLookupMotion(uint32 kind, uint32 grp_idx, uint32 clip_idx, MonsterMotionSample &output) const
{
    FUNCTION_MARKER(0x0000272c, "G3L_39");
    const MonsterAnimation *animation = this->DebugLookupAnimation(kind, grp_idx, clip_idx);
    if (animation == 0)
    {
        output.Clear();
    }
    else
        animation->DebugTotalMotion(output);
}

uint32 MonsterState::DebugSelectAnimation(MonsterModel *model)
{
    FUNCTION_MARKER(0x00002794, "G3L_39");
    uint32 kind = (uint32)(sint8)this->action;
    uint32 first_index = (uint32)(sint8)this->trigger_grp;
    uint32 second_index = (uint32)(sint8)this->trigger_idx;
    const MonsterAnimation *animation = model->DebugLookupAnimation(kind, first_index, second_index);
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

void MstrdbgProjectSeparation(sint16 *output, const sint16 *vector, const sint16 *normal)
{
    FUNCTION_MARKER(0x00002830, "G3L_39");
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

void MonsterPlanarVelocity::DebugDeflect(const sint16 *delta)
{
    FUNCTION_MARKER(0x00002adc, "G3L_39");
    sint16 input[3];
    sint16 projected[3];
    uint32 bits = speed_x;
    input[0] = (sint16)((uint32)(sint8)bits);
    bits = speed_y;
    input[2] = (sint16)(0);
    input[1] = (sint16)((uint32)(sint8)bits);
    MstrdbgProjectSeparation(projected, input, delta);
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

void DamagePacket::InitializeDebugMonsterHit()
{
    FUNCTION_MARKER(0x000031a0, "G3L_39");
    memset(this, 0, sizeof(*this));
    damage = 1;
}

uint32 MonsterState::DebugCheckBehaviorFlags(MonsterModel *model)
{
    FUNCTION_MARKER(0x000031d4, "G3L_39");
    uint32 flags = this->flags;
    uint32 res_flags = model->Attributes().flags;
    uint32 result = (flags & 0x4000000) != 0 ? 1 : 0;
    if ((res_flags & 8) != 0 && (flags & 0x800000) == 0)
        result = 1;
    if ((this->flags & 0x400000) != 0)
        result = 1;
    return result;
}

uint32 ObjectSlot::ReceiveDebugMonsterDamage(const DamagePacket *packet, const ContactPacket *impact)
{
    FUNCTION_MARKER(0x0000322c, "G3L_39");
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
    if (monster.DebugCheckBehaviorFlags(model) != 0)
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

uint32 ObjectSlot::RequestDebugMonsterRemoval(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000035a4, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    uint32 desc = this->state.render.resource;
    if ((level_res.ModelResource(desc).render_flags & 1) != 0)
        this->SpawnIceCube(0, frame);
    this->state.behavior.monster.flags |= 0x400;
    return 1;
}

void MonsterFloor::DebugTraceFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000035f8, "G3L_39");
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

void MonsterFloor::DebugBoxFloor(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x000036f8, "G3L_39");
    ObjectRenderState &actor = slot.state.render;
    const MonsterConfiguration &cfg = slot.state.behavior.monster.behavior_settings;
    const MovementBounds *box = (const MovementBounds *)cfg.DebugLookupProperty("usebox__");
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

void MonsterFloor::DebugQueryFloor(ObjectSlot &slot, uint32 top, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003780, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    if ((slot.state.behavior.monster.flags & 0x1000) == 0)
        this->DebugTraceFloor(slot, top, bottom, frame);
    else
    {
        this->DebugBoxFloor(slot);
    }
}

void MonsterFloor::DebugQueryTerrain(ObjectSlot &slot, uint32 bottom, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000037c8, "G3L_39");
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

void ObjectSlot::DebugCaptureMonsterFloor(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000038b0, "G3L_39");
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

void ObjectSlot::DebugResolveMonsterFloor(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003970, "G3L_39");
    ObjectRenderState &actor = this->state.render;
    uint32 frame = guest_stack - 0x48;
    MonsterState &monster = this->state.behavior.monster;
    MonsterFloor floor = {0};
    floor.DebugQueryFloor(*this, 0x100, 0x500, frame);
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
        floor.DebugQueryTerrain(*this, 0x500, frame);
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

void ObjectSlot::DebugUpdateMonsterFloor(MonsterModel *settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003f44, "G3L_39");
    uint32 frame = guest_stack - 0x28;
    MonsterState &monster = this->state.behavior.monster;
    ObjectRenderState &actor = this->state.render;
    if (monster.NeedsPhysics(actor.pose.pos.component, monster.before_motion.component))
    {
        if (settings->Attributes().mode != 1)
            this->DebugResolveMonsterFloor(settings, frame);
        if ((monster.flags & 0x100) != 0)
            this->DebugCaptureMonsterFloor(frame);
    }
    uint32 flags = actor.flags;
    actor.flags = flags | 0x08000000;
}

void ObjectSlot::DebugFinishMonsterPhysics(MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000403c, "G3L_39");
    uint32 frame = guest_stack - 0x20;
    MonsterState &monster = this->state.behavior.monster;
    ObjectRenderState &actor = this->state.render;
    if (monster.NeedsPhysics(actor.pose.pos.component, monster.after_motion.component))
    {
        if (model->Attributes().mode != 1)
            monster.ResolveDebugSides(*this, frame);
    }
}

void MonsterState::DebugPrintAction() const
{
    FUNCTION_MARKER(0x000040f4, "G3L_39");
    uint32 kind = this->action & 0xff;
    if (kind >= 34)
        return;
    static const char *const labels[] = {"IDLE", "WANDER", "ASLEEP", "WAKE", 0, "FORWARD", "REVERSE", "TURN_LEFT", "TURN_RIGHT", "WANDER_TURN_LEFT", "WANDER_TURN_RIGHT", "GETTING_HIT", "DYING", "EAT", "MANEUVER_START", "MANEUVER_FORWARD", "MANEUVER_TURN_LEFT", "MANEUVER_TURN_RIGHT", "MANEUVER_END", "BEING_BIRTHED", "DEAD", "TRIGGERED_ANIM_SEQUENCE", "SWITCHING TUNE FILES", "SWITCHING TUNE FILES FROM DEFEND", 0, 0, 0, "INIT", "DONE", 0, "RESET", "PRE_EAT", "SELECT_FORAGE_TARGET", "INIT_PLANNING"};
    if (labels[kind])
        PrintDiagnostic(labels[kind]);
}

void MonsterState::DebugPrintCommand() const
{
    FUNCTION_MARKER(0x00004298, "G3L_39");
    uint32 kind = this->command & 0xff;
    if (kind >= 19)
        return;
    static const char *const labels[] = {"SLEEPING", "WANDERING", "PANICING", "GUARDING", "GOING HOME", "GOING TO PLAYER", "PURSUING", "DEFENDING", "TRIGGERED ANIM", "GETTING HIT", "DYING", "TELEPORTING", "SERVOING HOME", "WAKING UP", 0, "BEING BIRTHED", "DONE", 0, "INVALID STATE"};
    if (labels[kind])
        PrintDiagnostic(labels[kind]);
}

void MonsterModel::DebugPrintBehaviorName(uint32 desc, MonsterModel *model)
{
    FUNCTION_MARKER(0x000043ac, "G3L_39");
    MonsterModel *settings = level_res.Monster(level_res.Resource(desc)->custom_data);
    if (!settings)
        abort();
    if (settings->alternate == 0)
        return;
    char label[9];
    memcpy(label, model->Attributes().name, 8);
    label[8] = 0;
    PrintDiagnostic("%s", label);
    PrintDiagnostic(" - ");
}

void MonsterState::DebugPrintState(uint32 desc, MonsterModel *model) const
{
    FUNCTION_MARKER(0x00004414, "G3L_39");
    uint32 name = level_res.Resource(desc)->name;
    PrintDiagnostic("  %s", level_res.DiagnosticName(name));
    PrintDiagnostic(" - ");
    MonsterModel::DebugPrintBehaviorName(desc, model);
    DebugPrintCommand();
    PrintDiagnostic(" - ");
    DebugPrintAction();
    PrintDiagnostic("\n");
}

uint32 MonsterAnimation::DebugFindTrigger(uint32 kind, const MonsterAnimation *animation)
{
    FUNCTION_MARKER(0x000044ac, "G3L_39");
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

void MonsterState::DebugSpawnTrigger(uint32 trigger, ObjectSlot &owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004500, "G3L_39");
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

void PlayerLifecycle::ApplyDebugMonsterFlag(uint32 trigger)
{
    FUNCTION_MARKER(0x00004644, "G3L_39");
    sint32 enabled = (sint16)MonsterFlagEvent::FromLevel(trigger).flags;
    ObjectSlot *player = &this->default_slot;
    uint32 flags = player->state.render.flags;
    player->state.behavior.player.mode = enabled != 0 ? 7 : 0;
    player->state.render.flags = enabled != 0 ? flags | 0x800 : flags & 0xfffff7ff;
}

void PlayerLifecycle::TakeDebugMonsterHit(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004694, "G3L_39");
    uint32 frame = guest_stack - 0x30;
    ObjectSlot *player = &this->default_slot;
    this->asset.runtime.jump.damage_timer = (sint16)(0);
    player->state.behavior.player.action = player->state.behavior.player.action & 0x39bfffff;
    DamagePacket packet;
    packet.InitializeDebugMonsterHit();
    player = &this->default_slot;
    packet.kind = 3;
    ObjectEventHandler target = player->state.render.event_handler;
    if (!target.Empty())
        target.Invoke(player, &game_progress, 8, packet, frame);
}

void MonsterState::DebugApplyTriggerFlags(uint32 trigger)
{
    FUNCTION_MARKER(0x00004708, "G3L_39");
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

void ObjectSlot::DebugTriggerMonsterProperty(uint32 trigger, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000475c, "G3L_39");
    uint32 frame = guest_stack - 0x18;
    this->DebugRunMonsterProperty(MonsterPropertyEvent::FromLevel(trigger).name, frame);
}

uint32 MonsterAnimation::DebugCrossedFrame(uint32 previous, uint32 current, uint32 trigger_time) const
{
    FUNCTION_MARKER(0x00004784, "G3L_39");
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

void ObjectSlot::DebugTriggerMonsterFrame(uint32 previous, uint32 current, uint32 trigger, const MonsterAnimation &clip, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004878, "G3L_39");
    uint32 frame = guest_stack - 0x20;
    const MonsterFrameEvent &event = MonsterFrameEvent::FromLevel(trigger);
    sint32 trigger_frame = event.frame;
    uint32 time = (uint32)(sint16)(trigger_frame * 40);
    if (clip.DebugCrossedFrame((uint32)(sint16)previous, (uint32)(sint16)current, time) == 0)
        return;
    sint32 kind = event.kind;
    switch (kind)
    {
        case 1:
        {
            ObjectSlot &owner = *this;
            owner.state.behavior.monster.DebugSpawnTrigger(trigger, owner, frame);
            break;
        }
        case 3:
            player_lifecycle.ApplyDebugMonsterFlag(trigger);
            break;
        case 4:
            player_lifecycle.TakeDebugMonsterHit(frame);
            break;
        case 5:
            this->state.behavior.monster.DebugApplyTriggerFlags(trigger);
            break;
        case 6:
            this->DebugTriggerMonsterProperty(trigger, frame);
            break;
    }
}

void ObjectSlot::DebugTriggerMonsterFrames(uint32 previous, uint32 current, const MonsterAnimation *clip, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004968, "G3L_39");
    uint32 frame = guest_stack - 0x38;
    uint32 trigger = 0;
    uint32 count = 0;
    if (clip != 0)
        trigger = clip->triggers;
    while (trigger != 0 && count < 20)
    {
        this->DebugTriggerMonsterFrame((uint32)(sint16)previous, (uint32)(sint16)current, trigger, *clip, frame);
        trigger = MonsterFrameEvent::FromLevel(trigger).next;
        ++count;
    }
}

MonsterModel *ObjectSlot::DebugApplyMonsterDecision(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004a04, "G3L_39");
    uint32 frame = guest_stack - 0x30;
    MonsterState &monster = this->state.behavior.monster;
    uint32 attempts = 0;
    if ((monster.flags & 0x8000000) == 0)
    {
        while (true)
        {
            monster.DebugSelectMainState(snapshot, cfg, model);
            uint32 found = monster.DebugSelectAnimation(model);
            model = monster.DebugApplyTransition(snapshot, cfg, model, *this, frame);
            ++attempts;
            if ((found & 0xff) != 0 || attempts >= 15)
                break;
            if ((monster.flags & 0x8000000) != 0)
                break;
        }
    }
    if (attempts >= 15)
        PrintDiagnostic("Enemy brain error - no monster found with clip\n");
    return model;
}

void MonsterState::DebugSelectMainState(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004b00, "G3L_39");
    uint32 attempts = 0;
    while (true)
    {
        uint32 previous = this->command;
        this->DebugPrepareMode(snapshot, cfg, model);
        this->DebugUpdateMainMode(snapshot, cfg, model);
        if ((sint8)previous == (sint8)this->command)
            break;
        this->DebugClearBehaviorFlag();
        ++attempts;
        if (attempts >= 15)
            break;
    }
    if (attempts >= 15)
        PrintDiagnostic("Enemy brain error - loop in selecting main state\n");
    this->DebugDispatchCommand(snapshot, model);
}

void MonsterState::DebugPrepareMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004bc4, "G3L_39");
    sint32 mode = (sint8)this->mode;
    uint32 previous = this->mode;
    if (mode == 0)
    {
        if (this->DebugShouldWake(snapshot, cfg, model, 100) != 0)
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

void MonsterState::DebugUpdateMainMode(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004c98, "G3L_39");
    sint32 kind = (sint8)this->mode;
    if (kind == 1)
        this->DebugUpdateActive(snapshot, cfg, model);
    else if (kind == 0)
        this->DebugUpdateWander();
}

void MonsterState::DebugUpdateActive(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004ce0, "G3L_39");
    uint32 previous = this->command;
    this->DebugUpdatePursuit(snapshot, cfg, model);
    uint32 kind = this->command;
    if (kind - 6 < 2 && kind != previous && (sint8)previous != 9 && (sint8)previous != 0xa && (sint8)previous != 8)
    {
        this->command_timer = 0;
        this->action_count = 0;
        this->transition_count = 0;
    }
}

void MonsterState::DebugUpdateWander()
{
    FUNCTION_MARKER(0x00004d60, "G3L_39");
    sint32 kind = (sint8)this->command;
    uint32 sel = this->command;
    switch (kind)
    {
        case 0:
            break;
        case 1:
            if ((this->flags & 0x1000000) != 0)
                sel = 2;
            break;
        case 2:
        case 0xe:
        case 0xf:
            if ((sint8)this->action != 0x1c)
            {
                if ((sint8)sel != (sint8)this->command)
                    this->command_changed = 1;
                return;
            }
            sel = this->has_minimum;
            this->command = (uint8)(sel);
            this->action = 0x1b;
            this->command_changed = 0;
            return;
        default:
            PrintDiagnostic("Unknown main state in walker wander\n");
            break;
    }
    if ((sint8)this->action == 0x1c)
    {
        this->command = (uint8)(sel);
        this->action = 0x1b;
        this->command_changed = 0;
    }
    else if ((sint8)sel != (sint8)this->command)
        this->command_changed = 1;
}

void MonsterState::DebugDispatchCommand(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00004e38, "G3L_39");
    sint32 kind = (sint8)this->command;
    switch (kind)
    {
        case 0:
            this->DebugStartActionTwo();
            break;
        case 1:
            this->DebugChooseWanderAction(snapshot, model);
            break;
        case 2:
            this->DebugFinishCommandTwo();
            break;
        case 4:
        case 5:
            this->DebugResetAction();
            break;
        case 6:
        case 7:
        case 0xc:
            this->DebugSelectVectorAction(snapshot, model);
            break;
        case 8:
            this->DebugAdvanceTriggerAction(model);
            break;
        case 9:
            this->DebugAdvanceActionEleven();
            break;
        case 0xa:
            this->DebugAdvanceActionTwelve();
            break;
        case 0xb:
            this->DebugFinishCommandEleven();
            break;
        case 0xd:
            this->DebugAdvanceActionThree();
            break;
        case 0xe:
            this->DebugSelectActionFour();
            break;
        case 0xf:
            this->DebugSelectActionNineteen();
            break;
        case 0x11:
            this->DebugSelectActionByFlag();
            break;
        default:
            PrintDiagnostic("dmiles - UpdateSubFSM Error\n");
            break;
    }
}

uint32 MonsterState::DebugClearBehaviorFlag()
{
    FUNCTION_MARKER(0x00004f8c, "G3L_39");
    uint32 flags = this->flags & 0xfeffffff;
    this->flags = flags;
    return flags;
}

MonsterModel *MonsterState::DebugApplyTransition(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004fa4, "G3L_39");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x28;
    if ((sint8)this->command == 0x11 && this->action - (uint32)0x16 < 2)
    {
        slot.DebugRunMonsterSequence(model, frame);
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
        DebugMonsterActionTwelveHook();
        mode = (sint8)this->action;
    }
    if (mode == 0x14)
    {
        (void)this->selection;
        DebugMonsterSelectionHook();
        this->selection = 0xff;
        slot.DebugRunMonsterProperty("whendie_", frame);
        actor.flags = actor.flags & 0xfffffbff;
        this->flags |= 0x8000000;
    }
    sint32 kind;
    if ((model->Attributes().flags & 2) != 0)
    {
        mode = (sint8)this->action;
        if (mode == 2)
        {
            slot.DebugEnterReducedMonsterList();
            kind = (sint8)this->command;
        }
        else
        {
            kind = (sint8)this->command;
            if (kind == 0xd && mode == 3)
            {
                slot.DebugEnterPrimaryMonsterList();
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
            uint32 minimum = cfg.DebugMinimumMovementLimit();
            uint32 result = this->DebugSetRandomTargetAroundHome(snapshot.home.component, minimum);
            this->turn_result = (uint8)(result);
        }
        else if (kind == 2)
        {
            uint32 minimum = cfg.DebugMinimumMovementLimit();
            this->DebugSetTargetBeyondHome(actor.pose.pos.component, snapshot.home.component, minimum);
        }
        else if (kind == 0xb)
            this->DebugUpdatePath(snapshot, model);
    }
    flags = this->flags;
    if ((flags & 0x200000) != 0)
    {
        uint32 count = this->transition_count;
        this->flags = flags & 0xfffffffb;
        if (count != 0xff)
            this->transition_count = (uint8)(count + 1);
        slot.DebugRunMonsterProperty("whenhit_", frame);
        if ((sint8)this->action == 0x1c)
            this->action_delay = 8;
    }
    if ((sint8)this->command == 0xa && (sint8)this->action == 0xc)
        slot.DebugRunMonsterProperty("whenhit_", frame);
    if (this->command >= 3)
        this->flags &= 0xffffffbf;
    if ((sint8)this->command == 1 && (sint8)this->action == 0xd)
        this->command_step = (uint8)(this->command_step + 1);
    if (MonsterAnimation::DebugFindTrigger(0, this->animation) != 0)
    {
        actor.event_flags = actor.event_flags | 0x8000000;
        uint32 count = this->action_count;
        if (count != 0xff)
            this->action_count = (uint8)(count + 1);
    }
    MonsterAnimation::DebugFindTrigger(1, this->animation);
    this->motion_timer = 0;
    if ((sint8)this->command == 0xb)
    {
        mode = (sint8)this->action;
        if (mode != 0xe)
        {
            if (mode == 0x20)
                slot.DebugEnterReducedMonsterList();
            else if (mode == 0x12)
                slot.DebugEnterPrimaryMonsterList();
        }
        if ((sint8)this->command == 0xb)
            this->transition_timer = 0;
    }
    return model;
}

void MonsterState::DebugUpdatePursuit(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x000053c8, "G3L_39");
    const MonsterGroupInput input = {snapshot.distances[1], (sint16)snapshot.distances[5], snapshot.angles[0]};
    sint32 sel = (sint8)this->command;
    if (sel != 0x11 && this->DebugCheckAlternate(snapshot, *model) != 0)
    {
        sel = 0x11;
        goto commit;
    }
    {
        uint32 flags = this->flags;
        if ((flags & 0x200002) == 2)
        {
            this->action = 0x1c;
            (void)this->selection;
            DebugMonsterSelectionHook();
            this->selection = 0xff;
            sel = 0xa;
            goto commit;
        }
        if ((flags & 4) != 0)
        {
            if ((model->Attributes().flags & 0x100) == 0 && (flags & 0x200000) == 0)
            {
                this->action = 0x1c;
                sel = 9;
                goto commit;
            }
        }
    }
    switch ((sint8)(this->command - 4))
    {
        case 0:
            if (this->DebugShouldWake(snapshot, cfg, model, 100) != 0)
                goto choose;
            if ((sint8)this->action == 0x1c)
            {
                sel = 0xc;
                goto store_mode;
            }
            goto changed;
        case 1:
            if (this->DebugCheckWake(snapshot, cfg, model) == 0)
            {
                sel = 4;
                break;
            }
            if (this->watch_frames >= 61)
            {
                sel = 4;
                break;
            }
            if ((sint8)this->action == 0x1c)
                goto choose_val;
            if (this->DebugCheckSpecial(snapshot, model, (uint32)this->health) != 0)
                goto choose_maneuver;
            {
                uint32 candidate = model->DebugSelectPursuitCommand();
                if (this->DebugFindGroup(0, input, model, 0, candidate) != 0)
                    sel = (sint32)candidate;
            }
            break;
        case 2:
            if (this->DebugCheckWake(snapshot, cfg, model) == 0)
                goto idle;
            if ((this->flags & 8) != 0)
            {
                sel = 5;
                break;
            }
            if (this->DebugCheckRetreat(snapshot, model, (uint32)this->health) != 0)
            {
                sel = 7;
                break;
            }
            if (this->DebugCheckSpecial(snapshot, model, (uint32)this->health) != 0)
                goto choose_maneuver;
            goto triggered;
        case 3:
            if (this->DebugCheckWake(snapshot, cfg, model) == 0)
                goto idle;
            if ((this->flags & 8) != 0)
            {
                sel = 5;
                break;
            }
            if (this->DebugCheckAdvance(snapshot, model, (uint32)this->health) != 0)
            {
                sel = 6;
                break;
            }
            if (this->DebugCheckSpecial(snapshot, model, (uint32)this->health) != 0)
                goto choose_maneuver;
        triggered:
            if (this->DebugFindGroup(&this->trigger_grp, input, model, 0, (uint32)(sint8)this->command) != 0)
                sel = 8;
            break;
        case 4:
            if ((sint8)this->action == 0x1c)
            {
                sel = (sint8)this->prev_command;
                goto store_mode;
            }
            uint8 grp_idx;
            if (this->DebugFindGroup(&grp_idx, input, model, 0, (uint32)(sint8)this->command) != 0)
            {
                uint32 new_idx = (uint32)(sint8)grp_idx;
                const MonsterAnimationGroups &grps = model->grps;
                uint32 old_idx = (uint32)(sint8)this->trigger_grp;
                sint32 new_priority = grps.Require(new_idx).condition->priority;
                sint32 old_priority = grps.Require(old_idx).condition->priority;
                if (old_priority < new_priority)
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
                goto choose_val;
        }
        break;
        case 6:
            sel = 0xa;
            break;
        case 7:
            if ((sint8)this->action == 0x1c)
                goto choose_val;
            goto changed;
        case 8:
            if (this->DebugShouldWake(snapshot, cfg, model, 100) != 0)
                goto choose;
            if ((this->flags & 8) != 0)
            {
                sel = 4;
                break;
            }
            {
                uint32 distance = snapshot.distances[0];
                if ((sint32)cfg.DebugMinimumMovementLimit() >= 401)
                {
                    if ((sint32)distance < (sint32)cfg.DebugMinimumMovementLimit())
                        sel = 0x10;
                }
                else if (distance < 400)
                    sel = 0x10;
            }
            break;
        case 9:
            if ((sint8)this->action == 0x1c)
                goto choose;
            goto changed;
        case 0xc:
            break;
        case 0xd:
            goto choose_val;
        default:
            PrintDiagnostic("Unknown main state in walker pursue enemy\n");
            break;
    }
    goto commit;
idle:
    sel = model->Attributes().mode == 1 ? 0xc : 4;
    goto commit;
choose:
    if (model->Attributes().mode == 1)
        goto choose_val;
    sel = (sint32)this->DebugAcceptTerrain();
    if (sel != 0)
        goto choose_val;
    sel = 5;
    goto commit;
choose_maneuver:
    sel = (sint32)model->DebugSelectManeuver();
    goto commit;
choose_val:
    sel = (sint32)model->DebugSelectPursuitCommand();
commit:
    if ((sint8)this->action != 0x1c)
        goto changed;
store_mode:
{
    uint32 previous = this->command;
    this->command = (uint8)((uint32)sel);
    this->action = 0x1b;
    this->command_changed = 0;
    this->prev_command = (uint8)(previous);
}
    return;
changed:
    if (sel != (sint8)this->command)
        this->command_changed = 1;
}

uint32 MonsterState::DebugResetAction()
{
    FUNCTION_MARKER(0x00005910, "G3L_39");
    uint32 flags = this->flags & 0xfffffff7;
    this->flags = flags;
    this->action = 0x1c;
    return 0x1c;
}

void MonsterState::DebugSelectVectorAction(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x0000592c, "G3L_39");
    uint32 kind = (uint32)(sint8)this->command;
    uint32 previous = (uint32)(sint8)this->prev_command;
    uint32 mode = (uint32)(sint8)this->vector_status;
    uint32 distance = model->DebugSelectDistance(kind, previous, mode);
    const MonsterBearing bearing = this->DebugSelectBearing(snapshot);
    uint32 angle = (uint32)bearing.angle;
    uint32 target_distance = bearing.distance;
    uint32 old_command = (uint32)(sint8)this->action;
    uint32 next = model->DebugSelectMovementCommand(angle, target_distance, distance & 0xffff, old_command);
    uint32 changed = this->command_changed;
    this->action = (uint8)(next);
    if (changed != 0)
        this->action = 0x1c;
}

uint32 MonsterState::DebugStartActionTwo()
{
    FUNCTION_MARKER(0x000059c0, "G3L_39");
    this->action = 2;
    return 2;
}

uint32 MonsterState::DebugSelectActionFour()
{
    FUNCTION_MARKER(0x000059cc, "G3L_39");
    uint32 result = (sint8)this->action == 0x1b ? 4 : 0x1c;
    this->action = (uint8)(result);
    return result;
}

uint32 MonsterState::DebugSelectActionNineteen()
{
    FUNCTION_MARKER(0x000059f0, "G3L_39");
    uint32 result = (sint8)this->action == 0x1b ? 0x13 : 0x1c;
    this->action = (uint8)(result);
    return result;
}

void MonsterState::DebugAdvanceActionTwelve()
{
    FUNCTION_MARKER(0x00005a14, "G3L_39");
    sint32 mode = (sint8)this->action;
    if (mode == 0xc)
        this->action = 0x14;
    else if (mode == 0x1b)
    {
        this->flags |= 0x200000;
        this->action = 0xc;
    }
}

void MonsterState::DebugAdvanceActionEleven()
{
    FUNCTION_MARKER(0x00005a70, "G3L_39");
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

void MonsterState::DebugSelectActionByFlag()
{
    FUNCTION_MARKER(0x00005b08, "G3L_39");
    sint32 mode = (sint8)this->action;
    if (mode == 0x16 || mode == 0x17)
        this->action = 0x1c;
    else if (mode == 0x1b)
        this->action = (uint8)((this->flags & 0x800) != 0 ? 0x17 : 0x16);
}

void MonsterState::DebugAdvanceActionThree()
{
    FUNCTION_MARKER(0x00005b70, "G3L_39");
    sint32 mode = (sint8)this->action;
    if (mode == 0x1b)
        this->action = 3;
    else if (mode == 3)
        this->action = 0x1c;
}

uint32 MonsterState::DebugFinishCommandTwo()
{
    FUNCTION_MARKER(0x00005d9c, "G3L_39");
    this->action = 0x1c;
    return 0x1c;
}

uint32 MonsterState::DebugFinishCommandEleven()
{
    FUNCTION_MARKER(0x00005da8, "G3L_39");
    this->action = 0x1c;
    return 0x1c;
}

void MonsterState::DebugAdvanceTriggerAction(MonsterModel *model)
{
    FUNCTION_MARKER(0x00005db4, "G3L_39");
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
        uint32 count = model->DebugGroupClipCount(index);
        const MonsterAnimation *animation = this->animation;
        uint32 trigger = MonsterAnimation::DebugFindTrigger(2, animation);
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
    {
        PrintDiagnostic("dmiles - Error in triggered anim fsm\n");
        return;
    }
    uint32 index = (uint32)(sint8)this->trigger_grp;
    const MonsterAnimationGroups &grps = model->grps;
    const MonsterAnimationGroup &grp = grps.Require(index);
    if (grp.condition->kind == 2 && (grp.required_flags & 1) != 0)
        this->flags &= 0xfffffbff;
    uint32 flags = this->flags;
    this->flags = flags & 0xffdfffff;
    this->action = 0x1c;
}

static uint32 DebugMonsterTurnBias(uint32 value)
{
    FUNCTION_MARKER(0x00005fcc, "G3L_39");
    sint32 angle = (sint16)value;
    if (angle < 0)
        angle = -angle;
    angle = (sint16)angle;
    if (angle < 0x200)
        return 0xfffffff6;
    if (angle < 0x600)
        return 0;
    return 10;
}

uint32 MonsterState::DebugSelectAlternate(const MonsterPerception &snapshot, const MonsterDecisionWeights &weights, uint32 difference, uint32 counter)
{
    FUNCTION_MARKER(0x00006010, "G3L_39");
    sint32 base = weights.base;
    uint32 angle = (uint32)snapshot.angles[5];
    sint32 band = (sint16)DebugMonsterTurnBias(angle);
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

uint32 MonsterState::DebugCheckAdvance(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x00006168, "G3L_39");
    uint32 base = model->Attributes().health;
    const MonsterMovement *settings = model->movement;
    uint32 difference = base - health;
    if (settings == 0)
        return 1;
    uint32 narrowed = (uint32)(sint16)difference;
    uint32 result = this->DebugSelectAlternate(snapshot, settings->advance, narrowed, this->command_timer);
    if ((sint32)result < 0)
        return 0;
    settings = model->movement;
    MonsterDecisionWeights opposite = settings->retreat;
    opposite.timer = 0;
    opposite.random = 0;
    opposite.transitions = 0;
    opposite.actions = 0;
    result = this->DebugSelectAlternate(snapshot, opposite, narrowed, this->command_timer);
    return result >> 31;
}

uint32 MonsterState::DebugCheckRetreat(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x0000628c, "G3L_39");
    uint32 base = model->Attributes().health;
    const MonsterMovement *settings = model->movement;
    uint32 difference = base - health;
    if (settings == 0)
        return 0;
    uint32 narrowed = (uint32)(sint16)difference;
    uint32 result = this->DebugSelectAlternate(snapshot, settings->retreat, narrowed, this->command_timer);
    if ((sint32)result < 0)
        return 0;
    settings = model->movement;
    MonsterDecisionWeights opposite = settings->advance;
    opposite.timer = 0;
    opposite.random = 0;
    opposite.transitions = 0;
    opposite.actions = 0;
    result = this->DebugSelectAlternate(snapshot, opposite, narrowed, this->command_timer);
    return result >> 31;
}

uint32 MonsterState::DebugCheckSpecial(const MonsterPerception &snapshot, MonsterModel *model, uint32 health)
{
    FUNCTION_MARKER(0x000063a8, "G3L_39");
    uint32 base = model->Attributes().health;
    const MonsterManeuver *settings = model->maneuver;
    uint32 difference = base - health;
    if (settings == 0)
        return 0;
    uint32 result = this->DebugSelectAlternate(snapshot, settings->weights, (uint32)(sint16)difference, this->transition_timer);
    return ~result >> 31;
}

uint32 MonsterState::DebugCheckAlternate(const MonsterPerception &snapshot, const MonsterModel &model)
{
    FUNCTION_MARKER(0x00006404, "G3L_39");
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
    sint32 result = (sint32)this->DebugSelectAlternate(snapshot, *table, (uint32)(sint16)difference, counter);
    return result < 0 ? 0 : 1;
}

uint32 MonsterState::DebugAcceptTerrain()
{
    FUNCTION_MARKER(0x0000649c, "G3L_39");
    this->flags;
    return DebugMonsterAcceptTerrain() & 0xff;
}

uint32 MonsterState::DebugShouldWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model, uint32 percent)
{
    FUNCTION_MARKER(0x000064c8, "G3L_39");
    uint32 range = cfg.limits.wake_range;
    sint32 product = (sint32)(range * percent);
    sint32 threshold = product / 100;
    if ((this->flags & 6) != 0)
        return 1;
    if (this->DebugCheckWake(snapshot, cfg, model) == 0)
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
    if (this->DebugCheckWake(snapshot, cfg, model) == 0)
        return 0;
    if ((sint32)snapshot.distances[1] >= threshold)
        return 0;
    return this->watch_frames < 0x3d ? 1 : 0;
}

uint32 MonsterState::DebugCheckWake(const MonsterPerception &snapshot, const MonsterConfiguration &cfg, MonsterModel *model)
{
    FUNCTION_MARKER(0x00006618, "G3L_39");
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
    const MovementBounds *box = (const MovementBounds *)cfg.DebugLookupProperty("usebox__");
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

uint32 MonsterConfiguration::DebugMinimumMovementLimit() const
{
    FUNCTION_MARKER(0x0000672c, "G3L_39");
    const MonsterLimits &ranges = this->limits;
    return (uint32)(ranges.home_limit < ranges.movement_limit ? ranges.home_limit : ranges.movement_limit);
}

static uint32 DebugMonsterIsPositiveHalfword(uint32 value)
{
    FUNCTION_MARKER(0x00006bf4, "G3L_39");
    return (sint16)value > 0 ? 1 : 0;
}

uint32 MonsterModel::DebugCheckDisplacement(uint32 distance) const
{
    FUNCTION_MARKER(0x00006c00, "G3L_39");
    MonsterMotionSample motion;
    this->DebugLookupMotion(6, 0, 0, motion);
    uint32 length = EstimateVectorLength(motion.translation);
    sint32 threshold = (sint32)(0 - length - 100);
    return (sint16)distance < threshold ? 1 : 0;
}

uint32 MonsterModel::DebugSelectMovementCommand(uint32 angle, uint32 distance, uint32 threshold, uint32 previous) const
{
    FUNCTION_MARKER(0x00006c54, "G3L_39");
    uint32 difference = distance - threshold;
    uint32 command = this->DebugSelectTurn(5, (uint32)(sint16)angle) & 0xff;
    if (command == 5)
    {
        uint32 narrowed = (uint32)(sint16)difference;
        if (DebugMonsterIsPositiveHalfword(narrowed) == 0)
        {
            if (this->DebugCheckDisplacement(narrowed) != 0)
                command = 6;
            else
                command = (threshold & 0xffff) == 0 ? 5 : 0;
        }
    }
    if (previous != 5 && previous != 0x18 && command == 5)
    {
        if (this->DebugLookupAnimation(0x18, 0, 0) != 0)
            command = 0x18;
    }
    else if (previous != 0 && previous != 0x19 && command == 0)
    {
        if (this->DebugLookupAnimation(0x19, 0, 0) != 0)
            command = 0x19;
    }
    return (uint32)(sint8)command;
}

void MonsterState::DebugUpdatePath(const MonsterPerception &snapshot, MonsterModel *model)
{
    FUNCTION_MARKER(0x00006d80, "G3L_39");
    if (!model->maneuver)
        abort();
    uint32 kind = model->maneuver->kind;
    if (kind == 1)
        this->DebugExtendPath(snapshot, 0);
    else if (kind == 2)
    {
        sint32 random = (sint32)game_random.Next();
        sint32 angle = (random % 2 * 2 - 1) * 0x2aa;
        this->DebugExtendPath(snapshot, (uint32)(sint16)angle);
    }
    else
    {
        this->DebugSetRandomTargetAroundHome(snapshot.home.component, 4000);
    }
}

uint32 MonsterModel::DebugSelectManeuver() const
{
    FUNCTION_MARKER(0x00006e48, "G3L_39");
    if (!this->maneuver)
        abort();
    uint32 kind = this->maneuver->kind;
    if (kind >= 3)
        PrintDiagnostic("Unknown maneuver type\n");
    return 0xb;
}

uint32 MonsterModel::DebugSelectPursuitCommand() const
{
    FUNCTION_MARKER(0x00006e8c, "G3L_39");
    const MonsterMovement *resource = this->movement;
    if (resource == 0)
        return 6;
    uint32 kind = resource->pursuit_mode;
    if (kind == 0)
        return 6;
    if (kind == 1)
        return 7;
    PrintDiagnostic("Walker mode switch data specifies unknown primary pursue mode\n");
    return 6;
}

uint32 MonsterModel::DebugSelectDistance(uint32 kind, uint32 previous, uint32 mode) const
{
    FUNCTION_MARKER(0x00006ee0, "G3L_39");
    const MonsterMovement *settings = this->movement;
    bool close = kind == 6 || (kind == 8 && previous == 6);
    if (!close && kind != 7 && (kind != 8 || previous != 7))
    {
        if (kind != 5 || mode != 2)
            return 0;
        close = this->DebugSelectPursuitCommand() == 6;
    }
    if (close)
        return settings == 0 ? 200 : settings->close_distance;
    return settings == 0 ? 1200 : settings->far_distance;
}

uint32 MonsterModel::DebugCanTurn(uint32 kind, uint32 angle) const
{
    FUNCTION_MARKER(0x0000766c, "G3L_39");
    const MonsterAnimation *animation = this->DebugLookupAnimation(kind, 0, 0);
    if (animation == 0)
        return 0;
    MonsterMotionSample motion;
    animation->DebugTotalMotion(motion);
    sint32 target = (sint16)angle;
    sint32 step = (sint16)motion.rotation[2];
    sint32 mag = target < 0 ? -target : target;
    sint32 step_mag = step < 0 ? -step : step;
    if (step_mag >= mag)
        return 0;
    return (target < 0) == (step < 0) ? 1 : 0;
}

uint32 MonsterModel::DebugSelectTurn(uint32 kind, uint32 angle) const
{
    FUNCTION_MARKER(0x00007720, "G3L_39");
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
    if (this->DebugCanTurn(turn_kind0, narrowed_angle) != 0)
        return turn_kind0 & 0xff;
    if (this->DebugCanTurn(turn_kind1, narrowed_angle) != 0)
        return turn_kind1 & 0xff;
    return kind & 0xff;
}

void MonsterState::DebugSetTargetBeyondHome(const sint16 (&origin)[3], const sint16 (&home)[3], uint32 minimum)
{
    FUNCTION_MARKER(0x000077e4, "G3L_39");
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

uint32 MonsterState::DebugSetRandomTargetAroundHome(const sint16 (&home)[3], uint32 minimum)
{
    FUNCTION_MARKER(0x00007890, "G3L_39");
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

uint32 MonsterState::DebugDispatchEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007c1c, "G3L_39");
    uint32 frame = guest_stack - 0x48;
    if (!event_slot)
        return 0;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    MonsterState &state = slot.state.behavior.monster;
    if (!state.cur_model)
        state.cur_model = level_res.Monster(slot.state.render.private_data);
    MonsterModel *model = state.cur_model;
    if (message != 1 && slot.DebugValidateMonster() == 0)
        return 0;
    if (message != 4 && (state.flags & 0x8000000) != 0)
        return 0;
    if (message == 1)
    {
        slot.DebugInitializeMonster(frame);
        return 1;
    }
    if (message == 4)
    {
        DebugMonsterMessageFourHook();
        return 1;
    }
    if (game_progress.camera_modes.InCinematicMode() != 0 && (model->Attributes().flags & 0x80) == 0)
        return 0;
    if ((state.flags & 0x80) != 0)
    {
        if (message != 2)
            return 0;
        slot.DebugUpdateMonsterDormancy();
        return 1;
    }
    switch (message)
    {
        case 2:
            slot.DebugUpdateMonsterDormancy();
            slot.DebugUpdateMonster(frame);
            return 1;
        case 3:
            slot.HandleDebugMonsterContact(frame);
            return 1;
        case 8:
            return slot.ReceiveDebugMonsterDamage(event_data.damage, event_data.contact);
        case 0x7dd:
            return slot.RequestDebugMonsterRemoval(frame);
        case 0x13:
            slot.DebugRunMonsterProperty("whendie_", frame);
            return 0;
        case 0x7e4:
        {
            DamagePacket packet;
            packet.InitializeDebugMonsterHit();
            return slot.ReceiveDebugMonsterDamage(&packet, 0);
        }
        default:
            return 0;
    }
}

uint32 MonsterGroupRange::DebugMatchBounds(const MonsterGroupInput &input) const
{
    FUNCTION_MARKER(0x00007e84, "G3L_39");
    if ((sint32)input.distance < this->minimum_distance || (sint32)input.distance > this->maximum_distance)
        return 0;
    if (input.angle < this->minimum_angle * 11 || input.angle > this->maximum_angle * 11)
        return 0;
    return input.height >= this->minimum_height && input.height <= this->maximum_height ? 1 : 0;
}

uint32 MonsterState::DebugMatchFlags(uint16 flag_bits) const
{
    FUNCTION_MARKER(0x00007f30, "G3L_39");
    if ((flag_bits & 1) != 0 && (this->flags & 0x400) != 0)
        return 1;
    if ((flag_bits & 2) == 0)
        return 0;
    return (this->flags & 4) != 0 ? 1 : 0;
}

uint32 MonsterState::DebugMatchGroup(const MonsterAnimationGroup &grp, const MonsterGroupInput &input, uint32 mask, uint32 previous) const
{
    FUNCTION_MARKER(0x00007f8c, "G3L_39");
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
        return grp.range->DebugMatchBounds(input);
    if (condition.kind == 2)
        return this->DebugMatchFlags(grp.required_flags);
    return 0;
}

uint32 MonsterState::DebugFindGroup(uint8 *output, const MonsterGroupInput &input, MonsterModel *settings, uint32 mask, uint32 previous) const
{
    FUNCTION_MARKER(0x00008094, "G3L_39");
    const MonsterAnimationGroups &grps = settings->grps;
    for (uint32 index = 0; index < grps.count && index < 10; ++index)
    {
        if (this->DebugMatchGroup(grps.entries[index], input, mask, previous) != 0)
        {
            if (output)
                *output = (uint8)index;
            return 1;
        }
    }
#ifndef NDEBUG
    if (grps.count >= 10)
        fputs("More than 10 triggered animations or triggered anim list not null terminated\n", stdout);
#endif
    return 0;
}

uint32 MonsterModel::DebugGroupClipCount(uint32 index) const
{
    FUNCTION_MARKER(0x000081a4, "G3L_39");
    const MonsterAnimationGroups &clip_grps = this->grps;
    const MonsterAnimationGroup *grp = clip_grps.At(index);
    return grp ? grp->count : 0;
}
