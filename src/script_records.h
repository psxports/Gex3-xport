#ifndef SCRIPT_RECORDS_H
#define SCRIPT_RECORDS_H

#include <stddef.h>

#include "xport.h"

struct ObjectSlot;

struct PlayerTransformCommand
{
    uint32 opcode;
    uint16 center[3];
    sint16 angle;
    uint16 offset[3];
    uint16 reserved;

    uint32 TransformPlayerFromScript(ObjectSlot *object, uint32 guest_stack) const;
    uint32 ScriptApplyPlayerTransform(ObjectSlot *object, uint32 guest_stack) const;
};

typedef char PlayerTransformLayout[sizeof(PlayerTransformCommand) == 20 && offsetof(PlayerTransformCommand, angle) == 10 && offsetof(PlayerTransformCommand, offset) == 12 ? 1 : -1];

struct ScriptValueCommand
{
    uint32 opcode;
    uint32 selector;
    uint32 val;
};

typedef char ScriptValueCommandSize[sizeof(ScriptValueCommand) == 12 ? 1 : -1];

struct ThresholdCommand
{
    uint32 opcode;
    uint16 slot;
    uint16 height;
    uint32 rising;
    uint32 falling;
};

typedef char ThresholdCommandSize[sizeof(ThresholdCommand) == 16 ? 1 : -1];

struct CancelThresholdCommand
{
    uint32 opcode;
    sint16 slot;
    uint16 reserved;
};

typedef char CancelThresholdCommandSize[sizeof(CancelThresholdCommand) == 8 ? 1 : -1];

struct PlacementBranchCommand
{
    uint32 opcode;
    uint32 placement;
    uint32 sequence;
};

typedef char PlacementBranchCommandSize[sizeof(PlacementBranchCommand) == 12 ? 1 : -1];

struct ScriptAssignment
{
    uint32 opcode;
    uint32 target;
    uint32 val;

    uint32 SetCounter(ObjectSlot *, uint32) const;
};

typedef char ScriptAssignmentSize[sizeof(ScriptAssignment) == 12 ? 1 : -1];

struct ScriptLogic
{
    uint32 opcode;
    uint8 dst;
    uint8 left;
    uint8 right;
    uint8 reserved;
};

typedef char ScriptLogicSize[sizeof(ScriptLogic) == 8 ? 1 : -1];

struct ScriptBranch
{
    uint32 opcode;
    uint8 variable;
    uint8 operand;
    uint16 reserved;
    uint32 sequence;
};

typedef char ScriptBranchSize[sizeof(ScriptBranch) == 12 ? 1 : -1];

struct StartVibrationCommand
{
    uint32 opcode;
    sint16 kind;
    sint16 idx;
    sint16 mode;
    sint16 strength;
    sint16 scale;
    sint16 repeat;

    uint32 Start(ObjectSlot *, uint32) const;
};

typedef char StartVibrationCommandSize[sizeof(StartVibrationCommand) == 16 ? 1 : -1];

struct StopVibrationCommand
{
    uint32 opcode;
    sint16 kind;
    sint16 idx;

    uint32 Stop(ObjectSlot *, uint32) const;
};

typedef char StopVibrationCommandSize[sizeof(StopVibrationCommand) == 8 ? 1 : -1];

struct VibrationStrengthCommand
{
    uint32 opcode;
    sint16 kind;
    sint16 idx;
    sint16 reserved;
    sint16 strength;

    uint32 SetStrength(ObjectSlot *, uint32) const;
};

typedef char VibrationStrengthCommandSize[sizeof(VibrationStrengthCommand) == 12 ? 1 : -1];

struct TrailAnimationCommand
{
    uint32 opcode;
    sint16 value;
    sint16 animation;

    uint32 SelectAnimation(ObjectSlot *, uint32) const;
};

typedef char TrailAnimationCommandSize[sizeof(TrailAnimationCommand) == 8 ? 1 : -1];

struct MorphCommand
{
    uint32 opcode;
    uint32 target;
    uint16 duration;
    uint16 fade;
    uint16 hold;
    uint16 options;

    uint32 ToResource(ObjectSlot *object, uint32 guest_stack) const;
    uint32 ToPlacement(ObjectSlot *object, uint32 guest_stack) const;
};

typedef char MorphCommandSize[sizeof(MorphCommand) == 16 ? 1 : -1];

struct ObjectVisibilityCommand
{
    uint32 opcode;
    sint16 enabled;
    sint16 use_player;

    uint32 SetVisibility(ObjectSlot *object, uint32) const;
};

