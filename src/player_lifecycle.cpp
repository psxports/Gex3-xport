#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "costume_state.h"

G3PlayerLifecycle player_lifecycle = { G3PlayerLifecycle::default_object, 0x80099eb0, {{0}, {0}}, {{0, 0}, true, 0, 0}, {0, 0, 0} };

uint32 G3PlayerLifecycle::InitializeForLevel(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800751b4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 object = this->object_address;
    uint32 state = r_u32(object + 0x24);
    this->PlaceAtLevelStart(object);
    this->ResetMotion(object, state);
    this->ResetControls(state);
    this->InitializeModel(object, state, frame);
    return this->FinishInitialization(object, frame);
}

uint32 G3PlayerLifecycle::ResetControls(uint32 state)
{
    FUNCTION_MARKER(0x80074b6c, "SLUS_008.06");
    G3FillMemory80086094(state + 0x13c, 0, 44);
    uint32 game = game_progress.game_root_address;
    w_u32(state + 0x13c, 0);
    uint32 level = r_u32(game + 0x48);
    uint32 value = level_resources.Header(level).start_heading;
    w_u16(state + 0xc6, value);
    level = r_u32(game + 0x48);
    value = level_resources.Header(level).start_heading;
    w_u16(state + 0xc8, value);
    return value;
}

uint32 G3PlayerLifecycle::PlaceAtLevelStart(uint32 object)
{
    FUNCTION_MARKER(0x80074e08, "SLUS_008.06");
    uint32 saved_position = game_progress.HasSavedPosition();
    uint32 game = game_progress.game_root_address;
    if (saved_position != 0)
    {
        uint32 value = game_progress.saved_position[0];
        w_u16(object + 0x58, value);
        value = game_progress.saved_position[1];
        w_u16(object + 0x5a, value);
        value = game_progress.saved_position[2];
        w_u16(object + 0x5c, value);
        uint32 level = r_u32(game + 0x48);
        value = game_progress.saved_position[3];
        level_resources.Header(level).start_heading = (uint16)value;
    }
    else
    {
        uint32 flags = game_progress.main_flags;
        if ((flags & 0x8000) != 0)
        {
            uint32 value = (uint16)game_progress.script_level_values[4];
            w_u16(object + 0x58, value);
            value = (uint16)(game_progress.script_level_values[4] >> 16);
            w_u16(object + 0x5a, value);
            value = (uint16)game_progress.script_level_values[5];
            w_u16(object + 0x5c, value);
            uint32 level = r_u32(game + 0x48);
            level_resources.Header(level).minimum_height = -65536;
        }
        else
        {
            uint32 level = r_u32(game + 0x48);
            uint32 value = level_resources.Header(level).start_position[0];
            w_u16(object + 0x58, value);
            level = r_u32(game + 0x48);
            value = level_resources.Header(level).start_position[1];
            w_u16(object + 0x5a, value);
            level = r_u32(game + 0x48);
            value = level_resources.Header(level).start_position[2];
            w_u16(object + 0x5c, value);
        }
    }
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    uint32 z = r_u16(object + 0x5c);
    w_u16(object + 0x70, x);
    w_u16(object + 0x72, y);
    w_u16(object + 0x74, z);
    return x;
}

uint32 G3PlayerLifecycle::ResetMotion(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x80074bd0, "SLUS_008.06");
    uint32 mode = r_u32(object + 0x128);
    uint32 flags = r_u32(object + 0x10);
    w_u32(object + 0x128, mode & 0x04000080);
    uint32 properties = r_u32(object + 0x14);
    w_u32(object + 0x10, flags & 0x18320487);
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    uint32 z = r_u16(object + 0x5c);
    w_u32(object + 0x14, properties & 0x40);
    flags = r_u32(object + 0x10);
    w_u16(object + 0xde, y);
    uint32 game = game_progress.game_root_address;
    w_u32(object + 0x134, 0);
    w_u32(object + 0x20, 0);
    w_u32(object + 0x30, 0);
    w_u16(object + 0x60, 0);
    w_u16(object + 0x62, 0);
    w_u16(object + 0xdc, x);
    w_u16(object + 0xe0, z);
    properties = r_u32(object + 0x14);
    flags = (flags & 0xffbff6ff) | 0x480;
    w_u32(object + 0x10, flags);
    w_u32(object + 0x14, properties | 0x48);
    w_u32(object + 0x10, flags | 0x20000);
    properties = r_u32(object + 0x14);
    w_u32(object + 0x14, properties | 0x08000000);
    uint32 level = r_u32(game + 0x48);
    uint32 rotation = level_resources.Header(level).start_heading;
    w_u16(object + 0x6c, 4096);
    w_u16(object + 0x6a, 4096);
    w_u16(object + 0x68, 4096);
    G3ObjectLinks *links = object_pool.Links(object);
    if (links != 0)
        links->previous = 0;
    else
        w_u32(object + 12, 0);
    w_u16(object + 0x64, rotation);
    if (links != 0)
        links->next = 0;
    else
        w_u32(object + 8, 0);
    if (links != 0)
    {
        links->category.previous = 0;
        links->category.next = 0;
        links->category_bound = true;
    }
    else
    {
        w_u32(object, 0);
        w_u32(object + 4, 0);
    }
    w_u32(object + 0x104, 0);
    w_u32(object + 0x108, 0);
    w_u32(object + 0x10c, 0);
    w_u32(object + 0x118, 0);
    w_u16(object + 0x6e, 0);
    w_u16(object + 0x5e, 0);
    w_u16(object + 0xa2, 0);
    w_u16(object + 0x9e, 0);
    w_u32(object + 0x150, 0);
    w_u32(object + 0x154, 2);
    uint32 index = (uint32)(sint32)r_s16(state + 0x20);
    uint32 table = r_u32(state + 0x2c);
    uint32 value = (uint32)(sint32)r_s16(table + (index << 1) - 2);
    w_u32(object + 0x11c, value);
    w_u32(object + 0x120, value);
    value = (uint32)(sint32)r_s16(state + 8);
    w_u32(object + 0xec, 0x8007801c);
    w_u16(object + 0x8e, 0);
    w_u16(object + 0xa0, 0);
    w_u32(object + 0xf0, 0x8006c110);
    w_u32(object + 0x124, value);
    value = r_u32(state);
    uint32 descriptor = r_u32(object + 0x1c);
    w_u32(object + 0xa4, value);
    uint32 chain = level_resources.Resource(descriptor)->models;
    uint32 model = r_u32(chain);
    level_resources.Model(model).radius = 480;
    descriptor = r_u32(object + 0x1c);
    chain = level_resources.Resource(descriptor)->models;
    model = r_u32(chain);
    {
        uint32 destination = model + 0x20;
        uint32 word = model_defaults.center[0] | ((uint32)model_defaults.center[1] << 16);
        uint32 tail = (uint32)(sint16)model_defaults.center[2];
        uint32 high_address = destination + 3;
        uint32 high_byte = high_address & 3;
        uint32 preserve = high_byte == 3 ? 0 : uint32(0xffffffff) << ((high_byte + 1) << 3);
        uint32 previous = r_u32(high_address & ~uint32(3));
        w_u32(high_address & ~uint32(3), (previous & preserve) | (word >> ((3 - high_byte) << 3)));
        uint32 low_byte = destination & 3;
        preserve = low_byte == 0 ? 0 : uint32(0xffffffff) >> ((4 - low_byte) << 3);
        previous = r_u32(destination & ~uint32(3));
        w_u32(destination & ~uint32(3), (previous & preserve) | (word << (low_byte << 3)));
        w_u16(destination + 4, tail);
    }
    descriptor = r_u32(object + 0x1c);
    chain = level_resources.Resource(descriptor)->models;
    model = r_u32(chain);
    value = model_defaults.half_extent[0];
    level_resources.Model(model).half_extent[0] = (uint16)value;
    descriptor = r_u32(object + 0x1c);
    chain = level_resources.Resource(descriptor)->models;
    model = r_u32(chain);
    value = model_defaults.half_extent[1];
    level_resources.Model(model).half_extent[1] = (uint16)value;
    descriptor = r_u32(object + 0x1c);
    chain = level_resources.Resource(descriptor)->models;
    model = r_u32(chain);
    value = model_defaults.half_extent[2];
    level_resources.Model(model).half_extent[2] = (uint16)value;
    value = model_defaults.half_extent[0];
    w_u16(object + 0xc8, value);
    value = model_defaults.half_extent[1];
    w_u16(object + 0xca, value);
    value = model_defaults.half_extent[2];
    w_u32(object + 0xf8, 0);
    w_u16(object + 0xcc, value);
    return value;
}

