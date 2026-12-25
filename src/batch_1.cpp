#include "xport.h"
#include "psx.h"
#include "psx_spu.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"
#include "archive_directory.h"
#include "level_code_registry.h"
#include "archive_queue.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

#include "game_text_strings.inc"

const uint8 *G3NativeText(uint32 token)
{
    if (token >= sizeof(g3_native_texts) / sizeof(g3_native_texts[0]))
        return 0;
    return (const uint8 *)g3_native_texts[token];
}

uint32 G3OriginalTextAddress(uint32 token)
{
    if (token >= sizeof(g3_original_text_addresses) / sizeof(g3_original_text_addresses[0]))
        return 0;
    return g3_original_text_addresses[token];
}

uint32 G3ClearBss80019440(void)
{
    uint32 address = 0x800a04d8;

    FUNCTION_MARKER(0x80019440, "SLUS_008.06");
    do
    {
        w_u32(address, 0);
        address += 4;
    } while (address < 0x800b339c);
    const G3ObjectLinks empty_links = {{0, 0}, true, 0, 0};
    player_lifecycle.default_links = empty_links;
    game_progress.Initialize();
    script_suspension.ClearVariables();
    script_suspension.ClearAuxiliaryVariables();
    script_suspension.ClearThresholdSlots();
    script_suspension.ClearTextSlots();
    script_suspension.ClearTimedSlots();
    controller_vibration.ClearDeviceState();
    collision_state.ResetContacts();
    return address;
}

void G3ConsoleFlush80094F54(void)
{
    uint32 count;

    FUNCTION_MARKER(0x80094f54, "SLUS_008.06");
    count = r_u32(0x8009cba4);
    if ((sint32)count > 0)
    {
        writePSX(1, psx_addr(0x800b3324, count), count);
        w_u32(0x8009cba4, 0);
    }
}



uint32 G3InitializeState8002DA58(G3MainState *state)
{
    FUNCTION_MARKER(0x8002da58, "SLUS_008.06");
    state->current = 1;
    state->previous = 0;
    state->choice = 0xffffffff;
    state->pending = 0;
    state->previous_choice = 0;
    state->exit_requested = 0;
    return 0xffffffff;
}

uint32 G3InitializeLevel8002DA7C(uint32 game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002da7c, "SLUS_008.06");
    /* The original overwrites A0 before its first use */
    uint32 frame = guest_stack - 0x18;
    uint32 flags = game_progress.main_flags;
    game_progress.main_flags = flags | 0x40000;
    uint32 level = G3LoadLevel80027348((const uint8 *)"fly", (const uint8 *)"fly77", game, frame);
    game_progress.current_level = (uint16)(level);
    game_progress.level_start_flag = (uint8)(1);
    game_progress.script_level_values[5] = (game_progress.script_level_values[5] & 0x00ffffffu) | 0x01000000u;
    game_progress.level_entry_state = 0xffffffff;
    flags = game_progress.main_flags | 0x80000;
    game_progress.main_flags = flags;
    return flags;
}

uint32 G3EventCallback8002EBE0(void)
{
    FUNCTION_MARKER(0x8002ebe0, "SLUS_008.06");
    return 0;
}

uint32 G3Main8002EBE8(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002ebe8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    G3ClearBss80019440();
    sint32 event = OpenEvent(0xf0000010, 0x1000, 0x1000, G3NativeMainEvent);
    EnableEvent(event);
    game_progress.mempack.Init();
    G3BigfileInitialize80064900("\\BIGFILE.DAT;1");
    game_progress.previous_level = 0xff;
    game_progress.current_level = 0xff;
    game_progress.main_flags = 0;
    w_u32(0x800a3dfc, 0);
    game_progress.display_buffer = 0;
    game_progress.render_buffer = 0;
    game_progress.lives = 5;
    G3InitializeLevel8002DA7C(0x800a3db4, frame);
    w_u32(0x800aa594, 0);
    G3InitializeState8002DA58(&game_progress.main_state);
    uint32 exiting;
    do
    {
        uint32 state = game_progress.main_state.current;
        uint32 handler_address = 0x80097714 + (state << 3);
        if (handler_address >= 0x80097714 && handler_address <= 0x80097754 && ((handler_address - 0x80097714) & 7) == 0)
            main_state_targets.Invoke((handler_address - 0x80097714) >> 3, &game_progress.main_state, frame);
        else
        {
            uint32 handler = script_suspension.ReadVariable((handler_address - 0x800a0760) >> 2);
            G3DispatchMainState(handler, &game_progress.main_state, frame);
        }
        exiting = game_progress.main_state.exit_requested;
        game_progress.main_state.previous = state;
    } while (exiting == 0);
    G3Shutdown8002EDC0(frame);
    return 0;
}














