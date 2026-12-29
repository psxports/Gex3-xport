#include <stdlib.h>
#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "voice_stream.h"
#include "level_code_registry.h"

Collectibles collectibles;

void Collectibles::Clear()
{
    depth = 0;
    pos_base = 0;
    pos_count = 0;
    state_base = 0;
    poss_ready = false;
    states_ready = false;
}

void Collectibles::Allocate(uint32 entries)
{
    Clear();
    if (entries > capacity)
        abort();
    // reserve the original script selectors in allocation order
    uint32 points = game_progress.mempack.Allocate(entries * sizeof(CoinPosition));
    uint32 table = game_progress.mempack.Allocate(capacity);
    depth = game_progress.mempack.depth;
    pos_base = points;
    pos_count = entries;
    state_base = table;
}

void Collectibles::InvalidateSpan(uint32 address, uint32 bytes)
{
    if (bytes == 0)
        return;
    uint32 pos_bytes = (pos_count * sizeof(CoinPosition) + 3u) & ~3u;
    if (pos_count != 0 && (address - pos_base < pos_bytes || pos_base - address < bytes))
    {
        pos_count = 0;
        poss_ready = false;
    }
    if (state_base != 0 && (address - state_base < capacity || state_base - address < bytes))
    {
        state_base = 0;
        states_ready = false;
    }
}

void Collectibles::RequireSlots(uint32 first_slot, uint32 count) const
{
    if (!states_ready || first_slot >= capacity || count > capacity - first_slot)
        abort();
}

CoinPosition &Collectibles::DropPosition(uint32 index)
{
    if (!poss_ready || index >= pos_count)
        abort();
    return poss[index];
}

void Collectibles::SaveCheckpoint()
{
    RequireSlots(0, capacity);
    for (uint32 index = 0; index < capacity; ++index)
    {
        if (states[index] == collected)
            states[index] = saved;
    }
}

uint32 Collectibles::Remaining(ObjectSlot &source)
{
    LevelPlacement *intro = source.state.render.placement;
    if (intro == 0)
        return 0;
    uint32 offset = (uint32)(sint16)LevelPlacement::Checked(intro).item_id;
    if (offset == 0)
        return 0;
    sint32 count = (sint16)LevelPlacement::Checked(intro).item_count;
    if (count <= 0)
        return 0;
    uint32 first_slot = offset - 1;
    RequireSlots(first_slot, (uint32)count);
    uint32 remaining = 0;
    for (uint32 index = 0; index < (uint32)count; ++index)
    {
        if (states[first_slot + index] == available)
            ++remaining;
    }
    return remaining;
}

void Collectibles::ActivateNearby(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80026A9C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 resource = named_res.Get(ResourceCoinfly);
    if (resource == 0)
        return;
    uint32 name = level_res.Resource(resource)->behavior_name;
    ObjectEventHandler target = level_code_registry.FindBehavior(level_res.Name(name));
    uint32 count = game_progress.level_bindings.Level().item_count;
    if (count == 0)
        return;
    uint32 slot = 0;
    for (;;)
    {
        RequireSlots(slot, 1);
        if (states[slot] == dormant)
        {
            const CoinPosition &position = DropPosition(slot);
            uint32 camera_coord = (uint16)game_progress.camera_aim.position.xyz.x;
            uint32 coin_coord = position.x;
            uint32 difference = camera_coord - coin_coord;
            sint32 component = (sint32)(difference << 16) >> 16;
            uint32 distance = (uint32)component * (uint32)component;
            camera_coord = (uint16)game_progress.camera_aim.position.xyz.y;
            coin_coord = position.y;
            difference = camera_coord - coin_coord;
            component = (sint32)(difference << 16) >> 16;
            uint32 square_y = (uint32)component * (uint32)component;
            camera_coord = (uint16)game_progress.camera_aim.position.xyz.z;
            coin_coord = position.z;
            difference = camera_coord - coin_coord;
            component = (sint32)(difference << 16) >> 16;
            uint32 square_z = (uint32)component * (uint32)component;
            uint32 radius = level_res.Resource(resource)->activation_radius;
            distance += square_y;
            distance += square_z;
            if (radius * radius >= distance)
            {
                target.Invoke(0, &game_progress, 2017, slot, frame);
            }
        }
        count = game_progress.level_bindings.Level().item_count;
        ++slot;
        if (slot >= count)
            break;
    }
}

