#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "level_selection.h"

uint32 ScriptStopOpcode60(void)
{
    FUNCTION_MARKER(0x80016ed4, "SLUS_008.06");
    return 0;
}

uint32 ScriptSkipTwoWordsOpcode5(void)
{
    FUNCTION_MARKER(0x800154d4, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode6(void)
{
    FUNCTION_MARKER(0x800154dc, "SLUS_008.06");
    return 2;
}

struct PlacementFrameCommand
{
    uint32 opcode;
    uint32 placement;
    uint8 frame;
    uint8 reserved[3];
};

uint32 LevelResourceList::ScriptSetPlacementFrame(uint32 command)
{
    FUNCTION_MARKER(0x800154e4, "SLUS_008.06");
    uint32 reference = ScriptCommand<PlacementCommand>(command).placement_reference;
    ObjectSlot *object = this->Placement(reference).object;
    if (object != 0)
    {
        uint32 value = ScriptCommand<PlacementFrameCommand>(command).frame;
        object->state.render.pose.frame = (sint16)value;
    }
    return 2;
}

uint32 PlacementModelCommand::SetModel(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015510, "SLUS_008.06");
    uint32 reference = this->placement;
    ObjectSlot *object = level_res.Placement(reference).object;
    if (object != 0)
    {
        uint32 value = this->model;
        object->state.render.model_idx = (sint16)value;
    }
    return 3;
}

uint32 ScriptSkipTwoWordsOpcode11(void)
{
    FUNCTION_MARKER(0x800155d4, "SLUS_008.06");
    return 2;
}

uint32 GameProgress::ScriptApplyCameraTarget(const CameraTargetFlagsCommand &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015614, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 flags = args.flags;
    this->ApplyCameraTarget(flags, frame);
    return 2;
}

uint32 GameProgress::ScriptSetCameraTargetResource(const CameraTargetResourceCommand &args)
{
    FUNCTION_MARKER(0x80015644, "SLUS_008.06");
    uint32 source = args.target;
    this->SetCameraTargetResource(source);
    return 2;
}

uint32 PlayerProfileCommand::ApplyProfile(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80015668, "SLUS_008.06");
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 index = this->profile;
    ObjectSlot::Checked(player);
    if ((sint32)index >= 0)
        player_lifecycle.asset.ApplyProfile(index);
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode21(void)
{
    FUNCTION_MARKER(0x8001589c, "SLUS_008.06");
    return 2;
}

uint32 ScriptSkipTwoWordsOpcode22(void)
{
    FUNCTION_MARKER(0x800158a4, "SLUS_008.06");
    return 2;
}

uint32 PlayerTransformCommand::TransformPlayerFromScript(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80015ba8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint16 relative[3];
    uint16 rotated[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 coord = (uint16)ObjectSlot::Checked(object).state.render.pose.pos.component[axis];
        uint32 origin = this->center[axis];
        relative[axis] = (uint16)(coord - origin);
        rotated[axis] = relative[axis];
    }
    uint32 rotation = (uint32)this->angle;
    RotateVectorXY(rotated, rotation);
    PlayerDisplacement delta;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        delta.translation.axis[axis] = (uint16)(rotated[axis] - relative[axis] + this->offset[axis]);
    }
    delta.yaw = (uint16)this->angle;
    game_progress.DispatchPlayerDisplacement(delta, frame);
    return 5;
}

uint32 ScriptSkipTwoWordsOpcode127(void)
{
    FUNCTION_MARKER(0x80015cfc, "SLUS_008.06");
    return 2;
}

uint32 ScriptSuspensionState::ScriptSuspendAllPlacements(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80016174, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 count = game_progress.level_bindings.Level().placement_count;
    for (uint32 index = 0; index < count; ++index)
    {
        level_res.PlacementAt(index).flags |= 0x100;
    }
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
        this->saved_player_mode = mode;
    }
    player = &player_lifecycle.default_slot;
    player->state.behavior.player.mode = 7;
    return 1;
}