uint32 G3GameClock::ElapsedMicroseconds(uint32 timestamp)
{
    FUNCTION_MARKER(0x8003a3e4, "SLUS_008.06");
    if (this->initialized == 0)
        return 0;
    uint32 low = G3ReadRootCounter800895D4(0xf2000000) & 0xffff;
    uint32 high = this->high & 0xffff;
    uint32 old_high = timestamp >> 16;
    uint32 high_delta;
    if (high < old_high)
        high_delta = high + 0x10000 - old_high;
    else
        high_delta = high - old_high;
    uint32 old_low = timestamp & 0xffff;
    uint32 low_delta;
    if (low < old_low)
    {
        low_delta = low + 0xffff - old_low;
        --high_delta;
    }
    else
        low_delta = low - old_low;
    if (high_delta >= 0x11a5)
        return 0x41828f;
    uint32 low_scaled = (low_delta << 3) - low_delta;
    uint32 high_scaled = (high_delta << 3) - high_delta;
    uint32 ticks = (((high_scaled << 16) - high_scaled) + low_scaled) << 1;
    uint64 product = (uint64)ticks * 0x10624dd3;
    return (uint32)(product >> 38);
}




uint32 G3StateStartup8002E220(G3MainState *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e220, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    game_progress.frame_buffers.InitializeDisplay(0x200, 0xf0);
    InitGeom();
    SetGeomOffset(0x100, 0x78);
    SetGeomScreen(0x140);
    game_progress.clock.Start();
    game_text_state.Initialize();
    uint32 object = G3LoadObjectByNativeName((const uint8 *)"\\g3\\object\\gex\\gex.drm", frame).address;
    uint32 owner = player_lifecycle.object_address;
    w_u32(owner + 0x1c, object);
    VSyncCallback(G3VBlankCallback);
    DrawSyncCallback(G3DrawCompleteCallback);
    G3Function80028498();
    uint32 game = game_progress.game_root_address;
    if ((game_progress.system_flags & 0x1000) == 0)
    {
        audio_state.StartGameAudio();
        voice_stream.InitializePlayback();
    }
    game = game_progress.game_root_address;
    G3Function8002E15C(game);
    game_random.Seed(0);
    state->choice = 0;
    state->current = 6;
    return 6;
}

uint32 G3GameClock::Start()
{
    FUNCTION_MARKER(0x8002dcc4, "SLUS_008.06");
    G3EnterCritical8008A05C();
    sint32 event = OpenEvent(0xf2000000, 2, 0x1000, G3NativeClockEvent);
    this->event = (uint32)event;
    EnableEvent(event);
    G3SetRootCounter80089538(0xf2000000, 0xffff, 0x1001);
    G3StartRootCounter8008960C(0xf2000000);
    G3ExitCritical8008A03C();
    this->initialized = 1;
    return 1;
}



void G3GameClock::OnCounter()
{
    FUNCTION_MARKER(0x8001947c, "SLUS_008.06");
    uint32 high = this->high;
    if (high == 0x7fffffff)
    {
        xport_mips_overflow_exception(0x80019498);
        return;
    }
    this->high = (high + 1) & 0xffff;
}

void G3GameClock::Stop()
{
    G3StopRootCounter8008963C(0xf2000000);
    uint32 handle = this->event;
    DisableEvent((sint32)handle);
    handle = this->event;
    CloseEvent((sint32)handle);
}

uint32 G3GameClock::ElapsedDrawTime(uint32 timestamp)
{
    FUNCTION_MARKER(0x8003a2f8, "SLUS_008.06");
    uint32 low = G3ReadRootCounter800895D4(0xf2000000) & 0xffff;
    uint32 old_high = timestamp >> 16;
    uint32 high = this->high & 0xffff;
    uint32 high_delta;
    if (high < old_high)
        high_delta = high + 0x10000 - old_high;
    else
        high_delta = high - old_high;
    uint32 old_low = timestamp & 0xffff;
    uint32 low_delta;
    if (low < old_low)
    {
        low_delta = low + 0xffff - old_low;
        --high_delta;
    }
    else
        low_delta = low - old_low;
    uint32 result;
    if (high_delta >= 0x8d3)
        result = 0x41828f;
    else
    {
        uint32 low_scaled = (((low_delta << 3) - low_delta) << 2) + low_delta;
        uint32 high_scaled = (((high_delta << 3) - high_delta) << 2) + high_delta;
        uint32 ticks = low_scaled + (high_scaled << 16) - high_scaled;
        uint64 product = (uint64)ticks * 0x10624dd3;
        result = (uint32)(product >> 38);
    }
    if (this->initialized == 0)
        return 0;
    return result;
}

