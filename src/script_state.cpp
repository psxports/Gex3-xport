#include <string.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"
#include "voice_stream.h"

ScriptSuspensionState script_suspension;
ScriptPositionState script_pos;

struct ScriptCounterCommand
{
    uint32 opcode;
    uint32 count;

    uint32 Decrement();

    static ScriptCounterCommand &At(uint32 command)
    {
        const LoadedArchiveFile &file = ScriptFile(command);
        uint32 offset = command - file.address;
        if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(ScriptCounterCommand))
            abort();
        return *(ScriptCounterCommand *)(file.data + offset);
    }
};

typedef char ScriptCounterSize[sizeof(ScriptCounterCommand) == 8 && offsetof(ScriptCounterCommand, count) == 4 ? 1 : -1];

template <uint32 (*Handler)()>
static uint32 SimpleCommand(ObjectSlot *, uint32, uint32)
{
    return Handler();
}

template <class Owner, Owner *Instance, uint32 (Owner::*Handler)(uint32)>
static uint32 StackCommand(ObjectSlot *, uint32, uint32 guest_stack)
{
    return (Instance->*Handler)(guest_stack);
}

template <class Owner, Owner *Instance, uint32 (Owner::*Handler)()>
static uint32 StateCommand(ObjectSlot *, uint32, uint32)
{
    return (Instance->*Handler)();
}

template <uint32 (ObjectSlot::*Handler)(uint32, uint32)>
static uint32 ObjectStackCommand(ObjectSlot *object, uint32 command, uint32 guest_stack)
{
    return (ObjectSlot::Checked(object).*Handler)(command, guest_stack);
}

template <uint32 (ScriptSuspensionState::*Handler)(ObjectSlot *, uint32, uint32)>
static uint32 NamedCommand(ObjectSlot *object, uint32 command, uint32 guest_stack)
{
    return (script_suspension.*Handler)(object, command, guest_stack);
}

template <uint32 (ObjectSlot::*Handler)()>
static uint32 ObjectOnlyCommand(ObjectSlot *object, uint32, uint32)
{
    return (ObjectSlot::Checked(object).*Handler)();
}

template <uint32 (ObjectSlot::*Handler)(uint32)>
static uint32 ObjectCommand(ObjectSlot *object, uint32 command, uint32)
{
    return (ObjectSlot::Checked(object).*Handler)(command);
}

template <class Record, uint32 (GameProgress::*Handler)(const Record &, uint32)>
static uint32 ProgressStackCommand(ObjectSlot *, uint32 command, uint32 guest_stack)
{
    return (game_progress.*Handler)(ScriptCommand<Record>(command), guest_stack);
}

template <class Record, uint32 (GameProgress::*Handler)(const Record &)>
static uint32 ProgressCommand(ObjectSlot *, uint32 command, uint32)
{
    return (game_progress.*Handler)(ScriptCommand<Record>(command));
}

template <class Record, uint32 (ScriptSuspensionState::*Handler)(ObjectSlot *, const Record &, uint32)>
static uint32 SuspensionCommand(ObjectSlot *object, uint32 command, uint32)
{
    return (script_suspension.*Handler)(object, ScriptCommand<Record>(command), command);
}

template <class Owner, Owner *Instance, uint32 (Owner::*Handler)(uint32)>
static uint32 CommandOnly(ObjectSlot *, uint32 command, uint32)
{
    return (Instance->*Handler)(command);
}

template <class Owner, Owner *Instance, uint32 (Owner::*Handler)(uint32, uint32)>
static uint32 CommandWithStack(ObjectSlot *, uint32 command, uint32 guest_stack)
{
    return (Instance->*Handler)(command, guest_stack);
}

template <uint32 (ScriptSuspensionState::*Handler)(uint32)>
static uint32 RegisterScriptText(ObjectSlot *, uint32 command, uint32)
{
    return (script_suspension.*Handler)(command);
}

template <class Record, uint32 (ScriptSuspensionState::*Handler)(const Record &)>
static uint32 ScriptOperation(ObjectSlot *, uint32 command, uint32)
{
    return (script_suspension.*Handler)(ScriptCommand<Record>(command));
}

template <class Record, uint32 (ScriptSuspensionState::*Handler)(ObjectSlot *, const Record &, uint32)>
static uint32 ScriptFlow(ObjectSlot *object, uint32 command, uint32 guest_stack)
{
    return (script_suspension.*Handler)(object, ScriptCommand<Record>(command), guest_stack);
}

template <class Record, uint32 (Record::*Handler)()>
static uint32 RunMutableScriptRecord(ObjectSlot *, uint32 command, uint32)
{
    return (Record::At(command).*Handler)();
}

template <class Record, uint32 (CameraModes::*Handler)(const Record &)>
static uint32 CameraCommand(ObjectSlot *, uint32 command, uint32)
{
    return (game_progress.camera_modes.*Handler)(ScriptCommand<Record>(command));
}

template <class Record, uint32 (Record::*Handler)(ObjectSlot *, uint32) const>
static uint32 RunScriptRecord(ObjectSlot *object, uint32 command, uint32 guest_stack)
{
    const Record &rec = ScriptCommand<Record>(command);
    return (rec.*Handler)(object, guest_stack);
}

struct ScriptAction
{
    uint32 original;
    uint32 (*handler)(ObjectSlot *object, uint32 command, uint32 guest_stack);
};

