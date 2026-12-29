#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "psx_gte.h"
#include "game_functions.h"
#include "costume_state.h"
#include "voice_stream.h"

static const uint32 costume_special_words[6] = {
    0x5f5f5f5f,
    0x5f5f5f5f,
    0x68786567,
    0x5f637265,
    0x76786567,
    0x5f746c6f,
};

enum CostumeSection
{
    CostumeAnimations,
    CostumeEyes,
    CostumePropAnimations,
    CostumeHeldProp,
    CostumeTuning,
    CostumeVelocity,
    CostumeAnimationSounds,
    CostumeGlide,
    CostumeMirror,
    CostumeVoice,
    CostumeNoSection
};

struct CostumeTag
{
    char name[4];
    CostumeSection section;
};

static const CostumeTag costume_tags[] = {
    {"ani", CostumeAnimations     },
    {"ans", CostumeAnimationSounds},
    {"eye", CostumeEyes           },
    {"prp", CostumePropAnimations },
    {"key", CostumeHeldProp       },
    {"tun", CostumeTuning         },
    {"vel", CostumeVelocity       },
    {"gld", CostumeGlide          },
    {"mir", CostumeMirror         },
    {"voc", CostumeVoice          },
};

CostumeState costume_state;

struct CostumeHeader
{
    char signature[8];
    uint32 use_first;
};

struct CostumePropBinding
{
    uint32 seg;
    uint32 name[2];
};

struct CostumeGlideSettings
{
    sint16 fall_limit;
    sint16 sharp_speed;
    sint16 cruising_speed;
    sint16 straight_speed;
    sint16 speed_step;
    sint16 turn_step;
    sint16 lean_scale;
    sint16 lean_step;
};

struct CostumeVoiceSettings
{
    uint16 values[3];
    uint16 reserved;
};

struct CostumePatch
{
    uint32 key;
    uint32 replacement;
    uint32 previous;

    void UpdatePlayer(PlayerAsset &asset, bool tuning, bool enable)
    {
        // keys below 1000 save a sign-extended halfword, others encode a biased word offset
        bool half = (sint32)key < 1000;
        uint32 offset = key - (half ? 0u : 1000u);
        uint32 width = half ? 2 : 4;
        uint8 *field;
        if (tuning)
        {
            if (offset > sizeof(PlayerState) - width)
                abort();
            field = (uint8 *)&asset.runtime + offset;
        }
        else
        {
            if (!asset.active_speeds || offset > sizeof(PlayerGroundSpeeds) - width)
                abort();
            field = (uint8 *)asset.active_speeds + offset;
        }
        if (half)
        {
            if (enable)
            {
                sint16 saved;
                memcpy(&saved, field, sizeof(saved));
                previous = (uint32)saved;
            }
            uint16 value = (uint16)(enable ? replacement : previous);
            memcpy(field, &value, sizeof(value));
        }
        else
        {
            if (enable)
                memcpy(&previous, field, sizeof(previous));
            uint32 value = enable ? replacement : previous;
            memcpy(field, &value, sizeof(value));
        }
        if (!enable)
            previous = 0;
    }
};

typedef char CostumeRecordSizes[sizeof(CostumeHeader) == 12 && sizeof(CostumePatch) == 12 && sizeof(CostumePropBinding) == 12 && sizeof(CostumeGlideSettings) == 16 && sizeof(CostumeVoiceSettings) == 8 ? 1 : -1];

struct CostumeScript
{
    CostumeSection section;
    uint32 *words;
    uint32 remaining;

    explicit CostumeScript(uint32 address)
    {
        const LoadedArchiveFile &file = level_res.file;
        uint32 offset = address - file.address;
        if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < sizeof(CostumeHeader))
            abort();
        section = CostumeNoSection;
        words = (uint32 *)(file.data + offset);
        remaining = (file.bytes - offset) / 4;
    }

    bool IsCostume() const
    {
        const CostumeHeader &header = *(const CostumeHeader *)words;
        return memcmp(header.signature, "costume", sizeof(header.signature)) == 0;
    }

    void Advance(uint32 length)
    {
        if (length >= remaining)
            abort();
        words += length;
        remaining -= length;
    }

    CostumeSection SectionTag() const
    {
        for (uint32 i = 0; i < sizeof(costume_tags) / sizeof(costume_tags[0]); ++i)
        {
            if (memcmp(words, costume_tags[i].name, sizeof(costume_tags[i].name)) == 0)
                return costume_tags[i].section;
        }
        return CostumeNoSection;
    }

    bool ReadCommand()
    {
        while (memcmp(words, "end", 4) != 0)
        {
            CostumeSection tag = SectionTag();
            if (tag != CostumeNoSection && section != tag)
            {
                Advance(1);
                section = tag;
            }
            tag = SectionTag();
            if (tag != CostumeNoSection)
            {
                // an adjacent key marker is consumed on the next pass
                section = tag == CostumeHeldProp ? CostumeNoSection : tag;
                continue;
            }
            if (memcmp(words, "end", 4) == 0)
                return false;
            if (remaining <= CommandWords())
                abort();
            return true;
        }
        return false;
    }

    uint32 CommandWords() const
    {
        return section == CostumeGlide ? 4 : section == CostumeVoice ? 2 : 3;
    }
};