uint32 G3PlayerLifecycle::FinishInitialization(uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074f28, "SLUS_008.06");
    AllocateObjectAnimation(object);
    G3FindLevelResourceByNativeName((const uint8 *)"intro___");
    return G3Function80043E70(object, 0);
}

uint32 G3PlayerLifecycle::InitializeModel(uint32 object, uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074f64, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = (uint32)(sint32)r_s16(state + 0x20);
    uint32 table = r_u32(state + 0x34);
    sint32 start = r_s16(state + 0x22);
    uint32 value = r_u16(table + (index << 1) - 2);
    sint32 finish = r_s16(state + 0x24);
    w_u16(state + 0xe4, value);
    sint32 divisor = r_s16(state + 0xe4);
    sint32 difference = finish - start;
    uint32 interval = divisor != 0 ? (uint32)(difference / divisor) : (difference < 0 ? uint32(1) : uint32(0xffffffff));
    sint32 short_interval = (sint16)(interval & 0xffff);
    uint32 phase = short_interval != 0 ? (uint32)(start / short_interval) : (start < 0 ? uint32(1) : uint32(0xffffffff));
    index = (uint32)(sint32)r_s16(state + 0x20);
    table = r_u32(state + 0x84);
    value = r_u16(table + (index << 1) - 2);
    uint32 controls = r_u32(state);
    w_u16(state + 0xe8, interval);
    w_u16(state + 0xea, value);
    w_u16(state + 0xe6, phase);
    w_u16(controls + 8, 0);
    controls = r_u32(state);
    w_u16(controls + 0x10, 0);
    controls = r_u32(state);
    w_u16(controls, 0);
    controls = r_u32(state);
    w_u16(controls + 2, 0);
    w_u16(state + 0xce, 145);
    w_u32(state + 0x124, 0);
    w_u32(state + 0x174, 0);
    w_u16(state + 0x178, 0);
    w_u32(state + 0x17c, 0);
    w_u32(state + 0x1fc, 0);
    w_u32(state + 0x230, 0);
    w_u16(state + 0xe2, 0);
    w_u16(state + 0xbc, 0);
    w_u16(state + 0x188, 4096);
    w_u32(state + 0x1b8, 0);
    w_u32(state + 0x1e8, 0);
    uint32 game = game_progress.game_root_address;
    w_u32(state + 0x1bc, 0);
    w_u32(state + 0x214, 0);
    w_u32(state + 0x220, 0);
    w_u32(state + 0x224, 0);
    w_u16(state + 0x256, 0);
    w_u16(state + 0x258, 0);
    w_u16(state + 0x254, 4096);
    w_u16(state + 0x25e, 0);
    w_u16(state + 0x260, 0);
    w_u16(state + 0x120, 0);
    w_u16(state + 0x264, 0);
    w_u16(state + 0x266, 0);
    w_u16(state + 0x268, 0);
    uint32 level = r_u32(game + 0x48);
    value = (uint32)level_resources.Header(level).minimum_height;
    w_u16(state + 0x9c, 0);
    w_u16(state + 0x9e, 0);
    w_u16(state + 0xa0, 0);
    w_u32(state + 0x1a8, 0);
    w_u32(state + 0x19c, 0);
    w_u32(state + 0x1a4, 0);
    w_u32(state + 0x198, 0);
    w_u32(state + 0x1ec, value);
    uint32 descriptor = r_u32(object + 0x1c);
    uint32 chain = level_resources.Resource(descriptor)->models;
    uint32 owner = player_lifecycle.contact_workspace_address;
    uint32 model = r_u32(chain);
    w_u32(state + 0x1ac, model);
    w_u32(state + 0x1a0, model);
    w_u32(owner + 0x10, 0);
    w_u32(owner + 12, 0);
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags & 0xffffffea;
    sint32 current = r_s16(state + 0x18);
    sint32 previous = (sint32)(sint16)game_progress.health_maximum;
    uint32 current_bits = r_u16(state + 0x18);
    uint32 previous_bits = game_progress.health_maximum;
    value = current < previous ? previous_bits : current_bits;
    game_progress.health_maximum = (uint16)(value);
    game_progress.health_current = (uint16)(value);
    game_progress.level_item_count = 0;
    value = (uint32)(sint32)r_s16(state + 4);
    uint32 lives = game_progress.lives;
    w_u32(game + 0x67b8, value);
    if (lives == 0)
    {
        value = (uint32)(sint32)r_s16(state + 0x1a);
        game_progress.lives = value;
    }
    uint32 name = state + 0x48;
    if (name != 0)
    {
        uint32 resource = G3FindLevelResourceByName(name);
        if (resource != 0)
        {
            uint32 target = level_resources.Resource(resource)->handler;
            if (target != 0)
            {
                game = game_progress.game_root_address;
                G3DispatchStateEvent(target, 0, game, 1, 0, frame);
            }
        }
    }
    uint32 initialized = costume_state.model_parts_initialized;
    if (initialized == 0)
    {
        costume_state.model_parts_initialized = 1;
        costume_state.DiscoverModelParts(frame);
        costume_state.DetachModelParts();
    }
    return costume_state.BindModelParts();
}

