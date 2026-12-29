#include <stdlib.h>

#include "xport.h"
#include "object_pool.h"
#include "psx.h"
#include "game_functions.h"

static const uint32 anim_costume_names[4] = {
    0x76786567,
    0x5f746c6f,
    0x66786567,
    0x5f5f796c,
};

static uint32 SelectTextureFrame(uint32 time, uint32 duration, uint32 frames)
{
    uint32 quotient = duration == 0 ? 0xffffffff : time / duration;
    return frames == 0 ? quotient : quotient % frames;
}

typedef char TextureTrackSize[sizeof(TextureTrack) == 12 && sizeof(ModelTextureFrame) == 16 ? 1 : -1];

struct ModelTextureAnimation
{
    const LoadedArchiveFile &file;
    const sint32 &count;
    TextureTrack *tracks;

    static const sint32 &TrackCount(const LoadedArchiveFile &owner, uint32 address)
    {
        uint32 offset = address - owner.address;
        if (!owner.data || (offset & 3) != 0 || offset > owner.bytes || owner.bytes - offset < sizeof(sint32))
            abort();
        return *(const sint32 *)(owner.data + offset);
    }

    explicit ModelTextureAnimation(uint32 address) : file(level_res.AssetFile(address)), count(TrackCount(file, address))
    {
        uint32 offset = address - file.address + 4;
        if (count > 0 && (uint32)count > (file.bytes - offset) / sizeof(TextureTrack))
            abort();
        tracks = (TextureTrack *)(file.data + offset);
    }

    void Select(const TextureTrack &track, uint32 time) const
    {
        uint32 index = SelectTextureFrame(time, track.duration, track.frames);
        uint32 offset = track.destination - file.address;
        if ((offset & 3) != 0 || offset > file.bytes || index >= track.frames || track.frames >= (file.bytes - offset) / sizeof(ModelTextureFrame))
            abort();
        ModelTextureFrame *frames = (ModelTextureFrame *)(file.data + offset);
        frames[0] = frames[index + 1];
    }
};

const TextureTrack *LevelModel::FindTextureTrack(uint32 material) const
{
    if (!tex_anim)
        return 0;
    ModelTextureAnimation animation(tex_anim);
    for (sint32 i = 0; i < animation.count; ++i)
    {
        if (animation.tracks[i].destination == material)
            return &animation.tracks[i];
    }
    return 0;
}

const TextureTrack &LevelModel::FirstTextureTrack() const
{
    ModelTextureAnimation animation(tex_anim);
    if (animation.count <= 0)
        abort();
    return animation.tracks[0];
}

void LevelModel::SetUnitTextureDuration() const
{
    FUNCTION_MARKER(0x80039834, "SLUS_008.06");
    uint32 records = this->tex_anim;
    if (records == 0)
        return;
    ModelTextureAnimation animation(records);
    if (animation.count <= 0)
        return;
    if (animation.count > 0x7fff)
        abort();
    uint32 index = 0;
    do
    {
        animation.tracks[index].duration = 1;
        ++index;
    } while ((sint16)index < animation.count);
}

uint32 TextureTrack::AnimateModelTextures(uint32 sequence, uint32 time, uint32 *track_addr_out, uint32 *track_idx_out)
{
    FUNCTION_MARKER(0x80034fa4, "SLUS_008.06");
    if (sequence == 0 || time == 0xffffffff)
        return 0xffffffff;
    ModelTextureAnimation animation(sequence);
    if (track_idx_out != 0)
        *track_idx_out = 0;
    if (animation.count <= 0)
        return (uint32)animation.count;
    uint32 index = 0;
    do
    {
        animation.Select(animation.tracks[index], time);
        ++index;
        if (track_addr_out != 0)
            *track_addr_out = sequence + 8 + index * (uint32)sizeof(TextureTrack);
        if (track_idx_out != 0)
            *track_idx_out = index;
    } while ((sint32)index < animation.count);
    return 0;
}

typedef char TextureMoveSizeCheck[sizeof(DR_MOVE) == 24 ? 1 : -1];

struct TextureMoveFrame
{
    uint32 source[2];
};

struct TextureMoveTrack
{
    struct Target
    {
        uint32 position;
        uint32 dimensions;
    } targets[2];