static sint16 CostumeDetailCount(uint32 address)
{
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = address - file.address;
    if (!file.data || (offset & 1) != 0 || offset > file.bytes || file.bytes - offset < sizeof(sint16))
        abort();
    return *(const sint16 *)(file.data + offset);
}

struct PropFrameSlot
{
    uint32 seg;
    uint32 name[2];
    uint32 reserved;
};

struct PropFrame
{
    uint32 duration;
    PropFrameSlot prop0;
    PropFrameSlot prop1;
};

typedef char PropFrameLayout[sizeof(PropFrame) == 0x24 && offsetof(PropFrame, prop1) == 0x14 ? 1 : -1];

void CollisionSphere::SetPlayerBodySphere(uint32 height, uint32 new_radius)
{
    FUNCTION_MARKER(0x8006F34C, "SLUS_008.06");
    this->center.xyz.z = (sint16)height;
    this->radius = (uint16)new_radius;
}

uint32 &PlayerModelChannels::CollisionSlot(uint32 model, uint32 component) const
{
    uint32 address = col_slots[model][component];
    return level_res.Segment(address - (uint32)offsetof(ModelSegment, col)).col;
}

uint32 LevelModel::FindModelPartChannel(uint32 type) const
{
    FUNCTION_MARKER(0x8006d93c, "SLUS_008.06");
    uint32 count = (uint32)(sint32)this->seg_count;
    uint32 cursor = this->segs;
    uint32 end = cursor + count * uint32(24);
    uint32 index = 0;
    uint32 result = 0xffffffff;
    while (cursor < end)
    {
        uint32 data = level_res.Segment(cursor).col;
        if (data != 0)
        {
            const CollisionArray &entries = level_res.Collision(data).spheres;
            if (entries.count != 0)
            {
                const CollisionSphere *spheres = level_res.CollisionSpheres(entries);
                for (uint32 sphere = 0; sphere < entries.count; ++sphere)
                {
                    if (spheres[sphere].id == type)
                        result = index;
                }
            }
        }
        cursor += 24;
        ++index;
    }
    return result;
}

uint32 CostumeState::RestoreFirstModelPart()
{
    const PlayerModelChannels &channels = player_lifecycle.asset.runtime.channels;
    uint32 value = 0;
    for (uint32 model = 0; model < 3; ++model)
    {
        value = channels.col[0];
        channels.CollisionSlot(model, 0) = value;
    }
    return value;
}

void CostumeState::ResetPlayerModelChannels()
{
    const PlayerModelChannels &channels = player_lifecycle.asset.runtime.channels;
    for (uint32 model = 0; model < 3; ++model)
    {
        channels.CollisionSlot(model, 1) = 0;
    }
    for (uint32 model = 0; model < 3; ++model)
    {
        channels.CollisionSlot(model, 0) = 0;
    }
    for (uint32 model = 0; model < 3; ++model)
    {
        channels.CollisionSlot(model, 2) = channels.col[2];
    }
}

uint32 PlayerLifecycle::StopCostumeChange()
{
    FUNCTION_MARKER(0x8005A544, "SLUS_008.06");
    uint32 player_data = default_slot.state.render.private_data;
    uint32 res_copy = asset.runtime.contact.effect_res_copy;
    asset.ChangeCopy(res_copy);
    ObjectSlot *effect = objects.costume_effect;
    if (effect == 0)
        return player_data;
    const CostumeChange &change = effect->state.behavior.costume_change;
    ObjectRenderState &leader = ObjectSlot::Checked(change.leader).state.render;
    leader.flags &= 0xbfffffff;
    leader.render_flags &= 0xfffffffe;
    leader.surface.SetFace(0);
    ObjectSlot::Checked(change.follower).RequestRemoval();
    effect->state.render.flags &= 0xfffffbff;
    uint32 result = effect->RequestRemoval();
    objects.costume_effect = 0;
    return result;
}

uint32 PlayerLifecycle::StartCostumeChange(ObjectSlot *object, uint32 amount, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005A5F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    static const uint16 dirs[2][4] = {
        {0, 0,      0x1000, 0},
        {0, 0xf0c4, 0xfb50, 0},
    };
    if (amount == 0)
        return 0;
    bool negative = (sint32)amount < 0;
    sint32 numerator = negative ? -720 : 720;
    sint32 step = numerator / (sint32)amount;
    uint32 angle = negative ? 360u : (uint32)-360;
    ObjectSlot *effect = CreateCostumeChange(object, dirs[negative ? 0 : 1], amount, angle, (uint32)step, frame);
    if (effect != 0)
    {
        CostumeChange &change = effect->state.behavior.costume_change;
        change.follow_heading = 1;
        change.axis.xyz.x = 0x1000;
        change.axis.xyz.y = 0;
        change.axis.xyz.z = 0;
        numerator = negative ? 1272 : -1272;
        uint32 rate;
        if (step == 0)
            rate = numerator < 0 ? 1u : 0xffffffff;
        else
            rate = (uint32)(numerator / step);
        change.rot_step = (sint16)rate;
    }
    return PackedObjectIdentity::From(effect).identity;
}