uint32 G3PlayerLifecycle::ResetForLevel(uint32 object, const G3LevelHeader &level_header, uint32 game)
{
    FUNCTION_MARKER(0x80075218, "SLUS_008.06");
    uint32 state = r_u32(object + 0x24);
    this->MoveToLevelStart(object, level_header, game);
    this->ResetMotion(object, state);
    return this->ResetControls(state);
}

uint32 G3PlayerLifecycle::GetPreviousContactNormal(uint8 *output)
{
    FUNCTION_MARKER(0x800715bc, "SLUS_008.06");
    uint32 state = contact_workspace_address;
    if (r_u32(state + 0x10) == 0)
    {
        WriteLe16(output, (uint16)(0));
        WriteLe16(output + 2, (uint16)(0));
        WriteLe16(output + 4, (uint16)(0x1000));
        return 1;
    }
    uint32 previous = r_u32(state + 0x14);
    uint32 current = r_u32(state + 0x1c);
    if (previous == current)
    {
        sint32 previous_z = r_s16(state + 0x18);
        sint32 current_z = r_s16(state + 0x20);
        if (previous_z == current_z)
            return 0;
    }
    uint32 value = r_u16(state + 0x1c);
    WriteLe16(output, (uint16)(value));
    value = r_u16(state + 0x1e);
    WriteLe16(output + 2, (uint16)(value));
    value = r_u16(state + 0x20);
    WriteLe16(output + 4, (uint16)(value));
    return 1;
}

uint32 G3PlayerLifecycle::LinkObject(uint32 linked_object)
{
    FUNCTION_MARKER(0x8006f50c, "SLUS_008.06");
    uint32 player = this->object_address;
    uint32 result = r_u32(player + 0x150);
    uint32 state = r_u32(player + 0x24);
    if (result != 0)
        return result;
    uint32 flags = r_u32(player + 0x154);
    if ((flags & 0x76400000) != 0)
        return 0x80000000;
    w_u32(player + 0x154, 0x80000000);
    w_u16(player + 0x6e, 49);
    w_u16(player + 0x5e, 0);
    w_u16(state + 0xc4, 0);
    w_u32(state + 0x1fc, linked_object);
    return 49;
}

uint32 G3PlayerLifecycle::ApplyPendingDisplacement()
{
    FUNCTION_MARKER(0x8007767C, "SLUS_008.06");
    uint32 player = this->object_address;
    uint32 state = r_u32(player + 0x24);
    uint32 delta = state + 0x264;
    if (r_s16(delta) == 0 && r_s16(delta + 2) == 0 && r_s16(delta + 4) == 0)
        return 0;
    player = this->object_address;
    uint32 amount = r_u16(delta);
    uint32 position = r_u16(player + 0x58);
    w_u16(player + 0x58, position + amount);
    position = r_u16(player + 0x5a);
    amount = r_u16(delta + 2);
    w_u16(player + 0x5a, position + amount);
    position = r_u16(player + 0x5c);
    amount = r_u16(delta + 4);
    uint32 result = position + amount;
    w_u16(player + 0x5c, result);
    uint32 linked = r_u32(state + 0x1fc);
    if (linked != 0)
    {
        position = r_u16(linked + 0x58);
        amount = r_u16(delta);
        w_u16(linked + 0x58, position + amount);
        linked = r_u32(state + 0x1fc);
        amount = r_u16(delta + 2);
        position = r_u16(linked + 0x5a);
        w_u16(linked + 0x5a, position + amount);
        linked = r_u32(state + 0x1fc);
        amount = r_u16(delta + 4);
        position = r_u16(linked + 0x5c);
        result = position + amount;
        w_u16(linked + 0x5c, result);
    }
    w_u16(state + 0x264, 0);
    w_u16(state + 0x266, 0);
    w_u16(state + 0x268, 0);
    return result;
}

void G3PlayerLifecycle::ProcessPendingMovementAndSequence(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007776C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    this->ApplyPendingDisplacement();
    uint32 player = this->object_address;
    uint32 sequence = r_u32(player + 0xf4);
    if (sequence != 0)
    {
        script_suspension.RunObjectScript(player, sequence, frame);
        player = this->object_address;
        w_u32(player + 0xf4, 0);
    }
}

uint32 G3PlayerLifecycle::SetPendingDisplacement(uint32 vector)
{
    FUNCTION_MARKER(0x80077648, "SLUS_008.06");
    uint32 object = this->object_address;
    uint32 state = r_u32(object + 0x24);
    uint32 value = r_u16(vector);
    w_u16(state + 0x264, value);
    value = r_u16(vector + 2);
    w_u16(state + 0x266, value);
    value = r_u16(vector + 4);
    w_u16(state + 0x268, value);
    return value;
}