uint32 G3Function8002E15C(uint32 game)
{
    FUNCTION_MARKER(0x8002e15c, "SLUS_008.06");
    uint32 context_bytes = G3GetSaveContextSize800697D0();
    game_progress.mempack.Push();
    uint32 context = game_progress.mempack.Allocate(context_bytes);
    if (context != 0)
    {
        w_u32(game + 0x67e4, context);
        w_u32(game + 0x67e8, 0);
        G3InitializeSaveContext800697D8(context, game);
        save_session.game = game;
        save_session.active = 0;
        save_session.Reset();
        return context;
    }
    uint32 result = game_progress.mempack.Pop();
    w_u32(game + 0x67e8, 0);
    w_u32(game + 0x67e4, 0);
    return result;
}

uint32 G3GetSaveContextSize800697D0(void)
{
    FUNCTION_MARKER(0x800697d0, "SLUS_008.06");
    return 0xb8;
}

uint32 G3GetMemoryCardSize8006898C(void)
{
    FUNCTION_MARKER(0x8006898c, "SLUS_008.06");
    return G3GetCardCoreSize80066E98() + 0x4c;
}

uint32 G3InitializeSaveContext800697D8(uint32 context, uint32 game)
{
    FUNCTION_MARKER(0x800697d8, "SLUS_008.06");
    if (context != 0)
    {
        save_menu_layout.game = game;
        save_menu_layout.page_index = 0xffffffff;
    }
    return 0xffffffff;
}

uint32 G3GetSaveBufferSize80068B48(uint32 card)
{
    FUNCTION_MARKER(0x80068b48, "SLUS_008.06");
    if (card == 0)
        return 0;
    uint32 core = r_u32(card);
    if (core == 0)
        return 0;
    return G3GetCardBufferSize800675D4(core);
}

void G3BindSaveBuffer80068B88(uint32 card, uint32 buffer)
{
    FUNCTION_MARKER(0x80068b88, "SLUS_008.06");
    if (card != 0 && buffer != 0)
        w_u32(card + 4, buffer);
}

uint32 G3GetCardCoreSize80066E98(void)
{
    FUNCTION_MARKER(0x80066e98, "SLUS_008.06");
    uint32 first = G3Function80067940();
    uint32 second = G3Function80067C7C();
    uint32 third = G3Function80067F64();
    return second + 0x2c + first + third;
}

uint32 G3GetCardBufferSize800675D4(uint32 core)
{
    FUNCTION_MARKER(0x800675d4, "SLUS_008.06");
    return G3Function80067070(core);
}

uint32 G3Function80067940(void)
{
    FUNCTION_MARKER(0x80067940, "SLUS_008.06");
    return 0x84;
}

uint32 G3Function80067C7C(void)
{
    FUNCTION_MARKER(0x80067c7c, "SLUS_008.06");
    return 0x1c;
}

uint32 G3Function80067F64(void)
{
    FUNCTION_MARKER(0x80067f64, "SLUS_008.06");
    return 0x3c;
}

uint32 G3SaveDataSize8006B2F4(void)
{
    FUNCTION_MARKER(0x8006b2f4, "SLUS_008.06");
    return 0xe0;
}

uint32 G3ResetMemoryCard80068A60(uint32 card)
{
    FUNCTION_MARKER(0x80068a60, "SLUS_008.06");
    w_u32(card + 8, 0);
    save_session.Reset();
    return 0xffffffff;
}

uint32 G3InitializeMemoryCard80068A7C(uint32 card, uint32 game)
{
    FUNCTION_MARKER(0x80068a7c, "SLUS_008.06");
    uint32 bytes = G3SaveDataSize8006B2F4();
    if (card == 0)
        return bytes;
    uint32 core = card + 0x4c;
    uint32 title = r_u32(0x8009ff90);
    uint32 option5 = r_u32(0x8009ffa8);
    uint32 option6 = r_u32(0x8009ffac);
    uint32 option14 = r_u32(0x8009ffb0);
    uint32 serial = r_u32(0x8009ffa0);
    uint32 option4 = r_u32(0x8009ffa4);
    G3ConfigureCardCore80066EDC(core, title, serial, option4, option5, option6, 0x800a0034, 0x8009ffb4, bytes, 0x8006b3a0, 0x8006b58c, 0x8006b77c, card, option14);
    save_session.game = game;
    w_u32(card, core);
    w_u32(card + 4, 0);
    save_session.active = 0;
    return G3ResetMemoryCard80068A60(card);
}

