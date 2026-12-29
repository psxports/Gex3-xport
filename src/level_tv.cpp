#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "object_pool.h"
#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "path_cursor.h"
#include "level_selection.h"

uint32 ObjectPose::SaveLevelTvPosition()
{
    FUNCTION_MARKER(0x80066cc8, "SLUS_008.06");
    sint16 original[3];
    memcpy(original, this->pos.component, sizeof(original));
    this->MoveForward(1000);
    game_progress.saved_pos[0] = (uint16)this->pos.xyz.x;
    game_progress.saved_pos[1] = (uint16)this->pos.xyz.y;
    game_progress.saved_pos[2] = (uint16)(this->pos.xyz.z - 0x20);
    uint32 result = (uint16)this->angles.euler.z & 0xfff;
    game_progress.saved_pos[3] = (uint16)result;
    memcpy(this->pos.component, original, sizeof(original));
    return result;
}

static char *FormatStringIntegerPattern(const char *pattern, const char *text, uint32 value)
{
    const char *string_conversion = strchr(pattern, '%');
    if (string_conversion == 0 || string_conversion[1] != 's')
        abort();
    const char *integer_conversion = strchr(string_conversion + 2, '%');
    if (integer_conversion == 0)
        abort();
    bool long_decimal = integer_conversion[1] == 'l' && integer_conversion[2] == 'd';
    size_t integer_marker_bytes = long_decimal ? 3 : 2;
    if ((!long_decimal && integer_conversion[1] != 'd') || strchr(integer_conversion + integer_marker_bytes, '%') != 0)
        abort();
    char digits[12];
    int digit_count = long_decimal ? snprintf(digits, sizeof(digits), "%ld", (long)(sint32)value) : snprintf(digits, sizeof(digits), "%d", (int)(sint32)value);
    if (digit_count < 0)
        abort();
    size_t bytes = strlen(pattern) - 2 - integer_marker_bytes + strlen(text) + (size_t)digit_count;
    char *output = (char *)malloc(bytes + 1);
    if (output == 0)
        abort();
    if (long_decimal)
        snprintf(output, bytes + 1, pattern, text, (long)(sint32)value);
    else
        snprintf(output, bytes + 1, pattern, text, (int)(sint32)value);
    return output;
}

char *FormatTvLevelName(const uint8 *prefix, const uint8 *root, uint32 suffix)
{
    // script writes can remove the terminator before the adjacent resource name
    char pattern[8 + sizeof("collect_")];
    memcpy(pattern, prefix, 8);
    memcpy(pattern + 8, "collect_", sizeof("collect_"));
    return FormatStringIntegerPattern(pattern, (const char *)root, suffix);
}

uint32 LevelTvState::HandleEvent(ObjectSlot *event_slot, uint32 message, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065d54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (!event_slot)
        return 1;
    uint32 desc = ObjectSlot::Checked(event_slot).state.render.custom_data;
    if (desc == 0)
        return 1;
    LevelTvState &tv = ObjectSlot::Checked(event_slot).state.behavior.level_tv;
    switch (message)
    {
        case 1:
            tv.Initialize(*event_slot, LevelTvSettings::FromLevel(desc), frame);
            return 1;
        case 2:
            tv.Update(*event_slot, LevelTvSettings::FromLevel(desc), frame);
            return 1;
        case 4:
        case 7:
            tv.Shutdown();
            return 1;
        case 0x7e5:
            tv.Activate(*event_slot, LevelTvSettings::FromLevel(desc));
            return 1;
        default:
            return 0;
    }
}

uint32 LevelTvState::SpawnIcon(ObjectSlot &owner, uint32 resource, uint32 index, uint32 token, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065e14, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    ObjectSlot *created = ObjectPool::SpawnResourceObject(&owner, resource, frame);
    icons[index] = created;
    if (created == 0)
        return 0;
    uint32 flags = created->state.render.flags;
    flags |= 0x480;
    created->state.render.tex_time = (sint16)token;
    created->state.render.flags = flags;
    return flags;
}