    uint32 cached[2];
    uint32 frames;
    uint32 duration;
};

typedef char TextureMoveTrackSize[sizeof(TextureMoveTrack) == 32 && sizeof(TextureMoveFrame) == 8 ? 1 : -1];

void GameProgress::AnimateFrameTextures()
{
    FUNCTION_MARKER(0x80026018, "SLUS_008.06");
    const LevelHeader &scene = game_progress.level_bindings.Level();
    const TerrainHeader &terrain = level_res.Terrain(scene.root);
    uint32 order = frame_buffers.active_order_table;
    tex_anim_stage = 1;
    QueueTextureMoves(terrain.tex_moves, pacing.render_frames, frame_buffers.Page(frame_buffers.active_packets), order);
    QueueTextureMoves(scene.tex_moves, pacing.render_frames, frame_buffers.Page(frame_buffers.active_packets), order);
    tex_anim_stage = 1;
}

void GameProgress::QueueTextureMoves(uint32 sequence, uint32 time, PacketPage &page, uint32 order_table)
{
    FUNCTION_MARKER(0x80035044, "SLUS_008.06");
    if (sequence == 0)
        return;
    const LoadedArchiveFile &file = level_res.file;
    uint32 offset = sequence - file.address;
    if (!file.data || (offset & 3) != 0 || offset > file.bytes || file.bytes - offset < 4)
        abort();
    const uint32 *tracks = (const uint32 *)(file.data + offset);
    uint32 count = tracks[0];
    uint32 packet = page.next;
    if ((sint32)count <= 0 || packet >= page.end - count * 96)
        return;
    if (count > (file.bytes - offset - 4) / sizeof(uint32))
        abort();
    FrameBuffers &buffers = this->frame_buffers;
    uint32 order = order_table + (this->ordering_bucket_count << 2) - 4;
    for (uint32 index = 0; index < count; ++index)
    {
        uint32 row = tracks[index + 1] - file.address;
        if ((row & 3) != 0 || row > file.bytes || file.bytes - row < sizeof(TextureMoveTrack))
            abort();
        TextureMoveTrack &track = *(TextureMoveTrack *)(file.data + row);
        if (!track.frames || track.frames > (file.bytes - row - sizeof(TextureMoveTrack)) / sizeof(TextureMoveFrame))
            abort();
        const TextureMoveFrame *frames = (const TextureMoveFrame *)(file.data + row + sizeof(TextureMoveTrack));
        const TextureMoveFrame &frame = frames[SelectTextureFrame(time, track.duration, track.frames)];
        for (uint32 part = 0; part < 2; ++part)
        {
            if (frame.source[part] == track.cached[part])
                continue;
            DR_MOVE *move = buffers.Packets<DR_MOVE>(packet);
            move->code[0] = 0x01000000;
            move->code[1] = 0x80000000;
            move->code[2] = frame.source[part];
            move->code[3] = track.targets[part].position;
            move->code[4] = track.targets[part].dimensions;
            uint32 &bucket = buffers.Bucket(order);
            move->tag = (bucket & 0xffffff) | 0x05000000;
            bucket = this->frame_buffers.PacketLink(packet);
            track.cached[part] = frame.source[part];
            packet += (uint32)sizeof(DR_MOVE);
            ++page.count;
        }
    }
    page.next = packet;
}

static uint8 PlayerEyeEvent(uint32 animation, sint16 frame)
{
    const PlayerAsset &asset = player_lifecycle.asset;
    const LoadedArchiveFile &file = asset.file;
    if (!file.data || animation >= 83)
        abort();
    uint32 offset = asset.eye_offsets[animation];
    if (!offset)
        return '_';
    uint32 index = offset + frame;
    if (index >= file.bytes)
        abort();
    return file.data[index];
}