uint32 G3PlayerLifecycle::LatchEventPayload(uint32 state, uint32 payload, uint32 flag)
{
    FUNCTION_MARKER(0x8006f358, "SLUS_008.06");
    uint32 storage = 0;
    uint32 result = 0;
    if (flag == 2)
    {
        result = 3;
        storage = state + 0x20c;
    }
    else if (flag == 4)
    {
        result = 3;
        storage = state + 0x210;
    }
    else if (flag == 8)
        result = 1;
    else if (flag == 1)
    {
        result = 1;
        uint32 object = this->object_address;
        if (G3Function800786F0(object) != 0)
        {
            result = 3;
            storage = state + 0x208;
        }
    }
    if (result == 0)
        return 0;
    uint32 flags = r_u32(state + 0x204);
    if ((flags & flag) != 0)
        return result;
    if (storage != 0)
        w_u32(storage, payload);
    flags = r_u32(state + 0x204);
    w_u32(state + 0x204, flags | flag);
    return 3;
}

static uint32 HandlePlayerCommand(uint32 object, uint32 game, uint32 packet, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80074380, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 linked = r_u32(packet + 0x14);
    if (linked != 0 && r_s16(linked + 6) == 1)
    {
        uint32 descriptor = r_u32(linked + 0xc);
        if (r_u8(descriptor + 4) == 9)
            return 9;
    }
    uint32 result = r_u32(object + 0x134) & 0x20;
    if (result != 0)
        return result;
    uint32 command = (uint32)r_s16(packet + 0x10);
    if (command >= 10)
        return 0x80010000;
    switch (command)
    {
    case 0:
        return G3Function80074044(object, game, frame);
    case 3:
        return G3Function800740BC(object, game, 0x14, frame);
    case 4:
        return G3Function80074194(object, game, 0x14, frame);
    case 7:
        return G3Function8007429C(object, game, frame);
    case 8:
        return G3Function8007408C(object, game, frame);
    case 9:
        return G3Function80074068(object, game, frame);
    default:
        return 0x8007445c;
    }
}

static uint32 ApplyPlayerDisplacement(uint32 object, uint32 game, const uint8 *delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800777c0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 result = r_u32(object + 0x154);
    uint32 state = r_u32(object + 0x24);
    if (result == 0x2000000)
        return result;
    if (ReadLe16(delta) == 0 && ReadLe16(delta + 2) == 0 && ReadLe16(delta + 4) == 0)
        return 0;
    uint32 angle = r_u16(state + 0xc6);
    uint32 change = ReadLe16(delta + 6);
    angle += change;
    w_u16(state + 0xc6, angle);
    w_u16(state + 0xc8, angle);
    for (uint32 coordinate = 0; coordinate < 3; ++coordinate)
    {
        uint32 position = r_u16(object + 0x58 + (coordinate << 1));
        change = ReadLe16(delta + (coordinate << 1));
        w_u16(object + 0x58 + (coordinate << 1), position + change);
    }
    result = G3Function8005F3A8(object, delta);
    G3Function8005F47C(object, delta, result);
    uint32 linked = r_u32(state + 0x1fc);
    if (linked != 0)
    {
        uint32 position = r_u16(linked + 0x58);
        change = ReadLe16(delta);
        w_u16(linked + 0x58, position + change);
        linked = r_u32(state + 0x1fc);
        change = ReadLe16(delta + 2);
        position = r_u16(linked + 0x5a);
        w_u16(linked + 0x5a, position + change);
        linked = r_u32(state + 0x1fc);
        change = ReadLe16(delta + 4);
        position = r_u16(linked + 0x5c);
        w_u16(linked + 0x5c, position + change);
        linked = r_u32(state + 0x1fc);
        result = G3Function8005F3A8(linked, delta);
        linked = r_u32(state + 0x1fc);
        G3Function8005F47C(linked, delta, result);
    }
    uint32 camera = r_u32(game + 0x4c);
    G3Function8004D8A0(camera, 0);
    if (r_u32(object + 0x150) == 6)
    {
        uint32 current_game = game_progress.game_root_address;
        camera = r_u32(current_game + 0x4c);
        G3Function80051FE4(camera, frame);
    }
    uint32 position_xy_source = object + 0x58;
    uint32 position_xy_high_lane = (position_xy_source + 3) & 3;
    uint32 position_xy_low_lane = position_xy_source & 3;
    uint32 position_xy_high = r_masked_u32((position_xy_source + 3) & 0xfffffffc, (1 << (position_xy_high_lane + 1)) - 1);
    uint32 position_xy_low = r_masked_u32(position_xy_source & 0xfffffffc, (0xf << position_xy_low_lane) & 0xf);
    uint32 position_xy = position_xy_high << ((3 - position_xy_high_lane) * 8);
    if (position_xy_low_lane == 0)
        position_xy = position_xy_low;
    else
        position_xy = (position_xy & (0xffffffff << ((4 - position_xy_low_lane) * 8))) | (position_xy_low >> (position_xy_low_lane * 8));
    uint32 position_z = (uint32)(sint32)r_s16(object + 0x5c);
    uint32 position_xy_destination = object + 0x70;
    uint32 position_xy_store_high_lane = (position_xy_destination + 3) & 3;
    uint32 position_xy_store_low_lane = position_xy_destination & 3;
    w_masked_u32((position_xy_destination + 3) & 0xfffffffc, position_xy >> ((3 - position_xy_store_high_lane) * 8), (1 << (position_xy_store_high_lane + 1)) - 1);
    w_masked_u32(position_xy_destination & 0xfffffffc, position_xy << (position_xy_store_low_lane * 8), (0xf << position_xy_store_low_lane) & 0xf);
    w_u16(object + 0x74, position_z);
    uint32 rotation_xy_source = object + 0x60;
    uint32 rotation_xy_high_lane = (rotation_xy_source + 3) & 3;
    uint32 rotation_xy_low_lane = rotation_xy_source & 3;
    uint32 rotation_xy_high = r_masked_u32((rotation_xy_source + 3) & 0xfffffffc, (1 << (rotation_xy_high_lane + 1)) - 1);
    uint32 rotation_xy_low = r_masked_u32(rotation_xy_source & 0xfffffffc, (0xf << rotation_xy_low_lane) & 0xf);
    uint32 rotation_xy = rotation_xy_high << ((3 - rotation_xy_high_lane) * 8);
    if (rotation_xy_low_lane == 0)
        rotation_xy = rotation_xy_low;
    else
        rotation_xy = (rotation_xy & (0xffffffff << ((4 - rotation_xy_low_lane) * 8))) | (rotation_xy_low >> (rotation_xy_low_lane * 8));
    uint32 rotation_z_source = object + 0x64;
    uint32 rotation_z_high_lane = (rotation_z_source + 3) & 3;
    uint32 rotation_z_low_lane = rotation_z_source & 3;
    uint32 rotation_z_high = r_masked_u32((rotation_z_source + 3) & 0xfffffffc, (1 << (rotation_z_high_lane + 1)) - 1);
    uint32 rotation_z_low = r_masked_u32(rotation_z_source & 0xfffffffc, (0xf << rotation_z_low_lane) & 0xf);
    uint32 rotation_z = rotation_z_high << ((3 - rotation_z_high_lane) * 8);
    if (rotation_z_low_lane == 0)
        rotation_z = rotation_z_low;
    else
        rotation_z = (rotation_z & (0xffffffff << ((4 - rotation_z_low_lane) * 8))) | (rotation_z_low >> (rotation_z_low_lane * 8));
    uint32 rotation_xy_destination = object + 0x78;
    uint32 rotation_xy_store_high_lane = (rotation_xy_destination + 3) & 3;
    uint32 rotation_xy_store_low_lane = rotation_xy_destination & 3;
    w_masked_u32((rotation_xy_destination + 3) & 0xfffffffc, rotation_xy >> ((3 - rotation_xy_store_high_lane) * 8), (1 << (rotation_xy_store_high_lane + 1)) - 1);
    w_masked_u32(rotation_xy_destination & 0xfffffffc, rotation_xy << (rotation_xy_store_low_lane * 8), (0xf << rotation_xy_store_low_lane) & 0xf);
    uint32 rotation_z_destination = object + 0x7c;
    uint32 rotation_z_store_high_lane = (rotation_z_destination + 3) & 3;
    uint32 rotation_z_store_low_lane = rotation_z_destination & 3;
    w_masked_u32((rotation_z_destination + 3) & 0xfffffffc, rotation_z >> ((3 - rotation_z_store_high_lane) * 8), (1 << (rotation_z_store_high_lane + 1)) - 1);
    w_masked_u32(rotation_z_destination & 0xfffffffc, rotation_z << (rotation_z_store_low_lane * 8), (0xf << rotation_z_store_low_lane) & 0xf);
    result = r_u16(object + 0x68);
    uint32 scale_y = r_u16(object + 0x6a);
    uint32 scale_z = r_u16(object + 0x6c);
    uint32 x = r_u16(object + 0x58);
    uint32 y = r_u16(object + 0x5a);
    uint32 z = r_u16(object + 0x5c);
    w_u16(object + 0x80, result);
    w_u16(object + 0x82, scale_y);
    w_u16(object + 0x84, scale_z);
    w_u16(object + 0xdc, x);
    w_u16(object + 0xde, y);
    w_u16(object + 0xe0, z);
    w_u32(state + 0x13c, 0);
    return result;
}