uint32 LevelTvState::BuildDisplay(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065e70, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x68;
    uint32 index = 0;
    uint32 token = 0;
    uint32 angle = (uint32)(sint16)LevelPlacement::Checked(actor.placement).rotation[2];
    uint16 step_x, step_y;
    uint32 resource = level_res.FindByName((const uint8 *)"tvobs___");
    if (resource == 0)
        return 0;
    uint32 model = level_res.ModelTable(*level_res.Resource(resource), 1)[0];
    level_res.Model(model).SetUnitTextureDuration();
    sint16 original[3];
    memcpy(original, actor.pose.pos.component, sizeof(original));
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + 0x96);
    uint32 first_wave = FixedCosine(angle);
    uint32 second_wave = FixedSine(angle);
    uint32 first_offset = first_wave * 233;
    uint32 second_offset = 0 - second_wave * 350;
    uint32 x = (uint16)actor.pose.pos.xyz.x;
    x += (uint32)((sint32)first_offset >> 12);
    x -= (uint32)((sint32)second_offset >> 12);
    actor.pose.pos.xyz.x = (sint16)x;
    first_wave = FixedSine(angle);
    second_wave = FixedCosine(angle);
    first_offset = first_wave * 233;
    second_offset = 0 - second_wave * 350;
    uint32 y = (uint16)actor.pose.pos.xyz.y;
    y += (uint32)((sint32)first_offset >> 12);
    y += (uint32)((sint32)second_offset >> 12);
    actor.pose.pos.xyz.y = (sint16)y;
    uint32 selector = level;
    if (selector < 0xb)
    {
        first_wave = FixedCosine(angle);
        step_x = (uint16)((first_wave * 55) >> 10);
        second_wave = FixedSine(angle);
        step_y = (uint16)((second_wave * 55) >> 10);
        x = (uint16)actor.pose.pos.xyz.x;
        uint32 step = step_x;
        actor.pose.pos.xyz.x = (sint16)(x - step);
        y = (uint16)actor.pose.pos.xyz.y;
        step = step_y;
        actor.pose.pos.xyz.y = (sint16)(y - step);
        first_wave = FixedCosine(angle);
        step_x = (uint16)((first_wave * 73) >> 11);
        second_wave = FixedSine(angle);
        step_y = (uint16)((second_wave * 73) >> 11);
        for (uint32 item = 0; item < 3; ++item)
        {
            uint32 flags = game_progress.ReadLevelMark(level);
            token = (flags & ((uint32)1 << (index & 31))) != 0 ? 0xb : 0xa;
            SpawnIcon(owner, resource, index, token, frame);
            x = (uint16)actor.pose.pos.xyz.x;
            step = step_x;
            actor.pose.pos.xyz.x = (sint16)(x + step);
            y = (uint16)actor.pose.pos.xyz.y;
            step = step_y;
            actor.pose.pos.xyz.y = (sint16)(y + step);
            ++index;
        }
        selector = level;
        uint32 flags = game_progress.level_completion_flags;
        token = (flags & ((uint32)1 << (selector & 31))) != 0 ? 0xb : 0xa;
        SpawnIcon(owner, resource, index, token, frame);
        ++index;
    }
    else if (((selector - 0x14) & 0xff) < 3)
    {
        selector = level;
        uint32 flags = game_progress.level_completion_flags;
        bool present = (flags & ((uint32)1 << (selector & 31))) != 0;
        if (selector == 0x14 || selector == 0x15)
        {
            token = selector == 0x14 ? (present ? 0x16 : 0x15) : (present ? 0x18 : 0x17);
            SpawnIcon(owner, resource, 0, token, frame);
            index = 1;
        }
    }
    else if (((selector - 0x10) & 0xff) < 4)
    {
        uint32 present_token = 0;
        uint32 absent_token = 0;
        switch (selector)
        {
            case 0x13:
                present_token = 0x14;
                absent_token = 0xe;
                break;
            case 0x11:
                present_token = 0xf;
                absent_token = 0x10;
                break;
            case 0x10:
                present_token = 0x11;
                absent_token = 0x12;
                break;
            case 0x12:
                present_token = 0x13;
                absent_token = 0xd;
                break;
        }
        uint32 present;
        game_progress.ReadNamedFlag(VaultFlag(selector), &present, 0);
        token = present != 0 ? present_token : absent_token;
        SpawnIcon(owner, resource, index, token, frame);
        ++index;
    }
    else if (((selector - 0xb) & 0xff) < 5)
    {
        uint32 code = level_res.FindByName((const uint8 *)"vcode___");
        selector = level;
        const BonusLevelCode &rec = BonusLevelCode::ForLevel(selector, (uint32)settings.variant);
        uint32 present;
        game_progress.ReadNamedFlag((const uint8 *)rec.flag, &present, 0);
        z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(z + 0x28);
        if (present != 0 && code != 0)
        {
            first_wave = FixedCosine(angle);
            step_x = (uint16)((uint32)((sint32)(first_wave * 225) >> 12));
            second_wave = FixedSine(angle);
            step_y = (uint16)((uint32)((sint32)(second_wave * 225) >> 12));
            x = (uint16)actor.pose.pos.xyz.x;
            uint32 step = step_x;
            actor.pose.pos.xyz.x = (sint16)(x - step);
            y = (uint16)actor.pose.pos.xyz.y;
            step = step_y;
            actor.pose.pos.xyz.y = (sint16)(y - step);
            first_wave = FixedCosine(angle);
            step_x = (uint16)((first_wave * 45) >> 11);
            second_wave = FixedSine(angle);
            step_y = (uint16)((second_wave * 45) >> 11);
            for (uint32 item = 0; item < 6; ++item)
            {
                token = BonusCodeSymbols::FromLevel(code, rec.row).symbols[item] + 0x19;
                SpawnIcon(owner, resource, index, token, frame);
                x = (uint16)actor.pose.pos.xyz.x;
                step = step_x;
                actor.pose.pos.xyz.x = (sint16)(x + step);
                y = (uint16)actor.pose.pos.xyz.y;
                step = step_y;
                actor.pose.pos.xyz.y = (sint16)(y + step);
                ObjectSlot *icon = icons[index++];
                if (icon != 0)
                {
                    ObjectPose &pose = icon->state.render.pose;
                    pose.scale.xyz.x = pose.scale.xyz.y = pose.scale.xyz.z = 0x800;
                }
            }
        }
        z = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(z - 0x28);
    }
    first_wave = FixedCosine(angle);
    second_wave = FixedSine(angle);
    first_offset = 0 - first_wave * 417;
    second_offset = 0 - second_wave * 350;
    x = (uint16)original[0];
    x += (uint32)((sint32)first_offset >> 12);
    x -= (uint32)((sint32)second_offset >> 12);
    actor.pose.pos.xyz.x = (sint16)x;
    first_wave = FixedSine(angle);
    second_wave = FixedCosine(angle);
    first_offset = 0 - first_wave * 417;
    second_offset = 0 - second_wave * 350;
    y = (uint16)original[1];
    y += (uint32)((sint32)first_offset >> 12);
    y += (uint32)((sint32)second_offset >> 12);
    actor.pose.pos.xyz.y = (sint16)y;
    selector = level;
    token = selector - 0xb < 5 ? 0xc : 0xb;
    SpawnIcon(owner, resource, index, token, frame);
    z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.z = (sint16)(z + 0x28);
    ++index;
    uint32 digits = settings.required < 10 ? 1 : 2;
    uint32 horizontal = 0xffffff34 - (1 - digits) * 35;
    for (uint32 digit = 0; digit < digits; ++digit)
    {
        first_wave = FixedCosine(angle);
        second_wave = FixedSine(angle);
        first_offset = horizontal * first_wave;
        second_offset = 0 - second_wave * 350;
        x = (uint16)original[0];
        x += (uint32)((sint32)first_offset >> 12);
        x -= (uint32)((sint32)second_offset >> 12);
        actor.pose.pos.xyz.x = (sint16)x;
        first_wave = FixedSine(angle);
        second_wave = FixedCosine(angle);
        first_offset = horizontal * first_wave;
        second_offset = 0 - second_wave * 350;
        y = (uint16)original[1];
        y += (uint32)((sint32)first_offset >> 12);
        y += (uint32)((sint32)second_offset >> 12);
        actor.pose.pos.xyz.y = (sint16)y;
        uint32 value = settings.required;
        token = digit == 0 ? value % 10 : value / 10;
        SpawnIcon(owner, resource, index, token, frame);
        ObjectSlot *icon = icons[index++];
        horizontal -= 0x46;
        if (icon != 0)
        {
            ObjectPose &pose = icon->state.render.pose;
            pose.scale.xyz.x = pose.scale.xyz.y = pose.scale.xyz.z = 0x800;
        }
    }
    memcpy(actor.pose.pos.component, original, sizeof(original));
    return 0;
}