ObjectSlot *PlayerLifecycle::CreateCostumeChange(ObjectSlot *object, const uint16 (&direction)[4], uint32 amount, uint32 angle, uint32 step, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8005A700, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    uint32 res_copy = asset.runtime.contact.effect_res_copy;
    uint32 effect_res = level_res.FindByName((const uint8 *)"changex_");
    if (amount == 0)
        return 0;
    StopCostumeChange();
    if (object == 0)
        return 0;
    uint32 resource = ObjectSlot::Checked(object).state.render.resource;
    if (resource == 0 || effect_res == 0)
        return 0;
    ObjectSlot *duplicate = ObjectPool::SpawnResourceObject(object, resource, frame);
    ObjectSlot *effect = ObjectPool::SpawnResourceObject(object, effect_res, frame);
    if (duplicate == 0 || effect == 0)
        return effect;
    CostumeChange &change = effect->state.behavior.costume_change;
    ObjectRenderState &actor = effect->state.render;
    change.leader = object;
    actor.flags |= 0x400;
    change.follower = duplicate;
    change.step = (sint16)amount;
    change.distance = (sint16)angle;
    change.follow_heading = 0;
    change.lifetime = (sint16)step;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        change.direction.component[axis] = (sint16)direction[axis];
    }
    change.rot_step = 0;
    uint32 mag = (sint32)angle < 0 ? 0u - angle : angle;
    uint16 displacement[3];
    ScaleVectorToLength(displacement, (uint32)(sint16)mag, change.direction.xyz.x, change.direction.xyz.y, change.direction.xyz.z);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = (uint16)actor.pose.pos.component[axis];
        uint32 offset = displacement[axis];
        actor.pose.pos.component[axis] = (sint16)((sint32)angle < 0 ? position - offset : position + offset);
    }
    ObjectRenderState &leader = ObjectSlot::Checked(object).state.render;
    ObjectRenderState &follower = duplicate->state.render;
    follower.event_handler = ObjectEventHandler::None();
    follower.pose.animation = leader.pose.animation;
    follower.pose.frame = leader.pose.frame;
    memcpy(follower.pose.pos.component, leader.pose.pos.component, sizeof(follower.pose.pos.component));
    memcpy(follower.pose.angles.component, leader.pose.angles.component, sizeof(follower.pose.angles.component));
    follower.layer = leader.layer;
    follower.render_flags |= leader.render_flags & 0x10;
    change.SetPlaneNormals(direction);
    change.UpdatePlanePositions(actor.pose);
    follower.flags |= 0x40000000;
    leader.flags |= 0x40000000;
    follower.render_flags |= 1;
    leader.render_flags |= 1;
    follower.surface.SetPlane(change.planes[0]);
    leader.surface.SetPlane(change.planes[1]);

    // retain the previous costume while the script replaces the player tables
    CostumeResourceCopy &copy = asset.ChangeCopy(res_copy);
    objects.costume_effect = effect;
    const PlayerResource &source = asset.Resource(follower.resource);
    copy.desc = source.desc;
    LevelResource &header = copy.desc.resource;
    sint32 count = (sint16)header.model_count;
    if (copy.desc.detail_thresholds != 0)
        count += CostumeDetailCount(copy.desc.detail_thresholds);
    if (count > 0)
    {
        if (count > 2 || header.models != follower.resource + offsetof(PlayerResource, models))
            abort();
        memcpy(copy.models, source.models, count * sizeof(uint32));
    }
    if (header.anim_count > 0)
    {
        if (header.anim_count > 83 || header.anims != follower.resource + offsetof(PlayerResource, anims))
            abort();
        memcpy(copy.anims, source.anims, header.anim_count * sizeof(uint32));
    }
    follower.resource = res_copy;
    header.models = res_copy + (uint32)offsetof(CostumeResourceCopy, models);
    header.anims = header.anim_count > 0 ? res_copy + (uint32)offsetof(CostumeResourceCopy, anims) : 0;
    return effect;
}