typedef char ObjectVisibilityCommandSize[sizeof(ObjectVisibilityCommand) == 8 ? 1 : -1];

struct PlacementFadeCommand
{
    uint32 opcode;
    uint32 placement;
    sint32 duration;

    uint32 FadeIn(ObjectSlot *, uint32 guest_stack) const;
    uint32 FadeOut(ObjectSlot *, uint32) const;
};

typedef char PlacementFadeCommandSize[sizeof(PlacementFadeCommand) == 12 ? 1 : -1];

struct SpawnChunksCommand
{
    uint32 opcode;
    uint32 count;

    uint32 SpawnChunks(ObjectSlot *object, uint32 guest_stack) const;
};

typedef char SpawnChunksCommandSize[sizeof(SpawnChunksCommand) == 8 ? 1 : -1];

struct RandomVoiceCommand
{
    uint32 opcode;
    uint32 key;
    uint32 divisor;

    uint32 RequestRandom(ObjectSlot *, uint32) const;
    uint32 SetDefault(ObjectSlot *, uint32) const;
};

typedef char RandomVoiceCommandSize[sizeof(RandomVoiceCommand) == 12 ? 1 : -1];

struct ScriptSoundCommand
{
    uint32 opcode;
    uint32 mode;

    uint32 ControlSound(ObjectSlot *, uint32) const;
};

typedef char ScriptSoundCommandSize[sizeof(ScriptSoundCommand) == 8 ? 1 : -1];

struct SequenceVolumeCommand
{
    uint32 opcode;
    uint32 volume;

    uint32 SetVolume(ObjectSlot *, uint32) const;
};

typedef char SequenceVolumeCommandSize[sizeof(SequenceVolumeCommand) == 8 ? 1 : -1];

struct VoiceRequestCommand
{
    uint32 opcode;
    uint32 key;
    uint32 enabled;

    uint32 RequestVoice(ObjectSlot *, uint32) const;
};

typedef char VoiceRequestCommandSize[sizeof(VoiceRequestCommand) == 12 ? 1 : -1];

struct LevelPositionCommand
{
    uint32 opcode;
    uint8 name[12];
    uint16 position[3];
    uint16 reserved;

    uint32 EnterLevel(ObjectSlot *, uint32 guest_stack) const;
};

typedef char LevelPositionCommandSize[sizeof(LevelPositionCommand) == 24 ? 1 : -1];

struct LightIndexCommand
{
    uint32 opcode;
    uint8 light;
    uint8 reserved[3];

    uint32 SetLightIndex(ObjectSlot *object, uint32) const;
};

typedef char LightIndexCommandSize[sizeof(LightIndexCommand) == 8 ? 1 : -1];

struct MovePlayerCommand
{
    uint32 opcode;
    uint16 pos[3];
    uint16 reserved;

    uint32 MovePlayerToPosition(ObjectSlot *, uint32 guest_stack) const;
};

typedef char MovePlayerCommandSize[sizeof(MovePlayerCommand) == 12 ? 1 : -1];

struct ObjectLayerCommand
{
    uint32 opcode;
    uint32 layer;

    uint32 SetLayer(ObjectSlot *object, uint32) const;
};

typedef char ObjectLayerCommandSize[sizeof(ObjectLayerCommand) == 8 ? 1 : -1];

struct PlacementEventCommand
{
    uint32 opcode;
    uint32 placement;
    uint32 payload;

    uint32 SendEvent(ObjectSlot *object, uint32 guest_stack) const;
};

typedef char PlacementEventCommandSize[sizeof(PlacementEventCommand) == 12 ? 1 : -1];

struct PlacementLightCommand
{
    uint32 opcode;
    uint32 placement;
    uint8 light;
    uint8 reserved[3];

    uint32 SetLightIndex(ObjectSlot *, uint32) const;
};

typedef char PlacementLightCommandSize[sizeof(PlacementLightCommand) == 12 ? 1 : -1];

struct PlacementModelCommand
{
    uint32 opcode;
    uint32 placement;
    uint16 model;
    uint16 reserved;

    uint32 SetModel(ObjectSlot *, uint32) const;
};

typedef char PlacementModelCommandSize[sizeof(PlacementModelCommand) == 12 ? 1 : -1];

struct PlayerProfileCommand
{
    uint32 opcode;
    uint32 profile;

    uint32 ApplyProfile(ObjectSlot *, uint32) const;
};

typedef char PlayerProfileCommandSize[sizeof(PlayerProfileCommand) == 8 ? 1 : -1];