// opcode order includes three entries for addition
static const ScriptAction script_actions[] = {
    {0x800152a4, RunScriptRecord<PlacementCommand, &PlacementCommand::Disable>},
    {0x800152d4, RunScriptRecord<PlacementCommand, &PlacementCommand::Enable>},
    {0x800153c8, SuspensionCommand<ScriptDelay, &ScriptSuspensionState::DelayFrames>},
    {0x800154e4, CommandOnly<LevelResourceList, &level_res, &LevelResourceList::ScriptSetPlacementFrame>},
    {0x80015510, RunScriptRecord<PlacementModelCommand, &PlacementModelCommand::SetModel>},
    {0x800154d4, SimpleCommand<ScriptSkipTwoWordsOpcode5>},
    {0x800154dc, SimpleCommand<ScriptSkipTwoWordsOpcode6>},
    {0x8001543c, RunScriptRecord<PlacementCommand, &PlacementCommand::EnablePath>},
    {0x800154a4, RunScriptRecord<PlacementCommand, &PlacementCommand::DisablePath>},
    {0x800155dc, RunScriptRecord<MinimumHeightCommand, &MinimumHeightCommand::SetMinimumHeight>},
    {0x8001553c, RunScriptRecord<PlacementEventCommand, &PlacementEventCommand::SendEvent>},
    {0x800155d4, SimpleCommand<ScriptSkipTwoWordsOpcode11>},
    {0x80015600, RunScriptRecord<LightIndexCommand, &LightIndexCommand::SetLightIndex>},
    {0x80015614, ProgressStackCommand<CameraTargetFlagsCommand, &GameProgress::ScriptApplyCameraTarget>},
    {0x800157dc, ProgressStackCommand<CameraStateCommand, &GameProgress::ScriptRequestCameraMode>},
    {0x80015644, ProgressCommand<CameraTargetResourceCommand, &GameProgress::ScriptSetCameraTargetResource>},
    {0x80015668, RunScriptRecord<PlayerProfileCommand, &PlayerProfileCommand::ApplyProfile>},
    {0x8001586c, CameraCommand<CameraDirectionCommand, &CameraModes::ScriptSetCameraTransition>},
    {0x800158ac, ProgressStackCommand<CameraParameterCommand, &GameProgress::ScriptSetCameraParameter>},
    {0x8001580c, CameraCommand<CameraMaskCommand, &CameraModes::ScriptSetCameraFlags>},
    {0x8001583c, CameraCommand<CameraMaskCommand, &CameraModes::ScriptClearCameraFlags>},
    {0x8001589c, SimpleCommand<ScriptSkipTwoWordsOpcode21>},
    {0x800158a4, SimpleCommand<ScriptSkipTwoWordsOpcode22>},
    {0x80015ba8, RunScriptRecord<PlayerTransformCommand, &PlayerTransformCommand::TransformPlayerFromScript>},
    {0x80015ccc, ProgressCommand<FarDistanceCommand, &GameProgress::ScriptSetFarDistance>},
    {0x80015df0, RunScriptRecord<AudioScriptCommand, &AudioScriptCommand::PlaySequence>},
    {0x80015e30, RunScriptRecord<ShortAudioCommand, &ShortAudioCommand::SkipShortAudioOpcode26>},
    {0x80015e64, RunScriptRecord<ShortAudioCommand, &ShortAudioCommand::SkipShortAudioOpcode27>},
    {0x80015e98, RunScriptRecord<ShortAudioCommand, &ShortAudioCommand::SkipShortAudioOpcode28>},
    {0x80015ecc, RunScriptRecord<AudioScriptCommand, &AudioScriptCommand::DispatchAudioOpcode29>},
    {0x80015f0c, RunScriptRecord<AudioScriptCommand, &AudioScriptCommand::DispatchAudioOpcode30>},
    {0x80015f4c, RunMutableScriptRecord<ScriptCounterCommand, &ScriptCounterCommand::Decrement>},
    {0x80015f70, RunScriptRecord<PlacementCommand, &PlacementCommand::Suspend>},
    {0x8001609c, RunScriptRecord<PlacementCommand, &PlacementCommand::Resume>},
    {0x80016174, StackCommand<ScriptSuspensionState, &script_suspension, &ScriptSuspensionState::ScriptSuspendAllPlacements>},
    {0x80016248, StateCommand<ScriptSuspensionState, &script_suspension, &ScriptSuspensionState::ScriptResumeAllPlacements>},
    {0x80016828, StateCommand<GameProgress, &game_progress, &GameProgress::ScriptHideSceneGroups>},
    {0x80016888, StateCommand<GameProgress, &game_progress, &GameProgress::ScriptShowSceneGroups>},
    {0x800168e8, RunScriptRecord<SceneGroupCommand, &SceneGroupCommand::Hide>},
    {0x80016908, RunScriptRecord<SceneGroupCommand, &SceneGroupCommand::Show>},
    {0x80016928, ObjectOnlyCommand<&ObjectSlot::ScriptEnableOffscreenDraw>},
    {0x80016954, ObjectOnlyCommand<&ObjectSlot::ScriptDisableOffscreenDraw>},
    {0x80016970, ProgressCommand<ModelReflectionCommand, &GameProgress::ScriptSetModelReflection>},
    {0x8001698c, ProgressCommand<NearFogCommand, &GameProgress::ScriptSetNearFogDistance>},
    {0x800169c8, ProgressCommand<FogDistanceCommand, &GameProgress::ScriptSetFarFogDistance>},
    {0x80016a04, RunScriptRecord<TerrainStreamCommand, &TerrainStreamCommand::Resume>},
    {0x80016a24, RunScriptRecord<TerrainStreamCommand, &TerrainStreamCommand::Pause>},
    {0x80016a44, ScriptOperation<ScriptAssignment, &ScriptSuspensionState::SetVariable>},
    {0x80016a68, CameraCommand<CameraShakeCommand, &CameraModes::ScriptShakeCamera>},
    {0x80016aa0, ScriptOperation<ScriptLogic, &ScriptSuspensionState::AndVariables>},
    {0x80016ae4, ScriptOperation<ScriptLogic, &ScriptSuspensionState::OrVariables>},
    {0x80016b28, ScriptOperation<ScriptLogic, &ScriptSuspensionState::XorVariables>},
    {0x80016b6c, ScriptFlow<ScriptBranch, &ScriptSuspensionState::BranchIfNonzero>},
    {0x80016bdc, ScriptFlow<ScriptBranch, &ScriptSuspensionState::BranchIfZero>},
    {0x80016dbc, ScriptFlow<ScriptCall, &ScriptSuspensionState::CallSequence>},
    {0x80016de4, ObjectStackCommand<&ObjectSlot::ScriptSendPendingDisplacement>},
    {0x80016e20, ScriptOperation<ScriptLogic, &ScriptSuspensionState::AddVariables>},
    {0x80016e64, ScriptOperation<ScriptLogic, &ScriptSuspensionState::SubtractVariables>},
    {0x80016ea8, ScriptFlow<ScriptCall, &ScriptSuspensionState::JumpDirect>},
    {0x80016ecc, SimpleCommand<ScriptSkipOneWordOpcode59>},
    {0x80016ed4, SimpleCommand<ScriptStopOpcode60>},
    {0x80016edc, ScriptFlow<ScriptCall, &ScriptSuspensionState::CallDirect>},
    {0x80016f00, StateCommand<GameProgress, &game_progress, &GameProgress::ScriptSetCinematicFlags>},
    {0x80016f24, StateCommand<GameProgress, &game_progress, &GameProgress::ScriptClearCinematicFlags>},
    {0x8001722c, SuspensionCommand<ScriptControlsCommand, &ScriptSuspensionState::ScheduleControls>},
    {0x8001725c, ProgressStackCommand<PlayerVectorCommand, &GameProgress::ScriptApplyPlayerImpulse>},
    {0x8001727c, CommandWithStack<CostumeState, &costume_state, &CostumeState::ChangeCostumeCommand>},
    {0x800172dc, ScriptOperation<ScriptValueCommand, &ScriptSuspensionState::DispatchValue>},
    {0x80017384, ScriptOperation<ThresholdCommand, &ScriptSuspensionState::RegisterThreshold>},
    {0x800173e0, ScriptOperation<CancelThresholdCommand, &ScriptSuspensionState::CancelThreshold>},
    {0x80017410, RunScriptRecord<ScriptSoundCommand, &ScriptSoundCommand::ControlSound>},
    {0x800174b4, RunScriptRecord<SequenceVolumeCommand, &SequenceVolumeCommand::SetVolume>},
    {0x80017518, RunScriptRecord<LevelPositionCommand, &LevelPositionCommand::EnterLevel>},
    {0x80017598, SimpleCommand<ScriptSkipTwoWordsOpcode73>},
    {0x800175a0, SimpleCommand<ScriptSkipTwoWordsOpcode74>},
    {0x800175a8, SimpleCommand<ScriptSkipTwoWordsOpcode75>},
    {0x800175b0, CommandWithStack<LevelResourceList, &level_res, &LevelResourceList::ScriptDisablePlacementGroup>},
    {0x80017618, CommandWithStack<LevelResourceList, &level_res, &LevelResourceList::ScriptEnablePlacementGroup>},
    {0x80017958, ObjectCommand<&ObjectSlot::SpawnFragmentBurst>},
    {0x80017d00, ProgressCommand<CameraPathCommand, &GameProgress::ScriptSetCameraPath>},
    {0x80017d80, ProgressCommand<ScreenTransitionCommand, &GameProgress::StartScriptTransition>},
    {0x80017dc0, SimpleCommand<ScriptSkipTwoWordsOpcode81>},
    {0x80017dc8, SimpleCommand<ScriptSkipTwoWordsOpcode82>},
    {0x80017dd0, RunScriptRecord<RandomVoiceCommand, &RandomVoiceCommand::RequestRandom>},
    {0x80017e20, StateCommand<VoiceStreamState, &voice_stream, &VoiceStreamState::ScriptResetVoicePlayback>},
    {0x80017df8, RunScriptRecord<VoiceRequestCommand, &VoiceRequestCommand::RequestVoice>},
    {0x800174d8, RunScriptRecord<AudioScriptCommand, &AudioScriptCommand::SetVariable>},
    {0x80017e80, ScriptFlow<PlacementBranchCommand, &ScriptSuspensionState::BranchOnPlacementFlags>},
    {0x80017ee0, RunScriptRecord<TransitionPlacementCommand, &TransitionPlacementCommand::SetTransitionPlacement>},
    {0x80017f40, RunScriptRecord<MovePlayerCommand, &MovePlayerCommand::MovePlayerToPosition>},
    {0x800153fc, SuspensionCommand<ScriptDelay, &ScriptSuspensionState::DelayUntilFrame>},
    {0x80016330, RunScriptRecord<PlacementCommand, &PlacementCommand::SpawnRelative>},
    {0x80017fd4, ProgressCommand<LevelBlendCommand, &GameProgress::ScriptSetLevelBlend>},
    {0x80017ff8, ProgressCommand<ScriptAssignment, &GameProgress::ScriptSetLevelWord>},
    {0x80017e40, StateCommand<VoiceStreamState, &voice_stream, &VoiceStreamState::ScriptPauseVoicePlayback>},
    {0x80017e60, StateCommand<VoiceStreamState, &voice_stream, &VoiceStreamState::ScriptResumeVoicePlayback>},
    {0x8001801c, RunScriptRecord<ScriptAssignment, &ScriptAssignment::SetCounter>},
    {0x80018034, ProgressCommand<LevelColorCommand, &GameProgress::SetScriptTransitionColor>},
    {0x8001829c, RunScriptRecord<PlayerTransformCommand, &PlayerTransformCommand::ScriptApplyPlayerTransform>},
    {0x800182bc, ScriptFlow<ScriptBranch, &ScriptSuspensionState::JumpIfNonzero>},
    {0x80018314, ScriptFlow<ScriptBranch, &ScriptSuspensionState::JumpIfZero>},
    {0x8001836c, RegisterScriptText<&ScriptSuspensionState::RegisterPlainText>},
    {0x80018474, SimpleCommand<ScriptSkipOneWordOpcode102>},
    {0x8001847c, RunScriptRecord<PlacementCommand, &PlacementCommand::ProtectFromRemoval>},
    {0x800184cc, RunScriptRecord<PlacementCommand, &PlacementCommand::AllowRemoval>},
    {0x80016574, RunScriptRecord<PlacementCommand, &PlacementCommand::Spawn>},
    {0x800165b8, ObjectStackCommand<&ObjectSlot::ScriptSpawnPattern>},
    {0x80016820, SimpleCommand<ScriptSkipFiveWordsOpcode107>},
    {0x80018078, ProgressCommand<LevelColorCommand, &GameProgress::ScriptSetFarColor>},
    {0x80018108, ProgressCommand<LevelColorCommand, &GameProgress::ScriptSetBackgroundColor>},
    {0x800181ac, ProgressCommand<LevelColorCommand, &GameProgress::ScriptSetBackgroundFarColor>},
    {0x80018280, ProgressCommand<LevelScaleCommand, &GameProgress::ScriptSetLevelScale>},
    {0x80018508, RunScriptRecord<TerrainVisibilityCommand, &TerrainVisibilityCommand::Hide>},
    {0x80018558, RunScriptRecord<TerrainVisibilityCommand, &TerrainVisibilityCommand::Show>},
    {0x800185a0, RunScriptRecord<PlacementLightCommand, &PlacementLightCommand::SetLightIndex>},
    {0x800185e4, RunScriptRecord<ObjectLayerCommand, &ObjectLayerCommand::SetLayer>},
    {0x80018608, RunScriptRecord<TrailAnimationCommand, &TrailAnimationCommand::SelectAnimation>},
    {0x8001823c, ProgressCommand<LevelColorCommand, &GameProgress::SetScriptLevelTint>},
    {0x8001863c, RunScriptRecord<ObjectVisibilityCommand, &ObjectVisibilityCommand::SetVisibility>},
    {0x80018688, ProgressCommand<ScriptToggleCommand, &GameProgress::ScriptForceLevelTint>},
    {0x80016e20, ScriptOperation<ScriptLogic, &ScriptSuspensionState::AddVariables>},
    {0x80016e20, ScriptOperation<ScriptLogic, &ScriptSuspensionState::AddVariables>},
    {0x80016c4c, ScriptFlow<ScriptBranch, &ScriptSuspensionState::BranchIfEqual>},
    {0x80016cd0, ScriptFlow<ScriptBranch, &ScriptSuspensionState::BranchIfByteEqual>},
    {0x80016d44, ObjectStackCommand<&ObjectSlot::ScriptSendPlayerThreshold>},
    {0x80016d80, ObjectStackCommand<&ObjectSlot::ScriptSendPlayerSpeedCap>},
    {0x800158e4, NamedCommand<&ScriptSuspensionState::DispatchNamedScriptCommand>},
    {0x80015cfc, SimpleCommand<ScriptSkipTwoWordsOpcode127>},
    {0x80015d04, ProgressCommand<OrderingDepthCommand, &GameProgress::ScriptSetOrderingDepth>},
    {0x80015d40, ProgressCommand<BucketShiftCommand, &GameProgress::ScriptSetDepthBucketShift>},
    {0x800186dc, RunScriptRecord<MorphCommand, &MorphCommand::ToResource>},
    {0x8001877c, ObjectCommand<&ObjectSlot::ScriptSetInstanceOverlay>},
    {0x800187b0, StateCommand<PlayerLifecycle, &player_lifecycle, &PlayerLifecycle::ScriptContinueTvApproach>},
    {0x800187dc, RunScriptRecord<MorphCommand, &MorphCommand::ToPlacement>},
    {0x8001887c, ObjectCommand<&ObjectSlot::ScriptSetAnimationKey>},
    {0x800188e4, StackCommand<PlayerLifecycle, &player_lifecycle, &PlayerLifecycle::ScriptRequestMountExit>},
    {0x8001893c, StateCommand<GameProgress, &game_progress, &GameProgress::ScriptRequestSwimExit>},
    {0x800189d4, RunScriptRecord<StartVibrationCommand, &StartVibrationCommand::Start>},
    {0x80018a40, RunScriptRecord<StopVibrationCommand, &StopVibrationCommand::Stop>},
    {0x80018a84, RunScriptRecord<VibrationStrengthCommand, &VibrationStrengthCommand::SetStrength>},
    {0x80016310, RunScriptRecord<PlacementCommand, &PlacementCommand::ClearRemovalFlag>},
    {0x800183e8, RegisterScriptText<&ScriptSuspensionState::RegisterWideText>},
    {0x80018980, StackCommand<GameProgress, &game_progress, &GameProgress::ScriptAwardLevelPickup>},
    {0x80018ad4, StateCommand<PlayerLifecycle, &player_lifecycle, &PlayerLifecycle::ScriptRemoveSpitPower>},
    {0x80018b1c, RunScriptRecord<PlacementFadeCommand, &PlacementFadeCommand::FadeIn>},
    {0x80018b90, RunScriptRecord<PlacementFadeCommand, &PlacementFadeCommand::FadeOut>},
    {0x80018c00, RunScriptRecord<SpawnChunksCommand, &SpawnChunksCommand::SpawnChunks>},
    {0x80018cc4, StackCommand<GameProgress, &game_progress, &GameProgress::ScriptAwardExtraLife>},
    {0x80017fa4, ProgressCommand<TargetPositionCommand, &GameProgress::ScriptSetTargetPosition>},
    {0x80018c7c, RunScriptRecord<RandomVoiceCommand, &RandomVoiceCommand::SetDefault>},
    {0x80018ca4, StateCommand<VoiceStreamState, &voice_stream, &VoiceStreamState::ScriptClearDefaultVoice>},
};