uint32 LevelTvState::SpawnButton(ObjectSlot &owner, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80066814, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 resource = level_res.FindByName((const uint8 *)"etvbutn_");
    ObjectSlot *created = ObjectPool::SpawnResourceObject(&owner, resource, frame);
    button_object = created;
    if (created == 0)
        return 0;
    uint32 flags = created->state.render.flags;
    created->state.render.flags = flags | 0x100000;
    flags = created->state.render.flags | 0x400;
    created->state.render.flags = flags;
    return flags;
}

uint32 LevelTvState::ReleaseChildren()
{
    FUNCTION_MARKER(0x8006688c, "SLUS_008.06");
    ObjectSlot *linked = linked_object;
    if (linked != 0)
    {
        linked->state.render.flags &= 0xfffffbff;
        ObjectSlot::Checked(button_object).RequestRemoval();
    }
    linked = button_object;
    if (linked != 0)
    {
        ObjectSlot &child = *linked;
        child.state.render.flags &= 0xfffffbff;
        child.RequestRemoval();
    }
    for (uint32 index = 0; index < 13; ++index)
    {
        linked = icons[index];
        if (linked != 0)
        {
            ObjectSlot &child = *linked;
            child.state.render.flags &= 0xfffffbff;
            child.RequestRemoval();
        }
    }
    return 0;
}

