#include <string.h>
#include <string>
#include <stdexcept>
#include "unk_4aaca0.h"

extern const char* PTR_s_Out_of_memory_0050216c;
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

// PE transcription: the source form differed in two register choices around string initialization.
// NONMATCHING: RALLYTROPHY 0x4aad10
// same size; only the throw path swaps esi/edi (string pointer vs strlen register); tried msg local
VidImage* VidImage::Create(int w, int h, int fmt)
{
    Base();
    bpp = fun_004aac50(fmt);
    if (bpp && w && h) {
        int rowBytes = bpp * w;
        data = (unsigned char*)fun_004c1276(rowBytes * h);
        if (!data) {
            std::string msg(PTR_s_Out_of_memory_0050216c);
            throw std::logic_error(msg);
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

// NONMATCHING: RALLYTROPHY 0x4aae80
// builds larger; register allocation differs (width/height cached in edi/ecx, format select via setl/lea instead of branch); tried local/member variants
VidImage* VidImage::Copy(VidImage* src, char convert)
{
    Base();
    int w = src->width;
    int rows = src->height;
    width = w;
    height = rows;
    palette = 0;
    if (convert) {
        data = (unsigned char*)fun_004ab910(src);
        pitch = width * 4;
        bits = 32;
        bpp = 4;
        if (src->format >= 5)
            format = 7;
        else
            format = bpp;
        return this;
    }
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
        from += src->pitch;
        to += rowBytes;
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

// NONMATCHING: RALLYTROPHY 0x4aafc0
// register allocation differs (original tests data first into esi; built hoists into edx, extra push/pop order); tried row/rows locals
void VidImage::Clear()
{
    unsigned char* row = data;
    if (row != 0) {
        int rowBytes = bpp * width;
        int rows = height;
        for (int y = rows; y > 0; y--) {
            memset(row, 0, rowBytes);
            row += pitch;
        }
    }
}