typedef char CommandTableSize[sizeof(script_actions) / sizeof(script_actions[0]) == ScriptSuspensionState::command_count ? 1 : -1];

const uint8 ScriptSuspensionState::command_keys[7][12] = {"cinemati", "cammode_", "camrice_", "camera__", "intro___", "object__", "gamestat"};

const uint8 ScriptSuspensionState::chunk_res_key[12] = "chunky__";

// invalid selectors expose adjacent words in the original failure diagnostic
uint32 ScriptSuspensionState::InvalidValueTarget(uint32 selector)
{
    uint32 key = selector - 1;
    if (key < 24)
    {
        const uint8 *name = key < 21 ? command_keys[key / 3] : chunk_res_key;
        uint32 target;
        memcpy(&target, name + 4 * (key % 3), sizeof(target));
        return target;
    }
    uint32 opcode = key - 24;
    if (opcode < command_count)
        return script_actions[opcode].original;
    return DispatchFailure("script value selector", selector);
}

struct ScriptInstruction
{
    uint32 opcode;
};

// script records borrow the relocated file for the duration of a command
const LoadedArchiveFile &ScriptFile(uint32 address)
{
    const LoadedArchiveFile &player = player_lifecycle.asset.file;
    if (player.data && address - player.address < player.bytes)
        return player;
    return level_res.file;
}

