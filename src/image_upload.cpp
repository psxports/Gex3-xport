#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include <string.h>

struct G3TimBlock
{
    uint32 bytes;
    PSX_RECT rect;
};

typedef char G3TimBlockSize[sizeof(G3TimBlock) == 12 ? 1 : -1];

uint32 G3ShowLoadingImage(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e59c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    game_progress.mempack.Push();
    G3LoadedArchiveFile image = G3LoadFileByNativeName(filename, frame);
    VSync(0);
    if (image.address != 0)
    {
        G3UploadLoadingImage(image, 0, 0, 0x200, 0x100);
        G3UploadLoadingImage(image, 0, 0xf0, 0x200, 0x100);
    }
    return game_progress.mempack.Pop();
}

uint32 G3UploadLoadingImage(const G3LoadedArchiveFile &image, uint32 x, uint32 y, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x80065770, "SLUS_008.06");
    PSX_RECT rectangle;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)width;
    rectangle.h = (sint16)height;
    (uint32)DrawSync(0);
    G3LoadImageNativeRect(&rectangle, image, 0x14);
    return (uint32)DrawSync(0);
}

uint32 G3LoadLevelTextures(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065674, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    G3LoadedArchiveFile image = G3LoadFileByNativeName(filename, frame);
    return G3UploadTim(image, 0x200, 0, 0);
}

uint32 G3UploadTim(const G3LoadedArchiveFile &image, uint32 bank, uint32 palette_x, uint32 palette_y)
{
    FUNCTION_MARKER(0x800656ac, "SLUS_008.06");
    PSX_RECT rectangle;
    if (image.bytes < 8)
        return 0xffffffff;
    uint32 block = 8;
    uint32 flags;
    memcpy(&flags, image.data + 4, sizeof(flags));
    if (flags == 8)
    {
        rectangle.x = (sint16)palette_x;
        rectangle.y = (sint16)palette_y;
        rectangle.w = 16;
        rectangle.h = 1;
        (uint32)DrawSync(0);
        G3LoadImageNativeRect(&rectangle, image, block + sizeof(G3TimBlock));
        block += 0x2c;
    }
    if (block > image.bytes || image.bytes - block < sizeof(G3TimBlock))
        return 0xffffffff;
    G3TimBlock pixels;
    memcpy(&pixels, image.data + block, sizeof(pixels));
    rectangle = pixels.rect;
    rectangle.x = bank == 0 ? 0 : (sint16)(((uint16)rectangle.x & 0x1ff) + 0x200);
    (uint32)DrawSync(0);
    G3LoadImageNativeRect(&rectangle, image, block + sizeof(G3TimBlock));
    return (uint32)DrawSync(0);
}

uint32 G3LoadImageNativeRect(PSX_RECT *native_rectangle, const G3LoadedArchiveFile &image, uint32 offset)
{
    sint32 width = native_rectangle->w;
    sint32 height = native_rectangle->h;
    uint32 bytes = 0;
    if (width > 0 && height > 0)
    {
        uint32 count = (uint32)width * (uint32)height;
        bytes = ((count + 1) / 2) * 4;
    }
    if (offset > image.bytes || bytes > image.bytes - offset)
        return 0xffffffff;
    return (uint32)LoadImagePSX(native_rectangle, (uint32 *)(image.data + offset));
}