struct SceneGroupCommand
{
    uint32 opcode;
    uint32 grp;

    uint32 Hide(ObjectSlot *, uint32) const;
    uint32 Show(ObjectSlot *, uint32) const;
};

typedef char SceneGroupCommandSize[sizeof(SceneGroupCommand) == 8 ? 1 : -1];

struct TerrainVisibilityCommand
{
    uint32 opcode;
    uint32 nodes;

    uint32 Hide(ObjectSlot *, uint32) const;
    uint32 Show(ObjectSlot *, uint32) const;
};

typedef char TerrainVisibilityCommandSize[sizeof(TerrainVisibilityCommand) == 8 ? 1 : -1];

struct MinimumHeightCommand
{
    uint32 opcode;
    uint32 height;

    uint32 SetMinimumHeight(ObjectSlot *, uint32) const;
};

typedef char MinimumHeightCommandSize[sizeof(MinimumHeightCommand) == 8 ? 1 : -1];

struct TransitionPlacementCommand
{
    uint32 opcode;
    uint32 duration;
    uint32 placement;

    uint32 SetTransitionPlacement(ObjectSlot *, uint32) const;
};

typedef char TransitionPlacementCommandSize[sizeof(TransitionPlacementCommand) == 12 ? 1 : -1];

struct TerrainStreamCommand
{
    uint32 opcode;
    uint32 target;

    uint32 Resume(ObjectSlot *, uint32) const;
    uint32 Pause(ObjectSlot *, uint32) const;
};

typedef char TerrainStreamCommandSize[sizeof(TerrainStreamCommand) == 8 ? 1 : -1];

struct PlacementCommand
{
    uint32 opcode;
    uint32 placement_reference;

    uint32 Disable(ObjectSlot *, uint32 guest_stack) const;
    uint32 Enable(ObjectSlot *, uint32 guest_stack) const;
    uint32 EnablePath(ObjectSlot *, uint32) const;
    uint32 DisablePath(ObjectSlot *, uint32) const;
    uint32 Suspend(ObjectSlot *, uint32 guest_stack) const;
    uint32 Resume(ObjectSlot *, uint32 guest_stack) const;
    uint32 ClearRemovalFlag(ObjectSlot *, uint32) const;
    uint32 SpawnRelative(ObjectSlot *src_object, uint32 guest_stack) const;
    uint32 Spawn(ObjectSlot *, uint32 guest_stack) const;
    uint32 ProtectFromRemoval(ObjectSlot *, uint32) const;
    uint32 AllowRemoval(ObjectSlot *, uint32) const;
};

typedef char PlacementCommandLayout[sizeof(PlacementCommand) == 8 && offsetof(PlacementCommand, placement_reference) == 4 ? 1 : -1];

struct LevelColorCommand
{
    uint32 opcode;
    uint8 rgb[3];
    uint8 reserved;
};

typedef char LevelColorCommandSize[sizeof(LevelColorCommand) == 8 ? 1 : -1];

struct ShortAudioCommand
{
    uint32 opcode;
    uint32 skipped_operand;

    uint32 SkipShortAudioOpcode26(ObjectSlot *, uint32) const;
    uint32 SkipShortAudioOpcode27(ObjectSlot *, uint32) const;
    uint32 SkipShortAudioOpcode28(ObjectSlot *, uint32) const;
};

typedef char ShortAudioCommandSize[sizeof(ShortAudioCommand) == 8 ? 1 : -1];

struct AudioScriptCommand
{
    uint32 PlaySequence(ObjectSlot *, uint32) const;

    uint32 opcode;
    uint32 sequence_or_var_idx;
    uint32 bank_idx_or_val;

    uint32 DispatchAudioOpcode29(ObjectSlot *, uint32) const;
    uint32 DispatchAudioOpcode30(ObjectSlot *, uint32) const;
    uint32 SetVariable(ObjectSlot *, uint32) const;
    void Dispatch() const;
};

typedef char AudioScriptCommandSize[sizeof(AudioScriptCommand) == 12 ? 1 : -1];

struct ScriptCall
{
    uint32 opcode;
    uint32 sequence;
};

typedef char ScriptCallSize[sizeof(ScriptCall) == 8 ? 1 : -1];

struct CameraTargetFlagsCommand
{
    uint32 opcode;
    uint32 flags;
};

typedef char CameraTargetFlagsCommandSize[sizeof(CameraTargetFlagsCommand) == 8 ? 1 : -1];

struct CameraStateCommand
{
    uint32 opcode;
    uint32 state;
};

typedef char CameraStateCommandSize[sizeof(CameraStateCommand) == 8 ? 1 : -1];