uint32 G3PlayerLifecycle::HandleContact(uint32 object, uint32 game, uint32 result_address, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006dfb8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 contact = r_u32(object + 0xb0);
    uint32 state = r_u32(object + 0x24);
    uint32 primitive = r_u32(contact + 8);
    uint32 face = r_u32(contact + 0xc);
    sint32 type = r_s16(contact + 4);
    sint32 shape = r_s16(contact + 6);
    uint32 other = r_u32(contact + 0x14);
    w_u32(result_address, 1);
    if (other != 0)
    {
        uint32 owner = r_u32(other + 0x1c);
        if (r_s32(owner + 0x30) < 0)
        {
            uint32 flags = r_u32(other + 0x10) | 0x80000000;
            w_u32(other + 0x10, flags);
            if ((flags & 0x4000000) == 0)
            {
                uint32 callback = r_u32(other + 0xec);
                if (callback != 0)
                    G3DispatchStateEvent(callback, other, game, 0x7da, object, frame);
            }
        }
    }
    if (type == 4 && shape == 3)
    {
        uint32 current_face = r_u32(contact + 0xc);
        uint32 flags = r_u16(current_face + 6);
        uint32 level = r_u32(game + 0x48);
        uint32 segments = r_u32(level + 0xf0);
        uint32 sequence = r_u32(segments + ((flags & 0x1e0) >> 1) + 0xc);
        if (sequence != 0)
            script_suspension.RunObjectScript(object, sequence + 4, frame);
    }
    uint32 result = G3Function8006DD7C(object, game, frame);
    if (result == 0)
        return result;
    uint32 scratch = this->contact_workspace_address;
    G3Function800388C8(contact, (uint8 *)psx_addr(scratch + 0x14, 6), game, frame);
    result = r_u8(primitive + 4);
    if (result != 0)
        return result;
    scratch = this->contact_workspace_address;
    w_u32(scratch + 0xc, face);
    uint32 flags = r_u16(state + 0xce);
    uint32 state_flags = r_u32(state + 0xb8);
    flags |= 4;
    state_flags |= 4;
    w_u16(state + 0xce, flags);
    w_u32(state + 0xb8, state_flags);
    result = r_u32(object + 0x150);
    if (result == 0)
    {
        uint32 face_flags = r_u16(face + 6);
        result = face_flags & 1;
        if (result == 0)
        {
            uint32 current_game = game_progress.game_root_address;
            uint32 level = r_u32(current_game + 0x48);
            uint32 segments = r_u32(level + 0xf0);
            result = r_u32(segments + ((face_flags & 0x1e0) >> 1)) & 1;
            if (result != 0)
            {
                uint32 magnitude = (uint32)r_s16(state + 0x10);
                result = G3Function80073CE8(game, magnitude, face, frame);
            }
        }
    }
    w_u32(result_address, 0);
    return result;
}