// each column identifies the same face color across player power variants
static const uint32 player_face_colors[5][8] = {
    {0x309b6800, 0x301fbae1, 0x301f9000, 0x30000000, 0x3088004f, 0x305f5fbb, 0x303636be, 0x300000ac},
    {0x30003cff, 0x3000e3ff, 0x300083ff, 0x3097ffff, 0x300000ff, 0x30e0ffff, 0x30ffffff, 0x3033cdff},
    {0x308e8e8e, 0x30d0d0d0, 0x30818181, 0x30e2e2e2, 0x306a6a6a, 0x30c1c1c1, 0x30d6d6d6, 0x30444444},
    {0x3000e423, 0x309dffb3, 0x3000ff6e, 0x30000000, 0x3000ff00, 0x30ff82c8, 0x30ff0086, 0x300000ac},
    {0x30ff860f, 0x30ffdea5, 0x30ff8c39, 0x30000000, 0x30ff3818, 0x30fff1d9, 0x30fff1d9, 0x30c8c8ff},
};

uint32 LevelModel::RemapPlayerFaceColors(uint32 previous, uint32 selection) const
{
    FUNCTION_MARKER(0x80043C68, "SLUS_008.06");
    if (this->face_count <= 0)
        return 0;
    XASSERT(previous < 5 && selection < 5);
    if (previous >= 5 || selection >= 5)
        abort();
    ModelFace *model_faces = level_res.Faces(this->faces, (uint32)this->face_count);
    for (sint32 index = 0; index < this->face_count; ++index)
    {
        uint32 &material = model_faces[index].material;
        for (uint32 column = 0; column < 8; ++column)
        {
            if (material == player_face_colors[previous][column])
            {
                material = player_face_colors[selection][column];
                break;
            }
        }
    }
    return 0;
}

void ObjectSlot::ChangePlayerFaceColors(uint32 previous, uint32 selection, uint32 *return_val)
{
    FUNCTION_MARKER(0x80043CF8, "SLUS_008.06");
    PlayerState &player_state = player_lifecycle.asset.runtime;
    if ((uint32)(sint32)player_state.travel.face_pal != previous)
        return;
    player_state.travel.face_pal = (sint16)selection;
    // costume slots can share a model and must be visited in this order
    const PlayerModelSelection &models = player_state.models;
    const uint32 *slots[] = {&models.model2, &models.model1, &models.model0};
    for (uint32 slot = 0; slot < 3; ++slot)
    {
        uint32 address = *slots[slot];
        if (address == 0)
            continue;
        uint32 result = level_res.Model(address).RemapPlayerFaceColors(previous, selection);
        if (return_val)
            *return_val = result;
    }
}