uint32 Collectibles::Scatter(ObjectSlot &source, uint32 no_placement_result, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800374fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    LevelPlacement *intro = source.state.render.placement;
    if (intro == 0)
        return no_placement_result;
    uint32 result = (uint32)(sint16)LevelPlacement::Checked(intro).item_id;
    if (result == 0)
        return result;
    sint32 count = (sint16)LevelPlacement::Checked(intro).item_count;
    if (count <= 0)
        return result;
    for (sint32 index = 0; index < count; ++index)
    {
        sint32 random = (sint32)game_random.Next();
        uint32 x = (uint32)(random % 30) - 15;
        random = (sint32)game_random.Next();
        uint32 y = (uint32)(random % 30) - 15;
        ObjectSlot *spawned = this->Spawn(source, x, y, 30, 0xfffffffa, frame);
        if (spawned != 0)
        {
            sint16 &z = spawned->state.render.pose.pos.xyz.z;
            z = (sint16)((uint16)z + 0x100);
        }
    }
    return 0;
}

uint32 Collectibles::HandleEvent(ObjectSlot *event_slot, GameProgress *game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80045cac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
        case 1:
            this->InitializeObject(ObjectSlot::Checked(event_slot), frame);
            return 1;
        case 2:
            this->UpdateObject(ObjectSlot::Checked(event_slot), game, frame);
            return 1;
        case 3:
        case 8:
        case 0x7e7:
            this->BeginPickup(ObjectSlot::Checked(event_slot));
            return 1;
        case 4:
            this->StorePosition(ObjectSlot::Checked(event_slot));
            return 1;
        case 10:
            this->InitializeLevel();
            return 1;
        case 11:
            this->RestoreCheckpoint();
            return 1;
        case 15:
            if (payload != 0)
                named_res.Set(ResourceCoinfly, payload);
            return 1;
        case 0x7e1:
            this->Respawn(payload, frame);
            return 1;
        case 0x7e4:
            this->BeginPickup(ObjectSlot::Checked(event_slot));
            ObjectSlot::Checked(event_slot).RunEventScript(0x01000000, frame);
            return 1;
        default:
            return 0;
    }
}

uint32 Collectibles::RestoreCheckpoint()
{
    FUNCTION_MARKER(0x80045e2c, "SLUS_008.06");
    RequireSlots(0, capacity);
    game_progress.level_item_count = 0;
    for (uint32 index = 0; index < capacity; ++index)
    {
        if (states[index] == saved)
            ++game_progress.level_item_count;
        else
            states[index] = available;
    }
    return 0;
}

void Collectibles::InitializeLevel()
{
    FUNCTION_MARKER(0x80045e7c, "SLUS_008.06");
    uint32 next_id = game_progress.level_bindings.Level().item_count;
    uint32 count = game_progress.level_bindings.Level().placement_count;
    ++next_id;
    uint32 target = named_res.Get(ResourceCoinfly);
    uint32 index = 0;
    if ((sint32)count > 0)
    {
        do
        {
            LevelPlacement &placement = level_res.PlacementAt(index);
            if (placement.resource == target)
            {
                placement.item_id = (uint16)next_id;
                ++next_id;
                placement.item_count = 1;
            }
            count = game_progress.level_bindings.Level().placement_count;
            ++index;
        } while ((sint32)index < (sint32)count);
    }
    game_progress.level_item_count = 0;
    game_progress.fifty_reward_claimed = 0;
    uint32 entries = game_progress.level_bindings.Level().item_count;
    if (entries != pos_count || pos_base == 0 || state_base == 0)
        abort();
    memset(poss, 0, entries * sizeof(CoinPosition));
    poss_ready = true;
    memset(states, available, sizeof(states));
    states_ready = true;
}