static void CopySpawnPose(const ObjectPose &src, ObjectPose &dst)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        dst.pos.component[i] = src.pos.component[i];
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        dst.angles.component[i] = src.angles.component[i];
    }
}

struct SpawnPatternCommand
{
    uint32 opcode;
    uint32 resource;
    sint16 count;
    sint16 radius;
};

uint32 ObjectSlot::ScriptSpawnPattern(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800165b8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    const ObjectRenderState &source = this->state.render;
    ObjectSlot *parent = (sint32)source.serial < 0 ? 0 : this;
    const SpawnPatternCommand &args = ScriptCommand<SpawnPatternCommand>(command);
    sint32 count = args.count;
    uint32 step = count == 0 ? uint32(0xffffffff) : (uint32)(0x1000 / count);
    sint32 signed_radius = args.radius;
    // detached timer snapshots retain the source orientation
    uint32 angle = (uint32)source.pose.angles.euler.z;
    uint32 radius = signed_radius < 0 ? 0 - (uint32)signed_radius : (uint32)signed_radius;
    bool scatter = signed_radius < 0;
    if (count <= 0)
        return 3;
    uint32 index = 0;
    do
    {
        uint32 resource = args.resource;
        ProjectileVector velocity;
        if (scatter)
        {
            uint32 sample = game_random.Next();
            uint32 direction = (uint32)((sint32)sample % 0x1000);
            uint32 value = FixedCosine(direction);
            velocity.vx = (sint16)(value >> 6);
            value = FixedSine(direction);
            velocity.vy = (sint16)(value >> 6);
            sample = game_random.Next();
            velocity.vz = (sint16)((sample & 0x3f) << 1);
        }
        ObjectSlot *object = ObjectPool::SpawnResourceObject(parent, resource, frame);
        if (object != 0)
        {
            ObjectRenderState &child = object->state.render;
            if (parent == 0)
                CopySpawnPose(source.pose, child.pose);
            if (scatter)
            {
                ObjectEventHandler handler = child.event_handler;
                if (!handler.Empty())
                {
                    handler.Invoke(object, &game_progress, 0x7d9, velocity, frame);
                }
            }
            else
            {
                uint32 cosine = FixedCosine(angle);
                uint32 product = radius * cosine;
                uint32 coord = (uint16)child.pose.pos.xyz.x;
                child.pose.pos.xyz.x = (sint16)(coord + (uint32)((sint32)product >> 12));
                uint32 sine = FixedSine(angle);
                product = radius * sine;
                coord = (uint16)child.pose.pos.xyz.y;
                child.pose.pos.xyz.y = (sint16)(coord + (uint32)((sint32)product >> 12));
            }
        }
        ++index;
        sint32 signed_idx = (sint32)(index << 16) >> 16;
        count = args.count;
        angle += step;
        if (signed_idx >= count)
            break;
    } while (true);
    return 3;
}

uint32 PlacementCommand::Suspend(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80015f70, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 entry = placement_reference;
    if (entry == 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 mode = player->state.behavior.player.mode;
        if (mode != 7)
        {
            if (mode == 6)
            {
                game_progress.camera_modes.ExitLookMode(frame);
            }
            player = &player_lifecycle.default_slot;
            mode = player->state.behavior.player.mode;
            script_suspension.saved_player_mode = mode;
        }
        player = &player_lifecycle.default_slot;
        player->state.behavior.player.mode = 7;
    }
    else
    {
        LevelPlacement &placement = level_res.Placement(entry);
        uint32 flags = placement.flags;
        placement.flags = flags | 0x100;
        ObjectSlot *linked = placement.object;
        if (linked != 0)
        {
            if ((flags & 0x100) == 0)
            {
                ObjectEventHandler target = linked->state.render.event_handler;
                if (!target.Empty())
                {
                    target.Invoke(linked, &game_progress, 0x14, 0, frame);
                }
            }
            if ((linked->state.render.event_flags & 0x10000) != 0)
            {
                uint32 handle = linked->state.render.sounds.delayed_handle;
                audio_state.StopEffect(handle);
                flags = linked->state.render.event_flags;
                linked->state.render.event_flags = flags & 0xfffcffff;
            }
        }
    }
    return 2;
}