uint32 G3ConfigureCardCore80066EDC(uint32 core, uint32 title, uint32 serial, uint32 option4, uint32 option5, uint32 option6, uint32 palette, uint32 pixels, uint32 data_bytes, uint32 callback1, uint32 callback2, uint32 callback3, uint32 owner, uint32 option14)
{
    FUNCTION_MARKER(0x80066edc, "SLUS_008.06");
    uint32 header = core + 0x2c;
    uint32 header_bytes = G3Function80067940();
    uint32 data = header + header_bytes;
    uint32 data_size = G3Function80067C7C();
    uint32 io = data + data_size;
    G3FillMemory80086094(core, 0, 0x2c);
    w_u32(core + 4, 6);
    w_u32(core + 8, 1);
    w_u32(core + 0x20, header);
    w_u32(core + 0x24, data);
    w_u32(core + 0x1c, io);
    w_u32(core + 0x0c, option14);
    G3InitializeCardHeader80067948(header, title, serial, option4, option5, option6, palette, pixels);
    G3InitializeCardData80067C84(data, data_bytes, callback1, callback2, callback3, owner);
    G3InitializeCardIo80067F6C(io, 0x80067020, core);
    w_u32(core + 0x28, 0);
    uint32 flags = r_u32(core) | 1;
    w_u32(core, flags);
    return flags;
}

uint32 G3InitializeCardHeader80067948(uint32 header, uint32 title, uint32 serial, uint32 option4, uint32 option5, uint32 option6, uint32 palette, uint32 pixels)
{
    FUNCTION_MARKER(0x80067948, "SLUS_008.06");
    G3FillMemory80086094(header, 0, 0x84);
    w_u8(header + 4, 0x42);
    uint32 code = G3CardBlockCode80067924(option4);
    w_u8(header + 5, code);
    G3CopyString8008935C(header + 6, serial);
    w_u8(header + 0x1c, 0x53);
    w_u8(header + 0x1d, 0x43);
    w_u8(header + 0x1e, option6 + 0x10);
    w_u8(header + 0x1f, option5);
    G3EncodeCardTitle80068920(title, header + 0x20);
    w_u32(header + 0x7c, palette);
    w_u32(header + 0x80, pixels);
    uint32 flags = r_u32(header) | 1;
    w_u32(header, flags);
    return flags;
}

uint32 G3InitializeCardData80067C84(uint32 data, uint32 bytes, uint32 callback1, uint32 callback2, uint32 callback3, uint32 owner)
{
    FUNCTION_MARKER(0x80067c84, "SLUS_008.06");
    uint32 rounded = ((bytes + 0x83) >> 7) << 7;
    G3FillMemory80086094(data, 0, 0x1c);
    w_u32(data + 4, bytes);
    w_u32(data + 8, rounded);
    w_u32(data + 0x0c, callback1);
    w_u32(data + 0x10, callback2);
    w_u32(data + 0x14, callback3);
    w_u32(data + 0x18, owner);
    uint32 flags = r_u32(data) | 1;
    w_u32(data, flags);
    return flags;
}

uint32 G3InitializeCardIo80067F6C(uint32 io, uint32 callback, uint32 owner)
{
    G3FillMemory80086094(io, 0, 0x3c);
    w_u32(io + 4, 1);
    w_u32(io + 8, 1);
    w_u32(io + 0x10, callback);
    w_u32(io + 0x14, owner);
    uint32 flags = r_u32(io) | 1;
    w_u32(io, flags);
    return flags;
}

uint32 G3CardBlockCode80067924(uint32 blocks)
{
    FUNCTION_MARKER(0x80067924, "SLUS_008.06");
    return r_u8(0x80099dcc + (blocks << 3));
}

uint32 G3EncodeCardTitle80068920(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x80068920, "SLUS_008.06");
    for (;;)
    {
        uint32 character = r_u8(source);
        ++source;
        if (character == 0)
            break;
        uint32 code = G3CardCharacter8006883C(character);
        uint32 swapped = ((code & 0xff00) >> 8) | ((code & 0xff) << 8);
        w_u16(destination, swapped);
        destination += 2;
    }
    w_u16(destination, 0);
    return 0;
}

struct G3SaveTitleCharacterRange
{
    uint16 base;
    uint8 first;
};

static const uint16 g3_save_title_special[33] = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166,
    0x8169, 0x816a, 0x8196, 0x817b, 0x8143, 0x817c, 0x8144, 0x815e,
    0x8146, 0x8147, 0x8171, 0x8181, 0x8172, 0x8148, 0x8197, 0x816d,
    0x818f, 0x816e, 0x814f, 0x8151, 0x8165, 0x816f, 0x8162, 0x8170,
    0x8150,
};

static const G3SaveTitleCharacterRange g3_save_title_ranges[3] = {
    {0x824f, 0x30},
    {0x8260, 0x41},
    {0x8281, 0x61},
};