static uint32 FollowMovingObject(uint32 game, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80076d3c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 result = r_u32(payload + 0x10) & 0x800000;
    if (result == 0)
        return result;
    uint32 controlled = r_u32(game + 0x50);
    uint32 state = r_u32(controlled + 0x24);
    uint16 original_position[3];
    uint16 differences[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        original_position[axis] = r_u16(controlled + 0x58 + axis * 2);
        uint32 previous = r_u16(controlled + 0x70 + axis * 2);
        differences[axis] = (uint16)(original_position[axis] - previous);
    }
    uint32 definition = r_u32(payload + 0x1c);
    uint32 matrix;
    uint32 translation;
    uint32 translation_stride;
    if (r_u32(definition + 0x10) == 0)
    {
        MATRIX orientation;
        WriteLe16((uint8 *)&orientation + 18, r_u16(frame + 0x22));
        BuildRotationMatrix((const uint8 *)psx_addr(payload + 0x60, 6), (uint8 *)&orientation);
        ApplyMatrixSV(&orientation, (SVECTOR *)psx_addr(state + 0x128, 8), (SVECTOR *)psx_addr(controlled + 0x58, 6));
        uint32 angle = (uint32)r_s16(payload + 0x64);
        G3Function80076CF8(angle);
        translation = payload + 0x58;
        translation_stride = 2;
    }
    else
    {
        uint32 index = (uint32)r_s16(state + 0x25c);
        matrix = r_u32(payload + 0x30);
        matrix += index << 5;
        ApplyMatrixSV((MATRIX *)psx_addr(matrix, 20), (SVECTOR *)psx_addr(state + 0x128, 8), (SVECTOR *)psx_addr(controlled + 0x58, 6));
        uint8 angles[8];
        G3MatrixToAngles((const uint8 *)psx_addr(matrix, 18), angles, 0x15);
        uint32 angle = (uint32)(sint32)(sint16)ReadLe16(angles + 4);
        G3Function80076CF8(angle);
        translation = matrix + 0x14;
        translation_stride = 4;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 offset = r_u16(translation + axis * translation_stride);
        uint32 position = r_u16(controlled + 0x58 + axis * 2);
        w_u16(controlled + 0x58 + axis * 2, position + offset + differences[axis]);
    }
    result = r_u32(state + 0x1fc);
    if (result == 0)
        return result;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 position = r_u16(controlled + 0x58 + axis * 2);
        w_u16(frame + 0x40 + axis * 2, position - original_position[axis]);
    }
    uint32 linked = r_u32(state + 0x1fc);
    result = r_u32(linked + 0xec);
    if (result != 0)
        return G3DispatchStateEvent(result, linked, game, 0x7e2, frame + 0x40, frame);
    return result;
}

static uint32 RecordPlayerContactTransform(uint32 game, uint32 object, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800770a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x68;
    uint32 contact = r_u32(object + 0xb0);
    uint32 player = r_u32(game + 0x50);
    uint32 owner = r_u32(contact + 0x14);
    if (owner != player)
        return 4;
    if (r_s16(contact + 6) != 4)
        return 4;
    uint32 state = r_u32(owner + 0x24);
    uint32 matrix = r_u32(object + 0x30);
    uint32 previous_index = r_u16(state + 0x25c);
    w_u16(state + 0x25c, 0);
    uint32 resource = r_u32(object + 0x1c);
    if (r_u32(resource + 0x10) != 0)
    {
        uint32 face = r_u32(contact + 8);
        uint32 index = G3Function80076F60(face, object);
        matrix += (uint32)((sint32)(index << 16) >> 11);
        w_u16(state + 0x25c, index);
    }
    bool update = true;
    if (r_s16(state + 0xbc) == 0)
    {
        uint32 flags = r_u32(state + 0xb8);
        if ((flags & 2) != 0 && r_u32(state + 0x1e8) == object && r_s16(state + 0x25c) == ((sint32)(previous_index << 16) >> 16) && (flags & 4) == 0)
            update = false;
    }
    if (update)
    {
        MATRIX inverse;
        G3Function800313E0((uint8 *)&inverse, (const uint8 *)psx_addr(matrix, 32), frame);
        uint32 flags = r_u32(state + 0xb8);
        bool incremental = (flags & 2) != 0 && r_u32(state + 0x1e8) == object && r_s16(state + 0x25c) == ((sint32)(previous_index << 16) >> 16) && (flags & 0x14) == 0;
        if (incremental)
        {
            uint32 first_source = state + 0x26e;
            uint32 first_high_lane = (first_source + 3) & 3;
            uint32 first_low_lane = first_source & 3;
            uint32 first_high = r_masked_u32((first_source + 3) & 0xfffffffc, (1 << (first_high_lane + 1)) - 1);
            uint32 first_low = r_masked_u32(first_source & 0xfffffffc, (0xf << first_low_lane) & 0xf);
            uint32 first = first_high << ((3 - first_high_lane) * 8);
            if (first_low_lane == 0)
                first = first_low;
            else
                first = (first & (0xffffffff << ((4 - first_low_lane) * 8))) | (first_low >> (first_low_lane * 8));
            uint32 second_source = state + 0x272;
            uint32 second_high_lane = (second_source + 3) & 3;
            uint32 second_low_lane = second_source & 3;
            uint32 second_high = r_masked_u32((second_source + 3) & 0xfffffffc, (1 << (second_high_lane + 1)) - 1);
            uint32 second_low = r_masked_u32(second_source & 0xfffffffc, (0xf << second_low_lane) & 0xf);
            uint32 second = second_high << ((3 - second_high_lane) * 8);
            if (second_low_lane == 0)
                second = second_low;
            else
                second = (second & (0xffffffff << ((4 - second_low_lane) * 8))) | (second_low >> (second_low_lane * 8));
            VECTOR displacement = RotatePackedVector((const uint8 *)&inverse, first, second);
            uint32 position = r_u16(state + 0x128);
            w_u16(state + 0x128, position + (uint16)displacement.vx);
            position = r_u16(state + 0x12a);
            w_u16(state + 0x12a, position + (uint16)displacement.vy);
        }
        uint32 contact_xy = r_u32(contact + 0x18);
        uint32 contact_z_pad = r_u32(contact + 0x1c);
        VECTOR local = RotatePackedVector((const uint8 *)&inverse, contact_xy, contact_z_pad);
        if (!incremental)
        {
            w_u16(state + 0x128, (uint16)inverse.t[0] + (uint16)local.vx);
            w_u16(state + 0x12a, (uint16)inverse.t[1] + (uint16)local.vy);
        }
        w_u16(state + 0x12c, (uint16)inverse.t[2] + (uint16)local.vz);
        uint32 angle = r_u16(state + 0xc6);
        w_u16(state + 0xca, angle);
        uint16 angles[4];
        G3MatrixToAngles((const uint8 *)psx_addr(matrix, 18), (uint8 *)angles, 0x15);
        angle = angles[2];
        w_u16(state + 0xcc, angle);
    }
    uint32 flags = r_u32(state + 0xb8);
    w_u32(state + 0xb8, flags | 1);
    uint32 result = r_u32(object + 0x10) | 0x800000;
    w_u32(object + 0x10, result);
    w_u32(state + 0x1e8, object);
    return result;
}