uint32 Collectibles::ResetPlacementFlags()
{
    FUNCTION_MARKER(0x80045f40, "SLUS_008.06");
    sint32 count = (sint32)game_progress.level_bindings.Level().placement_count;
    ObjectEventHandler target = level_code_registry.FindBehavior((const uint8 *)"collect_");
    if (count <= 0)
        return target.Token();
    sint32 index = 0;
    do
    {
        LevelPlacement &placement = level_res.PlacementAt(index);
        uint32 desc = placement.resource;
        if (desc != 0 && level_res.Resource(desc)->Handler().SameTarget(target))
        {
            uint32 flags = placement.flags;
            flags &= 0xffffffef;
            flags &= 0xffffff7f;
            placement.flags = flags;
        }
        ++index;
    } while (index < count);
    return 0;
}

uint32 Collectibles::Reserve(ObjectSlot &source)
{
    FUNCTION_MARKER(0x80046064, "SLUS_008.06");
    LevelPlacement *intro = source.state.render.placement;
    if (intro == 0)
        return 0xffffffff;
    const LevelPlacement &placement = LevelPlacement::Checked(intro);
    sint32 offset = (sint16)placement.item_id;
    sint32 count = (sint16)placement.item_count;
    if (offset == 0 || count <= 0)
        return 0xffffffff;
    uint32 first_slot = (uint32)offset - 1;
    RequireSlots(first_slot, (uint32)count);
    for (uint32 index = 0; index < (uint32)count; ++index)
    {
        if (states[first_slot + index] == available)
        {
            states[first_slot + index] = active;
            return index;
        }
    }
    return 0xffffffff;
}

ObjectSlot *Collectibles::Spawn(ObjectSlot &source, uint32 x, uint32 y, uint32 z, uint32 acceleration_z, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800460e8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    ObjectRenderState &actor = source.state.render;
    LevelPlacement *intro = actor.placement;
    if (intro == 0)
        return 0;
    if ((sint16)LevelPlacement::Checked(intro).item_id == 0)
        return 0;
    uint32 resource = named_res.Get(ResourceCoinfly);
    if (resource == 0)
        return 0;
    uint32 desc = actor.resource;
    if (desc == resource)
        return 0;
    uint32 slot = this->Reserve(source);
    if (slot == 0xffffffff)
        return 0;
    uint32 height = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(height + 0x80);
    ObjectSlot *created = ObjectPool::SpawnResourceObject(&source, resource, frame);
    height = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(height - 0x80);
    if (created == 0)
        return created;
    ObjectSlot &spawned_slot = *created;
    CoinState &coin = spawned_slot.state.behavior.coin;
    ObjectRenderState &child = spawned_slot.state.render;
    child.placement = 0;
    child.SetUnitScale();
    if (x != 0 || y != 0 || z != 0 || acceleration_z != 0)
    {
        desc = child.resource;
        coin.velocity[0] = x;
        coin.acceleration[0] = 0;
        coin.velocity[1] = y;
        coin.acceleration[1] = 0;
        coin.velocity[2] = z;
        coin.acceleration[2] = acceleration_z;
        uint32 flags = level_res.Resource(desc)->flags;
        if ((flags & 0x100) != 0)
        {
            EffectState *node = child.shadow_effects[0];
            if (node != 0)
            {
                node->lifetime_or_height = 0;
                child.shadow_effects[0] = 0;
            }
            node = child.shadow_effects[1];
            if (node != 0)
            {
                node->lifetime_or_height = 0;
                child.shadow_effects[1] = 0;
            }
        }
        child.event_flags |= 0x40;
        flags = coin.flags;
        coin.flags = flags | 2;
    }
    uint32 flags = coin.flags;
    coin.timer = 0x1c2;
    coin.flags = flags | 4;
    intro = actor.placement;
    uint32 offset = LevelPlacement::Checked(intro).item_id;
    coin.item_id = (sint16)(offset + slot);
    return created;
}