uint32 G3CardCharacter8006883C(uint32 character)
{
    FUNCTION_MARKER(0x8006883c, "SLUS_008.06");
    character &= 0xff;
    if (character < 0x20 || character >= 0x7f)
        return 0;
    uint32 group = 0;
    uint32 offset = 0;
    if (character < 0x30)
        offset = 1;
    else if (character < 0x3a)
        group = 0;
    else if (character < 0x41)
        offset = 0x0b;
    else if (character < 0x5b)
        group = 1;
    else if (character < 0x61)
        offset = 0x25;
    else if (character < 0x7b)
        group = 2;
    else
        offset = 0x3f;
    if (offset != 0)
        return g3_save_title_special[character - (offset + 0x1f)];
    uint32 base = g3_save_title_ranges[group].base;
    uint32 first = g3_save_title_ranges[group].first;
    return (base + character - first) & 0xffff;
}

uint32 G3Function80067070(uint32 core)
{
    FUNCTION_MARKER(0x80067070, "SLUS_008.06");
    uint32 header = r_u32(core + 0x20);
    uint32 header_bytes = G3HeaderBytes80067A3C(header);
    uint32 data = r_u32(core + 0x24);
    uint32 data_bytes = G3CardDataBytes80067D28(data);
    uint32 copies = r_u32(core + 0x0c);
    return header_bytes + copies * data_bytes;
}

uint32 G3HeaderBytes80067A3C(uint32 header)
{
    FUNCTION_MARKER(0x80067a3c, "SLUS_008.06");
    return (r_u8(header + 0x1e) << 7) - 0x780;
}

uint32 G3CardDataBytes80067D28(uint32 data)
{
    FUNCTION_MARKER(0x80067d28, "SLUS_008.06");
    return r_u32(data + 8);
}

/* Native copy helper stages each original sixteen-byte transfer group */
static void G3CopyCardChunk(uint32 destination, uint32 source, bool paired)
{
    uint32 chunk[4];
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 address = source + index * 4;
        if (!paired)
            chunk[index] = r_u32(address);
        else
        {
            uint32 high_address = address + 3;
            uint32 high_offset = high_address & 3;
            uint32 offset = address & 3;
            uint32 high = r_masked_u32(high_address & 0xfffffffc, (1 << (high_offset + 1)) - 1);
            uint32 low = r_masked_u32(address & 0xfffffffc, (0x0f << offset) & 0x0f);
            chunk[index] = offset == 0 ? low : (high << ((4 - offset) * 8)) | (low >> (offset * 8));
        }
    }
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 address = destination + index * 4;
        if (!paired)
            w_u32(address, chunk[index]);
        else
        {
            uint32 high_address = address + 3;
            uint32 high_offset = high_address & 3;
            uint32 offset = address & 3;
            w_masked_u32(high_address & 0xfffffffc, chunk[index] >> ((3 - high_offset) * 8), (1 << (high_offset + 1)) - 1);
            w_masked_u32(address & 0xfffffffc, chunk[index] << (offset * 8), (0x0f << offset) & 0x0f);
        }
    }
}

uint32 G3WriteCardHeader80067A50(uint32 header, uint32 buffer)
{
    FUNCTION_MARKER(0x80067a50, "SLUS_008.06");
    uint32 frame_output = buffer + 0x80;
    uint32 source = header + 0x1c;
    uint32 frames = r_u8(header + 0x1e) - 0x10;
    bool paired = ((source | buffer) & 3) != 0;
    for (uint32 offset = 0; offset < 0x60; offset += 0x10)
        G3CopyCardChunk(buffer + offset, source + offset, paired);
    uint32 palette = r_u32(header + 0x7c);
    G3CopyCardChunk(buffer + 0x60, palette, true);
    G3CopyCardChunk(buffer + 0x70, palette + 0x10, true);
    if ((sint32)frames <= 0)
        return palette;
    for (uint32 frame = 0; (sint32)frame < (sint32)frames; ++frame)
    {
        uint32 pixels = r_u32(header + 0x80);
        paired = ((pixels | frame_output) & 3) != 0;
        for (uint32 offset = 0; offset < 0x80; offset += 0x10)
            G3CopyCardChunk(frame_output + offset, pixels + offset, paired);
        w_u32(header + 0x80, pixels + 0x80);
        frame_output += 0x80;
    }
    return 0;
}

uint32 SaveChecksum(const uint8 *buffer, uint32 bytes)
{
    uint32 sum = 0;
    if ((sint32)bytes > 0)
    {
        uint32 index = 0;
        do
        {
            uint32 value = buffer[index];
            ++index;
            sum += value;
        } while ((sint32)index < (sint32)bytes);
    }
    return ((sum & 0xffff) ^ 0x8000) - 0x8000;
}

uint32 G3CardChecksum80067C48(uint32 buffer, uint32 bytes)
{
    FUNCTION_MARKER(0x80067c48, "SLUS_008.06");
    if ((sint32)bytes <= 0)
        return 0;
    return SaveChecksum((const uint8 *)psx_addr(buffer, bytes), bytes);
}