uint32 PlacementCommand::Resume(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8001609C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = placement_reference;
    if (placement == 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint32 value = script_suspension.saved_player_mode;
        player->state.behavior.player.mode = value;
        return 2;
    }
    LevelPlacement &entry = level_res.Placement(placement);
    uint32 flags = entry.flags;
    entry.flags = flags & 0xfffffeff;
    ObjectSlot *object = entry.object;
    if (object != 0)
    {
        if ((flags & 0x100) != 0)
        {
            ObjectEventHandler target = object->state.render.event_handler;
            if (!target.Empty())
            {
                target.Invoke(object, &game_progress, 21, 0, frame);
            }
        }
        flags = object->state.render.flags;
        flags &= 0xff7fffff;
        object->state.render.flags = flags;
        if ((flags & 0x100000) == 0)
        {
            flags = object->state.render.event_flags;
            if ((flags & 0x10000) == 0)
                object->state.render.event_flags = flags | 0x1000;
        }
    }
    return 2;
}

uint32 PlacementCommand::SpawnRelative(ObjectSlot *src_object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80016330, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 placement = placement_reference;
    if (placement == 0)
        return 2;
    LevelPlacement &entry = level_res.Placement(placement);
    if ((entry.flags & 0x18) != 0)
        return 2;
    entry.flags &= 0xffffff7f;
    ObjectSlot *object = entry.Spawn(frame);
    if (object == 0 || src_object == 0)
        return 2;
    const ObjectRenderState &source = src_object->state.render;
    ObjectRenderState &child = object->state.render;
    CopySpawnPose(source.pose, child.pose);
    sint16 displacement[3];
    const LevelPlacement *reference = source.placement;
    if (reference)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            displacement[axis] = (sint16)((uint32)entry.position[axis] - (uint32)reference->position[axis]);
        }
    }
    else
        entry.CopyPosition(displacement);
    MATRIX orientation;
    const sint16 *src_angles = child.pose.angles.component;
    BuildRotationMatrix(src_angles[0], src_angles[1], src_angles[2], orientation);
    sint32 x = displacement[0];
    sint32 coefficient = orientation.m[0][0];
    sint32 products[9];
    products[0] = x * coefficient;
    sint32 y = displacement[1];
    coefficient = orientation.m[0][1];
    products[1] = y * coefficient;
    sint32 z = displacement[2];
    coefficient = orientation.m[0][2];
    products[2] = z * coefficient;
    for (uint32 row = 1; row < 3; ++row)
    {
        coefficient = orientation.m[row][0];
        products[row * 3] = x * coefficient;
        coefficient = orientation.m[row][1];
        products[row * 3 + 1] = y * coefficient;
        coefficient = orientation.m[row][2];
        products[row * 3 + 2] = z * coefficient;
    }
    uint32 delta[3];
    for (uint32 row = 0; row < 3; ++row)
    {
        delta[row] = (uint32)(products[row * 3] >> 12) + (uint32)(products[row * 3 + 1] >> 12) + (uint32)(products[row * 3 + 2] >> 12);
    }
    uint32 value = (uint16)child.pose.pos.xyz.x;
    child.pose.pos.xyz.x = (sint16)(value + delta[0]);
    value = (uint16)child.pose.pos.xyz.y;
    uint32 half = (uint16)delta[1];
    child.pose.pos.xyz.y = (sint16)(value + half);
    value = (uint16)child.pose.pos.xyz.z;
    half = (uint16)delta[2];
    child.pose.pos.xyz.z = (sint16)(value + half);
    return 2;
}

uint32 PlacementCommand::Spawn(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80016574, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = placement_reference;
    if (placement)
    {
        LevelPlacement &entry = level_res.Placement(placement);
        if ((entry.flags & 0x18) == 0)
            entry.Spawn(frame);
    }
    return 2;
}

struct ScriptCounterReset
{
    uint32 count_address;
    uint32 initial_count;
};

typedef char ScriptCounterResetSize[sizeof(ScriptCounterReset) == 8 ? 1 : -1];

uint32 LevelHeader::ResetScriptCounters(uint32 prev_result) const
{
    FUNCTION_MARKER(0x80018e00, "SLUS_008.06");
    if (counter_resets == 0)
        return prev_result;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = counter_resets - file.address;
    if (!file.data || (offset & 3) || offset > file.bytes)
        abort();
    const ScriptCounterReset *rows = (const ScriptCounterReset *)(file.data + offset);
    uint32 capacity = (file.bytes - offset) / sizeof(ScriptCounterReset);
    for (uint32 i = 0; i < capacity; ++i)
    {
        const ScriptCounterReset &row = rows[i];
        if (row.count_address == 0)
            return 0;
        uint32 command = row.count_address - (uint32)offsetof(ScriptCounterCommand, count);
        ScriptCounterCommand::At(command).count = row.initial_count;
    }
    abort();
}

uint32 ScriptCounterCommand::Decrement()
{
    FUNCTION_MARKER(0x80015F4C, "SLUS_008.06");
    if ((sint32)count <= 0)
        return 0;
    --count;
    return 2;
}

uint32 ScriptAssignment::SetCounter(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x8001801c, "SLUS_008.06");
    // two beane commands omit the counter reference
    if (this->target != 0)
        ScriptCounterCommand::At(this->target).count = this->val;
    return 3;
}

uint32 ScriptSuspensionState::BranchToSequence(ObjectSlot *object, uint32 sequence, bool taken, uint32 frame)
{
    if (taken)
    {
        if (sequence == 0)
            return 3;
        this->RunObjectScript(object, sequence, frame);
        return 0;
    }
    return sequence != 0 ? 3 : 0;
}