void Collectibles::Respawn(uint32 index, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800462d4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 data = named_res.Get(ResourceCoinfly);
    ObjectSlot *object = ObjectPool::SpawnResourceObject(0, data, frame);
    if (object == 0)
        return;
    CoinState &coin = object->state.behavior.coin;
    coin.timer = 0x1c2;
    uint32 flags = coin.flags;
    coin.flags = flags | 4;
    coin.item_id = (sint16)(index + 1);
    const CoinPosition &position = DropPosition(index);
    ObjectRenderState &actor = object->state.render;
    actor.pose.pos.xyz.x = (sint16)(position.x);
    actor.pose.pos.xyz.y = (sint16)(position.y);
    actor.pose.pos.xyz.z = (sint16)(position.z);
    RequireSlots(index, 1);
    states[index] = active;
}

uint32 Collectibles::ItemId(ObjectSlot &slot) const
{
    FUNCTION_MARKER(0x80046384, "SLUS_008.06");
    LevelPlacement *desc = slot.state.render.placement;
    if (desc != 0)
        return (uint32)(sint16)LevelPlacement::Checked(desc).item_id;
    return (uint32)(sint32)slot.state.behavior.coin.item_id;
}

uint32 Collectibles::InitializeObject(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800463ac, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    CoinState &coin = slot.state.behavior.coin;
    coin.kind = 0;
    coin.item_id = 0;
    ObjectRenderState &actor = slot.state.render;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x80;
    uint32 mode = coin.flags;
    ObjectSlot *parent = actor.parent;
    coin.flags = mode & 0xfffffffe;
    if (parent != 0)
    {
        flags = actor.flags;
        actor.flags = flags | 0x100000;
    }
    flags = actor.flags;
    actor.sounds.effect_handle = 0;
    actor.flags = flags | 0x40;
    slot.ProbeGroundNormal(0x100, 0x500, frame);
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    uint32 baseline = (uint16)slot.state.render.ground_pos.xyz.z;
    coin.initial_height = (sint16)(position - baseline);
    flags = actor.flags;
    uint32 result = flags & 0xf7ffffff;
    actor.flags = result;
    return result;
}

void Collectibles::StorePosition(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80046458, "SLUS_008.06");
    uint32 index = this->ItemId(slot);
    if (index == 0)
        return;
    uint32 count = game_progress.level_bindings.Level().item_count;
    if ((sint32)count < (sint32)index)
        return;
    uint32 item = index - 1;
    RequireSlots(item, 1);
    if (states[item] == collected || states[item] == saved)
        return;
    states[item] = dormant;
    CoinPosition &position = DropPosition(item);
    const ObjectRenderState &actor = slot.state.render;
    position.x = (uint16)actor.pose.pos.xyz.x;
    position.y = (uint16)actor.pose.pos.xyz.y;
    position.z = (uint16)actor.pose.pos.xyz.z;
}

uint32 Collectibles::BeginPickup(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80046514, "SLUS_008.06");
    CoinState &coin = slot.state.behavior.coin;
    uint32 flags = coin.flags;
    uint32 result = flags & 9;
    if (result == 0)
    {
        coin.flags = flags | 8;
        coin.timer = 6;
        return 6;
    }
    return result;
}

uint32 Collectibles::Collect(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x80046540, "SLUS_008.06");
    CoinState &coin = slot.state.behavior.coin;
    uint32 result = coin.flags & 1;
    if (result != 0)
        return result;
    uint32 index = this->ItemId(slot);
    if (index != 0 && (sint32)index < 101)
    {
        RequireSlots(index - 1, 1);
        states[index - 1] = collected;
    }
    uint32 flags = coin.flags;
    coin.flags = (flags | 1) & 0xfffffff7;
    result = slot.state.render.sounds.effect_handle;
    if (result == 0)
    {
        result = slot.state.render.PlaySpatialSound(0x802, 0, 127, 1500);
        slot.state.render.sounds.effect_handle = result;
    }
    return result;
}