uint32 G3ValidateCardData80067D34(uint32 data, uint32 buffer)
{
    FUNCTION_MARKER(0x80067d34, "SLUS_008.06");
    if (r_u16(buffer) == 0)
        return 0;
    uint32 bytes = r_u32(data + 4);
    uint32 checksum = G3CardChecksum80067C48(buffer + 4, bytes);
    sint32 expected = r_s16(buffer + 2);
    if ((sint32)checksum != expected)
        return 0;
    return r_u16(buffer);
}

uint32 G3StateRun8002E370(G3MainState *state, uint32 incoming_second_glyph, uint32 incoming_third_glyph, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e370, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 game = game_progress.game_root_address;
    G3Function80027B20(game, incoming_second_glyph, incoming_third_glyph, frame);
    voice_stream.Update(frame);
    game = game_progress.game_root_address;
    if ((sint32)(sint16)game_progress.session_mode == 0)
        return 0;
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode != 0 && mode != 8 && mode != 9)
        return 9;
    game = game_progress.game_root_address;
    game_progress.play_mode = (uint16)(0);
    game_progress.frame_buffers.FadeScreen(frame);
    audio_state.ResetLevelAudio();
    game_progress.mempack.Pop();
    game = game_progress.game_root_address;
    if ((sint32)(sint16)game_progress.session_mode == 2)
    {
        state->current = 6;
        state->choice = 0x10;
        return 0x10;
    }
    state->current = 3;
    return game_progress.SelectTransitionSequence(state, game);
}

uint32 G3StateWarning8002E7EC(G3MainState *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e7ec, "SLUS_008.06");
    uint32 frame = guest_stack - 0x48;
    (uint32)DrawSync(0);
    game_progress.mempack.Push();
    G3LoadedArchiveFile file = G3LoadFileByNativeName((const uint8 *)"\\g3\\game\\psx\\warning.tim", frame);
    G3UploadTim(file, 0, 0, 0);
    game_progress.mempack.Pop();
    game_progress.elapsed_fields = 0;
    state->current = 5;
    return 5;
}

uint32 G3StateLoad8002E61C(G3MainState *state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e61c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x40;
    uint32 pending = voice_stream.phase;
    if (pending != 0)
    {
        do
        {
            voice_stream.Update(frame);
            pending = voice_stream.phase;
        } while (pending != 0);
    }
    uint32 game = game_progress.game_root_address;
    if (r_u32(game + 0x48) != 0 && (game_progress.system_flags & 0x1000) == 0)
        G3Function8002E43C(frame);
    if (state->previous == 6)
    {
        game_progress.frame_buffers.PresentDisplay();
        G3ShowLoadingImage((const uint8 *)"\\g3\\game\\psx\\loading.tim", frame);
    }
    (uint32)DrawSync(0);
    game = game_progress.game_root_address;
    game_progress.render_frames = 0;
    game_progress.mempack.Push();
    game = game_progress.game_root_address;
    if ((game_progress.system_flags & 0x1000) == 0)
        audio_state.LoadLevelAudio(game_progress.level_archive_base, frame);
    game_progress.replay_input.LoadLevel(frame);
    game = game_progress.game_root_address;
    G3Function80023AC8(game_progress.level_drm, game_progress.level_vrm, game, frame);
    game = game_progress.game_root_address;
    uint32 level = r_u32(game + 0x48);
    uint32 object = r_u32(level + 0xa4);
    G3Function80020A44(object);
    game = game_progress.game_root_address;
    if ((sint32)(sint16)game_progress.session_mode == 2)
    {
        uint32 flags = game_progress.game_flags;
        game_progress.play_mode = (uint16)(9);
        game_progress.game_flags = flags | 1;
    }
    game = game_progress.game_root_address;
    game_progress.session_mode = (uint16)(0);
    state->current = 2;
    return game_progress.frame_buffers.PresentDisplay();
}