static void WritePlayerEventVector(uint32 object, uint32 output)
{
    FUNCTION_MARKER(0x8007de64, "SLUS_008.06");
    uint32 state = r_u32(object + 0x24);
    if (output == 0)
        return;
    if (r_u32(state + 0x230) != 0)
    {
        uint32 value = r_u16(state + 0x22a);
        w_u16(output + 2, 0);
        w_u16(output, value);
        value = r_u16(state + 0x1b6);
        w_u16(output + 4, value);
    }
    else
    {
        w_u16(output, 0);
        w_u16(output + 2, 0);
        w_u16(output + 4, 0);
    }
}

static uint32 ApplyPlayerThresholdCommand(uint32 object, uint32 game, uint32 state, uint32 command, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80080544, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 linked = r_u32(state + 0x1fc);
    if (linked != 0)
    {
        uint32 target = r_u32(linked + 0xec);
        if (target == 0)
            return target;
        return G3DispatchStateEvent(target, linked, game, 0x3f2, command, frame);
    }
    uint32 value = r_u16(command + 2);
    w_u16(state + 0x25a, value);
    value = r_u16(command + 6);
    w_u16(state + 0x256, value);
    uint32 current = r_u16(state + 0x258);
    uint32 increment = r_u16(command);
    uint32 next = current + increment;
    w_u16(state + 0x258, next);
    sint32 limit = r_s16(command + 2);
    uint32 raw_limit = r_u16(command + 2);
    if (limit < (sint16)next)
        w_u16(state + 0x258, raw_limit);
    sint32 clamped = r_s16(state + 0x258);
    sint32 threshold = r_s16(command + 4);
    if (threshold >= clamped)
        return 0;
    uint32 result = game_progress.main_flags & 0x40000;
    if (result == 0)
        return result;
    return G3Function80073630(object, game, frame);
}

void G3PlayerLifecycle::WriteContactPosition(uint32 object, uint32 output)
{
    FUNCTION_MARKER(0x800714e0, "SLUS_008.06");
    if (output == 0)
        return;
    w_u16(output + 6, 0x50);
    if (G3Function80071490(object) != 0)
    {
        uint16 normal[3];
        uint16 scaled[3];
        uint32 scratch = this->contact_workspace_address;
        normal[0] = r_u16(scratch + 0x14);
        normal[1] = r_u16(scratch + 0x16);
        normal[2] = r_u16(scratch + 0x18);
        uint32 length = (uint32)r_s16(output + 6);
        G3VectorScaleToLength((uint8 *)scaled, length, (const uint8 *)normal);
        uint32 offset = scaled[0];
        uint32 position = r_u16(object + 0x58);
        w_u16(output, offset + position);
        offset = scaled[1];
        position = r_u16(object + 0x5a);
        w_u16(output + 2, offset + position);
        offset = scaled[2];
        position = r_u16(object + 0x5c);
        w_u16(output + 4, offset + position);
    }
    else
    {
        uint32 source = object + 0x58;
        uint32 high_address = source + 3;
        uint32 high_lane = high_address & 3;
        uint32 low_lane = source & 3;
        uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_lane + 1)) - 1);
        uint32 low = r_masked_u32(source & 0xfffffffc, (0xf << low_lane) & 0xf);
        uint32 word = high << ((3 - high_lane) * 8);
        if (low_lane == 0)
            word = low;
        else
            word = (word & (0xffffffff << ((4 - low_lane) * 8))) | (low >> (low_lane * 8));
        uint32 z = (uint32)r_s16(object + 0x5c);
        high_address = output + 3;
        high_lane = high_address & 3;
        low_lane = output & 3;
        w_masked_u32(high_address & 0xfffffffc, word >> ((3 - high_lane) * 8), (1 << (high_lane + 1)) - 1);
        w_masked_u32(output & 0xfffffffc, word << (low_lane * 8), (0xf << low_lane) & 0xf);
        w_u16(output + 4, z);
        z = r_u16(output + 4);
        w_u16(output + 4, z + 0x80);
    }
}

static uint32 ResolvePlayerCameraPosition(uint32 object, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800788cc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    sint32 mode = r_s32(object + 0x154);
    uint32 data = r_u32(object + 0x24);
    uint32 handled = 0;
    if (mode < 0)
    {
        uint32 linked = r_u32(data + 0x1fc);
        if (linked != 0)
        {
            uint32 target = r_u32(linked + 0xec);
            if (target != 0)
            {
                uint32 game = game_progress.game_root_address;
                handled = G3DispatchStateEvent(target, linked, game, 0x7ed, payload, frame) != 0;
            }
        }
    }
    if (handled != 0)
        return 0x8000;
    uint16 *position = game_progress.camera_tracking.position;
    mode = r_s32(object + 0x154);
    if (mode == 0x8000)
    {
        uint32 matrix = r_u32(object + 0x30);
        position[0] = r_u16(matrix + 0x34);
        position[1] = r_u16(matrix + 0x38);
        position[2] = (uint16)(r_u16(matrix + 0x3c) - 0x72);
    }
    else
        game_progress.camera_tracking.CopyObjectPosition(object, 0);
    uint32 result = position[2] + 0x100;
    position[2] = (uint16)result;
    return result;
}