uint32 Collectibles::UpdateObject(ObjectSlot &slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800465f8, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x28;
    uint32 index = this->ItemId(slot);
    if (index != 0 && (sint32)index < 101)
    {
        RequireSlots(index - 1, 1);
        if (states[index - 1] == saved)
        {
            uint32 result = ((actor.flags | 0x10) & 0xfffffbff) | 0x20;
            actor.flags = result;
            return result;
        }
    }
    if (actor.sounds.effect_handle != 0)
    {
        uint32 handle = actor.sounds.effect_handle;
        slot.state.render.UpdateSpatialSound(handle, 0, 127, 1500);
    }
    actor.tex_time = (sint16)((uint16)actor.tex_time + 1);
    CoinState &coin = slot.state.behavior.coin;
    uint32 flags = coin.flags;
    if (flags == 0)
        return flags & 8;
    if ((flags & 8) != 0)
    {
        uint32 remaining = coin.timer - 1;
        coin.timer = remaining;
        if (remaining == 0xffffffff)
            this->Collect(slot);
    }
    else if ((flags & 1) != 0)
    {
        uint32 z = (uint32)actor.pose.pos.xyz.z;
        uint32 x = (uint32)actor.pose.pos.xyz.x;
        uint32 y = (uint32)actor.pose.pos.xyz.y;
        game_progress.effect_pool.SpawnWhackBurst(x, y, z);
        uint32 count = game_progress.level_item_count + 1;
        game_progress.level_item_count = count;
        bool award = false;
        if (count == 50 && game_progress.fifty_reward_claimed == 0)
        {
            uint32 lives = game_progress.lives;
            game_progress.fifty_reward_claimed = 1;
            ++lives;
            game_progress.lives = lives;
            if (lives == 100)
                game_progress.lives = 99;
            uint32 data = named_res.Get(ResourceGexhead);
            ObjectPool::SpawnResourceObject(game_progress.level_bindings.player, data, frame);
            award = true;
        }
        else if (game_progress.level_item_count == 100)
        {
            game_progress.AwardLevelPickup(game, frame);
            award = true;
        }
        if (award)
        {
            voice_stream.Request(0x120, 3);
            if (game_progress.level_item_count != 100)
                game_progress.hud.Show(1, game_progress.level_item_count);
        }
        else
            game_progress.hud.Show(1, game_progress.level_item_count);
        uint32 object_flags = actor.flags;
        actor.flags = object_flags | 0x10;
        slot.RunEventScript(0x40000, frame);
        return slot.RequestRemoval();
    }
    if ((coin.flags & 2) == 0)
        return 0;
    uint32 vx = coin.velocity[0];
    uint32 ax = coin.acceleration[0];
    uint32 ay = coin.acceleration[1];
    uint32 az = coin.acceleration[2];
    coin.velocity[0] = vx + ax;
    uint32 vy = coin.velocity[1];
    uint32 vz = coin.velocity[2];
    coin.velocity[1] = vy + ay;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    vx = (uint16)coin.velocity[0];
    coin.velocity[2] = vz + az;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    vy = (uint16)coin.velocity[1];
    actor.pose.pos.xyz.x = (sint16)(x + vx);
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.y = (sint16)(y + vy);
    vz = (uint16)coin.velocity[2];
    uint32 floor = (uint16)actor.ground_pos.xyz.z;
    z += vz;
    actor.pose.pos.xyz.z = (sint16)z;
    sint32 ceiling = coin.initial_height;
    if (ceiling + 0x300 < (sint16)(z - floor))
    {
        ax = coin.acceleration[0];
        ay = coin.acceleration[1];
        coin.acceleration[0] = 0 - ax;
        vx = coin.velocity[0];
        coin.acceleration[1] = 0 - ay;
        vy = coin.velocity[1];
        coin.velocity[0] = 0 - vx;
        coin.velocity[1] = 0 - vy;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            actor.pose.pos.component[axis] = actor.prev_pose.pos.component[axis];
        }
        x = (uint16)actor.pose.pos.xyz.x;
        vx = (uint16)coin.velocity[0];
        y = (uint16)actor.pose.pos.xyz.y;
        vy = (uint16)coin.velocity[1];
        actor.pose.pos.xyz.x = (sint16)(x + vx);
        actor.pose.pos.xyz.y = (sint16)(y + vy);
    }
    else
    {
        if (slot.state.render.surface_n.xyz.z < 0xb50)
        {
            uint32 drift_x = (uint16)slot.state.render.surface_n.xyz.x;
            x = (uint16)actor.pose.pos.xyz.x;
            uint32 drift_y = (uint16)slot.state.render.surface_n.xyz.y;
            actor.pose.pos.xyz.x = (sint16)(x + (uint32)((sint16)drift_x >> 10));
            y = (uint16)actor.pose.pos.xyz.y;
            uint32 drift_z = (uint16)slot.state.render.surface_n.xyz.z;
            actor.pose.pos.xyz.y = (sint16)(y + (uint32)((sint16)drift_y >> 10));
            z = (uint16)actor.pose.pos.xyz.z;
            actor.pose.pos.xyz.z = (sint16)(z + (uint32)((sint16)drift_z >> 10));
        }
        sint32 height = actor.pose.pos.xyz.z;
        sint32 ground = actor.ground_pos.xyz.z;
        bool settle;
        if (height - ground < 128 && (sint32)coin.acceleration[2] >= 0)
            settle = true;
        else
        {
            if (height - ground < 128)
            {
                vz = coin.velocity[2];
                uint32 rounded = vz + (vz >> 31);
                az = coin.acceleration[2];
                coin.velocity[2] = 0 - (uint32)((sint32)rounded >> 1);
                coin.acceleration[2] = az + 2;
            }
            settle = (sint32)coin.acceleration[2] >= 0;
        }
        if (settle)
        {
            ax = coin.acceleration[0];
            ay = coin.acceleration[1];
            height = actor.pose.pos.xyz.z;
            ground = actor.ground_pos.xyz.z;
            az = coin.acceleration[2];
            vx = coin.velocity[0];
            vy = coin.velocity[1];
            vz = coin.velocity[2];
            z = (uint16)actor.pose.pos.xyz.z;
            coin.acceleration[0] = (uint32)((sint32)ax > 0) - (ax >> 31);
            coin.acceleration[1] = (uint32)((sint32)ay > 0) - (ay >> 31);
            coin.acceleration[2] = (uint32)((sint32)az > 0) - (az >> 31);
            coin.velocity[0] = (uint32)((sint32)vx > 0) - (vx >> 31);
            coin.acceleration[2] = 0;
            coin.velocity[2] = (uint32)((sint32)vz > 0) - (vz >> 31);
            coin.velocity[1] = (uint32)((sint32)vy > 0) - (vy >> 31);
            coin.velocity[2] = 0;
            if (height - ground < 128)
                actor.pose.pos.xyz.z = (sint16)(z + 1);
            else if (height - ground >= 129)
                actor.pose.pos.xyz.z = (sint16)(z - 1);
            else
                coin.flags = coin.flags & 0xfffffffd;
        }
    }
    uint32 result = coin.flags & 2;
    if (result != 0)
        return result;
    uint32 model = actor.resource;
    coin.acceleration[0] = 0;
    coin.velocity[0] = 0;
    coin.acceleration[1] = 0;
    coin.velocity[1] = 0;
    coin.acceleration[2] = 0;
    coin.velocity[2] = 0;
    uint32 model_flags = level_res.Resource(model)->event_flags;
    level_res.Resource(model)->event_flags = model_flags & 0xffffffbf;
    slot.CreateObjectShadow(frame);
    result = coin.flags & 0xfffffffd;
    coin.flags = result;
    return result;
}