uint32 G3WaitArchiveRead8002C830(uint32 request, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002c830, "SLUS_008.06");
    uint32 frame = guest_stack - 0x38;
    uint32 game = game_progress.game_root_address;
    uint32 flags = game_progress.game_flags;
    game_progress.game_flags = flags | 0x8000;
    uint32 level = r_u32(game + 0x48);
    uint32 saved_count = game_progress.ordering_bucket_count;
    if (level != 0)
    {
        uint32 old_base = game_text_state.font_resource_address;
        if (old_base != 0x801e4ad0)
        {
            G3Function8002D814(0x801e4ad0, old_base, 0x7530);
            game = game_progress.game_root_address;
            game_text_state.font_resource_address = 0x801e4ad0;
            game_progress.frame_buffers.packet_pages[0] = 0x801f4000;
            game_progress.frame_buffers.packet_pages[1] = 0x801ec000;
            w_u32(0x801f4008, 0x801fbfdc);
            w_u32(0x801ec008, 0x801f3fdc);
            game_progress.level_entry_state = 0;
            game_progress.frame_buffers.SetBackgroundColor(0, 0, 0);
        }
    }
    bool waiting = true;
    if (request != 0xffffffff)
        waiting = archive_queue.RequestStatus(request) != 0;
    while (waiting)
    {
        waiting = false;
        if (request != 0xffffffff)
        {
            archive_queue.Pump();
            waiting = archive_queue.RequestStatus(request) != 0;
        }
        game = game_progress.game_root_address;
        level = r_u32(game + 0x48);
        if (level == 0 || game_text_state.font_resource_address != 0x801e4ad0)
        {
            game = game_progress.game_root_address;
            game_progress.level_entry_state = 0xffffffff;
        }
        else
        {
            uint32 index = game_progress.render_buffer;
            game_progress.ordering_bucket_count = 0xc00;
            index = 1 - index;
            uint32 packet = 0x801ccad0 + (((index << 1) + index) << 12);
            game_progress.render_buffer = index;
            game_progress.frame_buffers.active_order_table = packet;
            game_progress.frame_buffers.SelectPacketPage(index);
            uint32 previous_level = game_progress.previous_level;
            bool draw_text = previous_level - 0x17 >= 4;
            if (!draw_text)
            {
                uint32 current_level = game_progress.current_level;
                draw_text = current_level - 0x17 < 4 || current_level == 0x1b;
                if (!draw_text)
                    draw_text = game_progress.level_entry_state != 0;
            }
            if (draw_text)
            {
                game = game_progress.game_root_address;
                uint32 mode = game_progress.lives;
                G3Function80021A74(0x140);
                G3Function800234A0(G3NativeText(mode == 0 ? 0x43 : 0x25), 0x78, 0, 0, frame, 0);
            }
            G3Function800866D8(packet, 0xc00);
            (uint32)DrawSync(0);
            game = game_progress.game_root_address;
            uint32 frames = game_progress.render_frames;
            if (frames - 1 < 2)
            {
                previous_level = game_progress.previous_level;
                bool special_transition = false;
                bool show_level = true;
                if (previous_level - 0x17 < 4)
                {
                    uint32 current_level = game_progress.current_level;
                    if (current_level - 0x17 >= 4)
                    {
                        show_level = false;
                        if (current_level != 0x1b)
                        {
                            DrawLevelObjectives(frame);
                            special_transition = true;
                        }
                    }
                }
                if (show_level)
                {
                    game = game_progress.game_root_address;
                    uint32 current_level = game_progress.current_level;
                    if (current_level != 0x1b && game_progress.lives != 0)
                    {
                        current_level = game_progress.current_level;
                        uint32 text_address;
                        const uint8 *text = G3Function80038F18(current_level, 0, &text_address);
                        G3Function80023448(text, text_address, 0xa0, 0, 0, frame, 0);
                    }
                }
                if (!special_transition)
                {
                    game = game_progress.game_root_address;
                    game_progress.level_entry_state = 0xffffffff;
                }
                game_progress.frame_buffers.background->h = 0x100;
            }
            else if (frames >= 3)
            {
                previous_level = game_progress.previous_level;
                bool special_transition = false;
                if (previous_level - 0x17 < 4)
                {
                    uint32 current_level = game_progress.current_level;
                    if (current_level - 0x17 >= 4 && current_level != 0x1b && game_progress.level_entry_state == 0)
                    {
                        game_progress.frame_buffers.background->h = 2;
                        level_selection.Update(0, 0, frame);
                        special_transition = true;
                    }
                }
                if (!special_transition)
                {
                    game = game_progress.game_root_address;
                    sint32 status = (sint32)game_progress.level_entry_state;
                    if (status > 0)
                    {
                        game_progress.frame_buffers.background->h = 0x100;
                        game_progress.frame_buffers.background->w = 0x200;
                    }
                    else
                        game_progress.frame_buffers.background->h = 0xa0;
                }
            }
            game = game_progress.game_root_address;
            index = game_progress.render_buffer;
            game_progress.frame_buffers.background->p[0].y = (sint16)(index << 8);
            uint32 tag = r_u32(packet + 0x2ffc);
            game_progress.frame_buffers.background->tag = (tag & 0x00ffffff) | 0x03000000;
            w_u32(packet + 0x2ffc, FrameBuffers::fill_address & 0xffffff);
            game_text_state.Render(frame);
            uint32 busy;
            do
            {
                uint32 pending = game_progress.frame_buffers.draw_time_destination;
                busy = ReadPendingFrameValue(pending);
                if (busy != 0)
                    psx_native_poll_events();
            } while (busy != 0);
            game = game_progress.game_root_address;
            index = game_progress.render_buffer;
            PutDrawEnv(&game_progress.frame_buffers.DrawPage(index));
            do
            {
                uint32 pending = game_progress.frame_buffers.pending_display_environment;
                busy = ReadPendingFrameValue(pending);
                if (busy != 0)
                    psx_native_poll_events();
            } while (busy != 0);
            game = game_progress.game_root_address;
            uint32 display_index = game_progress.display_buffer;
            game_progress.frame_buffers.draw_time_destination = game + 0x6570;
            game_progress.display_buffer = 1 - display_index;
            G3Function800867E0(packet + 0x2ffc);
            game = game_progress.game_root_address;
            frames = game_progress.render_frames;
            game_progress.render_frames = frames + 1;
        }
    }
    (uint32)DrawSync(0);
    game = game_progress.game_root_address;
    game_progress.ordering_bucket_count = saved_count;
    game_progress.frame_buffers.background->h = 0xf0;
    flags = game_progress.game_flags & 0xffff7fff;
    game_progress.game_flags = flags;
    return flags;
}