uint32 ScriptControlsCommand::PollControls() const
{
    FUNCTION_MARKER(0x80016f50, "SLUS_008.06");
    uint32 result = 0;
    uint32 requested = buttons;
    uint32 flags = game_progress.game_flags;
    if ((flags & 0x10) == 0)
    {
        game_progress.ClearScriptedControls();
        return 0;
    }
    for (uint32 bit = 0; bit < 12; ++bit)
    {
        if ((requested & (1 << bit)) != 0)
        {
            uint32 output_bit = bit == 10 ? 11 : bit == 11 ? 10 : bit;
            uint32 current = game_progress.scripted_controls[0].held;
            game_progress.scripted_controls[0].held = current | (1 << output_bit);
        }
    }
    if ((requested & 0x1000) != 0)
    {
        ObjectSlot *player = &player_lifecycle.default_slot;
        uint16 direction[3];
        for (uint32 coord = 0; coord < 3; ++coord)
        {
            uint32 target = game_progress.target_pos[coord];
            uint32 position = (uint16)player->state.render.pose.pos.component[coord];
            direction[coord] = (uint16)(target - position);
        }
        sint32 distance = (sint32)EstimateVectorLength(direction);
        if (distance >= 31)
        {
            if (distance >= 128)
                distance = 127;
            player = &player_lifecycle.default_slot;
            uint32 target_y = (uint32)(sint32)(sint16)game_progress.target_pos[1];
            uint32 player_y = (uint32)player->state.render.pose.pos.xyz.y;
            uint32 target_x = (uint32)(sint32)(sint16)game_progress.target_pos[0];
            uint32 player_x = (uint32)player->state.render.pose.pos.xyz.x;
            uint32 bearing = Atan2(target_y - player_y, target_x - player_x);
            uint32 camera_angle = game_progress.InputCameraHeading();
            uint32 angle = (uint32)(sint16)(bearing - camera_angle);
            uint32 cosine = FixedCosine(angle);
            uint32 product = cosine * (uint32)distance;
            game_progress.scripted_controls[0].axis_x = (uint32)((sint32)product >> 12);
            uint32 sine = FixedSine(angle);
            product = sine * (uint32)distance;
            game_progress.scripted_controls[0].axis_y = 0 - (uint32)((sint32)product >> 12);
            result = 1;
        }
    }
    uint32 camera_buttons = game_progress.ScriptCameraButtons();
    uint32 current = game_progress.scripted_controls[0].held;
    game_progress.scripted_controls[0].held = current | camera_buttons;
    return result;
}

static const uint8 *ScriptText(uint32 address)
{
    const LoadedArchiveFile &file = ScriptFile(address);
    uint32 offset = address - file.address;
    if (!file.data || offset >= file.bytes || !memchr(file.data + offset, 0, file.bytes - offset))
        abort();
    return file.data + offset;
}

void ScriptSuspensionState::StartCaption(ScriptTextSlot &slot, const ScriptTextCommand &args, uint16 mode)
{
    slot.mode = mode;
    slot.variable_idx = args.variable;
    Variable((uint32)args.variable) = (uint32)args.duration;
    slot.x = args.x;
    slot.y = args.y;
    slot.text = args.text;
}

uint32 ScriptSuspensionState::ResetForLevel()
{
    FUNCTION_MARKER(0x800150a8, "SLUS_008.06");
    this->ResetTimedSlots();
    this->ResetThresholdSlots();
    this->ResetTextSlots();
    this->ClearVariables();
    ObjectSlot *player = &player_lifecycle.default_slot;
    const ObjectPose &pose = player->state.render.pose;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        script_pos.previous[axis] = (uint16)pose.pos.component[axis];
    }
    script_pos.previous[3] = (uint16)pose.frame;
    return player->links.token.identity;
}

void ScriptTextSlot::Queue(bool prev_output, TextFormatOperands &operands) const
{
    uint32 screen_x = (uint32)x << 9;
    screen_x = (uint32)((sint32)screen_x / 100);
    game_text_state.normal_x = screen_x;
    uint32 screen_y = (uint32)y * 240;
    screen_y = (uint32)((sint32)screen_y / 100);
    game_text_state.normal_y = screen_y;
    uint32 product = (screen_x - 256) * scale;
    uint32 scaled = (uint32)((sint32)product / 320) + 256;
    game_text_state.large_x = scaled;
    product = (screen_y - 120) * scale;
    scaled = (uint32)((sint32)product / 320) + 120;
    game_text_state.large_y = scaled;
    if ((sint16)mode != 0)
    {
        uint32 depth = (uint32)(sint16)(uint16)scale;
        game_text_state.QueueLargeDepth(depth);
        game_text_state.QueueFormattedText((const uint8 *)"%s\n", LargeText, TextArguments(0, 0, 0, ScriptText(text)), &operands);
    }
    else
    {
        TextArguments args;
        if (prev_output)
            args = TextArguments(operands.fmt_arg0, operands.fmt_arg1, operands.fmt_arg2);
        game_text_state.QueueNormalText(ScriptText(text), args, &operands);
    }
}

uint32 MinimumHeightCommand::SetMinimumHeight(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800155DC, "SLUS_008.06");
    uint32 value = this->height;
    game_progress.level_bindings.Level().minimum_height = (sint32)value;
    return 2;
}

uint32 TransitionPlacementCommand::SetTransitionPlacement(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80017EE0, "SLUS_008.06");
    uint32 placement_ref = this->placement;
    if (placement_ref != 0 && level_res.Placement(placement_ref).object == 0)
        return 3;
    uint32 value = this->duration;
    game_progress.transition_remaining = value;
    value = this->duration;
    if ((sint32)value < 0)
        value = 0u - value;
    game_progress.transition_duration = value;
    return 3;
}

uint32 ScriptSkipOneWordOpcode59(void)
{
    FUNCTION_MARKER(0x80016ecc, "SLUS_008.06");
    return 1;
}

uint32 GameProgress::ScriptSetCinematicFlags()
{
    FUNCTION_MARKER(0x80016f00, "SLUS_008.06");
    uint32 flags = this->game_flags;
    this->game_flags = flags | 0x90;
    return 1;
}

uint32 GameProgress::ScriptClearCinematicFlags()
{
    FUNCTION_MARKER(0x80016F24, "SLUS_008.06");
    uint32 flags = this->game_flags;
    this->game_flags = flags & 0xffffff6f;
    return 1;
}

uint32 GameProgress::ScriptSetLevelWord(const ScriptAssignment &args)
{
    FUNCTION_MARKER(0x80017FF8, "SLUS_008.06");
    uint32 index = args.target & 0x3fffffff;
    if (index < 6)
        script_level_vals[index] = args.val;
    else if (index < 9)
        level_category_counts[index - 6] = args.val;
    else
        abort();
    return 3;
}