uint32 PlayerLifecycle::UpdatePlayerProps(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x8006BFB8, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    static const uint8 new_anim_tag[] = "newanim_";
    uint32 animation = actor.pose.animation;
    if (animation >= 83)
        abort();
    PlayerState &state = this->asset.runtime;
    uint32 command = this->asset.prop_commands.anims[animation];
    sint32 key = actor.pose.frame;
    if (command == 0)
    {
        uint32 prop_name_word0 = costume_special_words[0];
        state.props[1].name[0] = prop_name_word0;
        uint32 prop_name_word1 = costume_special_words[1];
        state.props[1].seg = 0;
        this->objects.props[1] = 0;
        state.props[2].name[0] = prop_name_word0;
        state.props[1].name[1] = prop_name_word1;
        state.props[2].seg = 0;
        this->objects.props[2] = 0;
        state.props[2].name[1] = prop_name_word1;
        return prop_name_word1;
    }
    const LoadedArchiveFile &player_file = this->asset.file;
    const LoadedArchiveFile &file = command - player_file.address < player_file.bytes ? player_file : level_res.file;
    uint32 offset = command - file.address;
    if (file.data == 0 || (offset & 3) != 0 || offset >= file.bytes)
        abort();
    uint32 accumulated = 0;
    if (key > 0)
    {
        for (;;)
        {
            if (offset > file.bytes || file.bytes - offset < sizeof(uint32))
                abort();
            uint32 duration = *(const uint32 *)(file.data + offset);
            accumulated += duration;
            if (duration == 0)
                break;
            offset += (uint32)sizeof(PropFrame);
            if ((sint32)accumulated >= key)
                break;
        }
    }
    if (key != 0)
        offset -= (uint32)sizeof(PropFrame);
    if (offset > file.bytes || file.bytes - offset < sizeof(PropFrame))
        abort();
    const PropFrame &entry = *(const PropFrame *)(file.data + offset);
    if (memcmp(entry.prop0.name, new_anim_tag, 8) == 0)
    {
        uint32 index = entry.prop0.seg;
        uint32 result = index << 4;
        if (index >= 3)
            abort();
        ObjectSlot *linked = this->objects.props[index];
        uint32 requested = entry.prop1.seg;
        if (linked == 0)
            return result;
        ObjectSlot &prop = *linked;
        result = prop.state.render.pose.animation;
        if (result == requested)
            return result;
        prop.state.render.pose.animation = (uint16)requested;
        prop.state.render.pose.frame = 0;
        result = actor.pose.animation;
        prop.state.behavior.prop_owner_anim = result;
        return result;
    }
    state.props[1].name[0] = entry.prop0.name[0];
    state.props[1].name[1] = entry.prop0.name[1];
    state.props[1].seg = entry.prop0.seg;
    state.props[2].name[0] = entry.prop1.name[0];
    state.props[2].name[1] = entry.prop1.name[1];
    state.props[2].seg = entry.prop1.seg;
    return entry.prop1.seg;
}

uint32 CostumeChange::HandleEvent(ObjectSlot *event_slot, uint32 message)
{
    FUNCTION_MARKER(0x8005a2c8, "SLUS_008.06");
    if (message != 2)
        return 0;
    ObjectSlot &effect = ObjectSlot::Checked(event_slot);
    effect.state.behavior.costume_change.Update(effect.state.render);
    return 1;
}

uint32 CostumeChange::Update(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x8005a308, "SLUS_008.06");
    actor.flags |= 0x800;
    lifetime = (sint16)((uint16)lifetime - 1);
    if (lifetime <= 0)
        return player_lifecycle.StopCostumeChange();
    ObjectRenderState &follower_actor = ObjectSlot::Checked(follower).state.render;
    const CostumeResourceCopy &copy = player_lifecycle.asset.ChangeCopy(follower_actor.resource);
    const ObjectPose &leader_pose = ObjectSlot::Checked(leader).state.render.pose;
    sint32 count = copy.desc.resource.anim_count;
    if (count > 0)
    {
        follower_actor.pose.animation = leader_pose.animation < count ? leader_pose.animation : 0;
        if (follower_actor.pose.animation >= 90)
            abort();
        sint32 frames = copy.desc.resource.AnimationAt(follower_actor.pose.animation).frame_count;
        follower_actor.pose.frame = leader_pose.frame < frames ? leader_pose.frame : 0;
    }
    memcpy(follower_actor.pose.pos.component, leader_pose.pos.component, sizeof(leader_pose.pos.component));
    memcpy(follower_actor.pose.angles.component, leader_pose.angles.component, sizeof(leader_pose.angles.component));
    if (rot_step != 0)
        RotateDirection();
    if (follow_heading != 0)
    {
        uint16 offset_vector[4];
        memcpy(offset_vector, direction.component, sizeof(offset_vector));
        RotateVectorXY(offset_vector, (uint32)leader_pose.angles.euler.z);
        SetPlaneNormals(offset_vector);
    }
    distance = (sint16)((uint16)distance + (uint16)step);
    const CostumeChangePlane &plane = planes[step > 0 ? 0 : 1];
    uint16 displacement[3];
    ScaleVectorToLength(displacement, (uint32)distance, plane.normal.xyz.x, plane.normal.xyz.y, plane.normal.xyz.z);
    memcpy(actor.pose.pos.component, leader_pose.pos.component, sizeof(leader_pose.pos.component));
    for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
    {
        uint32 position = (uint16)actor.pose.pos.component[component_idx];
        uint32 offset = displacement[component_idx];
        actor.pose.pos.component[component_idx] = (sint16)(position + offset);
    }
    return UpdatePlanePositions(actor.pose);
}

uint32 CostumeChange::SetPlaneNormals(const uint16 (&vector)[4])
{
    FUNCTION_MARKER(0x8005AAAC, "SLUS_008.06");
    for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
    {
        uint32 component = vector[component_idx];
        planes[0].normal.component[component_idx] = (sint16)(step > 0 ? component : 0u - component);
        planes[1].normal.component[component_idx] = (sint16)(step > 0 ? 0u - component : component);
    }
    return (uint32)step;
}

uint32 CostumeChange::UpdatePlanePositions(const ObjectPose &pose)
{
    FUNCTION_MARKER(0x8005AB48, "SLUS_008.06");
    for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
    {
        planes[1].position.component[component_idx] = pose.pos.component[component_idx];
        planes[0].position.component[component_idx] = pose.pos.component[component_idx];
    }
    return (uint16)pose.pos.xyz.z;
}