uint32 ScriptSuspensionState::ScriptResumeAllPlacements()
{
    FUNCTION_MARKER(0x80016248, "SLUS_008.06");
    uint32 count = game_progress.level_bindings.Level().placement_count;
    for (uint32 index = 0; index < count; ++index)
    {
        LevelPlacement &placement = level_res.PlacementAt(index);
        uint32 flags = placement.flags;
        ObjectSlot *object = placement.object;
        placement.flags = flags & 0xfffffeff;
        if (object != 0)
        {
            flags = object->state.render.flags & 0xff7fffff;
            object->state.render.flags = flags;
            if ((flags & 0x00100000) == 0)
            {
                flags = object->state.render.event_flags;
                if ((flags & 0x10000) == 0)
                    object->state.render.event_flags = flags | 0x1000;
            }
        }
    }
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 mode = this->saved_player_mode;
    player->state.behavior.player.mode = mode;
    return 1;
}

uint32 ScriptSkipFiveWordsOpcode107(void)
{
    FUNCTION_MARKER(0x80016820, "SLUS_008.06");
    return 5;
}

uint32 PlacementCommand::Disable(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x800152A4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = placement_reference;
    if (placement != 0)
        level_res.Placement(placement).Disable(frame);
    return 2;
}

uint32 PlacementCommand::Enable(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x800152D4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement = placement_reference;
    if (placement != 0)
        level_res.Placement(placement).Enable(frame);
    return 2;
}

uint32 PlacementCommand::EnablePath(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x8001543c, "SLUS_008.06");
    uint32 reference = placement_reference;
    ObjectSlot *object = level_res.Placement(reference).object;
    if (object != 0)
    {
        uint32 flags = object->state.render.flags;
        if ((flags & 0x00100000) == 0)
        {
            flags = object->state.render.event_flags;
            if ((flags & 0x10000) == 0)
                object->state.render.event_flags = flags | 0x1000;
        }
        object->state.render.flags |= 0x02000000;
    }
    return 2;
}

uint32 PlacementCommand::DisablePath(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800154a4, "SLUS_008.06");
    uint32 reference = placement_reference;
    ObjectSlot *object = level_res.Placement(reference).object;
    if (object != 0)
    {
        uint32 flags = object->state.render.flags;
        object->state.render.flags = flags & 0xfdffffff;
    }
    return 2;
}

uint32 PlacementCommand::ClearRemovalFlag(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80016310, "SLUS_008.06");
    uint32 placement = placement_reference;
    LevelPlacement &entry = level_res.Placement(placement);
    uint32 flags = entry.flags;
    entry.flags = flags & 0xffffffef;
    return 2;
}

struct PlacementListCommand
{
    uint32 opcode;
    uint32 list;
};

static PlacementList ScriptPlacements(uint32 command)
{
    uint32 list = ScriptCommand<PlacementListCommand>(command).list;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = list - file.address;
    if (!file.data || offset & 3 || offset > file.bytes || file.bytes - offset < sizeof(sint32))
        abort();
    if (*(const sint32 *)(file.data + offset) <= 0)
    {
        PlacementList empty = {0, 0};
        return empty;
    }
    return level_res.ReadPlacementList(list);
}

uint32 LevelResourceList::ScriptDisablePlacementGroup(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800175B0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const PlacementList grp = ScriptPlacements(command);
    for (uint32 i = 0; i < grp.count; ++i)
    {
        uint32 placement = grp.members[i];
        if (placement)
            this->Placement(placement).Disable(frame);
    }
    return 2;
}

uint32 LevelResourceList::ScriptEnablePlacementGroup(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80017618, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const PlacementList grp = ScriptPlacements(command);
    for (uint32 i = 0; i < grp.count; ++i)
    {
        uint32 placement = grp.members[i];
        if (placement)
            this->Placement(placement).Enable(frame);
    }
    return 2;
}

uint32 PlacementEventCommand::SendEvent(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8001553C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 placement_ref = this->placement;
    if (placement_ref != 0)
    {
        object = level_res.Placement(placement_ref).object;
    }
    if (object == 0)
        return 3;
    ObjectEventHandler target = ObjectSlot::Checked(object).state.render.event_handler;
    if (!target.Empty())
    {
        uint32 event_payload = this->payload;
        target.Invoke(object, &game_progress, 9, event_payload, frame);
    }
    return 3;
}