uint32 G3Function8002D814(uint32 destination, uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x8002d814, "SLUS_008.06");
    if (destination != 0 && (sint32)bytes > 0)
        memcpy(psx_addr(destination, bytes), psx_addr(source, bytes), bytes);
    uint32 first_table = r_u32(destination + 0x0c);
    uint32 second_table = r_u32(destination + 0x1c);
    first_table = first_table - source + destination;
    second_table = second_table - source + destination;
    w_u32(destination + 0x0c, first_table);
    w_u32(destination + 0x1c, second_table);
    sint32 count = r_s16(source + 8);
    if (count <= 0)
        return (uint32)count;
    uint32 index = 0;
    do
    {
        uint32 table = r_u32(destination + 0x0c);
        uint32 offset = index << 2;
        uint32 slot = table + offset;
        uint32 original = r_u32(slot);
        if (original < destination)
        {
            w_u32(slot, original - source);
            table = r_u32(destination + 0x0c);
            slot = table + offset;
            uint32 object = r_u32(slot);
            w_u32(slot, object + destination);
            const uint32 fields[4] = { 8, 0x14, 0x18, 0x1c };
            for (uint32 field_index = 0; field_index < 4; ++field_index)
            {
                table = r_u32(destination + 0x0c);
                object = r_u32(table + offset);
                uint32 value = r_u32(object + fields[field_index]);
                w_u32(object + fields[field_index], value - source);
                table = r_u32(destination + 0x0c);
                object = r_u32(table + offset);
                value = r_u32(object + fields[field_index]);
                w_u32(object + fields[field_index], value + destination);
            }
            count = r_s16(source + 8);
            if (count > 0)
            {
                uint32 alias_index = 0;
                do
                {
                    table = r_u32(destination + 0x0c);
                    uint32 alias_offset = alias_index << 2;
                    slot = table + alias_offset;
                    uint32 alias = r_u32(slot);
                    if (alias == original)
                    {
                        w_u32(slot, alias - source);
                        table = r_u32(destination + 0x0c);
                        slot = table + alias_offset;
                        alias = r_u32(slot);
                        w_u32(slot, alias + destination);
                    }
                    count = r_s16(source + 8);
                    ++alias_index;
                } while ((sint32)alias_index < count);
                count = r_s16(source + 8);
            }
        }
        else
            count = r_s16(source + 8);
        ++index;
    } while ((sint32)index < count);
    return 0;
}

uint32 G3Function80021A74(uint32 width)
{
    FUNCTION_MARKER(0x80021a74, "SLUS_008.06");
    uint32 signed_width = (uint32)(sint32)(sint16)(width & 0xffff);
    return game_text_state.Enqueue(0x7c, signed_width, 0, 0, 1);
}

uint32 G3Function80065D38(uint32 token)
{
    FUNCTION_MARKER(0x80065d38, "SLUS_008.06");
    return r_u32(0x80099a18 + (token << 2));
}

void G3Function8002B484(void)
{
    FUNCTION_MARKER(0x8002b484, "SLUS_008.06");
    uint32 red = r_u8(0x800a0d38);
    uint32 green = r_u8(0x800a0d39);
    uint32 blue = r_u8(0x800a0d3a);
    SetBackColor(red >> 1, green >> 1, blue >> 1);
}

uint32 G3Function80022E30(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80022e30, "SLUS_008.06");
    sint32 signed_x = (sint16)(x & 0xffff);
    if (signed_x > 0)
        game_text_state.normal_x = (uint32)signed_x;
    sint32 signed_y = (sint16)(y & 0xffff);
    if (signed_y > 0)
        game_text_state.normal_y = (uint32)signed_y;
    return 0x800a0000;
}
