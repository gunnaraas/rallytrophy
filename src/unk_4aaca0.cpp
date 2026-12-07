#include <string.h>
#include <string>
#include <stdexcept>
#include "unk_4aaca0.h"

// File-static in the original TU (0x50216c): an extern pointer gives the strlen copy the other register.
static const char* outOfMemory = "Out of memory";
extern "C" void __cdecl fun_004bd000(void* p);
extern "C" void* __cdecl fun_004c1276(int bytes);
extern "C" int __cdecl fun_004aac50(int fmt);
extern "C" unsigned int* __fastcall fun_004ab910(VidImage* p);

// FUNCTION: RALLYTROPHY 0x4aaca0
VidImage* VidImage::Init0()
{
    Base();
    width = 0;
    height = 0;
    pitch = 0;
    bits = 0;
    bpp = 0;
    data = 0;
    palette = 0;
    format = -1;
    return this;
}

// FUNCTION: RALLYTROPHY 0x4aacd0
VidImage* VidImage::Init1(int a)
{
    Base();
    bpp = 0;
    bits = 0;
    pitch = 0;
    height = 0;
    width = 0;
    format = 0;
    data = 0;
    palette = 0;
    Sub4abf30(a);
    return this;
}

// FUNCTION: RALLYTROPHY 0x4aad10
// The "Out of memory" message pointer must be a file-static `static const char*` defined here (extern: 2 bytes off).
// The throw is a runtime_error, not logic_error.
// History: analysis/history/unk_4aaca0.md
VidImage* VidImage::Create(int w, int h, int fmt)
{
    Base();
    bpp = fun_004aac50(fmt);
    if (bpp && w && h) {
        int rowBytes = bpp * w;
        data = (unsigned char*)fun_004c1276(rowBytes * h);
        if (!data) {
            throw std::runtime_error(std::string(outOfMemory));
        }
        palette = 0;
        width = w;
        height = h;
        pitch = rowBytes;
        format = fmt;
        bits = bpp * 8;
    }
    return this;
}

// FUNCTION: RALLYTROPHY 0x4aae80
VidImage* VidImage::Copy(VidImage* src, char convert)
{
    Base();
    width = src->width;
    height = src->height;
    palette = 0;
    if (convert) {
        data = (unsigned char*)fun_004ab910(src);
        pitch = width * 4;
        bits = 32;
        bpp = 4;
        if (src->format >= 5)
            format = 7;
        else
            format = 4;
        return this;
    }
    int w = width;
    int rows = height;
    int px = src->bpp;
    bpp = px;
    bits = src->bits;
    format = src->format;
    int rowBytes = px * w;
    pitch = rowBytes;
    data = (unsigned char*)fun_004c1276(px * rows * w);
    unsigned char* from = src->data;
    unsigned char* to = data;
    for (int y = rows; y > 0; y--) {
        memcpy(to, from, rowBytes);
        to += rowBytes;
        from += src->pitch;
    }
    if (src->palette) {
        palette = (unsigned char*)fun_004c1276(0x300);
        memcpy(palette, src->palette, 0x300);
    }
    return this;
}

// FUNCTION: RALLYTROPHY 0x4aafa0
void VidImage::Free()
{
    fun_004bd000(data);
    fun_004bd000(palette);
}

// FUNCTION: RALLYTROPHY 0x4aafc0
void VidImage::Clear()
{
    if (data != 0) {
        unsigned char* row = data;
        int rowBytes = bpp * width;
        for (int y = height; y > 0; y--) {
            memset(row, 0, rowBytes);
            row += pitch;
        }
    }
}