uint32 LightIndexCommand::SetLightIndex(ObjectSlot *object, uint32) const
{
    FUNCTION_MARKER(0x80015600, "SLUS_008.06");
    uint32 value = this->light;
    ObjectSlot::Checked(object).state.render.light_idx = (sint16)value;
    return 2;
}

uint32 GameProgress::DispatchPlayerDisplacement(const PlayerDisplacement &delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80015B50, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    ObjectSlot *object = this->level_bindings.player;
    ObjectEventHandler target = ObjectSlot::Checked(object).state.render.event_handler;
    target.Invoke(object, this, 13, delta, frame);
    return this->camera_modes.ApplyPlayerDisplacement(delta, frame);
}

uint32 GameProgress::ScriptSetFarDistance(const FarDistanceCommand &args)
{
    FUNCTION_MARKER(0x80015CCC, "SLUS_008.06");
    uint32 value = args.distance;
    this->frustum.SetFarDistance(value);
    return 2;
}

uint32 GameProgress::ScriptSetOrderingDepth(const OrderingDepthCommand &args)
{
    FUNCTION_MARKER(0x80015d04, "SLUS_008.06");
    uint32 value = args.depth;
    uint32 shift = this->depth_bucket_shift;
    uint32 limit = this->level_bindings.Level().ordering_bucket_count;
    value = (uint32)((sint32)value >> (shift & 31));
    if ((sint32)limit < (sint32)value)
        this->ordering_bucket_count = limit;
    else
        this->ordering_bucket_count = value;
    return 2;
}

uint32 GameProgress::ScriptSetDepthBucketShift(const BucketShiftCommand &args)
{
    FUNCTION_MARKER(0x80015d40, "SLUS_008.06");
    uint32 shift = args.shift;
    uint32 depth = this->ordering_bucket_count;
    uint32 prev_shift = this->depth_bucket_shift;
    SetGteDepthScale(0x555 >> (shift & 31), 0x400 >> (shift & 31));
    depth <<= prev_shift & 31;
    this->depth_bucket_shift = shift;
    this->level_bindings.Level().depth_bucket_shift = shift;
    depth = (uint32)((sint32)depth >> (shift & 31));
    this->ordering_bucket_count = depth;
    uint32 limit = this->level_bindings.Level().ordering_bucket_count;
    if ((sint32)limit < (sint32)depth)
        this->ordering_bucket_count = limit;
    this->level_allocations.fog.UpdateDepthTable(this->level_bindings.Level());
    return 2;
}

uint32 GameProgress::ScriptHideSceneGroups()
{
    FUNCTION_MARKER(0x80016828, "SLUS_008.06");
    const LevelHeader &scene = this->level_bindings.Level();
    uint32 count = scene.scene_grp_count;
    SceneGroup *grps = level_res.SceneGroups(scene.scene_grps, count);
    for (uint32 i = 0; i < count; ++i)
    {
        grps[i].flags = (uint16)(grps[i].flags | 1);
    }
    return 1;
}

uint32 GameProgress::ScriptShowSceneGroups()
{
    FUNCTION_MARKER(0x80016888, "SLUS_008.06");
    const LevelHeader &scene = this->level_bindings.Level();
    uint32 count = scene.scene_grp_count;
    SceneGroup *grps = level_res.SceneGroups(scene.scene_grps, count);
    for (uint32 i = 0; i < count; ++i)
    {
        grps[i].flags = (uint16)(grps[i].flags & 0xfffffffe);
    }
    return 1;
}

uint32 SceneGroupCommand::Hide(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800168E8, "SLUS_008.06");
    uint32 target = this->grp;
    SceneGroup &scene_grp = *level_res.SceneGroups(target, 1);
    scene_grp.flags = (uint16)(scene_grp.flags | 1);
    return 2;
}

uint32 SceneGroupCommand::Show(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80016908, "SLUS_008.06");
    uint32 target = this->grp;
    SceneGroup &scene_grp = *level_res.SceneGroups(target, 1);
    scene_grp.flags = (uint16)(scene_grp.flags & 0xfffe);
    return 2;
}