uint32 CostumeChange::RotateDirection()
{
    FUNCTION_MARKER(0x8005ab7c, "SLUS_008.06");
    uint16 transformed[3];
    memcpy(transformed, direction.component, sizeof(transformed));
    MATRIX matrices[2];
    BuildDirectionMatrix(matrices[0], axis.component);
    TransposeMatrix(&matrices[0], &matrices[1]);
    uint32 gte_result[3];
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        LoadRotationRows(matrices[pass].m);
        xport_gte_write_data(0, (transformed[0] | ((uint32)transformed[1] << 16)));
        xport_gte_write_data(1, transformed[2]);
        xport_gte_execute(0x486012);
        for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
        {
            gte_result[component_idx] = xport_gte_read_data(25 + component_idx);
        }
        if (pass == 0)
        {
            transformed[0] = (uint16)gte_result[0];
            transformed[1] = (uint16)gte_result[1];
            transformed[2] = (uint16)gte_result[2];
            uint32 angle = (uint32)rot_step;
            RotateVectorXY(transformed, angle);
        }
    }
    for (uint32 component_idx = 0; component_idx < 3; ++component_idx)
    {
        direction.component[component_idx] = (sint16)gte_result[component_idx];
    }
    return (uint16)gte_result[2];
}

struct CostumeCommand
{
    uint32 opcode;
    uint32 name;
    uint32 amount;
};

uint32 CostumeState::ChangeCostumeCommand(uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001727C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *player = game_progress.level_bindings.player;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = command - file.address;
    if (!file.data || (offset & 3) || offset > file.bytes || file.bytes - offset < sizeof(CostumeCommand))
        abort();
    const CostumeCommand &change = *(const CostumeCommand *)(file.data + offset);
    uint32 name = change.name;
    if (change.amount != 0)
        player_lifecycle.StartCostumeChange(player, change.amount, frame);
    const uint8 *requested_name = 0;
    if (name != 0)
    {
        offset = name - file.address;
        if (offset > file.bytes || file.bytes - offset < 9)
            abort();
        requested_name = file.data + offset;
    }
    this->Apply(player, requested_name, frame);
    return 3;
}

uint32 CostumeState::DiscoverModelParts()
{
    FUNCTION_MARKER(0x8006d9d8, "SLUS_008.06");
    uint32 desc = player_lifecycle.default_slot.state.render.resource;
    uint32 model = player_lifecycle.asset.Resource(desc).models[0];
    uint32 found = level_res.Model(model).FindModelPartChannel(9);
    player_lifecycle.asset.runtime.models.seg_nine = (sint16)(found);
    uint32 index = (uint32)(sint32)(sint16)(found & 0xffff);
    if (index != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 value = level_res.Segment(table + index * uint32(24)).col;
        player_lifecycle.asset.runtime.channels.col[0] = value;
    }
    found = level_res.Model(model).FindModelPartChannel(8);
    player_lifecycle.asset.runtime.models.seg_eight = (sint16)(found);
    index = (uint32)(sint32)(sint16)(found & 0xffff);
    if (index != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 value = level_res.Segment(table + index * uint32(24)).col;
        player_lifecycle.asset.runtime.channels.col[1] = value;
    }
    found = level_res.Model(model).FindModelPartChannel(0);
    player_lifecycle.asset.runtime.models.body_segment = (sint16)(found);
    index = (uint32)(sint32)(sint16)(found & 0xffff);
    uint32 result = index << 1;
    if (index != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 entry = table + index * uint32(24);
        uint32 value = level_res.Segment(entry).col;
        player_lifecycle.asset.runtime.channels.col[2] = value;
        value = level_res.Segment(entry).col;
        const CollisionSphere &body = *level_res.CollisionSpheres(level_res.Collision(value).spheres);
        result = (uint16)body.center.xyz.z;
        player_lifecycle.asset.runtime.body.sphere_height = (sint16)(result);
    }
    return result;
}

uint32 CostumeState::RestoreModelChannels()
{
    FUNCTION_MARKER(0x8006DAF4, "SLUS_008.06");
    const PlayerModelChannels &channels = player_lifecycle.asset.runtime.channels;
    uint32 result = 0;
    for (uint32 component = 0; component < 3; ++component)
    {
        for (uint32 index = 0; index < 3; ++index)
        {
            result = channels.col[component];
            channels.CollisionSlot(index, component) = result;
        }
    }
    return result;
}

uint32 CostumeState::DetachModelParts(void)
{
    FUNCTION_MARKER(0x8006db98, "SLUS_008.06");
    uint32 channel9_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_nine;
    uint32 model = player_lifecycle.asset.runtime.models.model0;
    if (channel9_seg != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 entry = table + channel9_seg * uint32(24);
        player_lifecycle.asset.runtime.channels.col_slots[0][0] = entry + 20;
        level_res.Segment(entry).col = 0;
    }
    uint32 channel8_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_eight;
    if (channel9_seg != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 entry = table + channel8_seg * uint32(24);
        player_lifecycle.asset.runtime.channels.col_slots[0][1] = entry + 20;
        level_res.Segment(entry).col = 0;
    }
    uint32 body_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.body_segment;
    uint32 result = body_seg << 1;
    if (body_seg != 0xffffffff)
    {
        uint32 table = level_res.Model(model).segs;
        uint32 entry = table + body_seg * uint32(24);
        result = entry + 20;
        player_lifecycle.asset.runtime.channels.col_slots[0][2] = result;
        level_res.Segment(entry).col = 0;
    }
    return result;
}