uint32 G3PlayerLifecycle::HandleEvent(uint32 object, uint32 game, uint32 message, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8007801c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 controlled = this->object_address;
    uint32 state = r_u32(controlled + 0x24);
    switch (message)
    {
    case 2:
        G3Function800779B0(game, frame);
        return 3;
    case 3:
        G3Function8006E1B0(object, game, frame);
        return 3;
    case 6:
        return 3;
    case 8:
    {
        uint32 linked = r_u32(state + 0x1fc);
        if (linked == 0)
            HandlePlayerCommand(object, game, payload, frame);
        else
        {
            uint32 target = r_u32(linked + 0xec);
            if (target != 0)
                G3DispatchStateEvent(target, linked, game, 8, payload, frame);
        }
        return 3;
    }
    case 13:
        ApplyPlayerDisplacement(object, game, (const uint8 *)psx_addr(payload, 8), frame);
        return 3;
    case 14:
        this->HandleContact(object, game, payload, frame);
        return 3;
    case 1001:
        this->LinkObject(object);
        return 3;
    case 1002:
        FollowMovingObject(game, payload, frame);
        return 3;
    case 1003:
        RecordPlayerContactTransform(game, payload, frame);
        return 3;
    case 1004:
        return this->LatchEventPayload(state, payload, 1);
    case 1005:
        return this->LatchEventPayload(state, payload, 2);
    case 1006:
        return this->LatchEventPayload(state, payload, 4);
    case 1007:
        return this->LatchEventPayload(state, payload, 8);
    case 1008:
    {
        uint32 value = r_u16(state + 0x9c);
        uint32 change = r_u16(payload);
        w_u16(state + 0x9c, value + change);
        value = r_u16(state + 0x9e);
        change = r_u16(payload + 2);
        w_u16(state + 0x9e, value + change);
        value = r_u16(state + 0xa0);
        change = r_u16(payload + 4);
        w_u16(state + 0xa0, value + change);
        return 3;
    }
    case 1009:
        WritePlayerEventVector(object, payload);
        return 3;
    case 1010:
        ApplyPlayerThresholdCommand(object, game, state, payload, frame);
        return 3;
    case 1011:
    {
        uint32 value = r_u16(payload);
        w_u16(state + 0x254, value);
        return 3;
    }
    case 2018:
    {
        uint16 delta[4];
        delta[0] = r_u16(payload);
        delta[1] = r_u16(payload + 2);
        delta[2] = r_u16(payload + 4);
        delta[3] = 0;
        ApplyPlayerDisplacement(controlled, game, (const uint8 *)delta, frame);
        return 3;
    }
    case 2019:
        this->SetPendingDisplacement(payload);
        return 3;
    case 2024:
        this->WriteContactPosition(object, payload);
        return 3;
    case 2029:
        ResolvePlayerCameraPosition(object, payload, frame);
        return 3;
    default:
        return 0;
    }
}

uint32 G3PlayerLifecycle::MoveToLevelStart(uint32 object, const G3LevelHeader &level_header, uint32 game)
{
    FUNCTION_MARKER(0x8007835c, "SLUS_008.06");
    w_u32(object + 0x154, 2);
    w_u16(object + 0x6e, 8);
    uint32 mode = r_u32(object + 0x128);
    uint32 flags = r_u32(object + 0x10);
    uint32 state = r_u32(object + 0x24);
    w_u32(object + 0x134, 0);
    w_u32(object + 0x150, 0);
    w_u16(object + 0x5e, 0);
    w_u16(object + 0x8e, 0);
    w_u32(object + 0x10c, 0);
    w_u32(object + 0x128, mode & 0x04000080);
    uint32 properties = r_u32(object + 0x14);
    w_u32(object + 0x10, flags & 0x18320487);
    uint32 related = player_lifecycle.contact_workspace_address;
    w_u32(object + 0x14, properties & 0x40);
    w_u32(related + 0xc, 0);
    uint8 displacement[6];
    uint32 target = level_header.start_position[0];
    uint32 current = r_u16(object + 0x58);
    WriteLe16(displacement, target - current);
    target = level_header.start_position[1];
    current = r_u16(object + 0x5a);
    WriteLe16(displacement + 2, target - current);
    target = level_header.start_position[2];
    current = r_u16(object + 0x5c);
    WriteLe16(displacement + 4, target - current);
    uint32 result = G3Function8005F3A8(object, displacement);
    G3Function8005F47C(object, displacement, result);
    flags = game_progress.game_flags;
    game_progress.game_mode = (uint16)(0);
    game_progress.game_flags = flags & 0xffffffee;
    target = level_header.start_position[0];
    w_u16(object + 0x58, target);
    target = level_header.start_position[1];
    w_u16(object + 0x5a, target);
    target = level_header.start_position[2];
    w_u16(object + 0x5c, target);
    target = level_header.start_position[0];
    w_u16(object + 0x70, target);
    target = level_header.start_position[1];
    w_u16(object + 0x72, target);
    target = level_header.start_position[2];
    w_u16(object + 0x74, target);
    target = level_header.start_position[0];
    w_u16(object + 0xdc, target);
    target = level_header.start_position[1];
    w_u16(object + 0xde, target);
    target = level_header.start_position[2];
    w_u16(object + 0x6c, 4096);
    w_u16(object + 0x6a, 4096);
    w_u16(object + 0x68, 4096);
    w_u16(object + 0x60, 0);
    w_u16(object + 0x62, 0);
    w_u16(object + 0xe0, target);
    uint32 level = r_u32(game + 0x48);
    uint32 current_game = game_progress.game_root_address;
    uint32 angle = level_resources.Header(level).start_heading;
    w_u16(object + 0x64, angle);
    level = r_u32(current_game + 0x48);
    angle = level_resources.Header(level).start_heading;
    w_u16(state + 0xc6, angle);
    w_u32(state + 0x1e8, 0);
    w_u32(state + 0x214, 0);
    w_u32(state + 0x220, 0);
    w_u32(state + 0x224, 0);
    w_u16(state + 0x256, 0);
    w_u16(state + 0x258, 0);
    w_u16(state + 0x254, 4096);
    w_u16(state + 0x120, 60);
    flags = game_progress.game_flags;
    uint32 saved_mode = game_progress.health_maximum;
    game_progress.game_flags = flags & 0xfffffffb;
    game_progress.health_current = (uint16)(saved_mode);
    G3Function8006C610(game);
    return G3Function8007446C(game);
}