uint32 ObjectSlot::ScriptEnableOffscreenDraw()
{
    FUNCTION_MARKER(0x80016928, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.render_flags;
    if ((flags & 4) == 0)
    {
        flags = actor.flags;
        actor.flags = flags | 0x20000000;
    }
    return 1;
}

uint32 ObjectSlot::ScriptDisableOffscreenDraw()
{
    FUNCTION_MARKER(0x80016954, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    actor.flags = flags & 0xdfffffff;
    return 1;
}

uint32 GameProgress::ScriptSetModelReflection(const ModelReflectionCommand &args)
{
    FUNCTION_MARKER(0x80016970, "SLUS_008.06");
    model_reflection_plane = args.plane ? &ScriptCommand<ModelReflectionPlane>(args.plane) : 0;
    return 2;
}

uint32 GameProgress::ScriptSetNearFogDistance(const NearFogCommand &args)
{
    FUNCTION_MARKER(0x8001698c, "SLUS_008.06");
    uint32 value = args.distance;
    this->level_bindings.Level().fog_near = (uint16)value;
    this->level_allocations.fog.UpdateDepthTable(this->level_bindings.Level());
    return 2;
}

uint32 MovePlayerCommand::MovePlayerToPosition(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80017F40, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    const ObjectPose &pose = player_lifecycle.default_slot.state.render.pose;
    PlayerDisplacement delta;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        delta.translation.axis[axis] = (uint16)(this->pos[axis] - pose.pos.component[axis]);
    }
    delta.yaw = 0;
    game_progress.DispatchPlayerDisplacement(delta, frame);
    return 3;
}

static void SetTerrainNodesHidden(uint32 list, bool hidden)
{
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = list - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes)
        abort();
    const uint32 *nodes = (const uint32 *)(file.data + offset);
    uint32 count = (file.bytes - offset) / sizeof(uint32);
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 address = nodes[i];
        if (address == 0)
            return;
        TerrainNode &node = level_res.Node(address);
        node.flags = (uint8)(hidden ? node.flags | 4 : node.flags & 0xfb);
    }
    abort();
}

uint32 TerrainVisibilityCommand::Hide(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018508, "SLUS_008.06");
    uint32 list = this->nodes;
    if (list != 0)
        SetTerrainNodesHidden(list, true);
    return 2;
}

uint32 TerrainVisibilityCommand::Show(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x80018558, "SLUS_008.06");
    SetTerrainNodesHidden(this->nodes, false);
    return 2;
}

uint32 PlacementLightCommand::SetLightIndex(ObjectSlot *, uint32) const
{
    FUNCTION_MARKER(0x800185A0, "SLUS_008.06");
    uint32 placement_ref = this->placement;
    ObjectSlot *object;
    if (placement_ref == 0)
        object = &player_lifecycle.default_slot;
    else
    {
        object = level_res.Placement(placement_ref).object;
        if (object == 0)
            return 3;
    }
    uint32 value = this->light;
    object->state.render.light_idx = (sint16)value;
    return 3;
}

uint32 ObjectLayerCommand::SetLayer(ObjectSlot *object, uint32) const
{
    FUNCTION_MARKER(0x800185E4, "SLUS_008.06");
    uint32 value = this->layer;
    ObjectSlot::Checked(object).state.render.layer = (sint16)((sint32)value < 0 ? 0 : value);
    return 2;
}

struct AnimationKeyCommand
{
    uint32 opcode;
    uint16 anim;
    uint16 key;
};

