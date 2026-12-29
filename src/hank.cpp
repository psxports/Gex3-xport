#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "controller_input.h"
#include "script_suspension.h"

// fixed-width keys and diagnostic from the Hank module
static const char shooter_name[] = "shooter_";
static const char empty_effect_name[] = "        ";
static const uint8 death_command[] = "cmd_die_";
static const char invalid_hank_mode[] = "hank is feeble minded!\n";

HankPlacement &LevelPlacement::HankState()
{
    if (!hank.loaded)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = custom_data - file.address;
        if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < 4)
            abort();

        struct HankPlacementSettings
        {
            uint16 initial_mode;
            sint16 disabled;
        };

        const HankPlacementSettings &settings = *(const HankPlacementSettings *)(file.data + offset);
        hank.initial_mode = settings.initial_mode;
        hank.disabled = settings.disabled;
        hank.loaded = true;
    }
    return hank;
}

uint16 HankAnimation::CurrentAnimation() const
{
    if (!sequences || (index < 0 ? (uint32)(-index) > preceding_words : (uint32)index >= available_words))
        abort();
    return (uint16)sequences[index];
}

const HankVibration &HankAnimation::VibrationCue() const
{
    if (!vibration || vibration_words < sizeof(HankVibration) / sizeof(sint16))
        abort();
    return *vibration;
}

bool HankBehavior::HasSection(Section slot) const
{
    if (!sections[slot])
        return false;
    if (sections[slot] != Active)
        abort();
    return true;
}

HankCore *HankBehavior::GetCore()
{
    return HasSection(Core) ? &settings.core : 0;
}

HankIdle *HankBehavior::GetIdle()
{
    return HasSection(Idle) ? &settings.idle : 0;
}

HankPursuit *HankBehavior::GetPursuit()
{
    return HasSection(Pursuit) ? &settings.pursuit : 0;
}

HankAttack *HankBehavior::GetAttack()
{
    return HasSection(Attack) ? &settings.attack : 0;
}

HankLeap *HankBehavior::GetLeap()
{
    return HasSection(Leap) ? &settings.leap : 0;
}

HankSpecial *HankBehavior::GetSpecial()
{
    return HasSection(Special) ? &settings.special : 0;
}

HankShooter *HankBehavior::GetShooter()
{
    return HasSection(Shooter) ? &settings.shooter : 0;
}

HankMove *HankBehavior::GetMove()
{
    return HasSection(Move) ? &settings.move : 0;
}

HankHurt *HankBehavior::GetHurt()
{
    return HasSection(Hurt) ? &settings.hurt : 0;
}

HankDeath *HankBehavior::GetDeath()
{
    return HasSection(Death) ? &settings.death : 0;
}

HankAnimation *HankBehavior::GetAnimationList()
{
    return HasSection(AnimationList) ? &settings.animation : 0;
}

HankRun *HankBehavior::GetRun()
{
    return HasSection(Run) ? &settings.run : 0;
}

HankFloor *HankBehavior::GetBounds()
{
    return HasSection(Bounds) ? &settings.bounds : 0;
}

static void PlaceHankSpawn(ObjectPose &pose, const ObjectRenderState &parent, sint32 bone, const sint16 (&offset)[3])
{
    SegmentMatrixSlot joint = parent.matrices.Advance(bone);
    const MATRIX &seg = *game_progress.frame_buffers.MatrixSpan(joint);
    pose.RotateSegmentOffset(seg.m, offset);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        pose.pos.component[axis] = (sint16)(pose.pos.component[axis] + (uint16)seg.t[axis]);
    }
}

struct HankActor
{
    ObjectSlot &actor_slot;
    ObjectRenderState &render;
    HankBehavior &behavior;

    explicit HankActor(ObjectSlot &slot) : actor_slot(slot), render(slot.state.render), behavior(slot.state.behavior.hank)
    {
    }

    uint32 LoadConfiguration(uint32 resource, HankSettings &settings, HankPlacement *placement);
    void SelectAnimation(uint32 animation, uint32 preserve);
    uint32 UpdateAnimation(uint32 selector);
    uint32 AnimationReady();
    void FinishAnimation();
    uint32 TraceVertical(const HankFloor &surface, uint16 &floor, sint16 *relative_floor, uint32 guest_stack);
    uint32 SnapFloor(uint32 guest_stack);
    uint32 UpdateFloor(uint32 guest_stack);
    void EnterAttached();
    void EnterAttachment();
    void EnterPursuit();
    void EnterAlert();
    void EnterAttack();
    void EnterIdle();
    void EnterLeap();
    void EnterSpecial();
    void EnterFall();
    void EnterMove();
    void EnterStop();
    void EnterTurn();
    void EnterWait();
    void EnterRun();
    void EnterPause();
    void EnterHurt();
    void EnterKnockback(uint32 direction);
    void EnterDying();
    void EnterDeath();
    void EnterDeathTail();
    void EnterRemoved();
    void ChooseInitial(uint32 guest_stack);
    void ChooseHurt(uint32 forced, uint32 guest_stack);
    void Initialize(uint32 guest_stack);
    static void NotifyEnable(LevelPlacement *owner, uint32 guest_stack);
    static void NotifyDisable(LevelPlacement *owner, uint32 guest_stack);
    uint32 ClampBounds(const MovementBounds *bounds);
    void SpawnDeath(const HankDeath *settings, uint32 guest_stack);
    void ChooseDeath(uint32 primary, uint32 secondary, uint32 guest_stack);
    uint32 AnimationMatches(const HankAnimationRanges &ranges);
    uint32 ProbeMove(uint32 distance, const MovementBounds *bounds, uint32 guest_stack);
    uint32 DistanceSquared(const sint16 (&delta)[3]);
    uint32 AtOrigin(uint32 include_height);
    static bool SampleAhead(uint32 channel, const PathCursor &initial, uint32 count, sint16 (&output)[4]);
    uint32 TurnToward(uint32 target, uint32 step, uint32 tolerance);
    void UpdateAttached(uint32 guest_stack);
    void UpdateAttachment(uint32 guest_stack);
    void UpdatePursuit(uint32 guest_stack);
    void UpdateAlert(uint32 guest_stack);
    void ChooseAfterAnimation();
    void UpdateWait(uint32 guest_stack);
    void UpdateIdle(uint32 guest_stack);
    void UpdateShooter(uint32 guest_stack);
    static void PlayerOffset(sint16 (&output)[3], uint32 scale);
    void UpdateLeap(GameProgress *game, uint32 guest_stack);
    void UpdateFall(GameProgress *game, uint32 guest_stack);
    void UpdateMove(uint32 guest_stack);
    void UpdateStop(uint32 guest_stack);
    void UpdateTurn(uint32 guest_stack);
    void UpdateReturn(uint32 guest_stack);
    void UpdateRun(uint32 guest_stack);
    void UpdatePause(uint32 guest_stack);
    void UpdateHurt(uint32 guest_stack);
    void UpdateKnockback(uint32 guest_stack);
    void UpdateDying(uint32 guest_stack);
    void UpdateDeath(uint32 guest_stack);
    void UpdateDeathTail(uint32 guest_stack);
    void UpdateRemoved(uint32 guest_stack);
    void Update(GameProgress *game, uint32 guest_stack);
    void Damage(uint32 guest_stack);
    void Contact(GameProgress *game, uint32 guest_stack);
    void Command(const LevelPropertyKey &command);
};

struct HankFieldReader
{
    HankActor &subject;
    LevelCommandCursor command;
    uint16 section;
    bool remaining;

    HankFieldReader(HankActor &actor, uint32 address) : subject(actor), command(address), remaining(true)
    {
    }

    HankAnimationRanges ReadRanges(sint32 bytes) const
    {
        HankAnimationRanges ranges;
        ranges.entries = (const HankAnimationRange *)command.parameters.values;
        ranges.available = command.parameters.available / 3;
        ranges.count = (sint16)(bytes / 6);
        return ranges;
    }

    uint32 NextField();
    void LoadCore(HankCore &settings);
    void LoadIdle(HankIdle &settings);
    void LoadPursuit(HankPursuit &settings);
    void LoadAttack(HankAttack &settings);
    void LoadLeap(HankLeap &settings);
    void LoadSpecial(HankSpecial &settings);
    void LoadShooter(HankShooter &settings);
    void LoadHurt(HankHurt &settings);
    void LoadMove(HankMove &settings);
    void LoadRun(HankRun &settings);
    void LoadDeath(HankDeath &settings, HankPlacement *placement);
    void LoadAnimationList(HankAnimation &settings);
    void LoadBounds(HankFloor &settings);
};

uint32 HankBehavior::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, const StateEventPayload &event_data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    if (message == 5)
    {
        if (!event_data.placement)
            return 1;
        LevelPlacement &entry = LevelPlacement::Checked(event_data.placement);
        if (entry.custom_data != 0)
        {
            HankPlacement &placement = entry.HankState();
            if (placement.initial_mode == 1)
                placement.initial_mode = 2;
        }
        return 1;
    }
    if (message - 1 >= 3 && message != 7 && message != 8 && message != 0x7e4 && message != 9)
        return 0;
    HankActor hank(ObjectSlot::Checked(event_slot));
    switch (message)
    {
        case 1:
            hank.Initialize(frame);
            break;
        case 2:
            hank.Update(game, frame);
            break;
        case 3:
            hank.Contact(game, frame);
            break;
        case 7:
        {
            HankShooter *special = hank.behavior.GetShooter();
            if (special != 0)
                HankActor::NotifyDisable(special->linked_placement, frame);
            break;
        }
        case 8:
        case 0x7e4:
            hank.Damage(frame);
            break;
        case 9:
            if (event_data.value)
                hank.Command(ScriptCommand<LevelPropertyKey>(event_data.value));
            break;
        default:
            return 0;
    }
    return 1;
}

uint32 HankFieldReader::NextField()
{
    FUNCTION_MARKER(0x00000140, "G3L_33");
    if (command.Next() == 0)
    {
        remaining = false;
        return 0;
    }
    if ((uint32)command.kind - 0x42 < 0xd)
    {
        section = command.kind;
        command.kind = 0xffff;
        return 0;
    }
    return 1;
}