uint32 ScriptSkipTwoWordsOpcode73(void)
{
    FUNCTION_MARKER(0x80017598, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode74(void)
{
    FUNCTION_MARKER(0x800175a0, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode75(void)
{
    FUNCTION_MARKER(0x800175a8, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode81(void)
{
    FUNCTION_MARKER(0x80017dc0, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode82(void)
{
    FUNCTION_MARKER(0x80017dc8, "SLUS_008.06");
    return 2;
}

uint32 ScriptSuspensionState::ResetScriptAuxiliaryVariables()
{
    FUNCTION_MARKER(0x800151ac, "SLUS_008.06");
    this->ClearAuxiliaryVariables();
    return 0;
}

uint32 ScriptSuspensionState::ScheduleCallback(ObjectSlot *object, uint32 frames, ScriptTimedSlot::PollHandler poll, uint32 controls_reference, uint32 completion_script)
{
    FUNCTION_MARKER(0x80015304, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(object).state.render;
    for (uint32 index = 0; index < timer_count; ++index)
    {
        ScriptTimedSlot &rec = timed_slots[index];
        uint32 active = rec.remaining;
        if (active == 0)
        {
            rec.remaining = frames;
            rec.owner = object;
            rec.poll = poll;
            rec.controls_reference = controls_reference;
            rec.completion_script = completion_script;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                rec.position[axis] = (uint16)actor.pose.pos.component[axis];
            }
            for (uint32 i = 0; i < 4; ++i)
            {
                rec.rotation[i] = (uint16)actor.pose.angles.component[i];
            }
            uint32 identity = actor.serial;
            sint32 select = (sint16)select_next_slot;
            rec.object_serial = identity;
            if (select != 0)
            {
                sel_slot = (uint16)index;
                select_next_slot = 0;
            }
            return 0;
        }
    }
    return 0;
}

uint32 ScriptSuspensionState::DelayFrames(ObjectSlot *object, const ScriptDelay &args, uint32 reference)
{
    FUNCTION_MARKER(0x800153C8, "SLUS_008.06");
    ScheduleCallback(object, args.frames, 0, 0, reference + (uint32)sizeof(ScriptDelay));
    return 0;
}

uint32 ScriptSuspensionState::DelayUntilFrame(ObjectSlot *object, const ScriptDelay &args, uint32 reference)
{
    FUNCTION_MARKER(0x800153fc, "SLUS_008.06");
    uint32 destination = args.frames;
    uint32 base = game_progress.pacing.render_frames;
    ScheduleCallback(object, destination - base, 0, 0, reference + (uint32)sizeof(ScriptDelay));
    return 1;
}

uint32 ScriptSuspensionState::SetVariable(const ScriptAssignment &args)
{
    FUNCTION_MARKER(0x80016A44, "SLUS_008.06");
    uint32 index = args.target;
    uint32 value = args.val;
    Variable(index) = value;
    return 3;
}

uint32 ScriptSuspensionState::AndVariables(const ScriptLogic &args)
{
    FUNCTION_MARKER(0x80016aa0, "SLUS_008.06");
    uint8 destination = args.dst;
    uint8 left_idx = args.left;
    uint8 right_idx = args.right;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    Variable(destination) = left & right;
    return 2;
}

uint32 ScriptSuspensionState::OrVariables(const ScriptLogic &args)
{
    FUNCTION_MARKER(0x80016ae4, "SLUS_008.06");
    uint8 destination = args.dst;
    uint8 left_idx = args.left;
    uint8 right_idx = args.right;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    Variable(destination) = left | right;
    return 2;
}

uint32 ScriptSuspensionState::XorVariables(const ScriptLogic &args)
{
    FUNCTION_MARKER(0x80016b28, "SLUS_008.06");
    uint8 destination = args.dst;
    uint8 left_idx = args.left;
    uint8 right_idx = args.right;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    Variable(destination) = left ^ right;
    return 2;
}

uint32 ScriptSuspensionState::BranchIfNonzero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016B6C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 index = args.variable;
    uint32 value = Variable(index);
    uint32 sequence = args.sequence;
    return BranchToSequence(object, sequence, value != 0, frame);
}

uint32 ScriptSuspensionState::BranchIfZero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016bdc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 index = args.variable;
    uint32 value = Variable(index);
    uint32 sequence = args.sequence;
    return BranchToSequence(object, sequence, value == 0, frame);
}

uint32 ScriptSuspensionState::BranchIfEqual(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016c4c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 left_idx = args.variable;
    uint8 right_idx = args.operand;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    uint32 sequence = args.sequence;
    return BranchToSequence(object, sequence, left == right, frame);
}

uint32 ScriptSuspensionState::BranchIfByteEqual(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016CD0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 index = args.variable;
    uint32 expected = args.operand;
    uint32 value = Variable(index);
    uint32 sequence = args.sequence;
    return BranchToSequence(object, sequence, value == expected, frame);
}

uint32 ScriptSuspensionState::CallSequence(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016DBC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 sequence = args.sequence;
    this->RunObjectScript(object, sequence + 4, frame);
    return 2;
}

uint32 ScriptSuspensionState::AddVariables(const ScriptLogic &args)
{
    FUNCTION_MARKER(0x80016e20, "SLUS_008.06");
    uint8 destination = args.dst;
    uint8 left_idx = args.left;
    uint8 right_idx = args.right;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    Variable(destination) = left + right;
    return 2;
}

uint32 ScriptSuspensionState::SubtractVariables(const ScriptLogic &args)
{
    FUNCTION_MARKER(0x80016e64, "SLUS_008.06");
    uint8 destination = args.dst;
    uint8 left_idx = args.left;
    uint8 right_idx = args.right;
    uint32 left = Variable(left_idx);
    uint32 right = Variable(right_idx);
    Variable(destination) = left - right;
    return 2;
}

uint32 ScriptSuspensionState::JumpDirect(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016ea8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 sequence = args.sequence;
    this->RunObjectScript(object, sequence, frame);
    return 0;
}

uint32 ScriptSuspensionState::CallDirect(ObjectSlot *object, const ScriptCall &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016edc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 sequence = args.sequence;
    this->RunObjectScript(object, sequence, frame);
    return 2;
}

uint32 ScriptSuspensionState::ScheduleControls(ObjectSlot *object, const ScriptControlsCommand &args, uint32 reference)
{
    FUNCTION_MARKER(0x8001722c, "SLUS_008.06");
    ScheduleCallback(object, args.duration, &ScriptControlsCommand::PollControls, reference, 0);
    return 3;
}

uint32 ScriptSuspensionState::DispatchValue(const ScriptValueCommand &args)
{
    FUNCTION_MARKER(0x800172dc, "SLUS_008.06");
    uint32 selector_word = args.selector;
    if ((sint32)selector_word < 0)
    {
        uint32 selector = selector_word >> 16;
        uint32 value = args.val;
        uint32 key = (uint16)selector_word;
        selector &= 0x7fff;
        // the top 64 reference codes select variables in reverse order
        uint32 variable = 0x7ffffffc - value;
        if (variable < ScriptSuspensionState::variable_count)
            value = this->variables[variable];
        key = (uint32)((sint32)(key << 16) >> 16);
        if (selector != 0)
            DispatchFailure("script value", InvalidValueTarget(selector));
        // the original value callback ignores both operands
        (void)key;
        (void)value;
        IgnoreSelectedScriptValue();
    }
    else
    {
        uint32 value = args.val;
        (void)value;
        IgnoreDirectScriptValue();
    }
    return 3;
}

uint32 ScriptSuspensionState::RegisterThreshold(const ThresholdCommand &args)
{
    FUNCTION_MARKER(0x80017384, "SLUS_008.06");
    uint32 index = args.slot;
    uint32 rising_script = args.rising;
    uint32 falling_script = args.falling;
    uint32 threshold_height = args.height;
    if (index < threshold_count)
    {
        ScriptThresholdSlot &slot = threshold_slots[index];
        slot.threshold = (uint16)threshold_height;
        if (rising_script != 0)
            slot.rising = rising_script + 4;
        if (falling_script != 0)
            slot.falling = falling_script + 4;
    }
    return 4;
}

uint32 ScriptSuspensionState::CancelThreshold(const CancelThresholdCommand &args)
{
    FUNCTION_MARKER(0x800173e0, "SLUS_008.06");
    uint32 index = (uint32)args.slot;
    if (index < threshold_count)
        threshold_slots[index].Cancel();
    return 2;
}

uint32 ScriptSuspensionState::BranchOnPlacementFlags(ObjectSlot *object, const PlacementBranchCommand &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80017e80, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 target = args.placement;
    if (target == 0)
        return 2;
    uint32 flags = level_res.Placement(target).flags;
    if ((flags & 0x18) != 8)
        return 2;
    uint32 sequence = args.sequence;
    if (sequence == 0)
        return 2;
    this->RunObjectScript(object, sequence, frame);
    return 0;
}

uint32 ScriptSuspensionState::JumpIfNonzero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800182bc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 index = args.variable;
    uint32 value = Variable(index);
    if (value == 0)
        return 3;
    uint32 sequence = args.sequence;
    if (sequence == 0)
        return 3;
    this->RunObjectScript(object, sequence, frame);
    return 0;
}

uint32 ScriptSuspensionState::JumpIfZero(ObjectSlot *object, const ScriptBranch &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018314, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint8 index = args.variable;
    uint32 value = Variable(index);
    if (value != 0)
        return 3;
    uint32 sequence = args.sequence;
    if (sequence == 0)
        return 3;
    this->RunObjectScript(object, sequence, frame);
    return 0;
}

uint32 ScriptSuspensionState::RegisterPlainText(uint32 command)
{
    FUNCTION_MARKER(0x8001836c, "SLUS_008.06");
    for (uint32 slot_index = 0; slot_index < text_count; ++slot_index)
    {
        ScriptTextSlot &slot = text_slots[slot_index];
        if (slot.text != 0)
            continue;
        const ScriptTextCommand &args = ScriptCommand<ScriptTextCommand>(command);
        StartCaption(slot, args, 0);
        return 4;
    }
    return 4;
}

uint32 ScriptSuspensionState::RegisterWideText(uint32 command)
{
    FUNCTION_MARKER(0x800183e8, "SLUS_008.06");
    for (uint32 slot_index = 0; slot_index < text_count; ++slot_index)
    {
        ScriptTextSlot &slot = text_slots[slot_index];
        if (slot.text != 0)
            continue;
        const WideTextCommand &wide = ScriptCommand<WideTextCommand>(command);
        const ScriptTextCommand &args = wide.base;
        StartCaption(slot, args, 1);
        slot.scale = wide.scale;
        return 5;
    }
    return 5;
}

uint32 ScriptSuspensionState::ExecuteCommands(ObjectSlot *object, uint32 sequence, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018d1c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 step = 1;
    do
    {
        uint32 flags = game_progress.game_flags;
        uint32 opcode = ScriptCommand<ScriptInstruction>(sequence).opcode;
        if ((flags & 0x40) == 0 || (opcode & 0x80000000) == 0)
        {
            uint32 index = opcode & 0x3fffffff;
            if (index >= command_count)
                return DispatchFailure("script opcode", opcode);
            step = script_actions[index].handler(object, sequence, frame);
        }
        sequence += step << 2;
    } while (step != 0);
    return 0;
}

uint32 ScriptSuspensionState::RunObjectScript(ObjectSlot *object, uint32 sequence, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018de0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return ExecuteCommands(object, sequence, frame);
}

uint32 ScriptSuspensionState::UpdateTimedScripts(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80018e40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x190;
    ObjectSlot *threshold_player = &player_lifecycle.default_slot;
    object_pool.ResetTimedObject(frame + 0x10);
    bool text_outputs = false;
    TextFormatOperands operands;
    for (uint32 slot = 0; slot < text_count; ++slot)
    {
        ScriptTextSlot &caption = text_slots[slot];
        uint32 &remaining = Variable((uint32)caption.variable_idx);
        if ((sint32)remaining <= 0 || caption.text == 0)
            continue;
        caption.Queue(text_outputs, operands);
        text_outputs = true;
        --remaining;
        if ((sint32)remaining <= 0)
            caption.text = 0;
    }
    for (uint32 slot = 0; slot < timer_count; ++slot)
    {
        ScriptTimedSlot &rec = this->timed_slots[slot];
        if ((sint32)rec.remaining <= 0)
            continue;
        ObjectSlot *owner = rec.owner;
        uint32 expected = rec.object_serial;
        uint32 identity = ObjectSlot::Checked(owner).state.render.serial;
        ObjectSlot *sel = &object_pool.timed_slot;
        if (identity == expected)
            sel = owner;
        else
        {
            // completion scripts can schedule this same temporary again
            ObjectRenderState &snapshot = object_pool.timed_slot.state.render;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                snapshot.pose.pos.component[axis] = (sint16)rec.position[axis];
            }
            for (uint32 lane = 0; lane < 4; ++lane)
            {
                snapshot.pose.angles.component[lane] = (sint16)rec.rotation[lane];
            }
            snapshot.serial = 0xffffffff;
        }
        if (rec.controls_reference != 0 && rec.poll)
        {
            const ScriptControlsCommand &controls = ScriptCommand<ScriptControlsCommand>(rec.controls_reference);
            if ((controls.*rec.poll)() != 0)
                ++rec.remaining;
        }
        uint32 value = rec.remaining - 1;
        rec.remaining = value;
        if (value != 0)
            continue;
        sint32 tagged = (sint16)this->sel_slot;
        if ((sint32)slot == tagged)
            this->sel_slot = 0xffff;
        uint32 sequence = rec.completion_script;
        if (sequence != 0)
            script_suspension.RunObjectScript(sel, sequence, frame);
    }
    for (uint32 slot = 0; slot < threshold_count; ++slot)
    {
        uint32 sequence = this->threshold_slots[slot].rising;
        if (sequence != 0)
        {
            sint32 previous = (sint16)script_pos.previous[2];
            sint32 threshold = (sint16)this->threshold_slots[slot].threshold;
            if (previous < threshold)
            {
                sint32 current = threshold_player->state.render.pose.pos.xyz.z;
                if (current >= threshold)
                {
                    script_suspension.RunObjectScript(threshold_player, sequence, frame);
                }
            }
        }
        sequence = this->threshold_slots[slot].falling;
        if (sequence != 0)
        {
            sint32 previous = (sint16)script_pos.previous[2];
            sint32 threshold = (sint16)this->threshold_slots[slot].threshold;
            if (previous >= threshold)
            {
                sint32 current = threshold_player->state.render.pose.pos.xyz.z;
                if (current < threshold)
                {
                    script_suspension.RunObjectScript(threshold_player, sequence, frame);
                }
            }
        }
    }
    uint32 value = (uint16)threshold_player->state.render.pose.pos.xyz.x;
    script_pos.previous[0] = (uint16)value;
    value = (uint16)threshold_player->state.render.pose.pos.xyz.y;
    script_pos.previous[1] = (uint16)value;
    value = (uint16)threshold_player->state.render.pose.pos.xyz.z;
    script_pos.previous[2] = (uint16)value;
    return value;
}