uint32 LevelTvState::Shutdown()
{
    FUNCTION_MARKER(0x80066958, "SLUS_008.06");
    return ReleaseChildren();
}

uint32 LevelTvState::Initialize(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80066978, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x48;
    char level_name[sizeof(settings.name) + 6];
    snprintf(level_name, sizeof(level_name), "%s%d", settings.name, (int)settings.suffix);
    level = (uint8)FindLevelIndex((const uint8 *)level_name);
    uint32 flags = actor.flags;
    uint32 data = actor.resource;
    actor.flags = flags | 0x80;
    uint32 model = level_res.ModelTable(*level_res.Resource(data), 1)[0];
    level_res.Model(model).SetUnitTextureDuration();
    uint32 selector = level;
    sint32 available = (selector - 0xb < 5 ? (sint32)game_progress.bonus_coins : (sint32)game_progress.remote_count);
    uint32 required = settings.required;
    uint32 current;
    if (available < (sint32)required)
    {
        mode = 2;
        current = first_tex;
        unlocked = (uint8)0;
        actor.tex_time = (sint16)current;
        first_tex = (uint8)0;
        current = 3;
    }
    else
    {
        mode = 0;
        selector = level;
        unlocked = (uint8)1;
        current = LevelIconNumber(selector);
        actor.tex_time = (sint16)(current - 1);
        current = (uint8)actor.tex_time;
        first_tex = (uint8)current;
        current = (uint8)actor.tex_time;
    }
    last_tex = (uint8)current;
    flags = LevelPlacement::Checked(actor.placement).flags;
    if ((flags & 0x80) != 0)
    {
        flags = actor.flags | 0x800;
        actor.flags = flags;
        return flags;
    }
    return BuildDisplay(owner, settings, frame);
}

