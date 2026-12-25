// Texture (0x4a7fd0..0x4a8500; the scalar deleting destructor 0x4a8560 is a COMDAT of this TU placed after the pair 0x4a8530).
// Formerly src/unk_4a7fd0.cpp.
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a8530 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "bitmap_ops.h"
#include "x87_xform.h"

// FUNCTION: RALLYTROPHY 0x4a7fd0
// SYMBOL: ??0Texture@@QAE@PBD@Z
Texture::Texture(const char* name)
{
    Init(name);
}

// FUNCTION: RALLYTROPHY 0x4a8030
// SYMBOL: ??0Texture@@QAE@PBDHH@Z
Texture::Texture(const char* file, int flags, int deferLoad)
{
    Init(file);
    if (!deferLoad)
        Load(file);
    this->flags = flags;
}

// FUNCTION: RALLYTROPHY 0x4a80c0
Texture::~Texture()
{
    if (device && (uploaded & 1))
        device->textures->Release(this);
    delete alphaImage;
    surface.data = 0;
    surface.palette = 0;
}

// FUNCTION: RALLYTROPHY 0x4a8160
void Texture::Init(const char* fileName)
{
    name.Set(fileName);
    flags = 0;
    uploaded = 0;
    contentsValid = 1;
    id = 0;
    unk20 = 0;
    device = 0;
    image = 0;
    locked = 0;
    mipMode = 1;
    alphaBoost = 0;
    alphaImage = 0;
    wantAlpha = 0;
    refCount = 1;
}

// FUNCTION: RALLYTROPHY 0x4a81b0
void Texture::AddRef()
{
    refCount++;
}

// FUNCTION: RALLYTROPHY 0x4a81c0
void Texture::Load(const char* fileName)
{
    if (image)
        return;
    image = new VidImage(fileName);
    int boost = alphaBoost;
    if (boost && image->format >= 5) {
        image->Convert(7);
        unsigned char* row = image->data;
        for (int y = 0; y < image->height; y++) {
            int width = image->width;
            if (width > 0) {
                unsigned char* pixel = row + 3;
                int x = width;
                do {
                    unsigned int alpha = *pixel + boost;
                    if (alpha > 255)
                        alpha = 255;
                    *pixel = (unsigned char)alpha;
                    pixel += 4;
                    x--;
                } while (x);
            }
            row += image->pitch;
        }
    }
    if (wantAlpha)
        CreateAlpha();
}

// FUNCTION: RALLYTROPHY 0x4a82b0
void Texture::EnableAlpha()
{
    wantAlpha = 1;
    if (image)
        CreateAlpha();
}

// FUNCTION: RALLYTROPHY 0x4a82d0
void Texture::CreateAlpha()
{
    if (!alphaImage && image->format >= 5) {
        alphaImage = new VidImage(image, 1);
        alphaImage->Convert(10);
    }
}

// FUNCTION: RALLYTROPHY 0x4a8350
// The x-shift loop halves a fresh copy `int w = width`, like `int h` below: the extra variable gives the original's
// regalloc.
// History: analysis/history/model_triangle_cache.md
void Texture::Upload(RenderDevice* device)
{
    if (uploaded & 1)
        return;
    if (flags & 0x10)
        flags |= 7;
    if (flags & 2)
        flags |= 4;
    this->device = device;
    VidDevice* textures = device->textures;
    Load(name.Get());
    VidImage* source = image;
    int flagBits = flags;
    // 2026-12-25 (iteration 361): an unused local is gone, same bytes. Previous lines: commit a957b479.
    int width = source->width;
    int targetWidth = source->width;
    int targetHeight = source->height;
    if (!(flagBits & 0x400)) {
        if (flagBits & 0x100) {
            if (targetWidth > 16)
                targetWidth = targetWidth >= 64 ? targetWidth >> 2 : targetWidth >> 1;
            if (targetHeight > 16)
                targetHeight = targetHeight >= 64 ? targetHeight >> 2 : targetHeight >> 1;
            if (targetWidth > 256)
                targetWidth = 256;
            if (targetHeight > 256)
                targetHeight = 256;
        } else if (flagBits & 0x200) {
            if (targetWidth > 16)
                targetWidth >>= 1;
            if (targetHeight > 16)
                targetHeight >>= 1;
        }
    }
    if (targetWidth != width || targetHeight != source->height) {
        int xShift = 0;
        int yShift = 0;
        int w = width;
        while (w > targetWidth) {
            w >>= 1;
            xShift++;
        }
        int h = source->height;
        while (h > targetHeight) {
            h >>= 1;
            yShift++;
        }
        ((BitmapOps*)source)->Downsample(xShift, yShift, -1);
    }
    if (mipMode == 1)
        textures->MakeTextureFromImage(this, source, flags, 0);
    else
        textures->MakeTextureFromImageDirect(this, source, flags);
    delete image;
    image = 0;
}

// FUNCTION: RALLYTROPHY 0x4a8490
void Texture::CopyFrom(Texture* source, int x, int y)
{
    if (device)
        device->textures->CopyFrom(this, source, x, y);
}

// FUNCTION: RALLYTROPHY 0x4a84c0
VidImage* Texture::Lock()
{
    if (device && (uploaded & 1)) {
        surface.data = 0;
        device->textures->Lock(this, &surface);
        if (surface.data) {
            locked = 1;
            return &surface;
        }
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x4a8500
void Texture::Unlock()
{
    if (locked && device && (uploaded & 1)) {
        device->textures->Unlock(this);
        locked = 0;
        surface.data = 0;
    }
}

// The Texture scalar deleting destructor is a COMDAT: the linker placed it after the Sprite-side pair (0x4a8530), but it is
// emitted for the Texture vtable of this TU (iteration 173).
// FUNCTION: RALLYTROPHY 0x4a8560
// SYMBOL: ??_GTexture@@UAEPAXI@Z