uint32 ObjectSlot::HandleCoinEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000000, "G3L_72");
    uint32 frame = guest_stack - 0x20;
    switch (message)
    {
        case 1:
            ObjectSlot::Checked(event_slot).InitializeLevelCoin();
            return 1;
        case 2:
            ObjectSlot::Checked(event_slot).UpdateLevelCoin(frame);
            return 1;
        case 3:
            ObjectSlot::Checked(event_slot).CheckLevelCoinContact(frame);
            ObjectSlot::Checked(event_slot).CollectLevelCoin(frame);
            return 1;
        case 8:
            ObjectSlot::Checked(event_slot).CollectLevelCoin(frame);
            return 1;
        case 2020:
            if (ObjectSlot::Checked(event_slot).CollectLevelCoin(frame) != 0)
                ObjectSlot::Checked(event_slot).RunEventScript(0x01000000, frame);
            return 1;
        default:
            return 0;
    }
}

void ObjectSlot::InitializeLevelCoin()
{
    FUNCTION_MARKER(0x000000e8, "G3L_72");
    ObjectRenderState &actor = this->state.render;
    uint32 flags = actor.flags;
    actor.flags = flags | 0x80;
    CoinState &coin = this->state.behavior.coin;
    coin.flags &= 0xfffffffe;
    coin.initial_height = (sint16)0x8300;
    uint32 first_res = named_res.Get(ResourceCoinpaw);
    uint32 resource = actor.resource;
    uint32 kind;
    if (first_res == resource)
        kind = 0;
    else if (named_res.Get(ResourceCoinbon) == resource)
        kind = 1;
    else
        kind = 3;
    coin.kind = kind;
    if (actor.parent != 0)
    {
        flags = actor.flags;
        actor.flags = flags | 0x00100000;
    }
    flags = actor.flags;
    LevelPlacement *intro = actor.placement;
    actor.sounds.effect_handle = 0;
    actor.flags = flags | 0x40;
    if (intro == 0 || game_progress.cur_level >= 28)
        return;
    bool collected = false;
    if (coin.kind == 0)
    {
        uint32 bit = LevelPlacement::Checked(intro).ResourceOrdinal();
        uint32 level = game_progress.cur_level;
        sint32 mask = (sint16)game_progress.LevelItemMask(0, level);
        collected = (((uint32)(mask >> (bit & 31))) & 1) != 0;
    }
    if (!collected && coin.kind == 1)
    {
        intro = actor.placement;
        uint32 bit = LevelPlacement::Checked(intro).ResourceOrdinal();
        uint32 level = game_progress.cur_level;
        sint32 mask = (sint16)game_progress.LevelItemMask(1, level);
        collected = (((uint32)(mask >> (bit & 31))) & 1) != 0;
    }
    if (collected)
    {
        flags = actor.flags;
        actor.flags = ((flags | 0x10) & 0xfffffbff) | 0x20;
    }
}