void HankFieldReader::LoadCore(HankCore &settings)
{
    FUNCTION_MARKER(0x000001cc, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Core];
    if (initial == 0)
    {
        uint32 channel = subject.actor_slot.FindPositionTrack();
        settings.channel = channel;
        if (channel == 0)
        {
            while (NextField() != 0)
            {
            }
            return;
        }
        settings.cursor.ResetVector(channel);
        const VectorPathKey &start_key = PathChannel::FromLevel(channel).VectorKey(0);
        uint32 own = (uint16)subject.render.pose.pos.xyz.x;
        uint32 origin = (uint16)start_key.sample.xyz.x;
        settings.origin.xyz.x = (sint16)(own - origin);
        own = (uint16)subject.render.pose.pos.xyz.y;
        origin = (uint16)start_key.sample.xyz.y;
        settings.origin.xyz.y = (sint16)(own - origin);
        own = (uint16)subject.render.pose.pos.xyz.z;
        origin = (uint16)start_key.sample.xyz.z;
        settings.interval = 0xf;
        settings.proj_factor = 0x800;
        settings.distance_step = 0x28;
        settings.look_ahead = 5;
        settings.tolerance = 0x38;
        settings.idle_anim = 0;
        settings.return_anim = -1;
        settings.movement_anim = -1;
        settings.movement_selector = -1;
        settings.turn_step = 0x50;
        settings.rot_step = 0x50;
        settings.move_ranges.count = 0;
        settings.turn_ranges.count = 0;
        settings.slot_mode = -1;
        settings.free_turn = 0;
        settings.origin.xyz.z = (sint16)(own - origin);
        subject.behavior.sections[HankBehavior::Core] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Core] = HankBehavior::PlacementOverride;
    do
    {
        sint32 kind = (sint16)(command.kind - 0x2f);
        switch (kind)
        {
            case 0:
                settings.interval = command.parameters[0];
                break;
            case 2:
            {
                sint32 value = command.parameters[0] * 4096 / 3600;
                settings.turn_step = (sint16)value;
            }
            break;
            case 0x20:
            {
                sint32 value = command.parameters[0] * 4096 / 100;
                settings.proj_factor = (sint16)value;
            }
            break;
            case 0x22:
                settings.idle_anim = command.parameters[0];
                settings.movement_anim = command.parameters[1];
                if ((sint16)command.size >= 5)
                    settings.return_anim = command.parameters[2];
                break;
            case 0x32:
                settings.movement_selector = command.parameters[0];
                break;
            case 0x36:
                settings.distance_step = command.parameters[0];
                break;
            case 0x37:
            {
                sint32 value = command.parameters[0] * 4096 / 3600;
                settings.rot_step = (sint16)value;
            }
            break;
            case 0x50:
            case 0x51:
            {
                sint32 bytes = kind == 0x50 ? (sint16)command.size : -(sint16)command.size;
                settings.move_ranges = ReadRanges(bytes);
            }
            break;
            case 0x56:
            case 0x57:
            {
                sint32 bytes = kind == 0x56 ? (sint16)command.size : -(sint16)command.size;
                settings.turn_ranges = ReadRanges(bytes);
            }
            break;
            case 0x6b:
                settings.slot_mode = command.parameters[0];
                break;
            case 0x77:
                settings.free_turn = 1;
                break;
            case 0x7c:
                settings.look_ahead = command.parameters[0];
                break;
            case 0x7d:
            {
                sint32 value = command.parameters[0] * 4096 / 3600;
                settings.tolerance = (sint16)value;
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadIdle(HankIdle &settings)
{
    FUNCTION_MARKER(0x00000584, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Idle];
    if (initial == 0)
    {
        settings.base_anim = 0;
        settings.alternatives[2] = -1;
        settings.alternatives[1] = -1;
        settings.alternatives[0] = -1;
        settings.interval = 0xb4;
        settings.timeout = 0x1e;
        settings.limit = 0xb4;
        settings.probability = 0;
        settings.thresholds[0] = 0;
        settings.thresholds[1] = 0;
        settings.thresholds[2] = 0;
        uint32 heading = (uint16)subject.render.pose.angles.euler.z;
        settings.turn_step = 0x28;
        settings.alert_enabled = 0;
        settings.alert_anim = -1;
        settings.heading = (sint16)heading;
        subject.behavior.sections[HankBehavior::Idle] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Idle] = HankBehavior::PlacementOverride;
    do
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 0x29:
                settings.limit = command.parameters[0];
                break;
            case 0x31:
                settings.turn_step = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x51:
            {
                uint32 value = (uint16)command.parameters[0];
                uint32 bytes = command.size;
                settings.base_anim = (sint16)value;
                sint32 count = (sint16)bytes >> 1;
                if (count >= 2)
                    settings.alternatives[0] = command.parameters[1];
                if (count >= 3)
                    settings.alternatives[1] = command.parameters[2];
                if (count >= 4)
                    settings.alternatives[2] = command.parameters[3];
                if (count >= 5)
                    settings.alert_anim = command.parameters[4];
            }
            break;
            case 0x62:
                settings.timeout = command.parameters[0];
                break;
            case 0x63:
            {
                sint32 value = command.parameters[0] * 4096 / 100;
                settings.probability = (sint16)value;
                value = command.parameters[1] * 4096 / 100;
                settings.thresholds[0] = (sint16)value;
                value += command.parameters[2] * 4096 / 100;
                settings.thresholds[1] = (sint16)value;
                value += command.parameters[3] * 4096 / 100;
                settings.thresholds[2] = (sint16)value;
            }
            break;
            case 0x64:
                settings.interval = command.parameters[0];
                break;
            case 0x78:
                settings.alert_enabled = 1;
                break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadPursuit(HankPursuit &settings)
{
    FUNCTION_MARKER(0x000008a4, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Pursuit];
    if (initial == 0)
    {
        settings.release_squared = 0x5f5e10;
        settings.animation = -1;
        settings.interval = 0xf;
        settings.threshold = 10;
        settings.turn_step = 0x28;
        settings.approach_sq = 0x3d0900;
        settings.alternate_anim = 0;
        settings.ranges.count = 0;
        subject.behavior.sections[HankBehavior::Pursuit] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Pursuit] = HankBehavior::PlacementOverride;
    do
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.approach_sq = (distance * distance);
                distance = command.parameters[1];
                settings.release_squared = (distance * distance);
            }
            break;
            case 0x2f:
                settings.interval = command.parameters[0];
                break;
            case 0x31:
                settings.turn_step = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x32:
                settings.threshold = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x51:
                settings.alternate_anim = command.parameters[0];
                if ((sint16)command.size >= 4)
                    settings.animation = command.parameters[1];
                break;
            case 0x85:
            case 0x86:
            {
                sint32 bytes = kind == 0x85 ? (sint16)command.size : -(sint16)command.size;
                settings.ranges = ReadRanges(bytes);
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadAttack(HankAttack &settings)
{
    FUNCTION_MARKER(0x00000b30, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Attack];
    if (initial == 0)
    {
        settings.radius_squared = 0xf4240;
        settings.alternative = -1;
        settings.angle_limit = 2;
        settings.animation = 0;
        settings.interval = 0;
        subject.behavior.sections[HankBehavior::Attack] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Attack] = HankBehavior::PlacementOverride;
    do
    {
        switch ((sint16)command.kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.radius_squared = (distance * distance);
            }
            break;
            case 0x33:
                settings.angle_limit = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x51:
                settings.animation = command.parameters[0];
                settings.alternative = command.parameters[1];
                break;
            case 0x5e:
                settings.interval = command.parameters[0];
                break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadLeap(HankLeap &settings)
{
    FUNCTION_MARKER(0x00000c9c, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Leap];
    if (initial == 0)
    {
        settings.maximum_sq = 0x3d0900;
        settings.minimum_sq = 0xf4240;
        settings.angle_limit = 0x4;
        settings.turn_limit = 0x155;
        settings.maximum_turn = 0x28;
        settings.lifetime = 0x96;
        settings.maximum_climb = 0xa;
        settings.acceleration = 0x5;
        settings.descent_threshold = 0xc8;
        settings.offset.xyz.z = 0x320;
        settings.resource = 0x0;
        settings.animation = 0x0;
        settings.interval = 0x0;
        settings.forward_speed = 0x32;
        settings.climb_threshold = 0x32;
        settings.offset.xyz.x = 0x0;
        settings.offset.xyz.y = 0x0;
        settings.trigger = 0x0;
        settings.bone = 0x0;
        subject.behavior.sections[HankBehavior::Leap] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Leap] = HankBehavior::PlacementOverride;
    do
    {
        switch ((sint16)(command.kind - 1))
        {
            case 0:
            {
                sint32 distance = command.parameters[0];
                settings.minimum_sq = (distance * distance);
                distance = command.parameters[1];
                settings.maximum_sq = (distance * distance);
            }
            break;
            case 0x51:
            {
                uint32 data = command.payload;
                uint32 resource = level_res.FindByCommandName(data);
                settings.resource = resource;
            }
            break;
            case 0xc:
                settings.lifetime = command.parameters[0];
                break;
            case 0x50:
                settings.animation = command.parameters[0];
                break;
            case 0x52:
                settings.forward_speed = command.parameters[0];
                break;
            case 0x55:
                settings.maximum_climb = command.parameters[0];
                break;
            case 0x56:
                settings.acceleration = command.parameters[0];
                break;
            case 0x57:
                settings.descent_threshold = command.parameters[0];
                break;
            case 0x58:
                settings.climb_threshold = command.parameters[0];
                break;
            case 0x5a:
                settings.trigger = command.parameters[0];
                break;
            case 0x5b:
                settings.bone = command.parameters[0];
                break;
            case 0x5d:
                settings.interval = command.parameters[0];
                break;
            case 0x32:
                settings.angle_limit = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x53:
                settings.turn_limit = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x54:
                settings.maximum_turn = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x59:
            {
                command.parameters.CopyVector(settings.offset.component);
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadSpecial(HankSpecial &settings)
{
    FUNCTION_MARKER(0x00000fcc, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Special];
    if (initial == 0)
    {
        settings.maximum_sq = 0x3d0900;
        settings.angle_limit = 0x4;
        settings.offset.xyz.z = 0x320;
        settings.speed = 0x50;
        settings.maximum_distance = 0x7d00;
        settings.spin_axis = 0x2;
        settings.resource = 0x0;
        settings.minimum_sq = 0xf4240;
        settings.animation = 0x0;
        settings.interval = 0x0;
        settings.offset.xyz.x = 0x0;
        settings.offset.xyz.y = 0x0;
        settings.trigger = 0x0;
        settings.bone = 0x0;
        settings.gravity = 0x0;
        settings.prediction_scale = 0x0;
        settings.minimum_distance = 0x0;
        settings.spin = 0x0;
        subject.behavior.sections[HankBehavior::Special] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Special] = HankBehavior::PlacementOverride;
    do
    {
        switch ((sint16)command.kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.minimum_sq = (distance * distance);
                distance = command.parameters[1];
                settings.maximum_sq = (distance * distance);
                if ((sint16)command.size >= 5)
                {
                    settings.minimum_distance = command.parameters[2];
                    if ((sint16)command.size >= 7)
                        settings.maximum_distance = command.parameters[3];
                }
            }
            break;
            case 0x52:
            {
                uint32 data = command.payload;
                uint32 resource = level_res.FindByCommandName(data);
                settings.resource = resource;
            }
            break;
            case 0x51:
                settings.animation = command.parameters[0];
                break;
            case 0x76:
                settings.gravity = command.parameters[0];
                break;
            case 0x5b:
                settings.trigger = command.parameters[0];
                break;
            case 0x5c:
                settings.bone = command.parameters[0];
                break;
            case 0x9d:
                settings.speed = command.parameters[0];
                break;
            case 0x5e:
                settings.interval = command.parameters[0];
                break;
            case 0xa0:
                settings.spin_axis = command.parameters[0];
                break;
            case 0x89:
                settings.speed = (sint16)(0 - (uint16)command.parameters[0]);
                break;
            case 0x33:
                settings.angle_limit = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x55:
                settings.spin = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x5a:
            {
                command.parameters.CopyVector(settings.offset.component);
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadShooter(HankShooter &settings)
{
    FUNCTION_MARKER(0x00001364, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Shooter];
    if (initial == 0)
    {
        LevelPlacement *owner = subject.render.placement;
        const PlacementGroup *table = LevelPlacement::Checked(owner).grp;
        LevelPlacement *target = 0;
        if (table != 0)
        {
            const PlacementGroup &grp = *table;
            for (sint32 index = 0; index < (sint32)grp.count; ++index)
            {
                LevelPlacement *candidate = grp.members[index];
                if (candidate == owner)
                    continue;
                uint32 resource = LevelPlacement::Checked(candidate).resource;
                uint32 name = level_res.Resource(resource)->behavior_name;
                if (memcmp(level_res.Name(name), shooter_name, 8) == 0)
                {
                    target = candidate;
                    break;
                }
            }
        }
        if (target == 0)
        {
            while (NextField() != 0)
            {
            }
            return;
        }
        settings.linked_placement = target;
        settings.maximum_sq = 0x3d0900;
        settings.angle_limit = 10;
        settings.minimum_sq = 0xf4240;
        settings.animation = 0;
        settings.interval = 0;
        settings.duration = 0;
        subject.behavior.sections[HankBehavior::Shooter] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Shooter] = HankBehavior::PlacementOverride;
    do
    {
        switch ((sint16)command.kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.minimum_sq = (distance * distance);
                distance = command.parameters[1];
                settings.maximum_sq = (distance * distance);
            }
            break;
            case 0x33:
                settings.angle_limit = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x51:
                settings.animation = command.parameters[0];
                break;
            case 0x5d:
                settings.duration = command.parameters[0];
                break;
            case 0x5e:
                settings.interval = command.parameters[0];
                break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadHurt(HankHurt &settings)
{
    FUNCTION_MARKER(0x000015e4, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Hurt];
    if (initial == 0)
    {
        {
            settings.origin = subject.render.pose.pos;
        }
        settings.knockback_anim = -1;
        settings.hurt_anim = -1;
        settings.initial_vel = 0;
        uint32 desc = player_lifecycle.default_slot.state.render.resource;
        level_res.Resource(desc);
        sint16 gravity = player_lifecycle.asset.runtime.tuning.physics.gravity;
        settings.limit = 0;
        settings.enabled = 0;
        settings.acceleration = gravity;
        subject.behavior.sections[HankBehavior::Hurt] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Hurt] = HankBehavior::PlacementOverride;
    settings.relocate = 0;
    do
    {
        switch ((sint16)(command.kind - 0x5f))
        {
            case 0:
            {
                command.parameters.CopyVector(settings.origin.component);
            }
                settings.relocate = 1;
                break;
            case 8:
                settings.hurt_anim = command.parameters[0];
                break;
            case 0xc:
                settings.knockback_anim = command.parameters[0];
                break;
            case 0xd:
                settings.acceleration = command.parameters[0];
                break;
            case 0xe:
                settings.initial_vel = command.parameters[0];
                break;
            case 0xf:
                settings.enabled = 1;
                break;
            case 0x14:
                settings.limit = command.parameters[0];
                break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadMove(HankMove &settings)
{
    FUNCTION_MARKER(0x0000178c, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Move];
    if (initial == 0)
    {
        settings.approach_sq = 0x3d0900;
        settings.release_squared = 0x5f5e10;
        settings.distance_step = 0x32;
        settings.turn_step = 0x50;
        settings.stop_sq = 0x9c400;
        settings.resume_sq = 0x15f900;
        settings.walk_anim = 0x0;
        settings.wait_anim = -1;
        settings.turn_anim = -1;
        settings.stop_anim = -1;
        settings.selector = -1;
        settings.die_on_block = 0x0;
        settings.turn_enabled = 0x0;
        {
            settings.origin = subject.render.pose.pos;
        }
        settings.bounds = 0x0;
        settings.motion_ranges.count = 0x0;
        settings.turn_ranges.count = 0x0;
        settings.interval = 0x0;
        settings.return_interval = -1;
        subject.behavior.sections[HankBehavior::Move] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Move] = HankBehavior::PlacementOverride;
    do
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.stop_sq = (distance * distance);
            }
                {
                    sint32 distance = command.parameters[1];
                    settings.resume_sq = (distance * distance);
                }
                {
                    sint32 distance = command.parameters[2];
                    settings.approach_sq = (distance * distance);
                }
                {
                    sint32 distance = command.parameters[3];
                    settings.release_squared = (distance * distance);
                }
                break;
            case 0x51:
                settings.walk_anim = command.parameters[0];
                if ((sint16)command.size >= 3)
                {
                    settings.stop_anim = command.parameters[1];
                    if ((sint16)command.size >= 5)
                    {
                        settings.turn_anim = command.parameters[2];
                        if ((sint16)command.size >= 7)
                            settings.wait_anim = command.parameters[3];
                    }
                }
                break;
            case 0x31:
                settings.turn_step = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x50:
                settings.distance_step = command.parameters[0];
                break;
            case 0x61:
                settings.selector = command.parameters[0];
                break;
            case 0x5e:
                settings.interval = command.parameters[0];
                break;
            case 0x9a:
                settings.return_interval = command.parameters[0];
                break;
            case 0x74:
                settings.die_on_block = 1;
                break;
            case 0x77:
                settings.turn_enabled = 1;
                break;
            case 0x28:
                settings.bounds = command.payload;
                break;
            case 0x7f:
            case 0x80:
            {
                sint32 bytes = kind == 0x7f ? (sint16)command.size : -(sint16)command.size;
                settings.motion_ranges = ReadRanges(bytes);
            }
            break;
            case 0x85:
            case 0x86:
            {
                sint32 bytes = kind == 0x85 ? (sint16)command.size : -(sint16)command.size;
                settings.turn_ranges = ReadRanges(bytes);
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadRun(HankRun &settings)
{
    FUNCTION_MARKER(0x00001bcc, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Run];
    if (initial == 0)
    {
        settings.pause_sq = 0xf4240;
        settings.resume_sq = 0x15f900;
        settings.distance_step = 0x32;
        settings.turn_step = 0x50;
        settings.minimum_sq = 0x0;
        settings.run_anim = 0x0;
        settings.pause_anim = -1;
        settings.selector = -1;
        settings.pause_enabled = 0x0;
        {
            settings.origin = subject.render.pose.pos;
        }
        settings.bounds = 0;
        settings.movement_ranges.count = 0;
        settings.turn_ranges.count = 0;
        subject.behavior.sections[HankBehavior::Run] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Run] = HankBehavior::PlacementOverride;
    do
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 1:
            {
                sint32 distance = command.parameters[0];
                settings.minimum_sq = (distance * distance);
            }
                {
                    sint32 distance = command.parameters[1];
                    settings.pause_sq = (distance * distance);
                }
                {
                    sint32 distance = command.parameters[2];
                    settings.resume_sq = (distance * distance);
                }
                break;
            case 0x51:
                settings.run_anim = command.parameters[0];
                if ((sint16)command.size >= 3)
                    settings.pause_anim = command.parameters[1];
                break;
            case 0x31:
                settings.turn_step = (sint16)(command.parameters[0] * 4096 / 3600);
                break;
            case 0x50:
                settings.distance_step = command.parameters[0];
                break;
            case 0x61:
                settings.selector = command.parameters[0];
                break;
            case 0x77:
                settings.pause_enabled = 1;
                break;
            case 0x28:
                settings.bounds = command.payload;
                break;
            case 0x7f:
            case 0x80:
            {
                sint32 bytes = kind == 0x7f ? (sint16)command.size : -(sint16)command.size;
                settings.movement_ranges = ReadRanges(bytes);
            }
            break;
            case 0x85:
            case 0x86:
            {
                sint32 bytes = kind == 0x85 ? (sint16)command.size : -(sint16)command.size;
                settings.turn_ranges = ReadRanges(bytes);
            }
            break;
        }
    } while (NextField() != 0);
}

void HankFieldReader::LoadDeath(HankDeath &settings, HankPlacement *placement)
{
    FUNCTION_MARKER(0x00001eec, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Death];
    if (initial == 0)
    {
        settings.dying_anim = -1;
        settings.alternate_anim = -1;
        settings.death_anim = -1;
        settings.tail_anim = -1;
        settings.respawn_delay = -1;
        settings.health = 0x0;
        settings.contact_enabled = 0x0;
        settings.vulnerability_ranges.count = 0x0;
        settings.damage_ranges.count = 0x0;
        settings.effect_res = 0x0;
        settings.random_range = 0x0;
        settings.selector = 0x0;
        settings.radius = 0x0;
        subject.behavior.sections[HankBehavior::Death] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Death] = HankBehavior::PlacementOverride;
    sint32 res_count = 0;
    sint32 vector_count = 0;
    sint32 idx_count = 0;
    do
    {
        sint32 kind = (sint16)command.kind;
        switch (kind)
        {
            case 0x51:
                settings.death_anim = command.parameters[0];
                settings.dying_anim = command.parameters[1];
                if ((sint16)command.size >= 5)
                {
                    settings.alternate_anim = command.parameters[2];
                    if ((sint16)command.size >= 7)
                        settings.tail_anim = command.parameters[3];
                }
                break;
            case 2:
                settings.selector = command.parameters[0];
                if ((sint16)command.size >= 3)
                    settings.random_range = command.parameters[1];
                break;
            case 0x68:
                settings.respawn_delay = command.parameters[0];
                break;
            case 0x69:
                if (placement)
                {
                    if (!placement->health_loaded)
                    {
                        placement->health.current = (uint16)command.parameters[0];
                        placement->health.initial = (uint16)command.parameters[1];
                        placement->health_loaded = true;
                    }
                    settings.health = &placement->health;
                }
                break;
            case 0x6a:
                settings.contact_enabled = 1;
                break;
            case 0x9c:
                settings.radius = command.parameters[0];
                break;
            case 0x7a:
            case 0x7b:
            {
                sint32 bytes = kind == 0x7a ? (sint16)command.size : -(sint16)command.size;
                settings.damage_ranges = ReadRanges(bytes);
            }
            break;
            case 0x7c:
            case 0x7d:
            {
                sint32 bytes = kind == 0x7c ? (sint16)command.size : -(sint16)command.size;
                settings.vulnerability_ranges = ReadRanges(bytes);
            }
            break;
            case 0x7e:
            {
                uint32 data = command.payload;
                uint32 resource = level_res.FindByCommandName(data);
                settings.effect_res = resource;
            }
            break;
            case 0x52:
            {
                uint32 bytes = command.size;
                uint32 data = command.payload;
                res_count = (sint16)bytes >> 3;
                settings.name = data;
            }
            break;
            case 0x5a:
            {
                uint32 bytes = command.size;
                uint32 data = command.payload;
                settings.position = data;
                vector_count = (sint16)bytes / 6;
            }
            break;
            case 0x5c:
            {
                uint32 bytes = command.size;
                uint32 data = command.payload;
                idx_count = (sint16)bytes >> 1;
                settings.bone = data;
            }
            break;
        }
    } while (NextField() != 0);
    sint32 count = res_count < vector_count ? res_count : vector_count;
    if (idx_count < count)
        count = idx_count;
    if (count < 0)
        count = 0;
    settings.effect_count = (sint16)count;
}

void HankFieldReader::LoadAnimationList(HankAnimation &settings)
{
    FUNCTION_MARKER(0x00002348, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::AnimationList];
    if (initial == 0)
    {
        settings.commands = command.next_address;
        while (NextField() != 0)
        {
        }
        if (remaining)
            settings.stop_tag = section;
        else
            settings.stop_tag = 0xffff;
        subject.behavior.sections[HankBehavior::AnimationList] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
    {
        subject.behavior.sections[HankBehavior::AnimationList] = HankBehavior::PlacementOverride;
        while (NextField() != 0)
        {
        }
    }
}

void HankFieldReader::LoadBounds(HankFloor &settings)
{
    FUNCTION_MARKER(0x0000240c, "G3L_33");
    uint32 initial = subject.behavior.sections[HankBehavior::Bounds];
    if (initial == 0)
    {
        settings.upper_offset = 9000;
        settings.climb_step = 8000;
        settings.minimum_height = -32000;
        settings.lower_offset = -9000;
        settings.acceleration = -9000;
        subject.behavior.sections[HankBehavior::Bounds] = HankBehavior::ResourceDefaults;
    }
    else if (initial == HankBehavior::ResourceDefaults)
        subject.behavior.sections[HankBehavior::Bounds] = HankBehavior::PlacementOverride;
    do
    {
        switch ((sint16)command.kind)
        {
            case 0x6c:
                settings.acceleration = command.parameters[0];
                break;
            case 0x92:
                settings.upper_offset = command.parameters[0];
                break;
            case 0x93:
                settings.lower_offset = command.parameters[0];
                break;
            case 0x94:
                settings.climb_step = command.parameters[0];
                break;
            case 0xa2:
            {
                uint32 z = (uint16)subject.render.pose.pos.xyz.z;
                uint32 offset = (uint16)command.parameters[0];
                settings.minimum_height = (sint16)(z + offset);
            }
            break;
        }
    } while (NextField() != 0);
}

uint32 HankActor::LoadConfiguration(uint32 resource, HankSettings &settings, HankPlacement *placement)
{
    FUNCTION_MARKER(0x00002564, "G3L_33");
    HankFieldReader reader(*this, resource);
    for (;;)
    {
        reader.NextField();
        if (!reader.remaining)
            return reader.command.next_address;
        sint32 kind = (sint16)reader.command.kind;
        if (kind == -1)
            break;
        if (kind == 0x98)
            behavior.include_height = 1;
        else if (kind == 0x9b)
        {
            sint32 distance = reader.command.parameters[0];
            behavior.activation_distance_sq = (distance * distance);
        }
    }
    for (;;)
    {
        sint32 kind = (sint16)(reader.section - 0x42);
        switch (kind)
        {
            case 0:
                reader.LoadCore(settings.core);
                break;
            case 1:
                reader.LoadIdle(settings.idle);
                break;
            case 2:
                reader.LoadPursuit(settings.pursuit);
                break;
            case 3:
                reader.LoadAttack(settings.attack);
                break;
            case 4:
                reader.LoadLeap(settings.leap);
                break;
            case 5:
                reader.LoadSpecial(settings.special);
                break;
            case 6:
                reader.LoadShooter(settings.shooter);
                break;
            case 7:
                reader.LoadHurt(settings.hurt);
                break;
            case 8:
                reader.LoadMove(settings.move);
                break;
            case 9:
                reader.LoadDeath(settings.death, placement);
                break;
            case 0xa:
                reader.LoadAnimationList(settings.animation);
                break;
            case 0xb:
                reader.LoadRun(settings.run);
                break;
            case 0xc:
                reader.LoadBounds(settings.bounds);
                break;
            default:
                reader.remaining = false;
                break;
        }
        if (!reader.remaining)
            return reader.command.next_address;
    }
}

void HankActor::SelectAnimation(uint32 animation, uint32 preserve)
{
    FUNCTION_MARKER(0x000027ec, "G3L_33");
    HankAnimation *script = behavior.GetAnimationList();
    if ((sint16)animation < 1000)
    {
        render.pose.animation = (uint16)animation;
        if (script != 0)
            script->sequences = 0;
        render.pose.frame = 0;
        return;
    }
    uint32 sel = animation - 1000;
    if (script == 0)
    {
        render.pose.animation = (uint16)sel;
        render.pose.frame = 0;
        return;
    }
    LevelCommandCursor command(script->commands);
    sint32 index = (sint16)sel;
    for (sint32 count = 0; count <= index; ++count)
    {
        uint16 stop = script->stop_tag;
        if (command.Find(0x81, stop) == 0)
        {
            render.pose.animation = 0;
            render.pose.frame = 0;
            script->sequences = 0;
            return;
        }
    }
    uint32 keep = preserve & 1;
    script->finish_mode = 0;
    script->index = 0;
    script->completed = 0;
    script->finish_requested = 0;
    uint32 bytes = command.size;
    script->loop_end = -1;
    script->loop_start = -1;
    script->trigger = -1;
    script->vibration = 0;
    script->sequences = command.parameters.values;
    script->preceding_words = (command.payload - level_res.file.address) / sizeof(sint16);
    script->available_words = command.parameters.available;
    script->count = (sint16)((sint16)bytes >> 1);
    while (command.Next() != 0)
    {
        sint32 kind = (sint16)command.kind;
        uint32 kind_bits = command.kind;
        if (kind == 0x81 || kind_bits - 0x42 < 0xd)
            break;
        switch ((sint16)(kind_bits - 0x82))
        {
            case 0:
                script->loop_start = command.parameters[0];
                script->loop_end = command.parameters[1];
                {
                    uint32 end = (uint16)command.parameters[2];
                    script->repeat_count = (sint16)end;
                    script->remaining = (sint16)end;
                }
                break;
            case 2:
                if (keep != 0)
                    script->index = command.parameters[0];
                break;
            case 0xa:
                script->finish_mode = 1;
                break;
            case 0xb:
                script->finish_mode = 2;
                break;
            case 0x15:
                script->trigger = command.parameters[0];
                break;
            case 0x2b:
                script->vibration = (const HankVibration *)command.parameters.values;
                script->vibration_words = command.parameters.available;
                break;
        }
    }
    uint32 sequence = script->CurrentAnimation();
    render.pose.frame = 0;
    render.pose.animation = (uint16)sequence;
    render.pose.frame = 0;
}

uint32 HankActor::UpdateAnimation(uint32 selector)
{
    FUNCTION_MARKER(0x00002a1c, "G3L_33");
    uint32 flags = render.render_flags;
    render.render_flags = flags & 0xffffffef;
    render.AdvanceAnimationByDistanceOrTime((uint32)(sint16)selector);
    HankAnimation *script = behavior.GetAnimationList();
    if (script == 0 || script->sequences == 0)
        return 1;
    if (script->vibration != 0)
    {
        sint32 current = script->index;
        const HankVibration &cue = script->VibrationCue();
        sint32 trigger = cue.index;
        if (current == trigger)
        {
            sint32 phase = render.pose.frame;
            sint32 sound_phase = cue.frame;
            if (phase == sound_phase)
            {
                uint32 mode = (uint32)cue.mode;
                sint32 percent = cue.percent;
                uint32 strength = (uint32)(sint16)((percent * 4096) / 100);
                pad_vibration.StartSpatialEffect(mode, strength, (uint32)cue.scale, render, (uint32)cue.radius, (uint32)cue.inner_radius, false);
            }
        }
    }
    flags = render.render_flags;
    if ((flags & 0x10) == 0)
        script->completed = 0;
    else
    {
        uint32 mode = behavior.mode;
        if (mode == 8)
            behavior.GetLeap()->fired = 0;
        else if (mode == 9)
            behavior.GetSpecial()->fired = 0;
        sint32 current = script->index;
        sint32 end = script->loop_end;
        bool repeat = false;
        if (current == end && script->finish_requested == 0)
        {
            if (script->repeat_count <= 0)
                repeat = true;
            else
            {
                uint32 counter = (uint16)script->remaining - 1;
                script->remaining = (sint16)counter;
                repeat = (sint16)counter > 0;
            }
        }
        if (repeat)
            script->index = script->loop_start;
        else
        {
            uint32 next = (uint16)script->index;
            sint32 count = script->count;
            ++next;
            script->index = (sint16)next;
            sint32 index = (sint16)next;
            if (index >= count)
            {
                uint32 reset = (uint16)script->repeat_count;
                script->finish_requested = 0;
                script->completed = 1;
                script->index = 0;
                script->remaining = (sint16)reset;
            }
            else if (index == script->loop_start && script->finish_requested != 0)
            {
                sint32 kind = script->finish_mode;
                bool finish = kind == 1;
                if (kind == 2)
                {
                    uint32 resume = (uint16)script->loop_end + 1;
                    if ((sint16)resume < count)
                        script->index = (sint16)resume;
                    else
                        finish = true;
                }
                if (finish)
                {
                    script->finish_requested = 0;
                    script->completed = 1;
                    script->index = 0;
                }
            }
        }
        uint32 animation = script->CurrentAnimation();
        render.pose.frame = 0;
        render.pose.animation = (uint16)animation;
    }
    return (uint32)script->completed;
}

uint32 HankActor::AnimationReady()
{
    FUNCTION_MARKER(0x00002cc4, "G3L_33");
    HankAnimation *script = behavior.GetAnimationList();
    if (script != 0 && script->sequences != 0)
        return (uint32)script->completed;
    return render.render_flags & 0x10;
}

void HankActor::FinishAnimation()
{
    FUNCTION_MARKER(0x00002cfc, "G3L_33");
    HankAnimation *script = behavior.GetAnimationList();
    if (script != 0 && script->sequences != 0)
        script->finish_requested = 1;
}

uint32 HankActor::TraceVertical(const HankFloor &surface, uint16 &floor, sint16 *relative_floor, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00002d28, "G3L_33");
    uint32 frame = guest_stack - 0x30;
    uint16 ray_start[3];
    uint16 ray_end[4];
    uint32 coord = (uint16)render.pose.pos.xyz.x;
    ray_end[0] = (uint16)(coord);
    ray_start[0] = (uint16)(coord);
    coord = (uint16)render.pose.pos.xyz.y;
    ray_end[1] = (uint16)(coord);
    ray_start[1] = (uint16)(coord);
    coord = (uint16)surface.height;
    uint32 low = (uint16)surface.upper_offset;
    ray_start[2] = (uint16)(coord + low);
    coord = (uint16)surface.height;
    uint32 high = (uint16)surface.lower_offset;
    ray_end[2] = (uint16)(coord + high);
    const TerrainHeader &world = level_res.Terrain(game_progress.level_bindings.Level().root);
    if (col_state.TraceObjectTerrain(world, ray_end, ray_start, &actor_slot, frame) == 0)
        return 0;
    floor = ray_end[2];
    if (relative_floor != 0)
    {
        uint32 height = ray_end[2];
        uint32 origin = (uint16)surface.height;
        *relative_floor = (sint16)(height - origin);
    }
    return 1;
}

uint32 HankActor::SnapFloor(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00002dfc, "G3L_33");
    uint32 frame = guest_stack - 0x28;
    HankFloor *settings = behavior.GetBounds();
    if (settings == 0)
        return 1;
    HankFloor &surface = *settings;
    uint16 floor;
    uint32 z = (uint16)render.pose.pos.xyz.z;
    surface.height = (sint16)z;
    if (TraceVertical(surface, floor, 0, frame) == 0)
        return 0;
    z = floor;
    surface.height = (sint16)z;
    render.pose.pos.xyz.z = (sint16)z;
    surface.velocity = (sint16)0;
    return 1;
}

uint32 HankActor::UpdateFloor(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00002e68, "G3L_33");
    uint32 frame = guest_stack - 0x30;
    HankFloor *settings = behavior.GetBounds();
    uint32 result = 1;
    if (settings == 0)
        return result;
    HankFloor &surface = *settings;
    uint16 ground;
    sint16 delta;
    if (TraceVertical(surface, ground, &delta, frame) == 0)
    {
        memcpy(render.pose.pos.component, render.prev_pose.pos.component, sizeof(render.pose.pos.component));
        if (TraceVertical(surface, ground, &delta, frame) == 0)
        {
            uint32 mode = behavior.mode;
            if (mode == 0x10 || mode == 0x12 || mode == 0x13)
                return 0;
            uint32 velocity = (uint16)surface.velocity;
            uint32 acceleration = (uint16)surface.acceleration;
            uint32 height = (uint16)surface.height;
            velocity += acceleration;
            height += velocity;
            surface.velocity = (sint16)velocity;
            surface.height = (sint16)height;
            render.pose.pos.xyz.z = (sint16)height;
            sint32 minimum = surface.minimum_height;
            if (minimum >= (sint16)height)
                ChooseDeath(0, 0, frame);
            return 0;
        }
        result = 0;
    }
    sint32 relative = delta;
    uint32 relative_half = (uint16)delta;
    if (relative == 0)
        surface.velocity = (sint16)0;
    else if (relative > 0)
    {
        sint32 step = surface.climb_step;
        uint32 step_half = (uint16)surface.climb_step;
        if (step < relative)
        {
            uint32 height = (uint16)surface.height;
            ground = (uint16)(height + step_half);
            surface.velocity = (sint16)step_half;
        }
        else
            surface.velocity = (sint16)relative_half;
    }
    else
    {
        uint32 velocity = (uint16)surface.velocity;
        uint32 acceleration = (uint16)surface.acceleration;
        uint32 height = (uint16)surface.height;
        velocity += acceleration;
        height += velocity;
        surface.velocity = (sint16)velocity;
        sint32 floor = (sint16)ground;
        if ((sint16)height < floor)
            surface.velocity = (sint16)relative_half;
        else
            ground = (uint16)height;
    }
    uint32 floor = ground;
    surface.height = (sint16)floor;
    render.pose.pos.xyz.z = (sint16)floor;
    return result;
}

void HankActor::EnterAttached()
{
    FUNCTION_MARKER(0x00003020, "G3L_33");
    uint32 previous = behavior.mode;
    HankCore *settings = behavior.GetCore();
    bool change = previous != 1;
    if (!change)
    {
        uint32 current = render.pose.animation;
        sint32 animation = settings->idle_anim;
        change = current != (uint32)animation;
    }
    if (change)
        SelectAnimation((uint32)settings->idle_anim, 0);
    behavior.mode = 0;
    settings->idle_elapsed = 0;
    settings->elapsed = 0;
    settings->moving = 0;
}

void HankActor::EnterAttachment()
{
    FUNCTION_MARKER(0x0000308c, "G3L_33");
    uint32 proj_seed = behavior.proj_seed;
    HankCore *core = behavior.GetCore();
    behavior.mode = 1;
    SelectAnimation((uint32)core->return_anim, 0);
    sint32 factor = core->proj_factor;
    SVECTOR position;
    position.vx = (sint16)((uint16)render.pose.pos.xyz.x - (uint16)core->origin.xyz.x);
    position.vy = (sint16)((uint16)render.pose.pos.xyz.y - (uint16)core->origin.xyz.y);
    position.vz = (sint16)((uint16)render.pose.pos.xyz.z - (uint16)core->origin.xyz.z);
    const PathChannel &path = PathChannel::FromLevel(core->channel);
    PathProjection match;
    if (factor <= 0)
    {
        match.Project(path, position, proj_seed);
        core->cursor = match.cursor;
    }
    else
        match.FindNearest(path, position, 1);
    if (factor <= 0 || factor >= 0x1000)
    {
        core->target.xyz.x = (sint16)((uint16)match.position.vx + (uint16)core->origin.xyz.x);
        core->target.xyz.y = (sint16)((uint16)match.position.vy + (uint16)core->origin.xyz.y);
        uint32 origin = (uint16)core->origin.xyz.z;
        core->has_next = 0;
        core->target.xyz.z = (sint16)((uint16)match.position.vz + origin);
    }
    else
    {
        uint32 x = (uint16)match.position.vx - (uint16)position.vx;
        uint32 y = (uint16)match.position.vy - (uint16)position.vy;
        uint32 z = (uint16)match.position.vz - (uint16)position.vz;
        factor = core->proj_factor;
        sint32 scaled_x = ((sint32)(sint16)x * factor) >> 12;
        factor = core->proj_factor;
        sint32 scaled_y = ((sint32)(sint16)y * factor) >> 12;
        core->target.xyz.x = (sint16)((uint16)render.pose.pos.xyz.x + (uint32)scaled_x);
        uint32 origin = (uint16)core->origin.xyz.x;
        core->target.xyz.y = (sint16)((uint16)render.pose.pos.xyz.y + (uint16)scaled_y);
        x = (uint16)core->target.xyz.x - origin;
        core->target.xyz.z = (sint16)((uint16)render.pose.pos.xyz.z + (uint16)z);
        position.vx = (sint16)x;
        position.vy = (sint16)((uint16)core->target.xyz.y - (uint16)core->origin.xyz.y);
        position.vz = (sint16)((uint16)core->target.xyz.z - (uint16)core->origin.xyz.z);
        match.Refine(path, position);
        core->cursor = match.cursor;
        core->next_target.xyz.x = (sint16)((uint16)match.position.vx + (uint16)core->origin.xyz.x);
        core->next_target.xyz.y = (sint16)((uint16)match.position.vy + (uint16)core->origin.xyz.y);
        z = (uint16)match.position.vz;
        origin = (uint16)core->origin.xyz.z;
        core->has_next = 1;
        core->next_target.xyz.z = (sint16)(z + origin);
    }
    core->idle_elapsed = 0;
}

void HankActor::EnterPursuit()
{
    FUNCTION_MARKER(0x000033bc, "G3L_33");
    uint32 previous = behavior.mode;
    HankPursuit *settings = behavior.GetPursuit();
    behavior.mode = 6;
    uint32 animation = (uint32)settings->alternate_anim;
    SelectAnimation(animation, previous - 6 < 10 ? 1 : 0);
    settings->elapsed = 0;
    settings->attack_elapsed = 0;
    settings->alternate_active = 0;
}

void HankActor::EnterAlert()
{
    FUNCTION_MARKER(0x00003404, "G3L_33");
    HankIdle *settings = behavior.GetIdle();
    behavior.mode = 3;
    sint32 animation = settings->alert_anim;
    if (animation >= 0)
        SelectAnimation((uint32)animation, 0);
}

void HankActor::EnterAttack()
{
    FUNCTION_MARKER(0x00003440, "G3L_33");
    HankAttack *settings = behavior.GetAttack();
    behavior.mode = 7;
    sint32 animation = settings->alternative;
    if (animation >= 0 && (game_random.Next() & 1) != 0)
        animation = settings->alternative;
    else
        animation = settings->animation;
    SelectAnimation((uint32)animation, 0);
}

void HankActor::EnterIdle()
{
    FUNCTION_MARKER(0x000034b0, "G3L_33");
    HankIdle *settings = behavior.GetIdle();
    behavior.mode = 2;
    sint32 random = (sint32)(game_random.Next() & 0xfff);
    uint32 animation;
    bool resting = false;
    if (random < settings->thresholds[0])
        animation = (uint32)settings->alternatives[0];
    else if (random < settings->thresholds[1])
        animation = (uint32)settings->alternatives[1];
    else if (random < settings->thresholds[2])
        animation = (uint32)settings->alternatives[2];
    else
    {
        animation = (uint32)settings->base_anim;
        resting = true;
    }
    SelectAnimation(animation, 0);
    settings->resting = (sint16)(resting ? 1 : 0);
    settings->elapsed = 0;
    settings->duration = 0;
}

void HankActor::EnterLeap()
{
    FUNCTION_MARKER(0x0000356c, "G3L_33");
    HankLeap *settings = behavior.GetLeap();
    behavior.mode = 8;
    uint32 animation = (uint32)settings->animation;
    SelectAnimation(animation, 0);
    settings->fired = 0;
}

void HankActor::EnterSpecial()
{
    FUNCTION_MARKER(0x000035a4, "G3L_33");
    HankSpecial *settings = behavior.GetSpecial();
    behavior.mode = 9;
    uint32 animation = (uint32)settings->animation;
    SelectAnimation(animation, 0);
    settings->fired = 0;
}

void HankActor::EnterFall()
{
    FUNCTION_MARKER(0x000035dc, "G3L_33");
    HankShooter *settings = behavior.GetShooter();
    behavior.mode = 10;
    uint32 animation = (uint32)settings->animation;
    SelectAnimation(animation, 0);
    settings->elapsed = 0;
}

void HankActor::EnterMove()
{
    FUNCTION_MARKER(0x00003614, "G3L_33");
    uint32 previous = behavior.mode;
    HankMove *settings = behavior.GetMove();
    behavior.mode = 0xb;
    uint32 animation = (uint32)settings->walk_anim;
    SelectAnimation(animation, previous - 6 < 10 ? 1 : 0);
    settings->elapsed = 0;
}

void HankActor::EnterStop()
{
    FUNCTION_MARKER(0x00003654, "G3L_33");
    behavior.mode = 0xc;
    HankMove *settings = behavior.GetMove();
    uint32 animation = (uint32)settings->stop_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterTurn()
{
    FUNCTION_MARKER(0x00003688, "G3L_33");
    behavior.mode = 0xd;
    HankMove *settings = behavior.GetMove();
    uint32 animation = (uint32)settings->turn_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterWait()
{
    FUNCTION_MARKER(0x000036bc, "G3L_33");
    HankMove *settings = behavior.GetMove();
    behavior.mode = 4;
    uint32 animation = (uint32)settings->wait_anim;
    SelectAnimation(animation, 0);
    settings->elapsed = 0;
}

void HankActor::EnterRun()
{
    FUNCTION_MARKER(0x000036f4, "G3L_33");
    uint32 previous = behavior.mode;
    behavior.mode = 0xe;
    HankRun *settings = behavior.GetRun();
    uint32 animation = (uint32)settings->run_anim;
    SelectAnimation(animation, previous - 6 < 10 ? 1 : 0);
}

void HankActor::EnterPause()
{
    FUNCTION_MARKER(0x0000372c, "G3L_33");
    behavior.mode = 0x5;
    HankRun *settings = behavior.GetRun();
    uint32 animation = (uint32)settings->pause_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterHurt()
{
    FUNCTION_MARKER(0x00003760, "G3L_33");
    behavior.mode = 0x14;
    HankHurt *settings = behavior.GetHurt();
    uint32 animation = (uint32)settings->hurt_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterKnockback(uint32 direction)
{
    FUNCTION_MARKER(0x00003794, "G3L_33");
    HankHurt *settings = behavior.GetHurt();
    behavior.mode = 0x15;
    uint32 animation = (uint32)settings->knockback_anim;
    SelectAnimation(animation, 0);
    uint32 duration = (uint16)settings->initial_vel;
    settings->floor = (sint16)(direction);
    settings->velocity = (sint16)(duration);
}

void HankActor::EnterDying()
{
    FUNCTION_MARKER(0x000037e0, "G3L_33");
    HankDeath *settings = behavior.GetDeath();
    uint32 previous = (uint16)behavior.mode;
    settings->prev_mode = (sint16)(previous);
    behavior.mode = 0xf;
    uint32 animation = (uint32)settings->dying_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterDeath()
{
    FUNCTION_MARKER(0x0000381c, "G3L_33");
    behavior.mode = 0x10;
    HankDeath *settings = behavior.GetDeath();
    uint32 animation = (uint32)settings->death_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterDeathTail()
{
    FUNCTION_MARKER(0x00003850, "G3L_33");
    behavior.mode = 0x11;
    HankDeath *settings = behavior.GetDeath();
    uint32 animation = (uint32)settings->tail_anim;
    SelectAnimation(animation, 0);
}

void HankActor::EnterRemoved()
{
    FUNCTION_MARKER(0x00003884, "G3L_33");
    HankDeath *settings = behavior.GetDeath();
    behavior.mode = 0x13;
    settings->elapsed = 0;
}

void HankActor::ChooseInitial(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003898, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    HankCore *settings = behavior.GetCore();
    if (settings != 0)
    {
        HankHurt *hurt = behavior.GetHurt();
        if (hurt != 0 && hurt->relocate != 0 && hurt->active != 0)
            EnterAttachment();
        else
        {
            EnterAttached();
            settings->cursor.Clear();
        }
    }
    else if (behavior.sections[HankBehavior::Idle] != 0)
        EnterIdle();
    else if (behavior.sections[HankBehavior::Pursuit] != 0)
        EnterPursuit();
    else if (behavior.sections[HankBehavior::Move] != 0)
        EnterMove();
    else
        behavior.mode = 0x16;
    SnapFloor(frame);
}

void HankActor::ChooseHurt(uint32 forced, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003994, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    HankHurt *hurt = behavior.GetHurt();
    if (hurt != 0)
    {
        if (hurt->enabled == 0 && forced == 0)
            hurt->active = 0;
        else
        {
            sint32 relocate = hurt->relocate;
            hurt->active = 1;
            if (relocate != 0)
            {
                uint32 old_z = (uint16)render.pose.pos.xyz.z;
                render.pose.pos = hurt->origin;
                if (hurt->knockback_anim >= 0)
                {
                    sint32 target_z = hurt->origin.xyz.z;
                    if (target_z != (sint16)old_z)
                    {
                        EnterKnockback((uint32)(sint16)old_z);
                        return;
                    }
                }
            }
            if (hurt->hurt_anim >= 0)
            {
                EnterHurt();
                return;
            }
        }
    }
    ChooseInitial(frame);
}

void HankActor::Initialize(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00003a74, "G3L_33");
    uint32 frame = guest_stack - 0x228;
    ObjectRenderState &actor = render;
    uint32 resource = actor.custom_data;
    if (resource == 0)
    {
        behavior.mode = 0x16;
        return;
    }
    behavior.sections[HankBehavior::Core] = 0;
    behavior.pending_mode = -1;
    for (uint32 slot = 1; slot < HankBehavior::SectionCount; ++slot)
    {
        behavior.sections[slot] = 0;
    }
    behavior.include_height = 0;
    behavior.activation_distance_sq = 0x3d090000;
    uint32 desc = actor.resource;
    resource = level_res.Resource(desc)->custom_data;
    HankSettings settings = {};
    LoadConfiguration(resource, settings, 0);
    settings.death.health = 0;
    resource = actor.custom_data;
    HankPlacement &placement = LevelPlacement::Checked(actor.placement).HankState();
    if (placement.disabled != 0)
    {
        behavior.mode = 0x16;
        return;
    }
    uint32 initial = placement.initial_mode;
    placement.initial_mode = 1;
    uint32 command_end = LoadConfiguration(resource + 4, settings, &placement);
    // the original path search starts with the encoded cursor value
    behavior.proj_seed = command_end + 4;
    behavior.settings = settings;
    for (uint32 slot = 0; slot < HankBehavior::SectionCount; ++slot)
    {
        behavior.sections[slot] = behavior.sections[slot] == HankBehavior::PlacementOverride ? HankBehavior::Active : 0;
    }
    sint32 initial_mode = (sint16)initial;
    uint32 flags = render.event_flags;
    render.event_flags = flags | 0x400;
    ChooseHurt(initial_mode != 1 ? 1 : 0, frame);
    HankDeath *death = behavior.GetDeath();
    if (death == 0)
        return;
    HankHealth *pair = death->health;
    if (pair == 0)
        return;
    if (initial_mode == 0)
        pair->initial = pair->current;
    else if (initial_mode == 2)
        pair->current = pair->initial;
}

void HankActor::NotifyEnable(LevelPlacement *owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004150, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    const ShooterActivation request = {1, 1};
    ObjectSlot *object = LevelPlacement::Checked(owner).object;
    if (object != 0)
    {
        ObjectEventHandler target = object->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(object, &game_progress, 9, request, frame);
    }
}

void HankActor::NotifyDisable(LevelPlacement *owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000041a4, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    const ShooterActivation request = {0, 0};
    ObjectSlot *object = LevelPlacement::Checked(owner).object;
    if (object != 0)
    {
        ObjectEventHandler target = object->state.render.event_handler;
        if (!target.Empty())
            target.Invoke(object, &game_progress, 9, request, frame);
    }
}

uint32 HankActor::ClampBounds(const MovementBounds *bounds)
{
    FUNCTION_MARKER(0x00004204, "G3L_33");
    if (bounds == 0)
        return 0;
    return bounds->ClampXY(render.pose.pos.component);
}

void HankActor::SpawnDeath(const HankDeath *settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000428c, "G3L_33");
    uint32 frame = guest_stack - 0x38;
    const uint8 *prev_name = (const uint8 *)empty_effect_name;
    uint32 resource = 0;
    uint32 effect = settings->effect_res;
    if (effect != 0)
    {
        uint32 data = level_res.Resource(effect)->ModelEntry(0);
        const TextureTrack &track = level_res.Model(data).FirstTextureTrack();
        uint32 width = track.frames;
        uint32 height = track.duration;
        game_progress.effect_pool.SpawnPair(render.pose.pos.component, data, (uint32)(sint16)(width * height));
    }
    sint32 remaining = settings->effect_count;
    if (remaining <= 0)
        return;
    uint32 name = settings->name;
    uint32 position = settings->position;
    uint32 bone = settings->bone;
    while (true)
    {
        const uint8 *cur_name = level_res.Name(name);
        if (memcmp(prev_name, cur_name, 8) != 0)
        {
            resource = level_res.FindByCommandName(name);
        }
        if (resource != 0)
        {
            ObjectSlot *spawned = ObjectPool::SpawnResourceObject(&actor_slot, resource, frame);
            if (spawned != 0)
            {
                const LoadedArchiveFile &file = level_res.file;
                uint32 bone_offset = bone - file.address;
                uint32 pos_offset = position - file.address;
                if (!file.data || bone_offset > file.bytes || file.bytes - bone_offset < 2 || pos_offset > file.bytes || file.bytes - pos_offset < 6)
                    abort();
                sint16 bone_idx;
                memcpy(&bone_idx, file.data + bone_offset, sizeof(bone_idx));
                ObjectPose &effect_pose = spawned->state.render.pose;
                sint16 spawn_offset[3];
                memcpy(spawn_offset, file.data + pos_offset, sizeof(spawn_offset));
                PlaceHankSpawn(effect_pose, render, bone_idx, spawn_offset);
            }
        }
        --remaining;
        prev_name = cur_name;
        if (remaining <= 0)
            break;
        name += 8;
        position += 6;
        bone += 2;
    }
}

void HankActor::ChooseDeath(uint32 primary, uint32 secondary, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004520, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    HankDeath *settings = behavior.GetDeath();
    if (settings != 0)
    {
        if (primary != 0 && settings->death_anim >= 0)
        {
            EnterDeath();
            return;
        }
        if (secondary != 0 && settings->tail_anim >= 0)
        {
            EnterDeathTail();
            return;
        }
        if (settings->respawn_delay >= 0)
        {
            SpawnDeath(settings, frame);
            uint32 flags = render.event_flags;
            render.event_flags = flags | 0x800;
            EnterRemoved();
            return;
        }
        SpawnDeath(settings, frame);
    }
    behavior.mode = 0x12;
}

uint32 HankActor::AnimationMatches(const HankAnimationRanges &ranges)
{
    FUNCTION_MARKER(0x000045e8, "G3L_33");
    sint32 signed_count = ranges.count;
    uint32 anim_half = render.pose.animation;
    uint32 phase_half = (uint16)render.pose.frame;
    if (signed_count == 0)
        return 1;
    bool exclude = signed_count < 0;
    sint32 remaining = exclude ? (sint16)(0 - (uint32)signed_count) : signed_count;
    if (remaining <= 0)
        return 1;
    if (!ranges.entries || (uint32)remaining > ranges.available)
        abort();
    const HankAnimationRange *entries = ranges.entries;
    sint32 animation = (sint16)anim_half;
    sint32 phase = (sint16)phase_half;
    for (sint32 index = 0; index < remaining; ++index)
    {
        sint32 candidate = entries[index].animation;
        if (animation == candidate)
        {
            sint32 first_phase = entries[index].first_phase;
            if (first_phase < 0)
                return exclude ? 0 : 1;
            if (phase >= first_phase)
            {
                sint32 last_phase = entries[index].last_phase;
                if (last_phase >= phase)
                    return exclude ? 0 : 1;
            }
        }
    }
    return exclude ? 1 : 0;
}

uint32 HankActor::ProbeMove(uint32 distance, const MovementBounds *bounds, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004720, "G3L_33");
    uint32 frame = guest_stack - 0x38;
    sint16 saved_pos[3];
    memcpy(saved_pos, render.pose.pos.component, sizeof(saved_pos));
    render.pose.MoveForward((uint32)(sint16)distance);
    HankFloor *settings = behavior.GetBounds();
    uint32 allowed = 1;
    if (settings != 0)
    {
        HankFloor &surface = *settings;
        sint16 height = surface.height;
        sint16 velocity = surface.velocity;
        allowed = UpdateFloor(frame);
        surface.height = height;
        surface.velocity = velocity;
    }
    if (allowed != 0 && bounds != 0)
        allowed = ClampBounds(bounds) == 0 ? 1 : 0;
    memcpy(render.pose.pos.component, saved_pos, sizeof(saved_pos));
    return allowed;
}

uint32 HankActor::DistanceSquared(const sint16 (&delta)[3])
{
    FUNCTION_MARKER(0x000047f8, "G3L_33");
    sint32 include_height = behavior.include_height;
    sint32 x = delta[0];
    uint32 result = (uint32)(x * x);
    sint32 y = delta[1];
    result += (uint32)(y * y);
    if (include_height != 0)
    {
        sint32 z = delta[2];
        result += (uint32)(z * z);
    }
    return result;
}

uint32 HankActor::AtOrigin(uint32 include_height)
{
    FUNCTION_MARKER(0x0000486c, "G3L_33");
    LevelPlacement *desc = render.placement;
    if (desc == 0)
        return 0;
    const LevelPlacement &placement = LevelPlacement::Checked(desc);
    if (placement.position[0] != (uint16)render.pose.pos.xyz.x || placement.position[1] != (uint16)render.pose.pos.xyz.y)
        return 0;
    if (include_height != 0)
    {
        sint32 oz = (sint16)placement.position[2];
        sint32 z = render.pose.pos.xyz.z;
        if (oz != z)
            return 0;
    }
    return 1;
}

bool HankActor::SampleAhead(uint32 channel, const PathCursor &initial, uint32 count, sint16 (&output)[4])
{
    FUNCTION_MARKER(0x000048bc, "G3L_33");
    const PathChannel &track = PathChannel::FromLevel(channel);
    sint32 channel_count = track.count;
    PathCursor cursor = initial;
    sint32 index = (sint16)cursor.seg;
    if (index < 0 || index >= channel_count)
        return false;
    uint32 last = (uint16)track.VectorKey(index).duration - 1u;
    if ((sint16)count > 0)
    {
        sint32 final_channel = (sint16)(channel_count - 2);
        do
        {
            uint32 point = cursor.time_and_mode >> 1;
            if (point == (uint32)(sint16)last)
            {
                cursor.time_and_mode &= 1;
                index = (sint16)cursor.seg;
                uint32 idx_half = cursor.seg;
                cursor.seg = (uint16)(index == final_channel ? 0 : idx_half + 1);
                index = (sint16)cursor.seg;
                if (index < 0 || index >= channel_count)
                    return false;
                last = (uint16)track.VectorKey(index).duration - 1u;
            }
            else
                cursor.time_and_mode = (uint16)(cursor.time_and_mode + 2);
            --count;
        } while ((sint16)count > 0);
    }
    return cursor.Interpolate(&track, output) != 0;
}

uint32 HankActor::TurnToward(uint32 target, uint32 step, uint32 tolerance)
{
    FUNCTION_MARKER(0x000049b4, "G3L_33");
    uint32 current = (uint32)render.pose.angles.euler.z;
    uint32 difference = AngleDifference(current, (uint32)(sint16)target);
    sint32 delta = (sint16)difference;
    sint32 radius = (sint16)tolerance;
    if (delta >= -radius && delta <= radius)
        return 1;
    uint32 adjustment;
    uint32 result = 1;
    if (delta > 0)
    {
        adjustment = difference - tolerance;
        if ((sint16)step < (sint16)adjustment)
        {
            adjustment = step;
            result = 0;
        }
    }
    else
    {
        adjustment = difference + tolerance;
        if ((sint16)adjustment < -(sint32)(sint16)step)
        {
            adjustment = 0 - step;
            result = 0;
        }
    }
    current = (uint16)render.pose.angles.euler.z;
    render.pose.angles.euler.z = (sint16)(current + adjustment);
    return result;
}

void HankActor::UpdateAttached(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00004aa8, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x58;
    HankCore *core = behavior.GetCore();
    uint32 moving = 0;
    uint32 elapsed = (uint16)core->elapsed;
    uint32 idle_elapsed = (uint16)core->idle_elapsed;
    core->elapsed = (sint16)(elapsed + 1);
    core->idle_elapsed = (sint16)(idle_elapsed + 1);
    PathCursor cur_cursor;
    cur_cursor = core->cursor;
    uint32 channel = core->channel;
    sint16 sample[4];
    const sint16 *point = cur_cursor.SampleForward(PathChannel::Optional(channel), sample);
    if (point != 0)
    {
        sint16 position[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = (sint16)((uint16)point[axis] + (uint16)core->origin.component[axis]);
        }
        PathCursor saved_cursor;
        saved_cursor = core->cursor;
        channel = core->channel;
        uint32 count = (uint32)core->look_ahead;
        sint16 target_sample[4];
        bool have_target = SampleAhead(channel, saved_cursor, count, target_sample);
        uint32 heading = (uint16)render.pose.angles.euler.z;
        if (have_target)
        {
            uint32 x = (uint16)target_sample[0] + (uint16)core->origin.xyz.x - (uint16)render.pose.pos.xyz.x;
            uint32 y = (uint16)target_sample[1] + (uint16)core->origin.xyz.y - (uint16)render.pose.pos.xyz.y;
            if (((x | y) & 0xffff) != 0)
                heading = AngleFromXY((uint32)(sint16)y, (uint32)(sint16)x) + 0x400;
        }
        if (core->free_turn != 0)
            moving = 1;
        else if (have_target)
        {
            if (AnimationMatches(core->turn_ranges) != 0)
            {
                uint32 step = (uint32)core->turn_step;
                uint32 tolerance = (uint32)core->tolerance;
                if (TurnToward((uint32)(sint16)heading, step, tolerance) != 0)
                    moving = 1;
            }
        }
        if (moving != 0)
        {
            if (AnimationMatches(core->move_ranges) != 0)
            {
                if ((sint16)cur_cursor.seg == 0)
                {
                    uint32 flags = render.event_flags;
                    render.event_flags = flags & 0xfffffbff;
                }
                core->cursor = cur_cursor;
                memcpy(render.pose.pos.component, position, sizeof(position));
            }
        }
        if (UpdateFloor(frame) == 0)
        {
            core->cursor = saved_cursor;
        }
    }
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 selector = 0xffffffff;
    if (core->moving != 0)
        selector = (uint32)core->movement_selector;
    uint32 completed = UpdateAnimation(selector);
    const ObjectPose &player_pose = player_lifecycle.default_slot.state.render.pose;
    uint32 coord = (uint16)player_pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    HankMove *move_settings = behavior.GetMove();
    uint32 next = 0;
    if (move_settings != 0)
    {
        sint32 maximum = move_settings->approach_sq;
        if (distance < maximum)
        {
            sint32 minimum = move_settings->resume_sq;
            if (distance >= minimum)
                next = 0xb;
        }
    }
    if (next == 0)
    {
        HankRun *run_settings = behavior.GetRun();
        if (run_settings != 0)
        {
            sint32 maximum = run_settings->pause_sq;
            if (distance < maximum)
            {
                sint32 minimum = run_settings->minimum_sq;
                if (distance >= minimum)
                    next = 0xe;
            }
        }
    }
    if (next == 0)
    {
        HankPursuit *pursuit_settings = behavior.GetPursuit();
        if (pursuit_settings != 0 && distance < pursuit_settings->approach_sq)
            next = 6;
    }
    if (next == 0)
    {
        HankIdle *settings = behavior.GetIdle();
        if (settings != 0)
        {
            sint32 elapsed = core->idle_elapsed;
            sint32 interval = settings->interval;
            if (elapsed >= interval)
            {
                uint32 random = game_random.Next();
                sint32 probability = settings->probability;
                if ((sint32)(random & 0xfff) < probability)
                    next = 2;
                else
                    core->idle_elapsed = 0;
            }
        }
    }
    if (next != 0)
    {
        behavior.pending_mode = (sint16)next;
        FinishAnimation();
    }
    if (behavior.pending_mode < 0)
    {
        if (core->movement_anim < 0)
            core->moving = (sint16)(moving);
        else
        {
            sint32 active = core->moving;
            if ((moving != 0 && active == 0) || (moving == 0 && active != 0))
            {
                sint32 elapsed = core->elapsed;
                sint32 interval = core->interval;
                if (elapsed >= interval)
                {
                    if (completed == 0)
                        FinishAnimation();
                    else
                    {
                        uint32 animation = (uint32)(moving != 0 ? core->idle_anim : core->movement_anim);
                        core->elapsed = 0;
                        core->moving = (sint16)(moving != 0 ? 1 : 0);
                        SelectAnimation(animation, 1);
                    }
                }
            }
        }
        if (behavior.pending_mode < 0)
            return;
    }
    if (completed != 0)
    {
        sint32 pending = behavior.pending_mode;
        switch (pending)
        {
            case 6:
                EnterPursuit();
                break;
            case 2:
                EnterIdle();
                break;
            case 0xb:
                EnterMove();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateAttachment(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00005000, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x40;
    HankCore *core = behavior.GetCore();
    uint32 elapsed = (uint16)core->idle_elapsed;
    core->idle_elapsed = (sint16)(elapsed + 1);
    uint32 distance = 0;
    if (AnimationMatches(core->move_ranges) != 0)
        distance = (uint16)core->distance_step;
    uint32 rotation = 0;
    if (AnimationMatches(core->turn_ranges) != 0)
        rotation = (uint16)core->rot_step;
    bool aligned;
    uint32 arrived = render.pose.MoveTowardXY(core->target.component, (uint32)(sint16)distance, (uint32)(sint16)rotation, &aligned);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0)
    {
        if (aligned && arrived == 0)
            selector = (uint32)core->movement_selector;
    }
    uint32 completed = UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if (arrived != 0)
    {
        if (core->has_next != 0)
        {
            core->target = core->next_target;
            core->has_next = 0;
        }
        else if (completed != 0)
            EnterAttached();
        else
            FinishAnimation();
    }
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 squared = (sint32)DistanceSquared(displacement);
    HankMove *move_settings = behavior.GetMove();
    uint32 next = 0;
    if (move_settings != 0)
    {
        sint32 counter = move_settings->return_interval;
        bool available = counter <= 0;
        if (!available)
            available = counter < move_settings->elapsed;
        if (available && squared < move_settings->approach_sq)
            next = 0xb;
    }
    if (next == 0)
    {
        HankRun *run_settings = behavior.GetRun();
        if (run_settings != 0 && squared < run_settings->pause_sq)
            next = 0xe;
    }
    if (next != 0)
    {
        behavior.pending_mode = (sint16)next;
        FinishAnimation();
    }
    sint32 pending = behavior.pending_mode;
    if (pending >= 0 && completed != 0)
    {
        if (pending == 0xb)
            EnterMove();
        else if (pending == 0xe)
            EnterRun();
        behavior.pending_mode = -1;
    }
}

template <class Attack>
static bool CanUseRangedAttack(const Attack *attack, sint32 distance, sint16 angle, const HankPursuit &pursuit)
{
    return attack && distance < attack->maximum_sq && distance >= attack->minimum_sq && angle < attack->angle_limit && pursuit.attack_elapsed >= attack->interval;
}

void HankActor::UpdatePursuit(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00005284, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x38;
    HankPursuit *pursuit_settings = behavior.GetPursuit();
    uint32 elapsed = (uint16)pursuit_settings->elapsed;
    uint32 attack_elapsed = (uint16)pursuit_settings->attack_elapsed;
    pursuit_settings->elapsed = (sint16)(elapsed + 1);
    pursuit_settings->attack_elapsed = (sint16)(attack_elapsed + 1);
    uint32 completed = UpdateAnimation(0xffffffff);
    uint32 own = (uint16)render.pose.pos.xyz.x;
    uint32 x = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    x -= own;
    displacement[0] = (sint16)(x);
    uint32 y = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    y -= own;
    displacement[1] = (sint16)(y);
    uint32 z = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(z - own);
    uint32 heading = AngleFromXY((uint32)(sint16)y, (uint32)(sint16)x);
    if (AnimationMatches(pursuit_settings->ranges) != 0)
    {
        uint32 step = (uint32)pursuit_settings->turn_step;
        StepTowardAngle(render.pose.angles.euler.z, (uint32)(sint16)(heading + 0x400), step);
    }
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if (AtOrigin(0) != 0)
    {
        uint32 flags = render.event_flags;
        render.event_flags = flags & 0xfffffbff;
    }
    sint32 distance = (sint32)DistanceSquared(displacement);
    uint32 cur_angle = (uint16)render.pose.angles.euler.z;
    uint32 difference = AngleDifference((uint32)(sint16)(cur_angle - 0x400), (uint32)(sint16)heading);
    bool negative = (sint16)difference < 0;
    cur_angle = (uint16)render.pose.angles.euler.z;
    difference = AngleDifference((uint32)(sint16)(cur_angle - 0x400), (uint32)(sint16)heading);
    uint32 absolute = negative ? 0 - difference : difference;
    uint32 requested = 0xffffffff;
    HankAttack *attack = behavior.GetAttack();
    if (attack != 0 && distance < attack->radius_squared)
    {
        sint32 angle_limit = attack->angle_limit;
        if ((sint16)absolute < angle_limit)
        {
            sint32 elapsed = pursuit_settings->attack_elapsed;
            sint32 interval = attack->interval;
            if (elapsed >= interval)
                requested = 7;
        }
    }
    if (requested == 0xffffffff && CanUseRangedAttack(behavior.GetShooter(), distance, (sint16)absolute, *pursuit_settings))
        requested = 0xa;
    if (requested == 0xffffffff && CanUseRangedAttack(behavior.GetLeap(), distance, (sint16)absolute, *pursuit_settings))
        requested = 8;
    if (requested == 0xffffffff && CanUseRangedAttack(behavior.GetSpecial(), distance, (sint16)absolute, *pursuit_settings))
        requested = 9;
    if (requested == 0xffffffff)
    {
        HankMove *move_settings = behavior.GetMove();
        if (move_settings != 0)
        {
            sint32 maximum = move_settings->approach_sq;
            if (distance < maximum)
            {
                sint32 minimum = move_settings->resume_sq;
                if (distance >= minimum)
                {
                    uint32 step = (uint32)move_settings->distance_step;
                    const MovementBounds *bounds = MovementBounds::FromCommand(move_settings->bounds);
                    if (ProbeMove(step, bounds, frame) != 0)
                        requested = 0xb;
                }
            }
        }
    }
    if (requested == 0xffffffff)
    {
        HankRun *run_settings = behavior.GetRun();
        if (run_settings != 0)
        {
            sint32 maximum = run_settings->pause_sq;
            if (distance < maximum)
            {
                sint32 minimum = run_settings->minimum_sq;
                if (distance >= minimum)
                    requested = 0xe;
            }
        }
    }
    if (requested == 0xffffffff && distance >= pursuit_settings->release_squared)
    {
        HankCore *core = behavior.GetCore();
        if (core != 0)
            requested = behavior.sections[HankBehavior::Move] != 0 ? 1 : 0;
        else
        {
            HankIdle *idle = behavior.GetIdle();
            if (idle != 0)
                requested = idle->alert_enabled != 0 ? 3 : 2;
        }
    }
    if (requested != 0xffffffff)
    {
        behavior.pending_mode = (sint16)requested;
        FinishAnimation();
    }
    if (behavior.pending_mode < 0)
    {
        sint32 threshold = pursuit_settings->threshold;
        if ((sint16)absolute < threshold)
        {
            if (pursuit_settings->alternate_active != 0)
            {
                sint32 elapsed = pursuit_settings->elapsed;
                sint32 interval = pursuit_settings->interval;
                if (elapsed >= interval)
                {
                    if (completed == 0)
                        FinishAnimation();
                    else
                    {
                        uint32 animation = (uint32)pursuit_settings->alternate_anim;
                        SelectAnimation(animation, 1);
                        pursuit_settings->alternate_active = 0;
                        pursuit_settings->elapsed = 0;
                    }
                }
            }
        }
        else
        {
            sint32 animation = pursuit_settings->animation;
            if (animation >= 0 && pursuit_settings->alternate_active == 0)
            {
                sint32 elapsed = pursuit_settings->elapsed;
                sint32 interval = pursuit_settings->interval;
                if (elapsed >= interval)
                {
                    if (completed == 0)
                        FinishAnimation();
                    else
                    {
                        SelectAnimation((uint32)animation, 1);
                        pursuit_settings->alternate_active = 1;
                        pursuit_settings->elapsed = 0;
                    }
                }
            }
        }
        if (behavior.pending_mode < 0)
            return;
    }
    if (completed != 0)
    {
        sint32 pending = behavior.pending_mode;
        switch (pending)
        {
            case 0:
                EnterAttached();
                break;
            case 1:
                EnterAttachment();
                break;
            case 2:
                EnterIdle();
                break;
            case 3:
                EnterAlert();
                break;
            case 7:
                EnterAttack();
                break;
            case 8:
                EnterLeap();
                break;
            case 9:
                EnterSpecial();
                break;
            case 0xa:
            {
                EnterFall();
                HankShooter *special = behavior.GetShooter();
                LevelPlacement *owner = special->linked_placement;
                NotifyEnable(owner, frame);
                break;
            }
            case 0xb:
                EnterMove();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateAlert(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00005878, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x38;
    HankIdle *idle = behavior.GetIdle();
    uint32 completed = UpdateAnimation(0xffffffff);
    uint32 heading = (uint32)idle->heading;
    uint32 step = (uint32)idle->turn_step;
    uint32 turned = StepTowardAngle(render.pose.angles.euler.z, heading, step);
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 flags = render.event_flags;
    render.event_flags = flags & 0xfffffbff;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    HankMove *move_settings = behavior.GetMove();
    uint32 next = 0;
    if (move_settings != 0)
    {
        sint32 maximum = move_settings->approach_sq;
        if (distance < maximum)
        {
            sint32 minimum = move_settings->resume_sq;
            if (distance >= minimum)
                next = 0xb;
        }
    }
    if (next == 0)
    {
        HankRun *run_settings = behavior.GetRun();
        if (run_settings != 0)
        {
            sint32 maximum = run_settings->pause_sq;
            if (distance < maximum)
            {
                sint32 minimum = run_settings->minimum_sq;
                if (distance >= minimum)
                    next = 0xe;
            }
        }
    }
    if (next == 0)
    {
        HankPursuit *pursuit_settings = behavior.GetPursuit();
        if (pursuit_settings != 0 && distance < pursuit_settings->approach_sq)
            next = 6;
    }
    if (next == 0 && turned != 0)
        next = 2;
    if (next != 0)
    {
        behavior.pending_mode = (sint16)next;
        FinishAnimation();
    }
    sint32 pending = behavior.pending_mode;
    if (pending >= 0 && completed != 0)
    {
        switch (pending)
        {
            case 2:
                EnterIdle();
                break;
            case 6:
                EnterPursuit();
                break;
            case 0xb:
                EnterMove();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::ChooseAfterAnimation()
{
    FUNCTION_MARKER(0x00005a9c, "G3L_33");
    sint16 displacement[3];
    uint32 own = (uint16)render.pose.pos.xyz.x;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    HankPursuit *pursuit = behavior.GetPursuit();
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    sint32 maximum = pursuit->release_squared;
    if (distance >= maximum)
    {
        if (behavior.sections[HankBehavior::Core] != 0)
        {
            if (behavior.sections[HankBehavior::Move] != 0)
                EnterAttachment();
            else
                EnterAttached();
        }
        else
        {
            HankIdle *idle = behavior.GetIdle();
            if (idle == 0)
                behavior.mode = 0x16;
            else if (idle->alert_enabled != 0)
                EnterAlert();
            else
                EnterIdle();
        }
        return;
    }
    HankMove *move_settings = behavior.GetMove();
    if (move_settings != 0)
    {
        maximum = move_settings->approach_sq;
        if (distance < maximum)
        {
            sint32 minimum = move_settings->resume_sq;
            if (distance >= minimum)
            {
                EnterMove();
                return;
            }
        }
    }
    HankRun *run_settings = behavior.GetRun();
    if (run_settings != 0)
    {
        maximum = run_settings->pause_sq;
        if (distance < maximum)
        {
            sint32 minimum = run_settings->minimum_sq;
            if (distance >= minimum)
            {
                EnterRun();
                return;
            }
        }
    }
    EnterPursuit();
}

void HankActor::UpdateWait(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00005c44, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    UpdateAnimation(0xffffffff);
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if (AnimationReady() != 0)
        ChooseAfterAnimation();
}

void HankActor::UpdateIdle(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00005cb0, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x38;
    HankIdle *idle = behavior.GetIdle();
    uint32 elapsed = (uint16)idle->elapsed;
    uint32 duration = (uint16)idle->duration;
    idle->elapsed = (sint16)(elapsed + 1);
    idle->duration = (sint16)(duration + 1);
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 completed = UpdateAnimation(0xffffffff);
    if (AtOrigin(0) != 0)
    {
        uint32 flags = render.event_flags;
        render.event_flags = flags & 0xfffffbff;
    }
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    HankMove *move_settings = behavior.GetMove();
    uint32 next = 0;
    if (move_settings != 0)
    {
        sint32 maximum = move_settings->approach_sq;
        if (distance < maximum)
        {
            sint32 minimum = move_settings->resume_sq;
            if (distance >= minimum)
                next = 0xb;
        }
    }
    if (next == 0)
    {
        HankRun *run_settings = behavior.GetRun();
        if (run_settings != 0)
        {
            sint32 maximum = run_settings->pause_sq;
            if (distance < maximum)
            {
                sint32 minimum = run_settings->minimum_sq;
                if (distance >= minimum)
                    next = 0xe;
            }
        }
    }
    if (next == 0)
    {
        HankPursuit *pursuit_settings = behavior.GetPursuit();
        if (pursuit_settings != 0 && distance < pursuit_settings->approach_sq)
            next = 6;
    }
    if (next != 0)
    {
        behavior.pending_mode = (sint16)next;
        FinishAnimation();
    }
    if (behavior.pending_mode < 0)
    {
        if (idle->resting != 0)
        {
            sint32 elapsed = idle->duration;
            sint32 limit = idle->limit;
            if (elapsed >= limit)
            {
                if (behavior.sections[HankBehavior::Core] != 0)
                {
                    behavior.pending_mode = 0;
                    FinishAnimation();
                }
                else
                    idle->duration = 0;
            }
            else
            {
                elapsed = idle->elapsed;
                limit = idle->timeout;
                if (elapsed >= limit)
                {
                    uint32 random = game_random.Next();
                    sint32 sample = (sint32)(random & 0xfff);
                    uint32 sel = 0;
                    for (uint32 index = 0; index < 3; ++index)
                    {
                        sint32 threshold = idle->thresholds[index];
                        if (sample < threshold)
                        {
                            sel = index + 1;
                            break;
                        }
                    }
                    if (sel != 0)
                    {
                        uint32 animation = (uint32)idle->alternatives[sel - 1];
                        SelectAnimation(animation, 1);
                        idle->resting = 0;
                    }
                    idle->elapsed = 0;
                }
            }
        }
        else if (AnimationReady() != 0)
        {
            sint32 elapsed = idle->duration;
            sint32 limit = idle->limit;
            if (elapsed >= limit)
            {
                if (behavior.sections[HankBehavior::Core] != 0)
                    EnterAttached();
                else
                {
                    uint32 animation = (uint32)idle->base_anim;
                    SelectAnimation(animation, 1);
                    idle->elapsed = 0;
                    idle->duration = 0;
                    idle->resting = 1;
                }
            }
            else
            {
                uint32 random = game_random.Next();
                sint32 sample = (sint32)(random & 0xfff);
                uint32 sel = 0;
                for (uint32 index = 0; index < 3; ++index)
                {
                    sint32 threshold = idle->thresholds[index];
                    if (sample < threshold)
                    {
                        sel = index + 1;
                        break;
                    }
                }
                if (sel != 0)
                {
                    uint32 animation = (uint32)idle->alternatives[sel - 1];
                    SelectAnimation(animation, 1);
                    idle->resting = 0;
                }
                else
                {
                    uint32 animation = (uint32)idle->base_anim;
                    SelectAnimation(animation, 1);
                    idle->elapsed = 0;
                    idle->resting = 1;
                }
            }
        }
        if (behavior.pending_mode < 0)
            return;
    }
    if (completed != 0)
    {
        sint32 pending = behavior.pending_mode;
        switch (pending)
        {
            case 0:
                EnterAttached();
                break;
            case 6:
                EnterPursuit();
                break;
            case 0xb:
                EnterMove();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateShooter(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000060c8, "G3L_33");
    uint32 frame = guest_stack - 0x30;
    HankLeap *settings = behavior.GetLeap();
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    UpdateAnimation(0xffffffff);
    if (settings->fired == 0)
    {
        HankAnimation *script = behavior.GetAnimationList();
        bool ready = true;
        if (script != 0 && script->sequences != 0)
        {
            sint32 current = script->index;
            sint32 trigger = script->trigger;
            ready = current == trigger;
        }
        if (ready)
        {
            sint32 phase = render.pose.frame;
            sint32 trigger = settings->trigger;
            if (phase >= trigger)
            {
                uint32 resource = settings->resource;
                settings->fired = 1;
                ObjectSlot *spawned = ObjectPool::SpawnResourceObject(&actor_slot, resource, frame);
                if (spawned != 0)
                {
                    sint32 bone = settings->bone;
                    ObjectPose &shot = spawned->state.render.pose;
                    PlaceHankSpawn(shot, render, bone, settings->offset.component);
                    TrackerLaunch packet;
                    packet.forward_speed = settings->forward_speed;
                    packet.turn_limit = settings->turn_limit;
                    packet.maximum_turn = settings->maximum_turn;
                    packet.lifetime = settings->lifetime;
                    packet.maximum_climb = settings->maximum_climb;
                    packet.acceleration = settings->acceleration;
                    packet.descent_threshold = settings->descent_threshold;
                    packet.climb_threshold = settings->climb_threshold;
                    ObjectSlot &launch_slot = *spawned;
                    ObjectEventHandler target = launch_slot.state.render.event_handler;
                    if (!target.Empty())
                        packet.Dispatch(target, launch_slot);
                }
            }
        }
    }
    if (AnimationReady() != 0)
        ChooseAfterAnimation();
}

void HankActor::PlayerOffset(sint16 (&output)[3], uint32 scale)
{
    FUNCTION_MARKER(0x00006388, "G3L_33");
    ObjectSlot *player = &player_lifecycle.default_slot;
    sint32 index = player_lifecycle.asset.runtime.movement.speed_idx;
    const PlayerSpeedCurve &values = player_lifecycle.asset.active_speeds->horizontal;
    sint32 coefficient = values[index];
    uint32 angle_half = (uint16)player->state.render.pose.angles.euler.z;
    uint32 angle = (uint32)(sint16)(angle_half - 0x400);
    sint32 distance = (coefficient * (sint32)(sint16)scale) >> 8;
    uint32 cosine = FixedCosine(angle);
    uint32 product = (uint32)distance * cosine;
    player = &player_lifecycle.default_slot;
    uint32 origin = (uint16)player->state.render.ground_pos.xyz.x;
    output[0] = (sint16)(origin + (uint32)((sint32)product >> 12));
    uint32 sine = FixedSine(angle);
    product = (uint32)distance * sine;
    player = &player_lifecycle.default_slot;
    origin = (uint16)player->state.render.ground_pos.xyz.y;
    output[1] = (sint16)(origin + (uint32)((sint32)product >> 12));
    origin = (uint16)player->state.render.ground_pos.xyz.z;
    output[2] = (sint16)origin;
}

void HankActor::UpdateLeap(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00006460, "G3L_33");
    uint32 frame = guest_stack - 0x58;
    HankSpecial *settings = behavior.GetSpecial();
    HankPursuit *pursuit = behavior.GetPursuit();
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    UpdateAnimation(0xffffffff);
    if (settings->fired == 0)
    {
        HankAnimation *script = behavior.GetAnimationList();
        bool ready = true;
        if (script != 0 && script->sequences != 0)
        {
            sint32 current = script->index;
            sint32 trigger = script->trigger;
            ready = current == trigger;
        }
        if (ready)
        {
            const ObjectRenderState &hank = render;
            const ObjectPose &player_pose = player_lifecycle.default_slot.state.render.pose;
            uint32 x = (uint32)(uint16)player_pose.pos.xyz.x - (uint16)hank.pose.pos.xyz.x;
            uint32 y = (uint32)(uint16)player_pose.pos.xyz.y - (uint16)hank.pose.pos.xyz.y;
            uint32 heading = AngleFromXY((uint32)(sint16)y, (uint32)(sint16)x);
            uint32 step = (uint32)pursuit->turn_step;
            StepTowardAngle(render.pose.angles.euler.z, (uint32)(sint16)(heading + 0x400), step);
            sint32 phase = hank.pose.frame;
            sint32 trigger = settings->trigger;
            if (phase >= trigger)
            {
                uint32 resource = settings->resource;
                settings->fired = 1;
                if (resource != 0)
                {
                    ObjectSlot *spawned = ObjectPool::SpawnResourceObject(&actor_slot, resource, frame);
                    if (spawned != 0)
                    {
                        sint32 bone = settings->bone;
                        ObjectPose &shot = spawned->state.render.pose;
                        PlaceHankSpawn(shot, hank, bone, settings->offset.component);
                        const ProjectileVector acceleration = {0, 0, (sint16)settings->gravity};
                        ObjectSlot &spawned_recipient = *spawned;
                        ObjectEventHandler target = spawned_recipient.state.render.event_handler;
                        if (!target.Empty())
                            target.Invoke(&spawned_recipient, game, 0x7e0, acceleration, frame);
                        uint32 scale = (uint32)settings->prediction_scale;
                        sint16 aim[3];
                        PlayerOffset(aim, scale);
                        uint32 speed = (uint32)settings->speed;
                        uint32 gravity = (uint32)settings->gravity;
                        uint32 minimum = (uint32)settings->minimum_distance;
                        uint32 maximum = (uint32)settings->maximum_distance;
                        LaunchVelocity launch;
                        if (launch.Calculate(shot.pos.component, aim, speed, gravity, minimum, maximum) == 0)
                        {
                            launch.horizontal = 0;
                            launch.vertical = 500;
                        }
                        sint32 dst_y = aim[1];
                        sint32 src_y = shot.pos.xyz.y;
                        sint32 dst_x = aim[0];
                        sint32 src_x = shot.pos.xyz.x;
                        heading = AngleFromXY((uint32)(dst_y - src_y), (uint32)(dst_x - src_x));
                        target = spawned->state.render.event_handler;
                        shot.angles.euler.z = (sint16)(heading + 0x400);
                        if (!target.Empty())
                        {
                            target.Invoke(spawned, game, 0x7e9, launch, frame);
                            target = spawned->state.render.event_handler;
                            if (!target.Empty())
                            {
                                uint32 payload = (uint32)settings->spin;
                                target.Invoke(spawned, game, 0x7d8, payload, frame);
                                target = spawned->state.render.event_handler;
                                if (!target.Empty())
                                {
                                    payload = (uint32)settings->spin_axis;
                                    target.Invoke(spawned, game, 0x7f0, payload, frame);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (AnimationReady() != 0)
        ChooseAfterAnimation();
}

void HankActor::UpdateFall(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00006828, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x40;
    HankShooter *settings = behavior.GetShooter();
    uint32 elapsed = (uint16)settings->elapsed;
    settings->elapsed = (sint16)(elapsed + 1);
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    UpdateAnimation(0xffffffff);
    LevelPlacement *owner = settings->linked_placement;
    ObjectSlot *object = LevelPlacement::Checked(owner).object;
    if (object != 0)
    {
        render.pose.FaceShooterAim(*object, game, frame);
    }
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    sint32 limit = settings->duration;
    bool finish = false;
    if (limit != 0)
        finish = settings->elapsed >= limit;
    if (!finish)
    {
        sint32 maximum = settings->maximum_sq;
        finish = distance >= maximum;
        if (!finish)
            finish = distance < settings->minimum_sq;
    }
    if (finish)
    {
        behavior.pending_mode = 6;
        FinishAnimation();
    }
    if (behavior.pending_mode >= 0)
    {
        EnterPursuit();
        owner = settings->linked_placement;
        NotifyDisable(owner, frame);
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateMove(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000069f4, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x48;
    ObjectSlot *player = &player_lifecycle.default_slot;
    HankMove *settings = behavior.GetMove();
    uint32 elapsed = (uint16)settings->elapsed;
    settings->elapsed = (sint16)(elapsed + 1);
    uint32 enabled = AnimationMatches(settings->motion_ranges);
    uint32 distance_step = 0;
    if (enabled != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    render.pose.MoveTowardPoint(player->state.render.pose.pos.component, (uint32)(sint16)distance_step, (uint32)(sint16)turn, 0);
    uint32 clamped = 0;
    bool advance = false;
    if (UpdateFloor(frame) != 0 && enabled != 0)
    {
        const MovementBounds *bounds = MovementBounds::FromCommand(settings->bounds);
        clamped = ClampBounds(bounds);
        advance = clamped == 0;
    }
    uint32 completed;
    if (advance)
    {
        uint32 selector = (uint32)settings->selector;
        completed = UpdateAnimation(selector);
    }
    else
    {
        completed = UpdateAnimation(0xffffffff);
        if (enabled != 0)
        {
            if (settings->die_on_block != 0)
            {
                ChooseDeath(1, 1, frame);
                return;
            }
            if (behavior.sections[HankBehavior::Pursuit] != 0)
            {
                behavior.pending_mode = 6;
                FinishAnimation();
            }
        }
    }
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if (clamped != 0)
    {
        HankCore *core = behavior.GetCore();
        if (core != 0)
        {
            if (core->slot_mode > 0)
            {
                EnterAttachment();
                behavior.pending_mode = -1;
                return;
            }
        }
        else if (behavior.sections[HankBehavior::Idle] != 0 && settings->return_interval > 0)
        {
            EnterWait();
            behavior.pending_mode = -1;
            return;
        }
    }
    uint32 coord = (uint16)player->state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player->state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player->state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    sint32 minimum = settings->stop_sq;
    uint32 requested = 0xffffffff;
    bool check_pursuit;
    if (distance < minimum)
    {
        sint32 animation = settings->stop_anim;
        if (animation < 0)
            check_pursuit = true;
        else
        {
            sint32 elapsed = settings->elapsed;
            sint32 interval = settings->interval;
            if (elapsed >= interval)
            {
                requested = 0xc;
                check_pursuit = false;
            }
            else
                check_pursuit = settings->stop_anim < 0;
        }
    }
    else
        check_pursuit = settings->stop_anim < 0;
    if (requested == 0xffffffff && check_pursuit && distance < settings->resume_sq)
    {
        HankPursuit *pursuit = behavior.GetPursuit();
        if (pursuit != 0 && distance < pursuit->approach_sq)
            requested = 6;
    }
    if (requested == 0xffffffff && distance >= settings->release_squared)
    {
        coord = (uint16)player->state.render.pose.pos.xyz.x;
        own = (uint16)render.pose.pos.xyz.x;
        displacement[0] = (sint16)(coord - own);
        coord = (uint16)player->state.render.pose.pos.xyz.y;
        own = (uint16)render.pose.pos.xyz.y;
        displacement[1] = (sint16)(coord - own);
        coord = (uint16)player->state.render.pose.pos.xyz.z;
        own = (uint16)render.pose.pos.xyz.z;
        displacement[2] = (sint16)(coord - own);
        distance = (sint32)DistanceSquared(displacement);
        HankPursuit *pursuit = behavior.GetPursuit();
        if (pursuit != 0 && distance < pursuit->approach_sq)
            requested = 6;
        else if (behavior.sections[HankBehavior::Core] != 0)
            requested = 1;
        else
        {
            HankIdle *idle = behavior.GetIdle();
            if (idle != 0)
                requested = settings->turn_enabled != 0 ? 4 : 2;
            else if (behavior.sections[HankBehavior::Pursuit] != 0)
                requested = 6;
        }
    }
    if (requested != 0xffffffff)
    {
        behavior.pending_mode = (sint16)requested;
        FinishAnimation();
    }
    if (settings->turn_anim >= 0 && distance < settings->resume_sq)
    {
        uint32 flags = player_lifecycle.default_slot.state.behavior.player.action;
        if ((flags & 0x10) != 0)
        {
            EnterTurn();
            behavior.pending_mode = -1;
            return;
        }
    }
    sint32 pending = behavior.pending_mode;
    uint32 pending_half = (uint16)behavior.pending_mode;
    if (pending < 0 || completed == 0)
        return;
    switch ((sint16)(pending_half - 1))
    {
        case 0:
            EnterAttachment();
            break;
        case 1:
            EnterIdle();
            break;
        case 3:
            EnterWait();
            break;
        case 5:
            EnterPursuit();
            break;
        case 0xb:
            EnterStop();
            break;
        case 0xc:
            EnterTurn();
            break;
    }
    behavior.pending_mode = -1;
}

void HankActor::UpdateStop(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00006e40, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x38;
    HankMove *settings = behavior.GetMove();
    uint32 enabled = AnimationMatches(settings->motion_ranges);
    uint32 distance_step = 0;
    if (enabled != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    render.pose.MoveTowardPoint(player_lifecycle.default_slot.state.render.pose.pos.component, (uint32)(sint16)distance_step, (uint32)(sint16)turn, 0);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0 && enabled != 0)
    {
        const MovementBounds *bounds = MovementBounds::FromCommand(settings->bounds);
        if (ClampBounds(bounds) == 0)
            selector = (uint32)settings->selector;
    }
    UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    if (AnimationReady() != 0)
    {
        if (settings->die_on_block != 0)
            ChooseDeath(1, 1, frame);
        else
        {
            HankPursuit *pursuit = behavior.GetPursuit();
            if (pursuit != 0 && distance < pursuit->approach_sq && distance < settings->resume_sq)
                EnterPursuit();
            else
                EnterMove();
        }
    }
}

void HankActor::UpdateTurn(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007018, "G3L_33");
    uint32 frame = guest_stack - 0x30;
    HankMove *settings = behavior.GetMove();
    uint32 enabled = AnimationMatches(settings->motion_ranges);
    uint32 distance_step = 0;
    if (enabled != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    render.pose.MoveTowardPoint(player_lifecycle.default_slot.state.render.pose.pos.component, (uint32)(sint16)distance_step, (uint32)(sint16)turn, 0);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0 && enabled != 0)
    {
        const MovementBounds *bounds = MovementBounds::FromCommand(settings->bounds);
        if (ClampBounds(bounds) == 0)
            selector = (uint32)settings->selector;
    }
    UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if (AnimationReady() != 0)
        EnterMove();
}

void HankActor::UpdateReturn(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007140, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x40;
    HankMove *settings = behavior.GetMove();
    uint32 elapsed = (uint16)settings->elapsed;
    settings->elapsed = (sint16)(elapsed + 1);
    uint32 distance_step = 0;
    if (AnimationMatches(settings->motion_ranges) != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    bool aligned;
    uint32 arrived = render.pose.MoveTowardXY(settings->origin.component, (uint32)(sint16)distance_step, (uint32)(sint16)turn, &aligned);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0)
    {
        if (aligned && arrived == 0)
            selector = (uint32)settings->selector;
    }
    uint32 completed = UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    sint32 interval = settings->return_interval;
    bool available = interval <= 0;
    if (!available)
        available = interval < settings->elapsed;
    uint32 requested = 0;
    if (available && distance < settings->approach_sq)
        requested = 0xb;
    else if (arrived != 0)
    {
        HankIdle *idle = behavior.GetIdle();
        if (idle == 0)
        {
            behavior.mode = 0x16;
            return;
        }
        requested = idle->alert_enabled != 0 ? 3 : 2;
    }
    if (requested != 0)
    {
        behavior.pending_mode = (sint16)requested;
        FinishAnimation();
    }
    sint32 pending = behavior.pending_mode;
    if (pending >= 0 && completed != 0)
    {
        switch (pending)
        {
            case 2:
                EnterIdle();
                break;
            case 3:
                EnterAlert();
                break;
            case 0xb:
                EnterMove();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateRun(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007394, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x50;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    sint32 x = (sint16)(own - coord);
    own = (uint16)render.pose.pos.xyz.y;
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    sint32 y = (sint16)(own - coord);
    HankRun *settings = behavior.GetRun();
    uint32 squared = (uint32)(x * x) + (uint32)(y * y);
    uint32 length = FixedSquareRoot(squared, 0);
    sint32 divisor = (sint16)length;
    uint32 dx;
    uint32 dy;
    if (divisor == 0)
    {
        uint32 angle = (uint32)(sint16)((uint16)render.pose.angles.euler.z - 0x400);
        uint32 cosine = FixedCosine(angle);
        dx = (cosine * 625) >> 11;
        uint32 sine = FixedSine(angle);
        dy = (sine * 625) >> 11;
    }
    else
    {
        dx = (uint32)((x * 1250) / divisor);
        dy = (uint32)((y * 1250) / divisor);
    }
    const MovementBounds *bounds = MovementBounds::FromCommand(settings->bounds);
    if (bounds != 0)
    {
        uint32 lower_x = (uint16)bounds->lower.xyz.x;
        uint32 own_x = (uint16)render.pose.pos.xyz.x;
        uint32 lower_y = (uint16)bounds->lower.xyz.y;
        uint32 own_y = (uint16)render.pose.pos.xyz.y;
        lower_x -= own_x;
        lower_y -= own_y;
        uint32 upper_x = (uint16)bounds->upper.xyz.x;
        uint32 upper_y = (uint16)bounds->upper.xyz.y;
        upper_x -= own_x;
        upper_y -= own_y;
        if ((((lower_x - dx) ^ (upper_x - dx)) & ((lower_y - dy) ^ (upper_y - dy)) & 0x8000) == 0)
        {
            if ((((lower_x + dy) ^ (upper_x + dy)) & ((lower_y - dx) ^ (upper_y - dx)) & 0x8000) != 0)
            {
                uint32 prev_x = dx;
                dx = 0 - dy;
                dy = prev_x;
            }
            else if ((((lower_x - dy) ^ (upper_x - dy)) & ((lower_y + dx) ^ (upper_y + dx)) & 0x8000) != 0)
            {
                uint32 prev_y = dy;
                dy = 0 - dx;
                dx = prev_y;
            }
            else
            {
                dx = 0 - dx;
                dy = 0 - dy;
            }
        }
    }
    own = (uint16)render.pose.pos.xyz.x;
    sint16 destination[3];
    destination[0] = (sint16)(own + dx);
    own = (uint16)render.pose.pos.xyz.y;
    destination[1] = (sint16)(own + dy);
    own = (uint16)render.pose.pos.xyz.z;
    destination[2] = (sint16)own;
    uint32 enabled = AnimationMatches(settings->movement_ranges);
    uint32 distance_step = 0;
    if (enabled != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    render.pose.MoveTowardPoint(destination, (uint32)(sint16)distance_step, (uint32)(sint16)turn, 0);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0 && enabled != 0)
    {
        bounds = MovementBounds::FromCommand(settings->bounds);
        if (ClampBounds(bounds) == 0)
            selector = (uint32)settings->selector;
    }
    uint32 completed = UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    if ((sint32)squared >= settings->resume_sq)
    {
        coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
        own = (uint16)render.pose.pos.xyz.x;
        displacement[0] = (sint16)(coord - own);
        coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
        own = (uint16)render.pose.pos.xyz.y;
        displacement[1] = (sint16)(coord - own);
        coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
        own = (uint16)render.pose.pos.xyz.z;
        displacement[2] = (sint16)(coord - own);
        sint32 distance = (sint32)DistanceSquared(displacement);
        HankPursuit *pursuit = behavior.GetPursuit();
        uint32 requested;
        if (pursuit != 0 && distance < pursuit->approach_sq)
            requested = 6;
        else if (behavior.sections[HankBehavior::Core] != 0)
            requested = 1;
        else
        {
            HankIdle *idle = behavior.GetIdle();
            if (idle != 0)
                requested = settings->pause_enabled != 0 ? 5 : 2;
            else if (behavior.sections[HankBehavior::Pursuit] != 0)
                requested = 6;
            else
            {
                behavior.mode = 0x16;
                return;
            }
        }
        behavior.pending_mode = (sint16)requested;
        FinishAnimation();
    }
    sint32 pending = behavior.pending_mode;
    if (pending >= 0 && completed != 0)
    {
        switch (pending)
        {
            case 1:
                EnterAttachment();
                break;
            case 2:
                EnterIdle();
                break;
            case 5:
                EnterPause();
                break;
            case 6:
                EnterPursuit();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdatePause(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007824, "G3L_33");
    sint16 displacement[3];
    uint32 frame = guest_stack - 0x40;
    HankRun *settings = behavior.GetRun();
    uint32 distance_step = 0;
    if (AnimationMatches(settings->movement_ranges) != 0)
        distance_step = (uint16)settings->distance_step;
    uint32 turn = 0;
    if (AnimationMatches(settings->turn_ranges) != 0)
        turn = (uint16)settings->turn_step;
    bool aligned;
    uint32 arrived = render.pose.MoveTowardXY(settings->origin.component, (uint32)(sint16)distance_step, (uint32)(sint16)turn, &aligned);
    uint32 selector = 0xffffffff;
    if (UpdateFloor(frame) != 0)
    {
        if (aligned && arrived == 0)
            selector = (uint32)settings->selector;
    }
    uint32 completed = UpdateAnimation(selector);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    uint32 coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.x;
    uint32 own = (uint16)render.pose.pos.xyz.x;
    displacement[0] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.y;
    own = (uint16)render.pose.pos.xyz.y;
    displacement[1] = (sint16)(coord - own);
    coord = (uint16)player_lifecycle.default_slot.state.render.pose.pos.xyz.z;
    own = (uint16)render.pose.pos.xyz.z;
    displacement[2] = (sint16)(coord - own);
    sint32 distance = (sint32)DistanceSquared(displacement);
    uint32 requested = 0;
    if (distance < settings->pause_sq)
        requested = 0xe;
    else if (arrived != 0)
    {
        HankIdle *idle = behavior.GetIdle();
        if (idle == 0)
        {
            behavior.mode = 0x16;
            return;
        }
        requested = idle->alert_enabled != 0 ? 3 : 2;
    }
    if (requested != 0)
    {
        behavior.pending_mode = (sint16)requested;
        FinishAnimation();
    }
    sint32 pending = behavior.pending_mode;
    if (pending >= 0 && completed != 0)
    {
        switch (pending)
        {
            case 2:
                EnterIdle();
                break;
            case 3:
                EnterAlert();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateHurt(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007a48, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    UpdateAnimation(0xffffffff);
    if (AnimationReady() != 0)
        ChooseInitial(frame);
}

void HankActor::UpdateKnockback(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007a8c, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    HankHurt *settings = behavior.GetHurt();
    UpdateAnimation(0xffffffff);
    uint32 height = (uint16)render.pose.pos.xyz.z;
    uint32 velocity = (uint16)settings->velocity;
    uint32 old_floor = (uint16)settings->floor;
    uint32 next_height = height + velocity;
    render.pose.pos.xyz.z = (sint16)next_height;
    velocity = (uint16)settings->velocity;
    uint32 acceleration = (uint16)settings->acceleration;
    velocity += acceleration;
    uint32 floor = (uint16)settings->floor;
    uint32 old_delta = height - old_floor;
    uint32 next_delta = next_height - floor;
    settings->velocity = (sint16)(velocity);
    if ((next_delta & 0xffff) == 0 || ((old_delta ^ next_delta) & 0x8000) != 0)
    {
        floor = (uint16)settings->floor;
        render.pose.pos.xyz.z = (sint16)floor;
        if (settings->hurt_anim >= 0)
            EnterHurt();
        else
            ChooseInitial(frame);
    }
    else
    {
        sint32 limit = settings->limit;
        if ((limit > 0 && limit < (sint16)velocity) || (limit < 0 && (sint16)velocity < limit))
            settings->velocity = (sint16)((uint16)settings->limit);
    }
}

void HankActor::UpdateDying(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007b90, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    HankDeath *settings = behavior.GetDeath();
    UpdateFloor(frame);
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    UpdateAnimation(0xffffffff);
    if (AnimationReady() != 0)
    {
        sint32 previous = settings->prev_mode;
        switch (previous)
        {
            case 0:
                EnterAttached();
                break;
            case 1:
                EnterAttachment();
                break;
            case 2:
                EnterIdle();
                break;
            case 3:
                EnterAlert();
                break;
            case 4:
                EnterWait();
                break;
            case 5:
                EnterPause();
                break;
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
                EnterPursuit();
                break;
            case 0xb:
            case 0xc:
            case 0xd:
                EnterMove();
                break;
            case 0xe:
                EnterRun();
                break;
        }
        behavior.pending_mode = -1;
    }
}

void HankActor::UpdateDeath(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007cc0, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    UpdateAnimation(0xffffffff);
    UpdateFloor(frame);
    if (AnimationReady() != 0)
        ChooseDeath(0, 1, frame);
}

void HankActor::UpdateDeathTail(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007d10, "G3L_33");
    uint32 frame = guest_stack - 0x18;
    UpdateAnimation(0xffffffff);
    UpdateFloor(frame);
}

void HankActor::UpdateRemoved(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007d44, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    if (AtOrigin(0) != 0)
    {
        uint32 flags = render.event_flags;
        render.event_flags = flags & 0xfffffbff;
    }
    HankDeath *settings = behavior.GetDeath();
    uint32 elapsed = (uint16)settings->elapsed;
    sint32 limit = settings->respawn_delay;
    ++elapsed;
    settings->elapsed = (sint16)(elapsed);
    if ((sint16)elapsed < limit)
        return;
    uint32 flags = render.event_flags;
    LevelPlacement *desc = render.placement;
    render.event_flags = flags & 0xfffff7ff;
    memcpy(render.pose.pos.component, LevelPlacement::Checked(desc).position, sizeof(render.pose.pos.component));
    ChooseHurt(1, frame);
    HankHealth *pair = settings->health;
    if (pair != 0)
        pair->current = pair->initial;
}

void HankActor::Update(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00007e08, "G3L_33");
    ObjectRenderState &actor = render;
    uint32 frame = guest_stack - 0x20;
    uint32 flags = render.event_flags;
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 marked_flags = flags | 0x400;
    render.event_flags = marked_flags;
    sint32 player_x = player->state.render.pose.pos.xyz.x;
    sint32 own_x = render.pose.pos.xyz.x;
    uint32 dx = (uint32)(player_x - own_x);
    uint32 squared_x = dx * dx;
    sint32 player_y = player->state.render.pose.pos.xyz.y;
    sint32 own_y = render.pose.pos.xyz.y;
    uint32 dy = (uint32)(player_y - own_y);
    sint32 maximum = behavior.activation_distance_sq;
    uint32 squared = squared_x + dy * dy;
    if (maximum < (sint32)squared)
        render.event_flags = marked_flags & 0xfffffbff;
    uint32 mode = behavior.mode;
    switch (mode)
    {
        case 0:
            UpdateAttached(frame);
            break;
        case 1:
            UpdateAttachment(frame);
            break;
        case 2:
            UpdateIdle(frame);
            break;
        case 3:
            UpdateAlert(frame);
            break;
        case 4:
            UpdateReturn(frame);
            break;
        case 5:
            UpdatePause(frame);
            break;
        case 6:
            UpdatePursuit(frame);
            break;
        case 7:
            UpdateWait(frame);
            break;
        case 8:
            UpdateShooter(frame);
            break;
        case 9:
            UpdateLeap(game, frame);
            break;
        case 0xa:
            UpdateFall(game, frame);
            break;
        case 0xb:
            UpdateMove(frame);
            break;
        case 0xc:
            UpdateStop(frame);
            break;
        case 0xd:
            UpdateTurn(frame);
            break;
        case 0xe:
            UpdateRun(frame);
            break;
        case 0xf:
            UpdateDying(frame);
            break;
        case 0x10:
            UpdateDeath(frame);
            break;
        case 0x11:
            UpdateDeathTail(frame);
            break;
        case 0x12:
        {
            flags = render.event_flags;
            HankDeath *settings = behavior.GetDeath();
            render.event_flags = flags & 0xfffffbff;
            if (settings != 0)
            {
                sint32 radius = settings->radius;
                if (radius > 0)
                {
                    player = &player_lifecycle.default_slot;
                    own_x = actor.pose.pos.xyz.x;
                    player_x = player->state.render.pose.pos.xyz.x;
                    dx = (uint32)(player_x - own_x);
                    player_y = player->state.render.pose.pos.xyz.y;
                    own_y = actor.pose.pos.xyz.y;
                    dy = (uint32)(player_y - own_y);
                    sint32 own_z = actor.pose.pos.xyz.z;
                    sint32 player_z = player->state.render.pose.pos.xyz.z;
                    uint32 dz = (uint32)(player_z - own_z);
                    squared = dx * dx + dy * dy + dz * dz;
                    if (radius * radius >= (sint32)squared)
                        player_lifecycle.ReceiveHit(&actor_slot, game, frame);
                }
                uint32 selector = (uint32)settings->selector;
                uint32 random_range = (uint32)settings->random_range;
                actor_slot.StartDestruction(selector, random_range, frame);
            }
            else
                actor_slot.StartDestruction(0, 0, frame);
            break;
        }
        case 0x13:
            UpdateRemoved(frame);
            break;
        case 0x14:
            UpdateHurt(frame);
            break;
        case 0x15:
            UpdateKnockback(frame);
            break;
        default:
        {
            TextFormatOperands operands = {game ? LevelBindings::root : 0, squared_x, marked_flags};
            PrintDiagnostic(invalid_hank_mode, operands);
            break;
        }
    }
}

void HankActor::Damage(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000080f4, "G3L_33");
    uint32 frame = guest_stack - 0x20;
    uint32 mode = behavior.mode;
    if (mode == 0x14 || mode == 0xf || mode == 0x10 || mode == 0x12 || mode == 0x11 || mode == 0x13)
        return;
    HankShooter *special = behavior.GetShooter();
    if (special != 0)
        NotifyDisable(special->linked_placement, frame);
    HankDeath *settings = behavior.GetDeath();
    if (settings == 0)
    {
        ChooseDeath(0, 0, frame);
        return;
    }
    if (AnimationMatches(settings->vulnerability_ranges) == 0)
        return;
    HankHealth *health = settings->health;
    if (health && health->TakeHit())
    {
        EnterDying();
        return;
    }
    ChooseDeath(1, 1, frame);
}

void HankActor::Contact(GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x000081e8, "G3L_33");
    uint32 frame = guest_stack - 0x30;
    uint32 mode = behavior.mode;
    if (mode == 0x10 || mode == 0x12 || mode == 0x13)
        return;
    ContactClasses classes;
    ContactPacket &event_packet = actor_slot.contact.Current();
    event_packet.Classify(classes);
    ContactParticipant owner = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (!owner.Matches(player))
    {
        if (behavior.mode != 0)
        {
            uint32 own = (uint16)render.pose.pos.xyz.x;
            uint32 delta = (uint32)(uint16)event_packet.delta.vx;
            render.pose.pos.xyz.x = (sint16)(own + delta);
            own = (uint16)render.pose.pos.xyz.y;
            delta = (uint32)(uint16)event_packet.delta.vy;
            render.pose.pos.xyz.y = (sint16)(own + delta);
            render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
        }
        return;
    }
    uint32 recipient_class = classes.recipient;
    if (recipient_class - 6 < 4)
    {
        uint32 other_class = classes.other;
        if (other_class == 9 || other_class - 3 < 3)
        {
            mode = behavior.mode;
            if (mode != 0x11)
            {
                HankDeath *settings = behavior.GetDeath();
                bool enabled = true;
                if (settings != 0)
                {
                    enabled = AnimationMatches(settings->damage_ranges) != 0;
                }
                if (enabled)
                    player_lifecycle.ReceiveHit(&actor_slot, game, frame);
                return;
            }
        }
    }
    uint32 other_class = classes.other;
    if (other_class - 6 >= 4)
        return;
    recipient_class = classes.recipient;
    if (recipient_class != 9 && recipient_class - 3 >= 3)
        return;
    HankShooter *special = behavior.GetShooter();
    if (special != 0)
        NotifyDisable(special->linked_placement, frame);
    mode = behavior.mode;
    if (mode == 0x11)
    {
        HankDeath *settings = behavior.GetDeath();
        if (settings != 0 && settings->contact_enabled != 0)
            ChooseDeath(0, 0, frame);
        return;
    }
    if (mode == 0x14 || mode == 0xf || mode == 0x10 || mode == 0x13)
        return;
    HankDeath *settings = behavior.GetDeath();
    if (settings == 0)
    {
        ChooseDeath(0, 0, frame);
        return;
    }
    if (AnimationMatches(settings->vulnerability_ranges) == 0)
        return;
    HankHealth *health = settings->health;
    if (health && health->TakeHit())
    {
        EnterDying();
        return;
    }
    ChooseDeath(1, 1, frame);
}

void HankActor::Command(const LevelPropertyKey &command)
{
    FUNCTION_MARKER(0x00008458, "G3L_33");
    if (command.Matches(death_command))
        behavior.mode = 0x12;
}