uint32 ObjectSlot::ScriptSetAnimationKey(uint32 command)
{
    FUNCTION_MARKER(0x8001887C, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 resource = actor.resource;
    const AnimationKeyCommand &args = ScriptCommand<AnimationKeyCommand>(command);
    uint32 animation = args.anim;
    uint32 key = args.key;
    if (resource != 0)
    {
        uint32 anims = level_res.Resource(resource)->anims;
        if (anims != 0)
        {
            sint32 count = level_res.Resource(resource)->anim_count;
            sint32 index = (sint16)animation;
            if (index < count)
            {
                sint32 keys = level_res.Resource(resource)->AnimationAt((uint32)index).frame_count;
                if ((sint16)key < keys)
                {
                    actor.pose.animation = (uint16)animation;
                    actor.pose.frame = (sint16)key;
                }
            }
        }
    }
    return 2;
}

uint32 GameProgress::ScriptSetFarFogDistance(const FogDistanceCommand &args)
{
    FUNCTION_MARKER(0x800169c8, "SLUS_008.06");
    uint32 value = args.distance;
    this->level_bindings.Level().fog_far = (uint16)value;
    this->level_allocations.fog.UpdateDepthTable(this->level_bindings.Level());
    return 2;
}

uint32 LevelPositionCommand::EnterLevel(ObjectSlot *, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x80017518, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint8 root[16];
    uint8 level_name[16];
    // the original name scan can reach the first coordinate
    SplitLevelName(root, level_name, (const uint8 *)this + offsetof(LevelPositionCommand, name));
    level_selection.EnterLevel(root, level_name, frame);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        game_progress.saved_pos[axis] = this->position[axis];
    }
    return 6;
}

uint32 GameProgress::ScriptSetTargetPosition(const TargetPositionCommand &args)
{
    FUNCTION_MARKER(0x80017fa4, "SLUS_008.06");
    for (uint32 i = 0; i < 4; ++i)
    {
        this->target_pos[i] = args.pos[i];
    }
    return 3;
}

uint32 GameProgress::ScriptSetLevelBlend(const LevelBlendCommand &args)
{
    FUNCTION_MARKER(0x80017fd4, "SLUS_008.06");
    uint32 value = args.blend;
    this->level_bindings.Level().blend = value;
    return 2;
}

uint32 GameProgress::ScriptSetFarColor(const LevelColorCommand &args)
{
    FUNCTION_MARKER(0x80018078, "SLUS_008.06");
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 value = args.rgb[component];
        this->level_bindings.Level().far_color[component] = (uint8)value;
    }
    uint32 red = this->level_bindings.Level().far_color[0];
    uint32 green = this->level_bindings.Level().far_color[1];
    uint32 blue = this->level_bindings.Level().far_color[2];
    SetFarColor((sint32)red, (sint32)green, (sint32)blue);
    return 2;
}

uint32 GameProgress::ScriptSetBackgroundColor(const LevelColorCommand &args)
{
    FUNCTION_MARKER(0x80018108, "SLUS_008.06");
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 value = args.rgb[component];
        this->level_bindings.Level().background_color[component] = (uint8)value;
    }
    RGBC &background = this->frame_buffers.background.rgbc;
    background.r = this->level_bindings.Level().background_color[0];
    background.g = this->level_bindings.Level().background_color[1];
    background.b = this->level_bindings.Level().background_color[2];
    return 2;
}

uint32 GameProgress::ScriptSetBackgroundFarColor(const LevelColorCommand &args)
{
    FUNCTION_MARKER(0x800181ac, "SLUS_008.06");
    for (uint32 component = 0; component < 3; ++component)
    {
        uint32 value = args.rgb[component];
        this->level_bindings.Level().background_far_color[component] = (uint8)value;
    }
    uint32 red = this->level_bindings.Level().background_far_color[0];
    uint32 green = this->level_bindings.Level().background_far_color[1];
    uint32 blue = this->level_bindings.Level().background_far_color[2];
    SetFarColor((sint32)red, (sint32)green, (sint32)blue);
    return 2;
}

uint32 GameProgress::ScriptSetLevelScale(const LevelScaleCommand &args)
{
    FUNCTION_MARKER(0x80018280, "SLUS_008.06");
    uint32 value = args.scale;
    this->level_scale = value;
    return 2;
}

uint32 PlayerTransformCommand::ScriptApplyPlayerTransform(ObjectSlot *object, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8001829c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    return TransformPlayerFromScript(object, frame);
}

uint32 ScriptSkipOneWordOpcode102(void)
{
    FUNCTION_MARKER(0x80018474, "SLUS_008.06");
    return 1;
}