uint32 ObjectSlot::CollectLevelCoin(uint32 guest_stack)
{
    FUNCTION_MARKER(0x00000264, "G3L_72");
    uint32 frame = guest_stack - 0x28;
    if ((this->state.behavior.coin.flags & 1) != 0)
        return 0;
    if (game_progress.camera_modes.InCinematicMode() != 0)
        return 0;
    ObjectRenderState &actor = this->state.render;
    LevelPlacement *intro = actor.placement;
    if (intro != 0 && (intro->flags & 0x80) != 0)
        return 0;
    this->RunEventScript(0x80000000, frame);
    CoinState &coin = this->state.behavior.coin;
    coin.flags |= 1;
    uint32 kind = coin.kind;
    if (kind == 0)
    {
        uint32 count = game_progress.paw_coins;
        uint32 level = game_progress.cur_level;
        game_progress.paw_coins = count + 1;
        if (level < 28)
        {
            intro = actor.placement;
            if (intro != 0)
            {
                uint32 bit = LevelPlacement::Checked(intro).ResourceOrdinal();
                level = game_progress.cur_level;
                uint16 &mask = game_progress.LevelItemMask(0, level);
                mask = (uint16)(mask | (1u << (bit & 31)));
            }
        }
        if ((sint32)game_progress.paw_coins >= 25)
        {
            sint32 lives = (sint32)(sint16)game_progress.health_maximum;
            uint32 current = game_progress.health_maximum;
            if (lives < 8)
            {
                uint32 next = current + 1;
                game_progress.health_cur = (uint16)(next);
                uint32 value = (uint32)(sint32)(sint16)game_progress.health_cur;
                count = game_progress.paw_coins;
                game_progress.health_maximum = (uint16)(next);
                game_progress.paw_coins = count - 25;
                game_progress.hud.Show(7, value);
            }
        }
        game_progress.hud.Show(4, game_progress.paw_coins);
    }
    else if (kind == 1)
    {
        uint32 count = game_progress.bonus_coins;
        uint32 level = game_progress.cur_level;
        game_progress.bonus_coins = count + 1;
        if (level < 28)
        {
            intro = actor.placement;
            if (intro != 0)
            {
                uint32 bit = LevelPlacement::Checked(intro).ResourceOrdinal();
                level = game_progress.cur_level;
                uint16 &mask = game_progress.LevelItemMask(1, level);
                mask = (uint16)(mask | (1u << (bit & 31)));
            }
        }
        game_progress.hud.Show(2, game_progress.bonus_coins);
    }
    ObjectEventHandler target = level_code_registry.FindBehavior((const uint8 *)"reward__");
    if (!target.Empty())
    {
        this->state.render.event_handler = target;
        target.Invoke(this, &game_progress, 1, 0, frame);
    }
    return 1;
}