uint32 CostumeState::BindModelParts(void)
{
    FUNCTION_MARKER(0x8006dc34, "SLUS_008.06");
    uint32 model = player_lifecycle.asset.runtime.models.model1;
    if (model != 0)
    {
        uint32 channel9_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_nine;
        uint32 table = level_res.Model(model).segs;
        uint32 channel8_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_eight;
        player_lifecycle.asset.runtime.channels.col_slots[1][0] = table + channel9_seg * uint32(24) + 20;
        model = player_lifecycle.asset.runtime.models.model1;
        table = level_res.Model(model).segs;
        uint32 body_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.body_segment;
        player_lifecycle.asset.runtime.channels.col_slots[1][1] = table + channel8_seg * uint32(24) + 20;
        model = player_lifecycle.asset.runtime.models.model1;
        table = level_res.Model(model).segs;
        player_lifecycle.asset.runtime.channels.col_slots[1][2] = table + body_seg * uint32(24) + 20;
    }
    else
    {
        uint32 channel9_slot = player_lifecycle.asset.runtime.channels.col_slots[0][0];
        uint32 channel8_slot = player_lifecycle.asset.runtime.channels.col_slots[0][1];
        uint32 body_slot = player_lifecycle.asset.runtime.channels.col_slots[0][2];
        player_lifecycle.asset.runtime.channels.col_slots[1][0] = channel9_slot;
        player_lifecycle.asset.runtime.channels.col_slots[1][1] = channel8_slot;
        player_lifecycle.asset.runtime.channels.col_slots[1][2] = body_slot;
    }
    model = player_lifecycle.asset.runtime.models.model2;
    if (model != 0)
    {
        uint32 channel9_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_nine;
        uint32 table = level_res.Model(model).segs;
        uint32 channel8_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.seg_eight;
        player_lifecycle.asset.runtime.channels.col_slots[2][0] = table + channel9_seg * uint32(24) + 20;
        model = player_lifecycle.asset.runtime.models.model2;
        table = level_res.Model(model).segs;
        uint32 body_seg = (uint32)(sint32)player_lifecycle.asset.runtime.models.body_segment;
        player_lifecycle.asset.runtime.channels.col_slots[2][1] = table + channel8_seg * uint32(24) + 20;
        model = player_lifecycle.asset.runtime.models.model2;
        table = level_res.Model(model).segs;
        uint32 result = table + body_seg * uint32(24) + 20;
        player_lifecycle.asset.runtime.channels.col_slots[2][2] = result;
        return result;
    }
    uint32 channel9_slot = player_lifecycle.asset.runtime.channels.col_slots[0][0];
    uint32 channel8_slot = player_lifecycle.asset.runtime.channels.col_slots[0][1];
    uint32 body_slot = player_lifecycle.asset.runtime.channels.col_slots[0][2];
    player_lifecycle.asset.runtime.channels.col_slots[2][0] = channel9_slot;
    player_lifecycle.asset.runtime.channels.col_slots[2][1] = channel8_slot;
    player_lifecycle.asset.runtime.channels.col_slots[2][2] = body_slot;
    return channel9_slot;
}