uint32 ObjectSlot::SelectEyeTexture(uint32 selection)
{
    FUNCTION_MARKER(0x80043D98, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 model = player_lifecycle.asset.Resource(actor.resource).models[0];
    uint32 result = player_lifecycle.asset.runtime.models.model1;
    uint32 owner = named_res.Get(ResourceGexeyes);
    bool matches = model == result;
    if (!matches)
    {
        result = player_lifecycle.asset.runtime.models.model2;
        matches = model == result;
    }
    if (matches)
    {
        result = level_res.Model(model).tex_anim;
        if (result != 0)
        {
            uint32 kind = (uint32)ModelTextureAnimation(result).count;
            result = (sint32)selection < 2 ? 1 : 0;
            if (kind != 3 && result == 0)
                selection = 0;
        }
    }
    if (owner != 0)
    {
        const uint32 *models = level_res.ModelTable(*level_res.Resource(owner), 2);
        model = models[0];
        uint32 sequence = level_res.Model(model).tex_anim;
        TextureTrack::AnimateModelTextures(sequence, selection, 0, 0);
        model = models[1];
        sequence = level_res.Model(model).tex_anim;
        result = TextureTrack::AnimateModelTextures(sequence, selection, 0, 0);
    }
    actor.tex_time = (sint16)selection;
    return result;
}

uint32 ObjectSlot::ApplyEyeMaterials(uint32 use_first)
{
    FUNCTION_MARKER(0x80043e70, "SLUS_008.06");
    uint32 model = player_lifecycle.asset.runtime.models.original_model0;
    const LevelModel &body = level_res.Model(model);
    uint32 eye_res = named_res.Get(ResourceGexeyes);
    if (eye_res != 0)
    {
        const uint32 *models = level_res.ModelTable(*level_res.Resource(eye_res), 2);
        const LevelModel &alt_eye_model = level_res.Model(models[1]);
        const LevelModel &pattern_model = level_res.Model(models[0]);
        if (body.face_count <= 0)
            return pattern_model.faces;
        const LevelModel &sel = use_first ? pattern_model : alt_eye_model;
        if (pattern_model.face_count <= 0 || sel.face_count <= 0)
            return 0;
        ModelFace *faces = level_res.Faces(body.faces, body.face_count);
        const ModelFace *pattern = level_res.Faces(pattern_model.faces, pattern_model.face_count);
        const ModelFace *materials = level_res.Faces(sel.faces, sel.face_count);
        sint32 source = 0;
        for (sint32 index = 0; index < body.face_count; ++index)
        {
            // the eye meshes end before the body mesh
            if (source >= pattern_model.face_count || source >= sel.face_count)
                break;
            if ((faces[index].flags & 0xf3) == (pattern[source].flags & 0xf3))
            {
                faces[index].material = materials[source].material;
                ++source;
            }
        }
        return 0;
    }
    if (body.face_count <= 0)
        return 0;
    ModelFace *faces = level_res.Faces(body.faces, body.face_count);
    for (sint32 index = 0; index < body.face_count; ++index)
    {
        if ((faces[index].flags & 2) != 0)
        {
            faces[index].flags = 1;
            faces[index].material = 0x30ffffff;
        }
    }
    return 0;
}

uint32 ObjectSlot::HandleTimedTextureEvent(ObjectSlot *event_slot, uint32 message)
{
    FUNCTION_MARKER(0x80063bb4, "SLUS_008.06");
    if (message == 1)
    {
        ObjectSlot::Checked(event_slot).InitializeTimedTexture();
        return 1;
    }
    if (message == 2)
    {
        ObjectSlot::Checked(event_slot).TickTimedTexture();
        return 1;
    }
    return 0;
}

uint32 ObjectSlot::InitializeTimedTexture()
{
    FUNCTION_MARKER(0x80063c10, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    actor.tex_time = 0;
    uint32 result = flags | 0x100080;
    actor.flags = result;
    return result;
}

uint32 ObjectSlot::TickTimedTexture()
{
    FUNCTION_MARKER(0x80063c2c, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 counter = (uint16)actor.tex_time + 1;
    actor.tex_time = (sint16)counter;
    uint32 result = (uint32)(sint32)(sint16)(counter & 0xffff);
    if (result == 12)
        return RequestRemoval();
    return result;
}

uint32 ObjectSlot::UpdateCharacterTextures()
{
    FUNCTION_MARKER(0x8006C498, "SLUS_008.06");
    ObjectRenderState &actor = this->state.render;
    uint32 costume_word0 = game_progress.level_bindings.costume_name[0];
    uint32 expected = anim_costume_names[0];
    bool special = false;
    if (costume_word0 == expected)
    {
        uint32 costume_word1 = game_progress.level_bindings.costume_name[1];
        expected = anim_costume_names[1];
        special = costume_word1 == expected;
    }
    if (!special)
    {
        expected = anim_costume_names[2];
        if (costume_word0 == expected)
        {
            uint32 costume_word1 = game_progress.level_bindings.costume_name[1];
            expected = anim_costume_names[3];
            special = costume_word1 == expected;
        }
    }
    if (special)
    {
        uint32 result = (uint16)actor.tex_time + 1;
        actor.tex_time = (sint16)result;
        return result;
    }
    uint32 anim_idx = actor.pose.animation;
    uint8 event = PlayerEyeEvent(anim_idx, actor.pose.frame);
    if (event != '_')
    {
        uint32 selection = event == 'C' ? 1 : event == 'H' ? 2 : 0;
        return SelectEyeTexture(selection);
    }
    uint32 phase = player_lifecycle.blink_phase;
    if (phase != 0)
    {
        uint32 next = phase - 1;
        player_lifecycle.blink_phase = next;
        if (next == 2)
            return SelectEyeTexture(1);
        if (next == 1)
            return SelectEyeTexture(2);
        if (next == 0)
            return SelectEyeTexture(0);
        return 1;
    }
    uint32 random = game_random.Next();
    if ((random & 31) == 0)
    {
        SelectEyeTexture(1);
        player_lifecycle.blink_phase = 3;
        return 3;
    }
    return SelectEyeTexture(0);
}