uint32 LevelTvState::Update(ObjectSlot &owner, const LevelTvSettings &settings, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80066ae8, "SLUS_008.06");
    ObjectRenderState &actor = owner.state.render;
    uint32 frame = guest_stack - 0x20;
    uint32 flags = actor.flags;
    actor.flags = flags & 0xfffff7ff;
    uint32 enabled = unlocked;
    if (enabled != 0)
    {
        if (icons[0] == 0)
            BuildDisplay(owner, settings, frame);
        if (button_object == 0)
            SpawnButton(owner, frame);
    }
    else
    {
        uint32 selector = level;
        sint32 available = (selector - 0xb < 5 ? (sint32)game_progress.bonus_coins : (sint32)game_progress.remote_count);
        uint32 required = settings.required;
        if (available >= (sint32)required)
        {
            if (unlock_delay == 0)
                unlock_delay = (uint8)0x69;
            sint32 random = (sint32)game_random.Next();
            uint32 delay = unlock_delay;
            sint32 divisor = (sint32)((delay >> 3) + 1);
            uint32 bound = 3;
            if (random % divisor == 0)
            {
                selector = level;
                bound = ((uint8)LevelIconNumber(selector)) - 1;
                first_tex = (uint8)bound;
            }
            else
                first_tex = (uint8)0;
            last_tex = (uint8)bound;
            delay = unlock_delay - 1;
            unlock_delay = (uint8)delay;
            if ((delay & 0xff) == 0)
            {
                unlocked = (uint8)1;
                mode = 0;
                selector = level;
                uint32 last = (LevelIconNumber(selector))-1;
                actor.tex_time = (sint16)last;
            }
        }
    }
    uint32 position = (uint16)actor.tex_time + 1;
    actor.tex_time = (sint16)position;
    uint32 minimum = first_tex;
    if ((sint32)(sint16)position < (sint32)minimum)
    {
        minimum = first_tex;
        actor.tex_time = (sint16)minimum;
    }
    sint32 current = actor.tex_time;
    uint32 maximum = last_tex;
    if ((sint32)maximum < current)
    {
        minimum = first_tex;
        actor.tex_time = (sint16)minimum;
        return minimum;
    }
    return 0;
}

uint32 LevelTvState::Activate(ObjectSlot &owner, const LevelTvSettings &settings)
{
    FUNCTION_MARKER(0x80066d68, "SLUS_008.06");
    if (mode == 0)
    {
        ObjectSlot *player = game_progress.level_bindings.player;
        ObjectSlot *button = button_object;
        ObjectSlot::Checked(player);
        if (button != 0)
        {
            const ObjectPose &button_pose = button->state.render.pose;
            uint32 x = (uint32)button_pose.pos.xyz.x;
            uint32 z = (uint32)button_pose.pos.xyz.z;
            uint32 y = (uint32)button_pose.pos.xyz.y;
            game_progress.effect_pool.SpawnWhackBurst(x, y, z + 0x40);
        }
        owner.state.render.PlaySpatialSound(0x802, 0xffffff9c, 127, 1500);
        mode = 1;
        player = game_progress.level_bindings.player;
        uint32 flags = ObjectSlot::Checked(player).state.behavior.player.flags;
        ObjectSlot::Checked(player).state.behavior.player.flags = flags | 0x2000000;
        player_lifecycle.objects.sequence_tv = &owner;
        owner.state.render.pose.SaveLevelTvPosition();
        game_progress.checkpoint_variant = (uint32)settings.variant;
    }
    uint32 result = game_progress.main_flags & 0x40000;
    if (result != 0)
        return result;
    if (unlocked != 0)
        return 1;
    unlocked = (uint8)1;
    first_tex = (uint8)0;
    last_tex = (uint8)3;
    mode = 0;
    return 3;
}