uint32 CostumeState::ApplyResource(ObjectSlot *object, uint32 resource, uint32 enabled, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006F6D8, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(object).state.render;
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *player = game_progress.level_bindings.player;
    ObjectSlot::Checked(player);
    uint32 count = 0;
    if (resource == 0)
        return count;
    uint32 commands = level_res.Resource(resource)->custom_data;
    if (commands == 0)
        return count;
    CostumeScript script(commands);
    if (!script.IsCostume())
        return count;
    const CostumeHeader &header = *(const CostumeHeader *)script.words;
    ObjectSlot::Checked(object).ApplyEyeMaterials(header.use_first);
    script.Advance(3);
    while (script.ReadCommand())
    {
        CostumeSection section = script.section;
        uint32 key = script.words[0];
        if ((section == CostumeAnimations || section == CostumeAnimationSounds || section == CostumePropAnimations) && enabled <= 1)
        {
            CostumePatch &patch = *(CostumePatch *)script.words;
            if (key >= 83)
                abort();
            uint32 *table;
            if (section == CostumePropAnimations)
                table = player_lifecycle.asset.prop_commands.anims;
            else
            {
                PlayerResource &target = player_lifecycle.asset.Resource(actor.resource);
                table = section == CostumeAnimations ? target.anims : target.anim_sounds;
            }
            ++count;
            if (enabled != 0)
            {
                patch.previous = table[key];
                table[key] = patch.replacement;
            }
            else
                table[key] = patch.previous;
            if (section == CostumeAnimations)
                actor.prev_pose.animation = 0xffff;
            if (enabled == 0)
                patch.previous = 0;
        }
        else if (enabled == 1)
        {
            if (section == CostumeHeldProp)
            {
                const CostumePropBinding &binding = *(const CostumePropBinding *)script.words;
                PlayerProp &prop = player_lifecycle.asset.runtime.props[0];
                prop.name[0] = binding.name[0];
                prop.name[1] = binding.name[1];
                prop.seg = binding.seg;
                uint32 sel = level_res.FindByName((const uint8 *)prop.name);
                if (sel != 0)
                {
                    ObjectSlot *created = ObjectPool::SpawnResourceObject(0, sel, frame);
                    player_lifecycle.objects.props[0] = created;
                    if (created != 0)
                        created->state.render.flags |= 0xc00;
                }
                else
                    player_lifecycle.objects.props[0] = 0;
                ++count;
            }
            if (section == CostumeTuning || section == CostumeVelocity)
            {
                CostumePatch &patch = *(CostumePatch *)script.words;
                patch.UpdatePlayer(player_lifecycle.asset, section == CostumeTuning, true);
                ++count;
            }
            if (section == CostumeGlide)
            {
                uint32 flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
                ObjectSlot::Checked(player).state.behavior.player.ability_flags = (flags | 4) & 0xfffffff7;
                PlayerTravel &travel = player_lifecycle.asset.runtime.travel;
                const CostumeGlideSettings &glide = *(const CostumeGlideSettings *)script.words;
                travel.fall_limit = glide.fall_limit;
                travel.steering.sharp_speed = glide.sharp_speed;
                travel.steering.cruising_speed = glide.cruising_speed;
                travel.steering.straight_speed = glide.straight_speed;
                travel.steering.speed_step = glide.speed_step;
                travel.steering.turn_step = glide.turn_step;
                travel.steering.lean_scale = glide.lean_scale;
                travel.steering.lean_step = glide.lean_step;
            }
            if (section == CostumeMirror)
            {
                uint32 flags = ObjectSlot::Checked(player).state.render.render_flags;
                ObjectSlot::Checked(player).state.render.render_flags = flags | 4;
            }
            if (section == CostumeVoice)
            {
                const CostumeVoiceSettings &voice = *(const CostumeVoiceSettings *)script.words;
                for (uint32 index = 0; index < 3; ++index)
                {
                    voice_stream.override_vals[index] = voice.values[index];
                }
            }
        }
        else if (enabled == 0)
        {
            if (section == CostumeHeldProp)
            {
                uint32 word = costume_special_words[0];
                player_lifecycle.asset.runtime.props[0].name[0] = word;
                word = costume_special_words[1];
                ++count;
                player_lifecycle.asset.runtime.props[0].seg = 0;
                player_lifecycle.asset.runtime.props[0].name[1] = word;
            }
            if (section == CostumeTuning || section == CostumeVelocity)
            {
                CostumePatch &patch = *(CostumePatch *)script.words;
                patch.UpdatePlayer(player_lifecycle.asset, section == CostumeTuning, false);
                ++count;
            }
            if (section == CostumeGlide)
            {
                uint32 flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
                ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags & 0xfffffff3;
            }
            if (section == CostumeMirror)
            {
                uint32 flags = ObjectSlot::Checked(player).state.render.render_flags;
                ObjectSlot::Checked(player).state.render.render_flags = flags & 0xfffffffb;
            }
            if (section == CostumeVoice)
            {
                sint32 current = (sint16)voice_stream.override_vals[0];
                sint32 requested = (sint16)key;
                if (current == requested)
                    voice_stream.override_vals[0] = (uint16)(0xffff);
            }
        }
        script.Advance(script.CommandWords());
    }
    return count;
}

