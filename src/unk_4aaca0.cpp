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
// Was: PE transcription: the source form differed in two register choices around string initialization.
// Was: same size; only the throw path swaps esi/edi (string pointer vs strlen register); tried msg local
// 2026-12-03: ~40 variants stuck at 2 bytes: early-return form, int b local, self return, string m local/assign/two-arg ctor, const char* msg local, extern char*, logic_error local, == 0 compares, store order
// 2026-12-04 (rung 5): permute.py 6 seeds x 60 rounds x 24 (360 rounds, ~70 min) never beat 2 bytes; reorder.py exhausted the store block; ~20 more hand forms (b local, guard order/!(..) early return, store orders, NULL compare, total local, <<3) all 2 bytes or worse; string ctor forms (m local, copy-init, const, direct logic_error(char*), cast) all 2 bytes
// 2026-12-04 rung 6 (agent, ~45 compiles): extern char* message (as unk_4ab910.cpp), include order, Create last / after a throwing or trivial function, named std::string, ThrowLE/ThrowOOM helpers (noreturn outlines the string: worse), discarded Bal(1) inline-budget calls, self local, early returns: same 2 bytes. The original seems to keep `this` live across the throw so the message gets edi.
// 2026-12-04 rung 7 (agent, 21 compiles): array view over width/height/pitch (int* dim), reference local for data, helper-style typed forms, forceinline OutOfMemory helper (worse), self local with all member access, p local for malloc result, const char*/begin-end string ctor, logic_error local, store block moved before/after malloc, palette first, else-branch, early return, <<3: all same 2 bytes or worse
// 2026-12-04 rung 9 (agent): exact. Evidence: every `mov edi,[0x50216c]; mov esi,edi; repnz scas` site in the exe is this "Out of memory" pointer (206 other std::string(char*) sites load esi first), so its declaration was the cause; the pointer is a file-static `static const char*` defined here (extern/global definition: 2 bytes). The throwinfo 0x4e4328 lists runtime_error, not logic_error.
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
