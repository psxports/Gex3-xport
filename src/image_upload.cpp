#include <string.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"

struct TimBlock
{
    uint32 bytes;
    PSX_RECT rect;
};

typedef char TimBlockSize[sizeof(TimBlock) == 12 ? 1 : -1];

uint32 GameProgress::ShowLoadingImage(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8002e59c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    this->mempack.Push();
    OwnedArchiveFile image;
    image.ReadFile(filename, frame);
    VSync(0);
    if (image.file.address != 0)
    {
        image.file.UploadLoadingImage(0, 0, 0x200, 0x100);
        image.file.UploadLoadingImage(0, 0xf0, 0x200, 0x100);
    }
    return this->mempack.Pop();
}

uint32 LoadedArchiveFile::LoadLevelTextures(const uint8 *filename, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065674, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    OwnedArchiveFile image;
    image.ReadFile(filename, frame);
    return image.file.UploadTim(0x200, 0, 0);
}

uint32 LoadedArchiveFile::UploadTim(uint32 bank, uint32 pal_x, uint32 pal_y) const
{
    FUNCTION_MARKER(0x800656ac, "SLUS_008.06");
    PSX_RECT rectangle;
    if (this->bytes < 8)
        return 0xffffffff;
    uint32 block = 8;
    uint32 flags;
    memcpy(&flags, this->data + 4, sizeof(flags));
    if (flags == 8)
    {
        rectangle.x = (sint16)pal_x;
        rectangle.y = (sint16)pal_y;
        rectangle.w = 16;
        rectangle.h = 1;
        (uint32) DrawSync(0);
        LoadImageNativeRect(&rectangle, *this, block + sizeof(TimBlock));
        block += 0x2c;
    }
    if (block > this->bytes || this->bytes - block < sizeof(TimBlock))
        return 0xffffffff;
    TimBlock pixels;
    memcpy(&pixels, this->data + block, sizeof(pixels));
    rectangle = pixels.rect;
    rectangle.x = bank == 0 ? 0 : (sint16)(((uint16)rectangle.x & 0x1ff) + 0x200);
    (uint32) DrawSync(0);
    LoadImageNativeRect(&rectangle, *this, block + sizeof(TimBlock));
    return (uint32)DrawSync(0);
}

uint32 LoadedArchiveFile::UploadLoadingImage(uint32 x, uint32 y, uint32 width, uint32 height) const
{
    FUNCTION_MARKER(0x80065770, "SLUS_008.06");
    PSX_RECT rectangle;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)width;
    rectangle.h = (sint16)height;
    (uint32) DrawSync(0);
    LoadImageNativeRect(&rectangle, *this, 0x14);
    return (uint32)DrawSync(0);
}

sint32 LoadImageNativeRect(PSX_RECT *native_rect, const LoadedArchiveFile &image, uint32 offset)
{
    sint32 width = native_rect->w;
    sint32 height = native_rect->h;
    uint32 bytes = 0;
    if (width > 0 && height > 0)
    {
        uint32 count = width * height;
        bytes = (count + 1) / 2 * 4;
    }
    if (offset > image.bytes || bytes > image.bytes - offset)
        return -1;
    return LoadImagePSX(native_rect, (uint32 *)(image.data + offset));
}