void ObjectSlot::CheckLevelCoinContact(uint32 guest_stack)
{
    FUNCTION_MARKER(0x0000045c, "G3L_72");
    uint32 frame = guest_stack - 0x18;
    ContactPacket &event_packet = this->contact.Current();
    ContactParticipant other = event_packet.other;
    ObjectSlot *player = &player_lifecycle.default_slot;
    if (other.Matches(player) && (player_lifecycle.default_slot.state.behavior.player.flags & 0x20000) == 0)
        CollectLevelCoin(frame);
}

void ObjectSlot::UpdateLevelCoin(uint32 guest_stack)
{
    FUNCTION_MARKER(0x000004ac, "G3L_72");
    uint32 frame = guest_stack - 0x28;
    ObjectRenderState &actor = this->state.render;
    uint32 rotation = (uint16)actor.pose.angles.euler.z;
    actor.pose.angles.euler.z = (sint16)(rotation + 0x80);
    uint32 sound = actor.sounds.effect_handle;
    if (sound != 0)
    {
        sound = actor.sounds.effect_handle;
        this->state.render.UpdateSpatialSound(sound, 0, 0x7f, 1500);
    }
    uint32 timer = (uint16)actor.tex_time;
    CoinState &coin = this->state.behavior.coin;
    uint32 flags = coin.flags;
    actor.tex_time = (sint16)(timer + 1);
    if (flags == 0)
        return;
    uint32 remaining = coin.timer;
    if (remaining == 0)
        return;
    BlinkCollectedObject(this, 450, (sint32)remaining);
    remaining = coin.timer - 1;
    coin.timer = remaining;
    if (remaining == 0)
    {
        this->RunEventScript(0x00040000, frame);
        this->RequestRemoval();
    }
}

void BlinkCollectedObject(ObjectSlot *event_slot, sint32 duration, sint32 counter)
{
    uint32 adjusted = duration;
    if (duration < 0)
        adjusted += 3;
    sint32 quarter = (sint32)adjusted >> 2;
    uint32 mask = counter < quarter ? 1 : 2;
    uint32 half_word = duration + ((uint32)duration >> 31);
    sint32 half = (sint32)half_word >> 1;
    if (counter >= half)
        return;
    uint32 flags = ObjectSlot::Checked(event_slot).state.render.flags;
    if (((uint32)counter & mask) != 0)
        ObjectSlot::Checked(event_slot).state.render.flags = flags | 0x800;
    else
        ObjectSlot::Checked(event_slot).state.render.flags = flags & 0xfffff7ff;
}