uint32 CostumeState::Apply(ObjectSlot *player, const uint8 *requested_name, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006FF1C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectSlot *object = game_progress.level_bindings.player;
    ObjectSlot::Checked(object);
    uint32 old_val = player_lifecycle.asset.runtime.travel.face_pal;
    uint32 raw_val = (uint16)player_lifecycle.asset.runtime.travel.face_pal;
    uint32 changed = 0;
    if (old_val != 0)
        ObjectSlot::Checked(object).ChangePlayerFaceColors(old_val, 0, 0);
    ObjectSlot *held = player_lifecycle.objects.props[0];
    if (held != 0)
        player_lifecycle.objects.props[0] = 0;
    uint32 flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
    ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags & 0xfffffffd;
    bool default_state = !requested_name || memcmp(requested_name, "gex_____", 8) == 0;
    if (default_state)
    {
        RestoreModelChannels();
        flags = ObjectSlot::Checked(player).state.behavior.player.flags;
        if ((flags & 0x2000) != 0)
        {
            const uint8 *prev_name = this->prev_name;
            uint32 previous = level_res.FindByName(prev_name);
            ApplyResource(player, previous, 0, frame);
        }
        PlayerResource &original = player_lifecycle.asset.Resource(ObjectSlot::Checked(player).state.render.resource);
        PlayerModelSelection &models = player_lifecycle.asset.runtime.models;
        original.models[0] = models.original_model0;
        models.model0 = models.original_model0;
        models.model1 = models.original_model1;
        models.model2 = models.original_model2;
        this->DetachModelParts();
        changed = 1;
        this->BindModelParts();
        ObjectSlot::Checked(player).ApplyEyeMaterials(0);
        flags = ObjectSlot::Checked(player).state.behavior.player.flags;
        ObjectSlot::Checked(player).state.behavior.player.flags = flags & 0xffffdfff;
        player_lifecycle.asset.runtime.equipment.costume = 0;
        PlayerResource &restored = player_lifecycle.asset.Resource(ObjectSlot::Checked(player).state.render.resource);
        restored.models[1] = models.original_model0;
        restored.desc.resource.model_count = 2;
        this->prev_name = 0;
        restored.desc.detail_thresholds = 0;
    }
    else
    {
        uint32 resource = level_res.FindByName(requested_name);
        uint32 kind = resource != 0 ? level_res.Resource(resource)->custom_data : 0;
        if (kind != 0 && CostumeScript(kind).IsCostume())
        {
            const uint8 *name = level_res.Name(level_res.Resource(resource)->name);
            bool special = memcmp(name, costume_special_words + 2, 8) == 0 || memcmp(name, costume_special_words + 4, 8) == 0;
            if (special)
            {
                flags = ObjectSlot::Checked(player).state.behavior.player.ability_flags;
                ObjectSlot::Checked(player).state.behavior.player.ability_flags = flags | 2;
            }
            const uint8 *prev_name = this->prev_name;
            bool same = prev_name != 0 && memcmp(prev_name, name, 8) == 0;
            if (!same)
            {
                RestoreModelChannels();
                flags = ObjectSlot::Checked(player).state.behavior.player.flags;
                if ((flags & 0x2000) != 0)
                {
                    prev_name = this->prev_name;
                    uint32 previous = level_res.FindByName(prev_name);
                    ApplyResource(player, previous, 0, frame);
                }
                const LevelModelResource &costume = level_res.ModelResource(resource);
                if (costume.resource.model_count != 0)
                {
                    PlayerResource &target = player_lifecycle.asset.Resource(ObjectSlot::Checked(player).state.render.resource);
                    PlayerModelSelection &models = player_lifecycle.asset.runtime.models;
                    const uint32 *source = level_res.ModelTable(costume.resource, 2);
                    target.models[0] = source[0];
                    models.model0 = source[0];
                    level_res.Model(source[0]).SetUnitTextureDuration();
                    bool second_model = (sint16)costume.resource.model_count >= 2;
                    if (!second_model && costume.detail_thresholds != 0)
                        second_model = CostumeDetailCount(costume.detail_thresholds) > 0;
                    if (second_model)
                    {
                        target.models[1] = source[1];
                        level_res.Model(source[1]).SetUnitTextureDuration();
                    }
                    models.model1 = source[second_model ? 1 : 0];
                    models.model2 = models.model1;
                    if (costume.detail_thresholds != 0)
                    {
                        uint32 grps = (uint32)CostumeDetailCount(costume.detail_thresholds);
                        uint32 remaining = (grps + 1) * (uint32)(sint16)costume.resource.model_count;
                        if (remaining > 2)
                            abort();
                        while (remaining != 0)
                        {
                            --remaining;
                            target.models[remaining] = source[remaining];
                        }
                        target.desc.resource.model_count = costume.resource.model_count;
                    }
                    target.desc.detail_thresholds = costume.detail_thresholds;
                }
                changed = 1;
                this->DetachModelParts();
                this->BindModelParts();
                ApplyResource(player, resource, 1, frame);
                flags = ObjectSlot::Checked(player).state.behavior.player.flags;
                uint32 cur_name = level_res.Resource(resource)->name;
                this->prev_name = cur_name != 0 ? level_res.Name(cur_name) : 0;
                ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x2000;
                player_lifecycle.asset.runtime.equipment.costume = resource;
            }
        }
    }
    old_val = (uint32)(sint32)(sint16)raw_val;
    if (old_val != 0)
    {
        object = game_progress.level_bindings.player;
        ObjectSlot::Checked(object).ChangePlayerFaceColors(0, old_val, 0);
    }
    object = game_progress.level_bindings.player;
    ObjectRenderState &actor = ObjectSlot::Checked(object).state.render;
    LevelModel &model = level_res.Model(player_lifecycle.asset.Resource(actor.resource).models[0]);
    model.radius = 480;
    const PlayerModelDefaults &defaults = PlayerLifecycle::model_defaults;
    memcpy(model.center, defaults.center, sizeof(model.center));
    memcpy(model.half_extent, defaults.half_extent, sizeof(model.half_extent));
    memcpy(actor.half_extent, defaults.half_extent, sizeof(actor.half_extent));
    if (changed != 0)
    {
        if (held != 0)
            held->RequestRemoval();
    }
    else if (held != 0)
        player_lifecycle.objects.props[0] = held;
    uint8 *saved = game_progress.level_bindings.CostumeName();
    if (requested_name && requested_name != saved && memcmp(requested_name, "gex_____", 8) != 0)
    {
        const uint8 *end = (const uint8 *)memchr(requested_name, 0, 9);
        if (!end)
            abort();
        memcpy(saved, requested_name, (size_t)(end - requested_name) + 1);
    }
    return changed;
}