struct CameraTargetResourceCommand
{
    uint32 opcode;
    uint32 target;
};

typedef char CameraTargetResourceCommandSize[sizeof(CameraTargetResourceCommand) == 8 ? 1 : -1];

struct CameraDirectionCommand
{
    uint32 opcode;
    uint32 direction;
};

typedef char CameraDirectionCommandSize[sizeof(CameraDirectionCommand) == 8 ? 1 : -1];

struct CameraParameterCommand
{
    uint32 opcode;
    uint32 idx;
    uint32 val;
};

typedef char CameraParameterCommandSize[sizeof(CameraParameterCommand) == 12 ? 1 : -1];

struct CameraMaskCommand
{
    uint32 opcode;
    uint32 mask;
};

typedef char CameraMaskCommandSize[sizeof(CameraMaskCommand) == 8 ? 1 : -1];

struct FarDistanceCommand
{
    uint32 opcode;
    uint32 distance;
};

typedef char FarDistanceCommandSize[sizeof(FarDistanceCommand) == 8 ? 1 : -1];

struct ModelReflectionCommand
{
    uint32 opcode;
    uint32 plane;
};

typedef char ModelReflectionCommandSize[sizeof(ModelReflectionCommand) == 8 ? 1 : -1];

struct NearFogCommand
{
    uint32 opcode;
    uint16 distance;
    uint16 reserved;
};

typedef char NearFogCommandSize[sizeof(NearFogCommand) == 8 ? 1 : -1];

struct FogDistanceCommand
{
    uint32 opcode;
    uint16 distance;
    uint16 reserved;
};

typedef char FogDistanceCommandSize[sizeof(FogDistanceCommand) == 8 ? 1 : -1];

struct CameraShakeCommand
{
    uint32 opcode;
    uint32 frames;
    uint32 amplitude;
};

typedef char CameraShakeCommandSize[sizeof(CameraShakeCommand) == 12 ? 1 : -1];

struct CameraPathCommand
{
    uint32 opcode;
    uint32 mode;
    uint32 placement;
};

typedef char CameraPathCommandSize[sizeof(CameraPathCommand) == 12 ? 1 : -1];

struct ScreenTransitionCommand
{
    uint32 opcode;
    uint16 mode;
    sint16 duration;
};

typedef char ScreenTransitionCommandSize[sizeof(ScreenTransitionCommand) == 8 ? 1 : -1];

struct LevelBlendCommand
{
    uint32 opcode;
    uint32 blend;
};

typedef char LevelBlendCommandSize[sizeof(LevelBlendCommand) == 8 ? 1 : -1];

struct LevelScaleCommand
{
    uint32 opcode;
    uint32 scale;
};

typedef char LevelScaleCommandSize[sizeof(LevelScaleCommand) == 8 ? 1 : -1];

struct ScriptToggleCommand
{
    uint32 opcode;
    uint32 enabled;
};

typedef char ScriptToggleCommandSize[sizeof(ScriptToggleCommand) == 8 ? 1 : -1];

struct OrderingDepthCommand
{
    uint32 opcode;
    uint32 depth;
};

typedef char OrderingDepthCommandSize[sizeof(OrderingDepthCommand) == 8 ? 1 : -1];

struct BucketShiftCommand
{
    uint32 opcode;
    uint32 shift;
};

typedef char BucketShiftCommandSize[sizeof(BucketShiftCommand) == 8 ? 1 : -1];

struct TargetPositionCommand
{
    uint32 opcode;
    uint16 pos[4];
};

typedef char TargetPositionCommandSize[sizeof(TargetPositionCommand) == 12 ? 1 : -1];

struct ScriptDelay
{
    uint32 opcode;
    uint32 frames;
};

typedef char ScriptDelaySize[sizeof(ScriptDelay) == 8 ? 1 : -1];

struct ScriptControlsCommand
{
    uint32 opcode;
    uint32 duration;
    uint32 buttons;

    uint32 PollControls() const;
};

typedef char ScriptControlsCommandSize[sizeof(ScriptControlsCommand) == 12 ? 1 : -1];

struct ScriptTextCommand
{
    uint32 opcode;
    sint16 x;
    sint16 y;
    sint16 duration;
    sint16 variable;
    uint32 text;
};

struct WideTextCommand
{
    ScriptTextCommand base;
    uint32 scale;
};

typedef char ScriptTextSize[sizeof(ScriptTextCommand) == 16 && sizeof(WideTextCommand) == 20 ? 1 : -1];

#endif
